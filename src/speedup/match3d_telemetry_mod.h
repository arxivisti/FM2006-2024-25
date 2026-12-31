// =============================================================================
// Module 22: Standalone 64-bit 3D Match Viewer Telemetry Bridge (DLL v47)
// =============================================================================
// Streams live FM 2006 match state to external 64-bit `fm2006_3d_viewer.exe`
// over lock-free shared memory (`Local\FM2006_Match3D_Telemetry_v1`).
//
// Strict Safety Guarantees:
//   * 100% Lazy Reading: when F10 3D mode is OFF (viewer_enabled == 0), this
//     module NEVER touches FM 2006 match structures and allocates zero SHM.
//   * Zero Allocations Per Tick: all working buffers are static fixed-size.
//   * VEH-Guarded Reads: every FM 2006 pointer dereference executes inside
//     `run_guarded_call` with pointer plausibility and vtable checks.
//   * Binary-Verified Offsets Only: every address/offset verified in
//     `fm2006_2024.exe` (6.0.2f72973); non-stored fields use clean safe defaults.
//   * Full Kill-Switches: `[Match3D] enabled=0` in `fm2006_speedup.ini` OR
//     environment variable `FM2006_NO_3D_VIEWER=1`.
//   * Process Isolation & Clean Teardown: `F10` launches/shows/hides the 64-bit
//     viewer; leaving the match hides it; `DLL_PROCESS_DETACH` sets
//     `shutdown_requested = 1` so zero viewer processes ever linger.
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <stdio.h>
#include <atomic>

#include "fm2006_3d_shm.h"

// Binary-verified FM 2006 v6.0.2f72973 vtables & globals (audited in fm2006_2024.exe)
static constexpr uintptr_t VA_M3D_FIXTURE_CORE_VTBL        = 0x010A1854u; // FIXTURE_CORE (+0x10 stad, +0x38 date, +0x74 att, +0x88/+0x8E scores)
static constexpr uintptr_t VA_M3D_DATETIME_VTBL            = 0x00E32604u; // DATE_TIME (+4 doy, +6 year, +8 hour)
static constexpr uintptr_t VA_M3D_STADIUM_VTBL             = 0x01108EFCu; // STADIUM (+0x14 uid, +0x34 cap, +0x38 seat, +0x44 flags)
static constexpr uintptr_t VA_M3D_MATCH_PLAYER_VTBL        = 0x010DE398u; // MATCH_PLAYER (+0x0C uid, +0x390 nat1, +0x394 nat2, +0x868 PERSON*)
static constexpr uintptr_t VA_M3D_GAME_MATCH_PLAYER_VTBL   = 0x0108D634u; // GAME_MATCH_PLAYER subclass
static constexpr uintptr_t VA_M3D_ACTUAL_PLAYER_VTBL       = 0x010F12F4u; // ACTUAL_PLAYER (+0x92 weight_kg u16, +0x94 height_cm u16)
static constexpr uintptr_t VA_M3D_ACTUAL_PLAYER_PERSON_VT  = 0x010F1034u; // PERSON subobject inside ACTUAL_PLAYER (offset +0xCC)
static constexpr uintptr_t VA_M3D_ACT_PL_NONPL_VTBL        = 0x0110AFECu; // ACTUAL_PLAYER_AND_NON_PLAYER (+0x92 weight, +0x94 height)
static constexpr uintptr_t VA_M3D_ACT_PL_NONPL_PERSON_VT   = 0x0110ABF4u; // PERSON subobject inside ACTUAL_PLAYER_AND_NON_PLAYER (+0x114)
static constexpr uintptr_t VA_M3D_GAME_TIME_OBJ            = 0x014EAB40u; // Global GAME_TIME instance
static constexpr uintptr_t VA_M3D_GAME_DOY_U16             = 0x014EAB38u; // Global day-of-year fallback

enum Match3DEngineMode : uint8_t {
    M3D_ENG_AUTO  = 0u,
    M3D_ENG_GODOT = 1u,
    M3D_ENG_DX11  = 2u
};

enum Match3DBinaryPick : uint8_t {
    M3D_PICK_NONE       = 0u,
    M3D_PICK_GODOT      = 1u,
    M3D_PICK_DX11       = 2u,
    M3D_PICK_LEGACY_EXE = 3u
};

struct Match3DConfig {
    bool              enabled;
    bool              auto_launch;
    wchar_t           viewer_exe[128];
    wchar_t           dx11_fallback_exe[128];
    Match3DEngineMode engine_mode;
    char              preset[32];
    uint32_t          startup_debounce_ms;
};

static Match3DConfig g_match3d_cfg = {
    true, true, L"fm2006_3d_viewer.exe", L"fm2006_3d_viewer_dx11.exe",
    M3D_ENG_AUTO, "Balanced", 10000u
};
static std::atomic<bool>     g_match3d_user_pref{ false };    // Persistent user F10/Ctrl+F9 preference (survives Pause/Tactics/Highlights!)
static std::atomic<bool>     g_match3d_pitch_vis{ false };    // Transient: true while match pitch widget is currently visible
static std::atomic<bool>     g_match3d_enabled_f10{ false };  // Effective live 3D overlay state = user_pref && pitch_vis
static std::atomic<bool>     g_match3d_in_match{ false };
static std::atomic<bool>     g_match3d_fault_disabled{ false };
static std::atomic<bool>     g_match3d_godot_failed{ false }; // Set true on Godot start/Vulkan error -> transparent DX11 fallback in auto mode
static std::atomic<uint32_t> g_match3d_extract_faults{ 0u };
static std::atomic<uint32_t> g_match3d_ticks_published{ 0u };

static HANDLE            g_match3d_shm_handle = nullptr;
static Fm3dSharedMemory* g_match3d_shm_view   = nullptr;
static HANDLE            g_match3d_child_proc = nullptr;
static std::atomic<uint32_t> g_match3d_child_start_ms{ 0u };
static std::atomic<bool>     g_match3d_child_is_godot{ false };
static std::atomic<bool>     g_match3d_child_ever_rendered{ false };
static wchar_t           g_match3d_dll_dir[MAX_PATH] = {};
static bool              g_match3d_f10_was_down = false;
static bool              g_match3d_ctrl_f9_was_down = false;
static int64_t           g_match3d_qpc_freq = 0;

// Subclassed FM 2006 main window WndProc (captures WM_SYSKEYDOWN F10 & Ctrl+F9 cleanly!)
static std::atomic<HWND> g_match3d_subclassed_hwnd{ nullptr };
static WNDPROC           g_match3d_orig_wndproc = nullptr;

// Last known client-space widget rect (updated on UI thread, converted to screen coords for viewer)
static std::atomic<int32_t> g_match3d_cli_x{ 0 };
static std::atomic<int32_t> g_match3d_cli_y{ 0 };
static std::atomic<int32_t> g_match3d_cli_w{ 0 };
static std::atomic<int32_t> g_match3d_cli_h{ 0 };
static std::atomic<uint8_t> g_match3d_is_vert{ 0u };
static std::atomic<uint32_t> g_match3d_last_launch_ms{ 0u };

// Zero-allocation per-tick kinematic tracker (static BSS, UI thread only)
// Holds EMA velocity across high-frequency GDI repaints where FM simulation tick hasn't stepped yet!
struct Match3DPrevSlot {
    uint32_t uid;
    float    x, y, z;
    float    ema_vx, ema_vy;
    uint64_t last_move_us;
    uint8_t  valid;
};

struct Match3DKinematicState {
    uint64_t        last_us;
    uint64_t        last_shm_write_us;
    uint32_t        tick_id;
    int32_t         prev_cur_slice;
    int32_t         prev_replay_cur;
    uint8_t         prev_raw_phase;
    uint8_t         has_prev_frame;
    float           ball_x, ball_y, ball_z;
    float           ball_vx, ball_vy, ball_vz;
    uint64_t        ball_last_move_us;
    uint8_t         ball_valid;
    uint8_t         prev_score_home;
    uint8_t         prev_score_away;
    uint8_t         has_prev_score;
    int32_t         prev_owner_slot;
    uint64_t        goal_celebrate_until_us;
    uint32_t        goal_event_flag;
    Match3DPrevSlot slots[FM3D_MAX_PLAYERS];
    Fm3dMatchFrame  last_published;
};

static Match3DKinematicState g_match3d_kin = {};
static Fm3dMatchFrame        g_match3d_work_frame = {};
static inline char pixel25d_plain_letter(wchar_t ch);
static void        pixel25d_reset_match_state();
static void        pixel25d_on_discontinuity();

// =============================================================================
// 1. Pure Mapping & Utility Helpers (Unit-Testable!)
// =============================================================================
static inline uint64_t match3d_now_us() {
    if (g_match3d_qpc_freq <= 0) {
        LARGE_INTEGER fq{};
        QueryPerformanceFrequency(&fq);
        g_match3d_qpc_freq = (fq.QuadPart > 0) ? fq.QuadPart : 1000000LL;
    }
    LARGE_INTEGER now{};
    QueryPerformanceCounter(&now);
    return static_cast<uint64_t>(now.QuadPart / g_match3d_qpc_freq * 1000000LL + now.QuadPart % g_match3d_qpc_freq * 1000000LL / g_match3d_qpc_freq);
}

static inline uint8_t match3d_doy_to_month(uint16_t doy, uint16_t year) {
    bool leap = ((year % 4u) == 0u && ((year % 100u) != 0u || (year % 400u) == 0u));
    static const uint16_t kCumNorm[12] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
    static const uint16_t kCumLeap[12] = { 0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335 };
    const uint16_t* cum = leap ? kCumLeap : kCumNorm;
    if (doy > 365u) doy = 365u;
    uint8_t m = 1u;
    for (int i = 11; i >= 0; --i) {
        if (doy >= cum[i]) { m = static_cast<uint8_t>(i + 1); break; }
    }
    return m;
}

// Authoritative weather & turf mapping (strictly preserving v41 summer-snow guard!)
static inline void match3d_map_weather_and_turf(
    bool wx_valid, int8_t fm_precip, int8_t fm_wind, int16_t temp_c, uint16_t pwp_pitch_cond,
    uint8_t* out_wx, uint8_t* out_wind, uint8_t* out_pitch_cond) {
    uint8_t wx = FM3D_WX_DRY;
    uint8_t wnd = 0u;
    uint8_t pc = FM3D_PITCH_GOOD;

    if (wx_valid) {
        if (fm_wind < 0) wnd = 0u;
        else if (fm_wind > 3) wnd = 3u;
        else wnd = static_cast<uint8_t>(fm_wind);

        switch (fm_precip) {
            case 2: wx = FM3D_WX_DRIZZLE; break;
            case 3: wx = FM3D_WX_RAIN; break;
            case 5: wx = FM3D_WX_HEAVY_RAIN; break;
            case 6: wx = (temp_c <= 4) ? FM3D_WX_SLEET : FM3D_WX_RAIN; break;
            case 7: wx = FM3D_WX_HAIL; break;
            case 8:
            case 9: wx = (temp_c <= 4) ? FM3D_WX_SNOW : FM3D_WX_RAIN; break;
            case 0:
            case 1:
            default:
                wx = (wnd >= 3u) ? FM3D_WX_GUSTY : FM3D_WX_DRY;
                break;
        }
    }

    // Verified PWP+0x68 pitch condition bitfield:
    //   NOTE: In FM 2006, 0x04 and 0x40 appear on 32C DRY summer matches! Never infer waterlogged/muddy
    //   solely from PWP+0x68 when authoritative MATCH_FIXTURE weather reports DRY (precip == 0 or 1)!
    bool dry_verified = (wx_valid && (fm_precip == 0 || fm_precip == 1));
    if (wx == FM3D_WX_SNOW || ((pwp_pitch_cond & 0x20u) != 0u && (!wx_valid || temp_c <= 4))) {
        pc = FM3D_PITCH_SNOWY;
    } else if (wx_valid && temp_c <= -1 && wx == FM3D_WX_DRY) {
        pc = FM3D_PITCH_FROZEN;
    } else if (wx == FM3D_WX_HEAVY_RAIN || (!dry_verified && (pwp_pitch_cond & 0x40u) != 0u)) {
        pc = FM3D_PITCH_WATERLOGGED;
    } else if (wx == FM3D_WX_RAIN || wx == FM3D_WX_SLEET || (!dry_verified && (pwp_pitch_cond & 0x10u) != 0u)) {
        pc = FM3D_PITCH_MUDDY;
    } else if ((pwp_pitch_cond & 0x08u) != 0u) {
        pc = FM3D_PITCH_WORN;
    } else if ((pwp_pitch_cond & 0x04u) != 0u) {
        pc = FM3D_PITCH_GOOD;
    } else {
        pc = FM3D_PITCH_PERFECT;
    }

    if (out_wx) *out_wx = wx;
    if (out_wind) *out_wind = wnd;
    if (out_pitch_cond) *out_pitch_cond = pc;
}

static inline uint32_t match3d_derive_shorts_rgba(uint32_t pri_rgba, uint32_t sec_rgba) {
    uint8_t pr = static_cast<uint8_t>((pri_rgba >> 24) & 0xFFu);
    uint8_t pg = static_cast<uint8_t>((pri_rgba >> 16) & 0xFFu);
    uint8_t pb = static_cast<uint8_t>((pri_rgba >> 8)  & 0xFFu);
    uint8_t sr = static_cast<uint8_t>((sec_rgba >> 24) & 0xFFu);
    uint8_t sg = static_cast<uint8_t>((sec_rgba >> 16) & 0xFFu);
    uint8_t sb = static_cast<uint8_t>((sec_rgba >> 8)  & 0xFFu);
    int diff = abs(static_cast<int>(pr) - static_cast<int>(sr)) +
               abs(static_cast<int>(pg) - static_cast<int>(sg)) +
               abs(static_cast<int>(pb) - static_cast<int>(sb));
    if (diff >= 110) {
        return fm3d_pack_rgba(sr, sg, sb, 255u);
    }
    int lum = (pr * 299 + pg * 587 + pb * 114) / 1000;
    return (lum > 155) ? fm3d_pack_rgba(26, 30, 38, 255) : fm3d_pack_rgba(240, 242, 246, 255);
}

static inline uint32_t match3d_contrast_number_rgba(uint32_t pri_rgba, uint32_t txt_rgba) {
    uint8_t pr = static_cast<uint8_t>((pri_rgba >> 24) & 0xFFu);
    uint8_t pg = static_cast<uint8_t>((pri_rgba >> 16) & 0xFFu);
    uint8_t pb = static_cast<uint8_t>((pri_rgba >> 8)  & 0xFFu);
    uint8_t tr = static_cast<uint8_t>((txt_rgba >> 24) & 0xFFu);
    uint8_t tg = static_cast<uint8_t>((txt_rgba >> 16) & 0xFFu);
    uint8_t tb = static_cast<uint8_t>((txt_rgba >> 8)  & 0xFFu);
    int pl = (pr * 299 + pg * 587 + pb * 114) / 1000;
    int tl = (tr * 299 + tg * 587 + tb * 114) / 1000;
    if (abs(pl - tl) < 75) {
        return (pl > 135) ? fm3d_pack_rgba(18, 22, 28, 255) : fm3d_pack_rgba(248, 250, 252, 255);
    }
    return fm3d_pack_rgba(tr, tg, tb, 255u);
}

static inline uint32_t match3d_fnv1a_player_uid(uint8_t team_side, uint8_t is_gk, uint8_t shirt_num,
                                                const char* short_name) {
    uint32_t h = 2166136261u;
    h = (h ^ team_side) * 16777619u;
    h = (h ^ is_gk)     * 16777619u;
    h = (h ^ shirt_num) * 16777619u;
    if (short_name) {
        for (int i = 0; i < 11 && short_name[i]; ++i) {
            h = (h ^ static_cast<uint8_t>(short_name[i])) * 16777619u;
        }
    }
    return (h == 0u) ? 1u : h;
}

static inline uint8_t match3d_parse_shirt_num(const wchar_t* s) {
    if (!s || !s[0]) return 0u;
    int v = 0;
    for (int i = 0; i < 3 && s[i]; ++i) {
        if (s[i] >= L'0' && s[i] <= L'9') {
            v = v * 10 + static_cast<int>(s[i] - L'0');
        } else {
            break;
        }
    }
    if (v < 0) v = 0;
    if (v > 99) v = 99;
    return static_cast<uint8_t>(v);
}

static inline void match3d_wstr_to_ascii10(const wchar_t* src, char dst[10]) {
    int out = 0;
    if (src) {
        for (int i = 0; src[i] && out < 9; ++i) {
            wchar_t ch = src[i];
            if (ch >= 32 && ch < 127) {
                dst[out++] = static_cast<char>(ch);
            } else if (ch >= 0xC0) {
                dst[out++] = pixel25d_plain_letter(ch);
            }
        }
    }
    dst[out] = '\0';
}

// Pure binary-verified extractor: reads real DB UID, primary/second nation UID,
// height_cm & weight_kg from MATCH_PLAYER -> PERSON* -> ACTUAL_PLAYER* (v48).
// Safe defaults (180 cm / 76 kg / nation 0) are guaranteed if any pointer/field is missing.
static inline void match3d_read_match_player_bio(const uint8_t* mp, Fm3dPlayer* pl) {
    if (!mp || !pl) return;
    pl->height_cm        = 180u;
    pl->weight_kg        = 76u;
    pl->nation_id        = 0u;
    pl->second_nation_id = 0u;

    uintptr_t mp_vt = *reinterpret_cast<const uintptr_t*>(mp);
    if (mp_vt != VA_M3D_MATCH_PLAYER_VTBL && mp_vt != VA_M3D_GAME_MATCH_PLAYER_VTBL) return;

    // Pixel 2.5D v2.3: 1-bit live captain flag in Fm3dPlayer::role_flags (bit 5 = 0x20, zero SHM ABI change).
    // mp + 0x914 = player slot index in match team; mp + 0xF28 -> match team block, +0x8D = current captain slot.
    if (const uint8_t* ts = *reinterpret_cast<const uint8_t* const*>(mp + 0xF28);
        hd2d_ptr_plausible(ts) && ts[0x8D] == mp[0x914]) {
        pl->role_flags |= 0x20u;
    }

    int32_t real_uid = *reinterpret_cast<const int32_t*>(mp + 0x0C);
    if (real_uid > 0) {
        pl->uid = static_cast<uint32_t>(real_uid);
    }
    int32_t nat1 = *reinterpret_cast<const int32_t*>(mp + 0x390);
    if (nat1 > 0) {
        pl->nation_id = static_cast<uint32_t>(nat1);
    }
    int32_t nat2 = *reinterpret_cast<const int32_t*>(mp + 0x394);
    if (nat2 > 0) {
        pl->second_nation_id = static_cast<uint32_t>(nat2);
    }

    const uint8_t* person_ptr = *reinterpret_cast<const uint8_t* const*>(mp + 0x868);
    if (!hd2d_ptr_plausible(person_ptr)) return;

    uintptr_t pvt = *reinterpret_cast<const uintptr_t*>(person_ptr);
    const uint8_t* ap = nullptr;
    if (pvt == VA_M3D_ACTUAL_PLAYER_PERSON_VT) {
        const uint8_t* cand = person_ptr - 0xCC;
        if (hd2d_ptr_plausible(cand) && *reinterpret_cast<const uintptr_t*>(cand) == VA_M3D_ACTUAL_PLAYER_VTBL) {
            ap = cand;
        }
    } else if (pvt == VA_M3D_ACT_PL_NONPL_PERSON_VT) {
        const uint8_t* cand = person_ptr - 0x114;
        if (hd2d_ptr_plausible(cand) && *reinterpret_cast<const uintptr_t*>(cand) == VA_M3D_ACT_PL_NONPL_VTBL) {
            ap = cand;
        }
    }
    if (!ap) return;

    uint16_t raw_w = *reinterpret_cast<const uint16_t*>(ap + 0x92);
    uint16_t raw_h = *reinterpret_cast<const uint16_t*>(ap + 0x94);
    if (raw_h >= 150u && raw_h <= 215u) {
        pl->height_cm = static_cast<uint8_t>(raw_h);
    }
    if (raw_w >= 48u && raw_w <= 125u) {
        pl->weight_kg = static_cast<uint8_t>(raw_w);
    } else if (pl->height_cm != 180u) {
        // Height known but weight not lazily materialized yet -> BMI-neutral proportional weight
        float hm = static_cast<float>(pl->height_cm) * 0.01f;
        int est_w = static_cast<int>(hm * hm * 23.2f + 0.5f);
        if (est_w < 54) est_w = 54;
        if (est_w > 115) est_w = 115;
        pl->weight_kg = static_cast<uint8_t>(est_w);
    }
}

#include "pixel25d_mode.h"

// =============================================================================
// 2. INI Config, Pure [3DViewer] Selector/Debounce, SHM & Auto-Fallback Launcher
// =============================================================================
static inline Match3DEngineMode match3d_parse_engine_mode_pure(const char* s) {
    if (!s || !s[0]) return M3D_ENG_AUTO;
    if (_stricmp(s, "godot") == 0) return M3D_ENG_GODOT;
    if (_stricmp(s, "dx11") == 0)  return M3D_ENG_DX11;
    return M3D_ENG_AUTO;
}

static inline const char* match3d_engine_mode_name(Match3DEngineMode m) {
    if (m == M3D_ENG_GODOT) return "godot";
    if (m == M3D_ENG_DX11)  return "dx11";
    return "auto";
}

static inline void match3d_sanitize_preset_pure(const char* raw, char out[32]) {
    if (raw && _stricmp(raw, "High") == 0)             strcpy(out, "High");
    else if (raw && _stricmp(raw, "Performance") == 0) strcpy(out, "Performance");
    else                                               strcpy(out, "Balanced");
}

// Pure engine & binary selector (100% unit-testable!):
//   - auto  : Godot (bridge + fm3d_godot\fm3d_godot.exe) if available and not failed -> else DX11 fallback -> else legacy viewer_exe
//   - godot : Godot if available -> else NONE (never silently overrides explicit godot request unless auto)
//   - dx11  : fm2006_3d_viewer_dx11.exe if present -> else legacy viewer_exe if no fm3d_godot folder
static inline Match3DBinaryPick match3d_select_viewer_binary_pure(
    Match3DEngineMode mode,
    bool has_viewer_exe,
    bool has_godot_runtime,
    bool has_dx11_exe,
    bool godot_failed_session) {
    bool godot_ready = has_viewer_exe && has_godot_runtime && !godot_failed_session;
    if (mode == M3D_ENG_DX11) {
        if (has_dx11_exe) return M3D_PICK_DX11;
        if (has_viewer_exe && !has_godot_runtime) return M3D_PICK_LEGACY_EXE;
        return M3D_PICK_NONE;
    }
    if (mode == M3D_ENG_GODOT) {
        if (has_viewer_exe && has_godot_runtime) return M3D_PICK_GODOT;
        return M3D_PICK_NONE;
    }
    // M3D_ENG_AUTO: prefer Godot PES6 3D, transparently fall back to DX11!
    if (godot_ready) return M3D_PICK_GODOT;
    if (has_dx11_exe) return M3D_PICK_DX11;
    if (has_viewer_exe && !has_godot_runtime) return M3D_PICK_LEGACY_EXE;
    return M3D_PICK_NONE;
}

// Pure F10 cold-start debounce guard: prevents an accidental 2nd F10 within
// Viewer3DStartupDebounceMs (default 10000 ms for Godot ~7.7s cold start) while
// the 3D viewer is still warming up from aborting launch.
// Releases IMMEDIATELY as soon as the viewer renders its first frame OR child exits/errors!
static inline bool match3d_should_debounce_f10_pure(
    bool cur_user_pref, uint32_t now_ms, uint32_t launch_ms,
    uint32_t debounce_ms, bool viewer_rendering, bool child_exited_or_error = false) {
    if (!cur_user_pref) return false;         // turning ON is always immediate
    if (viewer_rendering) return false;       // first frame rendered -> immediate toggle OFF
    if (child_exited_or_error) return false;  // child exited/errored -> release debounce immediately
    if (debounce_ms == 0u || launch_ms == 0u) return false;
    uint32_t elapsed = now_ms - launch_ms;
    return (elapsed < debounce_ms);
}

static void match3d_load_ini_config() {
    g_match3d_cfg.enabled             = true;
    g_match3d_cfg.auto_launch         = true;
    wcscpy(g_match3d_cfg.viewer_exe,        L"fm2006_3d_viewer.exe");
    wcscpy(g_match3d_cfg.dx11_fallback_exe, L"fm2006_3d_viewer_dx11.exe");
    g_match3d_cfg.engine_mode         = M3D_ENG_AUTO;
    strcpy(g_match3d_cfg.preset, "Balanced");
    g_match3d_cfg.startup_debounce_ms = 10000u;

    char env_buf[16];
    if (GetEnvironmentVariableA("FM2006_NO_3D_VIEWER", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        g_match3d_cfg.enabled = false;
        return;
    }

    HMODULE hm = nullptr;
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCSTR>(&match3d_load_ini_config), &hm) || !hm) {
        return;
    }
    DWORD wn = GetModuleFileNameW(hm, g_match3d_dll_dir, MAX_PATH);
    if (wn > 0 && wn < MAX_PATH - 32) {
        wchar_t* sl = wcsrchr(g_match3d_dll_dir, L'\\');
        if (sl) *(sl + 1) = L'\0';
        else g_match3d_dll_dir[0] = L'\0';
    }

    char ini_path[MAX_PATH];
    DWORD an = GetModuleFileNameA(hm, ini_path, MAX_PATH);
    if (an == 0 || an >= MAX_PATH - 24) return;
    char* slash = strrchr(ini_path, '\\');
    if (!slash) return;
    strcpy(slash + 1, "fm2006_speedup.ini");

    pixel25d_load_ini(ini_path);
    UINT en = GetPrivateProfileIntA("Match3D", "enabled",     1, ini_path);
    UINT al = GetPrivateProfileIntA("Match3D", "auto_launch", 1, ini_path);
    g_match3d_cfg.enabled     = (en != 0u);
    g_match3d_cfg.auto_launch = (al != 0u);

    char exe_a[128] = {};
    DWORD en_len = GetPrivateProfileStringA("Match3D", "viewer_exe", "fm2006_3d_viewer.exe",
                                            exe_a, sizeof(exe_a), ini_path);
    if (en_len > 0 && en_len < 120) {
        MultiByteToWideChar(CP_UTF8, 0, exe_a, -1, g_match3d_cfg.viewer_exe, 128);
        g_match3d_cfg.viewer_exe[127] = L'\0';
    }

    // v0.3.0 [3DViewer] Plug-and-Play Engine, Preset & Startup Debounce settings
    char eng_a[32] = {};
    GetPrivateProfileStringA("3DViewer", "Viewer3DEngine", "auto", eng_a, sizeof(eng_a), ini_path);
    g_match3d_cfg.engine_mode = match3d_parse_engine_mode_pure(eng_a);

    char pre_a[32] = {};
    GetPrivateProfileStringA("3DViewer", "Viewer3DPreset", "Balanced", pre_a, sizeof(pre_a), ini_path);
    match3d_sanitize_preset_pure(pre_a, g_match3d_cfg.preset);

    UINT deb = GetPrivateProfileIntA("3DViewer", "Viewer3DStartupDebounceMs", 10000, ini_path);
    if (deb > 20000u) deb = 20000u;
    g_match3d_cfg.startup_debounce_ms = static_cast<uint32_t>(deb);
}

static bool match3d_refresh_dll_dir(wchar_t out_dir[MAX_PATH]) {
    if (out_dir) out_dir[0] = L'\0';
    wchar_t mod_path[MAX_PATH] = {};
    HMODULE hm = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&match3d_refresh_dll_dir), &hm) && hm) {
        DWORD wn = GetModuleFileNameW(hm, mod_path, MAX_PATH);
        if (wn > 0 && wn < MAX_PATH - 32) {
            wchar_t* sl = wcsrchr(mod_path, L'\\');
            if (sl) {
                *(sl + 1) = L'\0';
                wcscpy(g_match3d_dll_dir, mod_path);
            }
        }
    }
    if (!g_match3d_dll_dir[0]) return false;
    if (out_dir) wcscpy(out_dir, g_match3d_dll_dir);
    return true;
}

static bool match3d_join_rel_path(const wchar_t* dir, const wchar_t* rel, wchar_t out_path[MAX_PATH]) {
    out_path[0] = L'\0';
    if (!dir || !dir[0] || !rel || !rel[0]) return false;
    if (wcslen(dir) + wcslen(rel) + 2 >= MAX_PATH) return false;
    wcscpy(out_path, dir);
    wcscat(out_path, rel);
    return true;
}

static inline bool match3d_file_exists_w(const wchar_t* p) {
    if (!p || !p[0]) return false;
    DWORD a = GetFileAttributesW(p);
    return (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) == 0u);
}

static bool match3d_build_viewer_exe_path(wchar_t out_path[MAX_PATH], wchar_t out_dir[MAX_PATH]) {
    out_path[0] = L'\0';
    if (out_dir) out_dir[0] = L'\0';
    if (!match3d_refresh_dll_dir(out_dir)) return false;
    return match3d_join_rel_path(g_match3d_dll_dir, g_match3d_cfg.viewer_exe, out_path);
}

static bool match3d_ensure_shm() {
    if (g_match3d_shm_view) return true;
    HANDLE h = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE,
                                  0, static_cast<DWORD>(sizeof(Fm3dSharedMemory)), FM3D_SHM_NAME);
    if (!h) {
        log_newgame_diag("MATCH3D_SHM: CreateFileMappingW FAILED err=%lu", static_cast<unsigned long>(GetLastError()));
        return false;
    }
    bool existed = (GetLastError() == ERROR_ALREADY_EXISTS);
    void* view = MapViewOfFile(h, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(Fm3dSharedMemory));
    if (!view) {
        DWORD err = GetLastError();
        CloseHandle(h);
        log_newgame_diag("MATCH3D_SHM: MapViewOfFile FAILED err=%lu", static_cast<unsigned long>(err));
        return false;
    }
    auto* shm = reinterpret_cast<Fm3dSharedMemory*>(view);
    fm3d_shm_init_header(shm, static_cast<uint32_t>(GetCurrentProcessId()));
    g_match3d_shm_handle = h;
    g_match3d_shm_view   = shm;
    log_newgame_diag("MATCH3D_SHM: opened OK (existed=%d view=%p size=%u)",
                     existed ? 1 : 0, view, static_cast<unsigned>(sizeof(Fm3dSharedMemory)));
    return true;
}

static bool match3d_is_viewer_running() {
    HANDLE hm = OpenMutexW(SYNCHRONIZE, FALSE, FM3D_VIEWER_MUTEX_NAME);
    if (hm) {
        CloseHandle(hm);
        return true;
    }
    return false;
}

static void match3d_close_child_handle() {
    if (g_match3d_child_proc) {
        CloseHandle(g_match3d_child_proc);
        g_match3d_child_proc = nullptr;
    }
}

static bool match3d_spawn_viewer_binary(const wchar_t* exe_path, const wchar_t* exe_dir, bool is_godot) {
    wchar_t cmd_line[MAX_PATH + 96] = {};
    if (is_godot) {
        wchar_t wpreset[32] = {};
        MultiByteToWideChar(CP_UTF8, 0, g_match3d_cfg.preset, -1, wpreset, 32);
        _snwprintf(cmd_line, MAX_PATH + 95, L"\"%ls\" --attach --preset %ls", exe_path, wpreset);
    } else {
        _snwprintf(cmd_line, MAX_PATH + 95, L"\"%ls\" --attach", exe_path);
    }

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    BOOL ok = CreateProcessW(
        exe_path, cmd_line, nullptr, nullptr, FALSE,
        CREATE_NO_WINDOW | NORMAL_PRIORITY_CLASS,
        nullptr, (exe_dir && exe_dir[0]) ? exe_dir : nullptr,
        &si, &pi);
    if (!ok) {
        log_newgame_diag("MATCH3D_LAUNCH: CreateProcessW FAILED err=%lu engine=%s path=%ls",
                         static_cast<unsigned long>(GetLastError()), is_godot ? "godot" : "dx11", exe_path);
        return false;
    }
    match3d_close_child_handle();
    g_px25_3d_covers.store(!g_px25_starting, std::memory_order_release);
    g_match3d_child_proc = pi.hProcess;
    g_match3d_child_is_godot.store(is_godot, std::memory_order_release);
    g_match3d_child_ever_rendered.store(false, std::memory_order_release);
    g_match3d_child_start_ms.store(GetTickCount(), std::memory_order_release);
    CloseHandle(pi.hThread);
    log_newgame_diag("MATCH3D_LAUNCH: CreateProcessW OK pid=%lu engine=%s preset=%s path=%ls",
                     static_cast<unsigned long>(pi.dwProcessId),
                     is_godot ? "godot" : "dx11", g_match3d_cfg.preset, exe_path);
    return true;
}

static void match3d_launch_viewer_if_needed() {
    wchar_t exe_dir[MAX_PATH]   = {};
    wchar_t main_exe[MAX_PATH]  = {};
    wchar_t dx11_exe[MAX_PATH]  = {};
    wchar_t godot_rt[MAX_PATH]  = {};

    if (!match3d_refresh_dll_dir(exe_dir)) {
        log_newgame_diag("MATCH3D_LAUNCH: failed to resolve DLL directory");
        return;
    }
    match3d_join_rel_path(exe_dir, g_match3d_cfg.viewer_exe, main_exe);
    match3d_join_rel_path(exe_dir, g_match3d_cfg.dx11_fallback_exe, dx11_exe);
    match3d_join_rel_path(exe_dir, L"fm3d_godot\\fm3d_godot.exe", godot_rt);

    if (!g_match3d_cfg.auto_launch) {
        log_newgame_diag("MATCH3D_LAUNCH: skipped (auto_launch=0, dir=%ls)", exe_dir);
        return;
    }
    if (match3d_is_viewer_running()) {
        log_newgame_diag("MATCH3D_LAUNCH: viewer already running (mutex active)");
        return;
    }

    uint32_t now_ms  = GetTickCount();
    uint32_t prev_ms = g_match3d_last_launch_ms.load(std::memory_order_relaxed);
    if (prev_ms != 0u && (now_ms - prev_ms) < 1500u) return;
    g_match3d_last_launch_ms.store(now_ms, std::memory_order_relaxed);

    if (pixel25d_launch(exe_dir)) return;

    bool has_main  = match3d_file_exists_w(main_exe);
    bool has_godot = match3d_file_exists_w(godot_rt);
    bool has_dx11  = match3d_file_exists_w(dx11_exe);
    bool g_failed  = g_match3d_godot_failed.load(std::memory_order_acquire);

    Match3DBinaryPick pick = match3d_select_viewer_binary_pure(
        g_match3d_cfg.engine_mode, has_main, has_godot, has_dx11, g_failed);

    if (pick == M3D_PICK_GODOT) {
        if (match3d_spawn_viewer_binary(main_exe, exe_dir, true)) return;
        // Transparent automatic fallback on CreateProcess failure in auto mode!
        if (g_match3d_cfg.engine_mode == M3D_ENG_AUTO && has_dx11) {
            g_match3d_godot_failed.store(true, std::memory_order_release);
            log_newgame_diag("MATCH3D_FALLBACK: Godot bridge launch failed -> falling back automatically to DX11 (%ls)", dx11_exe);
            match3d_spawn_viewer_binary(dx11_exe, exe_dir, false);
        }
        return;
    }
    if (pick == M3D_PICK_DX11) {
        if (g_match3d_cfg.engine_mode == M3D_ENG_AUTO && !has_godot && !g_failed) {
            log_newgame_diag("MATCH3D_FALLBACK: fm3d_godot runtime missing -> using DX11 fallback (%ls)", dx11_exe);
        }
        match3d_spawn_viewer_binary(dx11_exe, exe_dir, false);
        return;
    }
    if (pick == M3D_PICK_LEGACY_EXE) {
        match3d_spawn_viewer_binary(main_exe, exe_dir, false);
        return;
    }
    log_newgame_diag("MATCH3D_LAUNCH: no 3D viewer binary found (engine=%s main=%d godot=%d dx11=%d)",
                     match3d_engine_mode_name(g_match3d_cfg.engine_mode),
                     has_main ? 1 : 0, has_godot ? 1 : 0, has_dx11 ? 1 : 0);
}

static inline bool match3d_is_configured() {
    return g_match3d_cfg.enabled;
}

static inline bool match3d_is_active() {
    return g_match3d_cfg.enabled &&
           !g_match3d_fault_disabled.load(std::memory_order_acquire) &&
           g_match3d_enabled_f10.load(std::memory_order_acquire) &&
           g_px25_3d_covers.load(std::memory_order_acquire);
}

static inline bool match3d_viewer_is_rendering() {
    if (!match3d_is_active() || !g_match3d_shm_view) return false;
    uint32_t vstat = fm3d_atomic_load_u32(&g_match3d_shm_view->viewer_status);
    uint32_t vfps  = fm3d_atomic_load_u32(&g_match3d_shm_view->viewer_fps_x10);
    return (vstat == FM3D_VSTAT_RENDERING || vfps > 0u);
}

// True whenever ANY external F10 viewer (Pixel 2.5D OR 3D) is enabled and requires live 60 Hz telemetry!
// Critical fix for post-Goal-#1 / Goal-#2+ 4 Hz starvation in Pixel 2.5D (where g_px25_3d_covers == false).
static inline bool match3d_telemetry_wanted() {
    return g_match3d_cfg.enabled &&
           !g_match3d_fault_disabled.load(std::memory_order_acquire) &&
           g_match3d_user_pref.load(std::memory_order_acquire);
}

// True specifically while external Pixel 2.5D viewer is actively rendering over the pitch rectangle
// (allows skipping redundant hidden Direct2D GPU presents and 108-139ms GDI bg rebuilds underneath it!).
static inline bool pixel25d_is_actively_covering() {
    if (!g_match3d_cfg.enabled || g_match3d_fault_disabled.load(std::memory_order_acquire)) return false;
    if (g_px25_3d_covers.load(std::memory_order_acquire)) return false;
    if (!g_match3d_enabled_f10.load(std::memory_order_acquire) || !pixel25d_wanted()) return false;
    if (!g_match3d_shm_view) return false;
    uint32_t vstat = fm3d_atomic_load_u32(&g_match3d_shm_view->viewer_status);
    uint32_t vfps  = fm3d_atomic_load_u32(&g_match3d_shm_view->viewer_fps_x10);
    return (vstat == FM3D_VSTAT_RENDERING && vfps > 0u);
}

static inline bool match3d_child_exited_or_errored() {
    if (g_match3d_shm_view &&
        fm3d_atomic_load_u32(&g_match3d_shm_view->viewer_status) == FM3D_VSTAT_ERROR) {
        return true;
    }
    if (g_match3d_child_proc && WaitForSingleObject(g_match3d_child_proc, 0) == WAIT_OBJECT_0) {
        return true;
    }
    return false;
}

static inline bool match3d_is_fg_owned_by_game(HWND gw, HWND fg) {
    if (!gw) return false;
    if (!fg || fg == gw) return true;
    if (g_hd2d_api.GetWindowThreadProcessId) {
        DWORD fg_pid = 0;
        g_hd2d_api.GetWindowThreadProcessId(fg, &fg_pid);
        if (fg_pid == GetCurrentProcessId()) return true;
        if (g_match3d_shm_view) {
            uint32_t vpid = fm3d_atomic_load_u32(&g_match3d_shm_view->viewer_pid);
            if (vpid != 0u && fg_pid == vpid) return true;
        }
    }
    return false;
}

static void match3d_fill_viewport(Fm3dViewport* vp, bool viewer_on) {
    memset(vp, 0, sizeof(*vp));
    vp->game_pid       = static_cast<uint32_t>(GetCurrentProcessId());
    vp->viewer_enabled = viewer_on ? 1u : 0u;
    vp->is_vertical    = g_match3d_is_vert.load(std::memory_order_relaxed);

    HWND gw = hd2d_get_game_hwnd();
    vp->game_hwnd = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(gw));
    if (!gw) return;

    bool iconic = (g_hd2d_api.IsIconic && g_hd2d_api.IsIconic(gw));
    bool vis    = (!g_hd2d_api.IsWindowVisible || g_hd2d_api.IsWindowVisible(gw));
    HWND fg     = g_hd2d_api.GetForegroundWindow ? g_hd2d_api.GetForegroundWindow() : gw;
    bool active = (vis && !iconic && match3d_is_fg_owned_by_game(gw, fg));
    vp->window_active = active ? 1u : 0u;

    int32_t cx = g_match3d_cli_x.load(std::memory_order_relaxed);
    int32_t cy = g_match3d_cli_y.load(std::memory_order_relaxed);
    int32_t cw = g_match3d_cli_w.load(std::memory_order_relaxed);
    int32_t ch = g_match3d_cli_h.load(std::memory_order_relaxed);
    if (cw < 180 || ch < 120) return;

    POINT pt0{ cx, cy };
    POINT pt1{ cx + cw, cy + ch };
    if (g_hd2d_api.ClientToScreen) {
        g_hd2d_api.ClientToScreen(gw, &pt0);
        g_hd2d_api.ClientToScreen(gw, &pt1);
    }
    vp->left   = static_cast<int32_t>(pt0.x);
    vp->top    = static_cast<int32_t>(pt0.y);
    vp->right  = static_cast<int32_t>(pt1.x);
    vp->bottom = static_cast<int32_t>(pt1.y);
}

// Internal helper: apply effective live visibility without wiping persistent user_pref!
static void match3d_apply_live_state(bool enable, const char* reason, bool update_user_pref) {
    if (update_user_pref) {
        g_match3d_user_pref.store(enable, std::memory_order_release);
    }
    bool prev = g_match3d_enabled_f10.exchange(enable, std::memory_order_acq_rel);
    if (enable) {
        if (!match3d_ensure_shm()) {
            g_match3d_enabled_f10.store(false, std::memory_order_release);
            if (update_user_pref) g_match3d_user_pref.store(false, std::memory_order_release);
            log_newgame_diag("MATCH3D: SHM creation failed -> staying in 2D");
            return;
        }
        g_match3d_shm_view->game_heartbeat_us = match3d_now_us();
        fm3d_atomic_store_u32(&g_match3d_shm_view->game_window_active, 1u);
        fm3d_atomic_store_u32(&g_match3d_shm_view->viewer_enabled, 1u);
        match3d_launch_viewer_if_needed();
        HWND ov = g_hd2d_overlay_hwnd.load(std::memory_order_acquire);
        if (ov && g_hd2d_api.ShowWindowAsync && g_px25_3d_covers.load(std::memory_order_acquire)) {
            g_hd2d_api.ShowWindowAsync(ov, SW_HIDE);
        }
        HWND gw = g_hd2d_game_hwnd.load(std::memory_order_acquire);
        if (gw && g_hd2d_api.InvalidateRect) {
            g_hd2d_api.InvalidateRect(gw, nullptr, FALSE);
        }
        if (!prev) {
            log_newgame_diag("MATCH3D: 3D Match Viewer ON (%s, pref=%d)",
                             reason ? reason : "toggle", g_match3d_user_pref.load(std::memory_order_relaxed) ? 1 : 0);
        }
    } else {
        if (g_match3d_shm_view) {
            fm3d_atomic_store_u32(&g_match3d_shm_view->viewer_enabled, 0u);
            g_match3d_shm_view->game_heartbeat_us = match3d_now_us();
        }
        HWND gw = g_hd2d_game_hwnd.load(std::memory_order_acquire);
        HWND ov = g_hd2d_overlay_hwnd.load(std::memory_order_acquire);
        if (g_hd2d_cfg.enabled && g_hd2d_user_enabled.load(std::memory_order_acquire) &&
            g_hd2d_pitch_visible.load(std::memory_order_acquire) &&
            !g_match3d_user_pref.load(std::memory_order_acquire) &&
            ov && g_hd2d_api.ShowWindowAsync) {
            g_hd2d_api.ShowWindowAsync(ov, SW_SHOWNA);
        } else if (gw && g_hd2d_api.InvalidateRect) {
            g_hd2d_api.InvalidateRect(gw, nullptr, FALSE);
        }
        if (prev) {
            log_newgame_diag("MATCH3D: 3D Match Viewer %s (%s, pref=%d)",
                             g_match3d_user_pref.load(std::memory_order_relaxed) ? "SUSPENDED" : "OFF",
                             reason ? reason : "toggle",
                             g_match3d_user_pref.load(std::memory_order_relaxed) ? 1 : 0);
        }
    }
}

static void match3d_set_enabled(bool enable, const char* reason) {
    match3d_apply_live_state(enable, reason, true);
}

// Temporarily hides 3D overlay during Pause sub-panels / Tactics / Highlight gaps
// WITHOUT clearing `g_match3d_user_pref`, so 3D resumes seamlessly on unpause!
static void match3d_on_pitch_hidden(const char* reason) {
    g_match3d_pitch_vis.store(false, std::memory_order_release);
    if (g_match3d_enabled_f10.load(std::memory_order_acquire)) {
        match3d_apply_live_state(false, reason ? reason : "pitch_hidden", false);
    }
}

static void match3d_on_leave_match() {
    g_match3d_in_match.store(false, std::memory_order_release);
    g_match3d_pitch_vis.store(false, std::memory_order_release);
    g_hdb_any_match_active.store(false, std::memory_order_release);
    if (g_match3d_enabled_f10.load(std::memory_order_acquire)) {
        match3d_apply_live_state(false, "leave_match_suspend", false);
    }
    memset(&g_match3d_kin, 0, sizeof(g_match3d_kin));
    g_match3d_kin.prev_cur_slice  = -1;
    g_match3d_kin.prev_replay_cur = -1;
    pixel25d_reset_match_state();
}

// =============================================================================
// 3. VEH-Guarded Zero-Allocation Telemetry Extractor (Binary-Verified Offsets!)
// =============================================================================
struct Match3DExtractArgs {
    const void*     pwp;
    const void*     mc;
    Fm3dMatchFrame* dst;
    bool            ok;
    bool            widget_visible;
    int32_t         cur_slice;
    int32_t         replay_cur;
};

static void __cdecl match3d_extract_inner(void* varg) {
    auto* a = reinterpret_cast<Match3DExtractArgs*>(varg);
    a->ok = false;
    a->widget_visible = false;
    a->cur_slice = -1;
    a->replay_cur = -1;
    if (!hd2d_ptr_plausible(a->pwp) || !a->dst) return;

    const uint8_t* p = reinterpret_cast<const uint8_t*>(a->pwp);
    uintptr_t pvt = *reinterpret_cast<const uintptr_t*>(p);
    if (pvt != VA_PWP_VTBL) return;

    uint8_t vis_flags = *(p + 0x20);
    a->widget_visible = ((vis_flags & 0x02u) != 0u);
    if (!a->widget_visible) return;

    int16_t wx = *reinterpret_cast<const int16_t*>(p + 0x28);
    int16_t wy = *reinterpret_cast<const int16_t*>(p + 0x2A);
    int16_t ww = *reinterpret_cast<const int16_t*>(p + 0x2C);
    int16_t wh = *reinterpret_cast<const int16_t*>(p + 0x2E);
    if (ww < 180 || wh < 120 || ww > 7680 || wh > 4320) return;

    int real_x = wx, real_y = wy, real_w = ww, real_h = wh;
    display_map_overlay_rect(wx, wy, ww, wh, &real_x, &real_y, &real_w, &real_h);
    g_match3d_cli_x.store(real_x, std::memory_order_relaxed);
    g_match3d_cli_y.store(real_y, std::memory_order_relaxed);
    g_match3d_cli_w.store(real_w, std::memory_order_relaxed);
    g_match3d_cli_h.store(real_h, std::memory_order_relaxed);
    uint8_t is_vert = (*(p + 0x66) & 0x01u) ? 1u : 0u;
    g_match3d_is_vert.store(is_vert, std::memory_order_relaxed);

    Fm3dMatchFrame* f = a->dst;
    memset(f, 0, sizeof(*f));
    f->timestamp_us = match3d_now_us();

    double world_len = *reinterpret_cast<const double*>(p + 0xC28);
    double world_wid = *reinterpret_cast<const double*>(p + 0xC30);
    if (!(world_len > 200.0 && world_len < 3000.0)) world_len = 1100.0;
    if (!(world_wid > 150.0 && world_wid < 2500.0)) world_wid = 750.0;

    float pitch_len_m = static_cast<float>(world_len * 0.1);
    float pitch_wid_m = static_cast<float>(world_wid * 0.1);
    if (pitch_len_m < 90.0f)  pitch_len_m = 90.0f;
    if (pitch_len_m > 120.0f) pitch_len_m = 120.0f;
    if (pitch_wid_m < 45.0f)  pitch_wid_m = 45.0f;
    if (pitch_wid_m > 90.0f)  pitch_wid_m = 90.0f;
    f->pitch_length_m = pitch_len_m;
    f->pitch_width_m  = pitch_wid_m;

    uint16_t pwp_pitch_cond = *reinterpret_cast<const uint16_t*>(p + 0x68);
    uint32_t stad_flags = FM3D_STAD_FLOODLIGHTS;
    if ((*(p + 0x64) & 0x01u) != 0u) stad_flags |= FM3D_STAD_HIDE_GOALS;

    // Safe defaults before reading optional MATCH_CONTROLLER chain
    f->match_phase      = FM3D_PHASE_LIVE;
    f->stadium_capacity = 25000u;
    f->attendance       = 18500u;
    f->away_attendance  = 1480u;
    f->temperature_c    = 16;
    f->kickoff_hour     = 15u;
    f->month            = 9u;
    f->wind_dir_rad     = 0.45f;

    bool   wx_valid    = false;
    int8_t fm_wind     = 0;
    int8_t fm_precip   = 0;
    int8_t fm_temp_c   = 16;

    // Verified MATCH_CONTROLLER -> MATCH_INFO -> MATCH_FIXTURE -> FIXTURE_CORE -> STADIUM chain
    if (hd2d_ptr_plausible(a->mc)) {
        const uint8_t* mc = reinterpret_cast<const uint8_t*>(a->mc);
        int32_t replay_cur = *reinterpret_cast<const int32_t*>(mc + 0xDBC);
        a->replay_cur = replay_cur;
        if (replay_cur != -1 && replay_cur != 1000000 && replay_cur >= 0 && replay_cur < 1000000) {
            f->match_phase = FM3D_PHASE_REPLAY;
        }
        const uint8_t* mi = *reinterpret_cast<const uint8_t* const*>(mc + 0x38);
        if (hd2d_ptr_plausible(mi)) {
            int32_t raw_clk = *reinterpret_cast<const int32_t*>(mi + 0xC8);
            a->cur_slice = raw_clk;
            pixel25d_remember_strips(mi);
            const double shown = static_cast<double>(*reinterpret_cast<const int32_t*>(mi + 0xC4)) * *reinterpret_cast<const double*>(mi + 0xAB330) * 0.125;
            if (shown >= 0.0 && shown < 8400.0) {
                f->match_clock_sec = static_cast<uint32_t>(shown);
            } else if (raw_clk >= 0 && raw_clk < 40000) {
                f->match_clock_sec = static_cast<uint32_t>(raw_clk / 4);
            }
            int32_t play_state = *reinterpret_cast<const int32_t*>(mc + 0x10);
            if ((play_state == 3 || play_state == 5) && f->match_phase == FM3D_PHASE_LIVE) {
                f->match_phase = FM3D_PHASE_PAUSED;
            }
            const uint8_t* fx = *reinterpret_cast<const uint8_t* const*>(mi + 0xA8);
            if (hd2d_ptr_plausible(fx)) {
                int8_t wnd = *reinterpret_cast<const int8_t*>(fx + 0xD60);
                int8_t prc = *reinterpret_cast<const int8_t*>(fx + 0xD61);
                int8_t tc  = *reinterpret_cast<const int8_t*>(fx + 0xD62);
                if (wnd >= 0 && wnd <= 4 && prc >= 0 && prc <= 9 && tc >= -35 && tc <= 55) {
                    wx_valid         = true;
                    fm_wind          = wnd;
                    fm_precip        = prc;
                    fm_temp_c        = tc;
                    f->temperature_c = static_cast<int16_t>(tc);
                    f->context_flags |= FM3D_CTX_WX_VALID;
                }
                const uint8_t* fcore = *reinterpret_cast<const uint8_t* const*>(fx + 0x08);
                if (hd2d_ptr_plausible(fcore)) {
                    uintptr_t fvt = *reinterpret_cast<const uintptr_t*>(fcore);
                    if (fvt == VA_M3D_FIXTURE_CORE_VTBL) {
                        int8_t sh = *reinterpret_cast<const int8_t*>(fcore + 0x88);
                        int8_t sa = *reinterpret_cast<const int8_t*>(fcore + 0x8E);
                        if (sh >= 0 && sh <= 40 && sa >= 0 && sa <= 40) {
                            f->score_home = static_cast<uint8_t>(sh);
                            f->score_away = static_cast<uint8_t>(sa);
                            f->context_flags |= FM3D_CTX_SCORE_VALID;
                        }
                        uintptr_t dtvt = *reinterpret_cast<const uintptr_t*>(fcore + 0x38);
                        if (dtvt == VA_M3D_DATETIME_VTBL) {
                            uint16_t doy  = *reinterpret_cast<const uint16_t*>(fcore + 0x3C);
                            uint16_t year = *reinterpret_cast<const uint16_t*>(fcore + 0x3E);
                            uint8_t  hr   = *reinterpret_cast<const uint8_t*>(fcore + 0x40);
                            if (doy <= 365u && year >= 1990u && year <= 2200u && hr <= 23u) {
                                f->month        = match3d_doy_to_month(doy, year);
                                f->kickoff_hour = hr;
                                f->context_flags |= FM3D_CTX_TIME_VALID;
                            }
                        }
                    }
                    int32_t att = *reinterpret_cast<const int32_t*>(fcore + 0x74);
                    const uint8_t* stad = *reinterpret_cast<const uint8_t* const*>(fcore + 0x10);
                    if (hd2d_ptr_plausible(stad)) {
                        if (*reinterpret_cast<const uintptr_t*>(stad) == VA_M3D_STADIUM_VTBL) {
                            int32_t sid = *reinterpret_cast<const int32_t*>(stad + 0x14);
                            if (sid > 0) f->stadium_id = static_cast<uint32_t>(sid);
                        }
                        int32_t cap  = *reinterpret_cast<const int32_t*>(stad + 0x34);
                        int32_t seat = *reinterpret_cast<const int32_t*>(stad + 0x38);
                        uint8_t stf  = *reinterpret_cast<const uint8_t*>(stad + 0x44);
                        if (cap >= 200 && cap <= 250000 && att >= 0 && att <= cap * 2) {
                            f->stadium_capacity = static_cast<uint32_t>(cap);
                            f->attendance       = static_cast<uint32_t>(att > cap ? cap : att);
                            // Rule 7 safe default: away_attendance not stored separately in FM06 FIXTURE_CORE
                            f->away_attendance  = static_cast<uint32_t>((f->attendance * 8u) / 100u);
                            f->context_flags   |= FM3D_CTX_CROWD_VALID;
                            if (seat >= (cap * 9) / 10) stad_flags |= FM3D_STAD_ALL_SEATER;
                            if (cap >= 20000)           stad_flags |= FM3D_STAD_CANOPY;
                            if ((stf & 0x01u) != 0u || cap >= 45000) stad_flags |= FM3D_STAD_ROOF;
                            if ((stf & 0x04u) != 0u)    stad_flags |= FM3D_STAD_TRACK;
                        }
                    }
                }
            }
        }
    }

    // Fallback global calendar month / hour if FIXTURE_CORE DATE_TIME was unavailable
    if ((f->context_flags & FM3D_CTX_TIME_VALID) == 0u) {
        const uint8_t* gt = reinterpret_cast<const uint8_t*>(VA_M3D_GAME_TIME_OBJ);
        uintptr_t gvt = *reinterpret_cast<const uintptr_t*>(gt);
        if (gvt == VA_M3D_DATETIME_VTBL) {
            uint16_t doy  = *reinterpret_cast<const uint16_t*>(gt + 4);
            uint16_t year = *reinterpret_cast<const uint16_t*>(gt + 6);
            uint8_t  hr   = *reinterpret_cast<const uint8_t*>(gt + 8);
            if (doy <= 365u && year >= 1990u && year <= 2200u && hr <= 23u) {
                f->month        = match3d_doy_to_month(doy, year);
                f->kickoff_hour = hr;
                f->context_flags |= FM3D_CTX_TIME_VALID;
            }
        } else {
            uint16_t doy = *reinterpret_cast<const uint16_t*>(VA_M3D_GAME_DOY_U16);
            if (doy <= 365u) f->month = match3d_doy_to_month(doy, 2024u);
        }
    }

    f->stadium_flags = stad_flags;
    match3d_map_weather_and_turf(wx_valid, fm_precip, fm_wind, f->temperature_c, pwp_pitch_cond,
                                 &f->weather_type, &f->wind_strength, &f->pitch_condition);
    // Stable deterministic wind angle per stadium/month so rain streaks & corner flags agree
    f->wind_dir_rad = 0.35f + static_cast<float>((f->stadium_capacity ^ (f->month * 37u)) & 0x0Fu) * 0.22f;

    // 6 team kit palettes at [pwp + 0xB6C + t * 20]
    uint32_t kit_pri[6], kit_sec[6], kit_txt[6];
    for (int t = 0; t < 6; ++t) {
        const uint8_t* k = p + 0xB6C + t * 20;
        kit_pri[t] = fm3d_argb_to_rgba(*reinterpret_cast<const uint32_t*>(k + 0x00));
        kit_sec[t] = fm3d_argb_to_rgba(*reinterpret_cast<const uint32_t*>(k + 0x04));
        kit_txt[t] = fm3d_argb_to_rgba(*reinterpret_cast<const uint32_t*>(k + 0x08));
    }

    // Icon list [pwp + 0xB60]
    const uint8_t* icon_list = *reinterpret_cast<const uint8_t* const*>(p + 0xB60);
    if (!hd2d_ptr_plausible(icon_list)) return;
    int16_t icon_cnt = *reinterpret_cast<const int16_t*>(icon_list + 0x08);
    if (icon_cnt <= 0 || icon_cnt > 128) return;
    const void* const* arr = *reinterpret_cast<const void* const* const*>(icon_list + 0x04);
    if (!hd2d_ptr_plausible(arr)) return;
    int16_t ball_idx = *reinterpret_cast<const int16_t*>(p + 0xB66);

    // Binary-verified MATCH_CONTROLLER icon_idx -> MATCH_PLAYER* map (MC+0xDD0, stride 0x58, count MC+0x3032)
    // Zero heap allocation fixed stack map!
    const uint8_t* icon_to_mp[128] = {};
    if (hd2d_ptr_plausible(a->mc)) {
        const uint8_t* mc = reinterpret_cast<const uint8_t*>(a->mc);
        int16_t tracked = *reinterpret_cast<const int16_t*>(mc + 0x3032);
        if (tracked > 0 && tracked <= 64) {
            for (int k = 0; k < tracked; ++k) {
                const uint8_t* ent = mc + 0xDD0 + k * 0x58;
                int16_t ic_idx = *reinterpret_cast<const int16_t*>(ent + 0x00);
                if (ic_idx >= 0 && ic_idx < 128) {
                    const uint8_t* mp = *reinterpret_cast<const uint8_t* const*>(ent + 0x3C);
                    if (hd2d_ptr_plausible(mp)) {
                        icon_to_mp[ic_idx] = mp;
                        pixel25d_remember(k, mp);
                    }
                }
            }
        }
    }

    f->ball.owner_slot = -1;
    uint8_t out_cnt = 0u;
    bool have_ref = false;

    for (int i = 0; i < icon_cnt; ++i) {
        const uint8_t* ic = reinterpret_cast<const uint8_t*>(arr[i]);
        if (!hd2d_ptr_plausible(ic)) continue;
        uintptr_t ivt = *reinterpret_cast<const uintptr_t*>(ic);

        double ix = *reinterpret_cast<const double*>(ic + 0x08);
        double iy = *reinterpret_cast<const double*>(ic + 0x10);
        double iz = *reinterpret_cast<const double*>(ic + 0x18);
        if (!(ix > -1000.0 && ix < 4000.0 && iy > -1000.0 && iy < 4000.0)) continue;
        if (!(iz > -5.0 && iz < 20.0)) iz = 0.0;

        // Convert FM 2006 world units -> canonical centered meters:
        //   mx along length [-L/2, +L/2], my across width [-W/2, +W/2], mz height >= 0
        float mx = static_cast<float>((iy / world_len - 0.5) * static_cast<double>(pitch_len_m));
        float my = static_cast<float>((ix / world_wid - 0.5) * static_cast<double>(pitch_wid_m));

        if (i == ball_idx || ivt == VA_BALL_ICON_VTBL) {
            float mz = static_cast<float>(iz * 5.4);
            if (mz < 0.0f)  mz = 0.0f;
            if (mz > 16.0f) mz = 16.0f;
            f->ball.x     = mx;
            f->ball.y     = my;
            f->ball.z     = mz;
            f->ball.flags = *reinterpret_cast<const uint32_t*>(ic + 0x14C);
            f->ball.valid = 1u;
        } else if (ivt == VA_PLAYER_ICON_VTBL || ivt == VA_OFFICIAL_ICON_VTBL) {
            if (out_cnt >= FM3D_MAX_PLAYERS) continue;
            if (hd2d_is_inactive_sentinel_pos(ix, iy, *reinterpret_cast<const uint32_t*>(ic + 0x2B8), world_wid, world_len)) continue;
            if (ivt == VA_PLAYER_ICON_VTBL && hd2d_is_bench_pos(ix, iy, world_wid, world_len)) {
                continue; // only active on-pitch players in the 24 slots
            }
            if (ivt == VA_OFFICIAL_ICON_VTBL) {
                int32_t role = *reinterpret_cast<const int32_t*>(ic + 0x2D0);
                // Keep 1 main referee + at most 1 linesman so 22 players + 2 officials fit in 24 slots
                if (role != 2 && have_ref && out_cnt >= 23u) continue;
                if (role == 2) have_ref = true;
            }

            Fm3dPlayer& pl = f->players[out_cnt];
            pl.x = mx;
            pl.y = my;
            pl.z = (iz > 0.0) ? static_cast<float>(iz * 0.8) : 0.0f;
            if (pl.z > 1.8f) pl.z = 1.8f;

            // Convert FM screen angle_deg (0 = up/-Y, 90 = right/+X) -> XY radians (0 = +X)
            float ang_deg = static_cast<float>(*reinterpret_cast<const int16_t*>(ic + 0x26));
            pl.facing_rad = (ang_deg - 90.0f) * (3.14159265f / 180.0f);

            int32_t tidx = *reinterpret_cast<const int32_t*>(ic + 0x27C);
            if (tidx < 0 || tidx > 5) tidx = 0;
            uint32_t iflags = *reinterpret_cast<const uint32_t*>(ic + 0x2B8);

            uint32_t pri = kit_pri[tidx], sec = kit_sec[tidx], txt = kit_txt[tidx];
            if (iflags & 0x40u) {
                pri = fm3d_argb_to_rgba(*reinterpret_cast<const uint32_t*>(ic + 0x2C0));
                sec = fm3d_argb_to_rgba(*reinterpret_cast<const uint32_t*>(ic + 0x2C4));
                txt = fm3d_argb_to_rgba(*reinterpret_cast<const uint32_t*>(ic + 0x2C8));
            }

            pl.role_flags = FM3D_ROLE_ACTIVE;
            if (ivt == VA_PLAYER_ICON_VTBL) {
                bool is_away = (tidx == 2 || tidx == 3);
                bool is_gk   = (tidx == 1 || tidx == 3);
                pl.team_side = is_away ? FM3D_SIDE_AWAY : FM3D_SIDE_HOME;
                if (is_gk)           pl.role_flags |= FM3D_ROLE_GK;
                if (iflags & 0x01u)  pl.role_flags |= FM3D_ROLE_HAS_BALL;
                if (iflags & 0x02u)  pl.role_flags |= FM3D_ROLE_YELLOW;
                if (iflags & 0x04u)  pl.role_flags |= FM3D_ROLE_RED;

                wchar_t wshirt[6] = {}, wname[28] = {};
                hd2d_read_si_wstr(ic + 0x2D0, wshirt, 6);
                const uint8_t* txt_obj = *reinterpret_cast<const uint8_t* const*>(ic + 0x258);
                if (hd2d_ptr_plausible(txt_obj)) {
                    hd2d_read_si_wstr(txt_obj + 0x04, wname, 28);
                }
                pl.shirt_number = match3d_parse_shirt_num(wshirt);
                match3d_wstr_to_ascii10(wname, pl.short_name);
                pl.uid = match3d_fnv1a_player_uid(pl.team_side, is_gk ? 1u : 0u, pl.shirt_number, pl.short_name);
                pl.height_cm = 180u;
                pl.weight_kg = 76u;
                pl.nation_id = 0u;
                pl.second_nation_id = 0u;
                if (icon_to_mp[i]) {
                    match3d_read_match_player_bio(icon_to_mp[i], &pl);
                }

                pl.kit_primary_rgba   = pri;
                pl.kit_secondary_rgba = sec;
                pl.kit_shorts_rgba    = match3d_derive_shorts_rgba(pri, sec);
                pl.kit_socks_rgba     = pri;
                pl.kit_number_rgba    = match3d_contrast_number_rgba(pri, txt);
            } else {
                int32_t role = *reinterpret_cast<const int32_t*>(ic + 0x2D0);
                pl.team_side          = (role == 3) ? FM3D_SIDE_LINESMAN : FM3D_SIDE_REFEREE;
                pl.shirt_number       = 0u;
                pl.short_name[0]      = '\0';
                pl.height_cm          = 180u;
                pl.weight_kg          = 78u;
                pl.nation_id          = 0u;
                pl.second_nation_id   = 0u;
                pl.uid                = 0xF0000000u + static_cast<uint32_t>(role * 16 + out_cnt);
                pl.kit_primary_rgba   = fm3d_pack_rgba(24, 28, 34, 255);
                pl.kit_secondary_rgba = (role == 3) ? fm3d_pack_rgba(250, 212, 36, 255)
                                                    : fm3d_pack_rgba(194, 245, 52, 255);
                pl.kit_shorts_rgba    = fm3d_pack_rgba(18, 20, 26, 255);
                pl.kit_socks_rgba     = fm3d_pack_rgba(18, 20, 26, 255);
                pl.kit_number_rgba    = fm3d_pack_rgba(240, 240, 240, 255);
            }
            ++out_cnt;
        }
    }

    f->player_count = out_cnt;
    match3d_fill_viewport(&f->viewport, true);
    a->ok = (f->ball.valid != 0u && out_cnt > 0u);
}

// Pure zero-allocation monotonic change detector for Fm3dMatchFrame:
// Prevents duplicate-position repaints (from hook_pwp_render storms or sub-step ticks) from
// bumping seq / tick_id / timestamp_us with identical coordinates, which otherwise zeroes the
// viewer's prev->curr delta and makes players & camera visibly freeze-lurch ("jerking")!
static inline bool match3d_frame_has_meaningful_change_pure(const Fm3dMatchFrame& prev,
                                                            uint8_t prev_raw_phase,
                                                            const Fm3dMatchFrame& curr) {
    if (curr.match_phase != prev_raw_phase) return true;
    if (curr.score_home != prev.score_home || curr.score_away != prev.score_away) return true;
    if (curr.player_count != prev.player_count) return true;
    if (curr.match_clock_sec != prev.match_clock_sec) return true;
    if (curr.viewport.left != prev.viewport.left || curr.viewport.top != prev.viewport.top ||
        curr.viewport.right != prev.viewport.right || curr.viewport.bottom != prev.viewport.bottom ||
        curr.viewport.window_active != prev.viewport.window_active ||
        curr.viewport.viewer_enabled != prev.viewport.viewer_enabled ||
        curr.viewport.is_vertical != prev.viewport.is_vertical) {
        return true;
    }
    if (curr.ball.valid != prev.ball.valid || curr.ball.flags != prev.ball.flags) return true;
    if (curr.ball.valid) {
        if (fabsf(curr.ball.x - prev.ball.x) > 1e-3f ||
            fabsf(curr.ball.y - prev.ball.y) > 1e-3f ||
            fabsf(curr.ball.z - prev.ball.z) > 1e-3f) {
            return true;
        }
    }
    for (uint8_t i = 0u; i < curr.player_count; ++i) {
        const Fm3dPlayer& cp = curr.players[i];
        const Fm3dPlayer& pp = prev.players[i];
        if (cp.uid != pp.uid || cp.role_flags != pp.role_flags) return true;
        if (fabsf(cp.x - pp.x) > 1e-3f ||
            fabsf(cp.y - pp.y) > 1e-3f ||
            fabsf(cp.z - pp.z) > 1e-3f) {
            return true;
        }
    }
    return false;
}

// Compute frame-to-frame velocities, ball spin, owner slot, events & anim hints (zero allocations!)
// Handles Goal Replay entry/exit & highlight timecode jumps cleanly with ZERO velocity overshoot!
static void match3d_compute_kinematics_and_events(Fm3dMatchFrame* f, int32_t cur_slice = -1, int32_t replay_cur = -1) {
    uint64_t now_us = f->timestamp_us;
    const uint8_t raw_phase = f->match_phase;
    double raw_dt_s = 0.05;
    bool wall_gap = false;
    if (g_match3d_kin.last_us > 0ULL && now_us > g_match3d_kin.last_us) {
        raw_dt_s = static_cast<double>(now_us - g_match3d_kin.last_us) * 1e-6;
        if (raw_dt_s > 0.35) wall_gap = true;
    }
    float dt_s = (raw_dt_s >= 0.016 && raw_dt_s <= 0.35) ? static_cast<float>(raw_dt_s) : 0.05f;
    f->tick_id = ++g_match3d_kin.tick_id;

    // Detect replay entry/exit, replay rewind, highlight timecode jump, or ball teleport!
    const bool replay_edge = (g_match3d_kin.has_prev_frame != 0u) &&
                             ((g_match3d_kin.prev_raw_phase == FM3D_PHASE_REPLAY) != (raw_phase == FM3D_PHASE_REPLAY));
    const bool replay_exit = (g_match3d_kin.has_prev_frame != 0u) &&
                             (g_match3d_kin.prev_raw_phase == FM3D_PHASE_REPLAY) &&
                             (raw_phase != FM3D_PHASE_REPLAY);
    const bool slice_jump  = (g_match3d_kin.has_prev_frame != 0u) &&
                             (cur_slice >= 0 && g_match3d_kin.prev_cur_slice >= 0) &&
                             (cur_slice < g_match3d_kin.prev_cur_slice - 2 ||
                              cur_slice > g_match3d_kin.prev_cur_slice + 16);
    const bool rep_rewind  = (g_match3d_kin.has_prev_frame != 0u) &&
                             (replay_cur >= 0 && g_match3d_kin.prev_replay_cur >= 0) &&
                             (replay_cur < g_match3d_kin.prev_replay_cur - 2);
    bool ball_teleport = false;
    if (f->ball.valid && g_match3d_kin.ball_valid) {
        float bdx = f->ball.x - g_match3d_kin.ball_x;
        float bdy = f->ball.y - g_match3d_kin.ball_y;
        float bdz = f->ball.z - g_match3d_kin.ball_z;
        if ((bdx * bdx + bdy * bdy + bdz * bdz) > 12.0f * 12.0f) ball_teleport = true;
    }
    const bool is_discontinuity = (!g_match3d_kin.has_prev_frame || replay_edge || slice_jump || rep_rewind || wall_gap || ball_teleport);

    if (replay_exit || slice_jump) {
        // Never let a replay celebration or stale pre-replay event bleed across kickoff!
        g_match3d_kin.goal_celebrate_until_us = 0ULL;
        pixel25d_on_discontinuity();
    }

    // Detect LIVE score increments -> GOAL phase + celebration window (4.5s). NEVER arm during Replay!
    if ((f->context_flags & FM3D_CTX_SCORE_VALID) != 0u) {
        if (g_match3d_kin.has_prev_score && raw_phase != FM3D_PHASE_REPLAY) {
            if (f->score_home > g_match3d_kin.prev_score_home) {
                g_match3d_kin.goal_celebrate_until_us = now_us + 4500000ULL;
                g_match3d_kin.goal_event_flag = FM3D_EV_GOAL_HOME;
            } else if (f->score_away > g_match3d_kin.prev_score_away) {
                g_match3d_kin.goal_celebrate_until_us = now_us + 4500000ULL;
                g_match3d_kin.goal_event_flag = FM3D_EV_GOAL_AWAY;
            }
        }
        g_match3d_kin.prev_score_home = f->score_home;
        g_match3d_kin.prev_score_away = f->score_away;
        g_match3d_kin.has_prev_score  = 1u;
    }

    // Ball velocity, spin, kick & goal-mouth detection (zero overshoot on pauses/replays!)
    const bool is_paused_frame = (raw_phase == FM3D_PHASE_PAUSED);
    float ball_speed = 0.0f;
    if (f->ball.valid && g_match3d_kin.ball_valid && !is_discontinuity) {
        float dx = f->ball.x - g_match3d_kin.ball_x;
        float dy = f->ball.y - g_match3d_kin.ball_y;
        float dz = f->ball.z - g_match3d_kin.ball_z;
        float dist2 = dx * dx + dy * dy + dz * dz;
        if (is_paused_frame) {
            f->ball.vx = 0.0f; f->ball.vy = 0.0f; f->ball.vz = 0.0f;
        } else if (dist2 > 0.00015f && dist2 < 12.0f * 12.0f) { // real simulation step
            double bdt = (now_us > g_match3d_kin.ball_last_move_us && g_match3d_kin.ball_last_move_us > 0ULL)
                ? static_cast<double>(now_us - g_match3d_kin.ball_last_move_us) * 1e-6
                : static_cast<double>(dt_s);
            if (bdt > 0.35) {
                // Returning from pause/set-piece gap: never shrink bdt to 0.065 (avoids 5-10x velocity spikes!)
                f->ball.vx = 0.0f; f->ball.vy = 0.0f; f->ball.vz = 0.0f;
                g_match3d_kin.ball_last_move_us = now_us;
            } else {
                if (bdt < 0.025) bdt = 0.025;
                float ivx = dx / static_cast<float>(bdt);
                float ivy = dy / static_cast<float>(bdt);
                float ivz = dz / static_cast<float>(bdt);
                float spd2d = sqrtf(ivx * ivx + ivy * ivy);
                if (spd2d > 38.0f) {
                    float sc = 38.0f / spd2d;
                    ivx *= sc; ivy *= sc;
                    spd2d = 38.0f;
                }
                f->ball.vx = ivx;
                f->ball.vy = ivy;
                f->ball.vz = ivz;
                g_match3d_kin.ball_last_move_us = now_us;
                ball_speed = spd2d;
                f->ball.spin_x = -f->ball.vy * 4.5f;
                f->ball.spin_y =  f->ball.vx * 4.5f;
                f->ball.spin_z =  (f->ball.vx * f->ball.vy) * 0.04f;
                float prev_spd = sqrtf(g_match3d_kin.ball_vx * g_match3d_kin.ball_vx +
                                       g_match3d_kin.ball_vy * g_match3d_kin.ball_vy);
                if (ball_speed > 11.5f && (ball_speed - prev_spd) > 4.0f) {
                    f->event_flags |= FM3D_EV_KICK;
                }
            }
        } else if (dist2 <= 0.00015f) {
            uint64_t stale_us = (now_us > g_match3d_kin.ball_last_move_us)
                ? (now_us - g_match3d_kin.ball_last_move_us) : 0ULL;
            if (stale_us <= 160000ULL) {
                f->ball.vx = g_match3d_kin.ball_vx;
                f->ball.vy = g_match3d_kin.ball_vy;
                f->ball.vz = g_match3d_kin.ball_vz;
                ball_speed = sqrtf(f->ball.vx * f->ball.vx + f->ball.vy * f->ball.vy);
                f->ball.spin_x = -f->ball.vy * 4.5f;
                f->ball.spin_y =  f->ball.vx * 4.5f;
            }
        } else {
            g_match3d_kin.ball_last_move_us = now_us;
        }
    } else if (f->ball.valid) {
        f->ball.vx = 0.0f; f->ball.vy = 0.0f; f->ball.vz = 0.0f;
        g_match3d_kin.ball_last_move_us = now_us;
    }
    if (f->ball.valid && raw_phase != FM3D_PHASE_REPLAY) {
        float half_l = f->pitch_length_m * 0.5f;
        if (fabsf(f->ball.y) <= 4.0f && fabsf(f->ball.x) > half_l + 0.15f && fabsf(f->ball.x) < half_l + 3.2f && f->ball.z < 2.6f) {
            g_match3d_kin.goal_celebrate_until_us = now_us + 4000000ULL;
            g_match3d_kin.goal_event_flag = (f->ball.x > 0.0f) ? FM3D_EV_GOAL_HOME : FM3D_EV_GOAL_AWAY;
        } else if (fabsf(f->ball.x) > half_l - 16.5f && fabsf(f->ball.y) < 12.0f && ball_speed > 14.0f) {
            f->event_flags |= FM3D_EV_CHANCE;
        }
    }

    bool celebrating = (raw_phase != FM3D_PHASE_REPLAY && g_match3d_kin.goal_celebrate_until_us > now_us);
    if (celebrating) {
        f->event_flags |= g_match3d_kin.goal_event_flag;
        if (f->match_phase == FM3D_PHASE_LIVE) f->match_phase = FM3D_PHASE_GOAL;
    }

    // Closest active player to ball -> owner_slot
    int32_t owner_slot = -1;
    float best_d2 = 2.6f * 2.6f;
    for (uint8_t i = 0; i < f->player_count; ++i) {
        Fm3dPlayer& pl = f->players[i];
        if (pl.team_side == FM3D_SIDE_HOME || pl.team_side == FM3D_SIDE_AWAY) {
            float dx = pl.x - f->ball.x;
            float dy = pl.y - f->ball.y;
            float d2 = dx * dx + dy * dy;
            if (d2 < best_d2 && f->ball.z < 2.2f) {
                best_d2 = d2;
                owner_slot = static_cast<int32_t>(i);
            }
        }
    }
    f->ball.owner_slot = owner_slot;
    if (owner_slot >= 0) {
        f->players[owner_slot].role_flags |= FM3D_ROLE_HAS_BALL;
    }

    // Player velocities & animation hints (matched by stable UID; strictly zeroed on replay/highlight jumps!)
    Match3DPrevSlot next_slots[FM3D_MAX_PLAYERS] = {};
    const bool is_paused = (raw_phase == FM3D_PHASE_PAUSED);
    for (uint8_t i = 0; i < f->player_count; ++i) {
        Fm3dPlayer& pl = f->players[i];
        float vx = 0.0f, vy = 0.0f;
        uint64_t last_mv_us = now_us;

        if (!is_discontinuity && !is_paused) {
            for (uint32_t j = 0; j < FM3D_MAX_PLAYERS; ++j) {
                const auto& ps = g_match3d_kin.slots[j];
                if (ps.valid && ps.uid == pl.uid) {
                    float dx = pl.x - ps.x;
                    float dy = pl.y - ps.y;
                    float d2 = dx * dx + dy * dy;
                    if (d2 > 0.00025f && d2 < 8.0f * 8.0f) {
                        double move_dt = (now_us > ps.last_move_us)
                            ? static_cast<double>(now_us - ps.last_move_us) * 1e-6
                            : static_cast<double>(dt_s);
                        if (move_dt > 0.35) {
                            // Never shrink post-pause move_dt to 0.065 (caused 5-10x sprint spike on resume!)
                            vx = 0.0f;
                            vy = 0.0f;
                            last_mv_us = now_us;
                        } else {
                            if (move_dt < 0.025) move_dt = 0.025;
                            float inst_vx = dx / static_cast<float>(move_dt);
                            float inst_vy = dy / static_cast<float>(move_dt);
                            float ispd = sqrtf(inst_vx * inst_vx + inst_vy * inst_vy);
                            if (ispd > 11.2f) {
                                float sc = 11.2f / ispd;
                                inst_vx *= sc; inst_vy *= sc;
                            }
                            float prev_spd = sqrtf(ps.ema_vx * ps.ema_vx + ps.ema_vy * ps.ema_vy);
                            float k = (prev_spd < 0.2f) ? 0.65f : 0.38f;
                            vx = ps.ema_vx + (inst_vx - ps.ema_vx) * k;
                            vy = ps.ema_vy + (inst_vy - ps.ema_vy) * k;
                            last_mv_us = now_us;
                        }
                    } else if (d2 >= 8.0f * 8.0f) {
                        vx = 0.0f;
                        vy = 0.0f;
                        last_mv_us = now_us;
                    } else {
                        uint64_t stale_us = (now_us > ps.last_move_us) ? (now_us - ps.last_move_us) : 0ULL;
                        last_mv_us = ps.last_move_us;
                        if (stale_us <= 180000ULL) {
                            vx = ps.ema_vx;
                            vy = ps.ema_vy;
                        } else if (stale_us <= 380000ULL) {
                            float decay = 1.0f - static_cast<float>(stale_us - 180000ULL) / 200000.0f;
                            vx = ps.ema_vx * decay;
                            vy = ps.ema_vy * decay;
                        } else {
                            vx = 0.0f;
                            vy = 0.0f;
                        }
                    }
                    break;
                }
            }
        }
        pl.vx = vx;
        pl.vy = vy;
        float spd = sqrtf(vx * vx + vy * vy);
        if (spd > 0.35f) {
            pl.facing_rad = atan2f(vy, vx);
        }

        // Resolve expressive animation hint (v49: calibrated speed thresholds -> zero statue gliding!)
        bool is_gk = ((pl.role_flags & FM3D_ROLE_GK) != 0u);
        float half_w = f->pitch_width_m * 0.5f;
        float dbx = f->ball.x - pl.x;
        float dby = f->ball.y - pl.y;
        float dist_ball = sqrtf(dbx * dbx + dby * dby);
        bool is_owner = (static_cast<int32_t>(i) == owner_slot);
        bool just_received = is_owner && (g_match3d_kin.prev_owner_slot != owner_slot) &&
                             (ball_speed > 4.5f);
        bool on_touchline_throw = !is_gk && f->ball.valid && dist_ball < 1.6f &&
                                  fabsf(pl.y) > (half_w - 0.85f) && spd < 1.2f && f->ball.z > 0.35f;
        bool aerial_header = !is_gk && f->ball.valid && dist_ball < 2.2f &&
                             f->ball.z >= 1.55f && f->ball.z <= 3.05f;
        bool defensive_jockey = !is_gk && !is_owner && owner_slot >= 0 &&
                                (f->players[owner_slot].team_side != pl.team_side) &&
                                dist_ball < 5.2f && spd >= 0.35f && spd <= 2.4f;
        bool card_protest = ((pl.role_flags & (FM3D_ROLE_YELLOW | FM3D_ROLE_RED)) != 0u) &&
                            (f->match_phase == FM3D_PHASE_SET_PIECE) &&
                            spd < 0.6f;

        if (celebrating &&
            ((g_match3d_kin.goal_event_flag == FM3D_EV_GOAL_HOME && pl.team_side == FM3D_SIDE_HOME) ||
             (g_match3d_kin.goal_event_flag == FM3D_EV_GOAL_AWAY && pl.team_side == FM3D_SIDE_AWAY))) {
            pl.anim_hint = FM3D_ANIM_CELEBRATE;
        } else if (is_gk && pl.z >= 0.45f) {
            pl.anim_hint = FM3D_ANIM_GK_DIVE;
        } else if (on_touchline_throw) {
            pl.anim_hint = FM3D_ANIM_THROW_IN;
        } else if (aerial_header) {
            pl.anim_hint = FM3D_ANIM_HEADER;
        } else if (!is_gk && pl.z >= 0.65f) {
            pl.anim_hint = FM3D_ANIM_TACKLE;
        } else if (is_owner && (f->event_flags & FM3D_EV_KICK) != 0u) {
            pl.anim_hint = (ball_speed >= 18.0f) ? FM3D_ANIM_KICK : FM3D_ANIM_PASS;
        } else if (just_received) {
            pl.anim_hint = FM3D_ANIM_CONTROL;
        } else if (card_protest) {
            pl.anim_hint = FM3D_ANIM_PROTEST;
        } else if (defensive_jockey) {
            pl.anim_hint = FM3D_ANIM_JOCKEY;
        } else if (spd > 4.6f) {
            pl.anim_hint = FM3D_ANIM_SPRINT;
        } else if (spd > 1.7f) {
            pl.anim_hint = FM3D_ANIM_JOG;
        } else if (spd > 0.22f) {
            pl.anim_hint = FM3D_ANIM_WALK;
        } else {
            pl.anim_hint = FM3D_ANIM_IDLE;
        }

        next_slots[i] = { pl.uid, pl.x, pl.y, pl.z, vx, vy, last_mv_us, 1u };
    }

    memcpy(g_match3d_kin.slots, next_slots, sizeof(next_slots));
    g_match3d_kin.prev_owner_slot = owner_slot;
    g_match3d_kin.last_us         = now_us;
    g_match3d_kin.prev_cur_slice  = cur_slice;
    g_match3d_kin.prev_replay_cur = replay_cur;
    g_match3d_kin.prev_raw_phase  = raw_phase;
    g_match3d_kin.ball_x          = f->ball.x;
    g_match3d_kin.ball_y          = f->ball.y;
    g_match3d_kin.ball_z          = f->ball.z;
    g_match3d_kin.ball_vx         = f->ball.vx;
    g_match3d_kin.ball_vy         = f->ball.vy;
    g_match3d_kin.ball_vz         = f->ball.vz;
    g_match3d_kin.ball_valid      = f->ball.valid;
    g_match3d_kin.has_prev_frame  = 1u;
}

// Called from hd2d_on_mc_master_step_post (60 Hz primary!) & hook_pwp_render on FM 2006 UI thread.
// STRICTLY LAZY when user_pref == OFF, and strictly monotonic (0 duplicate-position SHM bursts!).
static void match3d_on_pwp_render(const void* pwp, const void* mc) {
    if (!g_match3d_cfg.enabled || g_match3d_fault_disabled.load(std::memory_order_acquire)) return;
    g_match3d_in_match.store(true, std::memory_order_release);
    g_hdb_any_match_active.store(true, std::memory_order_release);
    pixel25d_notice_closed_viewer();

    // RULE 5 (LAZY READING): when user has NOT enabled 3D/Pixel2.5D mode (F10/Ctrl+F9 OFF), NEVER read FM 2006 match structs!
    if (!g_match3d_user_pref.load(std::memory_order_acquire)) return;

    Match3DExtractArgs args{ pwp, mc, &g_match3d_work_frame, false, false, -1, -1 };
    int ok = run_guarded_call(&match3d_extract_inner, &args);
    if (!ok) {
        uint32_t faults = g_match3d_extract_faults.fetch_add(1u, std::memory_order_relaxed) + 1u;
        if (faults >= 3u) {
            g_match3d_fault_disabled.store(true, std::memory_order_release);
            match3d_set_enabled(false, "veh_fault");
            log_newgame_diag("MATCH3D: VEH fault x%u -> silently disabled 3D telemetry, restored 2D", faults);
        }
        return;
    }

    if (args.ok) {
        g_match3d_pitch_vis.store(true, std::memory_order_release);
        // Seamless auto-resume after Pause / Tactics / Highlight end when user_pref is still ON!
        if (!g_match3d_enabled_f10.load(std::memory_order_acquire)) {
            match3d_apply_live_state(true, "auto_resume", false);
        }
        if (!g_match3d_shm_view) return;
        const uint64_t now_us = g_match3d_work_frame.timestamp_us;
        const bool keepalive_due = (now_us > g_match3d_kin.last_shm_write_us) &&
                                   ((now_us - g_match3d_kin.last_shm_write_us) >= 120000ULL);
        const bool changed = !g_match3d_kin.has_prev_frame ||
                             match3d_frame_has_meaningful_change_pure(
                                 g_match3d_kin.last_published, g_match3d_kin.prev_raw_phase, g_match3d_work_frame);
        g_match3d_shm_view->game_heartbeat_us = now_us;
        fm3d_atomic_store_u32(&g_match3d_shm_view->viewer_enabled, pixel25d_wanted() ? 1u : 0u);
        if (!changed && !keepalive_due) {
            // Identical positions repaint within 120ms: refresh heartbeat only — NEVER corrupt viewer interpolation!
            return;
        }
        match3d_compute_kinematics_and_events(&g_match3d_work_frame, args.cur_slice, args.replay_cur);
        pixel25d_listen(mc);
        fm3d_shm_write_frame(g_match3d_shm_view, g_match3d_work_frame);
        g_match3d_kin.last_published    = g_match3d_work_frame;
        g_match3d_kin.last_shm_write_us = now_us;
        g_match3d_kin.has_prev_frame    = 1u;
        g_match3d_ticks_published.fetch_add(1u, std::memory_order_relaxed);
    } else if (!args.widget_visible) {
        // Only SUSPEND overlay while pitch widget is hidden — preserve user_pref so unpause resumes 3D!
        match3d_on_pitch_hidden("widget_hidden");
    }
}

static void match3d_on_pwp_bounds(int16_t wx, int16_t wy, int16_t ww, int16_t wh) {
    if (!g_match3d_cfg.enabled) return;
    g_match3d_cli_x.store(wx, std::memory_order_relaxed);
    g_match3d_cli_y.store(wy, std::memory_order_relaxed);
    g_match3d_cli_w.store(ww, std::memory_order_relaxed);
    g_match3d_cli_h.store(wh, std::memory_order_relaxed);
}

// Pure unit-testable key classification for FM 2006 WndProc subclass:
//   returns: 0=pass-through, 1=toggle 3D (consume), 2=consume key-up/repeat only,
//            3=cycle 3D camera (consume), 4=cycle 3D lighting (consume)
static inline int match3d_classify_wndproc_key(UINT msg, WPARAM wp, LPARAM lp,
                                               bool ctrl_down, bool in_match, bool viewer_active) {
    bool is_down = (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN);
    bool is_up   = (msg == WM_KEYUP   || msg == WM_SYSKEYUP);
    if (!is_down && !is_up) return 0;
    bool is_repeat = is_down && ((lp & 0x40000000L) != 0);

    // F10 (WM_SYSKEYDOWN / WM_SYSKEYUP) or Ctrl+F9: strictly swallow during live match
    // so Windows never focuses the system menu AND FM 2006 never leaves the match screen!
    if (wp == VK_F10) {
        if (!in_match) return 0;
        if (is_down && !is_repeat) return 1;
        return 2; // swallow repeat & key-up
    }
    if (wp == VK_F9 && ctrl_down) {
        if (!in_match) return 0;
        if (is_down && !is_repeat) return 1;
        return 2;
    }
    // While 3D Match Viewer is ON, intercept C / F11 (cameras) & F12 (lighting) so FM 2006
    // never switches away to News/Manager/World screens!
    if (in_match && viewer_active) {
        if (wp == VK_F11 || (wp == 'C' && !ctrl_down)) {
            return (is_down && !is_repeat) ? 3 : 2;
        }
        if (wp == VK_F12) {
            return (is_down && !is_repeat) ? 4 : 2;
        }
        if (wp == VK_TAB && !ctrl_down && (msg == WM_KEYDOWN || msg == WM_KEYUP) && pixel25d_takes_tab()) {
            return (is_down && !is_repeat) ? 5 : 2;
        }
    }
    return 0;
}

static inline void match3d_bump_viewer_cmd(bool is_lighting) {
    if (!g_match3d_shm_view) return;
    uint32_t cur = fm3d_atomic_load_u32(&g_match3d_shm_view->viewer_cmd_packed);
    uint16_t cam = static_cast<uint16_t>(cur & 0xFFFFu);
    uint16_t lgt = static_cast<uint16_t>((cur >> 16) & 0xFFFFu);
    if (is_lighting) ++lgt; else ++cam;
    uint32_t next = static_cast<uint32_t>(cam) | (static_cast<uint32_t>(lgt) << 16);
    fm3d_atomic_store_u32(&g_match3d_shm_view->viewer_cmd_packed, next);
}

static LRESULT CALLBACK match3d_game_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (g_match3d_cfg.enabled && !g_match3d_fault_disabled.load(std::memory_order_acquire) &&
        (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN || msg == WM_KEYUP || msg == WM_SYSKEYUP)) {
        bool ctrl_down = (g_hd2d_api.GetKeyState && ((g_hd2d_api.GetKeyState(VK_CONTROL) & 0x8000) != 0));
        bool in_match  = g_match3d_in_match.load(std::memory_order_acquire);
        bool active    = g_match3d_enabled_f10.load(std::memory_order_acquire);

        // Log F10 / Ctrl+F9 presses even outside match for transparent diagnostics
        bool is_first_down = ((msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN) && ((lp & 0x40000000L) == 0));
        if (is_first_down && (wp == VK_F10 || (wp == VK_F9 && ctrl_down))) {
            log_newgame_diag("MATCH3D_KEY: hotkey=%s msg=0x%04X in_match=%d active=%d",
                             (wp == VK_F10) ? "F10" : "Ctrl+F9", static_cast<unsigned>(msg),
                             in_match ? 1 : 0, active ? 1 : 0);
        }

        int act = match3d_classify_wndproc_key(msg, wp, lp, ctrl_down, in_match, active);
        if (act == 1) {
            pixel25d_notice_closed_viewer();
            bool cur_pref = g_match3d_user_pref.load(std::memory_order_acquire);
            bool rendered = g_match3d_child_ever_rendered.load(std::memory_order_acquire) || match3d_viewer_is_rendering();
            bool exited_err = match3d_child_exited_or_errored();
            if (match3d_should_debounce_f10_pure(cur_pref, GetTickCount(),
                                                 g_match3d_child_start_ms.load(std::memory_order_relaxed),
                                                 g_match3d_cfg.startup_debounce_ms, rendered, exited_err)) {
                log_newgame_diag("MATCH3D_KEY: ignored accidental F10 during cold startup debounce (%u ms)",
                                 static_cast<unsigned>(g_match3d_cfg.startup_debounce_ms));
                return 0;
            }
            match3d_set_enabled(!cur_pref, (wp == VK_F10) ? "wndproc_F10" : "wndproc_CtrlF9");
            if (!cur_pref) pixel25d_first_frame();
            return 0;
        } else if (act == 3) {
            match3d_bump_viewer_cmd(false);
            return 0;
        } else if (act == 4) {
            match3d_bump_viewer_cmd(true);
            return 0;
        } else if (act == 5) {
            pixel25d_tab();
            return 0;
        } else if (act == 2) {
            return 0;
        }
    }
    WNDPROC orig = g_match3d_orig_wndproc;
    if (orig && g_hd2d_api.CallWindowProcW) {
        return g_hd2d_api.CallWindowProcW(orig, hwnd, msg, wp, lp);
    }
    return g_hd2d_api.DefWindowProcW ? g_hd2d_api.DefWindowProcW(hwnd, msg, wp, lp) : 0;
}

static void match3d_hook_game_wndproc(HWND gw) {
    if (!g_match3d_cfg.enabled || !gw) return;
    if (g_match3d_subclassed_hwnd.load(std::memory_order_acquire) == gw && g_match3d_orig_wndproc) return;
    hd2d_resolve_user32();
    if (!g_hd2d_api.GetWindowLongW || !g_hd2d_api.SetWindowLongW || !g_hd2d_api.CallWindowProcW) return;
    // Only subclass from the window's owning UI thread to prevent Win32 race conditions
    DWORD wtid = g_hd2d_api.GetWindowThreadProcessId ? g_hd2d_api.GetWindowThreadProcessId(gw, nullptr) : 0;
    if (wtid != 0 && wtid != GetCurrentThreadId()) return;

    LONG cur = g_hd2d_api.GetWindowLongW(gw, GWL_WNDPROC);
    if (!cur || cur == reinterpret_cast<LONG>(&match3d_game_wndproc)) return;
    g_match3d_orig_wndproc = reinterpret_cast<WNDPROC>(cur);
    g_hd2d_api.SetWindowLongW(gw, GWL_WNDPROC, reinterpret_cast<LONG>(&match3d_game_wndproc));
    g_match3d_subclassed_hwnd.store(gw, std::memory_order_release);
    log_newgame_diag("MATCH3D: hooked FM2006 game WndProc (hwnd=%p orig=%p) for WM_SYSKEYDOWN F10 / Ctrl+F9",
                     gw, reinterpret_cast<void*>(g_match3d_orig_wndproc));
}

// Polled at ~60 Hz from hd2d_render_thread_proc (even when HD2D itself is disabled!)
static void match3d_poll_f10_and_heartbeat() {
    if (!g_match3d_cfg.enabled || g_match3d_fault_disabled.load(std::memory_order_acquire)) return;
    if (!g_hd2d_api.GetAsyncKeyState || !g_hd2d_api.GetForegroundWindow) return;

    HWND gw = hd2d_get_game_hwnd();
    HWND fg = g_hd2d_api.GetForegroundWindow();
    bool game_fg = match3d_is_fg_owned_by_game(gw, fg);

    // Fallback AsyncKeyState polling ONLY if WndProc subclass is not installed yet (never double-toggle!)
    bool has_wndproc = (g_match3d_orig_wndproc != nullptr && g_match3d_subclassed_hwnd.load(std::memory_order_acquire) == gw);
    if (!has_wndproc && game_fg && g_match3d_in_match.load(std::memory_order_acquire)) {
        bool f10_down = ((g_hd2d_api.GetAsyncKeyState(VK_F10) & 0x8000) != 0);
        if (f10_down && !g_match3d_f10_was_down) {
            bool cur_pref = g_match3d_user_pref.load(std::memory_order_acquire);
            bool rendered = g_match3d_child_ever_rendered.load(std::memory_order_acquire) || match3d_viewer_is_rendering();
            bool exited_err = match3d_child_exited_or_errored();
            if (!match3d_should_debounce_f10_pure(cur_pref, GetTickCount(),
                                                  g_match3d_child_start_ms.load(std::memory_order_relaxed),
                                                  g_match3d_cfg.startup_debounce_ms, rendered, exited_err)) {
                bool next = !cur_pref;
                log_newgame_diag("MATCH3D_KEY: fallback_poll F10 in_match=1 next=%d", next ? 1 : 0);
                match3d_set_enabled(next, "poll_F10");
            }
        }
        g_match3d_f10_was_down = f10_down;

        bool ctrl_f9 = ((g_hd2d_api.GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0) &&
                       ((g_hd2d_api.GetAsyncKeyState(VK_F9) & 0x8000) != 0);
        if (ctrl_f9 && !g_match3d_ctrl_f9_was_down) {
            bool cur_pref = g_match3d_user_pref.load(std::memory_order_acquire);
            bool rendered = g_match3d_child_ever_rendered.load(std::memory_order_acquire) || match3d_viewer_is_rendering();
            bool exited_err = match3d_child_exited_or_errored();
            if (!match3d_should_debounce_f10_pure(cur_pref, GetTickCount(),
                                                  g_match3d_child_start_ms.load(std::memory_order_relaxed),
                                                  g_match3d_cfg.startup_debounce_ms, rendered, exited_err)) {
                bool next = !cur_pref;
                log_newgame_diag("MATCH3D_KEY: fallback_poll Ctrl+F9 in_match=1 next=%d", next ? 1 : 0);
                match3d_set_enabled(next, "poll_CtrlF9");
            }
        }
        g_match3d_ctrl_f9_was_down = ctrl_f9;
    } else {
        g_match3d_f10_was_down = false;
        g_match3d_ctrl_f9_was_down = false;
    }

    // Track viewer health & execute transparent automatic fallback to DX11 if Godot fails in `auto` mode!
    if (g_match3d_shm_view) {
        uint32_t vstat = fm3d_atomic_load_u32(&g_match3d_shm_view->viewer_status);
        uint32_t vfps  = fm3d_atomic_load_u32(&g_match3d_shm_view->viewer_fps_x10);
        if (vstat == FM3D_VSTAT_RENDERING || vfps > 0u) {
            g_match3d_child_ever_rendered.store(true, std::memory_order_release);
            g_match3d_child_start_ms.store(0u, std::memory_order_relaxed); // release debounce early on 1st rendered frame!
        }

        if (g_match3d_child_proc) {
            DWORD wait_rc = WaitForSingleObject(g_match3d_child_proc, 0);
            bool exited = (wait_rc == WAIT_OBJECT_0);
            bool v_err  = (vstat == FM3D_VSTAT_ERROR);
            bool start_timeout = false;
            if (!exited && g_match3d_child_is_godot.load(std::memory_order_acquire) &&
                !g_match3d_child_ever_rendered.load(std::memory_order_acquire)) {
                uint32_t start_ms = g_match3d_child_start_ms.load(std::memory_order_relaxed);
                uint32_t vpid = fm3d_atomic_load_u32(&g_match3d_shm_view->viewer_pid);
                if (start_ms != 0u && vpid == 0u && (GetTickCount() - start_ms) > 25000u) {
                    start_timeout = true;
                }
            }

            if (exited || v_err || start_timeout) {
                g_match3d_child_start_ms.store(0u, std::memory_order_relaxed); // release debounce immediately on exit/error!
                DWORD exit_code = 0u;
                if (exited) {
                    GetExitCodeProcess(g_match3d_child_proc, &exit_code);
                    match3d_close_child_handle();
                } else if (start_timeout) {
                    TerminateProcess(g_match3d_child_proc, 9);
                    match3d_close_child_handle();
                    exit_code = 0xDEAD0001u;
                }
                bool was_godot = g_match3d_child_is_godot.load(std::memory_order_acquire);
                if (exited && !g_px25_3d_covers.load(std::memory_order_acquire)) g_px25_closed.store(true, std::memory_order_release);
                if (was_godot && g_match3d_cfg.engine_mode == M3D_ENG_AUTO &&
                    !g_match3d_godot_failed.load(std::memory_order_acquire) &&
                    (v_err || start_timeout || (exited && exit_code != 0u))) {
                    g_match3d_godot_failed.store(true, std::memory_order_release);
                    fm3d_atomic_store_u32(&g_match3d_shm_view->viewer_status, FM3D_VSTAT_HIDDEN);
                    log_newgame_diag("MATCH3D_FALLBACK: Godot 3D viewer failed (exited=%d code=0x%lX vstat=%u timeout=%d) -> switching automatically to DX11 fallback (%ls)",
                                     exited ? 1 : 0, static_cast<unsigned long>(exit_code),
                                     static_cast<unsigned>(vstat), start_timeout ? 1 : 0,
                                     g_match3d_cfg.dx11_fallback_exe);
                    if (g_match3d_user_pref.load(std::memory_order_acquire)) {
                        g_match3d_last_launch_ms.store(0u, std::memory_order_relaxed);
                        match3d_launch_viewer_if_needed();
                    }
                }
            }
        }
    }

    pixel25d_publish_extra();

    // Keep heartbeat & atomic window_active fresh even when match is paused, suspended, or minimized!
    if (g_match3d_shm_view) {
        g_match3d_shm_view->game_heartbeat_us = match3d_now_us();
        if (gw) {
            bool iconic = (g_hd2d_api.IsIconic && g_hd2d_api.IsIconic(gw));
            bool vis    = (!g_hd2d_api.IsWindowVisible || g_hd2d_api.IsWindowVisible(gw));
            uint32_t act = (vis && !iconic && game_fg) ? 1u : 0u;
            fm3d_atomic_store_u32(&g_match3d_shm_view->game_window_active, act);
        }
    }
}

static void init_match3d_telemetry() {
    match3d_load_ini_config();
    LARGE_INTEGER fq{};
    QueryPerformanceFrequency(&fq);
    g_match3d_qpc_freq = (fq.QuadPart > 0) ? fq.QuadPart : 1000000LL;
    log_newgame_diag("Match3D v0.3.0 bridge ready (enabled=%d auto_launch=%d engine=%s preset=%s debounce=%ums exe=%ls dx11=%ls dir=%ls)",
                     g_match3d_cfg.enabled ? 1 : 0, g_match3d_cfg.auto_launch ? 1 : 0,
                     match3d_engine_mode_name(g_match3d_cfg.engine_mode), g_match3d_cfg.preset,
                     static_cast<unsigned>(g_match3d_cfg.startup_debounce_ms),
                     g_match3d_cfg.viewer_exe, g_match3d_cfg.dx11_fallback_exe, g_match3d_dll_dir);
}

static void shutdown_match3d_telemetry() {
    HWND sub = g_match3d_subclassed_hwnd.exchange(nullptr, std::memory_order_acq_rel);
    if (sub && g_match3d_orig_wndproc && g_hd2d_api.SetWindowLongW && g_hd2d_api.IsWindow && g_hd2d_api.IsWindow(sub)) {
        g_hd2d_api.SetWindowLongW(sub, GWL_WNDPROC, reinterpret_cast<LONG>(g_match3d_orig_wndproc));
        g_match3d_orig_wndproc = nullptr;
    }
    g_match3d_user_pref.store(false, std::memory_order_release);
    g_match3d_pitch_vis.store(false, std::memory_order_release);
    g_match3d_enabled_f10.store(false, std::memory_order_release);
    g_hdb_any_match_active.store(false, std::memory_order_release);
    if (g_match3d_shm_view) {
        fm3d_atomic_store_u32(&g_match3d_shm_view->viewer_enabled, 0u);
        fm3d_atomic_store_u32(&g_match3d_shm_view->shutdown_requested, 1u);
    }
    if (g_match3d_child_proc) {
        WaitForSingleObject(g_match3d_child_proc, 1200);
        match3d_close_child_handle();
    }
    if (g_match3d_shm_view) {
        UnmapViewOfFile(g_match3d_shm_view);
        g_match3d_shm_view = nullptr;
    }
    if (g_match3d_shm_handle) {
        CloseHandle(g_match3d_shm_handle);
        g_match3d_shm_handle = nullptr;
    }
    pixel25d_close_section();
}
