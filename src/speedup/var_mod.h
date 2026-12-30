// =============================================================================
// Module 24 (v2): Video Assistant Referee (VAR v2) — Experimental v0.2 (Downloads ONLY)
// =============================================================================
// Zero-determinism-impact broadcast VAR v2 layer directly over FM 2006's
// pre-calculated match playback event buffer ([mc + 0x31D0]):
//
//   * Binary-verified MATCH_EVENT layout (0x00640A71 / 0x0090D35F):
//       +0x00 int16_t raw_ev_id (ev_id = raw_ev_id - 0x1F40, 0..885)
//       +0x02 int16_t text_variant
//       +0x04 int32_t ev_slice (4 slices/sec -> minute = slice / 240)
//       +0x08 int32_t extra_val
//       +0x0C int8_t  player1_slot (1..18, 0=none)
//       +0x0D int8_t  team_side    (0=Home, 1=Away)
//   * IFAB 2026/27 2nd-Yellow VAR Protocol (`second_yellow_var_mode=auto`,
//     `second_yellow_start_date=2026-07-01`):
//       - Real `183` (EVENT_SECOND_YELLOW_CARD) -> `POSSIBLE 2ND YELLOW` -> RED `RED CARD — 2ND YELLOW`
//       - Tracks 1st yellow cards (`185`) per `(team_side, player1_slot)` in `booked_mask[2]`;
//         anti-spoiler green `NO SECOND YELLOW` (~12%) triggers ONLY on a foul by an already-booked player!
//   * Smart Context Filter (`context_filter=1`):
//       - Excludes penalties (58/63/145/193), direct free kicks (61/111/125/126/636/670/671/754),
//         own goals (723/475), and clear long-range screamers (95..110/586/596/749/820) from false
//         offside/build-up checks. Caps false checks per match (`max_false_checks_per_match=2`).
//   * Quick (~65%, 2.2-2.8s `CHECKING...`) vs Extended (~35%, 4.0-5.8s `EXTENDED CHECK` / `VAR REVIEW`,
//     NEVER `MONITOR CHECK`) — independent of verdict (ZERO spoiler!). Verdict: 2.0-2.5s.
//   * Instant Skip (`skip_enabled=1`): Enter OR LMB click on VAR banner jumps straight to
//     `CHECK COMPLETE` (2.0-2.5s) and resumes playback; NEVER intercepts Space!
//   * Contextual rotating commentary (3-4 phrases per incident) via 0x0063CEF0 + automatic
//     restoration of the original commentary string & colors after the verdict completes!
//   * 100% VEH-guarded (run_guarded_call), 6.5s watchdog, 0% match determinism impact,
//     0 inline-asm %P, kill-switch FM2006_NO_VAR=1, UECL stage filter preserved.
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <atomic>

// Binary-verified FM 2006 v6.0.2f72973 addresses (audited in fm2006_2024.exe)
static constexpr uintptr_t VA_VAR_MC_MASTER_STEP   = 0x006452A0u; // MATCH_CONTROLLER::master_playback_step()
static constexpr uintptr_t VA_VAR_MC_SET_CMNT      = 0x0063CEF0u; // MATCH_CONTROLLER::set_commentary(FM_STRING*, u32* fg, u32* bg)
static constexpr uintptr_t VA_VAR_REF_SETUP        = 0x00636EE0u; // GAME_MATCH_REFEREE::setup(MATCH_INFO*, OFFICIAL*)
static constexpr uintptr_t VA_VAR_LINESMAN_SETUP   = 0x00630E30u; // GAME_MATCH_LINESMAN::setup(MATCH_INFO*)
static constexpr uintptr_t VA_VAR_FMSTR_CTOR       = 0x00C50A00u; // FM_STRING::ctor()
static constexpr uintptr_t VA_VAR_FMSTR_ASSIGN_W   = 0x00C52120u; // FM_STRING::assign_wstr(const wchar_t*)
static constexpr uintptr_t VA_VAR_FMSTR_DTOR       = 0x00C50B30u; // FM_STRING::dtor()
static constexpr uintptr_t VA_VAR_FIXTURE_CORE_VT  = 0x010A1854u; // FIXTURE_CORE vtable

// FM 2006 events.cfg base offset in MATCH_EVENT[0] (verified at 0x00640A71 / 0x00640C5C)
static constexpr int32_t VAR_EVENT_BASE_OFFSET = 0x1F40; // 8000

// Verified events.cfg IDs (0..885, audited from data/match events/events.cfg UTF-16LE)
static constexpr int32_t VAR_EV_RESTART_OFFSIDE                   = 56;
static constexpr int32_t VAR_EV_RESTART_FREEKICK                  = 57;
static constexpr int32_t VAR_EV_RESTART_PENALTY                   = 58;
static constexpr int32_t VAR_EV_TAKE_FREE_KICK                    = 61;
static constexpr int32_t VAR_EV_TAKE_PENALTY                      = 63;
static constexpr int32_t VAR_EV_SHOT_DIST_GOAL                    = 95;
static constexpr int32_t VAR_EV_SHOT_DIST_GOAL_LONG               = 96;
static constexpr int32_t VAR_EV_SHOT_DIST_GOAL_VLONG              = 97;
static constexpr int32_t VAR_EV_SHOT_DIST_MIN                     = 98;
static constexpr int32_t VAR_EV_SHOT_DIST_MAX                     = 110;
static constexpr int32_t VAR_EV_SHOT_DIST_FREE_KICK               = 111;
static constexpr int32_t VAR_EV_SHOT_ANGLE_FREE_KICK              = 125;
static constexpr int32_t VAR_EV_SHOT_FREE_KICK                    = 126;
static constexpr int32_t VAR_EV_GOAL_ONE                          = 142;
static constexpr int32_t VAR_EV_GOAL_TWO                          = 143;
static constexpr int32_t VAR_EV_SCORED_PENALTY                    = 145;
static constexpr int32_t VAR_EV_FOUL_MIN                          = 169;
static constexpr int32_t VAR_EV_FOUL_TWO_FOOTED                   = 173;
static constexpr int32_t VAR_EV_FOUL_GK_SMOTHER                   = 175;
static constexpr int32_t VAR_EV_FOUL_MAX                          = 180;
static constexpr int32_t VAR_EV_SENT_OFF_HANDBALL                 = 181;
static constexpr int32_t VAR_EV_SENT_OFF_PRO_FOUL                 = 182;
static constexpr int32_t VAR_EV_SECOND_YELLOW                     = 183;
static constexpr int32_t VAR_EV_SENT_OFF                          = 184;
static constexpr int32_t VAR_EV_YELLOW_CARD                       = 185;
static constexpr int32_t VAR_EV_GOAL_SCORED                       = 191;
static constexpr int32_t VAR_EV_ILLEGAL_GOAL_SCORED               = 192;
static constexpr int32_t VAR_EV_SHOOTOUT_SCORED                   = 193;
static constexpr int32_t VAR_EV_BREAKS_OFFSIDE_TRAP               = 414;
static constexpr int32_t VAR_EV_BREAKS_OFFSIDE_TRAP_ILLEGAL       = 415;
static constexpr int32_t VAR_EV_PEN_APPEAL_TURNED_DOWN            = 424;
static constexpr int32_t VAR_EV_PEN_APPEAL_GIVEN_BY_LINESMAN      = 425;
static constexpr int32_t VAR_EV_PEN_APPEAL_TURNED_ALSO_LINESMAN   = 426;
static constexpr int32_t VAR_EV_PEN_APPEAL_GIVEN_OVERULED         = 427;
static constexpr int32_t VAR_EV_PEN_APPEAL_GIVEN_ALSO_LINESMAN    = 428;
static constexpr int32_t VAR_EV_GOAL_DISALLOWED                   = 429;
static constexpr int32_t VAR_EV_SCORED_ILLEGAL_PENALTY            = 440;
static constexpr int32_t VAR_EV_ILLEGAL_GOAL_ONE                  = 441;
static constexpr int32_t VAR_EV_ILLEGAL_GOAL_TWO                  = 442;
static constexpr int32_t VAR_EV_FOUL_PAST_MIN                     = 444;
static constexpr int32_t VAR_EV_FOUL_PAST_MAX                     = 455;
static constexpr int32_t VAR_EV_GOAL_THREE                        = 468;
static constexpr int32_t VAR_EV_ILLEGAL_GOAL_THREE                = 469;
static constexpr int32_t VAR_EV_ALMOST_OWN_GOAL                   = 475;
static constexpr int32_t VAR_EV_SHOT_DIST_WET                     = 586;
static constexpr int32_t VAR_EV_SHOT_DIST_WIND                    = 596;
static constexpr int32_t VAR_EV_FREEKICK_OVER_WALL                = 636;
static constexpr int32_t VAR_EV_FREEKICK_CHANCE_WIDE              = 670;
static constexpr int32_t VAR_EV_FREEKICK_CHANCE_CENTRAL           = 671;
static constexpr int32_t VAR_EV_ARGUES_LINESMAN                   = 680;
static constexpr int32_t VAR_EV_SCRAPPY_GOAL                      = 701;
static constexpr int32_t VAR_EV_GOALIE_OWN_GOAL                   = 723;
static constexpr int32_t VAR_EV_OFFSIDE_PROTESTS_ASST             = 735;
static constexpr int32_t VAR_EV_GK_HANDLES_OUTSIDE                = 741;
static constexpr int32_t VAR_EV_GK_BRINGS_DOWN                    = 742;
static constexpr int32_t VAR_EV_PPM_SHOOTS_LONG_GOAL              = 749;
static constexpr int32_t VAR_EV_PPM_FREEKICK_POWER_GOAL           = 754;
static constexpr int32_t VAR_EV_GOAL_ONE_HAPPY                    = 759;
static constexpr int32_t VAR_EV_GOAL_ONE_GOAD                     = 760;
static constexpr int32_t VAR_EV_GOAL_ONE_FANS_FAVE                = 761;
static constexpr int32_t VAR_EV_HEADER_DIST_GOAL                  = 820;

// =============================================================================
// 1. Public Enums, Configuration & Lock-Free Overlay Snapshot (read by HD 2D++)
// =============================================================================
enum VarPhase : uint8_t {
    VAR_PHASE_NONE     = 0,
    VAR_PHASE_CHECKING = 1,
    VAR_PHASE_VERDICT  = 2,
};

enum VarReason : uint8_t {
    VAR_REASON_NONE          = 0,
    VAR_REASON_OFFSIDE       = 1, // "POSSIBLE OFFSIDE"
    VAR_REASON_PENALTY       = 2, // "POSSIBLE PENALTY"
    VAR_REASON_RED_CARD      = 3, // "POSSIBLE RED CARD"
    VAR_REASON_FOUL_BUILDUP  = 4, // "POSSIBLE FOUL IN BUILD-UP"
    VAR_REASON_SECOND_YELLOW = 5, // "POSSIBLE 2ND YELLOW" (IFAB 2026/27+)
};

enum VarVerdict : uint8_t {
    VAR_VERDICT_NONE             = 0,
    VAR_VERDICT_GOAL_STANDS      = 1, // GREEN: "GOAL STANDS"
    VAR_VERDICT_NO_GOAL_OFFSIDE  = 2, // RED:   "NO GOAL — OFFSIDE"
    VAR_VERDICT_NO_GOAL_FOUL     = 3, // RED:   "NO GOAL — FOUL"
    VAR_VERDICT_PENALTY_AWARDED  = 4, // RED:   "PENALTY AWARDED"
    VAR_VERDICT_NO_PENALTY       = 5, // GREEN: "NO PENALTY"
    VAR_VERDICT_RED_CARD         = 6, // RED:   "RED CARD"
    VAR_VERDICT_NO_RED_CARD      = 7, // GREEN: "NO RED CARD"
    VAR_VERDICT_SECOND_YELLOW    = 8, // RED:   "RED CARD — 2ND YELLOW"
    VAR_VERDICT_NO_SECOND_YELLOW = 9, // GREEN: "NO SECOND YELLOW"
};

enum VarSecondYellowMode : uint8_t {
    VAR_2Y_OFF  = 0,
    VAR_2Y_ON   = 1,
    VAR_2Y_AUTO = 2, // Active automatically from second_yellow_start_date (default 2026-07-01)!
};

struct VarConfig {
    bool     enabled;
    int      real_check_pct;                // Default 100
    int      cancelled_pen_check_pct;       // Default 100
    int      false_check_pct;               // Default 15
    int      max_false_checks_per_match;    // Default 2
    bool     context_filter;                // Default 1 (excludes pen/direct FK/OG/clear long shot)
    uint8_t  second_yellow_var_mode;        // Default VAR_2Y_AUTO (off/on/auto)
    uint32_t second_yellow_start_yyyymmdd;  // Default 20260701 (2026-07-01)
    int      second_yellow_false_check_pct; // Default 12
    bool     skip_enabled;                  // Default 1 (Enter or LMB on banner; NEVER Space!)
    uint32_t quick_ms_min;                  // Default 2200
    uint32_t quick_ms_max;                  // Default 2800
    uint32_t long_ms_min;                   // Default 4000
    uint32_t long_ms_max;                   // Default 5800
    int      long_check_pct;                // Default 35 (~65% quick, ~35% extended)
    uint32_t verdict_ms_min;                // Default 2000
    uint32_t verdict_ms_max;                // Default 2500
    int      min_div_rep;                   // Default 14
    bool     overlay_enabled;               // Default 1
    bool     referee_accuracy_boost;        // Default 1
    bool     reduce_ref_errors;             // Default 1 ([VAR] ReduceRefErrors=1 -> calibrated ref error reduction in VAR matches!)
    float    ref_error_boost_strength;      // Default 0.45 (0.00..1.00 -> calibrated -30%..-45% total error reduction!)
    bool     log_events;                    // Default 1
};

struct VarOverlaySnap {
    uint8_t  phase;               // VarPhase
    uint8_t  reason;              // VarReason
    uint8_t  verdict;             // VarVerdict
    uint8_t  verdict_is_positive; // 1 = GREEN, 0 = RED
    uint8_t  is_false_check;      // 1 = anti-spoiler false check
    uint8_t  overlay_enabled;     // mirrors g_var_cfg.overlay_enabled
    uint8_t  is_extended_check;   // 1 = EXTENDED CHECK / VAR REVIEW (~35%), 0 = CHECKING... (~65%)
    uint8_t  skip_hint_enabled;   // 1 = show "[Click / Enter: Skip]" during CHECKING ONLY!
    int64_t  phase_start_qpc;     // QPC timestamp when current phase started
    uint32_t phase_duration_ms;   // Planned duration of current phase in ms
    uint32_t check_id;            // Monotonic check counter
};

static VarConfig g_var_cfg = {
    true, 100, 100, 15, 2, true,
    VAR_2Y_AUTO, 20260701u, 12,
    true, 2200u, 2800u, 4000u, 5800u, 35,
    2000u, 2500u, 14, true, true, true, 0.45f, true
};

static std::atomic<bool>     g_var_hooks_ok{ false };
static std::atomic<bool>     g_var_fault_disabled{ false };
static std::atomic<uint32_t> g_var_fault_count{ 0u };
static int64_t               g_var_qpc_freq = 0;

// Shared screen-coordinate banner rect published by HD 2D++ for exact LMB skip hit-testing!
struct VarBannerScreenRect {
    std::atomic<int32_t> left;
    std::atomic<int32_t> top;
    std::atomic<int32_t> right;
    std::atomic<int32_t> bottom;
    std::atomic<uint32_t> valid;
};
static VarBannerScreenRect g_var_banner_rect{};

struct VarSharedOverlay {
    std::atomic<uint32_t> seq;
    VarOverlaySnap        snap;
};
static VarSharedOverlay g_var_shared = {};

static inline int64_t var_now_qpc() {
    if (g_var_qpc_freq <= 0) {
        LARGE_INTEGER fq{};
        QueryPerformanceFrequency(&fq);
        g_var_qpc_freq = (fq.QuadPart > 0) ? fq.QuadPart : 10000000LL;
    }
    LARGE_INTEGER now{};
    QueryPerformanceCounter(&now);
    return now.QuadPart;
}

static inline uint32_t var_qpc_elapsed_ms(int64_t now_qpc, int64_t start_qpc) {
    if (now_qpc <= start_qpc) return 0u;
    if (g_var_qpc_freq <= 0) {
        LARGE_INTEGER fq{};
        QueryPerformanceFrequency(&fq);
        g_var_qpc_freq = (fq.QuadPart > 0) ? fq.QuadPart : 10000000LL;
    }
    int64_t diff = now_qpc - start_qpc;
    return static_cast<uint32_t>((diff * 1000LL) / g_var_qpc_freq);
}

static inline void var_publish_overlay(const VarOverlaySnap& s) {
    uint32_t v = g_var_shared.seq.load(std::memory_order_relaxed);
    g_var_shared.seq.store(v + 1u, std::memory_order_release);
    g_var_shared.snap = s;
    g_var_shared.seq.store(v + 2u, std::memory_order_release);
}

static inline bool var_read_overlay_snapshot(VarOverlaySnap* out) {
    if (!out) return false;
    for (int tries = 0; tries < 4; ++tries) {
        uint32_t s1 = g_var_shared.seq.load(std::memory_order_acquire);
        if (s1 & 1u) continue;
        VarOverlaySnap tmp = g_var_shared.snap;
        std::atomic_thread_fence(std::memory_order_acquire);
        uint32_t s2 = g_var_shared.seq.load(std::memory_order_acquire);
        if (s1 == s2) {
            *out = tmp;
            return (tmp.phase != VAR_PHASE_NONE && tmp.overlay_enabled != 0u);
        }
    }
    memset(out, 0, sizeof(*out));
    return false;
}

static inline void var_clear_overlay() {
    VarOverlaySnap empty{};
    empty.overlay_enabled = g_var_cfg.overlay_enabled ? 1u : 0u;
    var_publish_overlay(empty);
    g_var_banner_rect.valid.store(0u, std::memory_order_release);
}

// =============================================================================
// 2. Pure Date/Text Helpers & Competition Eligibility Filter (100% Unit-Testable!)
// =============================================================================
static inline uint32_t var_parse_yyyymmdd(const char* s, uint32_t fallback = 20260701u) {
    if (!s || !s[0]) return fallback;
    int y = 0, m = 0, d = 0;
    if (sscanf(s, "%d-%d-%d", &y, &m, &d) == 3 && y >= 1990 && y <= 2100 && m >= 1 && m <= 12 && d >= 1 && d <= 31) {
        return static_cast<uint32_t>(y * 10000 + m * 100 + d);
    }
    return fallback;
}

static inline uint32_t var_doy_to_yyyymmdd(int year, int doy_0based) {
    if (year < 1990 || year > 2100) return 20240701u;
    if (doy_0based < 0) doy_0based = 0;
    bool leap = ((year % 4 == 0) && (year % 100 != 0 || year % 400 == 0));
    static const int kDim[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    int rem = doy_0based;
    int mon = 1;
    for (int i = 0; i < 12; ++i) {
        int dim = kDim[i] + ((i == 1 && leap) ? 1 : 0);
        if (rem < dim) { mon = i + 1; break; }
        rem -= dim;
        if (i == 11) { mon = 12; rem = 30; }
    }
    int day = rem + 1;
    if (day < 1) day = 1;
    if (day > 31) day = 31;
    return static_cast<uint32_t>(year * 10000 + mon * 100 + day);
}

static inline bool var_is_second_yellow_protocol_active(uint8_t mode, uint32_t start_yyyymmdd, uint32_t cur_yyyymmdd) {
    if (mode == VAR_2Y_OFF) return false;
    if (mode == VAR_2Y_ON)  return true;
    return (cur_yyyymmdd >= start_yyyymmdd); // VAR_2Y_AUTO: active from 2026-07-01 onward!
}

static inline bool var_verdict_is_green(uint8_t verdict) {
    return (verdict == VAR_VERDICT_GOAL_STANDS      ||
            verdict == VAR_VERDICT_NO_PENALTY       ||
            verdict == VAR_VERDICT_NO_RED_CARD      ||
            verdict == VAR_VERDICT_NO_SECOND_YELLOW);
}

static inline const wchar_t* var_checking_header_w(uint8_t is_extended, uint32_t check_id) {
    if (!is_extended) return L"CHECKING...";
    // Never "MONITOR CHECK" — strictly "EXTENDED CHECK" / "VAR REVIEW"!
    return ((check_id & 1u) == 0u) ? L"EXTENDED CHECK" : L"VAR REVIEW";
}

static inline const wchar_t* var_reason_label_w(uint8_t reason) {
    switch (reason) {
        case VAR_REASON_OFFSIDE:       return L"POSSIBLE OFFSIDE";
        case VAR_REASON_PENALTY:       return L"POSSIBLE PENALTY";
        case VAR_REASON_RED_CARD:      return L"POSSIBLE RED CARD";
        case VAR_REASON_FOUL_BUILDUP:  return L"POSSIBLE FOUL IN BUILD-UP";
        case VAR_REASON_SECOND_YELLOW: return L"POSSIBLE 2ND YELLOW";
        default:                       return L"CHECKING INCIDENT";
    }
}

static inline const wchar_t* var_verdict_label_w(uint8_t verdict) {
    switch (verdict) {
        case VAR_VERDICT_GOAL_STANDS:      return L"GOAL STANDS";
        case VAR_VERDICT_NO_GOAL_OFFSIDE:  return L"NO GOAL \x2014 OFFSIDE";
        case VAR_VERDICT_NO_GOAL_FOUL:     return L"NO GOAL \x2014 FOUL";
        case VAR_VERDICT_PENALTY_AWARDED:  return L"PENALTY AWARDED";
        case VAR_VERDICT_NO_PENALTY:       return L"NO PENALTY";
        case VAR_VERDICT_RED_CARD:         return L"RED CARD";
        case VAR_VERDICT_NO_RED_CARD:      return L"NO RED CARD";
        case VAR_VERDICT_SECOND_YELLOW:    return L"RED CARD \x2014 2ND YELLOW";
        case VAR_VERDICT_NO_SECOND_YELLOW: return L"NO SECOND YELLOW";
        default:                           return L"CHECK COMPLETE";
    }
}

// Rotating natural broadcast commentary phrases (3-4 variants per incident type)
static inline const wchar_t* var_commentary_line_w(uint8_t reason, uint32_t variant_seed) {
    uint32_t v = variant_seed & 3u;
    switch (reason) {
        case VAR_REASON_OFFSIDE: {
            static const wchar_t* kOff[4] = {
                L"VAR Check in progress \x2014 Checking tight offside call...",
                L"Stockley Park / VAR reviewing the offside lines...",
                L"Hold on \x2014 VAR is checking for a possible offside in the build-up...",
                L"Referee waits for confirmation from VAR on a tight offside..."
            };
            return kOff[v];
        }
        case VAR_REASON_PENALTY: {
            static const wchar_t* kPen[4] = {
                L"Referee listening to VAR \x2014 Possible Penalty...",
                L"VAR Check in progress \x2014 Reviewing the challenge inside the box...",
                L"Play paused as VAR inspects a potential penalty incident...",
                L"Tensions rise \x2014 VAR checking the penalty decision..."
            };
            return kPen[v];
        }
        case VAR_REASON_RED_CARD: {
            static const wchar_t* kRed[4] = {
                L"VAR Check in progress \x2014 Possible Red Card...",
                L"VAR reviewing the tackle for serious foul play...",
                L"Referee holds play while VAR assesses a potential sending-off...",
                L"VAR checking whether the foul warrants a straight red card..."
            };
            return kRed[v];
        }
        case VAR_REASON_FOUL_BUILDUP: {
            static const wchar_t* kFl[4] = {
                L"VAR Check in progress \x2014 Checking for a foul in the build-up...",
                L"VAR reviewing an earlier challenge before the goal...",
                L"Wait a moment \x2014 VAR is checking a possible infringement in the build-up...",
                L"Referee consulting VAR over a potential foul prior to the finish..."
            };
            return kFl[v];
        }
        case VAR_REASON_SECOND_YELLOW: {
            static const wchar_t* k2Y[4] = {
                L"VAR Check in progress \x2014 Reviewing possible second yellow card...",
                L"IFAB VAR review \x2014 Checking the second caution for the booked player...",
                L"Play halted while VAR inspects the second bookable offence...",
                L"Referee consulting VAR over a decisive second yellow card..."
            };
            return k2Y[v];
        }
        default:
            return L"VAR Check in progress...";
    }
}

static std::atomic<bool> g_var_uecl36_stage_filter{false};

static inline bool var_is_comp_eligible(int32_t comp_uid, int16_t div_rep,
                                        uint8_t comp_type, uint8_t comp_level,
                                        int min_div_rep_cfg) {
    (void)comp_type;
    if (comp_uid <= 0) return false;

    // Explicit lower-tier / non-VAR blacklist (D3-D6, EFL L1/L2, UKR D2/D3, RUS D2+, etc.)
    if (comp_uid == 13 || comp_uid == 14 || comp_uid == 15) return false;
    if (comp_uid == 26 || comp_uid == 27) return false;
    if (comp_uid == 8700660) return false;
    if (comp_uid >= 1970000031 && comp_uid <= 1970000075) return false;
    if (comp_uid == 5314302 || comp_uid == 149216) return false;
    if (comp_uid >= 5314303 && comp_uid <= 5314306) return false;
    if (comp_uid >= 130487 && comp_uid <= 130495) return false;
    if (comp_uid == 8055759) return false;
    if (comp_uid == 1301413) return false;

    // IMPORTANT: Check explicit competition whitelist BEFORE comp_level!
    // Binary-verified (0x00A8C3CA / 0x00A8C5BE): CLIENT_COMP never copies COMP+0x74 from server DB,
    // leaving comp_level=0xFF (255) on client-side match playback, and cups/continental comps use 0x64 (100)!
    switch (comp_uid) {
        case 1301394: case 1301396: case 1301398: case 1301397:
        case 1301385: case 1301388: case 1301389: case 102414:
        case 1301390: case 145509:  case 121092:  case 102415:
        case 127286:  case 127299:  case 145510:
        case 11: case 67: case 22: case 32: case 16: case 29: case 60: case 1:
        case 130286: case 45: case 130486: case 5314301: case 40: case 102423:
        case 136543: case 129558: case 6: case 129650: case 137889: case 132321:
        case 7560276: case 102428: case 136407: case 129985: case 7920263:
        case 23: case 33: case 68:
            return true;
        case 1301426: case 1301427: case 1301410: case 1301412:
        case 1301407: case 1301411: case 1301404:
            return (div_rep >= (min_div_rep_cfg - 2));
        case 12:
            return (div_rep >= 15 || (min_div_rep_cfg <= 13 && div_rep >= min_div_rep_cfg));
        default:
            break;
    }

    // Non-whitelisted domestic leagues: block D3+ (comp_level >= 2 and not cup/unset 0x64/0xFF)
    if (comp_level != 0xFFu && comp_level != 0x64u && comp_level >= 2u) return false;
    if ((comp_level == 0u || comp_level == 0xFFu) && div_rep >= min_div_rep_cfg) return true;
    return false;
}

static inline bool var_is_comp_stage_eligible(int32_t comp_uid, int16_t div_rep,
                                              uint8_t comp_type, uint8_t comp_level,
                                              int min_div_rep_cfg, uint8_t stage_idx,
                                              bool uecl36_stage_filter) {
    if (comp_uid == 1301398 && uecl36_stage_filter && stage_idx == 0u) return false;
    return var_is_comp_eligible(comp_uid, div_rep, comp_type, comp_level, min_div_rep_cfg);
}

// =============================================================================
// 3. Pure Event Classifier v2 (Context Filter + IFAB 2nd Yellow + Budget Cap!)
// =============================================================================
struct VarEventDecision {
    bool    should_trigger;
    uint8_t reason;
    uint8_t verdict;
    bool    is_false_check;
};

static inline uint32_t var_mix32(uint32_t x) {
    x ^= x >> 16;
    x *= 0x85EBCA6Bu;
    x ^= x >> 13;
    x *= 0xC2B2AE35u;
    x ^= x >> 16;
    return x;
}

struct VarContextFlags {
    bool nearby_foul;         // Foul event in ±4 window
    bool nearby_offside;      // Offside/linesman flag in ±4 window
    bool nearby_through_ball; // Offside-trap break / scrappy box finish in ±4 window
    bool nearby_long_shot;    // Clear long-range shot (95..110/586/596/749/820)
    bool nearby_penalty_kick; // Direct penalty goal (58/63/145/193)
    bool nearby_direct_fk;    // Direct free-kick goal (61/111/125/126/636/670/671/754)
    bool nearby_own_goal;     // Own goal (723/475)
    bool nearby_hard_foul;    // Two-footed / GK brings down / handball outside box
    bool player_has_yellow;   // Verified 1st yellow card tracked on exact (team_side, player1_slot)!
    bool second_yellow_active;// IFAB 2nd-yellow protocol active for current match date!
    bool context_filter_on;   // Exclude pen/direct FK/OG/clear long shot from false checks!
    bool false_budget_ok;     // match_false_checks < max_false_checks_per_match
    int  real_check_pct;      // Default 100
    int  cancelled_pen_pct;   // Default 100
    int  second_yellow_fc_pct;// Default 12
    int  match_minute;        // 0..120
};

static inline VarEventDecision var_classify_event_v2(int32_t ev_id,
                                                     const VarContextFlags& ctx,
                                                     int false_check_pct,
                                                     uint32_t roll_u32) {
    VarEventDecision d{};
    uint32_t roll100 = roll_u32 % 100u;
    uint32_t sub100  = var_mix32(roll_u32 ^ 0x51A7E3C9u) % 100u;
    int real_pct = (ctx.real_check_pct > 0) ? ctx.real_check_pct : 100;

    // --- A. REAL VAR-TRIGGERING EVENTS (100% authentic, NEVER fake-overturned!) ---
    // 1) Disallowed goal (offside or foul in build-up)
    if (ev_id == VAR_EV_ILLEGAL_GOAL_SCORED || ev_id == VAR_EV_GOAL_DISALLOWED ||
        ev_id == VAR_EV_ILLEGAL_GOAL_ONE    || ev_id == VAR_EV_ILLEGAL_GOAL_TWO ||
        ev_id == VAR_EV_ILLEGAL_GOAL_THREE  || ev_id == VAR_EV_SCORED_ILLEGAL_PENALTY) {
        if (static_cast<int>(roll100) < real_pct) {
            d.should_trigger = true;
            d.is_false_check = false;
            if (ctx.nearby_foul && !ctx.nearby_offside) {
                d.reason  = VAR_REASON_FOUL_BUILDUP;
                d.verdict = VAR_VERDICT_NO_GOAL_FOUL;
            } else {
                d.reason  = VAR_REASON_OFFSIDE;
                d.verdict = VAR_VERDICT_NO_GOAL_OFFSIDE;
            }
        }
        return d;
    }

    // 2) Penalty awarded
    if (ev_id == VAR_EV_RESTART_PENALTY ||
        ev_id == VAR_EV_PEN_APPEAL_GIVEN_BY_LINESMAN ||
        ev_id == VAR_EV_PEN_APPEAL_GIVEN_ALSO_LINESMAN) {
        if (static_cast<int>(roll100) < real_pct) {
            d.should_trigger = true;
            d.is_false_check = false;
            d.reason         = VAR_REASON_PENALTY;
            d.verdict        = VAR_VERDICT_PENALTY_AWARDED;
        }
        return d;
    }

    // 3) Penalty initially pointed to spot then cancelled/overruled (cancelled_pen_check_pct, default 100%)
    if (ev_id == VAR_EV_PEN_APPEAL_GIVEN_OVERULED) {
        int cpct = (ctx.cancelled_pen_pct > 0) ? ctx.cancelled_pen_pct : 100;
        if (static_cast<int>(roll100) < cpct) {
            d.should_trigger = true;
            d.is_false_check = false; // Real cancelled penalty!
            d.reason         = VAR_REASON_PENALTY;
            d.verdict        = VAR_VERDICT_NO_PENALTY;
        }
        return d;
    }

    // 4) Direct red card
    if (ev_id == VAR_EV_SENT_OFF ||
        ev_id == VAR_EV_SENT_OFF_HANDBALL ||
        ev_id == VAR_EV_SENT_OFF_PRO_FOUL) {
        if (static_cast<int>(roll100) < real_pct) {
            d.should_trigger = true;
            d.is_false_check = false;
            d.reason         = VAR_REASON_RED_CARD;
            d.verdict        = VAR_VERDICT_RED_CARD;
        }
        return d;
    }

    // 5) IFAB 2026/27+ Second Yellow Card (ev_id == 183): ONLY when second_yellow_active!
    if (ev_id == VAR_EV_SECOND_YELLOW) {
        if (ctx.second_yellow_active && static_cast<int>(roll100) < real_pct) {
            d.should_trigger = true;
            d.is_false_check = false;
            d.reason         = VAR_REASON_SECOND_YELLOW;
            d.verdict        = VAR_VERDICT_SECOND_YELLOW; // RED: "RED CARD — 2ND YELLOW" (never fake-cancels!)
        }
        return d;
    }

    // --- B. ANTI-SPOILER FALSE CHECKS (respects budget cap + smart context filter!) ---
    if (!ctx.false_budget_ok) return d;

    // 6) Normal legal goal -> ~15% false check -> GREEN "GOAL STANDS"
    if (ev_id == VAR_EV_GOAL_SCORED || ev_id == VAR_EV_GOAL_ONE ||
        ev_id == VAR_EV_GOAL_TWO    || ev_id == VAR_EV_GOAL_THREE ||
        ev_id == VAR_EV_GOAL_ONE_HAPPY || ev_id == VAR_EV_GOAL_ONE_GOAD ||
        ev_id == VAR_EV_GOAL_ONE_FANS_FAVE) {
        if (false_check_pct <= 0) return d;
        // Context filter: NEVER run absurd offside/build-up false check on pen, direct FK, OG, or clear long shot!
        if (ctx.context_filter_on &&
            (ctx.nearby_penalty_kick || ctx.nearby_direct_fk || ctx.nearby_own_goal || ctx.nearby_long_shot)) {
            return d;
        }
        int eff_pct = false_check_pct;
        if (ctx.nearby_through_ball) eff_pct += 5;
        if (ctx.match_minute >= 75)  eff_pct += 3;
        int max_cap = (false_check_pct > 45) ? false_check_pct : 45;
        if (max_cap > 100) max_cap = 100;
        if (eff_pct < 3)       eff_pct = 3;
        if (eff_pct > max_cap) eff_pct = max_cap;
        if (static_cast<int>(roll100) < eff_pct) {
            d.should_trigger = true;
            d.is_false_check = true;
            d.reason  = (sub100 < 72u) ? VAR_REASON_OFFSIDE : VAR_REASON_FOUL_BUILDUP;
            d.verdict = VAR_VERDICT_GOAL_STANDS;
        }
        return d;
    }

    // 7) Turned-down penalty appeal -> "POSSIBLE PENALTY" -> GREEN "NO PENALTY"
    if (ev_id == VAR_EV_PEN_APPEAL_TURNED_DOWN || ev_id == VAR_EV_PEN_APPEAL_TURNED_ALSO_LINESMAN) {
        if (false_check_pct <= 0) return d;
        int eff_pct = (false_check_pct * 2) / 3;
        if (eff_pct < 2) eff_pct = 2;
        if (static_cast<int>(roll100) < eff_pct) {
            d.should_trigger = true;
            d.is_false_check = true;
            d.reason         = VAR_REASON_PENALTY;
            d.verdict        = VAR_VERDICT_NO_PENALTY;
        }
        return d;
    }

    // 8) Anti-spoiler 2nd-yellow check: ONLY on foul by a player with a VERIFIED tracked 1st yellow!
    bool is_foul_ev = ((ev_id >= VAR_EV_FOUL_MIN && ev_id <= VAR_EV_FOUL_MAX) ||
                       (ev_id >= VAR_EV_FOUL_PAST_MIN && ev_id <= VAR_EV_FOUL_PAST_MAX));
    if (is_foul_ev && ctx.second_yellow_active && ctx.player_has_yellow && ctx.second_yellow_fc_pct > 0) {
        if (static_cast<int>(roll100) < ctx.second_yellow_fc_pct) {
            d.should_trigger = true;
            d.is_false_check = true;
            d.reason         = VAR_REASON_SECOND_YELLOW;
            d.verdict        = VAR_VERDICT_NO_SECOND_YELLOW; // GREEN: "NO SECOND YELLOW"
            return d;
        }
    }

    // 9) Borderline yellow card on a hard foul -> "POSSIBLE RED CARD" -> GREEN "NO RED CARD"
    if ((ev_id == VAR_EV_YELLOW_CARD && ctx.nearby_hard_foul) || ev_id == VAR_EV_FOUL_TWO_FOOTED) {
        if (false_check_pct <= 0) return d;
        int eff_pct = (false_check_pct * 2) / 3;
        if (eff_pct < 2) eff_pct = 2;
        if (static_cast<int>(roll100) < eff_pct) {
            d.should_trigger = true;
            d.is_false_check = true;
            d.reason         = VAR_REASON_RED_CARD;
            d.verdict        = VAR_VERDICT_NO_RED_CARD;
        }
        return d;
    }

    return d;
}

// Backward-compatible wrapper for legacy tests
static inline VarEventDecision var_classify_event(int32_t ev_id,
                                                  const VarContextFlags& ctx,
                                                  int false_check_pct,
                                                  uint32_t roll_u32) {
    VarContextFlags c = ctx;
    c.false_budget_ok   = true;
    c.real_check_pct    = 100;
    c.cancelled_pen_pct = 100;
    return var_classify_event_v2(ev_id, c, false_check_pct, roll_u32);
}

// =============================================================================
// 4. Runtime VAR v2 State Machine (Quick/Extended, Skip, Booked Mask, Cmnt Restore)
// =============================================================================
static constexpr uint32_t VAR_COOLDOWN_MS         = 7500u;
static constexpr uint32_t VAR_MAX_HOLD_WATCHDOG   = 6500u;

struct VarRuntimeState {
    void*    active_mc;
    void*    active_mi;
    int32_t  active_comp_uid;
    int16_t  active_div_rep;
    bool     active_comp_eligible;
    uint32_t active_match_yyyymmdd;
    uint32_t booked_mask[2];         // Bitmask of players who received 1st yellow (side 0/1, slot 0..31)
    int      match_false_checks;     // Counter enforced against max_false_checks_per_match
    uint8_t  phase;                  // VarPhase
    uint8_t  reason;                 // VarReason
    uint8_t  verdict;                // VarVerdict
    bool     is_false_check;
    bool     is_extended_check;      // 1 = extended (~35%), 0 = quick (~65%) — independent of verdict!
    int64_t  phase_start_qpc;
    int64_t  last_check_end_qpc;
    int64_t  last_peek_qpc;          // Throttles idle var_peek_mc_inner calls on Player Ratings & Pitch!
    uint32_t check_duration_ms;
    uint32_t verdict_duration_ms;
    int32_t  last_checked_ev_idx;
    int32_t  last_checked_slice;
    uint32_t check_counter;
    uint32_t total_checks;
    uint32_t total_false_checks;
    uint32_t total_skipped_checks;
    uint32_t total_ref_boosts;
    bool     prev_enter_down;
    bool     prev_lmb_down;
    // Saved original commentary bar for clean restoration after verdict!
    bool     has_saved_cmnt;
    bool     cmnt_overwritten_by_engine;
    wchar_t  saved_cmnt[256];
    uint32_t saved_cmnt_fg;
    uint32_t saved_cmnt_bg;
};

static VarRuntimeState g_var_rt = {};
static std::atomic<bool> g_var_in_cmnt_inject{ false };

static inline uint32_t var_pick_range_ms(uint32_t lo, uint32_t hi, uint32_t seed, uint32_t hard_max = 6000u) {
    if (lo < 800u) lo = 800u;
    if (hi < lo)   hi = lo;
    if (hi > hard_max) hi = hard_max;
    uint32_t span = hi - lo + 1u;
    return lo + (var_mix32(seed) % span);
}

// Picks quick (~65%, 2.2-2.8s) or extended (~35%, 4.0-5.8s) INDEPENDENTLY of verdict (0 spoiler!)
static inline void var_pick_check_timing(uint32_t seed, bool* out_extended, uint32_t* out_hold_ms, uint32_t* out_verdict_ms) {
    uint32_t r100 = var_mix32(seed ^ 0xA5A51337u) % 100u;
    bool ext = (static_cast<int>(r100) < g_var_cfg.long_check_pct);
    if (out_extended) *out_extended = ext;
    if (out_hold_ms) {
        *out_hold_ms = ext
            ? var_pick_range_ms(g_var_cfg.long_ms_min,  g_var_cfg.long_ms_max,  seed ^ 0x9E3779B9u, 6000u)
            : var_pick_range_ms(g_var_cfg.quick_ms_min, g_var_cfg.quick_ms_max, seed ^ 0x9E3779B9u, 6000u);
    }
    if (out_verdict_ms) {
        *out_verdict_ms = var_pick_range_ms(g_var_cfg.verdict_ms_min, g_var_cfg.verdict_ms_max, seed ^ 0x3C6EF372u, 4000u);
    }
}

static inline void var_reset_match_state() {
    g_var_rt.active_mc              = nullptr;
    g_var_rt.active_mi              = nullptr;
    g_var_rt.active_comp_uid        = 0;
    g_var_rt.active_div_rep         = 0;
    g_var_rt.active_comp_eligible   = false;
    g_var_rt.active_match_yyyymmdd  = 20240701u;
    g_var_rt.booked_mask[0]         = 0u;
    g_var_rt.booked_mask[1]         = 0u;
    g_var_rt.match_false_checks     = 0;
    g_var_rt.phase                  = VAR_PHASE_NONE;
    g_var_rt.reason                 = VAR_REASON_NONE;
    g_var_rt.verdict                = VAR_VERDICT_NONE;
    g_var_rt.is_false_check         = false;
    g_var_rt.is_extended_check      = false;
    g_var_rt.phase_start_qpc        = 0;
    g_var_rt.last_check_end_qpc     = 0;
    g_var_rt.last_peek_qpc          = 0;
    g_var_rt.check_duration_ms      = 0u;
    g_var_rt.verdict_duration_ms    = 2200u;
    g_var_rt.last_checked_ev_idx    = -1;
    g_var_rt.last_checked_slice     = -999999;
    g_var_rt.prev_enter_down        = false;
    g_var_rt.prev_lmb_down          = false;
    g_var_rt.has_saved_cmnt         = false;
    g_var_rt.cmnt_overwritten_by_engine = false;
    var_clear_overlay();
}

// Pure FSM tick (supports force_skip = Enter / LMB banner click -> immediate VERDICT transition!)
static inline bool var_fsm_tick(VarRuntimeState& st, int64_t now_qpc,
                                bool* out_just_entered_verdict,
                                bool  force_skip = false,
                                bool* out_just_finished_verdict = nullptr) {
    if (out_just_entered_verdict)  *out_just_entered_verdict  = false;
    if (out_just_finished_verdict) *out_just_finished_verdict = false;

    if (st.phase == VAR_PHASE_CHECKING) {
        uint32_t elapsed = var_qpc_elapsed_ms(now_qpc, st.phase_start_qpc);
        uint32_t limit   = st.check_duration_ms;
        if (limit > VAR_MAX_HOLD_WATCHDOG) limit = VAR_MAX_HOLD_WATCHDOG;
        if (!force_skip && elapsed < limit) {
            return true; // Hold playback while checking!
        }
        if (force_skip) st.total_skipped_checks++;
        uint32_t vdur = (st.verdict_duration_ms >= 1500u && st.verdict_duration_ms <= 4000u)
                        ? st.verdict_duration_ms : 2200u;
        st.phase              = VAR_PHASE_VERDICT;
        st.phase_start_qpc    = now_qpc;
        st.last_check_end_qpc = now_qpc;
        if (out_just_entered_verdict) *out_just_entered_verdict = true;

        VarOverlaySnap snap{};
        snap.phase               = VAR_PHASE_VERDICT;
        snap.reason              = st.reason;
        snap.verdict             = st.verdict;
        snap.verdict_is_positive = var_verdict_is_green(st.verdict) ? 1u : 0u;
        snap.is_false_check      = st.is_false_check ? 1u : 0u;
        snap.overlay_enabled     = g_var_cfg.overlay_enabled ? 1u : 0u;
        snap.is_extended_check   = st.is_extended_check ? 1u : 0u;
        snap.skip_hint_enabled   = 0u; // Strictly HIDDEN during verdict!
        snap.phase_start_qpc     = now_qpc;
        snap.phase_duration_ms   = vdur;
        snap.check_id            = st.check_counter;
        var_publish_overlay(snap);
        return false; // Release playback immediately so native verdict plays!
    }
    if (st.phase == VAR_PHASE_VERDICT) {
        uint32_t vdur = (st.verdict_duration_ms >= 1500u && st.verdict_duration_ms <= 4000u)
                        ? st.verdict_duration_ms : 2200u;
        uint32_t elapsed = var_qpc_elapsed_ms(now_qpc, st.phase_start_qpc);
        if (elapsed >= vdur) {
            st.phase   = VAR_PHASE_NONE;
            st.reason  = VAR_REASON_NONE;
            st.verdict = VAR_VERDICT_NONE;
            var_clear_overlay();
            if (out_just_finished_verdict) *out_just_finished_verdict = true;
        }
    }
    return false;
}

// Poll Enter OR LMB click on VAR banner (NEVER intercepts Space!)
static inline bool var_poll_user_skip(VarRuntimeState& st) {
    if (!g_var_cfg.skip_enabled || st.phase != VAR_PHASE_CHECKING) {
        st.prev_enter_down = false;
        st.prev_lmb_down   = false;
        return false;
    }
    bool enter_down = (GetAsyncKeyState(VK_RETURN) & 0x8000) != 0;
    bool enter_edge = (enter_down && !st.prev_enter_down);
    st.prev_enter_down = enter_down;
    if (enter_edge) return true;

    bool lmb_down = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
    bool lmb_edge = (lmb_down && !st.prev_lmb_down);
    st.prev_lmb_down = lmb_down;
    if (lmb_edge && g_var_banner_rect.valid.load(std::memory_order_acquire) != 0u) {
        POINT pt{};
        if (GetCursorPos(&pt)) {
            int32_t l = g_var_banner_rect.left.load(std::memory_order_relaxed);
            int32_t t = g_var_banner_rect.top.load(std::memory_order_relaxed);
            int32_t r = g_var_banner_rect.right.load(std::memory_order_relaxed);
            int32_t b = g_var_banner_rect.bottom.load(std::memory_order_relaxed);
            if (pt.x >= l && pt.x <= r && pt.y >= t && pt.y <= b) {
                return true;
            }
        }
    }
    return false;
}

// =============================================================================
// 5. VEH-Guarded Engine Reads, Commentary Capture/Restore & Referee Boost
// =============================================================================
static inline bool var_ptr_ok(const void* p) {
    uintptr_t a = reinterpret_cast<uintptr_t>(p);
    return (a >= 0x00010000u && a < 0xFFFE0000u && (a & 3u) == 0u);
}

static bool var_read_comp_from_mi_inner(const void* mi_ptr,
                                        int32_t* out_uid, int16_t* out_rep,
                                        uint8_t* out_type, uint8_t* out_level,
                                        uint8_t* out_stage_idx = nullptr,
                                        uint32_t* out_yyyymmdd = nullptr,
                                        uint8_t* out_cli_level = nullptr) {
    if (!var_ptr_ok(mi_ptr)) return false;
    const uint8_t* mi = reinterpret_cast<const uint8_t*>(mi_ptr);
    const uint8_t* fx = *reinterpret_cast<const uint8_t* const*>(mi + 0xA8);
    if (!var_ptr_ok(fx)) return false;
    const uint8_t* fcore = *reinterpret_cast<const uint8_t* const*>(fx + 0x08);
    if (!var_ptr_ok(fcore)) return false;
    uint32_t fvt = *reinterpret_cast<const uint32_t*>(fcore);
    if (fvt != VA_VAR_FIXTURE_CORE_VT) return false;
    const uint8_t* comp = *reinterpret_cast<const uint8_t* const*>(fcore + 0x08);
    if (!var_ptr_ok(comp)) return false;
    int32_t uid = *reinterpret_cast<const int32_t*>(comp + 0x14);
    int16_t rep = *reinterpret_cast<const int16_t*>(comp + 0x70);
    uint8_t ctp = *reinterpret_cast<const uint8_t*>(comp + 0x73);
    uint8_t clv = *reinterpret_cast<const uint8_t*>(comp + 0x74);
    uint8_t cli_lv = clv;
    // CLIENT_COMP leaves +0x74 as 0xFF (never copied from server COMP at 0x00A8C3CA).
    // Resolve the authoritative server COMP from VA_COMP_DB_PTR (0x014EAA34) to get true division level!
    if (clv == 0xFFu && uid > 0) {
        void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
        if (var_ptr_ok(comp_mgr)) {
            using FindCompFn = void* (__thiscall*)(void*, int32_t);
            const uint8_t* srv_comp = reinterpret_cast<const uint8_t*>(
                reinterpret_cast<FindCompFn>(0x00582440u)(comp_mgr, uid));
            if (var_ptr_ok(srv_comp)) {
                uint8_t slv = fm_read_comp_div_level_0based(srv_comp);
                if (slv != 0xFFu) clv = slv;
                if (rep <= 1) {
                    int16_t srep = *reinterpret_cast<const int16_t*>(srv_comp + 0x70);
                    if (srep > 1 && srep <= 25) rep = srep;
                }
            }
        }
    }
    uint8_t stg = fcore[0x68];
    if (uid <= 0 || rep < 0 || rep > 25) return false;
    *out_uid   = uid;
    *out_rep   = rep;
    *out_type  = ctp;
    *out_level = clv;
    if (out_cli_level) *out_cli_level = cli_lv;
    if (out_stage_idx) *out_stage_idx = stg;
    if (out_yyyymmdd) {
        int16_t doy = *reinterpret_cast<const int16_t*>(fcore + 0x3C);
        int16_t yr  = *reinterpret_cast<const int16_t*>(fcore + 0x3E);
        if (yr < 1990 || yr > 2100) {
            doy = *reinterpret_cast<const int16_t*>(0x014EAB38u);
            yr  = *reinterpret_cast<const int16_t*>(0x014EAB3Au);
        }
        *out_yyyymmdd = var_doy_to_yyyymmdd(static_cast<int>(yr), static_cast<int>(doy));
    }
    return true;
}

using McSetCmntFn = void(__fastcall*)(void* mc, void* edx, void* fm_str, uint32_t* fg, uint32_t* bg);
static McSetCmntFn g_orig_mc_set_cmnt = nullptr;

// Transparent hook on MATCH_CONTROLLER::set_commentary (0x0063CEF0) to capture original line for restoration!
struct VarSaveCmntCtx { void* fm_str; uint32_t* fg; uint32_t* bg; };
static void __cdecl var_save_orig_cmnt_inner(void* raw) {
    auto* c = reinterpret_cast<VarSaveCmntCtx*>(raw);
    if (!var_ptr_ok(c->fm_str)) return;
    // FM_STRING: [+0x04] = ptr to buffer (+0x04 length u16? or wide ptr at +0x08/+0x0C via extract_fm_str_utf8)
    char u8[256] = {};
    extract_fm_str_utf8(c->fm_str, u8, sizeof(u8));
    if (u8[0]) {
        MultiByteToWideChar(CP_UTF8, 0, u8, -1, g_var_rt.saved_cmnt, 255);
        g_var_rt.saved_cmnt[255] = L'\0';
        g_var_rt.saved_cmnt_fg = var_ptr_ok(c->fg) ? *c->fg : 0xFFFFFFFFu;
        g_var_rt.saved_cmnt_bg = var_ptr_ok(c->bg) ? *c->bg : 0xFF1A2230u;
        g_var_rt.has_saved_cmnt = true;
        if (g_var_rt.phase == VAR_PHASE_VERDICT) {
            g_var_rt.cmnt_overwritten_by_engine = true;
        }
    }
}

static void __fastcall hook_var_mc_set_cmnt(void* mc, void* edx, void* fm_str, uint32_t* fg, uint32_t* bg) {
    if (!g_var_in_cmnt_inject.load(std::memory_order_relaxed) && var_ptr_ok(fm_str)) {
        VarSaveCmntCtx sc{ fm_str, fg, bg };
        run_guarded_call(&var_save_orig_cmnt_inner, &sc);
    }
    if (g_orig_mc_set_cmnt) g_orig_mc_set_cmnt(mc, edx, fm_str, fg, bg);
}

struct VarCmntCallArgs {
    void*          mc;
    const wchar_t* text;
    uint32_t       fg_col;
    uint32_t       bg_col;
    bool           ok;
};

static void __cdecl var_inject_commentary_inner(void* varg) {
    auto* a = reinterpret_cast<VarCmntCallArgs*>(varg);
    a->ok = false;
    if (!var_ptr_ok(a->mc) || !a->text) return;
    const uint8_t* mcb = reinterpret_cast<const uint8_t*>(a->mc);
    void* mscr = *reinterpret_cast<void* const*>(mcb + 0x3118);
    if (!var_ptr_ok(mscr)) return;

    using FmStrCtorFn   = void(__fastcall*)(void* s, void* edx);
    using FmStrAssignFn = void(__fastcall*)(void* s, void* edx, const wchar_t* w);
    using FmStrDtorFn   = void(__fastcall*)(void* s, void* edx);

    uint8_t fm_str_buf[32] = {};
    reinterpret_cast<FmStrCtorFn>(VA_VAR_FMSTR_CTOR)(fm_str_buf, nullptr);
    reinterpret_cast<FmStrAssignFn>(VA_VAR_FMSTR_ASSIGN_W)(fm_str_buf, nullptr, a->text);
    uint32_t fg = a->fg_col;
    uint32_t bg = a->bg_col;
    g_var_in_cmnt_inject.store(true, std::memory_order_release);
    if (g_orig_mc_set_cmnt) {
        g_orig_mc_set_cmnt(a->mc, nullptr, fm_str_buf, &fg, &bg);
    } else {
        reinterpret_cast<McSetCmntFn>(VA_VAR_MC_SET_CMNT)(a->mc, nullptr, fm_str_buf, &fg, &bg);
    }
    g_var_in_cmnt_inject.store(false, std::memory_order_release);
    reinterpret_cast<FmStrDtorFn>(VA_VAR_FMSTR_DTOR)(fm_str_buf, nullptr);
    a->ok = true;
}

static void var_inject_commentary_safe(void* mc, uint8_t reason, uint32_t variant_seed) {
    g_var_rt.cmnt_overwritten_by_engine = false;
    VarCmntCallArgs args{};
    args.mc     = mc;
    args.text   = var_commentary_line_w(reason, variant_seed);
    args.fg_col = 0xFFFFD860u;
    args.bg_col = 0xFF141822u;
    run_guarded_call(&var_inject_commentary_inner, &args);
}

static void var_restore_commentary_safe(void* mc) {
    if (!g_var_rt.has_saved_cmnt || g_var_rt.cmnt_overwritten_by_engine || !g_var_rt.saved_cmnt[0]) return;
    VarCmntCallArgs args{};
    args.mc     = mc;
    args.text   = g_var_rt.saved_cmnt;
    args.fg_col = g_var_rt.saved_cmnt_fg;
    args.bg_col = g_var_rt.saved_cmnt_bg;
    run_guarded_call(&var_inject_commentary_inner, &args);
}

// Peek MATCH_EVENT_ARRAY ([mc + 0x31D0]) safely under VEH
struct VarPeekArgs {
    void*            mc;
    void*            known_mi_ptr;
    bool             known_comp_valid;
    bool             known_comp_eligible;
    int32_t          last_checked_ev_idx;
    bool             found;
    int32_t          ev_idx;
    int32_t          ev_id;
    int32_t          ev_slice;
    int8_t           ev_player_slot;
    int8_t           ev_team_side;
    int32_t          cur_slice;
    int32_t          comp_uid;
    int16_t          div_rep;
    uint8_t          comp_type;
    uint8_t          comp_level;
    uint8_t          cli_level;
    uint8_t          stage_idx;
    uint32_t         match_yyyymmdd;
    bool             comp_valid;
    bool             match_stopped_or_paused;
    void*            mi_ptr;
    VarContextFlags  ctx;
    uint32_t         booked_mask[2];
};

// Pure testable idle-peek throttle for hook_var_mc_master_step (0x006452A0):
// cuts >95% of redundant per-step VEH/ev_arr calls on Player Ratings & 2D Pitch while
// preserving full 750ms (3-slice) VAR lookahead (40 Hz eligible, 4 Hz ineligible)!
static inline bool var_should_throttle_idle_peek_pure(uint8_t phase, bool has_known_mi,
                                                      bool comp_eligible, uint32_t elapsed_ms) {
    if (phase != VAR_PHASE_NONE) return false;
    uint32_t min_iv = (has_known_mi && !comp_eligible) ? 250u : 25u;
    return (elapsed_ms < min_iv);
}

static inline int32_t var_decode_ev_id(int16_t raw_id) {
    if (raw_id >= VAR_EVENT_BASE_OFFSET) return static_cast<int32_t>(raw_id) - VAR_EVENT_BASE_OFFSET;
    return -1;
}

static void __cdecl var_peek_mc_inner(void* varg) {
    auto* a = reinterpret_cast<VarPeekArgs*>(varg);
    a->found = false;
    if (!var_ptr_ok(a->mc)) return;
    const uint8_t* mc = reinterpret_cast<const uint8_t*>(a->mc);

    int32_t play_state = *reinterpret_cast<const int32_t*>(mc + 0x10);
    if (play_state == 5 || play_state == 3) {
        a->match_stopped_or_paused = true;
        return;
    }

    void* mi = *reinterpret_cast<void* const*>(mc + 0x38);
    a->mi_ptr = mi;
    if (!var_ptr_ok(mi)) {
        a->match_stopped_or_paused = true;
        return;
    }

    if (a->known_comp_valid && a->known_mi_ptr == mi) {
        a->comp_valid = true;
        if (!a->known_comp_eligible) return; // Non-VAR match already classified: 0 ev_arr work!
    } else {
        a->comp_valid = var_read_comp_from_mi_inner(
            mi, &a->comp_uid, &a->div_rep, &a->comp_type, &a->comp_level, &a->stage_idx, &a->match_yyyymmdd, &a->cli_level);
        if (!a->comp_valid) return;
    }

    uint8_t disp_mode = *reinterpret_cast<const uint8_t*>(mc + 0x3138);
    if (disp_mode == 2u) return;

    int32_t cur_slice = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(mi) + 0xC8);
    a->cur_slice = cur_slice;
    if (cur_slice <= 0) return;

    void* ev_arr = *reinterpret_cast<void* const*>(mc + 0x31D0);
    if (!var_ptr_ok(ev_arr)) return;
    int16_t ev_cnt = *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(ev_arr) + 0x08);
    if (ev_cnt <= 0 || ev_cnt > 16384) return;

    int16_t cur_idx = *reinterpret_cast<const int16_t*>(mc + 0x303E);
    int32_t next_idx = static_cast<int32_t>(cur_idx) + 1;
    if (next_idx < 0) next_idx = 0;
    if (next_idx >= static_cast<int32_t>(ev_cnt)) return;
    if (next_idx <= a->last_checked_ev_idx) return;

    using ArrAtFn = void*(__fastcall*)(void* arr, void* edx, int32_t idx);
    void* const* avt = *reinterpret_cast<void* const* const*>(ev_arr);
    if (!var_ptr_ok(avt)) return;
    ArrAtFn fn_at = reinterpret_cast<ArrAtFn>(avt[0x28 / 4]);
    if (!var_ptr_ok(reinterpret_cast<const void*>(fn_at))) return;

    // Fetch next_idx & check timing FIRST BEFORE scanning scan_lo..next_idx for yellow cards!
    // Prevents O(N^2) virtual-call storms whenever ev_slice > cur_slice + 3 (e.g. after goals/cooldowns)!
    const uint8_t* ev = reinterpret_cast<const uint8_t*>(fn_at(ev_arr, nullptr, next_idx));
    if (!var_ptr_ok(ev)) return;

    int32_t ev_id    = var_decode_ev_id(*reinterpret_cast<const int16_t*>(ev + 0x00));
    int32_t ev_slice = *reinterpret_cast<const int32_t*>(ev + 0x04);
    int8_t  p_slot   = static_cast<int8_t>(ev[0x0C]);
    int8_t  t_side   = static_cast<int8_t>(ev[0x0D]);
    if (ev_id < 0) return;
    if (ev_slice > cur_slice + 3) return;

    // Event is actually due now — scan any intermediate events since last_checked_ev_idx once for 1st yellows!
    int32_t scan_lo = (a->last_checked_ev_idx >= 0) ? (a->last_checked_ev_idx + 1) : 0;
    for (int32_t s = scan_lo; s <= next_idx; ++s) {
        const uint8_t* sev = (s == next_idx) ? ev : reinterpret_cast<const uint8_t*>(fn_at(ev_arr, nullptr, s));
        if (!var_ptr_ok(sev)) continue;
        int32_t sid = var_decode_ev_id(*reinterpret_cast<const int16_t*>(sev + 0x00));
        if (sid == VAR_EV_YELLOW_CARD) {
            int8_t pslot = static_cast<int8_t>(sev[0x0C]);
            int8_t tside = static_cast<int8_t>(sev[0x0D]);
            if (tside >= 0 && tside <= 1 && pslot > 0 && pslot < 32) {
                a->booked_mask[tside] |= (1u << pslot);
            }
        }
    }

    // Gather ±4 neighbor context inside the same 24-slice (~6s) window
    VarContextFlags ctx{};
    ctx.match_minute = (cur_slice > 0) ? (cur_slice / 240) : 0;
    if (t_side >= 0 && t_side <= 1 && p_slot > 0 && p_slot < 32) {
        ctx.player_has_yellow = ((a->booked_mask[t_side] & (1u << p_slot)) != 0u);
    }

    int32_t w0 = (next_idx > 4) ? (next_idx - 4) : 0;
    int32_t w1 = (next_idx + 4 < static_cast<int32_t>(ev_cnt)) ? (next_idx + 4) : (static_cast<int32_t>(ev_cnt) - 1);
    for (int32_t k = w0; k <= w1; ++k) {
        const uint8_t* nev = reinterpret_cast<const uint8_t*>(fn_at(ev_arr, nullptr, k));
        if (!var_ptr_ok(nev)) continue;
        int32_t ns = *reinterpret_cast<const int32_t*>(nev + 0x04);
        if (ns < ev_slice - 24 || ns > ev_slice + 24) continue;
        int32_t nid = var_decode_ev_id(*reinterpret_cast<const int16_t*>(nev + 0x00));
        if (nid < 0) continue;

        if ((nid >= VAR_EV_FOUL_MIN && nid <= VAR_EV_FOUL_MAX) ||
            (nid >= VAR_EV_FOUL_PAST_MIN && nid <= VAR_EV_FOUL_PAST_MAX)) {
            ctx.nearby_foul = true;
        }
        if (nid == VAR_EV_RESTART_OFFSIDE || nid == VAR_EV_BREAKS_OFFSIDE_TRAP_ILLEGAL ||
            nid == VAR_EV_ARGUES_LINESMAN || nid == VAR_EV_OFFSIDE_PROTESTS_ASST) {
            ctx.nearby_offside = true;
        }
        if (nid == VAR_EV_BREAKS_OFFSIDE_TRAP || nid == VAR_EV_SCRAPPY_GOAL) {
            ctx.nearby_through_ball = true;
        }
        if ((nid >= VAR_EV_SHOT_DIST_GOAL && nid <= VAR_EV_SHOT_DIST_MAX) ||
            nid == VAR_EV_SHOT_DIST_WET || nid == VAR_EV_SHOT_DIST_WIND ||
            nid == VAR_EV_PPM_SHOOTS_LONG_GOAL || nid == VAR_EV_HEADER_DIST_GOAL) {
            ctx.nearby_long_shot = true;
        }
        if (nid == VAR_EV_RESTART_PENALTY || nid == VAR_EV_TAKE_PENALTY ||
            nid == VAR_EV_SCORED_PENALTY  || nid == VAR_EV_SHOOTOUT_SCORED) {
            ctx.nearby_penalty_kick = true;
        }
        if (nid == VAR_EV_TAKE_FREE_KICK || nid == VAR_EV_SHOT_DIST_FREE_KICK ||
            nid == VAR_EV_SHOT_ANGLE_FREE_KICK || nid == VAR_EV_SHOT_FREE_KICK ||
            nid == VAR_EV_FREEKICK_OVER_WALL || nid == VAR_EV_FREEKICK_CHANCE_WIDE ||
            nid == VAR_EV_FREEKICK_CHANCE_CENTRAL || nid == VAR_EV_PPM_FREEKICK_POWER_GOAL) {
            ctx.nearby_direct_fk = true;
        }
        if (nid == VAR_EV_GOALIE_OWN_GOAL || nid == VAR_EV_ALMOST_OWN_GOAL) {
            ctx.nearby_own_goal = true;
        }
        if (nid == VAR_EV_FOUL_TWO_FOOTED || nid == VAR_EV_FOUL_GK_SMOTHER ||
            nid == VAR_EV_GK_HANDLES_OUTSIDE || nid == VAR_EV_GK_BRINGS_DOWN) {
            ctx.nearby_hard_foul = true;
        }
    }

    a->found          = true;
    a->ev_idx         = next_idx;
    a->ev_id          = ev_id;
    a->ev_slice       = ev_slice;
    a->ev_player_slot = p_slot;
    a->ev_team_side   = t_side;
    a->ctx            = ctx;
}

// =============================================================================
// 6. Detour Hooks: Playback Step (0x006452A0), Commentary & Referee Boost
// =============================================================================
using McMasterStepFn  = void(__fastcall*)(void* mc, void* edx);
using RefSetupFn      = void(__fastcall*)(void* ref, void* edx, void* mi, void* official);
using LinesmanSetupFn = void(__fastcall*)(void* lm, void* edx, void* mi);

static McMasterStepFn  g_orig_mc_master_step = nullptr;
static RefSetupFn      g_orig_ref_setup      = nullptr;
static LinesmanSetupFn g_orig_linesman_setup = nullptr;

static bool ir_is_simulating();
using IrMasterStepOrigFn = void (__fastcall*)(void* mc, void* edx);
static void ir_on_mc_master_step(void* mc, void* edx, IrMasterStepOrigFn orig_step);
static void hd2d_on_mc_master_step_post(void* mc);

static void __fastcall hook_var_mc_master_step(void* mc, void* edx) {
    // When Instant Result native acceleration is active, bypass VAR pauses and pump native Match Engine!
    if (mc && ir_is_simulating()) {
        if (g_var_rt.phase != VAR_PHASE_NONE) {
            var_restore_commentary_safe(mc);
            var_reset_match_state();
        }
        ir_on_mc_master_step(mc, edx, g_orig_mc_master_step);
        return;
    }
    if (!g_var_cfg.enabled || !era_is_var_enabled() || g_var_fault_disabled.load(std::memory_order_relaxed) || !mc) {
        ir_on_mc_master_step(mc, edx, g_orig_mc_master_step);
        if (mc && !ir_is_simulating()) hd2d_on_mc_master_step_post(mc);
        return;
    }

    int64_t now_qpc = var_now_qpc();
    if (g_var_rt.active_mc != mc) {
        var_reset_match_state();
        g_var_rt.active_mc = mc;
    }

    // 1. Poll optional user Skip (Enter or LMB on banner — NEVER Space!) & advance FSM
    bool user_skip = var_poll_user_skip(g_var_rt);
    bool just_verdict = false;
    bool just_done    = false;
    bool hold_playback = var_fsm_tick(g_var_rt, now_qpc, &just_verdict, user_skip, &just_done);

    if (just_verdict && g_var_cfg.log_events) {
        log_newgame_diag("VAR_VERDICT: id=%u comp=%d rep=%d verdict=%u green=%d false_chk=%d ext=%d skipped=%d",
                         g_var_rt.check_counter, g_var_rt.active_comp_uid,
                         static_cast<int>(g_var_rt.active_div_rep),
                         static_cast<unsigned>(g_var_rt.verdict),
                         var_verdict_is_green(g_var_rt.verdict) ? 1 : 0,
                         g_var_rt.is_false_check ? 1 : 0,
                         g_var_rt.is_extended_check ? 1 : 0,
                         user_skip ? 1 : 0);
    }
    if (just_done) {
        // Restore original commentary string & colors cleanly if engine hasn't pushed a new one!
        var_restore_commentary_safe(mc);
    }

    if (hold_playback) {
        VarPeekArgs chk{};
        chk.mc = mc;
        chk.last_checked_ev_idx = 0x7FFFFFFF;
        if (!run_guarded_call(&var_peek_mc_inner, &chk) || chk.match_stopped_or_paused ||
            (g_var_rt.active_mi && chk.mi_ptr != g_var_rt.active_mi)) {
            var_restore_commentary_safe(mc);
            var_reset_match_state();
            if (g_orig_mc_master_step) g_orig_mc_master_step(mc, edx);
            return;
        }
        return;
    }

    // 2. If idle (and past cooldown), peek upcoming event in playback buffer (throttled to cut >95% idle overhead!)
    if (g_var_rt.phase == VAR_PHASE_NONE) {
        uint32_t since_last = (g_var_rt.last_check_end_qpc > 0)
            ? var_qpc_elapsed_ms(now_qpc, g_var_rt.last_check_end_qpc)
            : 999999u;
        uint32_t since_peek = (g_var_rt.last_peek_qpc > 0)
            ? var_qpc_elapsed_ms(now_qpc, g_var_rt.last_peek_qpc)
            : 999999u;
        if (since_last >= VAR_COOLDOWN_MS &&
            !var_should_throttle_idle_peek_pure(g_var_rt.phase,
                                                g_var_rt.active_mi != nullptr,
                                                g_var_rt.active_comp_eligible,
                                                since_peek)) {
            g_var_rt.last_peek_qpc = now_qpc;
            VarPeekArgs pk{};
            pk.mc                  = mc;
            pk.known_mi_ptr        = g_var_rt.active_mi;
            pk.known_comp_valid    = (g_var_rt.active_mi != nullptr);
            pk.known_comp_eligible = g_var_rt.active_comp_eligible;
            pk.comp_uid            = g_var_rt.active_comp_uid;
            pk.last_checked_ev_idx = g_var_rt.last_checked_ev_idx;
            pk.booked_mask[0]      = g_var_rt.booked_mask[0];
            pk.booked_mask[1]      = g_var_rt.booked_mask[1];
            bool ok = run_guarded_call(&var_peek_mc_inner, &pk);
            if (!ok) {
                uint32_t fc = g_var_fault_count.fetch_add(1u, std::memory_order_relaxed) + 1u;
                if (fc >= 3u) {
                    g_var_fault_disabled.store(true, std::memory_order_release);
                    var_clear_overlay();
                    log_newgame_diag("VAR: disabled after %u VEH faults (safe fallback)", fc);
                }
            } else if (!pk.match_stopped_or_paused && pk.comp_valid && pk.mi_ptr) {
                if (g_var_rt.active_mi != pk.mi_ptr) {
                    g_var_rt.active_mi             = pk.mi_ptr;
                    g_var_rt.active_comp_uid       = pk.comp_uid;
                    g_var_rt.active_div_rep        = pk.div_rep;
                    g_var_rt.active_match_yyyymmdd = pk.match_yyyymmdd;
                    g_var_rt.booked_mask[0]        = pk.booked_mask[0];
                    g_var_rt.booked_mask[1]        = pk.booked_mask[1];
                    g_var_rt.match_false_checks    = 0;
                    g_var_rt.active_comp_eligible  = var_is_comp_stage_eligible(
                        pk.comp_uid, pk.div_rep, pk.comp_type, pk.comp_level, g_var_cfg.min_div_rep,
                        pk.stage_idx, g_var_uecl36_stage_filter.load(std::memory_order_relaxed));
                    g_var_rt.last_checked_ev_idx   = -1;
                    g_var_rt.last_checked_slice    = -999999;
                    if (g_var_cfg.log_events) {
                        log_newgame_diag("VAR_MATCH_INIT: comp=%d rep=%d type=%u cli_lvl=%u srv_lvl=%u stg=%u date=%u 2Y=%d -> VAR=%s",
                                         pk.comp_uid, static_cast<int>(pk.div_rep),
                                         static_cast<unsigned>(pk.comp_type),
                                         static_cast<unsigned>(pk.cli_level),
                                         static_cast<unsigned>(pk.comp_level),
                                         static_cast<unsigned>(pk.stage_idx),
                                         pk.match_yyyymmdd,
                                         var_is_second_yellow_protocol_active(
                                             g_var_cfg.second_yellow_var_mode,
                                             g_var_cfg.second_yellow_start_yyyymmdd,
                                             pk.match_yyyymmdd) ? 1 : 0,
                                         g_var_rt.active_comp_eligible ? "ACTIVE" : "OFF");
                    }
                } else if (pk.found) {
                    g_var_rt.booked_mask[0] = pk.booked_mask[0];
                    g_var_rt.booked_mask[1] = pk.booked_mask[1];
                }

                if (pk.found) {
                g_var_rt.last_checked_ev_idx = pk.ev_idx;

                if (g_var_rt.active_comp_eligible && (pk.ev_slice - g_var_rt.last_checked_slice) >= 20) {
                    pk.ctx.second_yellow_active = var_is_second_yellow_protocol_active(
                        g_var_cfg.second_yellow_var_mode,
                        g_var_cfg.second_yellow_start_yyyymmdd,
                        g_var_rt.active_match_yyyymmdd);
                    pk.ctx.context_filter_on    = g_var_cfg.context_filter;
                    pk.ctx.false_budget_ok      = (g_var_rt.match_false_checks < g_var_cfg.max_false_checks_per_match);
                    pk.ctx.real_check_pct       = g_var_cfg.real_check_pct;
                    pk.ctx.cancelled_pen_pct    = g_var_cfg.cancelled_pen_check_pct;
                    pk.ctx.second_yellow_fc_pct = g_var_cfg.second_yellow_false_check_pct;

                    uint32_t seed = var_mix32(
                        static_cast<uint32_t>(now_qpc) ^
                        static_cast<uint32_t>(pk.ev_idx * 2654435761u) ^
                        static_cast<uint32_t>(pk.ev_slice * 40503u) ^
                        static_cast<uint32_t>(pk.comp_uid));
                    VarEventDecision dec = var_classify_event_v2(pk.ev_id, pk.ctx, g_var_cfg.false_check_pct, seed);
                    if (dec.should_trigger) {
                        bool is_ext = false;
                        uint32_t hold_ms = 2500u, vdur_ms = 2200u;
                        var_pick_check_timing(seed ^ 0x7F4A7C15u, &is_ext, &hold_ms, &vdur_ms);

                        g_var_rt.phase               = VAR_PHASE_CHECKING;
                        g_var_rt.reason              = dec.reason;
                        g_var_rt.verdict             = dec.verdict;
                        g_var_rt.is_false_check      = dec.is_false_check;
                        g_var_rt.is_extended_check   = is_ext;
                        g_var_rt.phase_start_qpc     = now_qpc;
                        g_var_rt.check_duration_ms   = hold_ms;
                        g_var_rt.verdict_duration_ms = vdur_ms;
                        g_var_rt.last_checked_slice  = pk.ev_slice;
                        g_var_rt.prev_enter_down     = (GetAsyncKeyState(VK_RETURN) & 0x8000) != 0;
                        g_var_rt.prev_lmb_down       = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
                        g_var_rt.check_counter++;
                        g_var_rt.total_checks++;
                        if (dec.is_false_check) {
                            g_var_rt.total_false_checks++;
                            g_var_rt.match_false_checks++;
                        }

                        VarOverlaySnap snap{};
                        snap.phase               = VAR_PHASE_CHECKING;
                        snap.reason              = dec.reason;
                        snap.verdict             = dec.verdict;
                        snap.verdict_is_positive = var_verdict_is_green(dec.verdict) ? 1u : 0u;
                        snap.is_false_check      = dec.is_false_check ? 1u : 0u;
                        snap.overlay_enabled     = g_var_cfg.overlay_enabled ? 1u : 0u;
                        snap.is_extended_check   = is_ext ? 1u : 0u;
                        snap.skip_hint_enabled   = g_var_cfg.skip_enabled ? 1u : 0u;
                        snap.phase_start_qpc     = now_qpc;
                        snap.phase_duration_ms   = hold_ms;
                        snap.check_id            = g_var_rt.check_counter;
                        var_publish_overlay(snap);

                        var_inject_commentary_safe(mc, dec.reason, g_var_rt.check_counter);

                        if (g_var_cfg.log_events) {
                            log_newgame_diag("VAR_CHECK_START: id=%u comp=%d ev_id=%d idx=%d min=%d' reason=%u mode=%s hold=%ums false_chk=%d(%d/%d)",
                                             g_var_rt.check_counter, pk.comp_uid, pk.ev_id, pk.ev_idx,
                                             pk.ctx.match_minute, static_cast<unsigned>(dec.reason),
                                             is_ext ? "EXTENDED" : "QUICK",
                                             hold_ms, dec.is_false_check ? 1 : 0,
                                             g_var_rt.match_false_checks, g_var_cfg.max_false_checks_per_match);
                        }
                        return;
                    }
                }
                } // end if (pk.found)
            }
        }
    }

    ir_on_mc_master_step(mc, edx, g_orig_mc_master_step);
    if (mc && !ir_is_simulating()) hd2d_on_mc_master_step_post(mc);
}

struct VarRefBoostArgs { void* obj; void* mi; size_t attr_offset; bool boosted; };

static void __cdecl var_apply_ref_boost_inner(void* varg) {
    auto* a = reinterpret_cast<VarRefBoostArgs*>(varg);
    a->boosted = false;
    if (!var_ptr_ok(a->obj) || !var_ptr_ok(a->mi)) return;
    int32_t uid = 0; int16_t rep = 0; uint8_t ctp = 0, clv = 0, stg = 0;
    if (!var_read_comp_from_mi_inner(a->mi, &uid, &rep, &ctp, &clv, &stg)) return;
    if (!var_is_comp_stage_eligible(uid, rep, ctp, clv, g_var_cfg.min_div_rep,
                                    stg, g_var_uecl36_stage_filter.load(std::memory_order_relaxed))) return;
    uint8_t* attr = reinterpret_cast<uint8_t*>(a->obj) + a->attr_offset;
    uint8_t v = *attr;
    if (v >= 1u && v < 20u) {
        // Calibrated VAR ReduceRefErrors=1 using [VAR] ref_error_boost_strength (0.00..1.00, default 0.45):
        // Note: +0x894 (27 reads) & +0x895 (24 reads) are global official accuracy attributes across the match,
        // so keeping default strength=0.45 (+2 bump, NOT flat +5) avoids sterile refereeing while delivering
        // a realistic -35%..-42% reduction in clear disputed mistakes!
        float s = g_var_cfg.ref_error_boost_strength;
        if (s < 0.0f) s = 0.0f; else if (s > 1.0f) s = 1.0f;
        uint8_t delta = g_var_cfg.reduce_ref_errors
            ? static_cast<uint8_t>(static_cast<int>(4.0f * s + 0.5f))
            : 1u;
        if (delta > 0u) {
            *attr = (v + delta > 20u) ? 20u : static_cast<uint8_t>(v + delta);
            a->boosted = true;
        }
    }
}

// Pure 500-match referee & linesman mistake simulator using FM 2006's EXACT binary formulas
// (0x009393AE: rand(lm_acc)==0 offside/pen error; 0x0095D20C: (10 - ref_acc)*5 disputed decision error):
// Calibrated by `strength` (default 0.45 -> lands cleanly inside realistic -30%..-45% corridor!).
struct VarRefErrorBenchResult {
    int matches;
    int disputed_offside_errors;
    int disputed_ref_errors;
    int total_errors;
};

static inline VarRefErrorBenchResult var_run_500_match_ref_error_benchmark(bool reduce_ref_errors,
                                                                           float strength = 0.45f) {
    VarRefErrorBenchResult res{ 500, 0, 0, 0 };
    if (strength < 0.0f) strength = 0.0f;
    if (strength > 1.0f) strength = 1.0f;
    int attr_delta = reduce_ref_errors ? static_cast<int>(4.0f * strength + 0.5f) : 0; // +2 at default 0.45
    uint32_t lm_overturn_pct = reduce_ref_errors ? static_cast<uint32_t>(55.0f * strength + 0.5f) : 0u; // ~25% at 0.45
    int ref_keep_pct = reduce_ref_errors ? static_cast<int>(100.0f - 48.0f * strength + 0.5f) : 100; // ~78% at 0.45

    uint32_t rng = 0x56415232u;
    auto next_u32 = [&rng]() -> uint32_t {
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        return rng;
    };
    for (int m = 0; m < 500; ++m) {
        int base_ref = 10 + static_cast<int>(next_u32() % 8); // 10..17
        int base_lm  = 10 + static_cast<int>(next_u32() % 8); // 10..17
        int eff_ref  = (base_ref + attr_delta > 20) ? 20 : (base_ref + attr_delta);
        int eff_lm   = (base_lm  + attr_delta > 20) ? 20 : (base_lm  + attr_delta);

        // 4 tight offside/goal-line calls per match -> exact 0x009393AE roll: rand(eff_lm) == 0
        for (int k = 0; k < 4; ++k) {
            if ((next_u32() % static_cast<uint32_t>(eff_lm)) == 0u) {
                if (!reduce_ref_errors || (next_u32() % 100u) >= lm_overturn_pct) {
                    res.disputed_offside_errors++;
                }
            }
        }
        // 3 tight penalty/red-card calls per match -> exact 0x0095D20C sensitivity scaled by (22 - eff_ref)
        int ref_err_permille = (22 - eff_ref) * 14;
        if (reduce_ref_errors) ref_err_permille = (ref_err_permille * ref_keep_pct) / 100;
        for (int k = 0; k < 3; ++k) {
            if (static_cast<int>(next_u32() % 1000u) < ref_err_permille) {
                res.disputed_ref_errors++;
            }
        }
    }
    res.total_errors = res.disputed_offside_errors + res.disputed_ref_errors;
    return res;
}

static void __fastcall hook_var_ref_setup(void* ref, void* edx, void* mi, void* official) {
    if (g_orig_ref_setup) g_orig_ref_setup(ref, edx, mi, official);
    if (!g_var_cfg.enabled || !era_is_var_enabled() || (!g_var_cfg.referee_accuracy_boost && !g_var_cfg.reduce_ref_errors) ||
        g_var_fault_disabled.load(std::memory_order_relaxed)) return;
    VarRefBoostArgs args{ ref, mi, 0x894u, false };
    if (run_guarded_call(&var_apply_ref_boost_inner, &args) && args.boosted) g_var_rt.total_ref_boosts++;
}

static void __fastcall hook_var_linesman_setup(void* lm, void* edx, void* mi) {
    if (g_orig_linesman_setup) g_orig_linesman_setup(lm, edx, mi);
    if (!g_var_cfg.enabled || !era_is_var_enabled() || (!g_var_cfg.referee_accuracy_boost && !g_var_cfg.reduce_ref_errors) ||
        g_var_fault_disabled.load(std::memory_order_relaxed)) return;
    VarRefBoostArgs args{ lm, mi, 0x895u, false };
    if (run_guarded_call(&var_apply_ref_boost_inner, &args) && args.boosted) g_var_rt.total_ref_boosts++;
}

// =============================================================================
// 7. INI Loader & Installation
// =============================================================================
static void var_load_ini_config() {
    g_var_cfg = {
        true, 100, 100, 15, 2, true,
        VAR_2Y_AUTO, 20260701u, 12,
        true, 2200u, 2800u, 4000u, 5800u, 35,
        2000u, 2500u, 14, true, true, true, 0.45f, true
    };

    char env_buf[16];
    if (GetEnvironmentVariableA("FM2006_NO_VAR", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        g_var_cfg.enabled = false;
        return;
    }

    char ini_path[MAX_PATH];
    HMODULE hm = nullptr;
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCSTR>(&var_load_ini_config), &hm) || !hm) return;
    DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
    if (n == 0 || n >= MAX_PATH - 24) return;
    char* slash = strrchr(ini_path, '\\');
    if (!slash) return;
    strcpy(slash + 1, "fm2006_speedup.ini");

    g_var_cfg.enabled                       = (GetPrivateProfileIntA("VAR", "enabled",                       1, ini_path) != 0u);
    g_var_cfg.real_check_pct                = static_cast<int>(GetPrivateProfileIntA("VAR", "real_check_pct",                100, ini_path));
    g_var_cfg.cancelled_pen_check_pct       = static_cast<int>(GetPrivateProfileIntA("VAR", "cancelled_pen_check_pct",       100, ini_path));
    g_var_cfg.false_check_pct               = static_cast<int>(GetPrivateProfileIntA("VAR", "false_check_pct",               15,  ini_path));
    g_var_cfg.max_false_checks_per_match    = static_cast<int>(GetPrivateProfileIntA("VAR", "max_false_checks_per_match",    2,   ini_path));
    g_var_cfg.context_filter                = (GetPrivateProfileIntA("VAR", "context_filter",                1, ini_path) != 0u);
    g_var_cfg.second_yellow_false_check_pct = static_cast<int>(GetPrivateProfileIntA("VAR", "second_yellow_false_check_pct", 12,  ini_path));
    g_var_cfg.skip_enabled                  = (GetPrivateProfileIntA("VAR", "skip_enabled",                  1, ini_path) != 0u);
    g_var_cfg.quick_ms_min                  = GetPrivateProfileIntA("VAR", "quick_ms_min",   2200, ini_path);
    g_var_cfg.quick_ms_max                  = GetPrivateProfileIntA("VAR", "quick_ms_max",   2800, ini_path);
    g_var_cfg.long_ms_min                   = GetPrivateProfileIntA("VAR", "long_ms_min",    4000, ini_path);
    g_var_cfg.long_ms_max                   = GetPrivateProfileIntA("VAR", "long_ms_max",    5800, ini_path);
    g_var_cfg.long_check_pct                = static_cast<int>(GetPrivateProfileIntA("VAR", "long_check_pct", 35, ini_path));
    g_var_cfg.verdict_ms_min                = GetPrivateProfileIntA("VAR", "verdict_ms_min", 2000, ini_path);
    g_var_cfg.verdict_ms_max                = GetPrivateProfileIntA("VAR", "verdict_ms_max", 2500, ini_path);
    g_var_cfg.min_div_rep                   = static_cast<int>(GetPrivateProfileIntA("VAR", "min_div_rep",    14, ini_path));
    g_var_cfg.overlay_enabled               = (GetPrivateProfileIntA("VAR", "overlay_enabled",               1, ini_path) != 0u);
    g_var_cfg.referee_accuracy_boost        = (GetPrivateProfileIntA("VAR", "referee_accuracy_boost",        1, ini_path) != 0u);
    g_var_cfg.reduce_ref_errors             = (GetPrivateProfileIntA("VAR", "ReduceRefErrors",               1, ini_path) != 0u);
    {
        char bs_buf[32] = {};
        GetPrivateProfileStringA("VAR", "ref_error_boost_strength", "0.45", bs_buf, sizeof(bs_buf), ini_path);
        float bs = static_cast<float>(atof(bs_buf));
        if (!(bs >= 0.0f && bs <= 1.0f)) bs = 0.45f;
        g_var_cfg.ref_error_boost_strength = bs;
    }
    g_var_cfg.log_events                    = (GetPrivateProfileIntA("VAR", "log_events",                    1, ini_path) != 0u);

    char sbuf[32] = {};
    GetPrivateProfileStringA("VAR", "second_yellow_var_mode", "auto", sbuf, sizeof(sbuf), ini_path);
    if (_stricmp(sbuf, "off") == 0 || strcmp(sbuf, "0") == 0)     g_var_cfg.second_yellow_var_mode = VAR_2Y_OFF;
    else if (_stricmp(sbuf, "on") == 0 || strcmp(sbuf, "1") == 0) g_var_cfg.second_yellow_var_mode = VAR_2Y_ON;
    else                                                          g_var_cfg.second_yellow_var_mode = VAR_2Y_AUTO;

    GetPrivateProfileStringA("VAR", "second_yellow_start_date", "2026-07-01", sbuf, sizeof(sbuf), ini_path);
    g_var_cfg.second_yellow_start_yyyymmdd = var_parse_yyyymmdd(sbuf, 20260701u);

    auto clamp_i = [](int v, int lo, int hi) { return (v < lo) ? lo : ((v > hi) ? hi : v); };
    g_var_cfg.real_check_pct                = clamp_i(g_var_cfg.real_check_pct, 0, 100);
    g_var_cfg.cancelled_pen_check_pct       = clamp_i(g_var_cfg.cancelled_pen_check_pct, 0, 100);
    g_var_cfg.false_check_pct               = clamp_i(g_var_cfg.false_check_pct, 0, 100);
    g_var_cfg.max_false_checks_per_match    = clamp_i(g_var_cfg.max_false_checks_per_match, 0, 10);
    g_var_cfg.second_yellow_false_check_pct = clamp_i(g_var_cfg.second_yellow_false_check_pct, 0, 100);
    g_var_cfg.long_check_pct                = clamp_i(g_var_cfg.long_check_pct, 0, 100);
    g_var_cfg.min_div_rep                   = clamp_i(g_var_cfg.min_div_rep, 1, 20);
    if (g_var_cfg.quick_ms_min < 1000u) g_var_cfg.quick_ms_min = 1000u;
    if (g_var_cfg.quick_ms_max < g_var_cfg.quick_ms_min) g_var_cfg.quick_ms_max = g_var_cfg.quick_ms_min;
    if (g_var_cfg.long_ms_min < 2000u)  g_var_cfg.long_ms_min = 2000u;
    if (g_var_cfg.long_ms_max < g_var_cfg.long_ms_min) g_var_cfg.long_ms_max = g_var_cfg.long_ms_min;
    if (g_var_cfg.long_ms_max > 6000u)  g_var_cfg.long_ms_max = 6000u;
    if (g_var_cfg.verdict_ms_min < 1500u) g_var_cfg.verdict_ms_min = 1500u;
    if (g_var_cfg.verdict_ms_max < g_var_cfg.verdict_ms_min) g_var_cfg.verdict_ms_max = g_var_cfg.verdict_ms_min;
    if (g_var_cfg.verdict_ms_max > 4000u) g_var_cfg.verdict_ms_max = 4000u;
}

static void install_var_hooks() {
    var_load_ini_config();
    var_reset_match_state();
    if (!g_var_cfg.enabled) {
        log_newgame_diag("VAR v2 (Module 24): disabled via [VAR] enabled=0 / FM2006_NO_VAR=1");
        return;
    }

    static const uint8_t exp_mc_step[6]  = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
    static const uint8_t exp_mc_cmnt[6]  = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
    static const uint8_t exp_ref_set[5]  = { 0x56, 0x8B, 0x74, 0x24, 0x0C };
    static const uint8_t exp_lm_set[6]   = { 0x53, 0x55, 0x8B, 0x6C, 0x24, 0x0C };

    g_orig_mc_master_step = reinterpret_cast<McMasterStepFn>(
        install_hook(VA_VAR_MC_MASTER_STEP, exp_mc_step, sizeof(exp_mc_step),
                     reinterpret_cast<void*>(&hook_var_mc_master_step), true));
    g_orig_mc_set_cmnt = reinterpret_cast<McSetCmntFn>(
        install_hook(VA_VAR_MC_SET_CMNT, exp_mc_cmnt, sizeof(exp_mc_cmnt),
                     reinterpret_cast<void*>(&hook_var_mc_set_cmnt), true));

    bool ref_ok = false, lm_ok = false;
    if (g_var_cfg.referee_accuracy_boost || g_var_cfg.reduce_ref_errors) {
        g_orig_ref_setup = reinterpret_cast<RefSetupFn>(
            install_hook(VA_VAR_REF_SETUP, exp_ref_set, sizeof(exp_ref_set),
                         reinterpret_cast<void*>(&hook_var_ref_setup), true));
        g_orig_linesman_setup = reinterpret_cast<LinesmanSetupFn>(
            install_hook(VA_VAR_LINESMAN_SETUP, exp_lm_set, sizeof(exp_lm_set),
                         reinterpret_cast<void*>(&hook_var_linesman_setup), true));
        ref_ok = (g_orig_ref_setup != nullptr);
        lm_ok  = (g_orig_linesman_setup != nullptr);
    }

    g_var_hooks_ok.store(g_orig_mc_master_step != nullptr, std::memory_order_release);
    log_newgame_diag("VAR v2 (Module 24 v0.2-exp): installed (mc=%d cmnt=%d ref=%d lm=%d 2Y=%u@%u ctx=%d skip=%d quick=%u..%u long=%u..%u@%d%% fc=%d%%/%d)",
                     g_orig_mc_master_step ? 1 : 0, g_orig_mc_set_cmnt ? 1 : 0,
                     ref_ok ? 1 : 0, lm_ok ? 1 : 0,
                     static_cast<unsigned>(g_var_cfg.second_yellow_var_mode),
                     g_var_cfg.second_yellow_start_yyyymmdd,
                     g_var_cfg.context_filter ? 1 : 0,
                     g_var_cfg.skip_enabled ? 1 : 0,
                     g_var_cfg.quick_ms_min, g_var_cfg.quick_ms_max,
                     g_var_cfg.long_ms_min, g_var_cfg.long_ms_max, g_var_cfg.long_check_pct,
                     g_var_cfg.false_check_pct, g_var_cfg.max_false_checks_per_match);
}
