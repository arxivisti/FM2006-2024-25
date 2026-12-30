// =============================================================================
// Module 20: Hardware-Accelerated Direct2D 1.1 / DirectWrite 2D Match Renderer
//            ("HD 2D++", DLL v59 — Broadcast Offscreen Cache, Trapezoidal Nets &
//             Matte Tactical Tokens Edition)
// =============================================================================
// Replaces FM 2006's pixelated GDI 2D pitch view with a smooth 60-144 FPS
// procedural GPU Direct2D/DirectWrite child overlay locked pixel-for-pixel to
// PITCH_WITH_PLAYERS while keeping 100% of native FM 2006 UI, clicks, hovers,
// scoreboard, tactics, commentary, and instant F9 live A/B toggle intact.
//
// v59 architectural upgrade over v49:
//   1. Unified offscreen static ID2D1Bitmap cache (ID2D1BitmapRenderTarget):
//      bakes the rich broadcast mowed turf + 2-octave micro-grain + subtle
//      goalmouth/center wear + world-locked dark stadium surround (apron, static
//      matte perimeter boards, symmetrical technical areas & recessed dugouts,
//      curved stadium bowl & deterministic spectators seeded by stadium UID) +
//      anti-aliased pitch markings & corner flags into ONE static bitmap.
//      Rebuilt ONLY on resize/Split-View/new match/weather/orientation/INI change!
//   2. Strict PushAxisAlignedClip on every frame to the match widget viewport:
//      zero bleed onto scoreboard, commentary bar, speed controls or Split View.
//   3. Fixed inverted ball/goal Z-order: !ball_over_net draws ball BEFORE the
//      semi-transparent goal net/crossbar (ball inside goal visible through net);
//      ball_over_net draws ball AFTER the net (flying clearly over crossbar).
//   4. Broadcast trapezoidal perspective goals with fine adaptive diagonal diamond
//      mesh, depth shading, distinct stroke hierarchy (bold white crossbar/posts
//      with turf shadow vs thin darker rear frame/stanchions) and smooth curved
//      elastic goal-wave centered at the real ball impact Y coordinate.
//   5. Matte broadcast player/GK tokens: crisp solid disc + contrast trim ring +
//      pre-cached triangular rim facing pointer + subtle carrier halo + WCAG/BT.601
//      perceptual luma-contrasted DirectWrite numbers with hairline outline.
//   6. Zero per-frame COM/D2D allocations & zero COM leaks across resize/Alt+Tab/
//      D2DERR_RECREATE_TARGET/teardown.
//
// Zero link-time dependencies: d2d1.dll, dwrite.dll, user32.dll, winmm.dll are
// loaded dynamically at runtime via LoadLibraryA / GetProcAddress.
// All memory reads and GPU rendering execute under our 32-bit x86 VEH guard
// (run_guarded_call); any fault silently disables the overlay and restores GDI.
// =============================================================================
#pragma once

#include <windows.h>
#include <d2d1.h>
#include <dwrite.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <stdio.h>
#include <atomic>
#include "hd2d_iconic_stadiums.h"

// Forward declarations for Module 22 (match3d_telemetry_mod.h, included right after this header)
static inline bool match3d_is_configured();
static inline bool match3d_is_active();
static inline bool match3d_viewer_is_rendering();
static inline bool match3d_telemetry_wanted();
static inline bool pixel25d_is_actively_covering();
static void match3d_on_pwp_render(const void* pwp, const void* mc);
static void match3d_on_pwp_bounds(int16_t wx, int16_t wy, int16_t ww, int16_t wh);
static void match3d_on_pitch_hidden(const char* reason);
static void match3d_on_leave_match();
static void match3d_poll_f10_and_heartbeat();
static void match3d_hook_game_wndproc(HWND gw);
static void init_match3d_telemetry();
static void shutdown_match3d_telemetry();

// =============================================================================
// 1. Constants, Verified Engine Addresses, and INI Configuration
// =============================================================================
static constexpr uintptr_t VA_PWP_VTBL          = 0x0116AC8Cu;
static constexpr uintptr_t VA_PWP_VTBL_DTOR     = 0x0116AC8Cu + 0u * 4u;   // 0x00CA54F0
static constexpr uintptr_t VA_PWP_VTBL_BOUNDS   = 0x0116AC8Cu + 14u * 4u;  // 0x00CA31E0
static constexpr uintptr_t VA_PWP_VTBL_RENDER   = 0x0116AC8Cu + 29u * 4u;  // 0x00CA4EC0
static constexpr uintptr_t VA_PWP_VTBL_REBUILD  = 0x0116AC8Cu + 60u * 4u;  // 0x00CB5160 (slot 60: 108ms software GDI pitch bg!)
static constexpr uintptr_t VA_PWP_ORIG_DTOR     = 0x00CA54F0u;
static constexpr uintptr_t VA_PWP_ORIG_BOUNDS   = 0x00CA31E0u;
static constexpr uintptr_t VA_PWP_ORIG_RENDER   = 0x00CA4EC0u;
static constexpr uintptr_t VA_PWP_ORIG_REBUILD  = 0x00CB5160u;
static constexpr uintptr_t VA_PWP_RECALC_LAYOUT = 0x00CA3570u;             // slot 63 (+0xFC)

static constexpr uintptr_t VA_MPP_VTBL          = 0x010907A4u;
static constexpr uintptr_t VA_MPP_VTBL_EVENT    = 0x010907A4u + 5u * 4u;   // 0x006598D0
static constexpr uintptr_t VA_MPP_ORIG_EVENT    = 0x006598D0u;

static constexpr uintptr_t VA_PLAYER_ICON_VTBL   = 0x011776FCu;
static constexpr uintptr_t VA_OFFICIAL_ICON_VTBL = 0x0117EEBCu; // ref (role=2) / linesman (role=3)
static constexpr uintptr_t VA_MEDICAL_ICON_VTBL  = 0x0117EF4Cu; // physio / medical staff
static constexpr uintptr_t VA_BALL_ICON_VTBL     = 0x0117EE5Cu;

// Verified 4CC event IDs in MATCH_PITCH_PANEL::handle_event (0x006598D0)
static constexpr uint32_t HD2D_EV_HIDN = 0x6869646Eu; // 'hidn'
static constexpr uint32_t HD2D_EV_HIDP = 0x68696470u; // 'hidp'
static constexpr uint32_t HD2D_EV_SCCL = 0x7363636Cu; // 'sccl'
static constexpr uint32_t HD2D_EV_SHWN = 0x7368776Eu; // 'shwn'
static constexpr uint32_t HD2D_EV_INIT = 0x696E6974u; // 'init'
static constexpr uint32_t HD2D_EV_LAYO = 0x6C61796Fu; // 'layo'
static constexpr uint32_t HD2D_EV_PNRS = 0x706E7273u; // 'pnrs'

static constexpr int HD2D_MAX_PLAYERS      = 64; // 22 starters + up to 24 bench subs + ref + 2 linesmen + physios
static constexpr int HD2D_BALL_TRAIL_LEN   = 6;
static constexpr int HD2D_MAX_SCUFFS       = 18;
static constexpr int HD2D_MAX_WEATHER_PART = 140;

enum HD2DEntityKind : uint8_t {
    HD2D_ENT_PLAYER   = 0,
    HD2D_ENT_REFEREE  = 1,
    HD2D_ENT_LINESMAN = 2,
    HD2D_ENT_MEDICAL  = 3,
};

enum HD2DWeatherMode : uint8_t {
    HD2D_WX_DRY        = 0,
    HD2D_WX_DAMP       = 1,
    HD2D_WX_RAIN_LIGHT = 2,
    HD2D_WX_RAIN_HEAVY = 3,
    HD2D_WX_SNOW_LIGHT = 4,
    HD2D_WX_SNOW_HEAVY = 5,
};

struct HD2DConfig {
    bool enabled;
    int  fps;               // 60, 120, 144, or 0 for VSync
    bool interpolation;
    bool shadows;
    bool weather;
    bool ball_trail;        // 0 by default in v59 (ultra-subtle optional trail when 1)
    bool all_names;         // 1 = show clean anti-overlapped surnames for all 22 on-pitch players
    bool turf_tint;         // 1 = subtle realistic weather turf tinting (never washed-out gray)
    bool crowd_dots;        // 1 = compact stadium occupancy & arena-scale micro-dots indicator
    int  surroundings_mode; // 0 = minimal apron, 1 = boards + dugouts, 2 = full stadium surround [default 2]
    bool enhanced_nets;     // 1 = trapezoidal perspective + fine diamond mesh + curved wave [default 1]
    bool dir_indicator;     // 1 = subtle crisp triangular rim facing pointer [default 1]
    bool floodlights;       // 1 = gentle clean corner floodlight glow on night matches [default 1]
    bool real_stadiums;     // 1 = 30 iconic real world stadium silhouettes baked into static_bg_bmp [default 1]
    bool gk_box_diag;       // 1 = optional diagnostic counter checking GK-with-ball vs drawn penalty box [default 0]
};

static HD2DConfig g_hd2d_cfg = { true, 60, true, true, true, false, true, true, true, 2, true, true, true, true, false };
static bool g_hd2d_hooks_installed = false;
static std::atomic<uint32_t> g_hd2d_gk_box_checks{ 0u };
static std::atomic<uint32_t> g_hd2d_gk_box_outside{ 0u };

static void hd2d_load_ini_config() {
    g_hd2d_cfg = { true, 60, true, true, true, false, true, true, true, 2, true, true, true, true, false };

    char env_buf[16];
    if (GetEnvironmentVariableA("FM2006_NO_HD2D", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        g_hd2d_cfg.enabled = false;
        return;
    }

    char ini_path[MAX_PATH];
    HMODULE hm = nullptr;
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCSTR>(&hd2d_load_ini_config), &hm) || !hm) {
        return;
    }
    DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
    if (n == 0 || n >= MAX_PATH - 24) return;
    char* slash = strrchr(ini_path, '\\');
    if (!slash) return;
    strcpy(slash + 1, "fm2006_speedup.ini");

    UINT en  = GetPrivateProfileIntA("HD2D", "hd2d_enabled",       1, ini_path);
    UINT fps = GetPrivateProfileIntA("HD2D", "hd2d_fps",          60, ini_path);
    UINT itp = GetPrivateProfileIntA("HD2D", "hd2d_interpolation", 1, ini_path);
    UINT shd = GetPrivateProfileIntA("HD2D", "hd2d_shadows",       1, ini_path);
    UINT wth = GetPrivateProfileIntA("HD2D", "hd2d_weather",       1, ini_path);
    UINT trl = GetPrivateProfileIntA("HD2D", "hd2d_ball_trail",    0, ini_path);
    UINT anm = GetPrivateProfileIntA("HD2D", "hd2d_all_names",     1, ini_path);
    UINT tnt = GetPrivateProfileIntA("HD2D", "hd2d_turf_tint",     1, ini_path);
    UINT crd = GetPrivateProfileIntA("HD2D", "hd2d_crowd_dots",    1, ini_path);
    UINT sur = GetPrivateProfileIntA("HD2D", "surroundings_mode",  2, ini_path);
    UINT net = GetPrivateProfileIntA("HD2D", "hd2d_enhanced_nets", 1, ini_path);
    UINT dir = GetPrivateProfileIntA("HD2D", "hd2d_dir_indicator", 1, ini_path);
    UINT flt = GetPrivateProfileIntA("HD2D", "hd2d_floodlights",   1, ini_path);
    UINT rst = GetPrivateProfileIntA("HD2D", "hd2d_real_stadiums", 1, ini_path);
    UINT gkd = GetPrivateProfileIntA("HD2D", "hd2d_gk_box_diag",   0, ini_path);

    g_hd2d_cfg.enabled           = (en  != 0u);
    g_hd2d_cfg.interpolation     = (itp != 0u);
    g_hd2d_cfg.shadows           = (shd != 0u);
    g_hd2d_cfg.weather           = (wth != 0u);
    g_hd2d_cfg.ball_trail        = (trl != 0u);
    g_hd2d_cfg.all_names         = (anm != 0u);
    g_hd2d_cfg.turf_tint         = (tnt != 0u);
    g_hd2d_cfg.crowd_dots        = (crd != 0u);
    g_hd2d_cfg.surroundings_mode = (sur <= 2u) ? static_cast<int>(sur) : 2;
    g_hd2d_cfg.enhanced_nets     = (net != 0u);
    g_hd2d_cfg.dir_indicator     = (dir != 0u);
    g_hd2d_cfg.floodlights       = (flt != 0u);
    g_hd2d_cfg.real_stadiums     = (rst != 0u);
    g_hd2d_cfg.gk_box_diag       = (gkd != 0u);
    if (GetEnvironmentVariableA("FM2006_NO_HD2D_STADIUMS", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        g_hd2d_cfg.real_stadiums = false;
    }
    if (fps == 0u) {
        g_hd2d_cfg.fps = 0; // VSync
    } else if (fps < 30u) {
        g_hd2d_cfg.fps = 30;
    } else if (fps > 240u) {
        g_hd2d_cfg.fps = 240;
    } else {
        g_hd2d_cfg.fps = static_cast<int>(fps);
    }
}

// =============================================================================
// 2. Snapshot Structures & Pure Math / Mapping Helpers (Unit-Testable!)
// =============================================================================
struct HD2DPitchGeom {
    int16_t  wx, wy, ww, wh;     // Widget client rect in FM 2006 main HWND
    int16_t  x_off;              // [pwp + 0xC4C] client X origin
    int16_t  y_off_horiz;        // [pwp + 0xC4E] client Y origin (horizontal)
    int16_t  y_off_vert;         // [pwp + 0xC50] client Y bottom (vertical)
    int16_t  margin_aa;          // [pwp + 0xAA]  axis alignment margin
    int16_t  runoff_px;          // [pwp + 0xA8]  runoff border pixels
    int16_t  icon_px;            // [pwp + 0xC20] player icon base size
    int16_t  ball_px;            // [pwp + 0xC22] ball icon base size
    uint8_t  is_vertical;        // ([pwp + 0x66] & 1)
    uint8_t  hide_goals;         // ([pwp + 0x64] & 1)
    uint16_t pitch_cond;         // [pwp + 0x68] pitch turf condition bitfield (0x04=dry/hard, 0x20=snow)
    uint8_t  wx_valid;           // 1 if MATCH_FIXTURE weather was safely read
    int8_t   wx_wind;            // [fixture + 0xD60] 0..4
    int8_t   wx_precip;          // [fixture + 0xD61] 0=Dry,1=Wet,2=Drizzle,3=Shower,5=Downpour,6=Sleet,7=Hail,8=LightSnow,9=HeavySnow
    int8_t   temp_c;             // [fixture + 0xD62] temperature in Celsius
    uint8_t  wx_mode;            // Resolved HD2DWeatherMode (strictly temperature-guarded!)
    uint8_t  crowd_valid;        // 1 if stadium capacity was safely read
    uint8_t  time_valid;         // 1 if kickoff_hour was safely read from FIXTURE_CORE/GAME_TIME
    uint8_t  kickoff_hour;       // 0..23 (evening/night >= 18 or <= 5)
    uint8_t  score_valid;        // 1 if score_home/away safely read
    uint8_t  score_home;
    uint8_t  score_away;
    uint8_t  bench_side;         // 0 = bottom, 1 = top (matches FM subs at x < -20)
    uint8_t  match_month;        // 1..12 safely read from DATE_TIME day_of_year (0 = unknown)
    uint16_t home_club_rep;      // [home_team + 0x6C] 0..10000 safely read under VEH (0 = unknown)
    int32_t  attendance;         // [fixture_core + 0x74] live match attendance
    int32_t  stadium_cap;        // [stadium + 0x34] total stadium capacity
    uint32_t stadium_uid;        // [stadium + 0x14] deterministic seed for stadium surround/crowd
    int32_t  nation_uid;         // v60: [stadium+0x48 CITY* -> +0x2C NATION* -> +0x14] (or fallback CLUB+0xDC)
    int32_t  continent_uid;      // v60: [NATION+0xC8 CONTINENT* -> +0x14] (1=CAF..6=CONMEBOL)
    float    city_lat;           // v60: [CITY + 0x30] latitude in degrees
    float    city_lon;           // v60: [CITY + 0x34] longitude in degrees
    int16_t  city_alt;           // v60: [CITY + 0x52] altitude in meters
    uint8_t  geo_valid;          // v60: 1 if CITY GPS coordinates were safely read under VEH
    double   world_len;          // [pwp + 0xC28] length along pos.y in tenth-yards (default 1100.0)
    double   world_wid;          // [pwp + 0xC30] width  along pos.x in tenth-yards (default 750.0)
    double   goal_depth_w;       // [pwp + 0xA0]  goal depth in tenth-yards (default 18.0)
    double   scale;              // [pwp + 0xC58] pixels per world unit
    // v0.4.1-beta MatchAnalytics read-only context (0% ME mutation!)
    int16_t  match_minute;       // [mi + 0xC8] / 240 (4 slices/sec)
    int32_t  comp_uid;           // [fcore + 0x08 -> +0x14]
    int32_t  home_team_uid;      // [fcore + 0x1C -> +0x14]
    int32_t  away_team_uid;      // [fcore + 0x28 -> +0x14]
    wchar_t  home_name[32];      // Read-only CLUB/NATION short name
    wchar_t  away_name[32];
    // v0.4.1-beta live-test fix: authoritative native MATCH_TEAM_STATS (+0xB80/+0xC70) & user side ([mc+0x304C/+0x3050])
    uint8_t  native_stats_valid; // 1 if read safely from MATCH_FIXTURE + 0xB80 / + 0xC70
    uint8_t  native_shots[2];    // [ts + 0x15] 'm_sg' (exact FM 2006 Shots)
    uint8_t  native_shots_on[2]; // [ts + 0x16] 'm_on' (exact FM 2006 Shots on Target)
    int32_t  native_poss_raw[2]; // [ts + 0x30] 'm_ps' (exact FM 2006 Possession ticks)
    uint8_t  user_team_valid;    // 1 if human MATCH_TACTICS* found at [mc+0x304C] or [mc+0x3050]
    uint8_t  user_team_side;     // 0 = Home, 1 = Away (strictly user's managed team!)
    // v0.4.1.5 Goal Replay & Timecode Jump Telemetry (read-only!)
    int32_t  cur_slice;          // [mi + 0xC8] raw match timecode slice (4 slices/sec; -1 if unavailable)
    int32_t  raw_rep_cur;        // [mc + 0xDBC] raw replay cursor (-1 / 1000000 = live, 0..999999 = replay)
    uint8_t  is_replay;          // 1 if [mc + 0xDBC] replay cursor is active (goal replay / rewind viewer!)
};

// Binary-verified FM 2006 Match Engine native Imperial Yard x 10 pitch constants
// (disassembled from fm2006_2024.exe native pitch renderer 0x00CB57D8..0x00CB630B):
//   Using exact ME world constants eliminates the 1.5-yard penalty-box mismatch where
//   goalkeepers appeared to handle the ball outside the drawn 16.5m box!
static constexpr double HD2D_ME_PEN_DEPTH_W  = 180.0; // 18 yards x 10 (exact GK handling depth!)
static constexpr double HD2D_ME_PEN_HALF_W   = 220.0; // 22 yards x 10 (44 yards total width!)
static constexpr double HD2D_ME_SIX_DEPTH_W  =  60.0; //  6 yards x 10
static constexpr double HD2D_ME_SIX_HALF_W   = 100.0; // 10 yards x 10 (20 yards total width!)
static constexpr double HD2D_ME_PEN_SPOT_W   = 120.0; // 12 yards x 10
static constexpr double HD2D_ME_CIRCLE_R_W   = 100.0; // 10 yards x 10 (center circle & D-arc!)
static constexpr double HD2D_ME_GOAL_HALF_W  =  40.0; //  4 yards x 10 (8-yard goal mouth!)
static constexpr double HD2D_ME_CORNER_ARC_W =  10.0; //  1 yard  x 10

struct HD2DKitColors {
    uint32_t primary_argb;
    uint32_t secondary_argb;
    uint32_t text_argb;
    uint32_t outline_argb;       // [pwp + 0xB6C + t*20 + 0x0C]
    uint8_t  style;              // [pwp + 0xB6C + t*20 + 0x10]
};

struct HD2DPlayerSnap {
    double   x, y, z;            // World coords (x: 0..wid, y: 0..len, z: 0/0.5/1.0 stance)
    float    angle_deg;          // Screen-space facing angle [0..360)
    int32_t  team_idx;           // 0=Home, 1=HomeGK, 2=Away, 3=AwayGK, 4=Official, 5=Medical
    int32_t  person_id;          // v0.4.1-beta: real DB person_id from MATCH_PLAYER+0x0C (strict ANA-03 keying!)
    uint32_t flags;              // [icon + 0x2B8]
    uint32_t primary_argb;
    uint32_t secondary_argb;
    uint32_t text_argb;
    uint8_t  kind;               // HD2DEntityKind (player/referee/linesman/medical)
    uint8_t  is_bench;           // 1 if substitute sitting in off-pitch dugout bench
    uint8_t  show_name;
    uint8_t  valid;
    wchar_t  shirt[6];           // UTF-16 shirt number (e.g. L"10")
    wchar_t  surname[28];        // UTF-16 player surname
};

struct HD2DBallSnap {
    double   x, y, z;            // World coords (z >= 0 height)
    uint32_t flags;              // [ball + 0x14C] (& 8 = above crossbar)
    uint32_t color_argb;         // [ball + 0x274]
    uint8_t  valid;
};

struct HD2DTickSnapshot {
    int64_t        qpc;
    HD2DPitchGeom  geom;
    HD2DKitColors  kits[6];
    HD2DBallSnap   ball;
    int            player_count;
    HD2DPlayerSnap players[HD2D_MAX_PLAYERS];
};

// Pure math helper 1: QPC interpolation alpha in [0.0f, 1.0f]
static inline float hd2d_compute_alpha(int64_t now_qpc, int64_t tick_qpc,
                                       double qpc_freq, double tick_interval_s,
                                       bool interp_enabled) {
    if (!interp_enabled || qpc_freq <= 0.0 || tick_interval_s <= 1e-6) {
        return 1.0f;
    }
    double dt = static_cast<double>(now_qpc - tick_qpc) / qpc_freq;
    if (dt <= 0.0) return 0.0f;
    double a = dt / tick_interval_s;
    if (a > 1.0) a = 1.0;
    return static_cast<float>(a);
}

// Pure math helper 2b (v0.4.1.5): Replay entry/exit & rewind/timecode jump detector!
// Returns true when entering/exiting a goal replay OR when match slice jumps backward
// or leaps forward > 16 slices (>4s) — forces immediate tick_interval_s & interpolation reset
// so goal replays have ZERO dt spikes, ZERO backward rubber-banding ("тянучка") and ZERO stale FX!
static inline bool hd2d_detect_timecode_jump_pure(int32_t prev_slice, int32_t cur_slice,
                                                  uint8_t prev_replay, uint8_t cur_replay) {
    if (prev_replay != cur_replay) return true;
    if (prev_slice >= 0 && cur_slice >= 0) {
        if (cur_slice < prev_slice) return true;          // Rewind / goal replay start!
        if ((cur_slice - prev_slice) > 16) return true;   // Forward highlight / goal jump!
    }
    return false;
}

// Pure math helper 2: Replay / scene-switch / kickoff teleport guard
static inline bool hd2d_is_teleport(double x0, double y0, double x1, double y1,
                                    double max_jump_world) {
    double dx = x1 - x0;
    double dy = y1 - y0;
    return (dx * dx + dy * dy) > (max_jump_world * max_jump_world);
}

// Pure math helper 3: Shortest-arc modular angle interpolation in [0, 360)
static inline float hd2d_lerp_angle_deg(float a0, float a1, float alpha) {
    float diff = fmodf(a1 - a0 + 540.0f, 360.0f) - 180.0f;
    float res  = fmodf(a0 + diff * alpha + 360.0f, 360.0f);
    if (res < 0.0f) res += 360.0f;
    return res;
}

// Pure math helper 4: Exact world (x, y) -> local child-window pixel coords
// Mirrors fm2006_2024.exe PITCH::world_to_screen (0x00CA3320) in floating-point!
static inline void hd2d_world_to_local(double world_x, double world_y,
                                       const HD2DPitchGeom& g,
                                       float* out_lx, float* out_ly) {
    double lx0 = static_cast<double>(g.x_off - g.wx);
    double ly0 = static_cast<double>(g.y_off_horiz - g.wy);
    double ly1 = static_cast<double>(g.y_off_vert - g.wy);
    double maa = static_cast<double>(g.margin_aa);
    double sc  = (g.scale > 0.01) ? g.scale : 0.75;
    if (g.is_vertical) {
        *out_lx = static_cast<float>(lx0 + maa + world_x * sc);
        *out_ly = static_cast<float>(ly1 - world_y * sc);
    } else {
        *out_lx = static_cast<float>(lx0 + world_y * sc);
        *out_ly = static_cast<float>(ly0 + maa + world_x * sc);
    }
}

// Pure HiDPI geometry scaler: maps logical PITCH_WIDGET_PRO geometry into the native
// physical pixel space (rt_w x rt_h) produced by display_map_overlay_rect() at 1.25x..4.0x!
// Keeps pitch rendering razor-sharp AND ensures 0.00 px LMB click hit-test error on discs!
static inline HD2DPitchGeom hd2d_scale_geom_to_rt(const HD2DPitchGeom& src,
                                                  uint32_t rt_w, uint32_t rt_h) {
    HD2DPitchGeom out = src;
    if (src.ww <= 0 || src.wh <= 0 || rt_w == 0u || rt_h == 0u) return out;
    if (static_cast<int>(rt_w) == static_cast<int>(src.ww) &&
        static_cast<int>(rt_h) == static_cast<int>(src.wh)) {
        return out;
    }
    double sx = static_cast<double>(rt_w) / static_cast<double>(src.ww);
    double sy = static_cast<double>(rt_h) / static_cast<double>(src.wh);
    double sc = (sx < sy) ? sx : sy;
    double rel_x0  = static_cast<double>(src.x_off - src.wx) * sx;
    double rel_yh  = static_cast<double>(src.y_off_horiz - src.wy) * sy;
    double rel_yv  = static_cast<double>(src.y_off_vert  - src.wy) * sy;
    out.wx          = 0;
    out.wy          = 0;
    out.ww          = static_cast<int16_t>(rt_w > 32767u ? 32767u : rt_w);
    out.wh          = static_cast<int16_t>(rt_h > 32767u ? 32767u : rt_h);
    out.x_off       = static_cast<int16_t>(floor(rel_x0 + 0.5));
    out.y_off_horiz = static_cast<int16_t>(floor(rel_yh + 0.5));
    out.y_off_vert  = static_cast<int16_t>(floor(rel_yv + 0.5));
    out.margin_aa   = static_cast<int16_t>(floor(static_cast<double>(src.margin_aa) * sc + 0.5));
    out.runoff_px   = static_cast<int16_t>(floor(static_cast<double>(src.runoff_px) * sc + 0.5));
    out.icon_px     = static_cast<int16_t>(floor(static_cast<double>(src.icon_px)   * sc + 0.5));
    out.ball_px     = static_cast<int16_t>(floor(static_cast<double>(src.ball_px)   * sc + 0.5));
    out.scale       = src.scale * sc;
    return out;
}

// Pure math helper 5: Ball height (z) -> visual scale + ground shadow offset & alpha
static inline void hd2d_ball_z_metrics(double z, float base_radius, double scale,
                                       float* out_radius, float* out_sdx,
                                       float* out_sdy, float* out_salpha) {
    float zc = static_cast<float>(z);
    if (zc < 0.0f) zc = 0.0f;
    if (zc > 1.8f) zc = 1.8f;
    float sc_norm = static_cast<float>(scale / 0.80);
    if (sc_norm < 0.5f) sc_norm = 0.5f;
    if (sc_norm > 2.2f) sc_norm = 2.2f;

    *out_radius = base_radius * (1.0f + zc * 0.62f);
    *out_sdx    = 1.6f + zc * 34.0f * sc_norm;
    *out_sdy    = 2.2f + zc * 34.0f * sc_norm;
    float sa    = 0.42f - zc * 0.14f;
    if (sa < 0.14f) sa = 0.14f;
    *out_salpha = sa;
}

// Pure math helper 6a (Block 1.2): Filter ONLY genuine inactive/off-stadium sentinel icons,
// while preserving an ample +-80 world-unit (+-8 yds/m) run-off margin around all 4 touchlines
// and corners so corner takers, throw-in takers and celebrating players NEVER disappear!
static inline bool hd2d_is_inactive_sentinel_pos(double wx, double wy, uint32_t flags,
                                                 double world_wid, double world_len) {
    if (!(wx == wx) || !(wy == wy)) return true; // NaN
    if (wx < -220.0 || wx > world_wid + 220.0 || wy < -220.0 || wy > world_len + 220.0) return true;
    // Inactive/hidden (-1, -1) sentinel check (only when explicitly flagged inactive/off)
    if (fabs(wx + 1.0) < 0.05 && fabs(wy + 1.0) < 0.05 && ((flags & 0x02u) != 0u)) return true;
    return false;
}

// Pure math helper 6b (Block 1.2): Detect genuine midfield dugout bench substitutes ONLY!
// CRITICAL FIX: Corner takers step behind the corner flag (wy <= 60 or wy >= world_len - 60,
// wx < -20 or wx > world_wid + 20). Previously they matched `wx < -20` and got teleported into
// the midfield bench! Genuine FM 2006 bench dugouts sit strictly in the midfield y-band [0.18..0.82]!
static inline bool hd2d_is_bench_pos(double wx, double wy, double world_wid, double world_len) {
    const bool in_midfield_dugout_y = (wy >= world_len * 0.18 && wy <= world_len * 0.82);
    const bool past_touchline       = (wx < -22.0 || wx > world_wid + 22.0);
    return in_midfield_dugout_y && past_touchline;
}

// Pure math helper 6c (Block 1.3): Check whether a GK world coordinate lies inside either
// ME penalty box (180.0 x 440.0 tenth-yards) within optional visual radius tolerance `margin_w`.
static inline bool hd2d_check_gk_inside_penalty_box(double gk_wx, double gk_wy,
                                                    double world_wid, double world_len,
                                                    double margin_w = 2.5) {
    const double mid_x = world_wid * 0.5;
    const bool in_x = (fabs(gk_wx - mid_x) <= HD2D_ME_PEN_HALF_W + margin_w);
    if (!in_x) return false;
    const bool in_end0 = (gk_wy >= -margin_w && gk_wy <= HD2D_ME_PEN_DEPTH_W + margin_w);
    const bool in_end1 = (gk_wy >= world_len - HD2D_ME_PEN_DEPTH_W - margin_w && gk_wy <= world_len + margin_w);
    return in_end0 || in_end1;
}

// Pure math helper 7: Perceived luminance [0..1] for auto-contrasting shirt numbers
static inline float hd2d_argb_luma(uint32_t argb) {
    float r = static_cast<float>((argb >> 16) & 0xFFu) / 255.0f;
    float g = static_cast<float>((argb >>  8) & 0xFFu) / 255.0f;
    float b = static_cast<float>( argb        & 0xFFu) / 255.0f;
    return 0.299f * r + 0.587f * g + 0.114f * b;
}

// Pure helper 7b (v59): Perceptual luma-contrasted jersey number fill + hairline outline colors
// Guarantees >= 0.36 luma separation on white, yellow, cyan, red, navy, and black kits!
static inline void hd2d_pick_number_colors(uint32_t primary_argb, uint32_t text_argb,
                                           uint32_t* out_fill_argb, uint32_t* out_outline_argb) {
    float pri_l = hd2d_argb_luma(primary_argb);
    float txt_l = hd2d_argb_luma(text_argb);
    uint32_t fill = (text_argb | 0xFF000000u);
    if (fabsf(pri_l - txt_l) < 0.36f) {
        fill = (pri_l > 0.54f) ? 0xFF101418u : 0xFFFAFDFBu;
    }
    float fill_l = hd2d_argb_luma(fill);
    // Crisp dark hairline around light digits; subtle light hairline around dark digits
    uint32_t outline = (fill_l >= 0.50f) ? 0xA8060A0Du : 0x55F4F8FAu;
    if (out_fill_argb)    *out_fill_argb    = fill;
    if (out_outline_argb) *out_outline_argb = outline;
}

// Pure helper 7c (v59): Auto-contrasting token trim/collar ring color (separates white/green/dark kits)
static inline uint32_t hd2d_pick_trim_color(uint32_t primary_argb, uint32_t secondary_argb) {
    float pri_l = hd2d_argb_luma(primary_argb);
    float sec_l = hd2d_argb_luma(secondary_argb);
    int dr = abs(static_cast<int>((primary_argb >> 16) & 0xFFu) - static_cast<int>((secondary_argb >> 16) & 0xFFu));
    int dg = abs(static_cast<int>((primary_argb >>  8) & 0xFFu) - static_cast<int>((secondary_argb >>  8) & 0xFFu));
    int db = abs(static_cast<int>( primary_argb        & 0xFFu) - static_cast<int>( secondary_argb        & 0xFFu));
    if (fabsf(pri_l - sec_l) >= 0.20f || (dr + dg + db) >= 130) {
        return (secondary_argb | 0xFF000000u);
    }
    return (pri_l > 0.56f) ? 0xFF222830u : 0xFFE8ECEFu;
}

// Pure helper 7d (v59 + Block 1.1): Exact Z-order decision between ball and goal net roof/crossbar
//   - ball_over_net == false (ground / inside goal): ball draws BEFORE net canopy & crossbar
//   - ball_over_net == true  (high / over crossbar): ball draws AFTER  net canopy & crossbar
static inline bool hd2d_is_ball_over_net(bool ball_valid, uint32_t ball_flags, float ball_z = 0.0f) {
    return ball_valid && (((ball_flags & 0x08u) != 0u) || (ball_z >= 0.45f));
}

// Pure helper 7d2 (Block 1.1): Visual-only containment of goal-scored balls inside the drawn net cavity!
//   - NEVER modifies Match Engine physics (strictly visual projection before hd2d_world_to_local).
//   - Wide shots (|wx - mid_x| > 40.0) and shots over the crossbar (flags & 0x08 || z >= 0.45)
//     are NEVER clamped and fly freely past the goal to the advertising boards!
//   - Balls that crossed the goal line INSIDE the goal mouth (|wx - mid_x| <= 40.0) AND BELOW
//     the crossbar are kept cleanly inside the drawn net depth & side stanchions!
static inline bool hd2d_clamp_ball_in_goal_net(
    double wx, double wy, double bz, uint32_t ball_flags,
    double world_wid, double world_len, double net_depth_w,
    double* out_wx, double* out_wy, int* out_goal_end) {
    if (out_wx) *out_wx = wx;
    if (out_wy) *out_wy = wy;
    if (out_goal_end) *out_goal_end = 0;

    const bool over_bar = ((ball_flags & 0x08u) != 0u) || (bz >= 0.45);
    if (over_bar) return false;

    const double mid_x = world_wid * 0.5;
    if (fabs(wx - mid_x) > HD2D_ME_GOAL_HALF_W) return false; // wide of posts -> free flight!

    const double eff_d = (net_depth_w >= 16.0 && net_depth_w <= 60.0) ? net_depth_w : 24.0;
    const double max_d = eff_d - 3.5;
    const double side_lim = HD2D_ME_GOAL_HALF_W - 3.5;

    if (wy < -0.5 && wy > -85.0) {
        double cw = wx;
        if (cw < mid_x - side_lim) cw = mid_x - side_lim;
        if (cw > mid_x + side_lim) cw = mid_x + side_lim;
        double cy = (wy < -max_d) ? -max_d : wy;
        if (out_wx) *out_wx = cw;
        if (out_wy) *out_wy = cy;
        if (out_goal_end) *out_goal_end = -1;
        return true;
    }
    if (wy > world_len + 0.5 && wy < world_len + 85.0) {
        double cw = wx;
        if (cw < mid_x - side_lim) cw = mid_x - side_lim;
        if (cw > mid_x + side_lim) cw = mid_x + side_lim;
        double cy = (wy > world_len + max_d) ? (world_len + max_d) : wy;
        if (out_wx) *out_wx = cw;
        if (out_wy) *out_wy = cy;
        if (out_goal_end) *out_goal_end = +1;
        return true;
    }
    return false;
}

// Pure helper 7e (v59 + Block 1.1 + v0.6.1): Trapezoidal broadcast goal geometry synced to ME 40.0 half-mouth & goal_depth_w!
struct HD2DGoalGeom {
    float mouth_half_w;   // exact FM 2006 ME half-mouth at goal line (40.0 * scale = 4 yards)
    float back_half_w;    // perspective-tapered rear half-width (~90% of mouth for fuller broadcast box)
    float depth;          // goal depth in pixels (synced to max(goal_depth_w, 28.0) * scale)
    float post_w;         // bold white front crossbar/post stroke [2.80, 4.00]
    float rear_w;         // crisp rear frame & stanchion stroke [1.10, 1.60]
    int   mesh_along;     // adaptive mesh divisions along mouth [8, 22]
    int   mesh_depth;     // adaptive mesh divisions into depth [3, 7]
};

static inline HD2DGoalGeom hd2d_compute_goal_geom(double scale, double goal_depth_w = 18.0) {
    float sc = static_cast<float>(scale);
    if (!(sc > 0.05f && sc < 20.0f)) sc = 0.80f;
    double eff_dw = (goal_depth_w >= 14.0 && goal_depth_w <= 36.0) ? goal_depth_w : 18.0;
    if (eff_dw < 28.0) eff_dw = 28.0; // v0.6.1: slightly larger, fuller visual goal pocket (strictly synced to ME goal line!)
    HD2DGoalGeom gg{};
    gg.mouth_half_w = static_cast<float>(HD2D_ME_GOAL_HALF_W) * sc;
    if (gg.mouth_half_w < 14.0f) gg.mouth_half_w = 14.0f;
    gg.back_half_w  = gg.mouth_half_w * 0.90f;
    gg.depth        = static_cast<float>(eff_dw) * sc;
    if (gg.depth < 14.0f) gg.depth = 14.0f;
    if (gg.depth > 42.0f) gg.depth = 42.0f;
    gg.post_w = 3.25f * (sc / 0.85f);
    if (gg.post_w < 2.80f) gg.post_w = 2.80f;
    if (gg.post_w > 4.00f) gg.post_w = 4.00f;
    gg.rear_w = 1.25f * (sc / 0.85f);
    if (gg.rear_w < 1.10f) gg.rear_w = 1.10f;
    if (gg.rear_w > 1.60f) gg.rear_w = 1.60f;
    int ma = static_cast<int>(floorf((gg.mouth_half_w * 2.0f) / 5.0f + 0.5f));
    if (ma < 8)  ma = 8;
    if (ma > 22) ma = 22;
    int md = static_cast<int>(floorf(gg.depth / 4.6f + 0.5f));
    if (md < 3) md = 3;
    if (md > 7) md = 7;
    gg.mesh_along = ma;
    gg.mesh_depth = md;
    return gg;
}

// Pure helper 7f (v59): Smooth curved elastic net bulge centered at impact hit_t in [0.1, 0.9]
// Strictly zero at t=0 and t=1 (pinned to posts), bounded in [0, max_bulge], NaN-safe!
static inline float hd2d_goal_wave_offset(float t, float hit_t, float wave_amp,
                                          float anim_time_s, float max_bulge) {
    if (!(wave_amp > 0.005f) || !(max_bulge > 0.0f) || !(t > 0.0f && t < 1.0f)) return 0.0f;
    if (wave_amp > 1.5f) wave_amp = 1.5f;
    if (!(hit_t >= 0.08f && hit_t <= 0.92f)) hit_t = 0.5f;
    float d = t - hit_t;
    float pin = sinf(t * 3.14159265f);
    float loc = expf(-(d * d) / 0.085f);
    float env = pin * (0.35f + 0.65f * loc);
    float osc = 0.68f + 0.32f * cosf(anim_time_s * 24.0f);
    float val = max_bulge * wave_amp * env * osc;
    if (!(val > 0.0f)) return 0.0f;
    if (val > max_bulge) val = max_bulge;
    return val;
}

// Pure helper 7g (v59): Stadium scale preset from capacity (0=Small <8k, 1=Mid 8k-30k, 2=Large >=30k)
static inline int hd2d_stadium_tier(bool crowd_valid, int32_t capacity) {
    if (!crowd_valid || capacity < 200 || capacity > 250000) return 1; // clean universal broadcast default
    if (capacity >= 30000) return 2;
    if (capacity >=  8000) return 1;
    return 0;
}

// Pure helper 7g2 (v59.1): Convert FM DATE_TIME day_of_year (0..365) to civil month (1..12)
static inline uint8_t hd2d_day_of_year_to_month(int16_t doy) {
    if (doy < 0 || doy > 366) return 0u;
    static const int16_t kMonthEnds[12] = { 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334, 367 };
    for (uint8_t m = 0; m < 12u; ++m) {
        if (doy < kMonthEnds[m]) return static_cast<uint8_t>(m + 1u);
    }
    return 12u;
}

// Pure helper 7g3 (v59.1): 4-tier stadium classification aligned with DB capacity + club reputation
//   0 = Small/Amateur (<5k), 1 = Medium (5k-20k), 2 = Large (20k-45k), 3 = Top Arena (>=45k or >=35k & rep>=7200)
static inline uint8_t hd2d_pick_stadium_tier4(bool crowd_valid, int32_t capacity, uint16_t home_rep) {
    if (!crowd_valid || capacity < 50 || capacity > 250000) {
        if (home_rep >= 7200u) return 3u;
        if (home_rep >= 5000u) return 2u;
        if (home_rep >= 2500u) return 1u;
        return 1u;
    }
    if (capacity >= 45000 || (capacity >= 35000 && home_rep >= 7200u)) return 3u;
    if (capacity >= 20000) return 2u;
    if (capacity >=  5000) return 1u;
    return 0u;
}

// Pure helper 7g4 (v59.1): 20 visually distinct deterministic stadium archetypes (0..19)
//   Tier 0 (<5k): 0..5 (6 archetypes)  | Tier 1 (5k-20k): 6..10 (5 archetypes)
//   Tier 2 (20k-45k): 11..15 (5 arch)  | Tier 3 (>=45k): 16..19 (4 archetypes)
struct HD2DArchetypeSpec {
    uint8_t tier4;         // 0..3
    uint8_t shape;         // 0=1-stand, 1=2-side, 2=L-shape, 3=U-3stand, 4=4-stand-open, 5=4-stand-chamfer, 6=closed-bowl, 7=double-tier-bowl
    uint8_t apron_style;   // 0=grass, 1=gravel/earth, 2=concrete, 3=dark-tech-turf, 4=red-track, 5=blue-track
    uint8_t barrier_style; // 0=metal-rail, 1=concrete-wall, 2=matte-boards, 3=premium-boards
    uint8_t roof_shadow;   // 0=none, 1=light, 2=medium, 3=monumental
    uint8_t has_banners;   // 0=none, 1=modest, 2=full, 3=rich
    uint8_t stands_mask;   // bit0=top, bit1=bot, bit2=left, bit3=right
    uint8_t corner_pylons; // 1 = visible floodlight corner pads in open corners
};

static inline HD2DArchetypeSpec hd2d_get_archetype_spec(uint8_t arch_id) {
    static const HD2DArchetypeSpec kSpecs[20] = {
        // Tier 0: Small / Amateur (<5k) — 6 distinct intimate open grounds (NO closed bowl!)
        { 0, 0, 0, 0, 0, 0, 0x01, 0 }, //  0: Village 1-Stand Open Grass + Metal Rail
        { 0, 1, 0, 0, 0, 1, 0x03, 0 }, //  1: Small Twin Side Stands + Open Grass Ends
        { 0, 2, 1, 0, 0, 1, 0x05, 0 }, //  2: L-Shaped Community Park (Earth/Gravel Apron)
        { 0, 1, 1, 0, 1, 0, 0x03, 1 }, //  3: Rural Gravel Perimeter + Covered Main + Pylons
        { 0, 1, 4, 1, 0, 1, 0x03, 1 }, //  4: Municipal Small Red Athletics Track + 2 Stands
        { 0, 3, 2, 1, 1, 1, 0x07, 1 }, //  5: Compact 3-Stand Non-League Concrete Ground
        // Tier 1: Medium (5k - 20k) — 5 distinct classic rectangular / oval grounds
        { 1, 4, 2, 2, 1, 2, 0x0F, 1 }, //  6: Classic English 4-Stand Square (Open Corners + Pylons)
        { 1, 3, 2, 2, 1, 2, 0x07, 1 }, //  7: Mid Horseshoe / U-Shaped Ground + Open Terrace End
        { 1, 4, 4, 2, 1, 2, 0x0F, 1 }, //  8: Mid European Red Athletics Track Stadium
        { 1, 4, 5, 2, 1, 2, 0x0F, 1 }, //  9: Mid Modern Blue Athletics Track Stadium
        { 1, 5, 2, 2, 2, 2, 0x0F, 0 }, // 10: Mid European 4-Stand Chamfered Concrete
        // Tier 2: Large (20k - 45k) — 5 distinct full-scale arenas
        { 2, 6, 2, 2, 2, 2, 0x0F, 0 }, // 11: Large Continuous Rounded Single-Bowl
        { 2, 5, 3, 3, 2, 3, 0x0F, 0 }, // 12: Large Chamfered European Arena (Dark Tech Apron)
        { 2, 4, 3, 3, 3, 3, 0x0F, 1 }, // 13: Large Steep 4-Wall Fortress (Heavy Roof Shadow)
        { 2, 6, 4, 2, 2, 2, 0x0F, 0 }, // 14: Large Multi-Sport Athletics Bowl (Red Track)
        { 2, 6, 3, 3, 2, 3, 0x0F, 0 }, // 15: Large Modern Dark-Apron Rounded Bowl
        // Tier 3: Top Arenas (>=45k or >=35k & elite rep) — 4 monumental super-arenas
        { 3, 7, 2, 3, 3, 3, 0x0F, 0 }, // 16: Monumental 2-Tier Rounded Super-Bowl
        { 3, 5, 3, 3, 3, 3, 0x0F, 0 }, // 17: Cathedral 4-Wall Super-Arena (Filled Chamfer Corners)
        { 3, 7, 5, 3, 3, 3, 0x0F, 0 }, // 18: National Olympic Super-Bowl (Blue Track)
        { 3, 7, 3, 3, 3, 3, 0x0F, 0 }, // 19: Elite Technical Super-Bowl (Charcoal Apron + Banners)
    };
    return kSpecs[arch_id % 20u];
}

static inline uint32_t hd2d_mix32_pure(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7FEB352Du;
    x ^= x >> 15;
    x *= 0x846CA68Bu;
    x ^= x >> 16;
    return x;
}

static inline uint8_t hd2d_pick_stadium_archetype(bool crowd_valid, int32_t capacity,
                                                  uint16_t home_rep, uint32_t stadium_seed) {
    uint8_t t4 = hd2d_pick_stadium_tier4(crowd_valid, capacity, home_rep);
    uint32_t h = hd2d_mix32_pure(stadium_seed ^ 0x591A7C3Du);
    if (t4 == 0u) return static_cast<uint8_t>(h % 6u);          // 0..5
    if (t4 == 1u) return static_cast<uint8_t>(6u + (h % 5u));   // 6..10
    if (t4 == 2u) return static_cast<uint8_t>(11u + (h % 5u));  // 11..15
    return static_cast<uint8_t>(16u + (h % 4u));                // 16..19
}

// =============================================================================
// Pure helper 7g4b (v60): 12 Real Geographic/Architectural Regions &
//                         50 Distinct Stadium Variations (0..49)
// =============================================================================
// Builds directly on top of the 20 verified base archetypes (0..19), adding
// real DB/memory regional character (nation, GPS lat/lon, altitude — explicitly
// including Galicia/Carpathians, Britain, DACH/Alpine, Mediterranean, Balkans,
// East Europe, Nordic, West Europe, South America, East Asia, MENA, Global)
// and 4 club reputation tiers (0=Local/Amateur, 1=Regional, 2=National, 3=Elite).
// 100% baked into static_bg_bmp -> 0 steady-state rebuilds, 0 FPS cost!
enum HD2DRegionId : uint8_t {
    HD2D_REG_GALICIA         = 0,  // Western Ukraine / Galicia & Carpathian foothills (Lviv/IF/Ternopil/Stryi/Krakow/Rzeszow)
    HD2D_REG_EAST_EUROPE     = 1,  // Eastern/Central Ukraine, Russia, Belarus, Poland N/C, Czechia, Slovakia, Hungary, Baltics
    HD2D_REG_BRITISH_ISLES   = 2,  // England, Scotland, Wales, Northern Ireland, Republic of Ireland
    HD2D_REG_DACH_ALPINE     = 3,  // Germany, Austria, Switzerland, Liechtenstein, Slovenia, Alpine high-altitude Europe
    HD2D_REG_MEDITERRANEAN   = 4,  // Spain, Portugal, Italy, Greece, Türkiye, Cyprus, Malta
    HD2D_REG_WEST_EUROPE     = 5,  // France, Belgium, Netherlands, Luxembourg
    HD2D_REG_NORDIC          = 6,  // Sweden, Norway, Denmark, Finland, Iceland, Faroe Islands
    HD2D_REG_BALKANS         = 7,  // Serbia, Croatia, Bosnia, Montenegro, Kosovo, N. Macedonia, Albania, Romania, Bulgaria
    HD2D_REG_SOUTH_AMERICA   = 8,  // CONMEBOL (Brazil, Argentina, Uruguay, Colombia, Chile, Peru, Ecuador, Paraguay, etc.)
    HD2D_REG_EAST_ASIA       = 9,  // Japan, South Korea, China, Hong Kong, Taiwan, SE Asia
    HD2D_REG_MENA_ARID       = 10, // Middle East & North Africa (Saudi, UAE, Qatar, Iran, Egypt, Morocco, Algeria, Israel, etc.)
    HD2D_REG_AMERICAS_GLOBAL = 11, // CONCACAF, Sub-Saharan Africa, Oceania & remaining global nations
    HD2D_REG_COUNT           = 12
};

enum HD2DVariantDetailBits : uint8_t {
    HD2D_DET_CONIFER_TREES   = 0x01u, // Carpathian spruce / Alpine pine / Boreal forest clusters
    HD2D_DET_CYPRESS_ROWS    = 0x02u, // Mediterranean slender cypress & olive tree lines
    HD2D_DET_DECIDUOUS_PARK  = 0x04u, // Birch / woodland park perimeter
    HD2D_DET_BRICK_TRIM      = 0x08u, // Warm Austro-Galician terracotta-brick / Victorian brick masonry accents
    HD2D_DET_SANDSTONE       = 0x10u, // Sun-warmed limestone / travertine / sandstone concrete palette
    HD2D_DET_ROOF_TRUSS      = 0x20u, // Overhead structural roof trusses / timber eaves along covered stands
    HD2D_DET_MOAT_BARRIER    = 0x40u, // Deep Balkan / CONMEBOL perimeter moat & intense ultras parapet
    HD2D_DET_SILVER_CANOPY   = 0x80u, // Modern silver/white architectural canopy rim & LED fascia
};

static constexpr int HD2D_NUM_STADIUM_VARIANTS = 50;

// Apron override codes (0 = inherit base_arch):
//   1=grass, 2=earth/sand/laterite, 3=slate-concrete, 4=dark-tech-turf,
//   5=red-track, 6=blue-track, 7=warm-limestone, 8=blue-slate-tech
struct HD2DStadiumVariantSpec {
    uint8_t     variant_id;      // 0..49
    uint8_t     base_arch;       // 0..19 (matches track/non-track layout class!)
    uint8_t     tier4;           // 0..3
    uint8_t     rep_band;        // 0..3 nominal club reputation band
    uint8_t     region_id;       // 0..11 primary regional character
    uint8_t     apron_override;  // 0=inherit, 1..8 explicit surface material
    uint8_t     detail_bits;     // HD2DVariantDetailBits
    uint8_t     banner_density;  // 0..4
    int8_t      turf_dr;         // subtle calibrated grass R offset [-6..+6]
    int8_t      turf_dg;         // subtle calibrated grass G offset [-6..+6]
    int8_t      turf_db;         // subtle calibrated grass B offset [-6..+6]
    const char* name;
};

static inline uint8_t hd2d_pick_rep_tier(uint16_t home_rep) {
    if (home_rep >= 7000u) return 3u; // Elite / Continental
    if (home_rep >= 4500u) return 2u; // National / Top-Flight Pro
    if (home_rep >= 2200u) return 1u; // Regional / Second-Tier
    return 0u;                        // Local / Amateur / Lower-League
}

static inline uint8_t hd2d_classify_region(int32_t nation_uid, int32_t continent_uid,
                                           bool geo_valid, float lat, float lon, int16_t alt) {
    // 1. Explicit Galicia / Carpathian Foothills (Western Ukraine + Historical Polish Galicia/Subcarpathia)
    if (nation_uid == 800 && geo_valid && lon <= 26.35f && lat >= 47.70f) {
        return HD2D_REG_GALICIA;
    }
    if (nation_uid == 787 && geo_valid && lat <= 50.35f && lon >= 19.30f) {
        return HD2D_REG_GALICIA;
    }
    // 2. British Isles
    if (nation_uid == 765 || nation_uid == 793 || nation_uid == 801 || nation_uid == 785 || nation_uid == 789) {
        return HD2D_REG_BRITISH_ISLES;
    }
    // 3. DACH / Alpine
    if (nation_uid == 771 || nation_uid == 755 || nation_uid == 798 || nation_uid == 778 || nation_uid == 795) {
        return HD2D_REG_DACH_ALPINE;
    }
    // 4. Mediterranean (Spain, Portugal, Italy, Greece, Türkiye, Cyprus, Malta, Gibraltar, Andorra, San Marino)
    if (nation_uid == 796 || nation_uid == 788 || nation_uid == 776 || nation_uid == 772 ||
        nation_uid == 799 || nation_uid == 762 || nation_uid == 783 || nation_uid == 68002129 ||
        nation_uid == 753 || nation_uid == 792) {
        return HD2D_REG_MEDITERRANEAN;
    }
    // 5. Western Europe (France, Belgium, Netherlands, Luxembourg)
    if (nation_uid == 769 || nation_uid == 757 || nation_uid == 784 || nation_uid == 780) {
        return HD2D_REG_WEST_EUROPE;
    }
    // 6. Nordic
    if (nation_uid == 797 || nation_uid == 786 || nation_uid == 764 || nation_uid == 768 ||
        nation_uid == 774 || nation_uid == 767) {
        return HD2D_REG_NORDIC;
    }
    // 7. Balkans & Carpatho-Danubian
    if (nation_uid == 802 || nation_uid == 761 || nation_uid == 759 || nation_uid == 68002127 ||
        nation_uid == 68002128 || nation_uid == 781 || nation_uid == 752 || nation_uid == 790 || nation_uid == 760) {
        return HD2D_REG_BALKANS;
    }
    // 8. Eastern Europe & Post-Soviet
    if (nation_uid == 800 || nation_uid == 791 || nation_uid == 758 || nation_uid == 787 ||
        nation_uid == 763 || nation_uid == 794 || nation_uid == 773 || nation_uid == 766 ||
        nation_uid == 777 || nation_uid == 779 || nation_uid == 782 || nation_uid == 754 ||
        nation_uid == 756 || nation_uid == 770 || nation_uid == 119 || nation_uid == 146 ||
        nation_uid == 144 || nation_uid == 121 || nation_uid == 140) {
        return HD2D_REG_EAST_EUROPE;
    }
    // 9. East & Southeast Asia
    if (nation_uid == 116 || nation_uid == 135 || nation_uid == 110 || nation_uid == 111 ||
        nation_uid == 124 || nation_uid == 141 || nation_uid == 142 || nation_uid == 148 ||
        nation_uid == 125 || nation_uid == 134 || nation_uid == 113 || nation_uid == 128) {
        return HD2D_REG_EAST_ASIA;
    }
    // 10. MENA / Arid Belt (Middle East + North Africa + Israel)
    if (nation_uid == 133 || nation_uid == 145 || nation_uid == 132 || nation_uid == 114 ||
        nation_uid == 115 || nation_uid == 16  || nation_uid == 34  || nation_uid == 51  ||
        nation_uid == 1   || nation_uid == 775 || nation_uid == 117 || nation_uid == 120 ||
        nation_uid == 129 || nation_uid == 106 || nation_uid == 139 || nation_uid == 122 ||
        nation_uid == 28  || nation_uid == 149) {
        return HD2D_REG_MENA_ARID;
    }
    // 11. Continent-level classification
    if (continent_uid == 6) return HD2D_REG_SOUTH_AMERICA;
    if (continent_uid == 3) {
        if (geo_valid && alt >= 550) return HD2D_REG_DACH_ALPINE;
        if (geo_valid && lat >= 55.0f) return HD2D_REG_NORDIC;
        if (geo_valid && lat <= 43.0f) return HD2D_REG_MEDITERRANEAN;
        return HD2D_REG_EAST_EUROPE;
    }
    if (continent_uid == 2) {
        if (geo_valid && lon < 68.0f) return HD2D_REG_MENA_ARID;
        return HD2D_REG_EAST_ASIA;
    }
    if (continent_uid == 1 && geo_valid && lat >= 22.0f) return HD2D_REG_MENA_ARID;
    return HD2D_REG_AMERICAS_GLOBAL;
}

static inline HD2DStadiumVariantSpec hd2d_get_stadium_variant_spec(uint8_t variant_id) {
    static const HD2DStadiumVariantSpec kVariants[HD2D_NUM_STADIUM_VARIANTS] = {
        // ---- TIER 0: Small / Amateur / Local (<5k) — 14 distinct regional grounds (0..13) ----
        {  0,  0, 0, 0, HD2D_REG_GALICIA,         1, HD2D_DET_CONIFER_TREES | HD2D_DET_BRICK_TRIM,      1, -2, +3, -1, "Galicia Carpathian Village Meadow" },
        {  1,  1, 0, 1, HD2D_REG_GALICIA,         1, HD2D_DET_CONIFER_TREES | HD2D_DET_BRICK_TRIM | HD2D_DET_ROOF_TRUSS, 2, -2, +2, -1, "Galicia Town Brick & Timber Ground" },
        {  2,  4, 0, 0, HD2D_REG_EAST_EUROPE,     5, HD2D_DET_DECIDUOUS_PARK,                           1, -1,  0,  0, "East Europe Municipal Cinder Track" },
        {  3,  5, 0, 1, HD2D_REG_EAST_EUROPE,     3, HD2D_DET_DECIDUOUS_PARK,                           1, -2,  0, +1, "East Europe Compact 3-Stand Concrete" },
        {  4,  1, 0, 1, HD2D_REG_BRITISH_ISLES,   1, HD2D_DET_DECIDUOUS_PARK | HD2D_DET_BRICK_TRIM | HD2D_DET_ROOF_TRUSS, 2, -4, +4, -1, "British Non-League Brick Ground" },
        {  5,  0, 0, 0, HD2D_REG_BRITISH_ISLES,   1, HD2D_DET_DECIDUOUS_PARK,                           0, -3, +4, -1, "British Village Green & Hedgerow" },
        {  6,  3, 0, 0, HD2D_REG_DACH_ALPINE,     2, HD2D_DET_CONIFER_TREES | HD2D_DET_ROOF_TRUSS,      1, -2, +3,  0, "DACH Alpine Oberliga Pine Ground" },
        {  7,  5, 0, 1, HD2D_REG_DACH_ALPINE,     3, HD2D_DET_CONIFER_TREES | HD2D_DET_ROOF_TRUSS,      2, -2, +2,  0, "DACH Compact 3-Stand Verbandsliga" },
        {  8,  2, 0, 0, HD2D_REG_MEDITERRANEAN,   2, HD2D_DET_CYPRESS_ROWS | HD2D_DET_SANDSTONE,        1, +5, -1, -3, "Mediterranean Sunlit L-Shape Municipal" },
        {  9,  1, 0, 1, HD2D_REG_WEST_EUROPE,     3, HD2D_DET_DECIDUOUS_PARK | HD2D_DET_SILVER_CANOPY,  1, -1, +2, +1, "West Europe Neat Town Park" },
        { 10,  0, 0, 0, HD2D_REG_NORDIC,          1, HD2D_DET_CONIFER_TREES | HD2D_DET_ROOF_TRUSS,      1, -4, +2, +3, "Nordic Boreal Timber Field" },
        { 11,  4, 0, 1, HD2D_REG_BALKANS,         5, HD2D_DET_MOAT_BARRIER | HD2D_DET_SANDSTONE,        2, +3, -1, -2, "Balkan Township Wall & Red Track" },
        { 12,  5, 0, 1, HD2D_REG_SOUTH_AMERICA,   2, HD2D_DET_MOAT_BARRIER,                             3, +2, +3, -2, "South America Barrio Cancha" },
        { 13,  2, 0, 0, HD2D_REG_MENA_ARID,       2, HD2D_DET_SANDSTONE,                                1, +6, -2, -4, "Arid / Global Sun-Baked Civic Field" },

        // ---- TIER 1: Medium / Regional & Second-Tier (5k..20k) — 14 distinct regional grounds (14..27) ----
        { 14,  6, 1, 1, HD2D_REG_GALICIA,         7, HD2D_DET_CONIFER_TREES | HD2D_DET_BRICK_TRIM | HD2D_DET_ROOF_TRUSS, 2, -2, +3, -1, "Galicia Regional Brick 4-Stand" },
        { 15,  8, 1, 1, HD2D_REG_GALICIA,         5, HD2D_DET_CONIFER_TREES | HD2D_DET_BRICK_TRIM,      2, -1, +2, -1, "Galicia Carpathian Athletics Stadium" },
        { 16,  8, 1, 1, HD2D_REG_EAST_EUROPE,     5, HD2D_DET_DECIDUOUS_PARK,                           2, -1,  0,  0, "East Europe Classic Red Track Bowl" },
        { 17,  9, 1, 2, HD2D_REG_EAST_EUROPE,     6, HD2D_DET_SILVER_CANOPY,                            2, -1, +1, +1, "East Europe Modern Blue Track Arena" },
        { 18,  6, 1, 2, HD2D_REG_BRITISH_ISLES,   3, HD2D_DET_BRICK_TRIM | HD2D_DET_ROOF_TRUSS,         3, -4, +5, -1, "British Classic 4-Stand Square Box" },
        { 19,  7, 1, 1, HD2D_REG_BRITISH_ISLES,   3, HD2D_DET_BRICK_TRIM | HD2D_DET_DECIDUOUS_PARK,     2, -3, +4, -1, "British 3-Stand Horseshoe Terrace" },
        { 20, 10, 1, 2, HD2D_REG_DACH_ALPINE,     4, HD2D_DET_CONIFER_TREES | HD2D_DET_ROOF_TRUSS,      3, -2, +3,  0, "DACH Alpine Chamfered Pro Ground" },
        { 21,  7, 1, 1, HD2D_REG_MEDITERRANEAN,   7, HD2D_DET_CYPRESS_ROWS | HD2D_DET_SANDSTONE,        2, +5, -1, -3, "Mediterranean Limestone Horseshoe" },
        { 22, 10, 1, 2, HD2D_REG_WEST_EUROPE,     8, HD2D_DET_SILVER_CANOPY,                            2, -1, +2, +1, "West Europe Compact Chamfered Box" },
        { 23,  6, 1, 1, HD2D_REG_NORDIC,          8, HD2D_DET_CONIFER_TREES | HD2D_DET_ROOF_TRUSS,      2, -4, +2, +3, "Nordic Sheltered Timber/Steel Box" },
        { 24,  6, 1, 2, HD2D_REG_BALKANS,         7, HD2D_DET_MOAT_BARRIER | HD2D_DET_SANDSTONE,        3, +3, -1, -2, "Balkan Atmospheric Concrete Ground" },
        { 25,  6, 1, 2, HD2D_REG_SOUTH_AMERICA,   3, HD2D_DET_MOAT_BARRIER,                             3, +2, +4, -2, "South America Estadio Regional" },
        { 26,  9, 1, 2, HD2D_REG_EAST_ASIA,       6, HD2D_DET_SILVER_CANOPY,                            2, -1, +3, +1, "East Asia Civic Blue Track Arena" },
        { 27,  6, 1, 1, HD2D_REG_MENA_ARID,       7, HD2D_DET_SANDSTONE,                                2, +5, -2, -4, "MENA / Global Travertine Mid-Bowl" },

        // ---- TIER 2: Large / National Top-Flight (20k..45k) — 12 distinct arenas (28..39) ----
        { 28, 12, 2, 2, HD2D_REG_GALICIA,         4, HD2D_DET_BRICK_TRIM | HD2D_DET_SILVER_CANOPY | HD2D_DET_ROOF_TRUSS, 3, -2, +3,  0, "Galicia / Lviv Modern Pro Arena" },
        { 29, 14, 2, 2, HD2D_REG_EAST_EUROPE,     5, HD2D_DET_ROOF_TRUSS,                               2, -1,  0,  0, "East Europe Multi-Sport Red Bowl" },
        { 30, 15, 2, 3, HD2D_REG_EAST_EUROPE,     4, HD2D_DET_SILVER_CANOPY,                            3, -1, +1, +1, "East Europe Modern Charcoal Bowl" },
        { 31, 13, 2, 3, HD2D_REG_BRITISH_ISLES,   4, HD2D_DET_BRICK_TRIM | HD2D_DET_ROOF_TRUSS,         3, -4, +5, -1, "British Steep 4-Wall Fortress" },
        { 32, 15, 2, 2, HD2D_REG_BRITISH_ISLES,   4, HD2D_DET_SILVER_CANOPY | HD2D_DET_ROOF_TRUSS,      3, -3, +4,  0, "British Modern Continuous Bowl" },
        { 33, 12, 2, 3, HD2D_REG_DACH_ALPINE,     4, HD2D_DET_ROOF_TRUSS | HD2D_DET_SILVER_CANOPY,      3, -2, +3,  0, "DACH Bundesliga Precision Arena" },
        { 34, 11, 2, 2, HD2D_REG_MEDITERRANEAN,   7, HD2D_DET_SANDSTONE | HD2D_DET_ROOF_TRUSS,          3, +4, -1, -3, "Mediterranean Sunlit Pro Bowl" },
        { 35, 12, 2, 2, HD2D_REG_WEST_EUROPE,     8, HD2D_DET_SILVER_CANOPY,                            3, -1, +2, +1, "West Europe Architectural Arena" },
        { 36, 11, 2, 2, HD2D_REG_NORDIC,          8, HD2D_DET_ROOF_TRUSS | HD2D_DET_SILVER_CANOPY,      2, -4, +2, +3, "Nordic Enclosed National Bowl" },
        { 37, 13, 2, 2, HD2D_REG_BALKANS,         7, HD2D_DET_MOAT_BARRIER | HD2D_DET_SANDSTONE,        4, +3, -1, -2, "Balkan Steep Derby Cauldron" },
        { 38, 11, 2, 3, HD2D_REG_SOUTH_AMERICA,   3, HD2D_DET_MOAT_BARRIER,                             4, +2, +4, -2, "South America Libertadores Cauldron" },
        { 39, 15, 2, 2, HD2D_REG_EAST_ASIA,       8, HD2D_DET_SILVER_CANOPY,                            3,  0, +2, +1, "East Asia / MENA / Global Large Arena" },

        // ---- TIER 3: Elite / Continental Super-Arenas (>=45k or >=35k & rep>=7200) — 10 super-arenas (40..49) ----
        { 40, 18, 3, 3, HD2D_REG_EAST_EUROPE,     6, HD2D_DET_SILVER_CANOPY | HD2D_DET_ROOF_TRUSS,      3, -1, +1, +1, "East Europe National Olympic Super-Bowl" },
        { 41, 19, 3, 3, HD2D_REG_EAST_EUROPE,     4, HD2D_DET_SILVER_CANOPY,                            4, -1, +2,  0, "East Europe Elite Charcoal Super-Arena" },
        { 42, 17, 3, 3, HD2D_REG_BRITISH_ISLES,   4, HD2D_DET_BRICK_TRIM | HD2D_DET_ROOF_TRUSS,         4, -4, +5, -1, "British Cathedral 4-Wall Super-Arena" },
        { 43, 16, 3, 3, HD2D_REG_BRITISH_ISLES,   4, HD2D_DET_ROOF_TRUSS | HD2D_DET_SILVER_CANOPY,      4, -3, +4,  0, "British Monumental 2-Tier Super-Bowl" },
        { 44, 19, 3, 3, HD2D_REG_DACH_ALPINE,     4, HD2D_DET_ROOF_TRUSS | HD2D_DET_SILVER_CANOPY,      4, -2, +3,  0, "DACH Bundesliga Monumental Super-Arena" },
        { 45, 16, 3, 3, HD2D_REG_MEDITERRANEAN,   7, HD2D_DET_SANDSTONE | HD2D_DET_ROOF_TRUSS,          4, +4,  0, -3, "Mediterranean Grand Colosseum" },
        { 46, 19, 3, 3, HD2D_REG_WEST_EUROPE,     8, HD2D_DET_SILVER_CANOPY | HD2D_DET_ROOF_TRUSS,      4, -1, +2, +1, "West Europe Grand Stade Super-Bowl" },
        { 47, 17, 3, 3, HD2D_REG_BALKANS,         7, HD2D_DET_MOAT_BARRIER | HD2D_DET_SANDSTONE,        4, +3, -1, -2, "Balkan / Aegean Thunder Cauldron" },
        { 48, 16, 3, 3, HD2D_REG_SOUTH_AMERICA,   3, HD2D_DET_MOAT_BARRIER,                             4, +2, +4, -2, "South America Monumental Colosseum" },
        { 49, 18, 3, 3, HD2D_REG_EAST_ASIA,       6, HD2D_DET_SILVER_CANOPY,                            3,  0, +2, +1, "East Asia / Global World Cup Super-Arena" },
    };
    return kVariants[variant_id % static_cast<uint8_t>(HD2D_NUM_STADIUM_VARIANTS)];
}

// Deterministic selection of one of the 50 stadium variations driven by REAL DB region,
// stadium scale (tier4), club reputation (rep_tier), and stadium_seed!
static inline uint8_t hd2d_pick_stadium_variant(bool crowd_valid, int32_t capacity,
                                                uint16_t home_rep, uint32_t stadium_seed,
                                                uint8_t region_id) {
    uint8_t t4  = hd2d_pick_stadium_tier4(crowd_valid, capacity, home_rep);
    uint8_t rt  = hd2d_pick_rep_tier(home_rep);
    uint32_t h  = hd2d_mix32_pure(stadium_seed ^ 0x60A5D12Fu);
    bool alt    = ((h & 1u) != 0u);

    if (t4 == 0u) {
        switch (region_id) {
            case HD2D_REG_GALICIA:         return (rt >= 1u || capacity >= 2200 || alt) ? 1u : 0u;
            case HD2D_REG_EAST_EUROPE:     return (rt >= 1u || alt) ? 3u : 2u;
            case HD2D_REG_BRITISH_ISLES:   return (rt >= 1u || capacity >= 2000 || alt) ? 4u : 5u;
            case HD2D_REG_DACH_ALPINE:     return (rt >= 1u || capacity >= 2500 || alt) ? 7u : 6u;
            case HD2D_REG_MEDITERRANEAN:   return 8u;
            case HD2D_REG_WEST_EUROPE:     return 9u;
            case HD2D_REG_NORDIC:          return 10u;
            case HD2D_REG_BALKANS:         return 11u;
            case HD2D_REG_SOUTH_AMERICA:   return 12u;
            case HD2D_REG_EAST_ASIA:       return alt ? 9u : 3u;
            case HD2D_REG_MENA_ARID:       return 13u;
            default:                       return alt ? 13u : 9u;
        }
    }
    if (t4 == 1u) {
        switch (region_id) {
            case HD2D_REG_GALICIA:         return (rt >= 2u || alt) ? 14u : 15u;
            case HD2D_REG_EAST_EUROPE:     return (rt >= 2u || alt) ? 17u : 16u;
            case HD2D_REG_BRITISH_ISLES:   return (rt >= 2u || capacity >= 11000 || alt) ? 18u : 19u;
            case HD2D_REG_DACH_ALPINE:     return 20u;
            case HD2D_REG_MEDITERRANEAN:   return 21u;
            case HD2D_REG_WEST_EUROPE:     return 22u;
            case HD2D_REG_NORDIC:          return 23u;
            case HD2D_REG_BALKANS:         return 24u;
            case HD2D_REG_SOUTH_AMERICA:   return 25u;
            case HD2D_REG_EAST_ASIA:       return 26u;
            case HD2D_REG_MENA_ARID:       return 27u;
            default:                       return alt ? 27u : 22u;
        }
    }
    if (t4 == 2u) {
        switch (region_id) {
            case HD2D_REG_GALICIA:         return 28u;
            case HD2D_REG_EAST_EUROPE:     return (rt >= 3u || alt) ? 30u : 29u;
            case HD2D_REG_BRITISH_ISLES:   return (rt >= 3u || alt) ? 31u : 32u;
            case HD2D_REG_DACH_ALPINE:     return 33u;
            case HD2D_REG_MEDITERRANEAN:   return 34u;
            case HD2D_REG_WEST_EUROPE:     return 35u;
            case HD2D_REG_NORDIC:          return 36u;
            case HD2D_REG_BALKANS:         return 37u;
            case HD2D_REG_SOUTH_AMERICA:   return 38u;
            case HD2D_REG_EAST_ASIA:       return 39u;
            case HD2D_REG_MENA_ARID:       return 39u;
            default:                       return alt ? 39u : 32u;
        }
    }
    // Tier 3: Elite / Continental Super-Arenas (40..49)
    switch (region_id) {
        case HD2D_REG_GALICIA:         return 41u;
        case HD2D_REG_EAST_EUROPE:     return (capacity >= 55000 || !alt) ? 40u : 41u;
        case HD2D_REG_BRITISH_ISLES:   return alt ? 42u : 43u;
        case HD2D_REG_DACH_ALPINE:     return 44u;
        case HD2D_REG_MEDITERRANEAN:   return ((h % 5u) == 0u) ? 47u : 45u;
        case HD2D_REG_WEST_EUROPE:     return 46u;
        case HD2D_REG_NORDIC:          return 46u;
        case HD2D_REG_BALKANS:         return 47u;
        case HD2D_REG_SOUTH_AMERICA:   return 48u;
        case HD2D_REG_EAST_ASIA:       return 49u;
        case HD2D_REG_MENA_ARID:       return 49u;
        default:                       return alt ? 49u : 43u;
    }
}

static inline HD2DArchetypeSpec hd2d_effective_archetype_from_variant(const HD2DStadiumVariantSpec& vs,
                                                                      uint8_t rep_tier) {
    HD2DArchetypeSpec sp = hd2d_get_archetype_spec(vs.base_arch);
    // Preserve track vs non-track invariant strictly for HD2DSurroundLayout parity!
    if (vs.apron_override == 5u && (sp.apron_style == 4u || sp.apron_style == 5u)) sp.apron_style = 4u;
    else if (vs.apron_override == 6u && (sp.apron_style == 4u || sp.apron_style == 5u)) sp.apron_style = 5u;
    else if (vs.apron_override >= 1u && vs.apron_override <= 4u && sp.apron_style < 4u) {
        sp.apron_style = static_cast<uint8_t>(vs.apron_override - 1u);
    }
    // Reputation modulates perimeter barrier polish & banner vibrancy cleanly without inflating village grounds
    uint8_t b = vs.banner_density;
    if (rep_tier >= 3u && b < 3u) ++b;
    if (rep_tier == 0u && sp.tier4 == 0u && b > 1u) b = 1u;
    sp.has_banners = (b > 3u) ? 3u : b;
    if (rep_tier >= 3u && sp.barrier_style >= 2u) sp.barrier_style = 3u;
    if (rep_tier == 0u && sp.tier4 == 0u && sp.barrier_style == 1u && !(vs.detail_bits & HD2D_DET_MOAT_BARRIER)) {
        sp.barrier_style = 0u;
    }
    return sp;
}

// Pure helper 7g5 (v59.1): Deterministic mowing pattern (0=None, 1=Vertical, 2=Checkered, 3=Horizontal, 4=Diagonal)
enum HD2DMowPattern : uint8_t {
    HD2D_MOW_NONE       = 0,
    HD2D_MOW_VERTICAL   = 1,
    HD2D_MOW_CHECKERED  = 2,
    HD2D_MOW_HORIZONTAL = 3,
    HD2D_MOW_DIAGONAL   = 4,
};

static inline uint8_t hd2d_pick_mow_pattern(uint32_t stadium_seed, uint8_t tier4, uint16_t home_rep) {
    uint32_t r = hd2d_mix32_pure(stadium_seed ^ 0x4D4F5731u) % 100u;
    if (tier4 == 0u && home_rep < 2500u) {
        if (r < 45u) return HD2D_MOW_NONE;
        if (r < 75u) return HD2D_MOW_VERTICAL;
        if (r < 87u) return HD2D_MOW_HORIZONTAL;
        if (r < 95u) return HD2D_MOW_CHECKERED;
        return HD2D_MOW_DIAGONAL;
    }
    if (tier4 == 1u) {
        if (r < 10u) return HD2D_MOW_NONE;
        if (r < 52u) return HD2D_MOW_VERTICAL;
        if (r < 76u) return HD2D_MOW_CHECKERED;
        if (r < 90u) return HD2D_MOW_HORIZONTAL;
        return HD2D_MOW_DIAGONAL;
    }
    // Tier 2 & Tier 3 professional/elite grounds
    if (r < 52u) return HD2D_MOW_VERTICAL;
    if (r < 78u) return HD2D_MOW_CHECKERED;
    if (r < 90u) return HD2D_MOW_DIAGONAL;
    return HD2D_MOW_HORIZONTAL;
}

// Pure helper 7g6 (v59.1): Realistic pitch quality & wear (0=Elite, 1=Working, 2=Lower-League/Worn, 3=Winter/Rough)
static inline uint8_t hd2d_pick_pitch_quality(uint16_t home_rep, int32_t capacity,
                                              uint16_t pitch_cond, uint8_t wx_mode, uint8_t match_month) {
    bool is_elite  = (home_rep >= 6500u || capacity >= 35000);
    bool is_mid    = (!is_elite && (home_rep >= 3200u || capacity >= 8000));
    bool is_winter = (match_month == 11u || match_month == 12u || match_month == 1u || match_month == 2u);
    bool is_muddy  = ((pitch_cond & 0x50u) != 0u || wx_mode == HD2D_WX_RAIN_HEAVY);

    int q = is_elite ? 0 : (is_mid ? 1 : 2);
    if (is_winter && !is_elite) q += 1;
    if (is_muddy) q += (is_elite ? 1 : 1);
    if (q < 0) q = 0;
    if (q > 3) q = 3;
    return static_cast<uint8_t>(q);
}

// Pure helper 7g7 (v59.1): Shared surround, dugout & idle-medic layout (100% consistent between static bake & live icons!)
// Guarantees bench substitutes & idle medics ALWAYS sit cleanly inside their apron/dugout zone (NEVER on stands!).
struct HD2DSurroundLayout {
    float bl, bt, br_x, bb;          // Inner perimeter barrier / boards rect
    float sl, st, sr, sb;            // Stadium front parapet wall rect (strictly outside dugouts!)
    float cx, cy;                    // Pixel-snapped pitch center
    float goal_depth;                // Strictly symmetric goal depth (never clipped by viewport!)
    float dug_l0, dug_l1, dug_r0, dug_r1; // Along-touchline spans of Home & Away dugouts
    float dug_a0, dug_a1;            // Cross-touchline dugout shelter span (Y in horiz, X in vert)
    float ta_a0, ta_a1;              // Cross-touchline technical area span
    float med_home_x, med_home_y;    // Idle Home medic station (right next to Home dugout on apron!)
    float med_away_x, med_away_y;    // Idle Away medic station (right next to Away dugout on apron!)
    bool  bench_at_min;              // true = top (horiz) or left (vert), false = bottom (horiz) or right (vert)
    bool  is_vertical;
};

static inline HD2DSurroundLayout hd2d_compute_surround_layout(
    float fw, float fh, float pl, float pt, float pr, float pb,
    double scale, bool is_vertical, uint8_t bench_side, uint8_t arch_id)
{
    HD2DSurroundLayout L{};
    L.is_vertical  = is_vertical;
    L.bench_at_min = (bench_side != 0u);
    L.cx = floorf((pl + pr) * 0.5f) + 0.5f;
    L.cy = floorf((pt + pb) * 0.5f) + 0.5f;

    HD2DGoalGeom gg = hd2d_compute_goal_geom(scale);
    float sc = static_cast<float>(scale);
    if (!(sc > 0.05f && sc < 20.0f)) sc = 0.80f;

    // Strictly symmetric goal depth that NEVER clips on either viewport edge!
    float avail_end_a = is_vertical ? (pt - 4.0f) : (pl - 4.0f);
    float avail_end_b = is_vertical ? (fh - pb - 4.0f) : (fw - pr - 4.0f);
    float min_end = (avail_end_a < avail_end_b) ? avail_end_a : avail_end_b;
    float gd = gg.depth;
    if (min_end > 10.0f && gd > min_end - 2.0f) gd = min_end - 2.0f;
    if (gd < 10.0f) gd = 10.0f;
    L.goal_depth = gd;

    HD2DArchetypeSpec spec = hd2d_get_archetype_spec(arch_id);
    bool has_track = (spec.apron_style == 4u || spec.apron_style == 5u);

    float ap_x = is_vertical ? (28.0f * sc) : (gd + (has_track ? 22.0f : 14.0f));
    float ap_y = is_vertical ? (gd + (has_track ? 22.0f : 14.0f)) : (28.0f * sc + (has_track ? 8.0f : 0.0f));

    if (ap_x < 24.0f) ap_x = 24.0f;
    if (ap_x > 58.0f) ap_x = 58.0f;
    if (ap_y < 24.0f) ap_y = 24.0f;
    if (ap_y > 46.0f) ap_y = 46.0f;

    // Ensure the bench touchline ALWAYS has >= 32px of clean apron room for technical box + dugout shelter!
    float min_bench_ap = 32.0f;
    float bench_avail  = is_vertical ? (L.bench_at_min ? pl : (fw - pr))
                                     : (L.bench_at_min ? pt : (fh - pb));
    if (bench_avail < min_bench_ap + 4.0f && bench_avail > 18.0f) {
        min_bench_ap = bench_avail - 4.0f;
    }

    float ap_l = ap_x, ap_r = ap_x, ap_t = ap_y, ap_b = ap_y;
    if (!is_vertical) {
        if (L.bench_at_min) { if (ap_t < min_bench_ap) ap_t = min_bench_ap; }
        else                { if (ap_b < min_bench_ap) ap_b = min_bench_ap; }
        // Respect tighter non-bench vertical margin so top/bottom stands still show cleanly
        float non_b_avail = L.bench_at_min ? (fh - pb) : pt;
        float& non_b_ap   = L.bench_at_min ? ap_b : ap_t;
        if (non_b_avail > 24.0f && non_b_ap > non_b_avail * 0.48f) non_b_ap = non_b_avail * 0.48f;
        if (non_b_ap < 16.0f) non_b_ap = 16.0f;
    } else {
        if (L.bench_at_min) { if (ap_l < min_bench_ap) ap_l = min_bench_ap; }
        else                { if (ap_r < min_bench_ap) ap_r = min_bench_ap; }
    }

    L.bl   = floorf(pl - ap_l) + 0.5f;
    L.br_x = floorf(pr + ap_r) + 0.5f;
    L.bt   = floorf(pt - ap_t) + 0.5f;
    L.bb   = floorf(pb + ap_b) + 0.5f;
    if (L.bl < 4.5f)      L.bl = 4.5f;
    if (L.br_x > fw - 4.5f) L.br_x = fw - 4.5f;
    if (L.bt < 4.5f)      L.bt = 4.5f;
    if (L.bb > fh - 4.5f) L.bb = fh - 4.5f;

    float wall_pad = has_track ? 18.0f : 11.0f;
    L.sl = L.bl - wall_pad;
    L.sr = L.br_x + wall_pad;
    L.st = L.bt - wall_pad;
    L.sb = L.bb + wall_pad;

    // Symmetrical dugout & technical area geometry (sized generously for up to 7-9 seated subs!)
    float ta_w = 152.0f * sc;
    if (ta_w < 92.0f)  ta_w = 92.0f;
    if (ta_w > 168.0f) ta_w = 168.0f;
    float ta_gap = 18.0f * sc;
    if (ta_gap < 10.0f) ta_gap = 10.0f;
    if (ta_gap > 24.0f) ta_gap = 24.0f;

    float axis_c = is_vertical ? L.cy : L.cx;
    L.dug_l0 = floorf(axis_c - ta_gap - ta_w) + 0.5f;
    L.dug_l1 = floorf(axis_c - ta_gap) + 0.5f;
    L.dug_r0 = floorf(axis_c + ta_gap) + 0.5f;
    L.dug_r1 = floorf(axis_c + ta_gap + ta_w) + 0.5f;

    float touch = is_vertical ? (L.bench_at_min ? pl : pr) : (L.bench_at_min ? pt : pb);
    float dir   = L.bench_at_min ? -1.0f : +1.0f;
    float ta_h  = 11.0f;
    float dug_h = 14.0f;
    float a0 = touch + dir * 3.0f;
    float a1 = touch + dir * (3.0f + ta_h);
    L.ta_a0 = (a0 < a1) ? a0 : a1;
    L.ta_a1 = (a0 > a1) ? a0 : a1;

    float d0 = touch + dir * (3.0f + ta_h + 1.5f);
    float d1 = touch + dir * (3.0f + ta_h + 1.5f + dug_h);
    L.dug_a0 = (d0 < d1) ? d0 : d1;
    L.dug_a1 = (d0 > d1) ? d0 : d1;

    // Guarantee dugout NEVER bleeds past viewport edge or stadium parapet wall!
    float lim_min = 3.0f;
    float lim_max = (is_vertical ? fw : fh) - 3.0f;
    if (L.dug_a0 < lim_min) { float sh = lim_min - L.dug_a0; L.dug_a0 += sh; L.dug_a1 += sh; }
    if (L.dug_a1 > lim_max) { float sh = L.dug_a1 - lim_max; L.dug_a0 -= sh; L.dug_a1 -= sh; }

    // Push the stadium front parapet STRICTLY outside the dugout shelter on the bench side!
    if (!is_vertical) {
        if (L.bench_at_min) { if (L.st > L.dug_a0 - 4.0f) L.st = L.dug_a0 - 4.0f; }
        else                { if (L.sb < L.dug_a1 + 4.0f) L.sb = L.dug_a1 + 4.0f; }
    } else {
        if (L.bench_at_min) { if (L.sl > L.dug_a0 - 4.0f) L.sl = L.dug_a0 - 4.0f; }
        else                { if (L.sr < L.dug_a1 + 4.0f) L.sr = L.dug_a1 + 4.0f; }
    }

    // Idle medic stations: neatly beside outer flank of each team's dugout on the apron (NEVER in stands!)
    float dug_mid = (L.dug_a0 + L.dug_a1) * 0.5f;
    if (!is_vertical) {
        L.med_home_x = L.dug_l0 - 14.0f;
        L.med_home_y = dug_mid;
        L.med_away_x = L.dug_r1 + 14.0f;
        L.med_away_y = dug_mid;
    } else {
        L.med_home_x = dug_mid;
        L.med_home_y = L.dug_l0 - 14.0f;
        L.med_away_x = dug_mid;
        L.med_away_y = L.dug_r1 + 14.0f;
    }
    return L;
}

// Pure helper 7h (v59.1): Deterministic static background cache key (rebuilds ONLY on actual state change!)
struct HD2DStaticCacheKey {
    uint32_t rt_w, rt_h;
    int32_t  pl_q, pt_q, pr_q, pb_q;
    int32_t  world_len_q, world_wid_q;
    uint32_t stadium_seed;
    uint32_t home_pri_rgb;
    uint32_t home_sec_rgb;
    uint32_t away_pri_rgb;
    uint32_t away_sec_rgb;
    uint8_t  is_vertical;
    uint8_t  wx_mode;
    uint8_t  turf_tint;
    uint8_t  floodlights_on;
    uint8_t  surroundings_mode;
    uint8_t  stadium_tier;
    uint8_t  archetype_id;      // 0..19 (base layout)
    uint8_t  variant_id;        // v60: 0..49 (regional + reputation variation)
    uint8_t  region_id;         // v60: 0..11 (HD2DRegionId)
    uint8_t  rep_tier;          // v60: 0..3 (club reputation tier)
    uint8_t  mow_pattern;       // 0..4
    uint8_t  pitch_quality;     // 0..3
    uint8_t  crowd_fill_bucket; // 0..10
    uint8_t  pitch_wear_level;  // 0..2
    uint8_t  bench_side;        // 0=bottom, 1=top
    uint8_t  iconic_id;         // Block 6A: 0=generic 50-variant, 1..30=iconic world stadium
};

static inline bool hd2d_static_cache_equal(const HD2DStaticCacheKey& a, const HD2DStaticCacheKey& b) {
    return a.rt_w == b.rt_w && a.rt_h == b.rt_h &&
           a.pl_q == b.pl_q && a.pt_q == b.pt_q && a.pr_q == b.pr_q && a.pb_q == b.pb_q &&
           a.world_len_q == b.world_len_q && a.world_wid_q == b.world_wid_q &&
           a.stadium_seed == b.stadium_seed &&
           a.home_pri_rgb == b.home_pri_rgb && a.home_sec_rgb == b.home_sec_rgb &&
           a.away_pri_rgb == b.away_pri_rgb && a.away_sec_rgb == b.away_sec_rgb &&
           a.is_vertical == b.is_vertical && a.wx_mode == b.wx_mode &&
           a.turf_tint == b.turf_tint && a.floodlights_on == b.floodlights_on &&
           a.surroundings_mode == b.surroundings_mode && a.stadium_tier == b.stadium_tier &&
           a.archetype_id == b.archetype_id && a.variant_id == b.variant_id &&
           a.region_id == b.region_id && a.rep_tier == b.rep_tier &&
           a.mow_pattern == b.mow_pattern && a.pitch_quality == b.pitch_quality &&
           a.crowd_fill_bucket == b.crowd_fill_bucket && a.pitch_wear_level == b.pitch_wear_level &&
           a.bench_side == b.bench_side && a.iconic_id == b.iconic_id;
}

// Pure logic helper 8: Authoritative weather & strict temperature guard (NEVER snow in summer!)
// Verified against WEATHER_FMT (0x007EA600) jump table (0x007EA958):
//   precip: 0=Dry, 1=Wet, 2=Drizzle, 3=Shower, 4=Invalid, 5=Downpour, 6=Sleet, 7=Hail, 8=LightSnow, 9=HeavySnow
static inline HD2DWeatherMode hd2d_resolve_weather(bool wx_valid, int8_t precip,
                                                   int8_t temp_c, uint16_t pitch_cond) {
    (void)pitch_cond; // Never infer snow/rain solely from PWP+0x68 (0x04 is Dry/Hard summer pitch!)
    if (!wx_valid) return HD2D_WX_DRY;
    bool temp_ok = (temp_c >= -35 && temp_c <= 55);

    switch (precip) {
        case 0: // Dry ("Сухо")
            return HD2D_WX_DRY;
        case 1: // Wet ("Влажно" - damp turf, no falling rain)
            return HD2D_WX_DAMP;
        case 2: // Drizzle
        case 3: // Shower
            return HD2D_WX_RAIN_LIGHT;
        case 5: // Downpour
        case 7: // Hail
            return HD2D_WX_RAIN_HEAVY;
        case 6: // Sleet: snow only at cold winter temp <= 4C, otherwise cold rain
            if (temp_ok && temp_c <= 4) return HD2D_WX_SNOW_LIGHT;
            return HD2D_WX_RAIN_LIGHT;
        case 8: // Light Snow: strictly forbidden unless valid temp <= 4C (at 5C degrades to light rain)
            if (!temp_ok || temp_c > 5) return HD2D_WX_DRY;
            if (temp_c == 5) return HD2D_WX_RAIN_LIGHT;
            return HD2D_WX_SNOW_LIGHT;
        case 9: // Heavy Snow: strictly forbidden unless valid temp <= 4C
            if (!temp_ok || temp_c > 5) return HD2D_WX_DRY;
            if (temp_c == 5) return HD2D_WX_RAIN_LIGHT;
            return HD2D_WX_SNOW_HEAVY;
        default: // 4=Invalid or garbage -> safe dry clear pitch
            return HD2D_WX_DRY;
    }
}

static inline const char* hd2d_wx_mode_name(uint8_t m) {
    switch (m) {
        case HD2D_WX_DRY:        return "DRY";
        case HD2D_WX_DAMP:       return "DAMP";
        case HD2D_WX_RAIN_LIGHT: return "RAIN_LIGHT";
        case HD2D_WX_RAIN_HEAVY: return "RAIN_HEAVY";
        case HD2D_WX_SNOW_LIGHT: return "SNOW_LIGHT";
        case HD2D_WX_SNOW_HEAVY: return "SNOW_HEAVY";
        default:                 return "DRY";
    }
}

// Pure logic helper 9: Stadium occupancy & arena-scale micro-dots calculation with safe fallback
static inline bool hd2d_compute_crowd_dots(int32_t attendance, int32_t capacity,
                                           int* out_total_dots, int* out_filled_dots,
                                           int* out_pct) {
    if (out_total_dots)  *out_total_dots  = 0;
    if (out_filled_dots) *out_filled_dots = 0;
    if (out_pct)         *out_pct         = 0;

    if (capacity < 200 || capacity > 250000 || attendance < 0 || attendance > capacity * 2) {
        return false;
    }

    int total = 12;
    if      (capacity >= 50000) total = 28;
    else if (capacity >= 25000) total = 24;
    else if (capacity >= 10000) total = 20;
    else if (capacity >=  3000) total = 16;
    else                        total = 12;

    int32_t att_c = (attendance > capacity) ? capacity : attendance;
    int filled = 0;
    int pct = 0;
    if (att_c > 0) {
        double ratio = static_cast<double>(att_c) / static_cast<double>(capacity);
        filled = static_cast<int>(floor(ratio * static_cast<double>(total) + 0.5));
        if (filled < 1) filled = 1;
        if (filled > total) filled = total;
        pct = static_cast<int>(floor(ratio * 100.0 + 0.5));
        if (pct > 100) pct = 100;
    }

    if (out_total_dots)  *out_total_dots  = total;
    if (out_filled_dots) *out_filled_dots = filled;
    if (out_pct)         *out_pct         = pct;
    return true;
}

// =============================================================================
// 3. Shared Lock-Free Seqlock State + Dynamic Win32 / Direct2D Function Pointers
// =============================================================================
struct HD2DSharedState {
    std::atomic<uint32_t> seq;
    HD2DTickSnapshot      prev;
    HD2DTickSnapshot      curr;
    double                tick_interval_s;
    uint32_t              tick_count;
    bool                  has_prev;
    bool                  has_curr;
};

static HD2DSharedState g_hd2d_shared;

static std::atomic<HWND>     g_hd2d_game_hwnd{ nullptr };
static std::atomic<HWND>     g_hd2d_overlay_hwnd{ nullptr };
static std::atomic<void*>    g_hd2d_active_pwp{ nullptr };
static std::atomic<void*>    g_hd2d_match_pwp{ nullptr }; // Strictly MATCH_PITCH_PANEL's PWP (never Tactics pitch!)
static std::atomic<void*>    g_hd2d_active_mc{ nullptr };
static std::atomic<bool>     g_hd2d_pitch_visible{ false };
static std::atomic<bool>     g_hd2d_user_enabled{ true };  // Live F9 toggle
static std::atomic<bool>     g_hd2d_fault_disabled{ false };
static std::atomic<bool>     g_hd2d_stop_thread{ false };
static std::atomic<int>      g_hd2d_resize_w{ 0 };
static std::atomic<int>      g_hd2d_resize_h{ 0 };
static std::atomic<uint32_t> g_hd2d_resize_gen{ 0 };
static std::atomic<int64_t>  g_hd2d_toast_qpc{ 0 };
static std::atomic<uint32_t> g_hd2d_frames_rendered{ 0 };
static std::atomic<uint32_t> g_hd2d_snap_faults{ 0 };

static HANDLE  g_hd2d_thread = nullptr;
static int64_t g_hd2d_qpc_freq = 0;

// Saved rect on UI thread to avoid redundant SetWindowPos calls
static int16_t g_hd2d_ui_last_x = -32768;
static int16_t g_hd2d_ui_last_y = -32768;
static int16_t g_hd2d_ui_last_w = 0;
static int16_t g_hd2d_ui_last_h = 0;
static bool    g_hd2d_ui_shown  = false;
static bool    g_hd2d_wnd_class_reg = false;
static bool    g_hd2d_f9_was_down = false;

// Dynamically resolved User32 / WinMM / D2D1 / DWrite pointers (zero import-table impact!)
struct HD2DApi {
    HMODULE hUser32;
    HMODULE hWinmm;
    HMODULE hD2D1;
    HMODULE hDWrite;

    ATOM     (WINAPI* RegisterClassExW)(const WNDCLASSEXW*);
    HWND     (WINAPI* CreateWindowExW)(DWORD, LPCWSTR, LPCWSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
    BOOL     (WINAPI* DestroyWindow)(HWND);
    LRESULT  (WINAPI* DefWindowProcW)(HWND, UINT, WPARAM, LPARAM);
    LRESULT  (WINAPI* CallWindowProcW)(WNDPROC, HWND, UINT, WPARAM, LPARAM);
    LONG     (WINAPI* GetWindowLongW)(HWND, int);
    LONG     (WINAPI* SetWindowLongW)(HWND, int, LONG);
    BOOL     (WINAPI* SetWindowPos)(HWND, HWND, int, int, int, int, UINT);
    BOOL     (WINAPI* ShowWindow)(HWND, int);
    BOOL     (WINAPI* ShowWindowAsync)(HWND, int);
    BOOL     (WINAPI* IsWindow)(HWND);
    BOOL     (WINAPI* IsWindowVisible)(HWND);
    BOOL     (WINAPI* IsIconic)(HWND);
    HWND     (WINAPI* GetForegroundWindow)(void);
    SHORT    (WINAPI* GetAsyncKeyState)(int);
    SHORT    (WINAPI* GetKeyState)(int);
    BOOL     (WINAPI* GetClientRect)(HWND, LPRECT);
    BOOL     (WINAPI* ClientToScreen)(HWND, LPPOINT);
    BOOL     (WINAPI* InvalidateRect)(HWND, const RECT*, BOOL);
    BOOL     (WINAPI* ValidateRect)(HWND, const RECT*);
    BOOL     (WINAPI* EnumWindows)(WNDENUMPROC, LPARAM);
    DWORD    (WINAPI* GetWindowThreadProcessId)(HWND, LPDWORD);

    UINT     (WINAPI* timeBeginPeriod)(UINT);
    UINT     (WINAPI* timeEndPeriod)(UINT);

    HRESULT  (WINAPI* D2D1CreateFactory)(D2D1_FACTORY_TYPE, REFIID, const D2D1_FACTORY_OPTIONS*, void**);
    HRESULT  (WINAPI* DWriteCreateFactory)(DWRITE_FACTORY_TYPE, REFIID, IUnknown**);
};

static HD2DApi g_hd2d_api = {};

static void hd2d_resolve_user32() {
    if (g_hd2d_api.hUser32) return;
    HMODULE u = GetModuleHandleA("user32.dll");
    if (!u) u = LoadLibraryA("user32.dll");
    if (!u) return;
    g_hd2d_api.hUser32 = u;
    g_hd2d_api.RegisterClassExW         = reinterpret_cast<decltype(g_hd2d_api.RegisterClassExW)>(GetProcAddress(u, "RegisterClassExW"));
    g_hd2d_api.CreateWindowExW          = reinterpret_cast<decltype(g_hd2d_api.CreateWindowExW)>(GetProcAddress(u, "CreateWindowExW"));
    g_hd2d_api.DestroyWindow            = reinterpret_cast<decltype(g_hd2d_api.DestroyWindow)>(GetProcAddress(u, "DestroyWindow"));
    g_hd2d_api.DefWindowProcW           = reinterpret_cast<decltype(g_hd2d_api.DefWindowProcW)>(GetProcAddress(u, "DefWindowProcW"));
    g_hd2d_api.CallWindowProcW          = reinterpret_cast<decltype(g_hd2d_api.CallWindowProcW)>(GetProcAddress(u, "CallWindowProcW"));
    g_hd2d_api.GetWindowLongW           = reinterpret_cast<decltype(g_hd2d_api.GetWindowLongW)>(GetProcAddress(u, "GetWindowLongW"));
    g_hd2d_api.SetWindowLongW           = reinterpret_cast<decltype(g_hd2d_api.SetWindowLongW)>(GetProcAddress(u, "SetWindowLongW"));
    g_hd2d_api.SetWindowPos             = reinterpret_cast<decltype(g_hd2d_api.SetWindowPos)>(GetProcAddress(u, "SetWindowPos"));
    g_hd2d_api.ShowWindow               = reinterpret_cast<decltype(g_hd2d_api.ShowWindow)>(GetProcAddress(u, "ShowWindow"));
    g_hd2d_api.ShowWindowAsync          = reinterpret_cast<decltype(g_hd2d_api.ShowWindowAsync)>(GetProcAddress(u, "ShowWindowAsync"));
    g_hd2d_api.IsWindow                 = reinterpret_cast<decltype(g_hd2d_api.IsWindow)>(GetProcAddress(u, "IsWindow"));
    g_hd2d_api.IsWindowVisible          = reinterpret_cast<decltype(g_hd2d_api.IsWindowVisible)>(GetProcAddress(u, "IsWindowVisible"));
    g_hd2d_api.IsIconic                 = reinterpret_cast<decltype(g_hd2d_api.IsIconic)>(GetProcAddress(u, "IsIconic"));
    g_hd2d_api.GetForegroundWindow      = reinterpret_cast<decltype(g_hd2d_api.GetForegroundWindow)>(GetProcAddress(u, "GetForegroundWindow"));
    g_hd2d_api.GetAsyncKeyState         = reinterpret_cast<decltype(g_hd2d_api.GetAsyncKeyState)>(GetProcAddress(u, "GetAsyncKeyState"));
    g_hd2d_api.GetKeyState              = reinterpret_cast<decltype(g_hd2d_api.GetKeyState)>(GetProcAddress(u, "GetKeyState"));
    g_hd2d_api.GetClientRect            = reinterpret_cast<decltype(g_hd2d_api.GetClientRect)>(GetProcAddress(u, "GetClientRect"));
    g_hd2d_api.ClientToScreen           = reinterpret_cast<decltype(g_hd2d_api.ClientToScreen)>(GetProcAddress(u, "ClientToScreen"));
    g_hd2d_api.InvalidateRect           = reinterpret_cast<decltype(g_hd2d_api.InvalidateRect)>(GetProcAddress(u, "InvalidateRect"));
    g_hd2d_api.ValidateRect             = reinterpret_cast<decltype(g_hd2d_api.ValidateRect)>(GetProcAddress(u, "ValidateRect"));
    g_hd2d_api.EnumWindows              = reinterpret_cast<decltype(g_hd2d_api.EnumWindows)>(GetProcAddress(u, "EnumWindows"));
    g_hd2d_api.GetWindowThreadProcessId = reinterpret_cast<decltype(g_hd2d_api.GetWindowThreadProcessId)>(GetProcAddress(u, "GetWindowThreadProcessId"));
}

static bool hd2d_resolve_d2d_dwrite() {
    if (g_hd2d_api.D2D1CreateFactory && g_hd2d_api.DWriteCreateFactory) return true;
    if (!g_hd2d_api.hD2D1)   g_hd2d_api.hD2D1   = LoadLibraryA("d2d1.dll");
    if (!g_hd2d_api.hDWrite) g_hd2d_api.hDWrite = LoadLibraryA("dwrite.dll");
    if (!g_hd2d_api.hWinmm)  g_hd2d_api.hWinmm  = LoadLibraryA("winmm.dll");
    if (g_hd2d_api.hD2D1) {
        g_hd2d_api.D2D1CreateFactory = reinterpret_cast<decltype(g_hd2d_api.D2D1CreateFactory)>(
            GetProcAddress(g_hd2d_api.hD2D1, "D2D1CreateFactory"));
    }
    if (g_hd2d_api.hDWrite) {
        g_hd2d_api.DWriteCreateFactory = reinterpret_cast<decltype(g_hd2d_api.DWriteCreateFactory)>(
            GetProcAddress(g_hd2d_api.hDWrite, "DWriteCreateFactory"));
    }
    if (g_hd2d_api.hWinmm) {
        g_hd2d_api.timeBeginPeriod = reinterpret_cast<decltype(g_hd2d_api.timeBeginPeriod)>(
            GetProcAddress(g_hd2d_api.hWinmm, "timeBeginPeriod"));
        g_hd2d_api.timeEndPeriod = reinterpret_cast<decltype(g_hd2d_api.timeEndPeriod)>(
            GetProcAddress(g_hd2d_api.hWinmm, "timeEndPeriod"));
    }
    return (g_hd2d_api.D2D1CreateFactory != nullptr && g_hd2d_api.DWriteCreateFactory != nullptr);
}

// Local explicit GUIDs (zero uuid.lib linker dependency!)
static const GUID HD2D_IID_ID2D1Factory =
    { 0x06152247, 0x6f50, 0x465a, { 0x92, 0x45, 0x11, 0x8b, 0xfd, 0x3b, 0x60, 0x07 } };
static const GUID HD2D_IID_IDWriteFactory =
    { 0xb859ee5a, 0xd838, 0x4b5b, { 0xa2, 0xe8, 0x1a, 0xdc, 0x7d, 0x93, 0xdb, 0x48 } };

// Called from hook_si_create_win / hook_si_set_mode in fm2006_speedup.cpp
static void hd2d_register_game_hwnd(HWND hwnd) {
    if (hwnd) {
        g_hd2d_game_hwnd.store(hwnd, std::memory_order_release);
        match3d_hook_game_wndproc(hwnd);
    }
}

struct HD2DFindWinCtx {
    DWORD pid;
    HWND  best;
};

static BOOL CALLBACK hd2d_enum_win_cb(HWND hwnd, LPARAM lp) {
    auto* ctx = reinterpret_cast<HD2DFindWinCtx*>(lp);
    DWORD pid = 0;
    if (g_hd2d_api.GetWindowThreadProcessId) {
        g_hd2d_api.GetWindowThreadProcessId(hwnd, &pid);
    }
    if (pid == ctx->pid && g_hd2d_api.IsWindowVisible && g_hd2d_api.IsWindowVisible(hwnd)) {
        RECT r{};
        if (g_hd2d_api.GetClientRect && g_hd2d_api.GetClientRect(hwnd, &r) &&
            (r.right - r.left) >= 640 && (r.bottom - r.top) >= 480) {
            ctx->best = hwnd;
            return FALSE;
        }
    }
    return TRUE;
}

static HWND hd2d_get_game_hwnd() {
    HWND h = g_hd2d_game_hwnd.load(std::memory_order_acquire);
    if (h && g_hd2d_api.IsWindow && g_hd2d_api.IsWindow(h)) return h;
    if (g_hd2d_api.EnumWindows) {
        HD2DFindWinCtx ctx{ GetCurrentProcessId(), nullptr };
        g_hd2d_api.EnumWindows(&hd2d_enum_win_cb, reinterpret_cast<LPARAM>(&ctx));
        if (ctx.best) {
            g_hd2d_game_hwnd.store(ctx.best, std::memory_order_release);
            return ctx.best;
        }
    }
    return nullptr;
}

// =============================================================================
// 4. Child Overlay Window (Created on FM 2006 UI Thread -> True HTTRANSPARENT + WS_CLIPCHILDREN)
// =============================================================================
static LRESULT CALLBACK hd2d_overlay_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_NCHITTEST:
            return HTTRANSPARENT; // 100% click-through on same-thread child without WS_EX_TRANSPARENT paint bleed!
        case WM_MOUSEACTIVATE:
            return MA_NOACTIVATE;
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT:
            if (g_hd2d_api.ValidateRect) g_hd2d_api.ValidateRect(hwnd, nullptr);
            return 0;
        default:
            break;
    }
    if (g_hd2d_api.DefWindowProcW) {
        return g_hd2d_api.DefWindowProcW(hwnd, msg, wp, lp);
    }
    return 0;
}

static void hd2d_ensure_parent_clipchildren(HWND parent) {
    if (!parent || !g_hd2d_api.GetWindowLongW || !g_hd2d_api.SetWindowLongW) return;
    LONG st = g_hd2d_api.GetWindowLongW(parent, GWL_STYLE);
    if ((st & WS_CLIPCHILDREN) == 0) {
        g_hd2d_api.SetWindowLongW(parent, GWL_STYLE, st | WS_CLIPCHILDREN);
        if (g_hd2d_api.SetWindowPos) {
            g_hd2d_api.SetWindowPos(parent, nullptr, 0, 0, 0, 0,
                                    SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        }
    }
}

static void hd2d_ui_hide_window_only() {
    HWND ov = g_hd2d_overlay_hwnd.load(std::memory_order_acquire);
    if (ov && g_hd2d_api.ShowWindow) {
        if (g_hd2d_ui_shown || (g_hd2d_api.IsWindowVisible && g_hd2d_api.IsWindowVisible(ov))) {
            g_hd2d_api.ShowWindow(ov, SW_HIDE);
            g_hd2d_ui_shown = false;
            HWND gw = g_hd2d_game_hwnd.load(std::memory_order_acquire);
            if (gw && g_hd2d_api.InvalidateRect) {
                g_hd2d_api.InvalidateRect(gw, nullptr, FALSE);
            }
        }
    }
}

static std::atomic<int16_t> g_hd2d_ui_last_log_x{ 0 };
static std::atomic<int16_t> g_hd2d_ui_last_log_y{ 0 };
static std::atomic<int16_t> g_hd2d_ui_last_log_w{ 0 };
static std::atomic<int16_t> g_hd2d_ui_last_log_h{ 0 };
static std::atomic<uint32_t> g_hd2d_highlight_gen{ 0u };

// v0.4.1.4 Pure Highlights & Net-Wobble Helpers (100% unit-testable!):
// 1) Realistic goal net wobble (~1.33s decay: -ln(0.01) / 3.45 = 1.335s).
//    Triggers ONLY on rising edge (ball entering net OR score delta) with a 2.0s cooldown —
//    NEVER re-pinned to 1.0f on every frame while the ball rests inside the net during celebration!
static constexpr float HD2D_NET_WAVE_DECAY_RATE = 3.45f;
static constexpr float HD2D_NET_WAVE_CUTOFF     = 0.01f;
static constexpr float HD2D_NET_WAVE_COOLDOWN_S = 2.00f;

static inline float hd2d_step_net_wave_pure(float cur_wave, float dt_s,
                                            bool now_in_net, bool score_edge,
                                            bool* io_was_in_net, float* io_cooldown_s) {
    if (dt_s < 0.0f) dt_s = 0.0f;
    if (dt_s > 0.25f) dt_s = 0.016f;
    float cd = io_cooldown_s ? *io_cooldown_s : 0.0f;
    if (cd > 0.0f) {
        cd -= dt_s;
        if (cd < 0.0f) cd = 0.0f;
    }
    bool was_in = io_was_in_net ? *io_was_in_net : false;
    bool enter_edge = (now_in_net && !was_in);
    if ((enter_edge || score_edge) && cd <= 0.0f) {
        cur_wave = 1.0f;
        cd = HD2D_NET_WAVE_COOLDOWN_S;
    }
    if (io_was_in_net) *io_was_in_net = now_in_net;
    if (io_cooldown_s) *io_cooldown_s = cd;

    if (cur_wave > 0.0f) {
        cur_wave *= expf(-dt_s * HD2D_NET_WAVE_DECAY_RATE);
        if (cur_wave < HD2D_NET_WAVE_CUTOFF) cur_wave = 0.0f;
    }
    return cur_wave;
}

// 2) Highlights & Goal-Replay tick-interval stabilizer (v0.5.9-fix2):
//    Tracks direct master_playback_step cadence (~16-50ms) cleanly without collapsing below 18ms
//    or tripping false has_prev=false resets on occasional 260-320ms OS/highlight pauses.
static inline double hd2d_update_tick_interval_pure(double cur_interval_s, double dt_s,
                                                    bool* io_has_prev, bool* out_reset_fx,
                                                    bool is_replay = false) {
    if (out_reset_fx) *out_reset_fx = false;
    const double max_gap  = is_replay ? 0.400 : 0.350;
    const double ema_hi   = is_replay ? 0.185 : 0.120;
    const double clamp_lo = 0.018;
    const double clamp_hi = is_replay ? 0.180 : 0.095;
    if (dt_s > max_gap || dt_s < 0.0) {
        if (io_has_prev) *io_has_prev = false;
        if (out_reset_fx) *out_reset_fx = true;
        return 0.050;
    }
    if (dt_s >= 0.012 && dt_s <= ema_hi) {
        double base = cur_interval_s;
        if (base < clamp_lo) base = clamp_lo;
        if (base > clamp_hi) base = clamp_hi;
        // Fast rise when tick cadence slows; gentler decay on fast jitter bursts!
        double nxt = (dt_s >= base) ? (base * 0.65 + dt_s * 0.35)
                                    : (base * 0.80 + dt_s * 0.20);
        if (nxt < clamp_lo) nxt = clamp_lo;
        if (nxt > clamp_hi) nxt = clamp_hi;
        return nxt;
    }
    // Micro-stall or sub-12ms duplicate burst: hold steady clamped interval!
    if (cur_interval_s < clamp_lo || cur_interval_s > clamp_hi) return 0.050;
    return cur_interval_s;
}

// Pure testable decision for bypassing PWP::rebuild_pitch_bg (slot 60 @ 0x00CB5160, 108-139ms GDI stall!)
static inline bool hd2d_should_skip_gdi_bg_rebuild_pure(bool is_match_pwp, bool hd2d_enabled,
                                                        bool user_enabled, bool fault_disabled,
                                                        bool m3d_active, bool overlay_warm) {
    return is_match_pwp && hd2d_enabled && user_enabled && !fault_disabled && !m3d_active && overlay_warm;
}

// Pure testable cadence gate for direct MATCH_CONTROLLER::master_playback_step snapshot pumping
// (eliminates the permanent post-Goal-#1 4 Hz / 234ms collapse caused by icon->dirty_sprite == 1!)
static inline bool hd2d_should_pump_mc_step_pure(bool pitch_visible, bool ui_shown,
                                                 double elapsed_since_pub_ms,
                                                 double min_period_ms = 14.0) {
    if (!pitch_visible || !ui_shown) return false;
    if (elapsed_since_pub_ms < 0.0) return true;
    return elapsed_since_pub_ms >= min_period_ms;
}

// Pure testable redundant UI-thread PWP repaint throttle (eliminates 90-95% of 1000 Hz spin-storm!)
static inline bool hd2d_should_skip_redundant_pwp_pure(
    bool d2d_active, bool probe_ok, bool vis,
    int16_t wx, int16_t wy, int16_t ww, int16_t wh,
    int32_t cur_slice, int32_t rep_cur, uint8_t sh, uint8_t sa,
    double bx, double by, double bz,
    int16_t p_wx, int16_t p_wy, int16_t p_ww, int16_t p_wh,
    int32_t p_slice, int32_t p_rep, uint8_t p_sh, uint8_t p_sa,
    double p_bx, double p_by, double p_bz,
    double elapsed_ms) {
    if (!d2d_active || !probe_ok || !vis) return false;
    if (elapsed_ms < 0.0 || elapsed_ms >= 8.0) return false;
    if (wx != p_wx || wy != p_wy || ww != p_ww || wh != p_wh) return false;
    if (cur_slice != p_slice || rep_cur != p_rep || sh != p_sh || sa != p_sa) return false;
    if (fabs(bx - p_bx) > 1e-3 || fabs(by - p_by) > 1e-3 || fabs(bz - p_bz) > 1e-3) return false;
    return true;
}

static bool hd2d_is_match_analytics_input_active() {
    return g_hd2d_pitch_visible.load(std::memory_order_acquire) &&
           g_hd2d_user_enabled.load(std::memory_order_acquire) &&
           !g_hd2d_fault_disabled.load(std::memory_order_acquire);
}

static void hd2d_reset_highlight_interpolation() {
    uint32_t s = g_hd2d_shared.seq.load(std::memory_order_relaxed);
    g_hd2d_shared.seq.store(s + 1u, std::memory_order_release);
    g_hd2d_shared.has_prev        = false;
    g_hd2d_shared.tick_interval_s = 0.050;
    g_hd2d_shared.seq.store(s + 2u, std::memory_order_release);
    g_hd2d_highlight_gen.fetch_add(1u, std::memory_order_release);
}

static void hd2d_ui_hide_overlay(bool full_match_exit = true) {
    g_hd2d_pitch_visible.store(false, std::memory_order_release);
    g_hdb_any_match_active.store(false, std::memory_order_release);
    hd2d_reset_highlight_interpolation();
    if (full_match_exit) {
        hd2d_audio_reset_match();
    } else {
        // v0.4.1.9: Mid-match highlight break (HIDN/HIDP) — softly mute ambience WITHOUT tearing down
        // audio voices so Goal #2+ highlight re-entry has ZERO audio re-init stutter!
        hd2d_audio_on_match_frame(false, true, 0.5f, 0.5f, 0u);
    }
    hd2d_ui_hide_window_only();
}

static void hd2d_ui_sync_overlay(int16_t x, int16_t y, int16_t w, int16_t h, bool want_show) {
    hd2d_resolve_user32();
    if (!g_hd2d_api.CreateWindowExW || !g_hd2d_api.SetWindowPos || !g_hd2d_api.ShowWindow) return;

    if (!want_show || w < 180 || h < 120) {
        hd2d_ui_hide_overlay();
        return;
    }

    // Store authoritative logical rect so Alt+Tab / minimize / Alt+Enter / HiDPI zoom re-sync cleanly!
    g_hd2d_ui_last_log_x.store(x, std::memory_order_relaxed);
    g_hd2d_ui_last_log_y.store(y, std::memory_order_relaxed);
    g_hd2d_ui_last_log_w.store(w, std::memory_order_relaxed);
    g_hd2d_ui_last_log_h.store(h, std::memory_order_relaxed);

    // Ensure Main Menu live background animation is hidden whenever match pitch is open!
    menu_bg_on_match_pitch_visible();

    // v0.4.0-beta HiDPI Sync: convert FM 2006 logical widget rect -> physical client pixels!
    // Keeps HD 2D++ (F9) & VAR v2 crisp at native 1440p/4K with ZERO corner shift at 1.25x..4.0x!
    int px = x, py = y, pw = w, ph = h;
    display_map_overlay_rect(x, y, w, h, &px, &py, &pw, &ph);
    x = static_cast<int16_t>(px);
    y = static_cast<int16_t>(py);
    w = static_cast<int16_t>(pw);
    h = static_cast<int16_t>(ph);

    // Match pitch IS open on screen; keep pitch_visible=true even when user toggles F9 OFF!
    match3d_on_pwp_bounds(x, y, w, h);
    g_hd2d_pitch_visible.store(true, std::memory_order_release);
    g_hdb_any_match_active.store(true, std::memory_order_release);
    if (g_hd2d_fault_disabled.load(std::memory_order_acquire) ||
        !g_hd2d_user_enabled.load(std::memory_order_acquire) ||
        match3d_is_active()) {
        hd2d_ui_hide_window_only();
        return;
    }

    HWND parent = hd2d_get_game_hwnd();
    if (!parent) return;

    // Ensure FM 2006's parent HWND clips our visible child window during ALL GDI BitBlt calls -> ZERO patch bleed!
    hd2d_ensure_parent_clipchildren(parent);

    HWND ov = g_hd2d_overlay_hwnd.load(std::memory_order_acquire);
    if (!ov || (g_hd2d_api.IsWindow && !g_hd2d_api.IsWindow(ov))) {
        static const wchar_t kClsName[] = L"FM2006_HD2D_Overlay_Wnd";
        HINSTANCE hInst = GetModuleHandleW(nullptr);
        if (!g_hd2d_wnd_class_reg && g_hd2d_api.RegisterClassExW) {
            WNDCLASSEXW wc{};
            wc.cbSize        = sizeof(wc);
            wc.style         = CS_OWNDC;
            wc.lpfnWndProc   = &hd2d_overlay_wndproc;
            wc.hInstance     = hInst;
            wc.lpszClassName = kClsName;
            g_hd2d_api.RegisterClassExW(&wc);
            g_hd2d_wnd_class_reg = true;
        }
        // NOTE: NO WS_EX_TRANSPARENT! Using WM_NCHITTEST->HTTRANSPARENT gives 100% click-through
        // while keeping opaque child clipping so FM 2006 GDI dirty rects NEVER punch through!
        ov = g_hd2d_api.CreateWindowExW(
            WS_EX_NOPARENTNOTIFY,
            kClsName, L"",
            WS_CHILD | WS_CLIPSIBLINGS,
            x, y, w, h,
            parent, nullptr, hInst, nullptr);
        if (!ov) return;
        g_hd2d_overlay_hwnd.store(ov, std::memory_order_release);
        g_hd2d_ui_last_x = x;
        g_hd2d_ui_last_y = y;
        g_hd2d_ui_last_w = w;
        g_hd2d_ui_last_h = h;
        g_hd2d_resize_w.store(w, std::memory_order_relaxed);
        g_hd2d_resize_h.store(h, std::memory_order_relaxed);
        g_hd2d_resize_gen.fetch_add(1u, std::memory_order_release);
        LARGE_INTEGER now{};
        QueryPerformanceCounter(&now);
        g_hd2d_toast_qpc.store(now.QuadPart, std::memory_order_release);
    }

    if (x != g_hd2d_ui_last_x || y != g_hd2d_ui_last_y ||
        w != g_hd2d_ui_last_w || h != g_hd2d_ui_last_h) {
        g_hd2d_api.SetWindowPos(ov, HWND_TOP, x, y, w, h, SWP_NOACTIVATE);
        g_hd2d_ui_last_x = x;
        g_hd2d_ui_last_y = y;
        g_hd2d_ui_last_w = w;
        g_hd2d_ui_last_h = h;
        g_hd2d_resize_w.store(w, std::memory_order_relaxed);
        g_hd2d_resize_h.store(h, std::memory_order_relaxed);
        g_hd2d_resize_gen.fetch_add(1u, std::memory_order_release);
    }

    bool vis_now = (g_hd2d_api.IsWindowVisible && g_hd2d_api.IsWindowVisible(ov));
    if (!g_hd2d_ui_shown || !vis_now) {
        g_hd2d_api.ShowWindow(ov, SW_SHOWNA);
        g_hd2d_ui_shown = true;
    }
}

// =============================================================================
// 5. VEH-Guarded Read-Only Engine Snapshot Reader (All Icon Subclasses!)
// =============================================================================
static inline bool hd2d_ptr_plausible(const void* p) {
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    return (v >= 0x00010000u && v < 0xFFFE0000u);
}

// Safely extract UTF-16 from FM 2006 SI_STRING (layout verified at 0x00C4FA90):
//   [si_str + 0x08] -> StringData*
//   [sd + 0x04]     -> uint16_t len
//   [sd + 0x08]     -> const wchar_t* ptr
static void hd2d_read_si_wstr(const void* si_str, wchar_t* out, int max_chars) {
    out[0] = L'\0';
    if (!hd2d_ptr_plausible(si_str) || max_chars <= 1) return;
    const uint8_t* s = reinterpret_cast<const uint8_t*>(si_str);
    const uint8_t* sd = *reinterpret_cast<const uint8_t* const*>(s + 0x08);
    if (!hd2d_ptr_plausible(sd)) return;
    uint16_t len = *reinterpret_cast<const uint16_t*>(sd + 0x04);
    if (len == 0u || len > 512u) return;
    const wchar_t* wptr = *reinterpret_cast<const wchar_t* const*>(sd + 0x08);
    if (!hd2d_ptr_plausible(wptr)) return;
    int n = static_cast<int>(len);
    if (n >= max_chars) n = max_chars - 1;
    for (int i = 0; i < n; ++i) {
        wchar_t ch = wptr[i];
        if (ch == 0) { n = i; break; }
        out[i] = ch;
    }
    out[n] = L'\0';
}

struct HD2DSnapReadArgs {
    const void*       pwp;
    const void*       mc;
    HD2DTickSnapshot* dst;
    bool              ok;
    bool              widget_visible;
};

// Forward declarations for Module 42 (MatchAnalytics) & Module 35 (MatchRules) read-only VEH helpers
static inline void ana_read_team_short_name_inner(const uint8_t* team, wchar_t* out, int max_chars);
static inline void ana_read_live_standings_from_fcore_inner(const uint8_t* fcore);
static inline bool ana_is_live_table_visible();
static inline void mr_on_live_match_tick_veh(const void* mi, const void* fx);
static inline void mr_get_live_sub_hud(int side, int* out_subs, int* out_max_subs,
                                       int* out_win, int* out_max_win);

// Binary-verified read-only human-manager detector for TEAM* (under VEH!):
//   * 0x00A1E210: [team + 0x70] = manager pointer (NON_PLAYER* or HUMAN_NON_PLAYER*)
//   * 0x00A1E300..0x00A1E30C: virtual-base PERSON subobject vtable[+0x280]:
//       - AI NON_PLAYER (primary vt 0x010DF484) -> fn280 == 0x005ED170 (xor eax,eax; ret -> NULL)
//       - HUMAN_NON_PLAYER (primary vt 0x010F724C, PERSON subobj vt 0x010F6F8C) -> fn280 == 0x00A5EBA0 (non-NULL!)
//   * Fallback for Reserve/Youth teams: TEAM::get_manager(team, 1) @ 0x00A1E1D0 -> check same vtable[+0x280]!
static inline bool hd2d_mgr_ptr_is_human_veh(const uint8_t* mgr) {
    if (!hd2d_ptr_plausible(mgr)) return false;
    uintptr_t vt0 = *reinterpret_cast<const uintptr_t*>(mgr);
    if (vt0 == 0x010F724Cu) return true;  // HUMAN_NON_PLAYER primary vtable
    if (vt0 == 0x010DF484u) return false; // AI NON_PLAYER primary vtable
    const int32_t* vbptr = *reinterpret_cast<const int32_t* const*>(mgr + 0x04);
    if (hd2d_ptr_plausible(vbptr)) {
        int32_t vboff = vbptr[1]; // [vbptr + 4]
        if (vboff > 0 && vboff < 0x1000) {
            const uint8_t* psub = mgr + 4 + vboff;
            const uintptr_t* pvt = *reinterpret_cast<const uintptr_t* const*>(psub);
            if (hd2d_ptr_plausible(pvt)) {
                uintptr_t pvt_va = reinterpret_cast<uintptr_t>(pvt);
                uintptr_t fn280  = pvt[0x280 / 4];
                if (pvt_va == 0x010F6F8Cu || fn280 == 0x00A5EBA0u) return true;
                if (fn280 == 0x005ED170u) return false;
                if (fn280 >= 0x00401000u && fn280 < 0x01400000u) {
                    using AsHumanFn = void* (__thiscall*)(const void*);
                    return reinterpret_cast<AsHumanFn>(fn280)(psub) != nullptr;
                }
            }
        }
    }
    return false;
}

static inline bool hd2d_team_is_human_veh(const uint8_t* team) {
    if (!hd2d_ptr_plausible(team)) return false;
    const uint8_t* mgr = *reinterpret_cast<const uint8_t* const*>(team + 0x70);
    if (hd2d_ptr_plausible(mgr)) {
        return hd2d_mgr_ptr_is_human_veh(mgr);
    }
    // Fallback for reserve/youth teams controlled by senior club human manager
    using TeamGetMgrFn = void* (__thiscall*)(const void*, uint8_t);
    const uint8_t* res_mgr = reinterpret_cast<const uint8_t*>(
        reinterpret_cast<TeamGetMgrFn>(0x00A1E1D0u)(team, 1u));
    return hd2d_mgr_ptr_is_human_veh(res_mgr);
}

static void __cdecl hd2d_read_snapshot_inner(void* varg) {
    auto* a = reinterpret_cast<HD2DSnapReadArgs*>(varg);
    a->ok = false;
    a->widget_visible = false;
    if (!hd2d_ptr_plausible(a->pwp) || !a->dst) return;

    const uint8_t* p = reinterpret_cast<const uint8_t*>(a->pwp);
    uintptr_t pvt = *reinterpret_cast<const uintptr_t*>(p);
    if (pvt != VA_PWP_VTBL) return;

    uint8_t vis_flags = *(p + 0x20);
    a->widget_visible = ((vis_flags & 0x02u) != 0u);
    if (!a->widget_visible) return;

    HD2DTickSnapshot* s = a->dst;
    memset(s, 0, sizeof(*s));
    LARGE_INTEGER qpc{};
    QueryPerformanceCounter(&qpc);
    s->qpc = qpc.QuadPart;

    // 1) Pitch widget geometry & condition
    s->geom.wx          = *reinterpret_cast<const int16_t*>(p + 0x28);
    s->geom.wy          = *reinterpret_cast<const int16_t*>(p + 0x2A);
    s->geom.ww          = *reinterpret_cast<const int16_t*>(p + 0x2C);
    s->geom.wh          = *reinterpret_cast<const int16_t*>(p + 0x2E);
    s->geom.hide_goals  = (*(p + 0x64) & 0x01u) ? 1u : 0u;
    s->geom.is_vertical = (*(p + 0x66) & 0x01u) ? 1u : 0u;
    s->geom.pitch_cond  = *reinterpret_cast<const uint16_t*>(p + 0x68);
    s->geom.runoff_px   = *reinterpret_cast<const int16_t*>(p + 0xA8);
    s->geom.margin_aa   = *reinterpret_cast<const int16_t*>(p + 0xAA);
    s->geom.icon_px     = *reinterpret_cast<const int16_t*>(p + 0xC20);
    s->geom.ball_px     = *reinterpret_cast<const int16_t*>(p + 0xC22);
    s->geom.world_len   = *reinterpret_cast<const double*>(p + 0xC28);
    s->geom.world_wid   = *reinterpret_cast<const double*>(p + 0xC30);
    double gd_raw       = *reinterpret_cast<const double*>(p + 0xA0);
    s->geom.goal_depth_w = (gd_raw >= 14.0 && gd_raw <= 36.0) ? gd_raw : 18.0;
    s->geom.x_off       = *reinterpret_cast<const int16_t*>(p + 0xC4C);
    s->geom.y_off_horiz = *reinterpret_cast<const int16_t*>(p + 0xC4E);
    s->geom.y_off_vert  = *reinterpret_cast<const int16_t*>(p + 0xC50);
    s->geom.scale       = *reinterpret_cast<const double*>(p + 0xC58);
    s->geom.wx_valid    = 0u;
    s->geom.wx_wind     = 0;
    s->geom.wx_precip   = 0;
    s->geom.temp_c      = 18;
    s->geom.wx_mode     = HD2D_WX_DRY;
    s->geom.crowd_valid  = 0u;
    s->geom.time_valid   = 0u;
    s->geom.kickoff_hour = 15u;
    s->geom.score_valid  = 0u;
    s->geom.score_home   = 0u;
    s->geom.score_away   = 0u;
    s->geom.bench_side    = 0u;
    s->geom.match_month   = 0u;
    s->geom.home_club_rep = 0u;
    s->geom.attendance    = 0;
    s->geom.stadium_cap   = 0;
    s->geom.stadium_uid   = 0u;
    s->geom.nation_uid    = 0;
    s->geom.continent_uid = 0;
    s->geom.city_lat      = 0.0f;
    s->geom.city_lon      = 0.0f;
    s->geom.city_alt      = 0;
    s->geom.geo_valid     = 0u;
    s->geom.cur_slice     = -1;
    s->geom.raw_rep_cur   = -1;
    s->geom.is_replay     = 0u;

    if (s->geom.ww < 180 || s->geom.wh < 120 || s->geom.ww > 7680 || s->geom.wh > 4320) return;
    if (!(s->geom.world_len > 200.0 && s->geom.world_len < 3000.0)) s->geom.world_len = 1100.0;
    if (!(s->geom.world_wid > 150.0 && s->geom.world_wid < 2500.0)) s->geom.world_wid = 750.0;
    if (!(s->geom.scale > 0.05 && s->geom.scale < 20.0)) return;

    // Authoritative weather + attendance + stadium UID/capacity + kickoff hour + score from MATCH_CONTROLLER:
    //   [mc+0x38]=MATCH_INFO* -> [+0xA8]=MATCH_FIXTURE*
    //     [+0xD60]=wind, [+0xD61]=precip (0..9), [+0xD62]=temp_c
    //     [+0x08]=FIXTURE_CORE* (vtable 0x010A1854)
    //       [+0x10]=STADIUM* (vtable 0x01108EFC) -> [+0x14]=uid, [+0x34]=capacity
    //       [+0x38]=DATE_TIME (vtable 0x00E32604) -> [+0x40]=kickoff_hour
    //       [+0x74]=attendance, [+0x88]=score_home, [+0x8E]=score_away
    if (hd2d_ptr_plausible(a->mc)) {
        const uint8_t* mc = reinterpret_cast<const uint8_t*>(a->mc);
        // v0.4.1.5: Read-only replay cursor detection ([mc + 0xDBC] >= 0 during goal replays!)
        int32_t rep_cur = *reinterpret_cast<const int32_t*>(mc + 0xDBC);
        s->geom.raw_rep_cur = rep_cur;
        if (rep_cur >= 0 && rep_cur < 1000000) {
            s->geom.is_replay = 1u;
        }
        const uint8_t* mi = *reinterpret_cast<const uint8_t* const*>(mc + 0x38);
        if (hd2d_ptr_plausible(mi)) {
            // v0.4.1-beta: verified [mi + 0xC8] = cur_slice (4 slices/sec -> minute = slice / 240)
            int32_t csl = *reinterpret_cast<const int32_t*>(mi + 0xC8);
            if (csl >= 0 && csl < 40000) {
                s->geom.cur_slice    = csl;
                s->geom.match_minute = static_cast<int16_t>(csl / 240);
            }
            const uint8_t* fx = *reinterpret_cast<const uint8_t* const*>(mi + 0xA8);
            if (hd2d_ptr_plausible(fx)) {
                // Feed real MATCH_INFO* slice/period & committed subs to Module 35 (5 subs in 3 windows!)
                mr_on_live_match_tick_veh(mi, fx);

                // Read authoritative native MATCH_TEAM_STATS (+0xB80 Home, +0xC70 Away; stride 0xF0):
                //   +0x15 ('m_sg') = Shots, +0x16 ('m_on') = Shots on Target, +0x30 ('m_ps') = Possession ticks
                const uint8_t* ts_h = fx + 0xB80;
                const uint8_t* ts_a = fx + 0xC70;
                uint8_t sh_h = ts_h[0x15], on_h = ts_h[0x16];
                uint8_t sh_a = ts_a[0x15], on_a = ts_a[0x16];
                int32_t ps_h = *reinterpret_cast<const int32_t*>(ts_h + 0x30);
                int32_t ps_a = *reinterpret_cast<const int32_t*>(ts_a + 0x30);
                if (sh_h <= 120u && sh_a <= 120u && on_h <= sh_h + 2u && on_a <= sh_a + 2u &&
                    ps_h >= 0 && ps_a >= 0 && ps_h < 20000000 && ps_a < 20000000) {
                    s->geom.native_stats_valid = 1u;
                    s->geom.native_shots[0]    = sh_h;
                    s->geom.native_shots[1]    = sh_a;
                    s->geom.native_shots_on[0] = (on_h > sh_h) ? sh_h : on_h;
                    s->geom.native_shots_on[1] = (on_a > sh_a) ? sh_a : on_a;
                    s->geom.native_poss_raw[0] = ps_h;
                    s->geom.native_poss_raw[1] = ps_a;
                }

                int8_t wnd = *reinterpret_cast<const int8_t*>(fx + 0xD60);
                int8_t prc = *reinterpret_cast<const int8_t*>(fx + 0xD61);
                int8_t tc  = *reinterpret_cast<const int8_t*>(fx + 0xD62);
                if (wnd >= 0 && wnd <= 4 && prc >= 0 && prc <= 9 && tc >= -35 && tc <= 55) {
                    s->geom.wx_valid  = 1u;
                    s->geom.wx_wind   = wnd;
                    s->geom.wx_precip = prc;
                    s->geom.temp_c    = tc;
                }
                const uint8_t* fcore = *reinterpret_cast<const uint8_t* const*>(fx + 0x08);
                if (hd2d_ptr_plausible(fcore)) {
                    uintptr_t fvt = *reinterpret_cast<const uintptr_t*>(fcore);
                    if (fvt == 0x010A1854u) {
                        int8_t sh = *reinterpret_cast<const int8_t*>(fcore + 0x88);
                        int8_t sa = *reinterpret_cast<const int8_t*>(fcore + 0x8E);
                        if (sh >= 0 && sh <= 40 && sa >= 0 && sa <= 40) {
                            s->geom.score_valid = 1u;
                            s->geom.score_home  = static_cast<uint8_t>(sh);
                            s->geom.score_away  = static_cast<uint8_t>(sa);
                        }
                        uintptr_t dtvt = *reinterpret_cast<const uintptr_t*>(fcore + 0x38);
                        if (dtvt == 0x00E32604u) {
                            int16_t doy = *reinterpret_cast<const int16_t*>(fcore + 0x3C);
                            s->geom.match_month = hd2d_day_of_year_to_month(doy);
                            uint8_t hr = *reinterpret_cast<const uint8_t*>(fcore + 0x40);
                            if (hr <= 23u) {
                                s->geom.time_valid   = 1u;
                                s->geom.kickoff_hour = hr;
                            }
                        }
                        // v0.5.9-fix: Cache invariant match metadata per (pwp, fcore) so 800Hz UI ticks
                        // NEVER re-run virtual TEAM::get_manager / STADIUM / CITY / NATION pointer chases!
                        static const void* s_meta_pwp     = nullptr;
                        static const void* s_meta_fcore   = nullptr;
                        static int32_t     s_meta_comp    = 0;
                        static uint16_t    s_meta_hrep    = 0u;
                        static int32_t     s_meta_huid    = 0;
                        static int32_t     s_meta_auid    = 0;
                        static wchar_t     s_meta_hname[32] = {};
                        static wchar_t     s_meta_aname[32] = {};
                        static uint8_t     s_meta_uvalid  = 0u;
                        static uint8_t     s_meta_uside   = 0u;

                        if (a->pwp != s_meta_pwp || fcore != s_meta_fcore) {
                            s_meta_pwp    = a->pwp;
                            s_meta_fcore  = fcore;
                            s_meta_comp   = 0;
                            s_meta_hrep   = 0u;
                            s_meta_huid   = 0;
                            s_meta_auid   = 0;
                            s_meta_hname[0] = L'\0';
                            s_meta_aname[0] = L'\0';
                            s_meta_uvalid = 0u;
                            s_meta_uside  = 0u;

                            const uint8_t* comp_p = *reinterpret_cast<const uint8_t* const*>(fcore + 0x08);
                            if (hd2d_ptr_plausible(comp_p)) {
                                int32_t cuid = *reinterpret_cast<const int32_t*>(comp_p + 0x14);
                                if (cuid > 0) s_meta_comp = cuid;
                            }
                            const uint8_t* hteam = *reinterpret_cast<const uint8_t* const*>(fcore + 0x1C);
                            if (hd2d_ptr_plausible(hteam)) {
                                int16_t hrep = *reinterpret_cast<const int16_t*>(hteam + 0x6C);
                                if (hrep >= 50 && hrep <= 10000) s_meta_hrep = static_cast<uint16_t>(hrep);
                                int32_t huid = *reinterpret_cast<const int32_t*>(hteam + 0x14);
                                if (huid > 0) s_meta_huid = huid;
                                ana_read_team_short_name_inner(hteam, s_meta_hname, 32);
                            }
                            const uint8_t* ateam = *reinterpret_cast<const uint8_t* const*>(fcore + 0x28);
                            if (hd2d_ptr_plausible(ateam)) {
                                int32_t auid = *reinterpret_cast<const int32_t*>(ateam + 0x14);
                                if (auid > 0) s_meta_auid = auid;
                                ana_read_team_short_name_inner(ateam, s_meta_aname, 32);
                            }
                            bool h_is_hum = hd2d_team_is_human_veh(hteam);
                            bool a_is_hum = hd2d_team_is_human_veh(ateam);
                            if (h_is_hum || a_is_hum) {
                                s_meta_uvalid = 1u;
                                s_meta_uside  = (a_is_hum && !h_is_hum) ? 1u : 0u;
                                char cn[48] = {};
                                const wchar_t* wnm = (s_meta_uside == 1u) ? s_meta_aname : s_meta_hname;
                                WideCharToMultiByte(CP_UTF8, 0, wnm, -1, cn, sizeof(cn), nullptr, nullptr);
                                log_newgame_diag("HD2D_USER_SIDE: home_human=%d away_human=%d -> user_team_side=%u (%s)",
                                                 h_is_hum ? 1 : 0, a_is_hum ? 1 : 0,
                                                 static_cast<unsigned>(s_meta_uside),
                                                 cn[0] ? cn : "UserTeam");
                            }
                        }
                        s->geom.comp_uid        = s_meta_comp;
                        s->geom.home_club_rep   = s_meta_hrep;
                        s->geom.home_team_uid   = s_meta_huid;
                        s->geom.away_team_uid   = s_meta_auid;
                        wcsncpy(s->geom.home_name, s_meta_hname, 31); s->geom.home_name[31] = L'\0';
                        wcsncpy(s->geom.away_name, s_meta_aname, 31); s->geom.away_name[31] = L'\0';
                        s->geom.user_team_valid = s_meta_uvalid;
                        s->geom.user_team_side  = s_meta_uside;

                        // v0.5.9-fix: Wall-clock QPC throttle (>= 3.0s) instead of `% 45` call count
                        // (previously ran 18-22x/sec on UI thread, causing 43ms snap stalls!).
                        // Only re-scan live league standings when Live Table (F8) is open or once on match start!
                        static int64_t     s_ana_tbl_last_qpc = 0;
                        static const void* s_ana_tbl_last_fc  = nullptr;
                        const bool need_tbl_init = (fcore != s_ana_tbl_last_fc);
                        const double tbl_age_s = (g_hd2d_qpc_freq > 0 && s_ana_tbl_last_qpc > 0)
                            ? (static_cast<double>(s->qpc - s_ana_tbl_last_qpc) / static_cast<double>(g_hd2d_qpc_freq))
                            : 99.0;
                        if (s->geom.is_replay == 0u &&
                            (need_tbl_init || (ana_is_live_table_visible() && tbl_age_s >= 3.0))) {
                            s_ana_tbl_last_fc  = fcore;
                            s_ana_tbl_last_qpc = s->qpc;
                            ana_read_live_standings_from_fcore_inner(fcore);
                        }
                    }
                    int32_t att = *reinterpret_cast<const int32_t*>(fcore + 0x74);
                    const uint8_t* stad = *reinterpret_cast<const uint8_t* const*>(fcore + 0x10);
                    if (hd2d_ptr_plausible(stad)) {
                        if (*reinterpret_cast<const uintptr_t*>(stad) == 0x01108EFCu) {
                            int32_t sid = *reinterpret_cast<const int32_t*>(stad + 0x14);
                            if (sid > 0) s->geom.stadium_uid = static_cast<uint32_t>(sid);
                            // v60: Real DB geography from STADIUM+0x48 (CITY*, vt=0x010E1794) -> lat/lon/alt + NATION/CONTINENT!
                            const uint8_t* city = *reinterpret_cast<const uint8_t* const*>(stad + 0x48);
                            if (hd2d_ptr_plausible(city) && *reinterpret_cast<const uintptr_t*>(city) == 0x010E1794u) {
                                float clat = *reinterpret_cast<const float*>(city + 0x30);
                                float clon = *reinterpret_cast<const float*>(city + 0x34);
                                int16_t calt = *reinterpret_cast<const int16_t*>(city + 0x52);
                                if (clat >= -90.0f && clat <= 90.0f && clon >= -180.0f && clon <= 180.0f &&
                                    (clat != 0.0f || clon != 0.0f)) {
                                    s->geom.city_lat  = clat;
                                    s->geom.city_lon  = clon;
                                    s->geom.city_alt  = (calt >= -500 && calt <= 6000) ? calt : 0;
                                    s->geom.geo_valid = 1u;
                                }
                                const uint8_t* cnat = *reinterpret_cast<const uint8_t* const*>(city + 0x2C);
                                if (hd2d_ptr_plausible(cnat) && *reinterpret_cast<const uintptr_t*>(cnat) == 0x010F1934u) {
                                    int32_t nuid = *reinterpret_cast<const int32_t*>(cnat + 0x14);
                                    if (nuid > 0) s->geom.nation_uid = nuid;
                                    const uint8_t* cont = *reinterpret_cast<const uint8_t* const*>(cnat + 0xC8);
                                    if (hd2d_ptr_plausible(cont) && *reinterpret_cast<const uintptr_t*>(cont) == 0x010F8204u) {
                                        int32_t cuid = *reinterpret_cast<const int32_t*>(cont + 0x14);
                                        if (cuid >= 1 && cuid <= 8) s->geom.continent_uid = cuid;
                                    }
                                }
                            }
                        }
                        int32_t cap = *reinterpret_cast<const int32_t*>(stad + 0x34);
                        if (cap >= 200 && cap <= 250000 && att >= 0 && att <= cap * 2) {
                            s->geom.crowd_valid = 1u;
                            s->geom.attendance  = att;
                            s->geom.stadium_cap = cap;
                        }
                    }
                    // Fallback nation/continent via Home TEAM+0x38 (CLUB*, vt=0x010EFFCC) -> +0xDC (NATION*)
                    if (s->geom.nation_uid == 0 && fvt == 0x010A1854u) {
                        const uint8_t* hteam = *reinterpret_cast<const uint8_t* const*>(fcore + 0x1C);
                        if (hd2d_ptr_plausible(hteam) && hteam[0x40] == 0u) {
                            const uint8_t* hclub = *reinterpret_cast<const uint8_t* const*>(hteam + 0x38);
                            if (hd2d_ptr_plausible(hclub) && *reinterpret_cast<const uintptr_t*>(hclub) == 0x010EFFCCu) {
                                const uint8_t* hnat = *reinterpret_cast<const uint8_t* const*>(hclub + 0xDC);
                                if (hd2d_ptr_plausible(hnat) && *reinterpret_cast<const uintptr_t*>(hnat) == 0x010F1934u) {
                                    int32_t nuid = *reinterpret_cast<const int32_t*>(hnat + 0x14);
                                    if (nuid > 0) s->geom.nation_uid = nuid;
                                    const uint8_t* cont = *reinterpret_cast<const uint8_t* const*>(hnat + 0xC8);
                                    if (hd2d_ptr_plausible(cont) && *reinterpret_cast<const uintptr_t*>(cont) == 0x010F8204u) {
                                        int32_t cuid = *reinterpret_cast<const int32_t*>(cont + 0x14);
                                        if (cuid >= 1 && cuid <= 8) s->geom.continent_uid = cuid;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    s->geom.wx_mode = static_cast<uint8_t>(
        hd2d_resolve_weather(s->geom.wx_valid != 0u, s->geom.wx_precip, s->geom.temp_c, s->geom.pitch_cond));

    // 2) 6 Team kits at [pwp + 0xB6C + team_idx * 20] (verified at 0x00CA2520)
    for (int t = 0; t < 6; ++t) {
        const uint8_t* k = p + 0xB6C + t * 20;
        s->kits[t].primary_argb   = *reinterpret_cast<const uint32_t*>(k + 0x00);
        s->kits[t].secondary_argb = *reinterpret_cast<const uint32_t*>(k + 0x04);
        s->kits[t].text_argb      = *reinterpret_cast<const uint32_t*>(k + 0x08);
        s->kits[t].outline_argb   = *reinterpret_cast<const uint32_t*>(k + 0x0C);
        s->kits[t].style          = *(k + 0x10);
    }

    // 3) Icon list [pwp + 0xB60] (ball + all starters + all bench subs + ref + 2 linesmen + 2 physios)
    const uint8_t* icon_list = *reinterpret_cast<const uint8_t* const*>(p + 0xB60);
    if (!hd2d_ptr_plausible(icon_list)) return;
    int16_t icon_cnt = *reinterpret_cast<const int16_t*>(icon_list + 0x08);
    if (icon_cnt <= 0 || icon_cnt > 128) return;
    const void* const* arr = *reinterpret_cast<const void* const* const*>(icon_list + 0x04);
    if (!hd2d_ptr_plausible(arr)) return;
    int16_t ball_idx = *reinterpret_cast<const int16_t*>(p + 0xB66);

    // v0.4.1-beta: Binary-verified MC+0xDD0 (stride 0x58) -> MATCH_PLAYER* (+0x0C = real person_id!)
    int32_t icon_to_pid[128] = {};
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
                        uintptr_t mvt = *reinterpret_cast<const uintptr_t*>(mp);
                        if (mvt == 0x010DE398u || mvt == 0x0108D634u) {
                            int32_t ruid = *reinterpret_cast<const int32_t*>(mp + 0x0C);
                            if (ruid > 0) icon_to_pid[ic_idx] = ruid;
                        }
                    }
                }
            }
        }
    }

    for (int i = 0; i < icon_cnt; ++i) {
        const uint8_t* ic = reinterpret_cast<const uint8_t*>(arr[i]);
        if (!hd2d_ptr_plausible(ic)) continue;
        uintptr_t ivt = *reinterpret_cast<const uintptr_t*>(ic);

        double ix = *reinterpret_cast<const double*>(ic + 0x08);
        double iy = *reinterpret_cast<const double*>(ic + 0x10);
        double iz = *reinterpret_cast<const double*>(ic + 0x18);
        if (!(ix > -1000.0 && ix < 4000.0 && iy > -1000.0 && iy < 4000.0)) continue;
        if (!(iz > -5.0 && iz < 20.0)) iz = 0.0;

        if (i == ball_idx || ivt == VA_BALL_ICON_VTBL) {
            s->ball.x          = ix;
            s->ball.y          = iy;
            s->ball.z          = iz;
            s->ball.flags      = *reinterpret_cast<const uint32_t*>(ic + 0x14C);
            s->ball.color_argb = *reinterpret_cast<const uint32_t*>(ic + 0x274);
            s->ball.valid      = 1u;
        } else if ((ivt == VA_PLAYER_ICON_VTBL || ivt == VA_OFFICIAL_ICON_VTBL || ivt == VA_MEDICAL_ICON_VTBL) &&
                   s->player_count < HD2D_MAX_PLAYERS) {
            uint32_t pflags = *reinterpret_cast<const uint32_t*>(ic + 0x2B8);
            if (hd2d_is_inactive_sentinel_pos(ix, iy, pflags, s->geom.world_wid, s->geom.world_len)) continue;
            HD2DPlayerSnap& pl = s->players[s->player_count];
            pl.x         = ix;
            pl.y         = iy;
            pl.z         = iz;
            pl.angle_deg = static_cast<float>(*reinterpret_cast<const int16_t*>(ic + 0x26));
            int32_t tidx = *reinterpret_cast<const int32_t*>(ic + 0x27C);
            if (tidx < 0 || tidx > 5) tidx = 0;
            pl.team_idx  = tidx;
            pl.flags     = pflags;
            if (pl.flags & 0x40u) {
                pl.primary_argb   = *reinterpret_cast<const uint32_t*>(ic + 0x2C0);
                pl.secondary_argb = *reinterpret_cast<const uint32_t*>(ic + 0x2C4);
                pl.text_argb      = *reinterpret_cast<const uint32_t*>(ic + 0x2C8);
            } else {
                pl.primary_argb   = s->kits[tidx].primary_argb;
                pl.secondary_argb = s->kits[tidx].secondary_argb;
                pl.text_argb      = s->kits[tidx].text_argb;
            }
            pl.show_name = (*(ic + 0x13C) != 0u || (pl.flags & 0x01u) != 0u) ? 1u : 0u;
            pl.shirt[0]   = L'\0';
            pl.surname[0] = L'\0';
            pl.is_bench   = 0u;

            if (ivt == VA_PLAYER_ICON_VTBL) {
                pl.kind     = HD2D_ENT_PLAYER;
                pl.is_bench = hd2d_is_bench_pos(ix, iy, s->geom.world_wid, s->geom.world_len) ? 1u : 0u;
                hd2d_read_si_wstr(ic + 0x2D0, pl.shirt, 6);
                const uint8_t* txt = *reinterpret_cast<const uint8_t* const*>(ic + 0x258);
                if (hd2d_ptr_plausible(txt)) {
                    hd2d_read_si_wstr(txt + 0x04, pl.surname, 28);
                }
                // Strict person_id resolution (real DB UID -> fallback deterministic identity hash; NEVER slot index!)
                int32_t pid = (i < 128) ? icon_to_pid[i] : 0;
                if (pid <= 0) {
                    uint32_t h = 2166136261u;
                    h = (h ^ static_cast<uint32_t>(tidx)) * 16777619u;
                    for (int c = 0; c < 6 && pl.shirt[c]; ++c) h = (h ^ static_cast<uint32_t>(pl.shirt[c])) * 16777619u;
                    for (int c = 0; c < 28 && pl.surname[c]; ++c) h = (h ^ static_cast<uint32_t>(pl.surname[c])) * 16777619u;
                    pid = static_cast<int32_t>((h & 0x7FFFFFFFu) | 0x40000000u);
                }
                pl.person_id = pid;
            } else if (ivt == VA_OFFICIAL_ICON_VTBL) {
                // Verified at 0x00D12C05: [official_icon + 0x2D0] = role (2 = Referee, 3 = Linesman)
                int32_t role = *reinterpret_cast<const int32_t*>(ic + 0x2D0);
                pl.kind = (role == 3) ? HD2D_ENT_LINESMAN : HD2D_ENT_REFEREE;
            } else {
                pl.kind = HD2D_ENT_MEDICAL;
                pl.is_bench = hd2d_is_bench_pos(ix, iy, s->geom.world_wid, s->geom.world_len) ? 1u : 0u;
            }
            pl.valid = 1u;
            if (pl.kind == HD2D_ENT_PLAYER && pl.is_bench && ix < -20.0) {
                s->geom.bench_side = 1u; // FM placed bench subs along top (x < -20) touchline
            }
            s->player_count++;
        }
    }
    // v0.4.1.5 Goal Replay Optimization: latch bench_side per (pwp, stadium_uid) so temporary
    // absence of bench icons during goal replays / camera cuts NEVER flips bench_side 1->0
    // and NEVER triggers a 40-120ms CPU/GPU static_bg_bmp rebuild!
    {
        static const void* s_latch_pwp  = nullptr;
        static uint32_t    s_latch_stad = 0u;
        static uint8_t     s_latch_side = 0u;
        if (a->pwp != s_latch_pwp || (s->geom.stadium_uid != 0u && s->geom.stadium_uid != s_latch_stad)) {
            s_latch_pwp  = a->pwp;
            s_latch_stad = s->geom.stadium_uid;
            s_latch_side = s->geom.bench_side;
        } else if (s->geom.bench_side != 0u) {
            s_latch_side = 1u;
        } else {
            s->geom.bench_side = s_latch_side;
        }
    }
    a->ok = (s->player_count > 0 || s->ball.valid != 0u);
}

static bool hd2d_safe_read_snapshot(const void* pwp, const void* mc,
                                    HD2DTickSnapshot* dst, bool* out_vis) {
    HD2DSnapReadArgs args{ pwp, mc, dst, false, false };
    int ok = run_guarded_call(&hd2d_read_snapshot_inner, &args);
    if (!ok) {
        g_hd2d_snap_faults.fetch_add(1u, std::memory_order_relaxed);
        if (out_vis) *out_vis = false;
        return false;
    }
    if (out_vis) *out_vis = args.widget_visible;
    return args.ok;
}

static bool hd2d_positions_changed(const HD2DTickSnapshot& a, const HD2DTickSnapshot& b) {
    if (a.player_count != b.player_count || a.ball.valid != b.ball.valid) return true;
    if (b.ball.valid) {
        if (fabs(a.ball.x - b.ball.x) > 1e-3 || fabs(a.ball.y - b.ball.y) > 1e-3 ||
            fabs(a.ball.z - b.ball.z) > 1e-3) return true;
    }
    for (int i = 0; i < b.player_count; ++i) {
        if (fabs(a.players[i].x - b.players[i].x) > 1e-3 ||
            fabs(a.players[i].y - b.players[i].y) > 1e-3) return true;
    }
    return false;
}

static void hd2d_publish_snapshot(const HD2DTickSnapshot& snap) {
    uint32_t s = g_hd2d_shared.seq.load(std::memory_order_relaxed);
    g_hd2d_shared.seq.store(s + 1u, std::memory_order_release); // odd = writing

    if (!g_hd2d_shared.has_curr) {
        g_hd2d_shared.curr = snap;
        g_hd2d_shared.prev = snap;
        g_hd2d_shared.has_curr = true;
        g_hd2d_shared.has_prev = false;
        g_hd2d_shared.tick_interval_s = 0.050;
        g_hd2d_shared.tick_count = 1u;
    } else if (hd2d_detect_timecode_jump_pure(g_hd2d_shared.curr.geom.cur_slice, snap.geom.cur_slice,
                                              g_hd2d_shared.curr.geom.is_replay, snap.geom.is_replay)) {
        // v0.4.1.5: Clean reset on replay entry/exit or rewind/timecode skip -> ZERO dt spikes or rubber-banding!
        g_hd2d_shared.prev = snap;
        g_hd2d_shared.curr = snap;
        g_hd2d_shared.has_prev = false;
        g_hd2d_shared.tick_interval_s = 0.050;
        g_hd2d_highlight_gen.fetch_add(1u, std::memory_order_release);
        g_hd2d_shared.tick_count++;
    } else if (hd2d_positions_changed(g_hd2d_shared.curr, snap)) {
        double dt = (g_hd2d_qpc_freq > 0)
            ? static_cast<double>(snap.qpc - g_hd2d_shared.curr.qpc) / static_cast<double>(g_hd2d_qpc_freq)
            : 0.050;
        g_hd2d_shared.prev = g_hd2d_shared.curr;
        g_hd2d_shared.curr = snap;
        g_hd2d_shared.has_prev = true;
        bool reset_fx = false;
        g_hd2d_shared.tick_interval_s = hd2d_update_tick_interval_pure(
            g_hd2d_shared.tick_interval_s, dt, &g_hd2d_shared.has_prev, &reset_fx,
            snap.geom.is_replay != 0u);
        if (reset_fx) {
            g_hd2d_highlight_gen.fetch_add(1u, std::memory_order_release);
        }
        g_hd2d_shared.tick_count++;
    } else {
        int64_t keep_qpc = g_hd2d_shared.curr.qpc;
        g_hd2d_shared.curr = snap;
        g_hd2d_shared.curr.qpc = keep_qpc;
    }

    g_hd2d_shared.seq.store(s + 2u, std::memory_order_release); // even = stable
}

static bool hd2d_read_seqlock(HD2DTickSnapshot* out_prev, HD2DTickSnapshot* out_curr,
                              double* out_interval, bool* out_has_prev) {
    for (int tries = 0; tries < 4; ++tries) {
        uint32_t s1 = g_hd2d_shared.seq.load(std::memory_order_acquire);
        if (s1 & 1u) { SwitchToThread(); continue; }
        if (!g_hd2d_shared.has_curr) return false;
        *out_prev     = g_hd2d_shared.prev;
        *out_curr     = g_hd2d_shared.curr;
        *out_interval = g_hd2d_shared.tick_interval_s;
        *out_has_prev = g_hd2d_shared.has_prev;
        std::atomic_thread_fence(std::memory_order_acquire);
        uint32_t s2 = g_hd2d_shared.seq.load(std::memory_order_acquire);
        if (s1 == s2) return true;
    }
    return false;
}

// =============================================================================
// 6. Direct2D 1.1 / DirectWrite Procedural GPU Renderer ("HD 2D++", v40 Polish)
// =============================================================================
static inline D2D1_COLOR_F d2d_rgba(float r, float g, float b, float a = 1.0f) {
    D2D1_COLOR_F c{ r, g, b, a };
    return c;
}

static inline D2D1_COLOR_F d2d_argb(uint32_t argb, float alpha = 1.0f) {
    float r = static_cast<float>((argb >> 16) & 0xFFu) / 255.0f;
    float g = static_cast<float>((argb >>  8) & 0xFFu) / 255.0f;
    float b = static_cast<float>( argb        & 0xFFu) / 255.0f;
    return d2d_rgba(r, g, b, alpha);
}

static inline D2D1_POINT_2F d2d_pt(float x, float y) {
    D2D1_POINT_2F p{ x, y };
    return p;
}

static inline D2D1_RECT_F d2d_rc(float l, float t, float r, float b) {
    D2D1_RECT_F rc{ l, t, r, b };
    return rc;
}

static inline D2D1_ELLIPSE d2d_el(float cx, float cy, float rx, float ry) {
    D2D1_ELLIPSE e{ { cx, cy }, rx, ry };
    return e;
}

static inline D2D1_MATRIX_3X2_F d2d_identity() {
    D2D1_MATRIX_3X2_F m{ 1.f, 0.f, 0.f, 1.f, 0.f, 0.f };
    return m;
}

static inline D2D1_MATRIX_3X2_F d2d_rotate_around(float rad, float cx, float cy) {
    float cs = cosf(rad), sn = sinf(rad);
    D2D1_MATRIX_3X2_F m{};
    m._11 = cs;  m._12 = sn;
    m._21 = -sn; m._22 = cs;
    m._31 = cx - cx * cs + cy * sn;
    m._32 = cy - cx * sn - cy * cs;
    return m;
}

static inline uint32_t hd2d_hash32(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7FEB352Du;
    x ^= x >> 15;
    x *= 0x846CA68Bu;
    x ^= x >> 16;
    return x;
}

static inline uint8_t hd2d_clamp_u8(int v) {
    if (v < 0) return 0;
    if (v > 255) return 255;
    return static_cast<uint8_t>(v);
}

struct HD2DBallTrailNode {
    float x, y, r;
    float age_s;
};

struct HD2DScuffMark {
    float wx, wy;
    float angle_rad;
    float age_s;
    bool  active;
};

struct HD2DWeatherParticle {
    float u, v;
    float speed;
    float length;
    float phase;
};

static inline D2D1_MATRIX_3X2_F d2d_srt(float s, float rad, float tx, float ty) {
    float cs = cosf(rad) * s, sn = sinf(rad) * s;
    D2D1_MATRIX_3X2_F m{};
    m._11 = cs;  m._12 = sn;
    m._21 = -sn; m._22 = cs;
    m._31 = tx;  m._32 = ty;
    return m;
}

static inline D2D1_COLOR_F d2d_mix_kit_muted(uint32_t kit_rgb, float br, float bg, float bb,
                                             float weight, float alpha = 1.0f) {
    float kr = static_cast<float>((kit_rgb >> 16) & 0xFFu) / 255.0f;
    float kg = static_cast<float>((kit_rgb >>  8) & 0xFFu) / 255.0f;
    float kb = static_cast<float>( kit_rgb        & 0xFFu) / 255.0f;
    // Clamp brightness so perimeter accents stay calm, matte & non-distracting
    float kl = 0.299f * kr + 0.587f * kg + 0.114f * kb;
    if (kl > 0.55f) {
        float sc = 0.55f / kl;
        kr *= sc; kg *= sc; kb *= sc;
    }
    return d2d_rgba(br * (1.0f - weight) + kr * weight,
                    bg * (1.0f - weight) + kg * weight,
                    bb * (1.0f - weight) + kb * weight, alpha);
}

#include "match_analytics_mod.h"

static void ir_release_d2d_resources();
static void ir_release_target_resources();
static void ir_reset_transient_ui_for_bench();
static bool ir_should_stop_on_mpp_close();
static void ir_sync_trigger_rect_headless(uint32_t rt_w, uint32_t rt_h);
static void ir_draw_d2d_overlay(IDWriteFactory* dw,
                                ID2D1RenderTarget* rt,
                                ID2D1SolidColorBrush* br,
                                uint32_t rt_w, uint32_t rt_h,
                                int64_t now_qpc, double qpc_freq);

struct HD2DRenderer {
    ID2D1Factory*              d2d_factory;
    IDWriteFactory*            dw_factory;
    ID2D1HwndRenderTarget*     rt;
    HWND                       bound_hwnd;
    uint32_t                   rt_w;
    uint32_t                   rt_h;
    uint32_t                   last_resize_gen;

    // Factory-level immutable resources (allocated ONCE, zero per-frame allocs!)
    ID2D1StrokeStyle*          stroke_round;
    ID2D1PathGeometry*         geom_pointer;   // Unit rim facing triangle [(-0.26,-0.94),(0,-1.30),(0.26,-0.94)]

    // Target-level cached GPU brushes & DirectWrite text formats
    ID2D1SolidColorBrush*      brush_solid;
    ID2D1RadialGradientBrush*  brush_shadow;
    ID2D1RadialGradientBrush*  brush_highlight;
    IDWriteTextFormat*         fmt_number;
    IDWriteTextFormat*         fmt_bench_num;
    IDWriteTextFormat*         fmt_name;
    IDWriteTextFormat*         fmt_crowd;
    IDWriteTextFormat*         fmt_toast;
    IDWriteTextFormat*         fmt_var_badge;
    IDWriteTextFormat*         fmt_var_title;
    IDWriteTextFormat*         fmt_var_reason;
    IDWriteTextFormat*         fmt_var_hint;

    // Cached DirectWrite TextLayouts per entity slot (zero per-frame glyph shaping!)
    IDWriteTextLayout*         lay_shirt[HD2D_MAX_PLAYERS];
    wchar_t                    lay_shirt_str[HD2D_MAX_PLAYERS][6];
    uint8_t                    lay_shirt_bench[HD2D_MAX_PLAYERS];
    IDWriteTextLayout*         lay_name[HD2D_MAX_PLAYERS];
    wchar_t                    lay_name_str[HD2D_MAX_PLAYERS][28];
    IDWriteTextLayout*         lay_crowd;
    wchar_t                    lay_crowd_str[64];

    // v0.4.1.8 GPU Sprite Caches (key-addressed 128-entry LRU pools -> ZERO mid-match or 2nd+ goal
    // evictions even after 10 substitutions + 5+ goals + both highlight states + bench + officials!)
    static constexpr int       HD2D_SPRITE_POOL = 128;
    ID2D1Bitmap*               bmp_shadow_sprite;
    ID2D1Bitmap*               tok_pool_bmp[HD2D_SPRITE_POOL];
    uint64_t                   tok_pool_key[HD2D_SPRITE_POOL];
    uint32_t                   tok_pool_lru[HD2D_SPRITE_POOL];
    int                        tok_pool_next;
    ID2D1Bitmap*               name_pool_bmp[HD2D_SPRITE_POOL];
    uint64_t                   name_pool_key[HD2D_SPRITE_POOL];
    uint32_t                   name_pool_lru[HD2D_SPRITE_POOL];
    int                        name_pool_next;
    uint32_t                   sprite_lru_clock;
    uint32_t                   sprite_pool_evictions;
    uint32_t                   tok_rebuilds;
    uint32_t                   name_rebuilds;
    uint32_t                   goal_over_rebuilds;
    uint32_t                   sprite_rt_allocs;
    int                        frame_tok_bakes;
    int                        frame_name_bakes;
    bool                       static_rebuilt_this_frame;
    ID2D1BitmapRenderTarget*   scratch_tok_brt;
    ID2D1Bitmap*               scratch_tok_bmp;
    ID2D1SolidColorBrush*      scratch_tok_br;
    ID2D1RadialGradientBrush*  scratch_tok_hi;
    ID2D1BitmapRenderTarget*   scratch_name_brt;
    ID2D1Bitmap*               scratch_name_bmp;
    ID2D1SolidColorBrush*      scratch_name_br;
    ID2D1Bitmap*               lay_crowd_bmp;
    uint64_t                   lay_crowd_key;
    float                      lay_crowd_w;
    float                      lay_crowd_h;
    ID2D1Bitmap*               wx_tile_bmp;
    ID2D1BitmapBrush*          wx_tile_brush;
    uint8_t                    wx_tile_mode;
    ID2D1Bitmap*               ptr_bead_bmp[8];
    uint32_t                   ptr_bead_key[8];
    int                        ptr_bead_next;
    ID2D1Bitmap*               goal_over_bmp[2];
    uint64_t                   goal_over_key[2];
    D2D1_RECT_F                goal_over_rc[2];

    // v59 Unified offscreen static cache (turf + surroundings + stadium + markings)
    ID2D1Bitmap*               static_bg_bmp;
    HD2DStaticCacheKey         static_key;
    bool                       static_key_valid;
    uint32_t                   static_cache_rebuilds;
    uint8_t*                   turf_scratch_buf;
    size_t                     turf_scratch_cap;

    // Dynamic FX state (zero heap allocations!)
    HD2DBallTrailNode          trail[HD2D_BALL_TRAIL_LEN];
    int                        trail_head;
    float                      trail_accum_s;
    float                      net_wave_l;
    float                      net_wave_r;
    float                      net_hit_t_l;    // [0.1..0.9] actual impact Y along left/top goal mouth
    float                      net_hit_t_r;    // [0.1..0.9] actual impact Y along right/bottom goal mouth
    bool                       net_was_in_l;
    bool                       net_was_in_r;
    float                      net_cd_l;
    float                      net_cd_r;
    uint32_t                   last_hl_gen;
    uint8_t                    prev_score_h;
    uint8_t                    prev_score_a;
    bool                       has_prev_score;
    float                      anim_time_s;
    float                      ball_spin_rad;
    HD2DScuffMark              scuffs[HD2D_MAX_SCUFFS];
    int                        scuff_next;
    double                     prev_pl_z[HD2D_MAX_PLAYERS];
    HD2DWeatherParticle        particles[HD2D_MAX_WEATHER_PART];
    bool                       particles_init;

    double                     ema_frame_ms;

    void release_target_resources() {
        g_ana_renderer.release_target_resources();
        ir_release_target_resources();
        for (int i = 0; i < HD2D_SPRITE_POOL; ++i) {
            if (tok_pool_bmp[i])  { tok_pool_bmp[i]->Release();  tok_pool_bmp[i]  = nullptr; }
            tok_pool_key[i] = 0u;
            tok_pool_lru[i] = 0u;
            if (name_pool_bmp[i]) { name_pool_bmp[i]->Release(); name_pool_bmp[i] = nullptr; }
            name_pool_key[i] = 0u;
            name_pool_lru[i] = 0u;
        }
        tok_pool_next         = 0;
        name_pool_next        = 0;
        sprite_lru_clock      = 0u;
        sprite_pool_evictions = 0u;
        if (lay_crowd_bmp)     { lay_crowd_bmp->Release();     lay_crowd_bmp     = nullptr; }
        lay_crowd_key = 0u;
        if (wx_tile_brush)     { wx_tile_brush->Release();     wx_tile_brush     = nullptr; }
        if (wx_tile_bmp)       { wx_tile_bmp->Release();       wx_tile_bmp       = nullptr; }
        wx_tile_mode = 0u;
        for (int i = 0; i < 8; ++i) {
            if (ptr_bead_bmp[i]) { ptr_bead_bmp[i]->Release(); ptr_bead_bmp[i] = nullptr; }
            ptr_bead_key[i] = 0u;
        }
        ptr_bead_next = 0;
        for (int i = 0; i < 2; ++i) {
            if (goal_over_bmp[i]) { goal_over_bmp[i]->Release(); goal_over_bmp[i] = nullptr; }
            goal_over_key[i] = 0u;
        }
        if (bmp_shadow_sprite) { bmp_shadow_sprite->Release(); bmp_shadow_sprite = nullptr; }
        if (scratch_tok_hi)    { scratch_tok_hi->Release();    scratch_tok_hi    = nullptr; }
        if (scratch_tok_br)    { scratch_tok_br->Release();    scratch_tok_br    = nullptr; }
        if (scratch_tok_bmp)   { scratch_tok_bmp->Release();   scratch_tok_bmp   = nullptr; }
        if (scratch_tok_brt)   { scratch_tok_brt->Release();   scratch_tok_brt   = nullptr; }
        if (scratch_name_br)   { scratch_name_br->Release();   scratch_name_br   = nullptr; }
        if (scratch_name_bmp)  { scratch_name_bmp->Release();  scratch_name_bmp  = nullptr; }
        if (scratch_name_brt)  { scratch_name_brt->Release();  scratch_name_brt  = nullptr; }
        if (static_bg_bmp)     { static_bg_bmp->Release();     static_bg_bmp     = nullptr; }
        if (brush_highlight)   { brush_highlight->Release();   brush_highlight   = nullptr; }
        if (brush_shadow)      { brush_shadow->Release();      brush_shadow      = nullptr; }
        if (brush_solid)       { brush_solid->Release();       brush_solid       = nullptr; }
        if (rt)                { rt->Release();                rt                = nullptr; }
        bound_hwnd = nullptr;
        rt_w = rt_h = 0;
        static_key_valid = false;
    }

    void release_text_layouts() {
        for (int i = 0; i < HD2D_MAX_PLAYERS; ++i) {
            if (lay_shirt[i]) { lay_shirt[i]->Release(); lay_shirt[i] = nullptr; }
            if (lay_name[i])  { lay_name[i]->Release();  lay_name[i] = nullptr; }
            lay_shirt_str[i][0] = L'\0';
            lay_shirt_bench[i]  = 0u;
            lay_name_str[i][0]  = L'\0';
        }
        if (lay_crowd) { lay_crowd->Release(); lay_crowd = nullptr; }
        lay_crowd_str[0] = L'\0';
    }

    void release_all() {
        g_ana_renderer.release_all();
        ir_release_d2d_resources();
        release_target_resources();
        release_text_layouts();
        if (turf_scratch_buf) {
            HeapFree(GetProcessHeap(), 0, turf_scratch_buf);
            turf_scratch_buf = nullptr;
            turf_scratch_cap = 0u;
        }
        if (geom_pointer)  { geom_pointer->Release();  geom_pointer = nullptr; }
        if (stroke_round)  { stroke_round->Release();  stroke_round = nullptr; }
        if (fmt_var_hint)  { fmt_var_hint->Release();  fmt_var_hint   = nullptr; }
        if (fmt_var_reason){ fmt_var_reason->Release();fmt_var_reason = nullptr; }
        if (fmt_var_title) { fmt_var_title->Release(); fmt_var_title = nullptr; }
        if (fmt_var_badge) { fmt_var_badge->Release(); fmt_var_badge = nullptr; }
        if (fmt_toast)     { fmt_toast->Release();     fmt_toast = nullptr; }
        if (fmt_crowd)     { fmt_crowd->Release();     fmt_crowd = nullptr; }
        if (fmt_name)      { fmt_name->Release();      fmt_name = nullptr; }
        if (fmt_bench_num) { fmt_bench_num->Release(); fmt_bench_num = nullptr; }
        if (fmt_number)    { fmt_number->Release();    fmt_number = nullptr; }
        if (dw_factory)    { dw_factory->Release();    dw_factory = nullptr; }
        if (d2d_factory)   { d2d_factory->Release();   d2d_factory = nullptr; }
    }

    bool init_factories() {
        if (d2d_factory && dw_factory) return true;
        if (!hd2d_resolve_d2d_dwrite()) return false;
        D2D1_FACTORY_OPTIONS opts{};
        opts.debugLevel = D2D1_DEBUG_LEVEL_NONE;
        HRESULT hr = g_hd2d_api.D2D1CreateFactory(
            D2D1_FACTORY_TYPE_SINGLE_THREADED, HD2D_IID_ID2D1Factory, &opts,
            reinterpret_cast<void**>(&d2d_factory));
        if (FAILED(hr) || !d2d_factory) return false;

        hr = g_hd2d_api.DWriteCreateFactory(
            DWRITE_FACTORY_TYPE_SHARED, HD2D_IID_IDWriteFactory,
            reinterpret_cast<IUnknown**>(&dw_factory));
        if (FAILED(hr) || !dw_factory) {
            release_all();
            return false;
        }

        // Pre-create round stroke style ONCE (crossbar/posts/curved nets — zero per-frame allocs!)
        {
            D2D1_STROKE_STYLE_PROPERTIES ssp{};
            ssp.startCap   = D2D1_CAP_STYLE_ROUND;
            ssp.endCap     = D2D1_CAP_STYLE_ROUND;
            ssp.dashCap    = D2D1_CAP_STYLE_ROUND;
            ssp.lineJoin   = D2D1_LINE_JOIN_ROUND;
            ssp.miterLimit = 4.0f;
            ssp.dashStyle  = D2D1_DASH_STYLE_SOLID;
            ssp.dashOffset = 0.0f;
            d2d_factory->CreateStrokeStyle(&ssp, nullptr, 0, &stroke_round);
        }

        // Pre-create sleek unit triangular facing pointer geometry ONCE (broadcast reference proportions!)
        {
            ID2D1PathGeometry* pg = nullptr;
            if (SUCCEEDED(d2d_factory->CreatePathGeometry(&pg)) && pg) {
                ID2D1GeometrySink* sink = nullptr;
                if (SUCCEEDED(pg->Open(&sink)) && sink) {
                    sink->BeginFigure(d2d_pt(-0.33f, -0.92f), D2D1_FIGURE_BEGIN_FILLED);
                    sink->AddLine(d2d_pt( 0.00f, -1.36f));
                    sink->AddLine(d2d_pt( 0.33f, -0.92f));
                    sink->EndFigure(D2D1_FIGURE_END_CLOSED);
                    sink->Close();
                    sink->Release();
                    geom_pointer = pg;
                } else {
                    pg->Release();
                }
            }
        }

        dw_factory->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_BOLD,
                                     DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                     10.8f, L"en-us", &fmt_number);
        if (fmt_number) {
            fmt_number->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
            fmt_number->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            fmt_number->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        }
        dw_factory->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_BOLD,
                                     DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                     8.2f, L"en-us", &fmt_bench_num);
        if (fmt_bench_num) {
            fmt_bench_num->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
            fmt_bench_num->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            fmt_bench_num->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        }
        dw_factory->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_SEMI_BOLD,
                                     DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                     10.5f, L"en-us", &fmt_name);
        if (fmt_name) {
            fmt_name->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
            fmt_name->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
            fmt_name->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        }
        dw_factory->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_SEMI_BOLD,
                                     DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                     9.5f, L"en-us", &fmt_crowd);
        if (fmt_crowd) {
            fmt_crowd->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
            fmt_crowd->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            fmt_crowd->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        }
        dw_factory->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_SEMI_BOLD,
                                     DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                     11.0f, L"en-us", &fmt_toast);
        if (fmt_toast) {
            fmt_toast->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
            fmt_toast->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            fmt_toast->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        }
        dw_factory->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_EXTRA_BOLD,
                                     DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                     16.0f, L"en-us", &fmt_var_badge);
        if (fmt_var_badge) {
            fmt_var_badge->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
            fmt_var_badge->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            fmt_var_badge->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        }
        dw_factory->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_BOLD,
                                     DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                     10.2f, L"en-us", &fmt_var_title);
        if (fmt_var_title) {
            fmt_var_title->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
            fmt_var_title->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            fmt_var_title->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        }
        dw_factory->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_BOLD,
                                     DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                     13.0f, L"en-us", &fmt_var_reason);
        if (fmt_var_reason) {
            fmt_var_reason->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
            fmt_var_reason->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            fmt_var_reason->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        }
        dw_factory->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_SEMI_BOLD,
                                     DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                     8.6f, L"en-us", &fmt_var_hint);
        if (fmt_var_hint) {
            fmt_var_hint->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
            fmt_var_hint->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            fmt_var_hint->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        }

        if (!particles_init) {
            for (int i = 0; i < HD2D_MAX_WEATHER_PART; ++i) {
                uint32_t h1 = hd2d_hash32(static_cast<uint32_t>(i * 7919 + 17));
                uint32_t h2 = hd2d_hash32(h1 ^ 0xA53C91E7u);
                particles[i].u      = static_cast<float>(h1 & 0xFFFFu) / 65535.0f;
                particles[i].v      = static_cast<float>((h1 >> 16) & 0xFFFFu) / 65535.0f;
                particles[i].speed  = 0.72f + (static_cast<float>(h2 & 0xFFu) / 255.0f) * 0.65f;
                particles[i].length = 8.5f  + (static_cast<float>((h2 >> 8) & 0xFFu) / 255.0f) * 9.0f;
                particles[i].phase  = static_cast<float>((h2 >> 16) & 0xFFFFu) / 65535.0f * 6.28318f;
            }
            particles_init = true;
        }
        if (net_hit_t_l < 0.08f || net_hit_t_l > 0.92f) net_hit_t_l = 0.5f;
        if (net_hit_t_r < 0.08f || net_hit_t_r > 0.92f) net_hit_t_r = 0.5f;
        return true;
    }

    bool ensure_render_target(HWND hwnd, uint32_t w, uint32_t h) {
        if (!hwnd || w < 64 || h < 64) return false;
        if (!init_factories()) return false;

        if (rt && bound_hwnd == hwnd) {
            uint32_t rgen = g_hd2d_resize_gen.load(std::memory_order_acquire);
            if (rgen != last_resize_gen || w != rt_w || h != rt_h) {
                D2D1_SIZE_U sz{ w, h };
                HRESULT hr = rt->Resize(&sz);
                if (FAILED(hr)) {
                    release_target_resources();
                } else {
                    rt_w = w;
                    rt_h = h;
                    last_resize_gen = rgen;
                    static_key_valid = false; // Force crisp offscreen cache rebuild on resize!
                    return true;
                }
            } else {
                return true;
            }
        }

        release_target_resources();

        D2D1_RENDER_TARGET_PROPERTIES rt_props{};
        rt_props.type                  = D2D1_RENDER_TARGET_TYPE_DEFAULT;
        rt_props.pixelFormat.format    = DXGI_FORMAT_B8G8R8A8_UNORM;
        rt_props.pixelFormat.alphaMode = D2D1_ALPHA_MODE_IGNORE;
        rt_props.dpiX                  = 96.0f;
        rt_props.dpiY                  = 96.0f;
        rt_props.usage                 = D2D1_RENDER_TARGET_USAGE_NONE;
        rt_props.minLevel              = D2D1_FEATURE_LEVEL_DEFAULT;

        D2D1_HWND_RENDER_TARGET_PROPERTIES hwnd_props{};
        hwnd_props.hwnd             = hwnd;
        hwnd_props.pixelSize.width  = w;
        hwnd_props.pixelSize.height = h;
        hwnd_props.presentOptions   = (g_hd2d_cfg.fps == 0)
            ? D2D1_PRESENT_OPTIONS_NONE
            : D2D1_PRESENT_OPTIONS_IMMEDIATELY;

        HRESULT hr = d2d_factory->CreateHwndRenderTarget(&rt_props, &hwnd_props, &rt);
        if (FAILED(hr) || !rt) return false;
        bound_hwnd = hwnd;
        rt_w = w;
        rt_h = h;
        last_resize_gen = g_hd2d_resize_gen.load(std::memory_order_acquire);

        rt->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        rt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);

        D2D1_COLOR_F white = d2d_rgba(1.f, 1.f, 1.f, 1.f);
        if (FAILED(rt->CreateSolidColorBrush(&white, nullptr, &brush_solid))) {
            release_target_resources();
            return false;
        }

        // Soft broadcast directional ground shadow brush
        {
            D2D1_GRADIENT_STOP stops[3] = {
                { 0.00f, d2d_rgba(0.02f, 0.04f, 0.02f, 0.46f) },
                { 0.56f, d2d_rgba(0.02f, 0.04f, 0.02f, 0.18f) },
                { 1.00f, d2d_rgba(0.02f, 0.04f, 0.02f, 0.00f) }
            };
            ID2D1GradientStopCollection* gsc = nullptr;
            if (SUCCEEDED(rt->CreateGradientStopCollection(stops, 3, D2D1_GAMMA_2_2, D2D1_EXTEND_MODE_CLAMP, &gsc)) && gsc) {
                D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES rp{ { 0.f, 0.f }, { 0.f, 0.f }, 1.f, 1.f };
                rt->CreateRadialGradientBrush(&rp, nullptr, gsc, &brush_shadow);
                gsc->Release();
            }
        }
        // Ultra-subtle matte depth gradient for tokens (NO plastic gloss glare!)
        {
            D2D1_GRADIENT_STOP stops[3] = {
                { 0.00f, d2d_rgba(1.0f, 1.0f, 1.0f, 0.11f) },
                { 0.55f, d2d_rgba(1.0f, 1.0f, 1.0f, 0.00f) },
                { 1.00f, d2d_rgba(0.0f, 0.0f, 0.0f, 0.12f) }
            };
            ID2D1GradientStopCollection* gsc = nullptr;
            if (SUCCEEDED(rt->CreateGradientStopCollection(stops, 3, D2D1_GAMMA_2_2, D2D1_EXTEND_MODE_CLAMP, &gsc)) && gsc) {
                D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES rp{ { 0.f, 0.f }, { -0.30f, -0.35f }, 1.f, 1.f };
                rt->CreateRadialGradientBrush(&rp, nullptr, gsc, &brush_highlight);
                gsc->Release();
            }
        }
        // v0.4.1.5: Pre-bake 48x48 soft radial shadow sprite ONCE so 39+ shadows batch in 1 GPU texture pass!
        {
            static constexpr uint32_t SW = 48u;
            uint8_t spx[SW * SW * 4u];
            float half = static_cast<float>(SW) * 0.5f;
            for (uint32_t y = 0; y < SW; ++y) {
                float dy = (static_cast<float>(y) + 0.5f - half) / half;
                for (uint32_t x = 0; x < SW; ++x) {
                    float dx = (static_cast<float>(x) + 0.5f - half) / half;
                    float dist = sqrtf(dx * dx + dy * dy);
                    float a = 0.0f;
                    if (dist < 0.56f) {
                        float t = dist / 0.56f;
                        a = 0.46f + (0.18f - 0.46f) * t;
                    } else if (dist < 1.0f) {
                        float t = (dist - 0.56f) / 0.44f;
                        a = 0.18f * (1.0f - t);
                    }
                    uint8_t au = hd2d_clamp_u8(static_cast<int>(a * 255.0f + 0.5f));
                    uint8_t r0 = hd2d_clamp_u8(static_cast<int>(0.02f * a * 255.0f + 0.5f));
                    uint8_t g0 = hd2d_clamp_u8(static_cast<int>(0.04f * a * 255.0f + 0.5f));
                    size_t idx = (static_cast<size_t>(y) * SW + x) * 4u;
                    spx[idx + 0] = r0;
                    spx[idx + 1] = g0;
                    spx[idx + 2] = r0;
                    spx[idx + 3] = au;
                }
            }
            D2D1_BITMAP_PROPERTIES bp{};
            bp.pixelFormat.format    = DXGI_FORMAT_B8G8R8A8_UNORM;
            bp.pixelFormat.alphaMode = D2D1_ALPHA_MODE_PREMULTIPLIED;
            bp.dpiX = 96.0f; bp.dpiY = 96.0f;
            D2D1_SIZE_U bsz{ SW, SW };
            rt->CreateBitmap(bsz, spx, SW * 4u, &bp, &bmp_shadow_sprite);
        }
        // v0.5.9-fix: Allocate persistent reusable scratch BRTs ONCE per RenderTarget ->
        // ZERO mid-match CreateCompatibleRenderTarget / brush / gradient allocations on subs or Goal #2+!
        {
            D2D1_PIXEL_FORMAT pf{ DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED };
            D2D1_SIZE_F tdip{ 32.0f, 32.0f };
            D2D1_SIZE_U tpx{ 64u, 64u };
            if (SUCCEEDED(rt->CreateCompatibleRenderTarget(&tdip, &tpx, &pf,
                                                           D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS_NONE, &scratch_tok_brt)) && scratch_tok_brt) {
                sprite_rt_allocs++;
                D2D1_COLOR_F white = d2d_rgba(1.f, 1.f, 1.f, 1.f);
                scratch_tok_brt->CreateSolidColorBrush(&white, nullptr, &scratch_tok_br);
                scratch_tok_brt->GetBitmap(&scratch_tok_bmp);
                D2D1_GRADIENT_STOP stops[3] = {
                    { 0.00f, d2d_rgba(1.0f, 1.0f, 1.0f, 0.11f) },
                    { 0.55f, d2d_rgba(1.0f, 1.0f, 1.0f, 0.00f) },
                    { 1.00f, d2d_rgba(0.0f, 0.0f, 0.0f, 0.12f) }
                };
                ID2D1GradientStopCollection* gsc = nullptr;
                if (SUCCEEDED(scratch_tok_brt->CreateGradientStopCollection(stops, 3, D2D1_GAMMA_2_2, D2D1_EXTEND_MODE_CLAMP, &gsc)) && gsc) {
                    D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES rp{ { 16.f, 16.f }, { -3.f, -3.f }, 10.f, 10.f };
                    scratch_tok_brt->CreateRadialGradientBrush(&rp, nullptr, gsc, &scratch_tok_hi);
                    gsc->Release();
                }
            }
            D2D1_SIZE_F ndip{ 118.0f, 18.0f };
            D2D1_SIZE_U npx{ 118u, 18u };
            if (SUCCEEDED(rt->CreateCompatibleRenderTarget(&ndip, &npx, &pf,
                                                           D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS_NONE, &scratch_name_brt)) && scratch_name_brt) {
                sprite_rt_allocs++;
                D2D1_COLOR_F white = d2d_rgba(1.f, 1.f, 1.f, 1.f);
                scratch_name_brt->CreateSolidColorBrush(&white, nullptr, &scratch_name_br);
                scratch_name_brt->GetBitmap(&scratch_name_bmp);
            }
        }
        return true;
    }

    // Build raw pixel grass + micro-grain + subtle wear + night floodlights into a temporary ID2D1Bitmap
    // v0.4.1.9: Bake smooth grass/wear/floodlight base at half resolution (4x fewer CPU scalar pixels!)
    // so any resize/rebuild takes <25ms instead of >120ms while vector pitch lines & stadium stay 1:1 native!
    ID2D1Bitmap* build_turf_base_bitmap(ID2D1RenderTarget* target, const HD2DPitchGeom& g,
                                        const HD2DStaticCacheKey& key,
                                        float pl, float pt, float pr, float pb) {
        if (!target || rt_w == 0 || rt_h == 0) return nullptr;
        uint32_t bw = (rt_w + 1u) / 2u;
        uint32_t bh = (rt_h + 1u) / 2u;
        if (bw < 64u) bw = 64u;
        if (bh < 64u) bh = 64u;
        if (bw > 1280u) bw = 1280u;
        if (bh > 800u)  bh = 800u;

        size_t bytes = static_cast<size_t>(bw) * static_cast<size_t>(bh) * 4u;
        if (bytes > turf_scratch_cap || !turf_scratch_buf) {
            if (turf_scratch_buf) {
                HeapFree(GetProcessHeap(), 0, turf_scratch_buf);
                turf_scratch_buf = nullptr;
                turf_scratch_cap = 0u;
            }
            turf_scratch_buf = static_cast<uint8_t*>(HeapAlloc(GetProcessHeap(), 0, bytes));
            if (!turf_scratch_buf) return nullptr;
            turf_scratch_cap = bytes;
        }
        uint8_t* pixels = turf_scratch_buf;

        // Reference-grade natural broadcast olive-emerald grass modulated by pitch quality (0=Elite..3=Rough)
        int r_a = 80, g_a = 114, b_a = 40;
        int r_b = 70, g_b = 103, b_b = 34;
        int r_s = 50, g_s = 74,  b_s = 28;

        if (key.pitch_quality == 1u) {
            r_a = 77; g_a = 111; b_a = 39;
            r_b = 67; g_b = 100; b_b = 33;
            r_s = 48; g_s = 71;  b_s = 27;
        } else if (key.pitch_quality == 2u) {
            // Lower-league / smaller club: slightly drier, warmer natural grass tone
            r_a = 85; g_a = 107; b_a = 42;
            r_b = 77; g_b = 99;  b_b = 37;
            r_s = 52; g_s = 68;  b_s = 30;
        } else if (key.pitch_quality >= 3u) {
            // Winter / weathered / heavy-use grass: deeper muted damp tone
            r_a = 68; g_a = 95;  b_a = 37;
            r_b = 60; g_b = 86;  b_b = 32;
            r_s = 42; g_s = 59;  b_s = 25;
        }

        if (key.wx_mode == HD2D_WX_SNOW_HEAVY) {
            r_a = 98; g_a = 124; b_a = 88;
            r_b = 86; g_b = 112; b_b = 78;
            r_s = 60; g_s = 82;  b_s = 58;
        } else if (key.wx_mode == HD2D_WX_SNOW_LIGHT) {
            r_a = 84; g_a = 116; b_a = 66;
            r_b = 74; g_b = 104; b_b = 58;
            r_s = 52; g_s = 76;  b_s = 44;
        } else if (key.wx_mode == HD2D_WX_RAIN_HEAVY) {
            r_a -= 16; g_a -= 17; b_a -= 6;
            r_b -= 15; g_b -= 16; b_b -= 5;
            r_s -= 11; g_s -= 13; b_s -= 4;
        } else if (key.wx_mode == HD2D_WX_RAIN_LIGHT || key.wx_mode == HD2D_WX_DAMP) {
            r_a -= 9; g_a -= 9; b_a -= 3;
            r_b -= 8; g_b -= 9; b_b -= 3;
            r_s -= 6; g_s -= 7; b_s -= 2;
        }

        // v60: Subtle calibrated regional grass tint & extended apron surface palette (100% baked!)
        HD2DStadiumVariantSpec vs = hd2d_get_stadium_variant_spec(key.variant_id);
        HD2DArchetypeSpec spec = hd2d_effective_archetype_from_variant(vs, key.rep_tier);
        if (key.wx_mode != HD2D_WX_SNOW_HEAVY && key.wx_mode != HD2D_WX_SNOW_LIGHT) {
            r_a += vs.turf_dr; g_a += vs.turf_dg; b_a += vs.turf_db;
            r_b += vs.turf_dr; g_b += vs.turf_dg; b_b += vs.turf_db;
            r_s += (vs.turf_dr / 2); g_s += (vs.turf_dg / 2); b_s += (vs.turf_db / 2);
        }

        // Apron material tint by stadium variant & archetype (grass / gravel-earth / concrete / tech / limestone / blue-slate)
        int ap_r = r_s, ap_g = g_s, ap_b = b_s;
        if (key.surroundings_mode >= 1) {
            if (vs.apron_override == 7u)       { ap_r = 78; ap_g = 73; ap_b = 64; } // warm limestone / travertine
            else if (vs.apron_override == 8u)  { ap_r = 44; ap_g = 52; ap_b = 62; } // cool blue-slate architectural apron
            else if (spec.apron_style == 1u)   { ap_r = 68; ap_g = 63; ap_b = 52; } // rural gravel / earth / laterite
            else if (spec.apron_style == 2u)   { ap_r = 56; ap_g = 60; ap_b = 63; } // slate concrete
            else if (spec.apron_style == 3u)   { ap_r = 35; ap_g = 52; ap_b = 31; } // elite dark tech turf
        }

        float sx_scale = static_cast<float>(bw) / static_cast<float>(rt_w);
        float sy_scale = static_cast<float>(bh) / static_cast<float>(rt_h);
        float bpl = pl * sx_scale, bpt = pt * sy_scale, bpr = pr * sx_scale, bpb = pb * sy_scale;
        float bpw = (bpr - bpl > 1.f) ? (bpr - bpl) : 1.f;
        float bph = (bpb - bpt > 1.f) ? (bpb - bpt) : 1.f;
        bool is_snow_turf = (key.wx_mode == HD2D_WX_SNOW_LIGHT || key.wx_mode == HD2D_WX_SNOW_HEAVY);
        float wear_scale  = (key.pitch_quality >= 3u) ? 1.85f
                          : (key.pitch_quality == 2u) ? 1.45f
                          : (key.pitch_quality == 1u) ? 1.00f : 0.60f;
        bool night_fl = (key.floodlights_on != 0u);
        uint8_t mow   = key.mow_pattern;

        auto feather_band = [](float coord, int bands) -> float {
            float sp = coord * static_cast<float>(bands);
            int idx  = static_cast<int>(floorf(sp));
            float fr = sp - static_cast<float>(idx);
            float cur = (idx & 1) ? 0.0f : 1.0f;
            float nxt = ((idx + 1) & 1) ? 0.0f : 1.0f;
            float prv = ((idx - 1) & 1) ? 0.0f : 1.0f;
            if (fr < 0.045f && idx > 0)         return prv + (cur - prv) * (0.5f + fr / 0.09f);
            if (fr > 0.955f && idx < bands - 1) return cur + (nxt - cur) * ((fr - 0.955f) / 0.09f);
            return cur;
        };

        for (uint32_t y = 0; y < bh; ++y) {
            float fy = static_cast<float>(y);
            uint8_t* row = pixels + static_cast<size_t>(y) * bw * 4u;
            for (uint32_t x = 0; x < bw; ++x) {
                float fx = static_cast<float>(x);
                float pad_x = (fx < bpl) ? (bpl - fx) : ((fx > bpr) ? (fx - bpr) : 0.f);
                float pad_y = (fy < bpt) ? (bpt - fy) : ((fy > bpb) ? (fy - bpb) : 0.f);
                float d_out = (pad_x > pad_y) ? pad_x : pad_y;

                int r = r_s, gr = g_s, b = b_s;
                if (d_out >= 2.5f) {
        // Inner grass runoff (12px) blends smoothly into variant apron material
        float grass_w = ((spec.apron_style == 0u || spec.apron_style >= 4u) && vs.apron_override != 7u && vs.apron_override != 8u) ? 999.0f : 11.0f;
                    if (d_out < grass_w) {
                        float t_ap = (d_out > 32.0f) ? 1.0f : ((d_out - 2.5f) / 29.5f);
                        float edge_dark = 1.0f - t_ap * 0.22f;
                        r  = static_cast<int>(r_s * edge_dark);
                        gr = static_cast<int>(g_s * edge_dark);
                        b  = static_cast<int>(b_s * edge_dark);
                    } else {
                        float t_tr = (d_out - grass_w) / 5.0f;
                        if (t_tr > 1.0f) t_tr = 1.0f;
                        float edge_dark = 1.0f - ((d_out > 44.0f) ? 0.16f : ((d_out - grass_w) / 33.0f) * 0.16f);
                        int tr = static_cast<int>(ap_r * edge_dark);
                        int tg = static_cast<int>(ap_g * edge_dark);
                        int tb = static_cast<int>(ap_b * edge_dark);
                        r  = r_s + static_cast<int>((tr - r_s) * t_tr);
                        gr = g_s + static_cast<int>((tg - g_s) * t_tr);
                        b  = b_s + static_cast<int>((tb - b_s) * t_tr);
                    }
                } else {
                    float t_major = g.is_vertical ? ((fy - bpt) / bph) : ((fx - bpl) / bpw);
                    float t_minor = g.is_vertical ? ((fx - bpl) / bpw) : ((fy - bpt) / bph);
                    if (t_major < 0.f) t_major = 0.f;
                    if (t_major > 0.999f) t_major = 0.999f;
                    if (t_minor < 0.f) t_minor = 0.f;
                    if (t_minor > 0.999f) t_minor = 0.999f;

                    // 5 realistic deterministic mowing patterns (None / Vertical / Checkered / Horizontal / Diagonal)
                    float blend_s = 0.5f;
                    if (mow == HD2D_MOW_NONE) {
                        uint32_t nh = hd2d_hash32(((x >> 4) * 2654435761u) ^ ((y >> 4) * 2246822519u) ^ key.stadium_seed);
                        blend_s = 0.35f + 0.30f * (static_cast<float>(nh & 0xFFu) / 255.0f);
                    } else if (mow == HD2D_MOW_VERTICAL) {
                        blend_s = feather_band(t_major, 18);
                    } else if (mow == HD2D_MOW_CHECKERED) {
                        float bm = feather_band(t_major, 16);
                        float bn = feather_band(t_minor, 10);
                        blend_s = bm * bn + (1.0f - bm) * (1.0f - bn);
                    } else if (mow == HD2D_MOW_HORIZONTAL) {
                        blend_s = feather_band(t_minor, 12);
                    } else { // HD2D_MOW_DIAGONAL (calm low-contrast diagonal cut)
                        float diag = t_major * 0.72f + t_minor * 0.48f;
                        float bd = feather_band(diag - floorf(diag), 14);
                        blend_s = 0.15f + 0.70f * bd;
                    }

                    int ir = r_b + static_cast<int>((r_a - r_b) * blend_s);
                    int ig = g_b + static_cast<int>((g_a - g_b) * blend_s);
                    int ib = b_b + static_cast<int>((b_a - b_b) * blend_s);

                    if (mow == HD2D_MOW_VERTICAL) {
                        int cross = static_cast<int>(floorf(t_minor * 10.0f));
                        if (cross & 1) { ir -= 2; ig -= 3; ib -= 2; }
                    }

                    // Natural wear in goalmouths, penalty spots, center circle & lower-league/winter traffic zones
                    if (!is_snow_turf && d_out <= 0.5f) {
                        float dm = fabsf(t_minor - 0.5f);
                        float dl = (t_major < 0.5f) ? t_major : (1.0f - t_major);
                        uint32_t wh = hd2d_hash32(((x >> 2) * 1597334677u) ^ ((y >> 2) * 3812015801u) ^ key.stadium_seed);
                        float patch = 0.68f + 0.54f * (static_cast<float>(wh & 0xFFu) / 255.0f);

                        // Goalmouth goalkeeper wear
                        float gm_l = (key.pitch_quality >= 2u) ? 0.105f : 0.084f;
                        float gm_m = (key.pitch_quality >= 2u) ? 0.165f : 0.138f;
                        if (dl < gm_l && dm < gm_m) {
                            float w_wear = (1.0f - dl / gm_l) * (1.0f - dm / gm_m) * wear_scale * patch;
                            if (w_wear > 1.35f) w_wear = 1.35f;
                            if (key.pitch_quality >= 3u) {
                                // Damp earthy-muddy winter goalmouth (calm, never neon)
                                ir += static_cast<int>(w_wear * 16.0f);
                                ig -= static_cast<int>(w_wear * 8.0f);
                                ib -= static_cast<int>(w_wear * 6.0f);
                            } else {
                                ir += static_cast<int>(w_wear * 22.0f);
                                ig += static_cast<int>(w_wear * 5.0f);
                                ib -= static_cast<int>(w_wear * 6.0f);
                            }
                        }
                        // Penalty spot subtle wear
                        float dp = fabsf(dl - 0.100f);
                        if (dp < 0.025f && dm < 0.034f) {
                            float pw = (1.0f - dp / 0.025f) * (1.0f - dm / 0.034f) * wear_scale;
                            ir += static_cast<int>(pw * 15.0f);
                            ig += static_cast<int>(pw * 2.0f);
                            ib -= static_cast<int>(pw * 5.0f);
                        }
                        // Center circle & midfield axis wear (stronger on working/lower-league/winter pitches)
                        float cm = fabsf(t_major - 0.5f);
                        float cc_m = (key.pitch_quality >= 2u) ? 0.14f : 0.06f;
                        float cc_n = (key.pitch_quality >= 2u) ? 0.18f : 0.08f;
                        if (cm < cc_m && dm < cc_n) {
                            float cw = (1.0f - cm / cc_m) * (1.0f - dm / cc_n) * wear_scale * patch;
                            if (cw > 1.1f) cw = 1.1f;
                            ir += static_cast<int>(cw * 11.0f);
                            ig -= static_cast<int>(cw * (key.pitch_quality >= 3u ? 5.0f : 1.0f));
                            ib -= static_cast<int>(cw * 4.0f);
                        }
                        // Wing touchline wear corridors on lower-league / winter pitches (quality >= 2)
                        if (key.pitch_quality >= 2u) {
                            float dw = (t_minor < 0.5f) ? t_minor : (1.0f - t_minor);
                            if (dw < 0.085f && dl > 0.12f) {
                                float ww = (1.0f - dw / 0.085f) * (0.45f * wear_scale) * patch;
                                ir += static_cast<int>(ww * 12.0f);
                                ig -= static_cast<int>(ww * 2.0f);
                                ib -= static_cast<int>(ww * 4.0f);
                            }
                        }
                    }

                    if (d_out <= 0.5f) {
                        r = ir; gr = ig; b = ib;
                    } else {
                        float bl = 1.0f - (d_out - 0.5f) / 2.0f;
                        r  = r_s + static_cast<int>((ir - r_s) * bl);
                        gr = g_s + static_cast<int>((ig - g_s) * bl);
                        b  = b_s + static_cast<int>((ib - b_s) * bl);
                    }
                }

                // Low-contrast organic 2-octave turf micro-grain (living grass, zero sand-noise!)
                uint32_t h1 = hd2d_hash32((x * 374761393u) ^ (y * 668265263u));
                uint32_t h2 = hd2d_hash32(((x >> 1) * 2654435761u) ^ ((y >> 1) * 2246822519u));
                int gn = (static_cast<int>(h1 & 0x05u) - 2) + (static_cast<int>(h2 & 0x03u) - 1);
                r  += (gn * 2) / 3;
                gr += gn;
                b  += (gn * 2) / 3;

                // Clean evening/night corner floodlight lift (NEVER darkens center of pitch!)
                float fl_r = 0.0f, fl_g = 0.0f, fl_b = 0.0f;
                if (night_fl && d_out < 40.0f) {
                    float f_rad = ((bpw > bph) ? bpw : bph) * 0.48f;
                    float inv_r2 = 1.0f / (f_rad * f_rad + 1.0f);
                    float d0 = (fx - bpl) * (fx - bpl) + (fy - bpt) * (fy - bpt);
                    float d1 = (fx - bpr) * (fx - bpr) + (fy - bpt) * (fy - bpt);
                    float d2 = (fx - bpl) * (fx - bpl) + (fy - bpb) * (fy - bpb);
                    float d3 = (fx - bpr) * (fx - bpr) + (fy - bpb) * (fy - bpb);
                    float md = d0;
                    if (d1 < md) md = d1;
                    if (d2 < md) md = d2;
                    if (d3 < md) md = d3;
                    float t_fl = 1.0f - md * inv_r2;
                    if (t_fl > 0.0f) {
                        float amp = t_fl * t_fl * 12.0f;
                        fl_r = amp * 1.05f;
                        fl_g = amp * 1.02f;
                        fl_b = amp * 0.92f;
                    }
                }

                row[x * 4u + 0u] = hd2d_clamp_u8(b  + static_cast<int>(fl_b));
                row[x * 4u + 1u] = hd2d_clamp_u8(gr + static_cast<int>(fl_g));
                row[x * 4u + 2u] = hd2d_clamp_u8(r  + static_cast<int>(fl_r));
                row[x * 4u + 3u] = 255u;
            }
        }

        D2D1_BITMAP_PROPERTIES bp{};
        bp.pixelFormat.format    = DXGI_FORMAT_B8G8R8A8_UNORM;
        bp.pixelFormat.alphaMode = D2D1_ALPHA_MODE_IGNORE;
        bp.dpiX = 96.0f;
        bp.dpiY = 96.0f;
        D2D1_SIZE_U bsz{ bw, bh };
        ID2D1Bitmap* out_bmp = nullptr;
        target->CreateBitmap(bsz, pixels, bw * 4u, &bp, &out_bmp);
        return out_bmp;
    }

    // Bake world-locked 50-variation regional & reputation stadium surround, vivid clustered Home/Away fans, club banners & aligned dugouts!
    void draw_static_surroundings_to_target(ID2D1RenderTarget* t, ID2D1SolidColorBrush* br,
                                            const HD2DPitchGeom& g, const HD2DStaticCacheKey& key,
                                            float pl, float pt, float pr, float pb) {
        if (key.surroundings_mode <= 0) return;

        float fw = static_cast<float>(rt_w);
        float fh = static_cast<float>(rt_h);
        HD2DStadiumVariantSpec vs = hd2d_get_stadium_variant_spec(key.variant_id);
        HD2DArchetypeSpec spec = hd2d_effective_archetype_from_variant(vs, key.rep_tier);
        HD2DIconicStadiumSpec iconic = hd2d_get_iconic_by_id(key.iconic_id);
        if (iconic.iconic_id != HD2D_ICONIC_NONE) {
            if (iconic.track_mode == 2u) spec.apron_style = 5u;
            else if (iconic.track_mode == 1u) spec.apron_style = 4u;
            else if (spec.apron_style == 4u || spec.apron_style == 5u) spec.apron_style = 3u;
        }
        HD2DSurroundLayout L = hd2d_compute_surround_layout(
            fw, fh, pl, pt, pr, pb, g.scale, g.is_vertical != 0u, key.bench_side, key.archetype_id);

        // ---------------------------------------------------------------------
        // 1) Athletics Running Track Oval (Red or Blue — Archetypes 4, 8, 9, 14, 18)
        // ---------------------------------------------------------------------
        if (spec.apron_style == 4u || spec.apron_style == 5u) {
            bool is_blue = (spec.apron_style == 5u) ||
                           (key.archetype_id == 14u && ((key.stadium_seed & 1u) != 0u));
            D2D1_COLOR_F trk_fill = is_blue ? d2d_rgba(0.16f, 0.28f, 0.43f, 0.94f)
                                            : d2d_rgba(0.45f, 0.21f, 0.17f, 0.94f);
            D2D1_COLOR_F trk_lane = d2d_rgba(0.92f, 0.94f, 0.94f, 0.34f);
            D2D1_COLOR_F trk_curb = d2d_rgba(0.76f, 0.78f, 0.78f, 0.55f);
            float t_rad = 30.0f;
            float tw = 15.0f;
            D2D1_ROUNDED_RECT oval_mid{
                d2d_rc(L.bl - tw * 0.5f, L.bt - tw * 0.5f, L.br_x + tw * 0.5f, L.bb + tw * 0.5f),
                t_rad, t_rad
            };
            br->SetColor(&trk_fill);
            t->DrawRoundedRectangle(&oval_mid, br, tw, nullptr);
            br->SetColor(&trk_lane);
            for (int ln = -1; ln <= 1; ++ln) {
                float d = static_cast<float>(ln) * 3.8f;
                D2D1_ROUNDED_RECT lr{
                    d2d_rc(oval_mid.rect.left - d, oval_mid.rect.top - d,
                           oval_mid.rect.right + d, oval_mid.rect.bottom + d),
                    t_rad + d * 0.5f, t_rad + d * 0.5f
                };
                t->DrawRoundedRectangle(&lr, br, 0.7f, nullptr);
            }
            br->SetColor(&trk_curb);
            D2D1_ROUNDED_RECT inner_c{ d2d_rc(L.bl, L.bt, L.br_x, L.bb), t_rad - 6.0f, t_rad - 6.0f };
            t->DrawRoundedRectangle(&inner_c, br, 1.1f, nullptr);
        }

        // ---------------------------------------------------------------------
        // 2) Mode 2: 50-Variation Regional Stadium Bowl / Stands + Clustered Fans + Away Sector + Banners
        // ---------------------------------------------------------------------
        if (key.surroundings_mode >= 2) {
            // Regional architectural concrete / masonry palette (subtle broadcast realism, 100% static!)
            D2D1_COLOR_F conc_dark = d2d_rgba(0.13f, 0.15f, 0.16f, 1.0f);
            D2D1_COLOR_F conc_mid  = d2d_rgba(0.19f, 0.21f, 0.22f, 1.0f);
            D2D1_COLOR_F wall_rim  = d2d_rgba(0.36f, 0.39f, 0.41f, 0.92f);
            D2D1_COLOR_F step_line = d2d_rgba(0.08f, 0.09f, 0.10f, 0.88f);
            D2D1_COLOR_F riser_hi  = d2d_rgba(0.34f, 0.36f, 0.39f, 0.46f);
            D2D1_COLOR_F fan_shd   = d2d_rgba(0.03f, 0.04f, 0.05f, 0.46f);
            D2D1_COLOR_F accent_trim = wall_rim;

            if (vs.detail_bits & HD2D_DET_SANDSTONE) {
                // Mediterranean / MENA / Balkan warm limestone & travertine concrete
                conc_dark   = d2d_rgba(0.17f, 0.15f, 0.13f, 1.0f);
                conc_mid    = d2d_rgba(0.24f, 0.22f, 0.18f, 1.0f);
                wall_rim    = d2d_rgba(0.49f, 0.45f, 0.37f, 0.94f);
                riser_hi    = d2d_rgba(0.45f, 0.41f, 0.34f, 0.48f);
                accent_trim = d2d_rgba(0.56f, 0.48f, 0.36f, 0.90f);
            } else if (vs.detail_bits & HD2D_DET_BRICK_TRIM) {
                // Galicia / Austro-Carpathian terracotta-brick & British dark red-brick heritage walls
                conc_dark   = d2d_rgba(0.15f, 0.13f, 0.13f, 1.0f);
                conc_mid    = d2d_rgba(0.22f, 0.19f, 0.18f, 1.0f);
                wall_rim    = d2d_rgba(0.47f, 0.34f, 0.30f, 0.94f);
                riser_hi    = d2d_rgba(0.42f, 0.35f, 0.32f, 0.46f);
                accent_trim = d2d_rgba(0.52f, 0.32f, 0.25f, 0.92f);
            } else if (vs.detail_bits & HD2D_DET_SILVER_CANOPY) {
                // Modern West Europe / East Asia / Bundesliga silver-steel & architectural glass canopy
                conc_dark   = d2d_rgba(0.12f, 0.14f, 0.17f, 1.0f);
                conc_mid    = d2d_rgba(0.18f, 0.21f, 0.25f, 1.0f);
                wall_rim    = d2d_rgba(0.44f, 0.48f, 0.54f, 0.94f);
                riser_hi    = d2d_rgba(0.42f, 0.47f, 0.53f, 0.50f);
                accent_trim = d2d_rgba(0.62f, 0.68f, 0.74f, 0.88f);
            }

            // Balkan / South America safety moat ring right outside barrier wall
            if (vs.detail_bits & HD2D_DET_MOAT_BARRIER) {
                D2D1_COLOR_F moat_col = d2d_rgba(0.07f, 0.08f, 0.09f, 0.90f);
                D2D1_COLOR_F moat_rim = d2d_rgba(0.44f, 0.42f, 0.38f, 0.78f);
                D2D1_RECT_F m_rc = d2d_rc(L.sl + 2.0f, L.st + 2.0f, L.sr - 2.0f, L.sb - 2.0f);
                br->SetColor(&moat_col);
                t->DrawRectangle(&m_rc, br, 4.2f, nullptr);
                br->SetColor(&moat_rim);
                t->DrawRectangle(&m_rc, br, 1.0f, nullptr);
            }

            bool is_closed_bowl = (spec.shape == 6u || spec.shape == 7u);
            bool is_two_tier    = (spec.shape == 7u || key.archetype_id == 17u);
            bool is_chamfered   = (spec.shape == 5u);

            // Determine Away Fan Sector placement (unmistakable dedicated corner/wing block!)
            // Side IDs: 0=top, 1=bottom, 2=left, 3=right
            int away_side = -1;
            if (spec.stands_mask & 0x08u)      away_side = 3; // Right end upper wing (classic European away corner)
            else if (spec.stands_mask & 0x01u) away_side = 0; // Rightmost wing of top main stand
            else if (spec.stands_mask & 0x02u) away_side = 1;

            float base_fill = 0.24f + 0.070f * static_cast<float>(key.crowd_fill_bucket); // 0.24..0.94
            if (base_fill > 0.94f) base_fill = 0.94f;

            // Helper: draw vivid clustered matte circular spectators with Home/Away club colors & segregation!
            auto draw_crowd_span = [&](bool horizontal, float fixed_coord, float a0, float a1,
                                       int side_id, int row_idx, float skip_l, float skip_r, bool is_away_end) {
                if (a1 - a0 < 16.0f) return;
                if (horizontal && (fixed_coord < 2.5f || fixed_coord > fh - 2.5f)) return;
                if (!horizontal && (fixed_coord < 2.5f || fixed_coord > fw - 2.5f)) return;

                float seat_sp = 5.4f;
                int n_seats = static_cast<int>((a1 - a0) / seat_sp);
                if (n_seats > 320) n_seats = 320;
                float span = a1 - a0;

                for (int si = 0; si < n_seats; ++si) {
                    float pos = a0 + (static_cast<float>(si) + 0.5f) * seat_sp;
                    if (pos >= skip_l && pos <= skip_r) continue;
                    // Concrete stairway gangways every 16 seats
                    if ((si % 16) == 8) continue;

                    float t_along = (pos - a0) / span; // [0..1]
                    bool in_away = false;
                    bool in_seg_buffer = false;
                    if (is_away_end) {
                        if (side_id == 3) {
                            // Dedicated Away section in upper 30% of right stand, separated by steward buffer!
                            if (t_along < 0.30f) in_away = true;
                            else if (t_along < 0.34f) in_seg_buffer = true;
                        } else {
                            // Wing Away section on far-right 22% of straight stand
                            if (t_along > 0.77f) in_away = true;
                            else if (t_along > 0.74f) in_seg_buffer = true;
                        }
                    }
                    if (in_seg_buffer) continue;

                    // Natural broadcast clustering: denser near midfield/goal-center & fan blocks, thinning at outer edges
                    float dist_c = fabsf(t_along - 0.5f) * 2.0f; // 0 at center, 1 at edge
                    float cluster_boost = in_away ? 1.18f : (1.16f - 0.32f * dist_c);
                    // Lower front rows fill slightly fuller than farthest back rows
                    float row_decay = 1.0f - static_cast<float>(row_idx) * 0.028f;
                    if (row_decay < 0.65f) row_decay = 0.65f;
                    float eff_prob = base_fill * cluster_boost * row_decay;
                    if (eff_prob > 0.96f) eff_prob = 0.96f;

                    uint32_t h = hd2d_hash32(key.stadium_seed ^
                                             (static_cast<uint32_t>(side_id) * 0x9E3779B1u) ^
                                             (static_cast<uint32_t>(row_idx) * 0x85EBCA77u) ^
                                             (static_cast<uint32_t>(si)      * 0xC2B2AE3Du));
                    float u01 = static_cast<float>(h & 0xFFFFu) / 65535.0f;
                    if (u01 > eff_prob) continue;

                    uint32_t tone = (h >> 16) % 100u;
                    D2D1_COLOR_F sc_col;
                    if (in_away) {
                        if (tone < 56u) {
                            sc_col = d2d_mix_kit_muted(key.away_pri_rgb, 0.20f, 0.22f, 0.25f, 0.64f, 0.92f);
                        } else if (tone < 74u) {
                            sc_col = d2d_mix_kit_muted(key.away_sec_rgb, 0.24f, 0.26f, 0.28f, 0.48f, 0.90f);
                        } else {
                            float v = 0.17f + static_cast<float>(tone - 74u) * 0.008f;
                            sc_col = d2d_rgba(v, v + 0.01f, v + 0.02f, 0.86f);
                        }
                    } else {
                        if (tone < 46u) {
                            sc_col = d2d_mix_kit_muted(key.home_pri_rgb, 0.20f, 0.22f, 0.25f, 0.58f, 0.92f);
                        } else if (tone < 66u) {
                            sc_col = d2d_mix_kit_muted(key.home_sec_rgb, 0.24f, 0.26f, 0.28f, 0.44f, 0.88f);
                        } else {
                            float v = 0.17f + static_cast<float>(tone - 66u) * 0.007f;
                            sc_col = d2d_rgba(v, v + 0.01f, v + 0.02f, 0.85f);
                        }
                    }

                    float jx = (static_cast<float>((h >> 22) & 3u) - 1.5f) * 0.30f;
                    float jy = (static_cast<float>((h >> 24) & 3u) - 1.5f) * 0.30f;
                    float sx = horizontal ? (pos + jx) : (fixed_coord + jx);
                    float sy = horizontal ? (fixed_coord + jy) : (pos + jy);
                    float fr = 2.00f;
                    D2D1_ELLIPSE sh = d2d_el(sx + 0.45f, sy + 0.55f, fr + 0.2f, fr + 0.2f);
                    br->SetColor(&fan_shd);
                    t->FillEllipse(&sh, br);
                    D2D1_ELLIPSE hd = d2d_el(sx, sy, fr, fr);
                    br->SetColor(&sc_col);
                    t->FillEllipse(&hd, br);
                }
            };

            // Helper: static front-parapet club banners (Home colors + Away colors in front of Away sector!)
            auto draw_stand_banners = [&](bool horizontal, float wall_pos, float a0, float a1,
                                          int side_id, float skip_l, float skip_r, bool is_away_end) {
                if (spec.has_banners == 0u || a1 - a0 < 40.0f) return;
                if (horizontal && (wall_pos < 2.0f || wall_pos > fh - 2.0f)) return;
                if (!horizontal && (wall_pos < 2.0f || wall_pos > fw - 2.0f)) return;

                float thick = 3.8f;
                float span  = a1 - a0;
                float b_len = (spec.has_banners >= 3u) ? 42.0f : 48.0f;
                float b_gap = (spec.has_banners >= 3u) ? 7.0f  : 14.0f;
                int cnt = static_cast<int>(span / (b_len + b_gap));
                if (cnt < 1) return;
                if (cnt > 22) cnt = 22;
                float step = span / static_cast<float>(cnt);

                D2D1_COLOR_F b_edge = d2d_rgba(0.06f, 0.08f, 0.09f, 0.86f);
                for (int i = 0; i < cnt; ++i) {
                    float p0 = a0 + static_cast<float>(i) * step + b_gap * 0.5f;
                    float p1 = a0 + static_cast<float>(i + 1) * step - b_gap * 0.5f;
                    if (p1 - p0 < 16.0f) continue;
                    float pm = (p0 + p1) * 0.5f;
                    if (pm >= skip_l - 8.0f && pm <= skip_r + 8.0f) continue;

                    uint32_t bh = hd2d_hash32(key.stadium_seed ^ (static_cast<uint32_t>(side_id) * 4099u) ^ static_cast<uint32_t>(i * 131u));
                    if (spec.has_banners == 1u && ((bh & 3u) != 0u)) continue; // modest: occasional club flags
                    if (spec.has_banners == 2u && ((bh & 3u) == 3u)) continue; // full: ~75% coverage

                    float t_along = (pm - a0) / span;
                    bool away_b = is_away_end && ((side_id == 3 && t_along < 0.30f) || (side_id != 3 && t_along > 0.77f));
                    uint32_t pri = away_b ? key.away_pri_rgb : key.home_pri_rgb;
                    uint32_t sec = away_b ? key.away_sec_rgb : key.home_sec_rgb;

                    D2D1_COLOR_F c_main = d2d_mix_kit_muted(pri, 0.16f, 0.18f, 0.20f, 0.64f, 0.94f);
                    D2D1_COLOR_F c_strp = d2d_mix_kit_muted(sec, 0.20f, 0.22f, 0.24f, 0.56f, 0.92f);

                    D2D1_RECT_F rc = horizontal ? d2d_rc(p0, wall_pos - thick * 0.5f, p1, wall_pos + thick * 0.5f)
                                                : d2d_rc(wall_pos - thick * 0.5f, p0, wall_pos + thick * 0.5f, p1);
                    br->SetColor(&c_main);
                    t->FillRectangle(&rc, br);

                    // Clean central stripe / split bar for authentic cloth banner texture (zero noisy text!)
                    br->SetColor(&c_strp);
                    if (horizontal) {
                        D2D1_RECT_F st_r = ((bh & 4u) != 0u)
                            ? d2d_rc(p0 + 4.0f, wall_pos - 0.7f, p1 - 4.0f, wall_pos + 0.7f)
                            : d2d_rc(pm - 4.0f, wall_pos - thick * 0.5f, pm + 4.0f, wall_pos + thick * 0.5f);
                        t->FillRectangle(&st_r, br);
                    } else {
                        D2D1_RECT_F st_r = ((bh & 4u) != 0u)
                            ? d2d_rc(wall_pos - 0.7f, p0 + 4.0f, wall_pos + 0.7f, p1 - 4.0f)
                            : d2d_rc(wall_pos - thick * 0.5f, pm - 4.0f, wall_pos + thick * 0.5f, pm + 4.0f);
                        t->FillRectangle(&st_r, br);
                    }
                    br->SetColor(&b_edge);
                    t->DrawRectangle(&rc, br, 0.75f, nullptr);
                }
            };

            if (is_closed_bowl) {
                // ---- CLOSED / 2-TIER ROUNDED BOWL (Large 20k-45k & Top Arenas >=45k) ----
                float corner_r = (spec.tier4 >= 3u) ? 30.0f : 26.0f;
                br->SetColor(&conc_dark);
                if (L.st > 0.0f) { D2D1_RECT_F r = d2d_rc(0.f, 0.f, fw, L.st); t->FillRectangle(&r, br); }
                if (L.sb < fh)   { D2D1_RECT_F r = d2d_rc(0.f, L.sb, fw, fh);  t->FillRectangle(&r, br); }
                if (L.sl > 0.0f) { D2D1_RECT_F r = d2d_rc(0.f, L.st > 0.f ? L.st : 0.f, L.sl, L.sb < fh ? L.sb : fh); t->FillRectangle(&r, br); }
                if (L.sr < fw)   { D2D1_RECT_F r = d2d_rc(L.sr, L.st > 0.f ? L.st : 0.f, fw, L.sb < fh ? L.sb : fh); t->FillRectangle(&r, br); }

                D2D1_ROUNDED_RECT bowl_inner{ d2d_rc(L.sl, L.st, L.sr, L.sb), corner_r, corner_r };
                br->SetColor(&conc_mid);
                t->DrawRoundedRectangle(&bowl_inner, br, 7.5f, nullptr);
                br->SetColor(&wall_rim);
                t->DrawRoundedRectangle(&bowl_inner, br, 1.8f, nullptr);

                float max_margin = L.sl;
                if (fw - L.sr > max_margin) max_margin = fw - L.sr;
                if (L.st > max_margin) max_margin = L.st;
                if (fh - L.sb > max_margin) max_margin = fh - L.sb;
                float tier_step = 7.4f;
                int need_tiers = static_cast<int>(ceilf((max_margin + 12.0f) / tier_step));
                int cap_tiers  = is_two_tier ? 18 : 12;
                int max_tiers  = (need_tiers < cap_tiers) ? need_tiers : cap_tiers;
                if (max_tiers < 3) max_tiers = 3;

                for (int row = 0; row < max_tiers; ++row) {
                    float off = 6.0f + static_cast<float>(row) * tier_step;
                    D2D1_ROUNDED_RECT trc{
                        d2d_rc(L.sl - off, L.st - off, L.sr + off, L.sb + off),
                        corner_r + off * 0.72f, corner_r + off * 0.72f
                    };
                    float shade = (row <= 4) ? (0.17f + row * 0.008f) : (0.19f - (row - 4) * 0.008f);
                    if (shade < 0.10f) shade = 0.10f;
                    D2D1_COLOR_F tier_bg = d2d_rgba(shade, shade + 0.015f, shade + 0.022f, 0.95f);
                    br->SetColor(&tier_bg);
                    t->DrawRoundedRectangle(&trc, br, tier_step - 1.0f, nullptr);
                    br->SetColor(&step_line);
                    t->DrawRoundedRectangle(&trc, br, 1.0f, nullptr);
                    if (is_two_tier && row == 5) {
                        D2D1_COLOR_F div_col = d2d_rgba(0.42f, 0.45f, 0.48f, 0.85f);
                        br->SetColor(&div_col);
                        t->DrawRoundedRectangle(&trc, br, 2.8f, nullptr);
                    } else {
                        br->SetColor(&riser_hi);
                        D2D1_ROUNDED_RECT hi_rc{
                            d2d_rc(L.sl - off + 1.4f, L.st - off + 1.4f, L.sr + off - 1.4f, L.sb + off - 1.4f),
                            corner_r + off * 0.72f, corner_r + off * 0.72f
                        };
                        t->DrawRoundedRectangle(&hi_rc, br, 0.65f, nullptr);
                    }
                }

                float c_inset = corner_r * 0.62f;
                for (int row = 0; row < max_tiers; ++row) {
                    if (is_two_tier && row == 5) continue; // concrete concourse fascia row!
                    float off = 6.0f + static_cast<float>(row) * tier_step;
                    if (L.st - off > 2.5f)
                        draw_crowd_span(true,  L.st - off, L.sl + c_inset, L.sr - c_inset, 0, row, L.cx - 14.0f, L.cx + 14.0f, away_side == 0);
                    if (L.sb + off < fh - 2.5f)
                        draw_crowd_span(true,  L.sb + off, L.sl + c_inset, L.sr - c_inset, 1, row, L.cx - 14.0f, L.cx + 14.0f, away_side == 1);
                    if (L.sl - off > 2.5f)
                        draw_crowd_span(false, L.sl - off, L.st + c_inset, L.sb - c_inset, 2, row, -1.0f, -1.0f, away_side == 2);
                    if (L.sr + off < fw - 2.5f)
                        draw_crowd_span(false, L.sr + off, L.st + c_inset, L.sb - c_inset, 3, row, -1.0f, -1.0f, away_side == 3);
                }

                // Monumental outer roof canopy overhang shadow + optional silver canopy rim / structural trusses!
                if (spec.roof_shadow >= 2u) {
                    float canopy_off = 6.0f + static_cast<float>(is_two_tier ? 7 : 5) * tier_step;
                    D2D1_COLOR_F roof_shd = d2d_rgba(0.03f, 0.04f, 0.05f, (spec.roof_shadow >= 3u) ? 0.34f : 0.22f);
                    br->SetColor(&roof_shd);
                    D2D1_ROUNDED_RECT r_can{
                        d2d_rc(L.sl - canopy_off - 32.0f, L.st - canopy_off - 32.0f,
                               L.sr + canopy_off + 32.0f, L.sb + canopy_off + 32.0f),
                        corner_r + canopy_off * 0.72f, corner_r + canopy_off * 0.72f
                    };
                    t->DrawRoundedRectangle(&r_can, br, 64.0f, nullptr);
                    if (vs.detail_bits & (HD2D_DET_SILVER_CANOPY | HD2D_DET_ROOF_TRUSS)) {
                        D2D1_COLOR_F can_lip = (vs.detail_bits & HD2D_DET_SILVER_CANOPY)
                            ? d2d_rgba(0.72f, 0.78f, 0.84f, 0.46f)
                            : d2d_rgba(0.48f, 0.50f, 0.52f, 0.36f);
                        D2D1_ROUNDED_RECT r_lip{
                            d2d_rc(L.sl - canopy_off, L.st - canopy_off, L.sr + canopy_off, L.sb + canopy_off),
                            corner_r + canopy_off * 0.72f, corner_r + canopy_off * 0.72f
                        };
                        br->SetColor(&can_lip);
                        t->DrawRoundedRectangle(&r_lip, br, 1.8f, nullptr);
                    }
                }

                // Central midfield tunnels
                br->SetColor(&conc_dark);
                if (L.st > 2.0f) { D2D1_RECT_F tw = d2d_rc(L.cx - 12.0f, 0.0f, L.cx + 12.0f, L.st + 2.0f); t->FillRectangle(&tw, br); }
                if (L.sb < fh - 2.0f) { D2D1_RECT_F bw = d2d_rc(L.cx - 12.0f, L.sb - 2.0f, L.cx + 12.0f, fh); t->FillRectangle(&bw, br); }

                // Front parapet banners along all 4 stands
                draw_stand_banners(true,  L.st + 0.5f, L.sl + c_inset, L.sr - c_inset, 0, L.cx - 14.0f, L.cx + 14.0f, away_side == 0);
                draw_stand_banners(true,  L.sb - 0.5f, L.sl + c_inset, L.sr - c_inset, 1, L.cx - 14.0f, L.cx + 14.0f, away_side == 1);
                draw_stand_banners(false, L.sl + 0.5f, L.st + c_inset, L.sb - c_inset, 2, -1.0f, -1.0f, away_side == 2);
                draw_stand_banners(false, L.sr - 0.5f, L.st + c_inset, L.sb - c_inset, 3, -1.0f, -1.0f, away_side == 3);
            } else {
                // ---- DISCRETE STANDS (Small 1/2/3-Stand Open Grounds, Mid 4-Stand English Square, Chamfered Arenas) ----
                float tier_step = 7.4f;
                int stand_rows = (spec.tier4 == 0u) ? 4 : ((spec.tier4 == 1u) ? 7 : (is_two_tier ? 14 : 10));
                float stand_depth = static_cast<float>(stand_rows) * tier_step + 8.0f;

                // For Mid/Large 4-stand stadiums, darken outer concourse corners cleanly FIRST (so Tier 1 open-end cypress/spruce render on top!)
                if (spec.tier4 >= 1u) {
                    D2D1_COLOR_F outer_pad = d2d_rgba(0.11f, 0.13f, 0.14f, 0.94f);
                    br->SetColor(&outer_pad);
                    if (L.st > 0.0f) { D2D1_RECT_F r = d2d_rc(0.f, 0.f, fw, L.st); t->FillRectangle(&r, br); }
                    if (L.sb < fh)   { D2D1_RECT_F r = d2d_rc(0.f, L.sb, fw, fh);  t->FillRectangle(&r, br); }
                    if (L.sl > 0.0f) { D2D1_RECT_F r = d2d_rc(0.f, L.st > 0.f ? L.st : 0.f, L.sl, L.sb < fh ? L.sb : fh); t->FillRectangle(&r, br); }
                    if (L.sr < fw)   { D2D1_RECT_F r = d2d_rc(L.sr, L.st > 0.f ? L.st : 0.f, fw, L.sb < fh ? L.sb : fh); t->FillRectangle(&r, br); }
                }

                // Regional flora along open edges (Small <5k & open horseshoe/corner ends on Tier 1!)
                //   HD2D_DET_CONIFER_TREES  -> Carpathian spruce / Alpine pine / Boreal conifer clusters (Galicia, DACH, Nordic!)
                //   HD2D_DET_CYPRESS_ROWS   -> Slender Mediterranean dark-olive cypress rows
                //   HD2D_DET_DECIDUOUS_PARK -> Woodland / birch parkland canopies
                if (spec.tier4 == 0u || (spec.tier4 == 1u && (vs.detail_bits & (HD2D_DET_CONIFER_TREES | HD2D_DET_CYPRESS_ROWS)))) {
                    bool is_conifer = (vs.detail_bits & HD2D_DET_CONIFER_TREES) != 0u;
                    bool is_cypress = (!is_conifer) && ((vs.detail_bits & HD2D_DET_CYPRESS_ROWS) != 0u);
                    D2D1_COLOR_F tree_shd  = d2d_rgba(0.03f, 0.06f, 0.03f, 0.44f);
                    D2D1_COLOR_F hedge_dark = is_conifer ? d2d_rgba(0.06f, 0.14f, 0.09f, 0.86f)
                                            : is_cypress ? d2d_rgba(0.10f, 0.15f, 0.08f, 0.84f)
                                                         : d2d_rgba(0.10f, 0.17f, 0.09f, 0.78f);
                    D2D1_COLOR_F hedge_mid  = is_conifer ? d2d_rgba(0.09f, 0.21f, 0.13f, 0.82f)
                                            : is_cypress ? d2d_rgba(0.16f, 0.22f, 0.11f, 0.78f)
                                                         : d2d_rgba(0.14f, 0.23f, 0.12f, 0.72f);
                    D2D1_COLOR_F hedge_tip  = is_conifer ? d2d_rgba(0.15f, 0.29f, 0.18f, 0.76f)
                                            : is_cypress ? d2d_rgba(0.22f, 0.29f, 0.15f, 0.72f)
                                                         : d2d_rgba(0.20f, 0.30f, 0.16f, 0.60f);

                    auto draw_one_tree = [&](float tx, float ty, float rad) {
                        D2D1_ELLIPSE es = d2d_el(tx + 2.2f, ty + 2.5f, rad, rad * 0.92f);
                        br->SetColor(&tree_shd);
                        t->FillEllipse(&es, br);
                        if (is_conifer) {
                            // Layered Carpathian/Alpine spruce crown (star-like evergreen rings from top-down!)
                            D2D1_ELLIPSE e1 = d2d_el(tx, ty, rad * 0.95f, rad * 0.95f);
                            br->SetColor(&hedge_dark); t->FillEllipse(&e1, br);
                            D2D1_ELLIPSE e2 = d2d_el(tx - rad * 0.08f, ty - rad * 0.08f, rad * 0.64f, rad * 0.64f);
                            br->SetColor(&hedge_mid);  t->FillEllipse(&e2, br);
                            D2D1_ELLIPSE e3 = d2d_el(tx - rad * 0.12f, ty - rad * 0.12f, rad * 0.30f, rad * 0.30f);
                            br->SetColor(&hedge_tip);  t->FillEllipse(&e3, br);
                        } else if (is_cypress) {
                            // Compact tall Mediterranean cypress oval crown
                            D2D1_ELLIPSE e1 = d2d_el(tx, ty, rad * 0.62f, rad * 0.62f);
                            br->SetColor(&hedge_dark); t->FillEllipse(&e1, br);
                            D2D1_ELLIPSE e2 = d2d_el(tx - rad * 0.10f, ty - rad * 0.10f, rad * 0.38f, rad * 0.38f);
                            br->SetColor(&hedge_mid);  t->FillEllipse(&e2, br);
                        } else {
                            D2D1_ELLIPSE e1 = d2d_el(tx, ty, rad, rad * 0.92f);
                            br->SetColor(&hedge_dark); t->FillEllipse(&e1, br);
                            D2D1_ELLIPSE e2 = d2d_el(tx - rad * 0.18f, ty - rad * 0.18f, rad * 0.62f, rad * 0.58f);
                            br->SetColor(&hedge_mid);  t->FillEllipse(&e2, br);
                        }
                    };

                    auto draw_tree_border = [&](bool horiz, float coord, float a0, float a1, uint32_t salt) {
                        if (a1 - a0 < 20.0f) return;
                        float step_t = is_cypress ? 20.0f : (is_conifer ? 24.0f : 30.0f);
                        int cnt = static_cast<int>((a1 - a0) / step_t);
                        for (int i = 0; i <= cnt; ++i) {
                            uint32_t th = hd2d_hash32(key.stadium_seed ^ salt ^ static_cast<uint32_t>(i * 7919u));
                            if (!is_cypress && (th & 7u) == 0u) continue;
                            float j_along = is_cypress ? 0.0f : (static_cast<float>((th & 15u)) - 7.5f);
                            float j_cross = is_cypress ? 0.0f : (static_cast<float>(((th >> 4) & 15u)) - 7.5f);
                            float pos = a0 + static_cast<float>(i) * step_t + j_along;
                            float rad = (is_conifer ? 8.5f : 9.0f) + static_cast<float>((th >> 8) & 9u);
                            float tx = horiz ? pos : (coord + j_cross);
                            float ty = horiz ? (coord + j_cross) : pos;
                            draw_one_tree(tx, ty, rad);
                        }
                    };
                    if (!(spec.stands_mask & 0x04u) && L.sl > 14.0f) draw_tree_border(false, L.sl - 26.0f, 20.0f, fh - 20.0f, 0x11u);
                    if (!(spec.stands_mask & 0x08u) && fw - L.sr > 14.0f) draw_tree_border(false, L.sr + 26.0f, 20.0f, fh - 20.0f, 0x22u);
                    if (!(spec.stands_mask & 0x02u) && fh - L.sb > 14.0f) draw_tree_border(true, L.sb + 22.0f, 24.0f, fw - 24.0f, 0x33u);
                    // On Tier 1 Galicia / DACH / Nordic 4-stand grounds with open corners, place authentic conifer groves in corners!
                    if (spec.tier4 == 1u && is_conifer && spec.shape == 4u) {
                        float corners[4][2] = {
                            { L.sl - 26.0f, L.st - 22.0f }, { L.sr + 26.0f, L.st - 22.0f },
                            { L.sl - 26.0f, L.sb + 22.0f }, { L.sr + 26.0f, L.sb + 22.0f },
                        };
                        for (int ci = 0; ci < 4; ++ci) {
                            float cx0 = corners[ci][0], cy0 = corners[ci][1];
                            if (cx0 > 8.0f && cx0 < fw - 8.0f && cy0 > 8.0f && cy0 < fh - 8.0f) {
                                draw_one_tree(cx0, cy0, 11.5f);
                                draw_one_tree(cx0 + ((ci & 1) ? 14.0f : -14.0f), cy0 + ((ci >= 2) ? 8.0f : -8.0f), 9.0f);
                            }
                        }
                    }
                }

                // Helper to draw one discrete rectangular straight stand
                auto draw_straight_stand = [&](int side_id) {
                    bool horiz = (side_id == 0 || side_id == 1);
                    bool small_short = (spec.tier4 == 0u);
                    float inset_len = small_short ? ((horiz ? (L.sr - L.sl) : (L.sb - L.st)) * 0.16f)
                                                  : (is_chamfered ? 8.0f : 14.0f);
                    float a0 = (horiz ? L.sl : L.st) + inset_len;
                    float a1 = (horiz ? L.sr : L.sb) - inset_len;
                    if (a1 - a0 < 48.0f) return;

                    float front = (side_id == 0) ? L.st : ((side_id == 1) ? L.sb : ((side_id == 2) ? L.sl : L.sr));
                    float dir   = (side_id == 0 || side_id == 2) ? -1.0f : +1.0f;
                    float back  = front + dir * stand_depth;
                    if (horiz) {
                        if (side_id == 0 && front < 3.0f) return;
                        if (side_id == 1 && front > fh - 3.0f) return;
                        if (side_id == 0 && back < 0.0f) back = 0.0f;
                        if (side_id == 1 && back > fh)   back = fh;
                    } else {
                        if (side_id == 2 && front < 3.0f) return;
                        if (side_id == 3 && front > fw - 3.0f) return;
                        if (side_id == 2 && back < 0.0f) back = 0.0f;
                        if (side_id == 3 && back > fw)   back = fw;
                    }

                    D2D1_RECT_F s_rc = horiz
                        ? d2d_rc(a0, (front < back) ? front : back, a1, (front > back) ? front : back)
                        : d2d_rc((front < back) ? front : back, a0, (front > back) ? front : back, a1);
                    br->SetColor(&conc_mid);
                    t->FillRectangle(&s_rc, br);

                    // Draw individual concrete step tiers + vivid clustered fans!
                    int actual_rows = static_cast<int>(fabsf(back - front) / tier_step);
                    if (actual_rows > stand_rows) actual_rows = stand_rows;
                    float skip_l = horiz ? (L.cx - 12.0f) : -1.0f;
                    float skip_r = horiz ? (L.cx + 12.0f) : -1.0f;

                    for (int row = 0; row < actual_rows; ++row) {
                        float rc_pos = front + dir * (4.5f + static_cast<float>(row) * tier_step);
                        float shade = (row <= 4) ? (0.18f + row * 0.008f) : (0.20f - (row - 4) * 0.008f);
                        if (shade < 0.11f) shade = 0.11f;
                        D2D1_COLOR_F rbg = d2d_rgba(shade, shade + 0.015f, shade + 0.022f, 0.96f);
                        br->SetColor(&rbg);
                        D2D1_RECT_F row_rc = horiz
                            ? d2d_rc(a0 + 2.0f, rc_pos - tier_step * 0.45f, a1 - 2.0f, rc_pos + tier_step * 0.45f)
                            : d2d_rc(rc_pos - tier_step * 0.45f, a0 + 2.0f, rc_pos + tier_step * 0.45f, a1 - 2.0f);
                        t->FillRectangle(&row_rc, br);
                        br->SetColor(&step_line);
                        if (horiz) t->DrawLine(d2d_pt(a0 + 2.0f, rc_pos + dir * tier_step * 0.45f), d2d_pt(a1 - 2.0f, rc_pos + dir * tier_step * 0.45f), br, 0.9f, nullptr);
                        else       t->DrawLine(d2d_pt(rc_pos + dir * tier_step * 0.45f, a0 + 2.0f), d2d_pt(rc_pos + dir * tier_step * 0.45f, a1 - 2.0f), br, 0.9f, nullptr);

                        if (is_two_tier && row == 5) {
                            D2D1_COLOR_F div_col = d2d_rgba(0.42f, 0.45f, 0.48f, 0.85f);
                            br->SetColor(&div_col);
                            t->FillRectangle(&row_rc, br);
                            continue;
                        }
                        draw_crowd_span(horiz, rc_pos, a0 + 6.0f, a1 - 6.0f, side_id, row, skip_l, skip_r, away_side == side_id);
                    }

                    // Stand roof overhang shadow + structural roof trusses / timber eaves (v60!)
                    if (spec.roof_shadow >= 1u) {
                        float sh_f = (spec.roof_shadow >= 3u) ? 0.55f : ((spec.roof_shadow == 2u) ? 0.42f : 0.30f);
                        float mid_b = front + dir * fabsf(back - front) * (1.0f - sh_f);
                        D2D1_RECT_F rf_rc = horiz
                            ? d2d_rc(a0, (mid_b < back) ? mid_b : back, a1, (mid_b > back) ? mid_b : back)
                            : d2d_rc((mid_b < back) ? mid_b : back, a0, (mid_b > back) ? mid_b : back, a1);
                        D2D1_COLOR_F r_shd = d2d_rgba(0.03f, 0.04f, 0.05f, 0.16f + spec.roof_shadow * 0.06f);
                        br->SetColor(&r_shd);
                        t->FillRectangle(&rf_rc, br);
                        if (vs.detail_bits & (HD2D_DET_ROOF_TRUSS | HD2D_DET_SILVER_CANOPY)) {
                            D2D1_COLOR_F truss_c = (vs.detail_bits & HD2D_DET_SILVER_CANOPY)
                                ? d2d_rgba(0.68f, 0.74f, 0.80f, 0.34f)
                                : ((vs.detail_bits & HD2D_DET_BRICK_TRIM)
                                    ? d2d_rgba(0.46f, 0.36f, 0.28f, 0.38f)
                                    : d2d_rgba(0.52f, 0.56f, 0.60f, 0.30f));
                            br->SetColor(&truss_c);
                            float truss_sp = 42.0f;
                            for (float tp = a0 + 24.0f; tp < a1 - 18.0f; tp += truss_sp) {
                                if (horiz) t->DrawLine(d2d_pt(tp, mid_b), d2d_pt(tp, back), br, 1.15f, nullptr);
                                else       t->DrawLine(d2d_pt(mid_b, tp), d2d_pt(back, tp), br, 1.15f, nullptr);
                            }
                            // Crisp front eave edge along roof overhang
                            if (horiz) t->DrawLine(d2d_pt(a0, mid_b), d2d_pt(a1, mid_b), br, 1.25f, nullptr);
                            else       t->DrawLine(d2d_pt(mid_b, a0), d2d_pt(mid_b, a1), br, 1.25f, nullptr);
                        }
                    }

                    // Architectural regional perimeter border + front parapet wall (brick / limestone / silver trim)
                    br->SetColor(&accent_trim);
                    t->DrawRectangle(&s_rc, br, 1.6f, nullptr);
                    if (horiz) {
                        D2D1_RECT_F tun = d2d_rc(L.cx - 10.0f, s_rc.top, L.cx + 10.0f, s_rc.bottom);
                        br->SetColor(&conc_dark);
                        t->FillRectangle(&tun, br);
                    }
                    draw_stand_banners(horiz, front + dir * 1.0f, a0 + 6.0f, a1 - 6.0f, side_id, skip_l, skip_r, away_side == side_id);
                };

                if (spec.stands_mask & 0x01u) draw_straight_stand(0);
                if (spec.stands_mask & 0x02u) draw_straight_stand(1);
                if (spec.stands_mask & 0x04u) draw_straight_stand(2);
                if (spec.stands_mask & 0x08u) draw_straight_stand(3);

                // Chamfered corner infill blocks (Archetypes 10, 12, 17)
                if (is_chamfered) {
                    float cw = 34.0f;
                    D2D1_RECT_F c_blks[4] = {
                        d2d_rc(L.sl - cw, L.st - cw, L.sl + 4.0f, L.st + 4.0f),
                        d2d_rc(L.sr - 4.0f, L.st - cw, L.sr + cw, L.st + 4.0f),
                        d2d_rc(L.sl - cw, L.sb - 4.0f, L.sl + 4.0f, L.sb + cw),
                        d2d_rc(L.sr - 4.0f, L.sb - 4.0f, L.sr + cw, L.sb + cw),
                    };
                    for (int ci = 0; ci < 4; ++ci) {
                        br->SetColor(&conc_mid);
                        t->FillRectangle(&c_blks[ci], br);
                        br->SetColor(&wall_rim);
                        t->DrawRectangle(&c_blks[ci], br, 1.2f, nullptr);
                        // Diagonal tier hint line across chamfered corner
                        float x0 = (ci & 1) ? c_blks[ci].left : c_blks[ci].right;
                        float y0 = (ci >= 2) ? c_blks[ci].top : c_blks[ci].bottom;
                        float x1 = (ci & 1) ? c_blks[ci].right : c_blks[ci].left;
                        float y1 = (ci >= 2) ? c_blks[ci].bottom : c_blks[ci].top;
                        t->DrawLine(d2d_pt(x0, y1), d2d_pt(x1, y0), br, 1.3f, nullptr);
                    }
                }

                // Classic floodlight corner pylon pads in open stadium corners (English square & small/mid grounds!)
                if (spec.corner_pylons != 0u) {
                    float py_pts[4][2] = {
                        { L.sl - 14.0f, L.st - 14.0f }, { L.sr + 14.0f, L.st - 14.0f },
                        { L.sl - 14.0f, L.sb + 14.0f }, { L.sr + 14.0f, L.sb + 14.0f },
                    };
                    D2D1_COLOR_F pad_c  = d2d_rgba(0.24f, 0.27f, 0.29f, 0.92f);
                    D2D1_COLOR_F mast_c = d2d_rgba(0.62f, 0.66f, 0.68f, 0.90f);
                    for (int pi = 0; pi < 4; ++pi) {
                        float px = py_pts[pi][0], py = py_pts[pi][1];
                        if (px < 4.0f || px > fw - 4.0f || py < 4.0f || py > fh - 4.0f) continue;
                        D2D1_RECT_F pad = d2d_rc(px - 6.0f, py - 6.0f, px + 6.0f, py + 6.0f);
                        br->SetColor(&pad_c);  t->FillRectangle(&pad, br);
                        br->SetColor(&wall_rim); t->DrawRectangle(&pad, br, 1.0f, nullptr);
                        D2D1_ELLIPSE top_m = d2d_el(px, py, 2.8f, 2.8f);
                        br->SetColor(&mast_c); t->FillEllipse(&top_m, br);
                    }
                }
            }
        }

        // ---------------------------------------------------------------------
        // 3) Mode 1 & 2: Perimeter Barrier (Metal Rail / Concrete Wall / Matte Boards)
        //    Cleanly broken around dugouts + idle medic stations!
        // ---------------------------------------------------------------------
        float dug_clear_l = L.dug_l0 - 26.0f;
        float dug_clear_r = L.dug_r1 + 26.0f;
        float b_in = 12.0f;

        if (spec.barrier_style == 0u) {
            // Simple metallic post-and-rail perimeter fence (Small <5k grounds)
            D2D1_COLOR_F rail_shd  = d2d_rgba(0.03f, 0.05f, 0.03f, 0.38f);
            D2D1_COLOR_F rail_col  = d2d_rgba(0.68f, 0.72f, 0.73f, 0.86f);
            D2D1_COLOR_F post_col  = d2d_rgba(0.84f, 0.87f, 0.86f, 0.92f);
            auto draw_rail = [&](bool horiz, float pos, float a0, float a1) {
                if (a1 - a0 < 16.0f) return;
                br->SetColor(&rail_shd);
                if (horiz) t->DrawLine(d2d_pt(a0, pos + 1.5f), d2d_pt(a1, pos + 1.5f), br, 2.0f, nullptr);
                else       t->DrawLine(d2d_pt(pos + 1.5f, a0), d2d_pt(pos + 1.5f, a1), br, 2.0f, nullptr);
                br->SetColor(&rail_col);
                if (horiz) t->DrawLine(d2d_pt(a0, pos), d2d_pt(a1, pos), br, 1.35f, nullptr);
                else       t->DrawLine(d2d_pt(pos, a0), d2d_pt(pos, a1), br, 1.35f, nullptr);
                br->SetColor(&post_col);
                for (float p = a0; p <= a1; p += 28.0f) {
                    D2D1_ELLIPSE pe = horiz ? d2d_el(p, pos, 1.3f, 1.3f) : d2d_el(pos, p, 1.3f, 1.3f);
                    t->FillEllipse(&pe, br);
                }
            };
            bool b_top = (!L.is_vertical && L.bench_at_min);
            bool b_bot = (!L.is_vertical && !L.bench_at_min);
            if (L.bt >= 5.0f) {
                if (b_top) { draw_rail(true, L.bt, L.bl + 6.0f, dug_clear_l); draw_rail(true, L.bt, dug_clear_r, L.br_x - 6.0f); }
                else       { draw_rail(true, L.bt, L.bl + 6.0f, L.br_x - 6.0f); }
            }
            if (L.bb <= fh - 5.0f) {
                if (b_bot) { draw_rail(true, L.bb, L.bl + 6.0f, dug_clear_l); draw_rail(true, L.bb, dug_clear_r, L.br_x - 6.0f); }
                else       { draw_rail(true, L.bb, L.bl + 6.0f, L.br_x - 6.0f); }
            }
            if (L.bl >= 5.0f)      draw_rail(false, L.bl, L.bt + 6.0f, L.bb - 6.0f);
            if (L.br_x <= fw - 5.0f) draw_rail(false, L.br_x, L.bt + 6.0f, L.bb - 6.0f);
        } else {
            // Concrete wall (1) or Matte / Premium Broadcast Boards (2, 3)
            float board_t = (spec.barrier_style == 1u) ? 3.6f : 5.0f;
            D2D1_COLOR_F board_shd  = d2d_rgba(0.03f, 0.05f, 0.03f, 0.38f);
            D2D1_COLOR_F board_edge = d2d_rgba(0.08f, 0.10f, 0.11f, 0.90f);
            D2D1_COLOR_F board_hi   = d2d_rgba(0.85f, 0.90f, 0.92f, 0.14f);
            D2D1_COLOR_F panel_pal[4] = {
                (spec.barrier_style == 1u) ? d2d_rgba(0.32f, 0.34f, 0.35f, 0.94f) : d2d_rgba(0.18f, 0.21f, 0.24f, 0.96f),
                (spec.barrier_style == 1u) ? d2d_rgba(0.28f, 0.30f, 0.31f, 0.94f) : d2d_mix_kit_muted(key.home_pri_rgb, 0.20f, 0.16f, 0.18f, 0.42f, 0.96f),
                (spec.barrier_style == 1u) ? d2d_rgba(0.30f, 0.32f, 0.34f, 0.94f) : d2d_rgba(0.14f, 0.20f, 0.27f, 0.96f),
                (spec.barrier_style == 1u) ? d2d_rgba(0.26f, 0.28f, 0.30f, 0.94f) : d2d_rgba(0.13f, 0.24f, 0.18f, 0.96f),
            };

            auto draw_board_run = [&](bool horizontal, float fixed_pos, float a0, float a1,
                                      float shd_dir, uint32_t seed_salt) {
                if (a1 - a0 < 22.0f) return;
                float span = a1 - a0;
                int segs = static_cast<int>(floorf(span / 74.0f + 0.5f));
                if (segs < 2) segs = 2;
                if (segs > 14) segs = 14;
                float seg_len = span / static_cast<float>(segs);

                br->SetColor(&board_shd);
                if (horizontal) {
                    D2D1_RECT_F sr = d2d_rc(a0, fixed_pos + shd_dir * 2.0f, a1, fixed_pos + board_t + shd_dir * 2.0f);
                    t->FillRectangle(&sr, br);
                } else {
                    D2D1_RECT_F sr = d2d_rc(fixed_pos + shd_dir * 2.0f, a0, fixed_pos + board_t + shd_dir * 2.0f, a1);
                    t->FillRectangle(&sr, br);
                }

                for (int i = 0; i < segs; ++i) {
                    float p0 = floorf(a0 + static_cast<float>(i) * seg_len) + 0.5f;
                    float p1 = floorf(a0 + static_cast<float>(i + 1) * seg_len) - 0.5f;
                    if (p1 <= p0 + 2.0f) continue;
                    uint32_t ci = (static_cast<uint32_t>(i) + seed_salt) & 3u;
                    D2D1_RECT_F prc = horizontal ? d2d_rc(p0, fixed_pos, p1, fixed_pos + board_t)
                                                 : d2d_rc(fixed_pos, p0, fixed_pos + board_t, p1);
                    br->SetColor(&panel_pal[ci]);
                    t->FillRectangle(&prc, br);
                    br->SetColor(&board_edge);
                    t->DrawRectangle(&prc, br, 0.85f, nullptr);
                    br->SetColor(&board_hi);
                    if (horizontal) t->DrawLine(d2d_pt(p0 + 1.0f, fixed_pos + 1.0f), d2d_pt(p1 - 1.0f, fixed_pos + 1.0f), br, 0.8f, nullptr);
                    else            t->DrawLine(d2d_pt(fixed_pos + 1.0f, p0 + 1.0f), d2d_pt(fixed_pos + 1.0f, p1 - 1.0f), br, 0.8f, nullptr);
                }
            };

            bool b_top = (!L.is_vertical && L.bench_at_min);
            bool b_bot = (!L.is_vertical && !L.bench_at_min);
            bool b_lft = (L.is_vertical && L.bench_at_min);
            bool b_rgt = (L.is_vertical && !L.bench_at_min);

            if (L.bt >= 5.0f) {
                if (b_top) { draw_board_run(true, L.bt, L.bl + b_in, dug_clear_l, +1.0f, 0u); draw_board_run(true, L.bt, dug_clear_r, L.br_x - b_in, +1.0f, 1u); }
                else       { draw_board_run(true, L.bt, L.bl + b_in, L.cx - 14.0f, +1.0f, 0u); draw_board_run(true, L.bt, L.cx + 14.0f, L.br_x - b_in, +1.0f, 1u); }
            }
            if (L.bb <= fh - 5.0f) {
                if (b_bot) { draw_board_run(true, L.bb - board_t, L.bl + b_in, dug_clear_l, -1.0f, 2u); draw_board_run(true, L.bb - board_t, dug_clear_r, L.br_x - b_in, -1.0f, 3u); }
                else       { draw_board_run(true, L.bb - board_t, L.bl + b_in, L.cx - 14.0f, -1.0f, 2u); draw_board_run(true, L.bb - board_t, L.cx + 14.0f, L.br_x - b_in, -1.0f, 3u); }
            }
            if (L.bl >= 5.0f) {
                if (b_lft) { draw_board_run(false, L.bl, L.bt + b_in, dug_clear_l, +1.0f, 1u); draw_board_run(false, L.bl, dug_clear_r, L.bb - b_in, +1.0f, 2u); }
                else       { draw_board_run(false, L.bl, L.bt + b_in, L.bb - b_in, +1.0f, 1u); }
            }
            if (L.br_x <= fw - 5.0f) {
                if (b_rgt) { draw_board_run(false, L.br_x - board_t, L.bt + b_in, dug_clear_l, -1.0f, 2u); draw_board_run(false, L.br_x - board_t, dug_clear_r, L.bb - b_in, -1.0f, 3u); }
                else       { draw_board_run(false, L.br_x - board_t, L.bt + b_in, L.bb - b_in, -1.0f, 2u); }
            }
        }

        // ---------------------------------------------------------------------
        // 4) Symmetrical Technical Areas & Recessed Dugouts (exact match to live seated subs & medics!)
        // ---------------------------------------------------------------------
        {
            D2D1_COLOR_F tech_col = d2d_rgba(0.92f, 0.96f, 0.92f, 0.48f);
            D2D1_COLOR_F dug_bg   = d2d_rgba(0.10f, 0.12f, 0.14f, 0.94f);
            D2D1_COLOR_F dug_frm  = d2d_rgba(0.58f, 0.62f, 0.66f, 0.80f);
            D2D1_COLOR_F seat_col = d2d_rgba(0.46f, 0.50f, 0.54f, 0.55f);
            D2D1_COLOR_F acc_home = d2d_mix_kit_muted(key.home_pri_rgb, 0.24f, 0.26f, 0.28f, 0.58f, 0.90f);
            D2D1_COLOR_F acc_away = d2d_mix_kit_muted(key.away_pri_rgb, 0.24f, 0.26f, 0.28f, 0.58f, 0.90f);

            D2D1_RECT_F ta_l = L.is_vertical ? d2d_rc(L.ta_a0, L.dug_l0, L.ta_a1, L.dug_l1)
                                             : d2d_rc(L.dug_l0, L.ta_a0, L.dug_l1, L.ta_a1);
            D2D1_RECT_F ta_r = L.is_vertical ? d2d_rc(L.ta_a0, L.dug_r0, L.ta_a1, L.dug_r1)
                                             : d2d_rc(L.dug_r0, L.ta_a0, L.dug_r1, L.ta_a1);
            br->SetColor(&tech_col);
            t->DrawRectangle(&ta_l, br, 1.0f, nullptr);
            t->DrawRectangle(&ta_r, br, 1.0f, nullptr);

            D2D1_RECT_F dgs[2] = {
                L.is_vertical ? d2d_rc(L.dug_a0, L.dug_l0 + 4.0f, L.dug_a1, L.dug_l1 - 4.0f)
                              : d2d_rc(L.dug_l0 + 4.0f, L.dug_a0, L.dug_l1 - 4.0f, L.dug_a1),
                L.is_vertical ? d2d_rc(L.dug_a0, L.dug_r0 + 4.0f, L.dug_a1, L.dug_r1 - 4.0f)
                              : d2d_rc(L.dug_r0 + 4.0f, L.dug_a0, L.dug_r1 - 4.0f, L.dug_a1),
            };
            for (int k = 0; k < 2; ++k) {
                br->SetColor(&dug_bg);
                t->FillRectangle(&dgs[k], br);
                // 7 subtle bench seat slots inside the shelter
                int n_seats = 7;
                float pad = 4.0f;
                br->SetColor(&seat_col);
                if (!L.is_vertical) {
                    float sw = (dgs[k].right - dgs[k].left - pad * 2.0f) / static_cast<float>(n_seats);
                    for (int s = 0; s < n_seats; ++s) {
                        float x0 = dgs[k].left + pad + static_cast<float>(s) * sw + 1.4f;
                        float x1 = x0 + sw - 2.8f;
                        if (x1 > x0 + 1.5f) {
                            D2D1_RECT_F sr = d2d_rc(x0, dgs[k].top + 2.5f, x1, dgs[k].bottom - 2.5f);
                            t->FillRectangle(&sr, br);
                        }
                    }
                    // Subtle team color trim along the rear roof edge of the dugout
                    br->SetColor(k == 0 ? &acc_home : &acc_away);
                    float trim_y = L.bench_at_min ? dgs[k].top : (dgs[k].bottom - 2.0f);
                    D2D1_RECT_F trm = d2d_rc(dgs[k].left + 1.0f, trim_y, dgs[k].right - 1.0f, trim_y + 2.0f);
                    t->FillRectangle(&trm, br);
                } else {
                    float sh = (dgs[k].bottom - dgs[k].top - pad * 2.0f) / static_cast<float>(n_seats);
                    for (int s = 0; s < n_seats; ++s) {
                        float y0 = dgs[k].top + pad + static_cast<float>(s) * sh + 1.4f;
                        float y1 = y0 + sh - 2.8f;
                        if (y1 > y0 + 1.5f) {
                            D2D1_RECT_F sr = d2d_rc(dgs[k].left + 2.5f, y0, dgs[k].right - 2.5f, y1);
                            t->FillRectangle(&sr, br);
                        }
                    }
                    br->SetColor(k == 0 ? &acc_home : &acc_away);
                    float trim_x = L.bench_at_min ? dgs[k].left : (dgs[k].right - 2.0f);
                    D2D1_RECT_F trm = d2d_rc(trim_x, dgs[k].top + 1.0f, trim_x + 2.0f, dgs[k].bottom - 1.0f);
                    t->FillRectangle(&trm, br);
                }
                br->SetColor(&dug_frm);
                t->DrawRectangle(&dgs[k], br, 1.15f, nullptr);
            }
        }

        // ---------------------------------------------------------------------
        // 5) Block 6A: Iconic Real-World Stadium Architectural Silhouette (30 stadiums!)
        //    100% baked ONCE into static_bg_bmp -> 0 steady rebuilds, 0 FPS cost!
        // ---------------------------------------------------------------------
        if (key.surroundings_mode >= 2 && key.iconic_id != HD2D_ICONIC_NONE) {
            hd2d_draw_iconic_architecture(t, br, key.iconic_id, key.home_pri_rgb,
                                          L.is_vertical, fw, fh,
                                          L.bl, L.bt, L.br_x, L.bb, pl, pt, pr, pb);
        }
    }

    // Bake crisp anti-aliased FIFA broadcast pitch markings & static corner flags into static_bg_bmp
    void draw_static_markings_to_target(ID2D1RenderTarget* t, ID2D1SolidColorBrush* br,
                                        const HD2DPitchGeom& g, uint8_t pitch_quality,
                                        float pl, float pt, float pr, float pb) {
        float sc = static_cast<float>(g.scale);
        float lw = sc * 1.85f;
        if (lw < 1.25f) lw = 1.25f;
        if (lw > 2.15f) lw = 2.15f;

        // Chalk intensity reflects pitch maintenance (crisp 0.90 Elite -> softer 0.74 Winter/Lower-League)
        float chalk_a = (pitch_quality == 0u) ? 0.90f
                      : (pitch_quality == 1u) ? 0.87f
                      : (pitch_quality == 2u) ? 0.79f : 0.74f;
        D2D1_COLOR_F line_col = d2d_rgba(0.94f, 0.96f, 0.93f, chalk_a);
        br->SetColor(&line_col);

        D2D1_RECT_F pitch_rc = d2d_rc(pl, pt, pr, pb);
        t->DrawRectangle(&pitch_rc, br, lw, nullptr);

        // Block 1.3: Project EVERY pitch marking strictly through `hd2d_world_to_local(...)`
        // using FM 2006's binary-verified Match Engine Imperial Yard x 10 constants
        // (180.0 x 440.0 penalty box, 60.0 x 200.0 6-yard box, 120.0 penalty spot,
        // 100.0 center circle & D-arc radius) -> EXACT 0.00 px parity on EVERY stadium size!
        const double W = (g.world_wid > 150.0) ? g.world_wid : 750.0;
        const double L = (g.world_len > 200.0) ? g.world_len : 1100.0;
        const double mid_x = W * 0.5;
        const double mid_y = L * 0.5;

        auto world_rect = [&](double wx0, double wy0, double wx1, double wy1) -> D2D1_RECT_F {
            float ax, ay, bx, by;
            hd2d_world_to_local(wx0, wy0, g, &ax, &ay);
            hd2d_world_to_local(wx1, wy1, g, &bx, &by);
            return d2d_rc(ax < bx ? ax : bx, ay < by ? ay : by,
                          ax > bx ? ax : bx, ay > by ? ay : by);
        };

        float r_center = static_cast<float>(HD2D_ME_CIRCLE_R_W * g.scale);
        float c_arc    = static_cast<float>(HD2D_ME_CORNER_ARC_W * g.scale);
        if (c_arc < 5.5f) c_arc = 5.5f;

        // Halfway line, center circle (R = 100.0 = 10 yds) and center spot
        float h0x, h0y, h1x, h1y, cx, cy;
        hd2d_world_to_local(0.0,   mid_y, g, &h0x, &h0y);
        hd2d_world_to_local(W,     mid_y, g, &h1x, &h1y);
        hd2d_world_to_local(mid_x, mid_y, g, &cx,  &cy);
        t->DrawLine(d2d_pt(h0x, h0y), d2d_pt(h1x, h1y), br, lw, nullptr);
        D2D1_ELLIPSE cc = d2d_el(cx, cy, r_center, r_center);
        t->DrawEllipse(&cc, br, lw, nullptr);
        D2D1_ELLIPSE cs = d2d_el(cx, cy, lw * 1.45f, lw * 1.45f);
        t->FillEllipse(&cs, br);

        // End 0 (wy = 0): Penalty box (180 x 440), 6-yard box (60 x 200), Penalty spot (120), D-arc (R=100 outside 180)
        D2D1_RECT_F pen0 = world_rect(mid_x - HD2D_ME_PEN_HALF_W, 0.0, mid_x + HD2D_ME_PEN_HALF_W, HD2D_ME_PEN_DEPTH_W);
        D2D1_RECT_F six0 = world_rect(mid_x - HD2D_ME_SIX_HALF_W, 0.0, mid_x + HD2D_ME_SIX_HALF_W, HD2D_ME_SIX_DEPTH_W);
        t->DrawRectangle(&pen0, br, lw, nullptr);
        t->DrawRectangle(&six0, br, lw, nullptr);
        float ps0x, ps0y;
        hd2d_world_to_local(mid_x, HD2D_ME_PEN_SPOT_W, g, &ps0x, &ps0y);
        D2D1_ELLIPSE ps0 = d2d_el(ps0x, ps0y, lw * 1.25f, lw * 1.25f);
        t->FillEllipse(&ps0, br);
        D2D1_RECT_F clip0 = world_rect(mid_x - HD2D_ME_CIRCLE_R_W, HD2D_ME_PEN_DEPTH_W,
                                       mid_x + HD2D_ME_CIRCLE_R_W, HD2D_ME_PEN_DEPTH_W + HD2D_ME_CIRCLE_R_W);
        t->PushAxisAlignedClip(&clip0, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        D2D1_ELLIPSE d0 = d2d_el(ps0x, ps0y, r_center, r_center);
        t->DrawEllipse(&d0, br, lw, nullptr);
        t->PopAxisAlignedClip();

        // End 1 (wy = L): Penalty box, 6-yard box, Penalty spot, D-arc
        D2D1_RECT_F pen1 = world_rect(mid_x - HD2D_ME_PEN_HALF_W, L - HD2D_ME_PEN_DEPTH_W, mid_x + HD2D_ME_PEN_HALF_W, L);
        D2D1_RECT_F six1 = world_rect(mid_x - HD2D_ME_SIX_HALF_W, L - HD2D_ME_SIX_DEPTH_W, mid_x + HD2D_ME_SIX_HALF_W, L);
        t->DrawRectangle(&pen1, br, lw, nullptr);
        t->DrawRectangle(&six1, br, lw, nullptr);
        float ps1x, ps1y;
        hd2d_world_to_local(mid_x, L - HD2D_ME_PEN_SPOT_W, g, &ps1x, &ps1y);
        D2D1_ELLIPSE ps1 = d2d_el(ps1x, ps1y, lw * 1.25f, lw * 1.25f);
        t->FillEllipse(&ps1, br);
        D2D1_RECT_F clip1 = world_rect(mid_x - HD2D_ME_CIRCLE_R_W, L - HD2D_ME_PEN_DEPTH_W - HD2D_ME_CIRCLE_R_W,
                                       mid_x + HD2D_ME_CIRCLE_R_W, L - HD2D_ME_PEN_DEPTH_W);
        t->PushAxisAlignedClip(&clip1, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        D2D1_ELLIPSE d1 = d2d_el(ps1x, ps1y, r_center, r_center);
        t->DrawEllipse(&d1, br, lw, nullptr);
        t->PopAxisAlignedClip();

        // Clipped 4 corner quarter-arcs
        t->PushAxisAlignedClip(&pitch_rc, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        D2D1_ELLIPSE c0 = d2d_el(pl, pt, c_arc, c_arc);
        D2D1_ELLIPSE c1 = d2d_el(pr, pt, c_arc, c_arc);
        D2D1_ELLIPSE c2 = d2d_el(pl, pb, c_arc, c_arc);
        D2D1_ELLIPSE c3 = d2d_el(pr, pb, c_arc, c_arc);
        t->DrawEllipse(&c0, br, lw, nullptr);
        t->DrawEllipse(&c1, br, lw, nullptr);
        t->DrawEllipse(&c2, br, lw, nullptr);
        t->DrawEllipse(&c3, br, lw, nullptr);
        t->PopAxisAlignedClip();

        // Crisp static corner flags with subtle turf shadow (ZERO jitter!)
        float corners[4][2] = { {pl, pt}, {pr, pt}, {pl, pb}, {pr, pb} };
        D2D1_COLOR_F shd_col  = d2d_rgba(0.03f, 0.06f, 0.03f, 0.42f);
        D2D1_COLOR_F flag_col = d2d_rgba(0.92f, 0.78f, 0.22f, 0.90f);
        D2D1_COLOR_F pole_col = d2d_rgba(0.95f, 0.96f, 0.95f, 0.96f);
        for (int k = 0; k < 4; ++k) {
            float fx = corners[k][0], fy = corners[k][1];
            float dx = (k & 1) ? 4.5f : -4.5f;
            float dy = (k >= 2) ? 3.0f : -3.0f;
            br->SetColor(&shd_col);
            t->DrawLine(d2d_pt(fx + 1.0f, fy + 1.2f), d2d_pt(fx + dx + 1.4f, fy + dy * 0.4f + 2.2f), br, 1.5f, nullptr);
            br->SetColor(&flag_col);
            t->DrawLine(d2d_pt(fx, fy), d2d_pt(fx + dx, fy + dy * 0.45f), br, 1.8f, stroke_round);
            br->SetColor(&pole_col);
            D2D1_ELLIPSE p0 = d2d_el(fx, fy, 1.65f, 1.65f);
            t->FillEllipse(&p0, br);
        }
    }

    // Build / verify unified offscreen static ID2D1Bitmap (rebuilt ONLY on state change!)
    void ensure_static_bg_bitmap(const HD2DTickSnapshot& curr, float pl, float pt, float pr, float pb) {
        if (!rt || rt_w == 0 || rt_h == 0) return;
        const HD2DPitchGeom& g = curr.geom;
        uint8_t tnt_f  = g_hd2d_cfg.turf_tint ? 1u : 0u;
        uint8_t eff_wx = tnt_f ? g.wx_mode : static_cast<uint8_t>(HD2D_WX_DRY);
        bool is_night  = (g.time_valid != 0u) && (g.kickoff_hour >= 18u || g.kickoff_hour <= 5u);
        uint8_t fl_on  = (g_hd2d_cfg.floodlights && g_hd2d_cfg.weather && is_night) ? 1u : 0u;

        uint32_t h_pri = curr.kits[0].primary_argb & 0x00FFFFFFu;
        uint32_t h_sec = curr.kits[0].secondary_argb & 0x00FFFFFFu;
        uint32_t a_pri = curr.kits[2].primary_argb & 0x00FFFFFFu;
        uint32_t a_sec = curr.kits[2].secondary_argb & 0x00FFFFFFu;
        if (a_pri == 0u && a_sec == 0u) { a_pri = 0x1E2A44u; a_sec = 0xE6BE3Au; }
        uint32_t seed  = (g.stadium_uid != 0u)
            ? g.stadium_uid
            : hd2d_hash32(static_cast<uint32_t>(g.stadium_cap) ^ (h_pri * 17u) ^ 0x51F2A8C3u);

        uint8_t fill_bkt = 8u; // calm ~78% default when crowd unavailable
        if (g.crowd_valid && g.stadium_cap >= 200) {
            int pct = (g.attendance > 0) ? static_cast<int>((static_cast<double>(g.attendance) * 100.0) / static_cast<double>(g.stadium_cap)) : 0;
            if (pct < 0) pct = 0;
            if (pct > 100) pct = 100;
            fill_bkt = static_cast<uint8_t>((pct + 5) / 10);
            if (fill_bkt > 10u) fill_bkt = 10u;
        }

        uint8_t wear_lvl = 0u;
        if ((g.pitch_cond & 0x50u) != 0u || eff_wx == HD2D_WX_RAIN_HEAVY) wear_lvl = 2u;
        else if ((g.pitch_cond & 0x08u) != 0u || eff_wx >= HD2D_WX_DAMP)  wear_lvl = 1u;

        uint8_t tier4     = hd2d_pick_stadium_tier4(g.crowd_valid != 0u, g.stadium_cap, g.home_club_rep);
        uint8_t rep_tier  = hd2d_pick_rep_tier(g.home_club_rep);
        uint8_t region_id = hd2d_classify_region(g.nation_uid, g.continent_uid, g.geo_valid != 0u,
                                                 g.city_lat, g.city_lon, g.city_alt);
        uint8_t variant_id = 0u;
        uint8_t arch_id    = 0u;
        if (g.nation_uid != 0 || g.continent_uid != 0 || g.geo_valid != 0u) {
            variant_id = hd2d_pick_stadium_variant(g.crowd_valid != 0u, g.stadium_cap, g.home_club_rep, seed, region_id);
            arch_id    = hd2d_get_stadium_variant_spec(variant_id).base_arch;
        } else {
            // Backward-compatible fallback when a synthetic snapshot has no DB nation/city metadata
            arch_id = hd2d_pick_stadium_archetype(g.crowd_valid != 0u, g.stadium_cap, g.home_club_rep, seed);
            variant_id = 0u;
            for (uint8_t vi = 0u; vi < static_cast<uint8_t>(HD2D_NUM_STADIUM_VARIANTS); ++vi) {
                if (hd2d_get_stadium_variant_spec(vi).base_arch == arch_id) {
                    variant_id = vi;
                    break;
                }
            }
        }
        uint8_t iconic_id = HD2D_ICONIC_NONE;
        if (g_hd2d_cfg.real_stadiums && g.stadium_uid != 0u) {
            HD2DIconicStadiumSpec ic = hd2d_lookup_iconic_stadium(g.stadium_uid);
            if (ic.iconic_id != HD2D_ICONIC_NONE) {
                iconic_id = ic.iconic_id;
                arch_id   = ic.arch_override;
            }
        }
        uint8_t mow_pat   = hd2d_pick_mow_pattern(seed, tier4, g.home_club_rep);
        uint8_t pitch_q   = hd2d_pick_pitch_quality(g.home_club_rep, g.stadium_cap, g.pitch_cond, eff_wx, g.match_month);

        HD2DStaticCacheKey key{};
        key.rt_w              = rt_w;
        key.rt_h              = rt_h;
        key.pl_q              = static_cast<int32_t>(floorf(pl + 0.5f));
        key.pt_q              = static_cast<int32_t>(floorf(pt + 0.5f));
        key.pr_q              = static_cast<int32_t>(floorf(pr + 0.5f));
        key.pb_q              = static_cast<int32_t>(floorf(pb + 0.5f));
        key.world_len_q       = static_cast<int32_t>(floor(g.world_len + 0.5));
        key.world_wid_q       = static_cast<int32_t>(floor(g.world_wid + 0.5));
        key.stadium_seed      = seed;
        key.home_pri_rgb      = h_pri;
        key.home_sec_rgb      = h_sec;
        key.away_pri_rgb      = a_pri;
        key.away_sec_rgb      = a_sec;
        key.is_vertical       = g.is_vertical;
        key.wx_mode           = eff_wx;
        key.turf_tint         = tnt_f;
        key.floodlights_on    = fl_on;
        key.surroundings_mode = static_cast<uint8_t>(g_hd2d_cfg.surroundings_mode);
        key.stadium_tier      = static_cast<uint8_t>(hd2d_stadium_tier(g.crowd_valid != 0u, g.stadium_cap));
        key.archetype_id      = arch_id;
        key.variant_id        = variant_id;
        key.region_id         = region_id;
        key.rep_tier          = rep_tier;
        key.mow_pattern       = mow_pat;
        key.pitch_quality     = pitch_q;
        key.crowd_fill_bucket = fill_bkt;
        key.pitch_wear_level  = wear_lvl;
        key.bench_side        = g.bench_side;
        key.iconic_id         = iconic_id;

        if (static_bg_bmp && static_key_valid && hd2d_static_cache_equal(static_key, key)) {
            return;
        }
        // v0.4.1.9: NEVER stall a live goal celebration or goal replay with a static background rebuild
        // when the render target size, orientation & surroundings mode match! Defer non-critical drift until goal ends.
        if (static_bg_bmp && static_key_valid &&
            static_key.rt_w == key.rt_w && static_key.rt_h == key.rt_h &&
            static_key.surroundings_mode == key.surroundings_mode &&
            static_key.is_vertical == key.is_vertical &&
            (net_wave_l > 0.008f || net_wave_r > 0.008f || curr.geom.is_replay != 0u)) {
            return;
        }

        if (static_bg_bmp) {
            static_bg_bmp->Release();
            static_bg_bmp = nullptr;
        }
        static_key_valid = false;

        D2D1_SIZE_F dip_sz{ static_cast<float>(rt_w), static_cast<float>(rt_h) };
        D2D1_SIZE_U px_sz{ rt_w, rt_h };
        D2D1_PIXEL_FORMAT pf{ DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE };

        ID2D1BitmapRenderTarget* brt = nullptr;
        HRESULT hr = rt->CreateCompatibleRenderTarget(&dip_sz, &px_sz, &pf,
                                                      D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS_NONE, &brt);
        if (FAILED(hr) || !brt) {
            // Safe fallback: raw turf bitmap only if compatible RT creation fails
            static_bg_bmp = build_turf_base_bitmap(rt, g, key, pl, pt, pr, pb);
            if (static_bg_bmp) {
                static_key = key;
                static_key_valid = true;
                static_cache_rebuilds++;
            }
            return;
        }

        ID2D1SolidColorBrush* br = nullptr;
        D2D1_COLOR_F wcol = d2d_rgba(1.f, 1.f, 1.f, 1.f);
        ID2D1Bitmap* grass_tmp = build_turf_base_bitmap(brt, g, key, pl, pt, pr, pb);
        if (SUCCEEDED(brt->CreateSolidColorBrush(&wcol, nullptr, &br)) && br) {
            brt->BeginDraw();
            brt->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
            D2D1_RECT_F full = d2d_rc(0.f, 0.f, dip_sz.width, dip_sz.height);
            brt->PushAxisAlignedClip(&full, D2D1_ANTIALIAS_MODE_ALIASED);
            if (grass_tmp) {
                brt->DrawBitmap(grass_tmp, &full, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR, nullptr);
            } else {
                D2D1_COLOR_F fb = d2d_rgba(0.26f, 0.42f, 0.16f, 1.0f);
                brt->Clear(&fb);
            }
            draw_static_surroundings_to_target(brt, br, g, key, pl, pt, pr, pb);
            draw_static_markings_to_target(brt, br, g, key.pitch_quality, pl, pt, pr, pb);
            brt->PopAxisAlignedClip();
            if (SUCCEEDED(brt->EndDraw(nullptr, nullptr))) {
                brt->GetBitmap(&static_bg_bmp);
            }
            br->Release();
        }
        if (grass_tmp) grass_tmp->Release();
        brt->Release();

        if (static_bg_bmp) {
            static_key = key;
            static_key_valid = true;
            static_cache_rebuilds++;
        }
    }

    // Helper: pixel-snapped symmetric goal coordinate mapper (u in [0,1] along mouth, v in [0,1] into depth)
    static inline D2D1_POINT_2F eval_goal_pt(const HD2DPitchGeom& g, const HD2DGoalGeom& gg,
                                             float pl, float pt, float pr, float pb,
                                             bool first_end, float u, float v,
                                             float hit_t, float wave_amp, float anim_t,
                                             bool enhanced, float sym_depth) {
        float pls = floorf(pl) + 0.5f, prs = floorf(pr) + 0.5f;
        float pts = floorf(pt) + 0.5f, pbs = floorf(pb) + 0.5f;
        float cx = floorf((pls + prs) * 0.5f) + 0.5f;
        float cy = floorf((pts + pbs) * 0.5f) + 0.5f;
        float back_hw = enhanced ? gg.back_half_w : gg.mouth_half_w;
        float hw = gg.mouth_half_w + (back_hw - gg.mouth_half_w) * v;
        float bulge = hd2d_goal_wave_offset(u, hit_t, wave_amp, anim_t, sym_depth * 0.40f) * (v * v);
        float d = sym_depth * v + bulge;
        float along = (u * 2.0f - 1.0f) * hw;
        if (!g.is_vertical) {
            float x = first_end ? (pls - d) : (prs + d);
            float y = cy + along;
            return d2d_pt(x, y);
        } else {
            float x = cx + along;
            float y = first_end ? (pts - d) : (pbs + d);
            return d2d_pt(x, y);
        }
    }

    // Pass 1 (UNDER ball & players): soft ground shadow & rear turf anchor beneath goal footprint
    void draw_goals_under_layer(const HD2DPitchGeom& g, float pl, float pt, float pr, float pb, float sym_depth) {
        if (g.hide_goals) return;
        HD2DGoalGeom gg = hd2d_compute_goal_geom(g.scale, g.goal_depth_w);
        bool enh = g_hd2d_cfg.enhanced_nets;
        float pls = floorf(pl) + 0.5f, prs = floorf(pr) + 0.5f;
        float pts = floorf(pt) + 0.5f, pbs = floorf(pb) + 0.5f;
        float cx = floorf((pls + prs) * 0.5f) + 0.5f;
        float cy = floorf((pts + pbs) * 0.5f) + 0.5f;

        auto draw_under_one = [&](bool first_end, float hit_t, float wave_amp) {
            int strips = 4;
            D2D1_COLOR_F sh_col = d2d_rgba(0.02f, 0.05f, 0.02f, 0.16f);
            brush_solid->SetColor(&sh_col);
            for (int s = 0; s < strips; ++s) {
                float v0 = static_cast<float>(s) / static_cast<float>(strips);
                float v1 = static_cast<float>(s + 1) / static_cast<float>(strips);
                float vm = (v0 + v1) * 0.5f;
                float back_hw = enh ? gg.back_half_w : gg.mouth_half_w;
                float hw = gg.mouth_half_w + (back_hw - gg.mouth_half_w) * vm;
                if (!g.is_vertical) {
                    float d0 = sym_depth * v0, d1 = sym_depth * v1;
                    float x0 = first_end ? (pls - d1) : (prs + d0);
                    float x1 = first_end ? (pls - d0) : (prs + d1);
                    D2D1_RECT_F sr = d2d_rc(x0 + 1.5f, cy - hw + 1.5f, x1 + 1.5f, cy + hw + 1.5f);
                    rt->FillRectangle(&sr, brush_solid);
                } else {
                    float d0 = sym_depth * v0, d1 = sym_depth * v1;
                    float y0 = first_end ? (pts - d1) : (pbs + d0);
                    float y1 = first_end ? (pts - d0) : (pbs + d1);
                    D2D1_RECT_F sr = d2d_rc(cx - hw + 1.5f, y0 + 1.5f, cx + hw + 1.5f, y1 + 1.5f);
                    rt->FillRectangle(&sr, brush_solid);
                }
            }
            D2D1_COLOR_F base_shd = d2d_rgba(0.03f, 0.06f, 0.03f, 0.44f);
            brush_solid->SetColor(&base_shd);
            D2D1_POINT_2F p_fl = eval_goal_pt(g, gg, pl, pt, pr, pb, first_end, 0.0f, 0.0f, hit_t, 0.0f, anim_time_s, enh, sym_depth);
            D2D1_POINT_2F p_fr = eval_goal_pt(g, gg, pl, pt, pr, pb, first_end, 1.0f, 0.0f, hit_t, 0.0f, anim_time_s, enh, sym_depth);
            D2D1_POINT_2F p_l  = eval_goal_pt(g, gg, pl, pt, pr, pb, first_end, 0.0f, 1.0f, hit_t, wave_amp, anim_time_s, enh, sym_depth);
            D2D1_POINT_2F p_r  = eval_goal_pt(g, gg, pl, pt, pr, pb, first_end, 1.0f, 1.0f, hit_t, wave_amp, anim_time_s, enh, sym_depth);
            rt->DrawLine(d2d_pt(p_fl.x + 1.3f, p_fl.y + 1.5f), d2d_pt(p_l.x + 1.3f, p_l.y + 1.5f),
                         brush_solid, gg.rear_w + 0.85f, stroke_round);
            rt->DrawLine(d2d_pt(p_fr.x + 1.3f, p_fr.y + 1.5f), d2d_pt(p_r.x + 1.3f, p_r.y + 1.5f),
                         brush_solid, gg.rear_w + 0.85f, stroke_round);
            rt->DrawLine(d2d_pt(p_l.x + 1.3f, p_l.y + 1.5f), d2d_pt(p_r.x + 1.3f, p_r.y + 1.5f),
                         brush_solid, gg.rear_w + 0.95f, stroke_round);
        };

        draw_under_one(true,  net_hit_t_l, net_wave_l);
        draw_under_one(false, net_hit_t_r, net_wave_r);
    }

    // Pass 2 (OVER ground/inside-goal ball, UNDER lofted ball above crossbar):
    // Pixel-symmetric taut trapezoidal perspective canopy, elevated-contrast fine diamond mesh,
    // crisp side-net framing & steel stanchions, bold shadowed white crossbar & round goalposts!
    // v0.4.1.5: Static non-waving goals are pre-baked ONCE into goal_over_bmp[0/1] -> 1 DrawBitmap/frame!
    void draw_goals_over_layer(const HD2DPitchGeom& g, float pl, float pt, float pr, float pb, float sym_depth) {
        if (g.hide_goals) return;
        HD2DGoalGeom gg = hd2d_compute_goal_geom(g.scale, g.goal_depth_w);
        bool enh = g_hd2d_cfg.enhanced_nets;
        float pls = floorf(pl) + 0.5f, prs = floorf(pr) + 0.5f;
        float pts = floorf(pt) + 0.5f, pbs = floorf(pb) + 0.5f;
        float cx = floorf((pls + prs) * 0.5f) + 0.5f;
        float cy = floorf((pts + pbs) * 0.5f) + 0.5f;

        auto draw_goal_geom_to = [&](ID2D1RenderTarget* dst_rt, ID2D1SolidColorBrush* br,
                                     bool first_end, float hit_t, float wave_amp, float ox, float oy) {
            bool waving = (wave_amp > 0.008f);
            int ma = gg.mesh_along;
            int md = gg.mesh_depth;
            auto off_pt = [&](D2D1_POINT_2F p) { return d2d_pt(p.x - ox, p.y - oy); };

            // 1) Airy semi-transparent broadcast net veil
            int v_strips = waving ? 2 : 4;
            for (int s = 0; s < v_strips; ++s) {
                float v0 = static_cast<float>(s) / static_cast<float>(v_strips);
                float v1 = static_cast<float>(s + 1) / static_cast<float>(v_strips);
                float vm = (v0 + v1) * 0.5f;
                float back_hw = enh ? gg.back_half_w : gg.mouth_half_w;
                float hw = gg.mouth_half_w + (back_hw - gg.mouth_half_w) * vm;
                float va = 0.170f - vm * 0.065f;
                D2D1_COLOR_F veil = d2d_rgba(0.95f, 0.98f, 0.96f, va);
                br->SetColor(&veil);
                if (!g.is_vertical) {
                    float d0 = sym_depth * v0, d1 = sym_depth * v1;
                    float x0 = first_end ? (pls - d1) : (prs + d0);
                    float x1 = first_end ? (pls - d0) : (prs + d1);
                    D2D1_RECT_F vr = d2d_rc(x0 - ox, cy - hw - oy, x1 - ox, cy + hw - oy);
                    dst_rt->FillRectangle(&vr, br);
                } else {
                    float d0 = sym_depth * v0, d1 = sym_depth * v1;
                    float y0 = first_end ? (pts - d1) : (pbs + d0);
                    float y1 = first_end ? (pts - d0) : (pbs + d1);
                    D2D1_RECT_F vr = d2d_rc(cx - hw - ox, y0 - oy, cx + hw - ox, y1 - oy);
                    dst_rt->FillRectangle(&vr, br);
                }
            }

            // 2) Crisp taut longitudinal mesh strands (v0.6.1: clearer broadcast visibility)
            dst_rt->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
            D2D1_COLOR_F mesh_col = d2d_rgba(0.96f, 0.99f, 0.97f, enh ? 0.66f : 0.52f);
            br->SetColor(&mesh_col);
            int eff_ma = waving ? ((ma > 8) ? 8 : ma) : ma;
            for (int i = 1; i < eff_ma; ++i) {
                float u = static_cast<float>(i) / static_cast<float>(eff_ma);
                if (!waving) {
                    D2D1_POINT_2F p0 = off_pt(eval_goal_pt(g, gg, pl, pt, pr, pb, first_end, u, 0.0f, hit_t, 0.0f, anim_time_s, enh, sym_depth));
                    D2D1_POINT_2F p1 = off_pt(eval_goal_pt(g, gg, pl, pt, pr, pb, first_end, u, 1.0f, hit_t, 0.0f, anim_time_s, enh, sym_depth));
                    dst_rt->DrawLine(p0, p1, br, 0.92f, nullptr);
                } else {
                    D2D1_POINT_2F p0 = off_pt(eval_goal_pt(g, gg, pl, pt, pr, pb, first_end, u, 0.0f, hit_t, wave_amp, anim_time_s, enh, sym_depth));
                    D2D1_POINT_2F pm = off_pt(eval_goal_pt(g, gg, pl, pt, pr, pb, first_end, u, 0.5f, hit_t, wave_amp, anim_time_s, enh, sym_depth));
                    D2D1_POINT_2F p1 = off_pt(eval_goal_pt(g, gg, pl, pt, pr, pb, first_end, u, 1.0f, hit_t, wave_amp, anim_time_s, enh, sym_depth));
                    dst_rt->DrawLine(p0, pm, br, 0.92f, nullptr);
                    dst_rt->DrawLine(pm, p1, br, 0.92f, nullptr);
                }
            }

            // 3) Crisp transverse depth strands
            int eff_md = waving ? ((md > 3) ? 3 : md) : md;
            int wave_steps = 6;
            for (int j = 1; j < eff_md; ++j) {
                float v = static_cast<float>(j) / static_cast<float>(eff_md);
                D2D1_COLOR_F t_col = d2d_rgba(0.96f, 0.99f, 0.97f, (enh ? 0.64f : 0.50f) - v * 0.18f);
                br->SetColor(&t_col);
                if (!waving) {
                    D2D1_POINT_2F p0 = off_pt(eval_goal_pt(g, gg, pl, pt, pr, pb, first_end, 0.0f, v, hit_t, 0.0f, anim_time_s, enh, sym_depth));
                    D2D1_POINT_2F p1 = off_pt(eval_goal_pt(g, gg, pl, pt, pr, pb, first_end, 1.0f, v, hit_t, 0.0f, anim_time_s, enh, sym_depth));
                    dst_rt->DrawLine(p0, p1, br, 0.85f, nullptr);
                } else {
                    D2D1_POINT_2F prev_p = off_pt(eval_goal_pt(g, gg, pl, pt, pr, pb, first_end, 0.0f, v, hit_t, wave_amp, anim_time_s, enh, sym_depth));
                    for (int i = 1; i <= wave_steps; ++i) {
                        float u = static_cast<float>(i) / static_cast<float>(wave_steps);
                        D2D1_POINT_2F cur_p = off_pt(eval_goal_pt(g, gg, pl, pt, pr, pb, first_end, u, v, hit_t, wave_amp, anim_time_s, enh, sym_depth));
                        dst_rt->DrawLine(prev_p, cur_p, br, 0.85f, nullptr);
                        prev_p = cur_p;
                    }
                }
            }

            // 4) Symmetric diagonal braided diamond weave
            if (enh) {
                int diag_n = waving ? 4 : ((ma >= 12) ? 6 : 5);
                D2D1_POINT_2F da0[6], db1[6], da1[6], db0[6];
                for (int i = 0; i < diag_n; ++i) {
                    float u0 = static_cast<float>(i) / static_cast<float>(diag_n);
                    float u1 = static_cast<float>(i + 1) / static_cast<float>(diag_n);
                    da0[i] = off_pt(eval_goal_pt(g, gg, pl, pt, pr, pb, first_end, u0, 0.0f, hit_t, wave_amp, anim_time_s, enh, sym_depth));
                    db1[i] = off_pt(eval_goal_pt(g, gg, pl, pt, pr, pb, first_end, u1, 1.0f, hit_t, wave_amp, anim_time_s, enh, sym_depth));
                    da1[i] = off_pt(eval_goal_pt(g, gg, pl, pt, pr, pb, first_end, u1, 0.0f, hit_t, wave_amp, anim_time_s, enh, sym_depth));
                    db0[i] = off_pt(eval_goal_pt(g, gg, pl, pt, pr, pb, first_end, u0, 1.0f, hit_t, wave_amp, anim_time_s, enh, sym_depth));
                }
                D2D1_COLOR_F diag_shd = d2d_rgba(0.06f, 0.10f, 0.08f, 0.20f);
                br->SetColor(&diag_shd);
                for (int i = 0; i < diag_n; ++i) {
                    dst_rt->DrawLine(d2d_pt(da0[i].x + 0.6f, da0[i].y + 0.6f),
                                     d2d_pt(db1[i].x + 0.6f, db1[i].y + 0.6f), br, 0.72f, nullptr);
                }
                D2D1_COLOR_F diag_col = d2d_rgba(0.96f, 1.00f, 0.98f, 0.40f);
                br->SetColor(&diag_col);
                for (int i = 0; i < diag_n; ++i) {
                    dst_rt->DrawLine(da0[i], db1[i], br, 0.78f, nullptr);
                    dst_rt->DrawLine(da1[i], db0[i], br, 0.78f, nullptr);
                }
            }
            dst_rt->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);

            // 5) Crisp volumetric side net edges & cool-steel structural rear stanchions
            D2D1_POINT_2F f0 = off_pt(eval_goal_pt(g, gg, pl, pt, pr, pb, first_end, 0.0f, 0.0f, hit_t, 0.0f, anim_time_s, enh, sym_depth));
            D2D1_POINT_2F f1 = off_pt(eval_goal_pt(g, gg, pl, pt, pr, pb, first_end, 1.0f, 0.0f, hit_t, 0.0f, anim_time_s, enh, sym_depth));
            D2D1_POINT_2F r0 = off_pt(eval_goal_pt(g, gg, pl, pt, pr, pb, first_end, 0.0f, 1.0f, hit_t, 0.0f, anim_time_s, enh, sym_depth));
            D2D1_POINT_2F r1 = off_pt(eval_goal_pt(g, gg, pl, pt, pr, pb, first_end, 1.0f, 1.0f, hit_t, 0.0f, anim_time_s, enh, sym_depth));

            D2D1_COLOR_F side_hi  = d2d_rgba(0.90f, 0.94f, 0.92f, 0.92f);
            D2D1_COLOR_F rear_col = d2d_rgba(0.72f, 0.78f, 0.80f, 0.92f);
            br->SetColor(&side_hi);
            dst_rt->DrawLine(f0, r0, br, gg.rear_w + 0.45f, stroke_round);
            dst_rt->DrawLine(f1, r1, br, gg.rear_w + 0.45f, stroke_round);
            br->SetColor(&rear_col);
            if (!waving) {
                dst_rt->DrawLine(r0, r1, br, gg.rear_w + 0.30f, nullptr);
            } else {
                D2D1_POINT_2F prev_p = r0;
                for (int i = 1; i <= wave_steps; ++i) {
                    float u = static_cast<float>(i) / static_cast<float>(wave_steps);
                    D2D1_POINT_2F cur_p = off_pt(eval_goal_pt(g, gg, pl, pt, pr, pb, first_end, u, 1.0f, hit_t, wave_amp, anim_time_s, enh, sym_depth));
                    dst_rt->DrawLine(prev_p, cur_p, br, gg.rear_w + 0.35f, nullptr);
                    prev_p = cur_p;
                }
            }

            // 6) Bold bright white front crossbar & round goalposts with crisp turf shadow (v0.6.1: solid readable frame)
            D2D1_COLOR_F xbar_shd = d2d_rgba(0.03f, 0.06f, 0.03f, 0.56f);
            D2D1_COLOR_F xbar_col = d2d_rgba(1.00f, 1.00f, 1.00f, 1.00f);
            D2D1_COLOR_F post_rim = d2d_rgba(0.12f, 0.16f, 0.14f, 0.66f);

            br->SetColor(&xbar_shd);
            dst_rt->DrawLine(d2d_pt(f0.x + 1.7f, f0.y + 1.9f), d2d_pt(f1.x + 1.7f, f1.y + 1.9f),
                             br, gg.post_w + 1.25f, stroke_round);

            br->SetColor(&xbar_col);
            dst_rt->DrawLine(f0, f1, br, gg.post_w, stroke_round);

            float pr_cap = gg.post_w * 0.78f;
            D2D1_ELLIPSE cap0 = d2d_el(f0.x, f0.y, pr_cap, pr_cap);
            D2D1_ELLIPSE cap1 = d2d_el(f1.x, f1.y, pr_cap, pr_cap);
            dst_rt->FillEllipse(&cap0, br);
            dst_rt->FillEllipse(&cap1, br);
            br->SetColor(&post_rim);
            dst_rt->DrawEllipse(&cap0, br, 0.85f, nullptr);
            dst_rt->DrawEllipse(&cap1, br, 0.85f, nullptr);
        };

        auto draw_over_one = [&](bool first_end, float hit_t, float wave_amp) {
            bool waving = (wave_amp > 0.008f);
            if (waving) {
                draw_goal_geom_to(rt, brush_solid, first_end, hit_t, wave_amp, 0.0f, 0.0f);
                return;
            }
            int gi = first_end ? 0 : 1;
            float max_hw = (gg.mouth_half_w > gg.back_half_w ? gg.mouth_half_w : gg.back_half_w) + 12.0f;
            float rx0, ry0, rx1, ry1;
            if (!g.is_vertical) {
                rx0 = floorf(first_end ? (pls - sym_depth - 10.0f) : (prs - 10.0f));
                rx1 = ceilf(first_end  ? (pls + 10.0f) : (prs + sym_depth + 10.0f));
                ry0 = floorf(cy - max_hw);
                ry1 = ceilf(cy + max_hw);
            } else {
                rx0 = floorf(cx - max_hw);
                rx1 = ceilf(cx + max_hw);
                ry0 = floorf(first_end ? (pts - sym_depth - 10.0f) : (pbs - 10.0f));
                ry1 = ceilf(first_end  ? (pts + 10.0f) : (pbs + sym_depth + 10.0f));
            }
            uint64_t gkey = (static_cast<uint64_t>(static_cast<int>(rx0)) << 48) ^
                            (static_cast<uint64_t>(static_cast<int>(ry0)) << 32) ^
                            (static_cast<uint64_t>(static_cast<int>(rx1 - rx0)) << 16) ^
                            (static_cast<uint64_t>(static_cast<int>(ry1 - ry0)) << 4) ^
                            (static_cast<uint64_t>(enh ? 1u : 0u) << 2) ^
                            (static_cast<uint64_t>(g.is_vertical ? 1u : 0u) << 1) ^ 1u;
            if (!goal_over_bmp[gi] || goal_over_key[gi] != gkey) {
                // v0.5.9-fix: Defer cold goal_over pre-bake by 1 frame if static_bg_bmp just rebuilt
                // so frame #0 never stacks static_bg + goal_over + tokens synchronously!
                if (static_rebuilt_this_frame && !goal_over_bmp[gi]) {
                    draw_goal_geom_to(rt, brush_solid, first_end, hit_t, 0.0f, 0.0f, 0.0f);
                    return;
                }
                if (goal_over_bmp[gi]) { goal_over_bmp[gi]->Release(); goal_over_bmp[gi] = nullptr; }
                goal_over_key[gi] = 0u;
                float gw = rx1 - rx0, gh = ry1 - ry0;
                if (gw >= 8.f && gh >= 8.f && gw <= 512.f && gh <= 512.f) {
                    D2D1_SIZE_F dip_sz{ gw, gh };
                    D2D1_SIZE_U px_sz{ static_cast<uint32_t>(gw), static_cast<uint32_t>(gh) };
                    D2D1_PIXEL_FORMAT pf{ DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED };
                    ID2D1BitmapRenderTarget* brt = nullptr;
                    if (SUCCEEDED(rt->CreateCompatibleRenderTarget(&dip_sz, &px_sz, &pf,
                                                                   D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS_NONE, &brt)) && brt) {
                        ID2D1SolidColorBrush* sbr = nullptr;
                        D2D1_COLOR_F white = d2d_rgba(1.f, 1.f, 1.f, 1.f);
                        if (SUCCEEDED(brt->CreateSolidColorBrush(&white, nullptr, &sbr)) && sbr) {
                            brt->BeginDraw();
                            brt->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
                            D2D1_COLOR_F clr = d2d_rgba(0.f, 0.f, 0.f, 0.f);
                            brt->Clear(&clr);
                            draw_goal_geom_to(brt, sbr, first_end, hit_t, 0.0f, rx0, ry0);
                            if (SUCCEEDED(brt->EndDraw(nullptr, nullptr))) {
                                brt->GetBitmap(&goal_over_bmp[gi]);
                                if (goal_over_bmp[gi]) {
                                    goal_over_key[gi] = gkey;
                                    goal_over_rc[gi]  = d2d_rc(rx0, ry0, rx1, ry1);
                                    goal_over_rebuilds++;
                                }
                            }
                            sbr->Release();
                        }
                        brt->Release();
                    }
                }
            }
            if (goal_over_bmp[gi]) {
                rt->DrawBitmap(goal_over_bmp[gi], &goal_over_rc[gi], 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR, nullptr);
            } else {
                draw_goal_geom_to(rt, brush_solid, first_end, hit_t, 0.0f, 0.0f, 0.0f);
            }
        };

        draw_over_one(true,  net_hit_t_l, net_wave_l);
        draw_over_one(false, net_hit_t_r, net_wave_r);
    }

    IDWriteTextLayout* get_shirt_layout(int slot, const wchar_t* s, bool is_bench) {
        if (slot < 0 || slot >= HD2D_MAX_PLAYERS || !dw_factory || !s || !s[0]) return nullptr;
        uint8_t bm = is_bench ? 1u : 0u;
        if (lay_shirt[slot] && lay_shirt_bench[slot] == bm && wcscmp(lay_shirt_str[slot], s) == 0) {
            return lay_shirt[slot];
        }
        if (lay_shirt[slot]) { lay_shirt[slot]->Release(); lay_shirt[slot] = nullptr; }
        IDWriteTextFormat* fmt = is_bench ? fmt_bench_num : fmt_number;
        if (!fmt) return nullptr;
        wcsncpy(lay_shirt_str[slot], s, 5);
        lay_shirt_str[slot][5] = L'\0';
        lay_shirt_bench[slot] = bm;
        float box = is_bench ? 18.0f : 24.0f;
        dw_factory->CreateTextLayout(lay_shirt_str[slot], static_cast<UINT32>(wcslen(lay_shirt_str[slot])),
                                     fmt, box, box, &lay_shirt[slot]);
        return lay_shirt[slot];
    }

    IDWriteTextLayout* get_name_layout(int slot, const wchar_t* s) {
        if (slot < 0 || slot >= HD2D_MAX_PLAYERS || !dw_factory || !fmt_name || !s || !s[0]) return nullptr;
        if (lay_name[slot] && wcscmp(lay_name_str[slot], s) == 0) {
            return lay_name[slot];
        }
        if (lay_name[slot]) { lay_name[slot]->Release(); lay_name[slot] = nullptr; }
        wcsncpy(lay_name_str[slot], s, 27);
        lay_name_str[slot][27] = L'\0';
        UINT32 nlen = static_cast<UINT32>(wcslen(lay_name_str[slot]));
        dw_factory->CreateTextLayout(lay_name_str[slot], nlen, fmt_name, 116.0f, 16.0f, &lay_name[slot]);
        return lay_name[slot];
    }

    void draw_scuffs(const HD2DPitchGeom& g) {
        for (int i = 0; i < HD2D_MAX_SCUFFS; ++i) {
            if (!scuffs[i].active) continue;
            float fade = 1.0f - (scuffs[i].age_s / 6.5f);
            if (fade <= 0.0f) { scuffs[i].active = false; continue; }
            float sx, sy;
            hd2d_world_to_local(scuffs[i].wx, scuffs[i].wy, g, &sx, &sy);
            float dx = cosf(scuffs[i].angle_rad) * 7.0f;
            float dy = sinf(scuffs[i].angle_rad) * 7.0f;
            D2D1_COLOR_F col = d2d_rgba(0.16f, 0.13f, 0.07f, 0.22f * fade);
            brush_solid->SetColor(&col);
            rt->DrawLine(d2d_pt(sx - dx, sy - dy), d2d_pt(sx + dx, sy + dy), brush_solid, 2.8f, stroke_round);
        }
    }

    static inline float entity_radius(const HD2DPlayerSnap& pl, float base_r) {
        float r = base_r;
        if (pl.kind == HD2D_ENT_LINESMAN || pl.kind == HD2D_ENT_MEDICAL) {
            r = base_r * 0.72f;
        } else if (pl.kind == HD2D_ENT_REFEREE) {
            r = base_r * 0.84f;
        } else if (pl.is_bench) {
            r = base_r * 0.66f;
            if (r < 5.8f) r = 5.8f;
            if (r > 7.8f) r = 7.8f;
            return r;
        }
        if (r < 6.5f) r = 6.5f;
        if (r > 14.5f) r = 14.5f;
        return r;
    }

    // v0.4.1.9: Scale-independent canonical 128-entry GPU Token Sprite Pool!
    // Pre-bakes matte depth disc + trim ring + outer rim + BT.601 shirt number ONCE at canonical 2x
    // fixed radius (r_bake = 12.0 on-pitch / 7.0 bench) and scales via GPU bilinear filtering ->
    // ZERO mid-match or 2nd+ goal token rebuilds even if pitch zoom/bounds shift between highlights!
    static inline float canonical_token_bake_r(bool is_bench) {
        return is_bench ? 6.5f : 9.5f;
    }

    ID2D1Bitmap* get_cached_token_bitmap(int slot, const HD2DPlayerSnap& pl, float /*r_actual*/) {
        if (!rt) return nullptr;
        const float r = canonical_token_bake_r(pl.is_bench != 0u);
        bool is_ref  = (pl.kind == HD2D_ENT_REFEREE);
        bool is_lman = (pl.kind == HD2D_ENT_LINESMAN);
        bool is_med  = (pl.kind == HD2D_ENT_MEDICAL);
        uint32_t pri_u32 = is_ref  ? 0xFF1F2228u
                         : is_lman ? 0xFF232730u
                         : is_med  ? 0xFFF2F5F8u
                                   : pl.primary_argb;
        uint32_t sec_u32 = is_ref  ? 0xFFC4EE38u
                         : is_lman ? 0xFFF5D224u
                         : is_med  ? 0xFFD8282Cu
                                   : pl.secondary_argb;
        uint32_t trim_u32 = (is_ref || is_lman || is_med)
            ? sec_u32
            : hd2d_pick_trim_color(pri_u32, sec_u32);
        uint64_t key = (static_cast<uint64_t>(pri_u32 & 0xFFFFFFu) << 40) ^
                       (static_cast<uint64_t>(trim_u32 & 0xFFFFFFu) << 16) ^
                       (static_cast<uint64_t>(pl.kind) << 12) ^
                       (static_cast<uint64_t>(pl.is_bench) << 10) ^ 0xA5A55A5Au;
        if (pl.kind == HD2D_ENT_PLAYER) {
            for (int c = 0; c < 6 && pl.shirt[c]; ++c) {
                key = (key * 1099511628211ULL) ^ static_cast<uint64_t>(pl.shirt[c]);
            }
            key ^= static_cast<uint64_t>(pl.text_argb & 0xFFFFFFu) * 2654435761ULL;
        }
        if (key == 0u) key = 1u;

        // O(1) LRU pool lookup (128 slots -> ZERO evictions across 10 subs + 5+ goals!)
        int empty_idx = -1;
        int lru_idx   = 0;
        uint32_t lru_min = 0xFFFFFFFFu;
        for (int i = 0; i < HD2D_SPRITE_POOL; ++i) {
            if (tok_pool_key[i] == key && tok_pool_bmp[i]) {
                tok_pool_lru[i] = ++sprite_lru_clock;
                return tok_pool_bmp[i];
            }
            if (empty_idx < 0 && !tok_pool_bmp[i]) empty_idx = i;
            if (tok_pool_lru[i] < lru_min) { lru_min = tok_pool_lru[i]; lru_idx = i; }
        }
        // v0.5.9-fix: Amortized per-frame bake budget (max 8 tokens/frame) eliminates 64-108ms
        // single-frame freezes on match entry & mass substitutions; unbaked slots render cleanly inline!
        if (frame_tok_bakes >= 8) return nullptr;
        frame_tok_bakes++;

        int dst_idx = (empty_idx >= 0) ? empty_idx : lru_idx;
        if (tok_pool_bmp[dst_idx]) {
            tok_pool_bmp[dst_idx]->Release();
            tok_pool_bmp[dst_idx] = nullptr;
            sprite_pool_evictions++;
        }
        tok_pool_key[dst_idx] = 0u;
        tok_pool_lru[dst_idx] = ++sprite_lru_clock;

        // v0.5.9-fix: Bake into persistent reusable 64x64 scratch_tok_brt + GPU CopyFromBitmap ->
        // ZERO CreateCompatibleRenderTarget / CreateRadialGradientBrush allocations mid-match!
        float half_dip = r + 2.0f;
        float dip_w    = half_dip * 2.0f;
        uint32_t px_w  = static_cast<uint32_t>(ceilf(dip_w * 2.0f));
        if (px_w < 24u) px_w = 24u;
        if (px_w > 64u) px_w = 64u;
        D2D1_PIXEL_FORMAT pf{ DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED };

        if (!scratch_tok_brt || !scratch_tok_br || !scratch_tok_bmp) return nullptr;
        ID2D1BitmapRenderTarget* brt = scratch_tok_brt;
        ID2D1SolidColorBrush* br     = scratch_tok_br;
        ID2D1RadialGradientBrush* hi = scratch_tok_hi;
        if (!is_med && hi) {
            hi->SetCenter(d2d_pt(half_dip, half_dip));
            hi->SetGradientOriginOffset(d2d_pt(-r * 0.28f, -r * 0.32f));
            hi->SetRadiusX(r);
            hi->SetRadiusY(r);
        }

        brt->BeginDraw();
        brt->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        brt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
        D2D1_COLOR_F clr = d2d_rgba(0.f, 0.f, 0.f, 0.f);
        brt->Clear(&clr);

        D2D1_COLOR_F col_pri  = d2d_argb(pri_u32,  1.0f);
        D2D1_COLOR_F col_trim = d2d_argb(trim_u32, 0.97f);
        D2D1_ELLIPSE body     = d2d_el(half_dip, half_dip, r, r);
        br->SetColor(&col_pri);
        brt->FillEllipse(&body, br);

        if (is_med) {
            br->SetColor(&col_trim);
            brt->DrawLine(d2d_pt(half_dip - r * 0.48f, half_dip), d2d_pt(half_dip + r * 0.48f, half_dip), br, 1.9f, nullptr);
            brt->DrawLine(d2d_pt(half_dip, half_dip - r * 0.48f), d2d_pt(half_dip, half_dip + r * 0.48f), br, 1.9f, nullptr);
        } else if (hi) {
            brt->FillEllipse(&body, hi);
        }
        if (!is_med) {
            D2D1_ELLIPSE trim_el = d2d_el(half_dip, half_dip, r - 1.15f, r - 1.15f);
            br->SetColor(&col_trim);
            brt->DrawEllipse(&trim_el, br, pl.is_bench ? 1.05f : 1.50f, nullptr);
        }
        D2D1_COLOR_F rim_dark = d2d_rgba(0.05f, 0.07f, 0.08f, 0.90f);
        br->SetColor(&rim_dark);
        brt->DrawEllipse(&body, br, pl.is_bench ? 1.05f : 1.25f, nullptr);

        if (is_ref) {
            br->SetColor(&col_trim);
            D2D1_ELLIPSE rdot = d2d_el(half_dip, half_dip, r * 0.24f, r * 0.24f);
            brt->FillEllipse(&rdot, br);
        } else if (pl.kind == HD2D_ENT_PLAYER && pl.shirt[0] != L'\0') {
            bool bench = (pl.is_bench != 0u);
            IDWriteTextLayout* sl = get_shirt_layout((slot >= 0 && slot < HD2D_MAX_PLAYERS) ? slot : 0, pl.shirt, bench);
            if (sl) {
                uint32_t fill_u32 = 0xFFFFFFFFu, out_u32 = 0xA8060A0Du;
                hd2d_pick_number_colors(pl.primary_argb, pl.text_argb, &fill_u32, &out_u32);
                D2D1_COLOR_F col_txt = d2d_argb(fill_u32, 1.0f);
                float out_a = static_cast<float>((out_u32 >> 24) & 0xFFu) / 255.0f;
                D2D1_COLOR_F col_out = d2d_argb(out_u32, out_a);
                float half_b = bench ? 9.0f : 12.0f;
                float ox = half_dip - half_b;
                float oy = half_dip - half_b - (bench ? 0.25f : 0.45f);
                if (!bench) {
                    br->SetColor(&col_out);
                    brt->DrawTextLayout(d2d_pt(ox + 0.65f, oy + 0.65f), sl, br, D2D1_DRAW_TEXT_OPTIONS_NO_SNAP);
                }
                br->SetColor(&col_txt);
                brt->DrawTextLayout(d2d_pt(ox, oy), sl, br, D2D1_DRAW_TEXT_OPTIONS_NO_SNAP);
            }
        }

        if (SUCCEEDED(brt->EndDraw(nullptr, nullptr))) {
            D2D1_BITMAP_PROPERTIES bp{};
            bp.pixelFormat = pf;
            brt->GetDpi(&bp.dpiX, &bp.dpiY);
            D2D1_SIZE_U bsz{ px_w, px_w };
            ID2D1Bitmap* dst_b = nullptr;
            if (SUCCEEDED(rt->CreateBitmap(bsz, nullptr, 0, &bp, &dst_b)) && dst_b) {
                D2D1_POINT_2U dpt{ 0u, 0u };
                D2D1_RECT_U   src{ 0u, 0u, px_w, px_w };
                if (SUCCEEDED(dst_b->CopyFromBitmap(&dpt, scratch_tok_bmp, &src))) {
                    tok_pool_bmp[dst_idx] = dst_b;
                    tok_pool_key[dst_idx] = key;
                    tok_rebuilds++;
                } else {
                    dst_b->Release();
                }
            }
        }
        return tok_pool_bmp[dst_idx];
    }

    // v0.4.1.5: Pre-baked 12x12 anti-aliased rim facing pointer bead (8-entry trim-color pool)
    // Eliminates 44 per-frame PER_PRIMITIVE AA DrawLine tessellations for on-pitch player facing pointers!
    ID2D1Bitmap* get_cached_ptr_bead(uint32_t trim_u32) {
        if (!rt) return nullptr;
        uint32_t key = (trim_u32 & 0xFFFFFFu) | 0x01000000u;
        int empty_i = -1;
        for (int i = 0; i < 8; ++i) {
            if (ptr_bead_key[i] == key && ptr_bead_bmp[i]) return ptr_bead_bmp[i];
            if (empty_i < 0 && !ptr_bead_bmp[i]) empty_i = i;
        }
        int dst = (empty_i >= 0) ? empty_i : (ptr_bead_next++ & 7);
        if (ptr_bead_bmp[dst]) { ptr_bead_bmp[dst]->Release(); ptr_bead_bmp[dst] = nullptr; }
        ptr_bead_key[dst] = 0u;
        D2D1_SIZE_F dip_sz{ 8.0f, 8.0f };
        D2D1_SIZE_U px_sz{ 16u, 16u };
        D2D1_PIXEL_FORMAT pf{ DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED };
        ID2D1BitmapRenderTarget* brt = nullptr;
        if (FAILED(rt->CreateCompatibleRenderTarget(&dip_sz, &px_sz, &pf,
                                                    D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS_NONE, &brt)) || !brt) {
            return nullptr;
        }
        ID2D1SolidColorBrush* sbr = nullptr;
        D2D1_COLOR_F white = d2d_rgba(1.f, 1.f, 1.f, 1.f);
        if (SUCCEEDED(brt->CreateSolidColorBrush(&white, nullptr, &sbr)) && sbr) {
            brt->BeginDraw();
            brt->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
            D2D1_COLOR_F clr = d2d_rgba(0.f, 0.f, 0.f, 0.f);
            brt->Clear(&clr);
            D2D1_COLOR_F p_edge = d2d_rgba(0.04f, 0.06f, 0.07f, 0.90f);
            D2D1_COLOR_F p_trim = d2d_argb(trim_u32, 0.98f);
            D2D1_ELLIPSE eo = d2d_el(4.0f, 4.0f, 2.75f, 2.75f);
            D2D1_ELLIPSE ei = d2d_el(4.0f, 4.0f, 1.75f, 1.75f);
            sbr->SetColor(&p_edge); brt->FillEllipse(&eo, sbr);
            sbr->SetColor(&p_trim); brt->FillEllipse(&ei, sbr);
            if (SUCCEEDED(brt->EndDraw(nullptr, nullptr))) {
                brt->GetBitmap(&ptr_bead_bmp[dst]);
                if (ptr_bead_bmp[dst]) ptr_bead_key[dst] = key;
            }
            sbr->Release();
        }
        brt->Release();
        return ptr_bead_bmp[dst];
    }

    // Pass B1: Matte broadcast halos, status rings & linesman flags (solid-brush batch; ZERO DrawLine per player!)
    void draw_player_decor_pre(const HD2DPlayerSnap& pl, float px, float py,
                               float angle_deg, float base_r, bool is_carrier) {
        bool is_lman = (pl.kind == HD2D_ENT_LINESMAN);
        float r = entity_radius(pl, base_r);

        if (is_carrier && !pl.is_bench && pl.kind == HD2D_ENT_PLAYER) {
            float hr = r * 1.48f;
            D2D1_ELLIPSE he = d2d_el(px, py, hr, hr);
            D2D1_COLOR_F h_fill = d2d_rgba(0.95f, 0.96f, 0.88f, 0.13f);
            D2D1_COLOR_F h_ring = d2d_rgba(0.96f, 0.97f, 0.90f, 0.36f);
            brush_solid->SetColor(&h_fill);
            rt->FillEllipse(&he, brush_solid);
            brush_solid->SetColor(&h_ring);
            rt->DrawEllipse(&he, brush_solid, 1.0f, nullptr);
        }

        if (!pl.is_bench && pl.kind == HD2D_ENT_PLAYER) {
            if (pl.flags & 0x80u) {
                D2D1_COLOR_F sel = d2d_rgba(0.32f, 0.86f, 0.98f, 0.72f);
                brush_solid->SetColor(&sel);
                D2D1_ELLIPSE he = d2d_el(px, py, r + 2.4f, r + 2.4f);
                rt->DrawEllipse(&he, brush_solid, 1.45f, nullptr);
            } else if (pl.flags & 0x02u) {
                D2D1_COLOR_F yc = d2d_rgba(0.98f, 0.84f, 0.14f, 0.86f);
                brush_solid->SetColor(&yc);
                D2D1_ELLIPSE he = d2d_el(px, py, r + 2.1f, r + 2.1f);
                rt->DrawEllipse(&he, brush_solid, 1.45f, nullptr);
            } else if (pl.flags & 0x04u) {
                D2D1_COLOR_F rc_col = d2d_rgba(0.94f, 0.22f, 0.20f, 0.86f);
                brush_solid->SetColor(&rc_col);
                D2D1_ELLIPSE he = d2d_el(px, py, r + 2.1f, r + 2.1f);
                rt->DrawEllipse(&he, brush_solid, 1.45f, nullptr);
            }
        }

        if (is_lman) {
            float rad = angle_deg * (3.14159265f / 180.0f);
            float fx0 = px + cosf(rad) * (r * 0.65f);
            float fy0 = py + sinf(rad) * (r * 0.65f);
            float fx1 = px + cosf(rad - 0.28f) * (r * 1.72f);
            float fy1 = py + sinf(rad - 0.28f) * (r * 1.72f);
            D2D1_COLOR_F flg = d2d_rgba(0.96f, 0.36f, 0.14f, 0.94f);
            brush_solid->SetColor(&flg);
            rt->DrawLine(d2d_pt(fx0, fy0), d2d_pt(fx1, fy1), brush_solid, 1.85f, nullptr);
        }
    }

    // Pass B2: Single GPU DrawBitmap batch of rim facing bead + pre-baked matte disc & shirt number!
    void draw_player_disc_sprite(int slot, const HD2DPlayerSnap& pl, float px, float py, float angle_deg, float base_r) {
        float r = entity_radius(pl, base_r);
        bool is_ref  = (pl.kind == HD2D_ENT_REFEREE);
        bool is_lman = (pl.kind == HD2D_ENT_LINESMAN);
        bool is_med  = (pl.kind == HD2D_ENT_MEDICAL);
        if (g_hd2d_cfg.dir_indicator && !pl.is_bench && !is_med) {
            uint32_t pri_u32 = is_ref ? 0xFF1F2228u : is_lman ? 0xFF232730u : pl.primary_argb;
            uint32_t sec_u32 = is_ref ? 0xFFC4EE38u : is_lman ? 0xFFF5D224u : pl.secondary_argb;
            uint32_t trim_u32 = (is_ref || is_lman) ? sec_u32 : hd2d_pick_trim_color(pri_u32, sec_u32);
            ID2D1Bitmap* pb = get_cached_ptr_bead(trim_u32);
            if (pb) {
                float rad = angle_deg * (3.14159265f / 180.0f);
                float tx = px + sinf(rad) * (r * 1.12f);
                float ty = py - cosf(rad) * (r * 1.12f);
                D2D1_RECT_F pdst = d2d_rc(tx - 4.0f, ty - 4.0f, tx + 4.0f, ty + 4.0f);
                rt->DrawBitmap(pb, &pdst, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR, nullptr);
            }
        }
        ID2D1Bitmap* tok = get_cached_token_bitmap(slot, pl, r);
        if (tok) {
            float rb = canonical_token_bake_r(pl.is_bench != 0u);
            float hd = r * ((rb + 2.0f) / rb);
            D2D1_RECT_F dst = d2d_rc(px - hd, py - hd, px + hd, py + hd);
            rt->DrawBitmap(tok, &dst, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR, nullptr);
        } else {
            uint32_t pri_u32 = is_ref ? 0xFF1F2228u : is_lman ? 0xFF232730u : is_med ? 0xFFF2F5F8u : pl.primary_argb;
            D2D1_COLOR_F col_pri = d2d_argb(pri_u32, 1.0f);
            D2D1_ELLIPSE body = d2d_el(px, py, r, r);
            brush_solid->SetColor(&col_pri);
            rt->FillEllipse(&body, brush_solid);
            draw_player_shirt_number(slot, pl, px, py);
        }
    }

    // Optically centered, BT.601 auto-contrasted broadcast jersey number with crisp hairline outline
    void draw_player_shirt_number(int slot, const HD2DPlayerSnap& pl, float px, float py) {
        if (pl.kind != HD2D_ENT_PLAYER || pl.shirt[0] == L'\0') return;
        bool bench = (pl.is_bench != 0u);
        IDWriteTextLayout* sl = get_shirt_layout(slot, pl.shirt, bench);
        if (!sl) return;

        uint32_t fill_u32 = 0xFFFFFFFFu, out_u32 = 0xA8060A0Du;
        hd2d_pick_number_colors(pl.primary_argb, pl.text_argb, &fill_u32, &out_u32);
        D2D1_COLOR_F col_txt = d2d_argb(fill_u32, 1.0f);
        float out_a = static_cast<float>((out_u32 >> 24) & 0xFFu) / 255.0f;
        D2D1_COLOR_F col_out = d2d_argb(out_u32, out_a);

        float half = bench ? 9.0f : 12.0f;
        float ox = px - half;
        float oy = py - half - (bench ? 0.25f : 0.45f);
        if (!bench) {
            brush_solid->SetColor(&col_out);
            rt->DrawTextLayout(d2d_pt(ox + 0.65f, oy + 0.65f), sl, brush_solid, D2D1_DRAW_TEXT_OPTIONS_NO_SNAP);
        }
        brush_solid->SetColor(&col_txt);
        rt->DrawTextLayout(d2d_pt(ox, oy), sl, brush_solid, D2D1_DRAW_TEXT_OPTIONS_NO_SNAP);
    }

    // v0.4.1.5: Pre-bake player surname + dark drop-shadow ONCE into a key-addressed 64-entry GPU sprite pool
    // -> replaces 44 per-frame DirectWrite DrawTextLayout calls with 22 single-blit DrawBitmap calls!
    ID2D1Bitmap* get_cached_name_bitmap(int slot, const wchar_t* s, bool highlighted) {
        if (!rt || !dw_factory || !fmt_name || !s || !s[0]) return nullptr;
        uint64_t key = highlighted ? 0xCBF29CE484222325ULL : 0x84222325CBF29CE4ULL;
        for (int c = 0; c < 27 && s[c]; ++c) {
            key = (key ^ static_cast<uint64_t>(s[c])) * 1099511628211ULL;
        }
        if (key == 0u) key = 1u;

        int empty_idx = -1;
        int lru_idx   = 0;
        uint32_t lru_min = 0xFFFFFFFFu;
        for (int i = 0; i < HD2D_SPRITE_POOL; ++i) {
            if (name_pool_key[i] == key && name_pool_bmp[i]) {
                name_pool_lru[i] = ++sprite_lru_clock;
                return name_pool_bmp[i];
            }
            if (empty_idx < 0 && !name_pool_bmp[i]) empty_idx = i;
            if (name_pool_lru[i] < lru_min) { lru_min = name_pool_lru[i]; lru_idx = i; }
        }
        // v0.5.9-fix: Amortized per-frame bake cap + persistent scratch_name_brt ->
        // ZERO CreateCompatibleRenderTarget calls when ball-carrier or substitute names appear!
        if (frame_name_bakes >= 8) return nullptr;
        frame_name_bakes++;

        int dst_idx = (empty_idx >= 0) ? empty_idx : lru_idx;
        if (name_pool_bmp[dst_idx]) {
            name_pool_bmp[dst_idx]->Release();
            name_pool_bmp[dst_idx] = nullptr;
            sprite_pool_evictions++;
        }
        name_pool_key[dst_idx] = 0u;
        name_pool_lru[dst_idx] = ++sprite_lru_clock;

        IDWriteTextLayout* nl = get_name_layout((slot >= 0 && slot < HD2D_MAX_PLAYERS) ? slot : 0, s);
        if (!nl || !scratch_name_brt || !scratch_name_br || !scratch_name_bmp) return nullptr;

        D2D1_PIXEL_FORMAT pf{ DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED };
        ID2D1BitmapRenderTarget* brt = scratch_name_brt;
        ID2D1SolidColorBrush* br     = scratch_name_br;

        brt->BeginDraw();
        brt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
        D2D1_COLOR_F clr = d2d_rgba(0.f, 0.f, 0.f, 0.f);
        brt->Clear(&clr);

        D2D1_COLOR_F sh_col = d2d_rgba(0.02f, 0.04f, 0.05f, 0.88f);
        br->SetColor(&sh_col);
        brt->DrawTextLayout(d2d_pt(1.9f, 1.9f), nl, br, D2D1_DRAW_TEXT_OPTIONS_NO_SNAP);

        D2D1_COLOR_F nm_col = highlighted ? d2d_rgba(0.99f, 0.97f, 0.84f, 0.98f)
                                          : d2d_rgba(0.94f, 0.97f, 0.95f, 0.91f);
        br->SetColor(&nm_col);
        brt->DrawTextLayout(d2d_pt(1.0f, 1.0f), nl, br, D2D1_DRAW_TEXT_OPTIONS_NO_SNAP);

        if (SUCCEEDED(brt->EndDraw(nullptr, nullptr))) {
            D2D1_BITMAP_PROPERTIES bp{};
            bp.pixelFormat = pf;
            brt->GetDpi(&bp.dpiX, &bp.dpiY);
            D2D1_SIZE_U bsz{ 118u, 18u };
            ID2D1Bitmap* dst_b = nullptr;
            if (SUCCEEDED(rt->CreateBitmap(bsz, nullptr, 0, &bp, &dst_b)) && dst_b) {
                D2D1_POINT_2U dpt{ 0u, 0u };
                D2D1_RECT_U   src{ 0u, 0u, 118u, 18u };
                if (SUCCEEDED(dst_b->CopyFromBitmap(&dpt, scratch_name_bmp, &src))) {
                    name_pool_bmp[dst_idx] = dst_b;
                    name_pool_key[dst_idx] = key;
                    name_rebuilds++;
                } else {
                    dst_b->Release();
                }
            }
        }
        return name_pool_bmp[dst_idx];
    }

    // Floating crisp DirectWrite surname with tight dark drop-shadow (ZERO rectangular boxes!)
    void draw_player_surname(int slot, const HD2DPlayerSnap& pl, float px, float py, float base_r, bool highlighted) {
        if (pl.kind != HD2D_ENT_PLAYER || pl.is_bench || pl.surname[0] == L'\0') return;
        float r = entity_radius(pl, base_r);
        float ny = py + r + 1.8f;

        ID2D1Bitmap* nb = get_cached_name_bitmap(slot, pl.surname, highlighted);
        if (nb) {
            float ox = floorf(px - 59.0f + 0.5f);
            float oy = floorf(ny - 1.0f + 0.5f);
            D2D1_RECT_F dst = d2d_rc(ox, oy, ox + 118.0f, oy + 18.0f);
            rt->DrawBitmap(nb, &dst, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR, nullptr);
            return;
        }
        IDWriteTextLayout* nl = get_name_layout(slot, pl.surname);
        if (!nl) return;
        D2D1_COLOR_F sh_col = d2d_rgba(0.02f, 0.04f, 0.05f, 0.88f);
        brush_solid->SetColor(&sh_col);
        rt->DrawTextLayout(d2d_pt(px - 57.1f, ny + 0.9f), nl, brush_solid, D2D1_DRAW_TEXT_OPTIONS_NO_SNAP);
        D2D1_COLOR_F nm_col = highlighted ? d2d_rgba(0.99f, 0.97f, 0.84f, 0.98f)
                                          : d2d_rgba(0.94f, 0.97f, 0.95f, 0.91f);
        brush_solid->SetColor(&nm_col);
        rt->DrawTextLayout(d2d_pt(px - 58.0f, ny), nl, brush_solid, D2D1_DRAW_TEXT_OPTIONS_NO_SNAP);
    }

    // v0.4.1.9: Pure testable broadcast football base radius (~18% sleeker than v0.4.1.8)
    static inline float hd2d_ball_base_radius_pure(int ball_px) {
        float base_r = (ball_px > 4) ? (static_cast<float>(ball_px) * 0.46f) : 3.45f;
        if (base_r < 3.1f) base_r = 3.1f;
        if (base_r > 5.8f) base_r = 5.8f;
        return base_r;
    }

    void draw_ball(const HD2DBallSnap& ball, float bx, float by, float bz,
                   const HD2DPitchGeom& g, bool fast_ball) {
        float base_r = hd2d_ball_base_radius_pure(g.ball_px);

        float br = base_r, sdx = 1.8f, sdy = 2.2f, salpha = 0.40f;
        hd2d_ball_z_metrics(bz, base_r, g.scale, &br, &sdx, &sdy, &salpha);

        // Optional ball trail (STRICTLY OFF by default in v59; ultra-delicate if enabled via INI)
        if (g_hd2d_cfg.ball_trail) {
            for (int i = 0; i < HD2D_BALL_TRAIL_LEN; ++i) {
                const auto& tn = trail[i];
                if (tn.age_s >= 0.18f || tn.r <= 0.5f) continue;
                float f = 1.0f - (tn.age_s / 0.18f);
                D2D1_COLOR_F tc = d2d_rgba(0.94f, 0.97f, 0.98f, 0.20f * f * f);
                brush_solid->SetColor(&tc);
                D2D1_ELLIPSE te = d2d_el(tn.x, tn.y, tn.r * (0.42f + 0.40f * f), tn.r * (0.42f + 0.40f * f));
                rt->FillEllipse(&te, brush_solid);
            }
        }

        // Ground shadow proportional to ball height Z (batched GPU shadow sprite!)
        if (g_hd2d_cfg.shadows) {
            float sr = base_r * (1.05f + bz * 0.24f);
            float rx = sr * 1.24f, ry = sr * 1.04f;
            float scx = bx + sdx, scy = by + sdy;
            if (bmp_shadow_sprite) {
                D2D1_RECT_F sdst = d2d_rc(scx - rx, scy - ry, scx + rx, scy + ry);
                float op = salpha * 1.85f;
                if (op > 1.0f) op = 1.0f;
                rt->DrawBitmap(bmp_shadow_sprite, &sdst, op, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR, nullptr);
            } else if (brush_shadow) {
                brush_shadow->SetCenter(d2d_pt(scx, scy));
                brush_shadow->SetRadiusX(rx);
                brush_shadow->SetRadiusY(ry);
                brush_shadow->SetOpacity(salpha * 1.85f);
                D2D1_ELLIPSE se = d2d_el(scx, scy, rx, ry);
                rt->FillEllipse(&se, brush_shadow);
            }
        }

        bool is_snow = (g.wx_mode == HD2D_WX_SNOW_LIGHT || g.wx_mode == HD2D_WX_SNOW_HEAVY);
        D2D1_COLOR_F bcol = is_snow ? d2d_rgba(0.98f, 0.48f, 0.10f, 1.0f)
                                    : d2d_rgba(0.98f, 0.99f, 0.99f, 1.0f);
        D2D1_ELLIPSE be = d2d_el(bx, by, br, br);
        brush_solid->SetColor(&bcol);
        rt->FillEllipse(&be, brush_solid);

        // Crisp high-readability classic football pentagon pattern at small radii
        D2D1_COLOR_F pcol = is_snow ? d2d_rgba(0.26f, 0.13f, 0.05f, 0.78f)
                                    : d2d_rgba(0.11f, 0.14f, 0.17f, 0.88f);
        brush_solid->SetColor(&pcol);
        D2D1_ELLIPSE cp = d2d_el(bx + cosf(ball_spin_rad) * br * 0.16f,
                                 by + sinf(ball_spin_rad) * br * 0.16f,
                                 br * 0.35f, br * 0.35f);
        rt->FillEllipse(&cp, brush_solid);
        for (int k = 0; k < 3; ++k) {
            float a = ball_spin_rad + static_cast<float>(k) * 2.094395f;
            D2D1_ELLIPSE sp = d2d_el(bx + cosf(a) * br * 0.74f, by + sinf(a) * br * 0.74f, br * 0.22f, br * 0.22f);
            rt->FillEllipse(&sp, brush_solid);
        }

        D2D1_COLOR_F spec = d2d_rgba(1.0f, 1.0f, 1.0f, 0.62f);
        brush_solid->SetColor(&spec);
        D2D1_ELLIPSE spc = d2d_el(bx - br * 0.30f, by - br * 0.30f, br * 0.22f, br * 0.18f);
        rt->FillEllipse(&spc, brush_solid);

        D2D1_COLOR_F b_rim = fast_ball ? d2d_rgba(0.04f, 0.06f, 0.08f, 0.96f)
                                       : d2d_rgba(0.07f, 0.09f, 0.11f, 0.92f);
        brush_solid->SetColor(&b_rim);
        rt->DrawEllipse(&be, brush_solid, 1.05f, nullptr);
        (void)ball;
    }

    // v0.4.1.5: Pre-baked seamless 256x256 GPU weather tile + wrapped ID2D1BitmapBrush!
    // Replaces 65-115 per-frame DrawLine / FillEllipse calls with 1 SINGLE GPU FillRectangle!
    void ensure_weather_tile(uint8_t mode) {
        if (wx_tile_brush && wx_tile_mode == mode) return;
        if (wx_tile_brush) { wx_tile_brush->Release(); wx_tile_brush = nullptr; }
        if (wx_tile_bmp)   { wx_tile_bmp->Release();   wx_tile_bmp   = nullptr; }
        wx_tile_mode = 0u;
        if (!rt) return;

        bool is_rain_l = (mode == HD2D_WX_RAIN_LIGHT);
        bool is_rain_h = (mode == HD2D_WX_RAIN_HEAVY);
        bool is_snow_h = (mode == HD2D_WX_SNOW_HEAVY);
        constexpr float T = 256.0f;
        D2D1_SIZE_F dip_sz{ T, T };
        D2D1_SIZE_U px_sz{ 256u, 256u };
        D2D1_PIXEL_FORMAT pf{ DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED };
        ID2D1BitmapRenderTarget* brt = nullptr;
        if (FAILED(rt->CreateCompatibleRenderTarget(&dip_sz, &px_sz, &pf,
                                                    D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS_NONE, &brt)) || !brt) {
            return;
        }
        ID2D1SolidColorBrush* sbr = nullptr;
        D2D1_COLOR_F white = d2d_rgba(1.f, 1.f, 1.f, 1.f);
        if (SUCCEEDED(brt->CreateSolidColorBrush(&white, nullptr, &sbr)) && sbr) {
            brt->BeginDraw();
            D2D1_COLOR_F clr = d2d_rgba(0.f, 0.f, 0.f, 0.f);
            brt->Clear(&clr);
            if (is_rain_l || is_rain_h) {
                brt->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
                D2D1_COLOR_F rcol = d2d_rgba(0.80f, 0.90f, 0.98f, is_rain_h ? 0.22f : 0.14f);
                sbr->SetColor(&rcol);
                int cnt = is_rain_h ? 34 : 20;
                for (int i = 0; i < cnt; ++i) {
                    uint32_t h1 = hd2d_hash32(0x13579BDFu + static_cast<uint32_t>(i) * 2654435761u);
                    uint32_t h2 = hd2d_hash32(0x2468ACE0u + static_cast<uint32_t>(i) * 2246822519u);
                    float x = static_cast<float>(h1 & 0xFFu);
                    float y = static_cast<float>(h2 & 0xFFu);
                    float len = 10.0f + static_cast<float>((h1 >> 8) & 7u);
                    float dx = len * 0.26f, dy = len;
                    for (int ox = -1; ox <= 0; ++ox) {
                        for (int oy = -1; oy <= 0; ++oy) {
                            float px = x + static_cast<float>(ox) * T;
                            float py = y + static_cast<float>(oy) * T;
                            if (px + dx >= 0.f && px <= T && py + dy >= 0.f && py <= T) {
                                brt->DrawLine(d2d_pt(px, py), d2d_pt(px + dx, py + dy), sbr, 1.0f, nullptr);
                            }
                        }
                    }
                }
            } else {
                brt->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
                D2D1_COLOR_F scol = d2d_rgba(0.96f, 0.98f, 1.00f, is_snow_h ? 0.44f : 0.34f);
                sbr->SetColor(&scol);
                int cnt = is_snow_h ? 26 : 15;
                for (int i = 0; i < cnt; ++i) {
                    uint32_t h1 = hd2d_hash32(0x517CC1B7u + static_cast<uint32_t>(i) * 2654435761u);
                    uint32_t h2 = hd2d_hash32(0x9E3779B9u + static_cast<uint32_t>(i) * 2246822519u);
                    float x = static_cast<float>(h1 & 0xFFu);
                    float y = static_cast<float>(h2 & 0xFFu);
                    float rad = 1.3f + static_cast<float>((h1 >> 8) & 3u) * 0.32f;
                    D2D1_ELLIPSE fe = d2d_el(x, y, rad, rad);
                    brt->FillEllipse(&fe, sbr);
                }
            }
            if (SUCCEEDED(brt->EndDraw(nullptr, nullptr))) {
                brt->GetBitmap(&wx_tile_bmp);
                if (wx_tile_bmp) {
                    D2D1_BITMAP_BRUSH_PROPERTIES bbp{};
                    bbp.extendModeX       = D2D1_EXTEND_MODE_WRAP;
                    bbp.extendModeY       = D2D1_EXTEND_MODE_WRAP;
                    bbp.interpolationMode = D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR;
                    if (SUCCEEDED(rt->CreateBitmapBrush(wx_tile_bmp, &bbp, nullptr, &wx_tile_brush)) && wx_tile_brush) {
                        wx_tile_mode = mode;
                    }
                }
            }
            sbr->Release();
        }
        brt->Release();
    }

    void draw_weather_overlay(const HD2DPitchGeom& g, float dt_s) {
        (void)dt_s;
        if (!g_hd2d_cfg.weather) return;
        bool is_rain_l = (g.wx_mode == HD2D_WX_RAIN_LIGHT);
        bool is_rain_h = (g.wx_mode == HD2D_WX_RAIN_HEAVY);
        bool is_snow_l = (g.wx_mode == HD2D_WX_SNOW_LIGHT);
        bool is_snow_h = (g.wx_mode == HD2D_WX_SNOW_HEAVY);
        if (!is_rain_l && !is_rain_h && !is_snow_l && !is_snow_h) return;

        ensure_weather_tile(g.wx_mode);
        if (!wx_tile_brush) return;

        float vx = (is_rain_l || is_rain_h) ? (is_rain_h ? 118.0f : 86.0f) : (sinf(anim_time_s * 1.4f) * 18.0f);
        float vy = (is_rain_l || is_rain_h) ? (is_rain_h ? 440.0f : 320.0f) : (is_snow_h ? 48.0f : 34.0f);
        float ox = fmodf(anim_time_s * vx, 256.0f);
        float oy = fmodf(anim_time_s * vy, 256.0f);
        D2D1_MATRIX_3X2_F m{ 1.f, 0.f, 0.f, 1.f, ox, oy };
        wx_tile_brush->SetTransform(&m);
        D2D1_RECT_F full_rc = d2d_rc(0.f, 0.f, static_cast<float>(rt_w), static_cast<float>(rt_h));
        rt->FillRectangle(&full_rc, wx_tile_brush);
    }

    // Compact decorative-informational stadium occupancy & arena-scale micro-dots indicator
    // v0.4.1.5: Baked ONCE per match into lay_crowd_bmp -> 1 GPU DrawBitmap call/frame instead of 42 ellipses + text!
    void draw_crowd_dots(const HD2DPitchGeom& g) {
        if (!g_hd2d_cfg.crowd_dots || !g.crowd_valid) return;
        int total_dots = 0, filled_dots = 0, pct = 0;
        if (!hd2d_compute_crowd_dots(g.attendance, g.stadium_cap, &total_dots, &filled_dots, &pct)) return;
        if (total_dots <= 0 || rt_w < 340u || rt_h < 180u) return;

        uint64_t ckey = (static_cast<uint64_t>(static_cast<uint32_t>(g.attendance)) << 32) ^
                        (static_cast<uint64_t>(static_cast<uint32_t>(g.stadium_cap)) << 4) ^
                        static_cast<uint64_t>(g_hd2d_cfg.surroundings_mode & 0xFu);
        if (!lay_crowd_bmp || lay_crowd_key != ckey) {
            if (lay_crowd_bmp) { lay_crowd_bmp->Release(); lay_crowd_bmp = nullptr; }
            lay_crowd_key = 0u;

            wchar_t txt[64] = {};
            bool has_txt = false;
            if (fmt_crowd) {
                auto fmt_num = [](int32_t v, wchar_t* dst, size_t n) {
                    if (v >= 1000) swprintf(dst, n, L"%d %03d", v / 1000, v % 1000);
                    else           swprintf(dst, n, L"%d", v);
                };
                wchar_t s_att[20], s_cap[20];
                fmt_num(g.stadium_cap, s_cap, 20);
                if (g.attendance > 0) {
                    fmt_num(g.attendance, s_att, 20);
                    swprintf(txt, 64, L"%ls / %ls (%d%%)", s_att, s_cap, pct);
                } else {
                    swprintf(txt, 64, L"%ls", s_cap);
                }
                has_txt = true;
            }
            float dot_r  = 2.45f;
            float step_x = 7.2f;
            float txt_w  = has_txt ? (static_cast<float>(wcslen(txt)) * 5.6f + 10.0f) : 0.0f;
            float dots_w = static_cast<float>(total_dots - 1) * step_x + dot_r * 2.0f;
            float pw     = txt_w + dots_w + 22.0f;
            float ph     = 20.0f;
            D2D1_SIZE_F dip_sz{ pw, ph };
            D2D1_SIZE_U px_sz{ static_cast<uint32_t>(ceilf(pw)), static_cast<uint32_t>(ceilf(ph)) };
            D2D1_PIXEL_FORMAT pf{ DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED };
            ID2D1BitmapRenderTarget* brt = nullptr;
            if (SUCCEEDED(rt->CreateCompatibleRenderTarget(&dip_sz, &px_sz, &pf,
                                                           D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS_NONE, &brt)) && brt) {
                ID2D1SolidColorBrush* br = nullptr;
                D2D1_COLOR_F white = d2d_rgba(1.f, 1.f, 1.f, 1.f);
                if (SUCCEEDED(brt->CreateSolidColorBrush(&white, nullptr, &br)) && br) {
                    brt->BeginDraw();
                    brt->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
                    brt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
                    D2D1_COLOR_F clr = d2d_rgba(0.f, 0.f, 0.f, 0.f);
                    brt->Clear(&clr);

                    float cy = ph * 0.5f;
                    D2D1_ROUNDED_RECT pill{ d2d_rc(1.0f, cy - 8.0f, pw - 1.0f, cy + 8.0f), 4.0f, 4.0f };
                    D2D1_COLOR_F pbg  = d2d_rgba(0.05f, 0.07f, 0.08f, (g_hd2d_cfg.surroundings_mode >= 2) ? 0.64f : 0.42f);
                    D2D1_COLOR_F pbrd = d2d_rgba(0.75f, 0.80f, 0.82f, 0.16f);
                    br->SetColor(&pbg);
                    brt->FillRoundedRectangle(&pill, br);
                    br->SetColor(&pbrd);
                    brt->DrawRoundedRectangle(&pill, br, 0.75f, nullptr);

                    float start_x = pw - 7.0f - static_cast<float>(total_dots - 1) * step_x - dot_r;
                    D2D1_COLOR_F col_fill = (pct >= 85) ? d2d_rgba(0.94f, 0.78f, 0.34f, 0.92f)
                                          : (pct >= 50) ? d2d_rgba(0.46f, 0.86f, 0.56f, 0.90f)
                                                        : d2d_rgba(0.74f, 0.84f, 0.90f, 0.84f);
                    D2D1_COLOR_F col_edge = d2d_rgba(0.04f, 0.07f, 0.05f, 0.78f);
                    D2D1_COLOR_F col_empf = d2d_rgba(0.08f, 0.11f, 0.10f, 0.36f);
                    D2D1_COLOR_F col_empe = d2d_rgba(0.84f, 0.90f, 0.86f, 0.34f);

                    for (int i = 0; i < total_dots; ++i) {
                        float cx = start_x + static_cast<float>(i) * step_x;
                        D2D1_ELLIPSE e = d2d_el(cx, cy, dot_r, dot_r);
                        if (i < filled_dots) {
                            br->SetColor(&col_fill); brt->FillEllipse(&e, br);
                            br->SetColor(&col_edge); brt->DrawEllipse(&e, br, 0.80f, nullptr);
                        } else {
                            br->SetColor(&col_empf); brt->FillEllipse(&e, br);
                            br->SetColor(&col_empe); brt->DrawEllipse(&e, br, 0.80f, nullptr);
                        }
                    }
                    if (has_txt && fmt_crowd) {
                        D2D1_COLOR_F fg = d2d_rgba(0.90f, 0.94f, 0.91f, 0.88f);
                        br->SetColor(&fg);
                        brt->DrawText(txt, static_cast<UINT32>(wcslen(txt)), fmt_crowd,
                                      d2d_rc(4.0f, cy - 8.0f, start_x - 6.0f, cy + 7.2f),
                                      br, D2D1_DRAW_TEXT_OPTIONS_NONE, DWRITE_MEASURING_MODE_NATURAL);
                    }
                    if (SUCCEEDED(brt->EndDraw(nullptr, nullptr))) {
                        brt->GetBitmap(&lay_crowd_bmp);
                        if (lay_crowd_bmp) {
                            lay_crowd_key = ckey;
                            lay_crowd_w   = pw;
                            lay_crowd_h   = ph;
                        }
                    }
                    br->Release();
                }
                brt->Release();
            }
        }
        if (lay_crowd_bmp) {
            float x1 = static_cast<float>(rt_w) - 6.0f;
            float y1 = static_cast<float>(rt_h) - 1.0f;
            D2D1_RECT_F dst = d2d_rc(x1 - lay_crowd_w, y1 - lay_crowd_h, x1, y1);
            rt->DrawBitmap(lay_crowd_bmp, &dst, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR, nullptr);
        }
    }

    // Module 24: UEFA / EPL Broadcast TV VAR Overlay (strictly dynamic top layer,
    // 0 static_bg_bmp rebuilds, 0 per-frame COM allocations, clipped inside pitch viewport!)
    void draw_var_overlay(int64_t now_qpc) {
        if (!brush_solid || !fmt_var_badge || !fmt_var_title || !fmt_var_reason) return;
        if (rt_w < 280u || rt_h < 140u) return;

        VarOverlaySnap vs{};
        if (!var_read_overlay_snapshot(&vs)) return;

        uint32_t elapsed_ms = var_qpc_elapsed_ms(now_qpc, vs.phase_start_qpc);
        uint32_t dur_ms     = (vs.phase_duration_ms > 0u) ? vs.phase_duration_ms : 3000u;

        // Safety auto-expiry so banner can never linger if match playback stopped
        if (vs.phase == VAR_PHASE_VERDICT && elapsed_ms >= dur_ms + 300u) return;
        if (vs.phase == VAR_PHASE_CHECKING && elapsed_ms >= VAR_MAX_HOLD_WATCHDOG + 500u) return;

        float elapsed_s = static_cast<float>(elapsed_ms) * 0.001f;
        float alpha = 1.0f;
        float slide_y = 0.0f;

        if (vs.phase == VAR_PHASE_CHECKING) {
            if (elapsed_ms < 180u) {
                float t = static_cast<float>(elapsed_ms) / 180.0f;
                float ease = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
                alpha = ease;
                slide_y = -(1.0f - ease) * 10.0f;
            }
        } else {
            // Verdict smooth fade-out during final 420 ms
            if (dur_ms > 420u && elapsed_ms > dur_ms - 420u) {
                float rem = static_cast<float>((elapsed_ms >= dur_ms) ? 0u : (dur_ms - elapsed_ms)) / 420.0f;
                alpha = (rem < 0.0f) ? 0.0f : ((rem > 1.0f) ? 1.0f : rem);
            }
        }
        if (alpha <= 0.02f) return;

        float fw = static_cast<float>(rt_w);
        float card_w = (fw < 424.0f) ? (fw - 24.0f) : 380.0f;
        if (card_w < 264.0f) card_w = 264.0f;
        float card_h = 62.0f;
        float x0 = (fw - card_w) * 0.5f;
        float y0 = 12.0f + slide_y;
        float x1 = x0 + card_w;
        float y1 = y0 + card_h;

        // Publish screen-coordinate banner rect for exact LMB skip hit-testing (never touches Space!)
        if (vs.phase == VAR_PHASE_CHECKING && bound_hwnd) {
            POINT tl{ static_cast<LONG>(x0), static_cast<LONG>(y0) };
            POINT br{ static_cast<LONG>(x1), static_cast<LONG>(y1) };
            ClientToScreen(bound_hwnd, &tl);
            ClientToScreen(bound_hwnd, &br);
            g_var_banner_rect.left.store(tl.x, std::memory_order_relaxed);
            g_var_banner_rect.top.store(tl.y, std::memory_order_relaxed);
            g_var_banner_rect.right.store(br.x, std::memory_order_relaxed);
            g_var_banner_rect.bottom.store(br.y, std::memory_order_relaxed);
            g_var_banner_rect.valid.store(1u, std::memory_order_release);
        } else {
            g_var_banner_rect.valid.store(0u, std::memory_order_release);
        }

        bool is_checking = (vs.phase == VAR_PHASE_CHECKING);
        bool is_green    = (!is_checking && vs.verdict_is_positive != 0u);
        float flash      = (!is_checking && elapsed_ms < 280u)
                           ? (1.0f - static_cast<float>(elapsed_ms) / 280.0f) : 0.0f;

        // Palette: Broadcast UEFA/EPL dark slate + amber (checking) / emerald (stands) / crimson (overturned)
        D2D1_COLOR_F col_body, col_accent, col_border, col_subhdr, col_badge_txt;
        if (is_checking) {
            col_body      = d2d_rgba(0.06f, 0.08f, 0.13f, 0.93f * alpha);
            col_accent    = d2d_rgba(0.92f, 0.68f, 0.14f, 0.98f * alpha);
            col_border    = d2d_rgba(0.95f, 0.74f, 0.22f, 0.84f * alpha);
            col_subhdr    = d2d_rgba(0.98f, 0.83f, 0.36f, 0.96f * alpha);
            col_badge_txt = d2d_rgba(0.07f, 0.09f, 0.14f, 0.98f * alpha);
        } else if (is_green) {
            col_body      = d2d_rgba(0.05f, 0.12f, 0.10f, 0.94f * alpha);
            col_accent    = d2d_rgba(0.12f, 0.74f, 0.38f, 0.98f * alpha);
            col_border    = d2d_rgba(0.24f, 0.88f, 0.50f, 0.92f * alpha);
            col_subhdr    = d2d_rgba(0.46f, 0.96f, 0.64f, 0.96f * alpha);
            col_badge_txt = d2d_rgba(0.98f, 1.00f, 0.99f, 0.98f * alpha);
        } else {
            col_body      = d2d_rgba(0.14f, 0.06f, 0.08f, 0.94f * alpha);
            col_accent    = d2d_rgba(0.84f, 0.17f, 0.22f, 0.98f * alpha);
            col_border    = d2d_rgba(0.96f, 0.30f, 0.34f, 0.92f * alpha);
            col_subhdr    = d2d_rgba(1.00f, 0.58f, 0.60f, 0.96f * alpha);
            col_badge_txt = d2d_rgba(1.00f, 0.98f, 0.98f, 0.98f * alpha);
        }

        // 1) Soft broadcast drop shadow
        D2D1_ROUNDED_RECT shd_rc{ d2d_rc(x0 + 1.0f, y0 + 3.5f, x1 + 1.0f, y1 + 4.5f), 7.0f, 7.0f };
        D2D1_COLOR_F col_shd = d2d_rgba(0.01f, 0.02f, 0.04f, 0.54f * alpha);
        brush_solid->SetColor(&col_shd);
        rt->FillRoundedRectangle(&shd_rc, brush_solid);

        // 2) Card base & subtle top glass specular band
        D2D1_ROUNDED_RECT card_rc{ d2d_rc(x0, y0, x1, y1), 6.5f, 6.5f };
        brush_solid->SetColor(&col_body);
        rt->FillRoundedRectangle(&card_rc, brush_solid);

        D2D1_RECT_F top_sheen = d2d_rc(x0 + 2.0f, y0 + 1.0f, x1 - 2.0f, y0 + 18.0f);
        D2D1_COLOR_F col_sheen = d2d_rgba(1.0f, 1.0f, 1.0f, (0.055f + 0.14f * flash) * alpha);
        brush_solid->SetColor(&col_sheen);
        rt->FillRectangle(&top_sheen, brush_solid);

        // 3) Left TV Monitor "VAR" badge block + 4-corner broadcast viewfinder brackets
        float bx0 = x0 + 7.0f, by0 = y0 + 7.0f, bx1 = x0 + 75.0f, by1 = y1 - 7.0f;
        D2D1_ROUNDED_RECT badge_rc{ d2d_rc(bx0, by0, bx1, by1), 4.5f, 4.5f };
        brush_solid->SetColor(&col_accent);
        rt->FillRoundedRectangle(&badge_rc, brush_solid);

        // 4-corner viewfinder brackets inside the VAR monitor badge
        D2D1_COLOR_F col_brk = is_checking
            ? d2d_rgba(0.08f, 0.10f, 0.14f, 0.62f * alpha)
            : d2d_rgba(1.00f, 1.00f, 1.00f, 0.72f * alpha);
        brush_solid->SetColor(&col_brk);
        float m = 4.0f, cl = 6.0f, cw = 1.4f;
        // Top-left
        rt->DrawLine(d2d_pt(bx0 + m, by0 + m), d2d_pt(bx0 + m + cl, by0 + m), brush_solid, cw, nullptr);
        rt->DrawLine(d2d_pt(bx0 + m, by0 + m), d2d_pt(bx0 + m, by0 + m + cl), brush_solid, cw, nullptr);
        // Top-right
        rt->DrawLine(d2d_pt(bx1 - m, by0 + m), d2d_pt(bx1 - m - cl, by0 + m), brush_solid, cw, nullptr);
        rt->DrawLine(d2d_pt(bx1 - m, by0 + m), d2d_pt(bx1 - m, by0 + m + cl), brush_solid, cw, nullptr);
        // Bottom-left
        rt->DrawLine(d2d_pt(bx0 + m, by1 - m), d2d_pt(bx0 + m + cl, by1 - m), brush_solid, cw, nullptr);
        rt->DrawLine(d2d_pt(bx0 + m, by1 - m), d2d_pt(bx0 + m, by1 - m - cl), brush_solid, cw, nullptr);
        // Bottom-right
        rt->DrawLine(d2d_pt(bx1 - m, by1 - m), d2d_pt(bx1 - m - cl, by1 - m), brush_solid, cw, nullptr);
        rt->DrawLine(d2d_pt(bx1 - m, by1 - m), d2d_pt(bx1 - m, by1 - m - cl), brush_solid, cw, nullptr);

        brush_solid->SetColor(&col_badge_txt);
        rt->DrawText(L"VAR", 3, fmt_var_badge, d2d_rc(bx0, by0 - 0.5f, bx1, by1 + 0.5f),
                     brush_solid, D2D1_DRAW_TEXT_OPTIONS_NONE, DWRITE_MEASURING_MODE_NATURAL);

        // 4) Right Broadcast Text & Indicator Column
        float tx0 = bx1 + 12.0f;
        float tx1 = x1 - 12.0f;
        float row1_cy = y0 + 16.5f;

        if (is_checking) {
            // Pulsing live amber dot + soft halo
            float pulse = 0.5f + 0.5f * sinf(elapsed_s * 6.8f);
            float dot_x = tx0 + 5.0f;
            D2D1_COLOR_F halo = d2d_rgba(0.98f, 0.76f, 0.20f, (0.16f + 0.28f * pulse) * alpha);
            brush_solid->SetColor(&halo);
            D2D1_ELLIPSE e_halo = d2d_el(dot_x, row1_cy, 5.2f + 1.8f * pulse, 5.2f + 1.8f * pulse);
            rt->FillEllipse(&e_halo, brush_solid);

            D2D1_COLOR_F dotc = d2d_rgba(1.00f, 0.84f, 0.28f, (0.76f + 0.24f * pulse) * alpha);
            brush_solid->SetColor(&dotc);
            D2D1_ELLIPSE e_dot = d2d_el(dot_x, row1_cy, 3.2f, 3.2f);
            rt->FillEllipse(&e_dot, brush_solid);

            // Subheader: Quick "CHECKING..." vs Extended "EXTENDED CHECK" / "VAR REVIEW" (NEVER "MONITOR CHECK")
            const wchar_t* hdr_txt = var_checking_header_w(vs.is_extended_check, vs.check_id);
            brush_solid->SetColor(&col_subhdr);
            rt->DrawText(hdr_txt, static_cast<UINT32>(wcslen(hdr_txt)), fmt_var_title,
                         d2d_rc(tx0 + 15.0f, y0 + 7.0f, tx1 - 24.0f, y0 + 25.0f),
                         brush_solid, D2D1_DRAW_TEXT_OPTIONS_NONE, DWRITE_MEASURING_MODE_NATURAL);

            // 3 subtle animated broadcast telemetry bars on far top-right
            for (int b = 0; b < 3; ++b) {
                float bp = 0.45f + 0.55f * fabsf(sinf(elapsed_s * 5.2f + static_cast<float>(b) * 0.95f));
                float bh = 4.0f + bp * 7.5f;
                float rx = tx1 - 15.0f + static_cast<float>(b) * 5.2f;
                D2D1_COLOR_F bc = d2d_rgba(0.96f, 0.78f, 0.26f, (0.45f + 0.45f * bp) * alpha);
                brush_solid->SetColor(&bc);
                D2D1_RECT_F br = d2d_rc(rx, row1_cy + 5.0f - bh, rx + 3.0f, row1_cy + 5.0f);
                rt->FillRectangle(&br, brush_solid);
            }

            // Main Incident Reason (e.g. "POSSIBLE OFFSIDE" / "POSSIBLE 2ND YELLOW")
            const wchar_t* r_txt = var_reason_label_w(vs.reason);
            D2D1_COLOR_F wtxt = d2d_rgba(0.96f, 0.98f, 1.00f, 0.97f * alpha);
            brush_solid->SetColor(&wtxt);
            rt->DrawText(r_txt, static_cast<UINT32>(wcslen(r_txt)), fmt_var_reason,
                         d2d_rc(tx0, y0 + 23.0f, tx1, y0 + 42.5f),
                         brush_solid, D2D1_DRAW_TEXT_OPTIONS_NONE, DWRITE_MEASURING_MODE_NATURAL);

            // Subtle skip hint ONLY during CHECKING (strictly hidden on verdict!)
            if (vs.skip_hint_enabled != 0u && fmt_var_hint) {
                D2D1_COLOR_F hcol = d2d_rgba(0.76f, 0.80f, 0.88f, 0.70f * alpha);
                brush_solid->SetColor(&hcol);
                static const wchar_t kSkipHint[] = L"[Click / Enter: Skip]";
                rt->DrawText(kSkipHint, static_cast<UINT32>(wcslen(kSkipHint)), fmt_var_hint,
                             d2d_rc(tx0, y1 - 18.5f, tx1, y1 - 7.5f),
                             brush_solid, D2D1_DRAW_TEXT_OPTIONS_NONE, DWRITE_MEASURING_MODE_NATURAL);
            }

            // Bottom scanning radar progress bar
            float bar_y0 = y1 - 6.8f, bar_y1 = y1 - 3.6f;
            D2D1_ROUNDED_RECT trk{ d2d_rc(tx0, bar_y0, tx1, bar_y1), 1.6f, 1.6f };
            D2D1_COLOR_F trk_c = d2d_rgba(1.0f, 1.0f, 1.0f, 0.14f * alpha);
            brush_solid->SetColor(&trk_c);
            rt->FillRoundedRectangle(&trk, brush_solid);

            float frac = static_cast<float>(elapsed_ms) / static_cast<float>(dur_ms);
            if (frac < 0.05f) frac = 0.05f;
            if (frac > 1.00f) frac = 1.00f;
            float bar_w = tx1 - tx0;
            D2D1_ROUNDED_RECT fil{ d2d_rc(tx0, bar_y0, tx0 + bar_w * frac, bar_y1), 1.6f, 1.6f };
            brush_solid->SetColor(&col_accent);
            rt->FillRoundedRectangle(&fil, brush_solid);

            // Bright radar sweep highlight gliding smoothly along the bar
            float sw_t = 0.5f + 0.5f * sinf(elapsed_s * 3.9f);
            float sw_w = bar_w * 0.24f;
            float sw_x0 = tx0 + sw_t * (bar_w - sw_w);
            D2D1_ROUNDED_RECT swp{ d2d_rc(sw_x0, bar_y0, sw_x0 + sw_w, bar_y1), 1.6f, 1.6f };
            D2D1_COLOR_F sw_c = d2d_rgba(1.00f, 0.96f, 0.72f, 0.58f * alpha);
            brush_solid->SetColor(&sw_c);
            rt->FillRoundedRectangle(&swp, brush_solid);
        } else {
            // Verdict icon: crisp vector checkmark (green) or cross (red)
            float icx = tx0 + 5.5f, icy = row1_cy;
            brush_solid->SetColor(&col_accent);
            if (is_green) {
                rt->DrawLine(d2d_pt(icx - 4.2f, icy + 0.2f), d2d_pt(icx - 1.0f, icy + 3.4f), brush_solid, 2.2f, stroke_round);
                rt->DrawLine(d2d_pt(icx - 1.0f, icy + 3.4f), d2d_pt(icx + 4.8f, icy - 3.4f), brush_solid, 2.2f, stroke_round);
            } else {
                rt->DrawLine(d2d_pt(icx - 3.6f, icy - 3.6f), d2d_pt(icx + 3.6f, icy + 3.6f), brush_solid, 2.2f, stroke_round);
                rt->DrawLine(d2d_pt(icx + 3.6f, icy - 3.6f), d2d_pt(icx - 3.6f, icy + 3.6f), brush_solid, 2.2f, stroke_round);
            }

            // Subheader "CHECK COMPLETE"
            brush_solid->SetColor(&col_subhdr);
            rt->DrawText(L"CHECK COMPLETE", 14, fmt_var_title,
                         d2d_rc(tx0 + 16.0f, y0 + 7.0f, tx1, y0 + 25.0f),
                         brush_solid, D2D1_DRAW_TEXT_OPTIONS_NONE, DWRITE_MEASURING_MODE_NATURAL);

            // Bold Verdict Label (e.g. "GOAL STANDS" / "NO GOAL — OFFSIDE")
            const wchar_t* v_txt = var_verdict_label_w(vs.verdict);
            D2D1_COLOR_F wtxt = d2d_rgba(1.00f, 1.00f, 1.00f, 0.99f * alpha);
            brush_solid->SetColor(&wtxt);
            rt->DrawText(v_txt, static_cast<UINT32>(wcslen(v_txt)), fmt_var_reason,
                         d2d_rc(tx0, y0 + 24.5f, tx1, y0 + 45.0f),
                         brush_solid, D2D1_DRAW_TEXT_OPTIONS_NONE, DWRITE_MEASURING_MODE_NATURAL);

            // Solid bottom verdict accent bar
            D2D1_ROUNDED_RECT vbar{ d2d_rc(tx0, y1 - 6.8f, tx1, y1 - 3.6f), 1.6f, 1.6f };
            brush_solid->SetColor(&col_accent);
            rt->FillRoundedRectangle(&vbar, brush_solid);
        }

        // 5) Crisp outer broadcast border (+ arrival flash glow on verdict)
        D2D1_COLOR_F bcol = col_border;
        if (flash > 0.01f) {
            bcol.r = bcol.r + (1.0f - bcol.r) * flash * 0.7f;
            bcol.g = bcol.g + (1.0f - bcol.g) * flash * 0.7f;
            bcol.b = bcol.b + (1.0f - bcol.b) * flash * 0.7f;
        }
        brush_solid->SetColor(&bcol);
        rt->DrawRoundedRectangle(&card_rc, brush_solid, 1.25f, nullptr);
    }

    void draw_toast_badge(int64_t now_qpc) {
        if (!fmt_toast || g_hd2d_qpc_freq <= 0) return;
        int64_t t0 = g_hd2d_toast_qpc.load(std::memory_order_acquire);
        if (t0 <= 0) return;
        double age = static_cast<double>(now_qpc - t0) / static_cast<double>(g_hd2d_qpc_freq);
        if (age < 0.0 || age > 2.4) return;
        float alpha = (age < 1.8) ? 1.0f : static_cast<float>((2.4 - age) / 0.6);
        if (alpha <= 0.01f) return;

        wchar_t label[64];
        if (g_hd2d_cfg.fps == 0) {
            swprintf(label, 64, L"HD 2D++ · VSync [F9]");
        } else {
            swprintf(label, 64, L"HD 2D++ · %d FPS [F9]", g_hd2d_cfg.fps);
        }
        float bw = 148.0f, bh = 22.0f;
        float bx = static_cast<float>(rt_w) - bw - 10.0f;
        float by = 8.0f;
        D2D1_ROUNDED_RECT pill{ d2d_rc(bx, by, bx + bw, by + bh), 6.0f, 6.0f };
        D2D1_COLOR_F bg  = d2d_rgba(0.08f, 0.12f, 0.16f, 0.78f * alpha);
        D2D1_COLOR_F brd = d2d_rgba(0.42f, 0.74f, 0.50f, 0.80f * alpha);
        D2D1_COLOR_F txt = d2d_rgba(0.92f, 0.98f, 0.94f, 0.95f * alpha);
        brush_solid->SetColor(&bg);
        rt->FillRoundedRectangle(&pill, brush_solid);
        brush_solid->SetColor(&brd);
        rt->DrawRoundedRectangle(&pill, brush_solid, 1.0f, nullptr);
        brush_solid->SetColor(&txt);
        rt->DrawText(label, static_cast<UINT32>(wcslen(label)), fmt_toast, pill.rect,
                     brush_solid, D2D1_DRAW_TEXT_OPTIONS_NONE, DWRITE_MEASURING_MODE_NATURAL);
    }

    // Renders a complete HD 2D++ v59 broadcast frame onto the currently bound render target
    HRESULT render_frame(const HD2DTickSnapshot& prev, const HD2DTickSnapshot& curr,
                         double tick_interval_s, bool has_prev,
                         int64_t now_qpc, float dt_s) {
        if (!rt || !brush_solid) return E_FAIL;
        anim_time_s += dt_s;

        // v0.4.1.4 Fix: Cleanly reset transient FX state on Highlight transitions (HIDN/HIDP / >0.25s jump)
        // so Goal #2+ highlights start crisp with ZERO stale net-wave, trail or interpolation lag!
        uint32_t cur_hl_gen = g_hd2d_highlight_gen.load(std::memory_order_acquire);
        if (cur_hl_gen != last_hl_gen) {
            last_hl_gen  = cur_hl_gen;
            net_wave_l   = 0.0f;
            net_wave_r   = 0.0f;
            net_was_in_l = false;
            net_was_in_r = false;
            net_cd_l     = 0.0f;
            net_cd_r     = 0.0f;
            for (int i = 0; i < HD2D_BALL_TRAIL_LEN; ++i) trail[i].age_s = 99.0f;
        }

        // Turbo Instant Result fast-path: skip 100% of heavy 2D stadium/pitch/player/ball/analytics
        // rendering so GPU never throttles the native batch loop (<0.05ms per frame)!
        if (ir_is_simulating()) {
            rt->BeginDraw();
            rt->PushAxisAlignedClip(d2d_rc(0.f, 0.f, static_cast<float>(rt_w), static_cast<float>(rt_h)),
                                    D2D1_ANTIALIAS_MODE_ALIASED);
            rt->Clear(d2d_rgba(0.035f, 0.055f, 0.090f, 1.0f));
            ir_draw_d2d_overlay(dw_factory, rt, brush_solid, rt_w, rt_h, now_qpc, static_cast<double>(g_hd2d_qpc_freq));
            rt->PopAxisAlignedClip();
            return rt->EndDraw(nullptr, nullptr);
        }

        const HD2DPitchGeom g = hd2d_scale_geom_to_rt(curr.geom, rt_w, rt_h);
        float alpha = has_prev
            ? hd2d_compute_alpha(now_qpc, curr.qpc, static_cast<double>(g_hd2d_qpc_freq),
                                 tick_interval_s, g_hd2d_cfg.interpolation)
            : 1.0f;
        if (!has_prev || prev.player_count != curr.player_count ||
            prev.geom.is_vertical != curr.geom.is_vertical) {
            alpha = 1.0f;
        }

        float p0x, p0y, p1x, p1y;
        hd2d_world_to_local(0.0, 0.0, g, &p0x, &p0y);
        hd2d_world_to_local(g.world_wid, g.world_len, g, &p1x, &p1y);
        float pl = (p0x < p1x) ? p0x : p1x;
        float pr = (p0x > p1x) ? p0x : p1x;
        float pt = (p0y < p1y) ? p0y : p1y;
        float pb = (p0y > p1y) ? p0y : p1y;

        frame_tok_bakes           = 0;
        frame_name_bakes          = 0;
        static_rebuilt_this_frame = false;
        uint32_t pre_st_reb = static_cache_rebuilds;
        ensure_static_bg_bitmap(curr, pl, pt, pr, pb);
        static_rebuilt_this_frame = (static_cache_rebuilds != pre_st_reb);

        // Shared surround/dugout/medic layout (compute BEFORE ball net-containment so drawn goal_depth matches 100%!)
        HD2DSurroundLayout lay = hd2d_compute_surround_layout(
            static_cast<float>(rt_w), static_cast<float>(rt_h), pl, pt, pr, pb,
            g.scale, g.is_vertical != 0u, g.bench_side,
            static_key_valid ? static_key.archetype_id : 16u);

        float bx = 0.f, by = 0.f, bz = 0.f;
        bool ball_ok = (curr.ball.valid != 0u);
        bool fast_ball = false;
        double ball_wx = curr.ball.x, ball_wy = curr.ball.y;

        if (ball_ok) {
            bool ball_tp = (!has_prev || !prev.ball.valid ||
                            hd2d_is_teleport(prev.ball.x, prev.ball.y, curr.ball.x, curr.ball.y, 180.0));
            float ba = ball_tp ? 1.0f : alpha;
            ball_wx = prev.ball.x + (curr.ball.x - prev.ball.x) * ba;
            ball_wy = prev.ball.y + (curr.ball.y - prev.ball.y) * ba;
            bz = static_cast<float>(prev.ball.z + (curr.ball.z - prev.ball.z) * ba);

            // Block 1.1: Visually keep goal-scored balls strictly inside the drawn net cavity
            // while NEVER clamping wide shots or shots lofted over the crossbar!
            double net_depth_w = (g.scale > 0.05) ? (static_cast<double>(lay.goal_depth) / g.scale) : 24.0;
            double draw_bwx = ball_wx, draw_bwy = ball_wy;
            int goal_end = 0;
            bool in_goal_net = hd2d_clamp_ball_in_goal_net(
                ball_wx, ball_wy, bz, curr.ball.flags,
                g.world_wid, g.world_len, net_depth_w,
                &draw_bwx, &draw_bwy, &goal_end);
            hd2d_world_to_local(draw_bwx, draw_bwy, g, &bx, &by);

            double speed_ws = 0.0;
            if (!ball_tp && tick_interval_s > 0.005) {
                double dx = curr.ball.x - prev.ball.x;
                double dy = curr.ball.y - prev.ball.y;
                speed_ws = sqrt(dx * dx + dy * dy) / tick_interval_s;
            }
            ball_spin_rad += static_cast<float>(speed_ws * dt_s * 0.035);
            fast_ball = (speed_ws > 175.0);

            if (g_hd2d_cfg.ball_trail) {
                for (int i = 0; i < HD2D_BALL_TRAIL_LEN; ++i) trail[i].age_s += dt_s;
                trail_accum_s += dt_s;
                if (fast_ball && trail_accum_s >= 0.014f) {
                    trail_accum_s = 0.0f;
                    float tr = hd2d_ball_base_radius_pure(g.ball_px);
                    trail[trail_head] = { bx, by, tr * (1.0f + bz * 0.4f), 0.0f };
                    trail_head = (trail_head + 1) % HD2D_BALL_TRAIL_LEN;
                }
            }

            // Track actual impact point hit_t along exact 40.0 ME goal mouth for localized net ripple!
            double mouth_off = draw_bwx - (g.world_wid * 0.5 - HD2D_ME_GOAL_HALF_W);
            float hit_t = static_cast<float>(mouth_off / (2.0 * HD2D_ME_GOAL_HALF_W));
            if (hit_t < 0.12f) hit_t = 0.12f;
            if (hit_t > 0.88f) hit_t = 0.88f;

            bool now_in_l = (in_goal_net && ((goal_end < 0 && !g.is_vertical) || (goal_end > 0 && g.is_vertical)));
            bool now_in_r = (in_goal_net && ((goal_end > 0 && !g.is_vertical) || (goal_end < 0 && g.is_vertical)));
            bool score_l  = false;
            bool score_r  = false;

            // Secondary reinforcement from live FIXTURE_CORE score delta (only when ball is near goal end)
            if (g.score_valid) {
                if (has_prev_score && (g.score_home > prev_score_h || g.score_away > prev_score_a)) {
                    if (ball_wy < g.world_len * 0.12) {
                        if (!g.is_vertical) score_l = true; else score_r = true;
                    } else if (ball_wy > g.world_len * 0.88) {
                        if (!g.is_vertical) score_r = true; else score_l = true;
                    }
                }
                prev_score_h = g.score_home;
                prev_score_a = g.score_away;
                has_prev_score = true;
            }
            if ((now_in_l && !net_was_in_l) || score_l) net_hit_t_l = hit_t;
            if ((now_in_r && !net_was_in_r) || score_r) net_hit_t_r = hit_t;
            net_wave_l = hd2d_step_net_wave_pure(net_wave_l, dt_s, now_in_l, score_l, &net_was_in_l, &net_cd_l);
            net_wave_r = hd2d_step_net_wave_pure(net_wave_r, dt_s, now_in_r, score_r, &net_was_in_r, &net_cd_r);
        } else {
            net_wave_l = hd2d_step_net_wave_pure(net_wave_l, dt_s, false, false, &net_was_in_l, &net_cd_l);
            net_wave_r = hd2d_step_net_wave_pure(net_wave_r, dt_s, false, false, &net_was_in_r, &net_cd_r);
        }

        for (int i = 0; i < HD2D_MAX_SCUFFS; ++i) {
            if (scuffs[i].active) scuffs[i].age_s += dt_s;
        }

        // Find active on-pitch player closest to ball (carrier highlight)
        int carrier_idx = -1;
        double best_d2 = 34.0 * 34.0;
        if (ball_ok && bz < 0.45f) {
            for (int i = 0; i < curr.player_count; ++i) {
                if (curr.players[i].kind != HD2D_ENT_PLAYER || curr.players[i].is_bench) continue;
                double dx = curr.players[i].x - ball_wx;
                double dy = curr.players[i].y - ball_wy;
                double d2 = dx * dx + dy * dy;
                if (d2 < best_d2) { best_d2 = d2; carrier_idx = i; }
            }
        }

        // Optional Block 1.3 GK-with-ball penalty-box diagnostic counter (enabled via hd2d_gk_box_diag=1)
        if (g_hd2d_cfg.gk_box_diag && carrier_idx >= 0) {
            const auto& gk = curr.players[carrier_idx];
            if (gk.team_idx == 1 || gk.team_idx == 3) {
                bool near_edge = (gk.y <= HD2D_ME_PEN_DEPTH_W + 25.0 || gk.y >= g.world_len - HD2D_ME_PEN_DEPTH_W - 25.0);
                if (near_edge) {
                    g_hd2d_gk_box_checks.fetch_add(1u, std::memory_order_relaxed);
                    if (!hd2d_check_gk_inside_penalty_box(gk.x, gk.y, g.world_wid, g.world_len, 2.5)) {
                        g_hd2d_gk_box_outside.fetch_add(1u, std::memory_order_relaxed);
                    }
                }
            }
        }

        // Precompute interpolated screen positions + align off-pitch bench subs & idle medics cleanly to dugouts!
        float base_r = (g.icon_px > 6) ? (static_cast<float>(g.icon_px) * 0.56f) : 10.4f;
        float p_sx[HD2D_MAX_PLAYERS], p_sy[HD2D_MAX_PLAYERS], p_ang[HD2D_MAX_PLAYERS];
        bool  p_ok[HD2D_MAX_PLAYERS];
        int   home_subs[HD2D_MAX_PLAYERS], home_sub_cnt = 0;
        int   away_subs[HD2D_MAX_PLAYERS], away_sub_cnt = 0;
        int   idle_meds[8], idle_med_cnt = 0;

        for (int i = 0; i < curr.player_count; ++i) {
            const auto& cp = curr.players[i];
            p_ok[i] = (cp.valid != 0u);
            if (!p_ok[i]) continue;
            double wx = cp.x, wy = cp.y;
            float ang = cp.angle_deg;
            double step_d = 0.0;
            if (alpha < 1.0f && i < prev.player_count && prev.players[i].valid &&
                prev.players[i].kind == cp.kind && prev.players[i].team_idx == cp.team_idx &&
                !hd2d_is_teleport(prev.players[i].x, prev.players[i].y, cp.x, cp.y, 140.0)) {
                double dx = cp.x - prev.players[i].x;
                double dy = cp.y - prev.players[i].y;
                step_d = sqrt(dx * dx + dy * dy);
                wx  = prev.players[i].x + dx * alpha;
                wy  = prev.players[i].y + dy * alpha;
                ang = hd2d_lerp_angle_deg(prev.players[i].angle_deg, cp.angle_deg, alpha);
            }
            if (cp.kind == HD2D_ENT_PLAYER && !cp.is_bench && cp.z >= 0.85 && prev_pl_z[i] < 0.85) {
                scuffs[scuff_next] = { static_cast<float>(wx), static_cast<float>(wy),
                                       ang * (3.14159265f / 180.0f), 0.0f, true };
                scuff_next = (scuff_next + 1) % HD2D_MAX_SCUFFS;
            }
            prev_pl_z[i] = cp.z;
            hd2d_world_to_local(wx, wy, g, &p_sx[i], &p_sy[i]);
            p_ang[i] = ang;

            if (cp.kind == HD2D_ENT_PLAYER && cp.is_bench) {
                if (cp.team_idx == 0 || cp.team_idx == 1) home_subs[home_sub_cnt++] = i;
                else                                       away_subs[away_sub_cnt++] = i;
            } else if (cp.kind == HD2D_ENT_MEDICAL && cp.is_bench && step_d < 2.5 && idle_med_cnt < 8) {
                // Only align stationary off-pitch waiting medics (never interfere when running onto pitch!)
                idle_meds[idle_med_cnt++] = i;
            }
        }

        // Seat off-pitch bench substitutes cleanly INSIDE their respective dugout shelters (ZERO overlap with stands!)
        if (g_hd2d_cfg.surroundings_mode >= 1) {
            float dug_mid = (lay.dug_a0 + lay.dug_a1) * 0.5f;
            auto seat_bench_group = [&](int* idxs, int cnt, float span0, float span1) {
                if (cnt <= 0) return;
                // Stable sort by original touchline axis coordinate so seated slots never shuffle!
                for (int a = 0; a < cnt; ++a) {
                    for (int b = a + 1; b < cnt; ++b) {
                        float ka = lay.is_vertical ? p_sy[idxs[a]] : p_sx[idxs[a]];
                        float kb = lay.is_vertical ? p_sy[idxs[b]] : p_sx[idxs[b]];
                        if (kb < ka) { int tmp = idxs[a]; idxs[a] = idxs[b]; idxs[b] = tmp; }
                    }
                }
                float pad = 11.0f;
                float lo = span0 + pad, hi = span1 - pad;
                if (hi <= lo) { lo = span0 + 6.0f; hi = span1 - 6.0f; }
                for (int k = 0; k < cnt; ++k) {
                    float t = (cnt == 1) ? 0.5f : (static_cast<float>(k) / static_cast<float>(cnt - 1));
                    float along = lo + (hi - lo) * t;
                    if (!lay.is_vertical) { p_sx[idxs[k]] = along;   p_sy[idxs[k]] = dug_mid; }
                    else                  { p_sx[idxs[k]] = dug_mid; p_sy[idxs[k]] = along;   }
                }
            };
            seat_bench_group(home_subs, home_sub_cnt, lay.dug_l0 + 4.0f, lay.dug_l1 - 4.0f);
            seat_bench_group(away_subs, away_sub_cnt, lay.dug_r0 + 4.0f, lay.dug_r1 - 4.0f);

            // Station idle medics right beside outer flank of Home & Away dugouts on the apron (NEVER on stands!)
            for (int m = 0; m < idle_med_cnt; ++m) {
                int ii = idle_meds[m];
                if (m == 0) {
                    p_sx[ii] = lay.med_home_x;
                    p_sy[ii] = lay.med_home_y;
                } else {
                    float extra = static_cast<float>(m - 1) * 14.0f;
                    p_sx[ii] = lay.is_vertical ? lay.med_away_x : (lay.med_away_x + extra);
                    p_sy[ii] = lay.is_vertical ? (lay.med_away_y + extra) : lay.med_away_y;
                }
            }
        }

        // Begin GPU Direct2D frame with strict viewport clipping (zero UI/scoreboard bleed!)
        rt->BeginDraw();
        D2D1_MATRIX_3X2_F id = d2d_identity();
        rt->SetTransform(&id);
        D2D1_RECT_F full = d2d_rc(0.f, 0.f, static_cast<float>(rt_w), static_cast<float>(rt_h));
        rt->PushAxisAlignedClip(&full, D2D1_ANTIALIAS_MODE_ALIASED);

        // 1) Unified offscreen static cache blit (1:1 exact rt_w x rt_h nearest-neighbor GPU copy!)
        if (static_bg_bmp) {
            rt->DrawBitmap(static_bg_bmp, &full, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR, nullptr);
        } else {
            D2D1_COLOR_F fb = d2d_rgba(0.25f, 0.40f, 0.16f, 1.0f);
            rt->Clear(&fb);
        }

        // v0.4.1-beta MatchAnalytics: zero-mutation telemetry ingest + live hotkeys (F6/Shift+F6/F7/F8/Ctrl+Shift+S)
        ana_ingest_tick(g_ana, curr, dt_s, now_qpc, static_cast<double>(g_hd2d_qpc_freq));
        ana_poll_hotkeys_and_clicks(g_ana, g_hd2d_game_hwnd.load(std::memory_order_acquire),
                                    bound_hwnd, curr, rt_w, rt_h, d2d_factory, dw_factory, now_qpc);

        // 2) Dynamic pitch scuffs, under-goal ground shadows & MatchAnalytics under-pitch layer
        //    (GPU Thermal Heatmap, Live Pass Trails, Tactical Shape Lines, Real VAR v2 Offside Lines!)
        draw_scuffs(g);
        draw_goals_under_layer(g, pl, pt, pr, pb, lay.goal_depth);
        g_ana_renderer.draw_pitch_under_layer(d2d_factory, dw_factory, rt, brush_solid,
                                              g_ana, g, pl, pt, pr, pb, static_cast<double>(anim_time_s));

        // 3) Pass A: Single-texture GPU batched ground shadows (ZERO RadialGradientBrush switches!)
        if (g_hd2d_cfg.shadows) {
            if (bmp_shadow_sprite) {
                for (int i = 0; i < curr.player_count; ++i) {
                    if (!p_ok[i]) continue;
                    float r = entity_radius(curr.players[i], base_r);
                    float sh_dx = r * 0.20f, sh_dy = r * 0.26f, sh_r = r * 1.12f, sh_ry = sh_r * 0.88f;
                    float cx = p_sx[i] + sh_dx, cy = p_sy[i] + sh_dy;
                    D2D1_RECT_F sdst = d2d_rc(cx - sh_r, cy - sh_ry, cx + sh_r, cy + sh_ry);
                    rt->DrawBitmap(bmp_shadow_sprite, &sdst, 0.84f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR, nullptr);
                }
            } else if (brush_shadow) {
                brush_shadow->SetOpacity(0.84f);
                for (int i = 0; i < curr.player_count; ++i) {
                    if (!p_ok[i]) continue;
                    float r = entity_radius(curr.players[i], base_r);
                    float sh_dx = r * 0.20f, sh_dy = r * 0.26f, sh_r = r * 1.12f;
                    brush_shadow->SetCenter(d2d_pt(p_sx[i] + sh_dx, p_sy[i] + sh_dy));
                    brush_shadow->SetRadiusX(sh_r);
                    brush_shadow->SetRadiusY(sh_r * 0.88f);
                    D2D1_ELLIPSE se = d2d_el(p_sx[i] + sh_dx, p_sy[i] + sh_dy, sh_r, sh_r * 0.88f);
                    rt->FillEllipse(&se, brush_shadow);
                }
            }
        }

        // 4) Pass B (Batched — ZERO shader state thrashing!):
        //    B1: All solid-brush halos, status rings, facing pointers & linesman flags
        for (int i = 0; i < curr.player_count; ++i) {
            if (!p_ok[i]) continue;
            draw_player_decor_pre(curr.players[i], p_sx[i], p_sy[i], p_ang[i], base_r, (i == carrier_idx));
        }
        //    B2: All pre-baked GPU facing beads & token bitmaps in one consecutive DrawBitmap batch!
        for (int i = 0; i < curr.player_count; ++i) {
            if (!p_ok[i]) continue;
            draw_player_disc_sprite(i, curr.players[i], p_sx[i], p_sy[i], p_ang[i], base_r);
        }
        //    B3: Token micro-indicators in one solid-brush batch
        if (g_ana_cfg.enabled && g_ana_cfg.token_micro_indicators) {
            for (int i = 0; i < curr.player_count; ++i) {
                if (!p_ok[i]) continue;
                g_ana_renderer.draw_token_micro_indicators(
                    rt, brush_solid, g_ana, curr.players[i], p_sx[i], p_sy[i], entity_radius(curr.players[i], base_r));
            }
        }

        // 6) Pass C2: Floating anti-overlapped DirectWrite surnames (ZERO rectangular boxes!)
        float drawn_nx[HD2D_MAX_PLAYERS], drawn_ny[HD2D_MAX_PLAYERS];
        int   drawn_ncnt = 0;
        auto try_draw_name = [&](int idx, bool priority_hi) {
            const auto& cp = curr.players[idx];
            if (!p_ok[idx] || cp.kind != HD2D_ENT_PLAYER || cp.is_bench || cp.surname[0] == L'\0') return;
            float nx = p_sx[idx], ny = p_sy[idx] + entity_radius(cp, base_r) + 1.8f;
            if (!priority_hi) {
                for (int j = 0; j < drawn_ncnt; ++j) {
                    if (fabsf(drawn_nx[j] - nx) < 42.0f && fabsf(drawn_ny[j] - ny) < 13.0f) return;
                }
            }
            draw_player_surname(idx, cp, p_sx[idx], p_sy[idx], base_r, priority_hi);
            if (drawn_ncnt < HD2D_MAX_PLAYERS) {
                drawn_nx[drawn_ncnt] = nx;
                drawn_ny[drawn_ncnt] = ny;
                drawn_ncnt++;
            }
        };
        for (int i = 0; i < curr.player_count; ++i) {
            if (i == carrier_idx || curr.players[i].show_name) try_draw_name(i, true);
        }
        if (g_hd2d_cfg.all_names) {
            for (int i = 0; i < curr.player_count; ++i) {
                if (i != carrier_idx && !curr.players[i].show_name) try_draw_name(i, false);
            }
        }

        // 7) FIXED v59 + Block 1.1 Z-ORDER:
        //    - !ball_over_net (ground / inside goal): ball BEFORE net canopy & crossbar (visibly under net!)
        //    -  ball_over_net (lofted over crossbar): ball AFTER  net canopy & crossbar!
        bool ball_over_net = hd2d_is_ball_over_net(ball_ok, curr.ball.flags, bz);
        if (ball_ok && !ball_over_net) {
            draw_ball(curr.ball, bx, by, bz, g, fast_ball);
        }
        draw_goals_over_layer(g, pl, pt, pr, pb, lay.goal_depth);
        if (ball_ok && ball_over_net) {
            draw_ball(curr.ball, bx, by, bz, g, fast_ball);
        }

        // 8) Atmosphere, compact crowd occupancy badge, MatchAnalytics HUD/ShotMap/PassNetwork/Timeline/LiveTable, F9 toast, VAR Broadcast TV overlay & Instant Result modal
        draw_weather_overlay(g, dt_s);
        draw_crowd_dots(g);
        const bool freeze_hud_rebuilds = (curr.geom.is_replay != 0u || net_wave_l > 0.008f || net_wave_r > 0.008f);
        g_ana_renderer.draw_hud_and_overlays(d2d_factory, dw_factory, rt, brush_solid,
                                             g_ana, g, rt_w, rt_h, now_qpc, static_cast<double>(g_hd2d_qpc_freq),
                                             freeze_hud_rebuilds);
        draw_toast_badge(now_qpc);
        draw_var_overlay(now_qpc);
        ir_draw_d2d_overlay(dw_factory, rt, brush_solid, rt_w, rt_h, now_qpc, static_cast<double>(g_hd2d_qpc_freq));

        rt->PopAxisAlignedClip();
        return rt->EndDraw(nullptr, nullptr);
    }
};

static HD2DRenderer g_hd2d_renderer = {};

struct HD2DRenderCallArgs {
    HD2DRenderer*           r;
    HWND                    ov;
    uint32_t                w, h;
    const HD2DTickSnapshot* prev;
    const HD2DTickSnapshot* curr;
    double                  interval;
    bool                    has_prev;
    int64_t                 now_qpc;
    float                   dt_s;
    HRESULT                 hr;
};

static void __cdecl hd2d_render_step_guarded(void* varg) {
    auto* a = reinterpret_cast<HD2DRenderCallArgs*>(varg);
    a->hr = E_FAIL;
    if (!a->r->ensure_render_target(a->ov, a->w, a->h)) return;
    a->hr = a->r->render_frame(*a->prev, *a->curr, a->interval, a->has_prev, a->now_qpc, a->dt_s);
}

static void hd2d_poll_f9_hotkey() {
    if (!g_hd2d_api.GetAsyncKeyState || !g_hd2d_api.GetForegroundWindow) return;
    HWND gw = g_hd2d_game_hwnd.load(std::memory_order_acquire);
    HWND fg = g_hd2d_api.GetForegroundWindow();
    if (!gw || fg != gw) {
        g_hd2d_f9_was_down = false;
        return;
    }
    bool ctrl_down = ((g_hd2d_api.GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0);
    bool down = (!ctrl_down && ((g_hd2d_api.GetAsyncKeyState(VK_F9) & 0x8000) != 0));
    if (down && !g_hd2d_f9_was_down) {
        bool next = !g_hd2d_user_enabled.load(std::memory_order_acquire);
        g_hd2d_user_enabled.store(next, std::memory_order_release);
        HWND ov = g_hd2d_overlay_hwnd.load(std::memory_order_acquire);
        if (next) {
            LARGE_INTEGER now{};
            QueryPerformanceCounter(&now);
            g_hd2d_toast_qpc.store(now.QuadPart, std::memory_order_release);
            if (ov && g_hd2d_pitch_visible.load(std::memory_order_acquire) && g_hd2d_api.ShowWindowAsync) {
                g_hd2d_api.ShowWindowAsync(ov, SW_SHOWNA);
            }
        } else {
            if (ov && g_hd2d_api.ShowWindowAsync) {
                g_hd2d_api.ShowWindowAsync(ov, SW_HIDE);
            }
            if (g_hd2d_api.InvalidateRect) {
                g_hd2d_api.InvalidateRect(gw, nullptr, FALSE);
            }
        }
        log_newgame_diag("HD2D: F9 live toggle -> %s", next ? "HD 2D++ ON" : "Native GDI 2D");
    }
    g_hd2d_f9_was_down = down;
}

// =============================================================================
// 7. Dedicated High-FPS GPU Render Thread
// =============================================================================
// Pure testable idle-path verifier when pitch is hidden (Player Ratings / Overview / Commentary):
// both the GPU render thread and hd2d_on_mc_master_step_post perform ZERO rendering or snapshot work!
static inline bool hd2d_is_idle_when_pitch_hidden_pure(bool pitch_visible, bool ui_shown, bool m3d_render) {
    if (m3d_render) return false;
    return (!pitch_visible || !ui_shown);
}

static DWORD WINAPI hd2d_render_thread_proc(LPVOID) {
    hd2d_resolve_user32();
    bool timer_hi = false;
    if (g_hd2d_cfg.enabled && hd2d_resolve_d2d_dwrite() && g_hd2d_api.timeBeginPeriod) {
        g_hd2d_api.timeBeginPeriod(1);
        timer_hi = true;
    }

    LARGE_INTEGER prev_qpc{};
    QueryPerformanceCounter(&prev_qpc);
    int consecutive_faults = 0;

    HD2DTickSnapshot prev_snap{};
    HD2DTickSnapshot curr_snap{};

    while (!g_hd2d_stop_thread.load(std::memory_order_acquire)) {
        match3d_poll_f10_and_heartbeat();
        if (g_hd2d_cfg.enabled) {
            hd2d_poll_f9_hotkey();
        }

        const bool px25_cover = pixel25d_is_actively_covering();
        const bool pitch_vis  = g_hd2d_pitch_visible.load(std::memory_order_acquire);

        if (!g_hd2d_cfg.enabled ||
            match3d_is_active() ||
            g_hd2d_fault_disabled.load(std::memory_order_acquire) ||
            (!g_hd2d_user_enabled.load(std::memory_order_acquire) && !px25_cover) ||
            !pitch_vis) {
            Sleep(40);
            QueryPerformanceCounter(&prev_qpc);
            continue;
        }

        HWND gw = g_hd2d_game_hwnd.load(std::memory_order_acquire);
        HWND ov = g_hd2d_overlay_hwnd.load(std::memory_order_acquire);
        if (!gw || (!ov && !px25_cover) ||
            (g_hd2d_api.IsIconic && g_hd2d_api.IsIconic(gw)) ||
            (g_hd2d_api.IsWindowVisible && !g_hd2d_api.IsWindowVisible(gw))) {
            if (ov && g_hd2d_api.ShowWindowAsync) g_hd2d_api.ShowWindowAsync(ov, SW_HIDE);
            Sleep(30);
            continue;
        }

        double interval_s = 0.050;
        bool has_prev = false;
        if (!hd2d_read_seqlock(&prev_snap, &curr_snap, &interval_s, &has_prev)) {
            Sleep(8);
            continue;
        }

        uint32_t w = static_cast<uint32_t>(g_hd2d_resize_w.load(std::memory_order_acquire));
        uint32_t h = static_cast<uint32_t>(g_hd2d_resize_h.load(std::memory_order_acquire));
        if (w < 180u || h < 120u) { Sleep(16); continue; }

        LARGE_INTEGER t0{};
        QueryPerformanceCounter(&t0);
        float dt_s = (g_hd2d_qpc_freq > 0)
            ? static_cast<float>(static_cast<double>(t0.QuadPart - prev_qpc.QuadPart) / static_cast<double>(g_hd2d_qpc_freq))
            : 0.016f;
        if (dt_s < 0.0005f) dt_s = 0.0005f;
        if (dt_s > 0.10f)   dt_s = 0.016f;
        prev_qpc = t0;

        // When Pixel 2.5D is actively covering the pitch rectangle, skip hidden 60 FPS Direct2D GPU
        // draws & DWM presents underneath it (zero double-GPU contention!) while keeping MatchAnalytics,
        // hotkeys (F6/F7/F8/Ctrl+Shift+S), Skip-to-FT button rect, and 60 Hz Px25Extra fully alive!
        const bool skip_hidden_d2d = px25_cover &&
            (g_hd2d_frames_rendered.load(std::memory_order_acquire) >= 2u ||
             !g_hd2d_user_enabled.load(std::memory_order_acquire));
        if (skip_hidden_d2d) {
            ana_ingest_tick(g_ana, curr_snap, dt_s, t0.QuadPart, static_cast<double>(g_hd2d_qpc_freq));
            ana_poll_hotkeys_and_clicks(g_ana, gw, ov, curr_snap, w, h,
                                        g_hd2d_renderer.d2d_factory, g_hd2d_renderer.dw_factory, t0.QuadPart);
            ir_sync_trigger_rect_headless(w, h);
        } else {
            HD2DRenderCallArgs rargs{
                &g_hd2d_renderer, ov, w, h, &prev_snap, &curr_snap,
                interval_s, has_prev, t0.QuadPart, dt_s, E_FAIL
            };
            int ok = run_guarded_call(&hd2d_render_step_guarded, &rargs);
            if (!ok) {
                consecutive_faults++;
                if (consecutive_faults >= 3) {
                    g_hd2d_fault_disabled.store(true, std::memory_order_release);
                    if (g_hd2d_api.ShowWindowAsync) g_hd2d_api.ShowWindowAsync(ov, SW_HIDE);
                    log_newgame_diag("HD2D: VEH fault x%d in GPU renderer -> silently disabled, restored native GDI 2D",
                                     consecutive_faults);
                }
                Sleep(50);
                continue;
            }

            if (rargs.hr == static_cast<HRESULT>(D2DERR_RECREATE_TARGET)) {
                g_hd2d_renderer.release_target_resources();
                Sleep(16);
                continue;
            }
            if (FAILED(rargs.hr)) {
                consecutive_faults++;
                if (consecutive_faults >= 5) {
                    g_hd2d_fault_disabled.store(true, std::memory_order_release);
                    if (g_hd2d_api.ShowWindowAsync) g_hd2d_api.ShowWindowAsync(ov, SW_HIDE);
                    log_newgame_diag("HD2D: D2D1 init/render failed (hr=0x%08lX) -> silently disabled, restored native GDI 2D",
                                     static_cast<unsigned long>(rargs.hr));
                }
                Sleep(50);
                continue;
            }

            consecutive_faults = 0;
            g_hd2d_frames_rendered.fetch_add(1u, std::memory_order_relaxed);
        }

        LARGE_INTEGER t1{};
        QueryPerformanceCounter(&t1);
        double frame_ms = (g_hd2d_qpc_freq > 0)
            ? (static_cast<double>(t1.QuadPart - t0.QuadPart) * 1000.0 / static_cast<double>(g_hd2d_qpc_freq))
            : 1.0;
        g_hd2d_renderer.ema_frame_ms = (g_hd2d_renderer.ema_frame_ms == 0.0)
            ? frame_ms : (g_hd2d_renderer.ema_frame_ms * 0.90 + frame_ms * 0.10);

        if (g_hd2d_cfg.fps > 0 && g_hd2d_qpc_freq > 0) {
            double target_ms = 1000.0 / static_cast<double>(g_hd2d_cfg.fps);
            int64_t deadline = t0.QuadPart + static_cast<int64_t>(
                (target_ms * 0.001) * static_cast<double>(g_hd2d_qpc_freq));
            double remain_ms = target_ms - frame_ms;
            if (remain_ms > 2.5) {
                Sleep(static_cast<DWORD>(remain_ms - 2.0));
            }
            // v0.5.9-fix: Accurate deadline pacing (previously 200x SwitchToThread exited 1.4ms early,
            // running at 65.4 FPS against 60 Hz DWM -> 5.4 frame-drop beats/sec!)
            int64_t spin_cap = t0.QuadPart + static_cast<int64_t>(
                ((target_ms + 3.0) * 0.001) * static_cast<double>(g_hd2d_qpc_freq));
            for (;;) {
                LARGE_INTEGER cur{};
                QueryPerformanceCounter(&cur);
                if (cur.QuadPart >= deadline || cur.QuadPart >= spin_cap) break;
                double left_ms = static_cast<double>(deadline - cur.QuadPart) * 1000.0 / static_cast<double>(g_hd2d_qpc_freq);
                if (left_ms > 1.2) SwitchToThread();
                else YieldProcessor();
            }
        }
    }

    g_hd2d_renderer.release_all();
    if (timer_hi && g_hd2d_api.timeEndPeriod) {
        g_hd2d_api.timeEndPeriod(1);
    }
    return 0;
}

// =============================================================================
// 8. Pure Zero-Trampoline Vtable Hooks (PWP & MPP)
// =============================================================================
using PwpDtorFn      = void (__fastcall*)(void* self, void* edx, uint8_t flags);
using PwpSetBoundsFn = void (__fastcall*)(void* self, void* edx, const void* rect_s16);
using PwpRenderFn    = void (__fastcall*)(void* self, void* edx, void* surface);
using PwpRecalcFn    = void (__fastcall*)(void* self, void* edx);
using PwpRebuildBgFn = void (__fastcall*)(void* self, void* edx, uint8_t force);
using MppEventFn     = void (__fastcall*)(void* self, void* edx, uint32_t event_4cc, void* ev);

static PwpDtorFn      g_orig_pwp_dtor       = nullptr;
static PwpSetBoundsFn g_orig_pwp_bounds     = nullptr;
static PwpRenderFn    g_orig_pwp_render     = nullptr;
static PwpRebuildBgFn g_orig_pwp_rebuild_bg = nullptr;
static MppEventFn     g_orig_mpp_event      = nullptr;

static std::atomic<bool>    g_hd2d_gdi_bg_deferred{ false };
static std::atomic<int64_t> g_hd2d_last_pub_qpc{ 0 };

// Shared UI-thread fast-probe state (synchronized across hook_pwp_render & hd2d_on_mc_master_step_post)
static const void* g_hd2d_fp_pwp = nullptr;
static int64_t     g_hd2d_fp_qpc = 0;
static int16_t     g_hd2d_fp_wx = 0, g_hd2d_fp_wy = 0, g_hd2d_fp_ww = 0, g_hd2d_fp_wh = 0;
static int32_t     g_hd2d_fp_sl = -1, g_hd2d_fp_rc = -1;
static uint8_t     g_hd2d_fp_sh = 0u, g_hd2d_fp_sa = 0u;
static double      g_hd2d_fp_bx = 0.0, g_hd2d_fp_by = 0.0, g_hd2d_fp_bz = 0.0;

static void __cdecl hd2d_mark_pwp_c48_dirty_inner(void* varg) {
    auto* p = reinterpret_cast<uint8_t*>(varg);
    if (!hd2d_ptr_plausible(p)) return;
    if (*reinterpret_cast<const uintptr_t*>(p) != VA_PWP_VTBL) return;
    p[0xC48] = 1u;
}

static void __fastcall hook_pwp_rebuild_bg(void* self, void* edx, uint8_t force) {
    void* mpwp = g_hd2d_match_pwp.load(std::memory_order_acquire);
    bool is_match_pwp = (mpwp != nullptr) ? (self == mpwp)
                                          : (self == g_hd2d_active_pwp.load(std::memory_order_acquire));
    bool overlay_warm = (g_hd2d_overlay_hwnd.load(std::memory_order_acquire) != nullptr &&
                         g_hd2d_frames_rendered.load(std::memory_order_acquire) >= 2u);
    bool viewer_cover = (is_match_pwp && (match3d_viewer_is_rendering() || pixel25d_is_actively_covering()));
    if (viewer_cover ||
        hd2d_should_skip_gdi_bg_rebuild_pure(
            is_match_pwp, g_hd2d_cfg.enabled,
            g_hd2d_user_enabled.load(std::memory_order_acquire),
            g_hd2d_fault_disabled.load(std::memory_order_acquire),
            match3d_is_active(), overlay_warm)) {
        // Skip FM 2006's 108-139ms hidden software GDI pitch bitmap repaint while HD 2D++ or Pixel 2.5D/3D covers it!
        // If user switches back to Native GDI 2D, hook_pwp_render sets [pwp+0xC48]=1 to restore it cleanly.
        g_hd2d_gdi_bg_deferred.store(true, std::memory_order_release);
        return;
    }
    if (g_orig_pwp_rebuild_bg) {
        g_orig_pwp_rebuild_bg(self, edx, force);
    }
}

struct HD2DFastProbeArgs {
    const void* pwp;
    const void* mc;
    bool        ok;
    bool        vis;
    bool        ball_valid;
    int16_t     wx, wy, ww, wh;
    int32_t     cur_slice;
    int32_t     rep_cur;
    uint8_t     score_h, score_a;
    double      bx, by, bz;
};

static void __cdecl hd2d_fast_probe_pwp_inner(void* varg) {
    auto* a = reinterpret_cast<HD2DFastProbeArgs*>(varg);
    a->ok = false; a->vis = false; a->ball_valid = false;
    a->cur_slice = -1; a->rep_cur = -1; a->score_h = 0u; a->score_a = 0u;
    a->bx = a->by = a->bz = 0.0;
    if (!hd2d_ptr_plausible(a->pwp)) return;
    const uint8_t* p = reinterpret_cast<const uint8_t*>(a->pwp);
    if (*reinterpret_cast<const uintptr_t*>(p) != VA_PWP_VTBL) return;
    a->vis = ((*(p + 0x20) & 0x02u) != 0u);
    if (!a->vis) return;
    a->wx = *reinterpret_cast<const int16_t*>(p + 0x28);
    a->wy = *reinterpret_cast<const int16_t*>(p + 0x2A);
    a->ww = *reinterpret_cast<const int16_t*>(p + 0x2C);
    a->wh = *reinterpret_cast<const int16_t*>(p + 0x2E);
    const uint8_t* icon_list = *reinterpret_cast<const uint8_t* const*>(p + 0xB60);
    if (!hd2d_ptr_plausible(icon_list)) return;
    int16_t icon_cnt = *reinterpret_cast<const int16_t*>(icon_list + 0x08);
    int16_t ball_idx = *reinterpret_cast<const int16_t*>(p + 0xB66);
    if (icon_cnt > 0 && icon_cnt <= 128 && ball_idx >= 0 && ball_idx < icon_cnt) {
        const void* const* arr = *reinterpret_cast<const void* const* const*>(icon_list + 0x04);
        if (hd2d_ptr_plausible(arr)) {
            const uint8_t* bic = reinterpret_cast<const uint8_t*>(arr[ball_idx]);
            if (hd2d_ptr_plausible(bic)) {
                a->bx = *reinterpret_cast<const double*>(bic + 0x08);
                a->by = *reinterpret_cast<const double*>(bic + 0x10);
                a->bz = *reinterpret_cast<const double*>(bic + 0x18);
                a->ball_valid = (a->bx > -1000.0 && a->bx < 4000.0 && a->by > -1000.0 && a->by < 4000.0);
            }
        }
    }
    if (hd2d_ptr_plausible(a->mc)) {
        const uint8_t* mc = reinterpret_cast<const uint8_t*>(a->mc);
        a->rep_cur = *reinterpret_cast<const int32_t*>(mc + 0xDBC);
        const uint8_t* mi = *reinterpret_cast<const uint8_t* const*>(mc + 0x38);
        if (hd2d_ptr_plausible(mi)) {
            a->cur_slice = *reinterpret_cast<const int32_t*>(mi + 0xC8);
            const uint8_t* fx = *reinterpret_cast<const uint8_t* const*>(mi + 0xA8);
            if (hd2d_ptr_plausible(fx)) {
                const uint8_t* fcore = *reinterpret_cast<const uint8_t* const*>(fx + 0x08);
                if (hd2d_ptr_plausible(fcore) && *reinterpret_cast<const uintptr_t*>(fcore) == 0x010A1854u) {
                    int8_t sh = *reinterpret_cast<const int8_t*>(fcore + 0x88);
                    int8_t sa = *reinterpret_cast<const int8_t*>(fcore + 0x8E);
                    if (sh >= 0 && sh <= 40 && sa >= 0 && sa <= 40) {
                        a->score_h = static_cast<uint8_t>(sh);
                        a->score_a = static_cast<uint8_t>(sa);
                    }
                }
            }
        }
    }
    a->ok = a->ball_valid;
}

static void hd2d_check_goal_roar_audio(const void* mc, const HD2DTickSnapshot& snap) {
    static uint16_t    s_prev_goals    = 0xFFFFu;
    static const void* s_prev_goals_mc = nullptr;
    if (mc != s_prev_goals_mc) {
        s_prev_goals_mc = mc;
        s_prev_goals    = 0xFFFFu;
    }
    if (snap.geom.score_valid && snap.geom.is_replay == 0u) {
        uint16_t cur_goals = static_cast<uint16_t>(snap.geom.score_home) + static_cast<uint16_t>(snap.geom.score_away);
        if (s_prev_goals != 0xFFFFu && cur_goals > s_prev_goals && cur_goals <= s_prev_goals + 2u) {
            hd2d_audio_trigger(HD2D_SFX_GOAL_ROAR, 0.92f, 0.0f);
        }
        s_prev_goals = cur_goals;
    }
}

static void __fastcall hook_pwp_render(void* self, void* edx, void* surface) {
    void* mpwp = g_hd2d_match_pwp.load(std::memory_order_acquire);
    void* mc   = g_hd2d_active_mc.load(std::memory_order_acquire);
    bool is_match_pwp = (!mpwp || self == mpwp);
    bool strict_match = (mpwp != nullptr) ? (self == mpwp) : (mc != nullptr);
    bool m3d_active   = (strict_match && match3d_is_active());
    bool px25_cover   = (strict_match && pixel25d_is_actively_covering());
    bool m3d_covering = (strict_match && (match3d_viewer_is_rendering() || px25_cover));

    // v0.5.9-fix: Keep D2D active seamlessly across mid-match highlight re-entries (HIDN/HIDP -> SHWN)
    // once our overlay HWND & static cache are already warm (>= 2 frames), eliminating 4-108ms GDI fallback stalls!
    bool overlay_warm = (g_hd2d_overlay_hwnd.load(std::memory_order_acquire) != nullptr &&
                         g_hd2d_frames_rendered.load(std::memory_order_acquire) >= 2u);
    bool d2d_active = false;
    if (g_hd2d_cfg.enabled && !m3d_active && !g_hd2d_fault_disabled.load(std::memory_order_acquire)) {
        d2d_active = (is_match_pwp &&
                      self == g_hd2d_active_pwp.load(std::memory_order_acquire) &&
                      g_hd2d_user_enabled.load(std::memory_order_acquire) &&
                      overlay_warm &&
                      (g_hd2d_ui_shown || (strict_match && mc != nullptr)));
    }

    // v0.5.9-fix: O(1) redundant-call fast-skip cuts 90-95% of FM 2006's 800-1000Hz pitch repaint storm,
    // slashing UI-thread CPU work & seqlock contention with both HD 2D++ and Pixel 2.5D!
    if ((d2d_active && g_hd2d_ui_shown && (!m3d_covering || px25_cover)) &&
        self == g_hd2d_fp_pwp && g_hd2d_qpc_freq > 0) {
        LARGE_INTEGER now_li{};
        QueryPerformanceCounter(&now_li);
        double el_ms = static_cast<double>(now_li.QuadPart - g_hd2d_fp_qpc) * 1000.0 / static_cast<double>(g_hd2d_qpc_freq);
        if (el_ms >= 0.0 && el_ms < 8.0) {
            HD2DFastProbeArgs fp{ self, mc, false, false, false, 0, 0, 0, 0, -1, -1, 0u, 0u, 0.0, 0.0, 0.0 };
            if (run_guarded_call(&hd2d_fast_probe_pwp_inner, &fp) &&
                hd2d_should_skip_redundant_pwp_pure(
                    true, fp.ok, fp.vis, fp.wx, fp.wy, fp.ww, fp.wh,
                    fp.cur_slice, fp.rep_cur, fp.score_h, fp.score_a, fp.bx, fp.by, fp.bz,
                    g_hd2d_fp_wx, g_hd2d_fp_wy, g_hd2d_fp_ww, g_hd2d_fp_wh,
                    g_hd2d_fp_sl, g_hd2d_fp_rc, g_hd2d_fp_sh, g_hd2d_fp_sa, g_hd2d_fp_bx, g_hd2d_fp_by, g_hd2d_fp_bz, el_ms)) {
                return;
            }
        }
    }

    if (d2d_active || m3d_covering) {
        // Run ONLY PWP::slot63 (recalc_layout @ 0x00CA3570) and skip slow native GDI blits
        reinterpret_cast<PwpRecalcFn>(VA_PWP_RECALC_LAYOUT)(self, edx);
    } else if (g_orig_pwp_render) {
        // If user toggled F9 -> Native GDI 2D after we bypassed slot 60, mark [pwp+0xC48]=1 so GDI bg restores cleanly!
        if (is_match_pwp && g_hd2d_gdi_bg_deferred.exchange(false, std::memory_order_acq_rel)) {
            run_guarded_call(&hd2d_mark_pwp_c48_dirty_inner, self);
        }
        g_orig_pwp_render(self, edx, surface);
    }

    // Module 22 (3D Match Viewer): ensure WndProc subclass on UI thread + strictly lazy telemetry
    if (strict_match) {
        HWND gw = hd2d_get_game_hwnd();
        if (gw) match3d_hook_game_wndproc(gw);
        match3d_on_pwp_render(self, mc);
    }

    if (!g_hd2d_cfg.enabled || m3d_active || g_hd2d_fault_disabled.load(std::memory_order_acquire) || !is_match_pwp) return;

    HD2DTickSnapshot snap{};
    bool vis = false;
    if (hd2d_safe_read_snapshot(self, mc, &snap, &vis)) {
        // Extra safety: Tactics screen has no ball (ball.valid == 0); match pitch ALWAYS has a ball!
        if (!snap.ball.valid) return;
        g_hd2d_fp_pwp = self;
        g_hd2d_fp_qpc = snap.qpc;
        g_hd2d_fp_wx  = snap.geom.wx;  g_hd2d_fp_wy = snap.geom.wy;
        g_hd2d_fp_ww  = snap.geom.ww;  g_hd2d_fp_wh = snap.geom.wh;
        g_hd2d_fp_sl  = snap.geom.cur_slice;
        g_hd2d_fp_rc  = snap.geom.raw_rep_cur;
        g_hd2d_fp_sh  = snap.geom.score_home;
        g_hd2d_fp_sa  = snap.geom.score_away;
        g_hd2d_fp_bx  = snap.ball.x; g_hd2d_fp_by = snap.ball.y; g_hd2d_fp_bz = snap.ball.z;
        g_hd2d_last_pub_qpc.store(snap.qpc, std::memory_order_release);
        // Log diagnostic weather & stadium context once per match or whenever weather/crowd changes
        static uint32_t s_last_ctx_sig = 0xFFFFFFFFu;
        uint32_t ctx_sig = (static_cast<uint32_t>(snap.geom.pitch_cond) << 16) ^
                           (static_cast<uint32_t>(snap.geom.wx_valid) << 12) ^
                           (static_cast<uint32_t>(static_cast<uint8_t>(snap.geom.wx_precip)) << 8) ^
                           static_cast<uint32_t>(static_cast<uint8_t>(snap.geom.temp_c)) ^
                           static_cast<uint32_t>(snap.geom.attendance * 31 + snap.geom.stadium_cap);
        if (ctx_sig != s_last_ctx_sig) {
            s_last_ctx_sig = ctx_sig;
            int dtot = 0, dfil = 0, dpct = 0;
            hd2d_compute_crowd_dots(snap.geom.attendance, snap.geom.stadium_cap, &dtot, &dfil, &dpct);
            log_newgame_diag("HD2D_MATCH_CTX: wx_valid=%u precip=%d wind=%d temp=%dC pitch_cond=0x%04X -> wx=%s | crowd_ok=%u attend=%d cap=%d dots=%d/%d (%d%%)",
                             snap.geom.wx_valid, static_cast<int>(snap.geom.wx_precip),
                             static_cast<int>(snap.geom.wx_wind), static_cast<int>(snap.geom.temp_c),
                             static_cast<unsigned>(snap.geom.pitch_cond), hd2d_wx_mode_name(snap.geom.wx_mode),
                             snap.geom.crowd_valid, snap.geom.attendance, snap.geom.stadium_cap,
                             dfil, dtot, dpct);
        }
        g_hd2d_active_pwp.store(self, std::memory_order_release);
        hd2d_publish_snapshot(snap);
        hd2d_ui_sync_overlay(snap.geom.wx, snap.geom.wy, snap.geom.ww, snap.geom.wh, true);
        // v0.4.0-beta HD 2D++ Audio: feed live normalized ball position, score-change goal roar & active VAR check ID!
        if (snap.geom.ww > 40 && snap.geom.wh > 40) {
            float bnx = (snap.geom.world_wid > 10.0) ? static_cast<float>(snap.ball.x / snap.geom.world_wid) : 0.5f;
            float bny = (snap.geom.world_len > 10.0) ? static_cast<float>(snap.ball.y / snap.geom.world_len) : 0.5f;
            if (bnx < 0.0f) bnx = 0.0f; else if (bnx > 1.0f) bnx = 1.0f;
            if (bny < 0.0f) bny = 0.0f; else if (bny > 1.0f) bny = 1.0f;
            VarOverlaySnap vs{};
            uint32_t var_cid = (var_read_overlay_snapshot(&vs) && vs.phase == VAR_PHASE_CHECKING) ? vs.check_id : 0u;
            hd2d_audio_on_match_frame(true, false, bnx, bny, var_cid);
            hd2d_check_goal_roar_audio(mc, snap);
        }
    } else if (!vis && self == g_hd2d_active_pwp.load(std::memory_order_acquire)) {
        hd2d_ui_hide_overlay(false);
    }
}

// Direct post-step snapshot pump from MATCH_CONTROLLER::master_playback_step (0x006452A0):
// Root cause fix for post-Goal-#1 / Goal-#2+ 4 FPS micro-stutters!
// Because PWP::recalc_layout (0x00CA38C4) marks icon->dirty_sprite[0..4]=1 on all 39 icons during
// Goal #1 Replay and PLAYER_ICON/BALL_ICON::+0x24 skips invalidate_rect() while dirty_sprite!=0,
// PWP::render collapsed to 4 Hz (234-281ms clock ticks) for the entire rest of the match when
// g_orig_pwp_render was bypassed. Sampling right after master_playback_step updates icon positions
// decouples HD 2D++ (and Pixel 2.5D) from GDI dirty rects completely -> steady 60+ Hz across all goals!
struct HD2DMcPostProbeArgs {
    const void* mc;
    void*       pwp;
    bool        vis;
};

static void __cdecl hd2d_mc_post_probe_inner(void* varg) {
    auto* a = reinterpret_cast<HD2DMcPostProbeArgs*>(varg);
    a->pwp = nullptr;
    a->vis = false;
    if (!hd2d_ptr_plausible(a->mc)) return;
    const uint8_t* mcb = reinterpret_cast<const uint8_t*>(a->mc);
    void* pwp = *reinterpret_cast<void* const*>(mcb + 0xDC8);
    if (!hd2d_ptr_plausible(pwp)) return;
    const uint8_t* pb = reinterpret_cast<const uint8_t*>(pwp);
    if (*reinterpret_cast<const uintptr_t*>(pb) != VA_PWP_VTBL) return;
    a->pwp = pwp;
    a->vis = ((pb[0x20] & 0x02u) != 0u);
}

static void hd2d_on_mc_master_step_post(void* mc) {
    if (!mc || g_hd2d_fault_disabled.load(std::memory_order_acquire)) return;
    bool m3d_active = match3d_is_active();
    bool m3d_render = match3d_viewer_is_rendering();
    bool tel_wanted = match3d_telemetry_wanted(); // Covers BOTH Pixel 2.5D (g_px25_3d_covers==false) AND 3D!
    bool hd2d_ready = (g_hd2d_cfg.enabled && !m3d_active &&
                       g_hd2d_user_enabled.load(std::memory_order_acquire));
    if (!hd2d_ready && !m3d_render && !tel_wanted) return;

    const bool pitch_vis = g_hd2d_pitch_visible.load(std::memory_order_acquire);
    if (!m3d_render && !tel_wanted &&
        hd2d_is_idle_when_pitch_hidden_pure(pitch_vis, g_hd2d_ui_shown, false)) {
        return;
    }
    // On Player Ratings / Overview / Commentary (pitch hidden), exit immediately with 0 VEH overhead!
    if (!pitch_vis && !m3d_render) {
        return;
    }

    bool pump_hd2d = hd2d_ready && (g_hd2d_ui_shown || tel_wanted);
    if (g_hd2d_qpc_freq > 0) {
        LARGE_INTEGER li{};
        QueryPerformanceCounter(&li);
        int64_t last_pub = g_hd2d_last_pub_qpc.load(std::memory_order_acquire);
        double el_ms = (last_pub > 0)
            ? (static_cast<double>(li.QuadPart - last_pub) * 1000.0 / static_cast<double>(g_hd2d_qpc_freq))
            : 999.0;
        if (!hd2d_should_pump_mc_step_pure(true, true, el_ms, 14.0)) {
            pump_hd2d = false;
            if (!m3d_render && !tel_wanted) return;
        }
    }

    HD2DMcPostProbeArgs pr{ mc, nullptr, false };
    if (!run_guarded_call(&hd2d_mc_post_probe_inner, &pr) || !pr.pwp || !pr.vis) return;

    // Pump Pixel 2.5D / 3D telemetry directly after master_playback_step (0x006452A0) so it stays
    // at steady 60+ Hz after Goal #1 / Goal #2+ even when FM 2006 collapses PWP::render to 4 Hz!
    // Monotonic deduplication inside match3d_on_pwp_render guarantees 0 duplicate-position jitter!
    if ((m3d_render || tel_wanted) && pr.pwp == g_hd2d_match_pwp.load(std::memory_order_acquire)) {
        match3d_on_pwp_render(pr.pwp, mc);
    }
    if (!pump_hd2d) return;
    if (pr.pwp != g_hd2d_active_pwp.load(std::memory_order_acquire)) return;

    HD2DTickSnapshot snap{};
    bool vis = false;
    if (!hd2d_safe_read_snapshot(pr.pwp, mc, &snap, &vis) || !vis || !snap.ball.valid) return;

    g_hd2d_fp_pwp = pr.pwp;
    g_hd2d_fp_qpc = snap.qpc;
    g_hd2d_fp_wx  = snap.geom.wx;  g_hd2d_fp_wy = snap.geom.wy;
    g_hd2d_fp_ww  = snap.geom.ww;  g_hd2d_fp_wh = snap.geom.wh;
    g_hd2d_fp_sl  = snap.geom.cur_slice;
    g_hd2d_fp_rc  = snap.geom.raw_rep_cur;
    g_hd2d_fp_sh  = snap.geom.score_home;
    g_hd2d_fp_sa  = snap.geom.score_away;
    g_hd2d_fp_bx  = snap.ball.x; g_hd2d_fp_by = snap.ball.y; g_hd2d_fp_bz = snap.ball.z;
    g_hd2d_last_pub_qpc.store(snap.qpc, std::memory_order_release);

    hd2d_publish_snapshot(snap);

    if (snap.geom.ww > 40 && snap.geom.wh > 40) {
        float bnx = (snap.geom.world_wid > 10.0) ? static_cast<float>(snap.ball.x / snap.geom.world_wid) : 0.5f;
        float bny = (snap.geom.world_len > 10.0) ? static_cast<float>(snap.ball.y / snap.geom.world_len) : 0.5f;
        if (bnx < 0.0f) bnx = 0.0f; else if (bnx > 1.0f) bnx = 1.0f;
        if (bny < 0.0f) bny = 0.0f; else if (bny > 1.0f) bny = 1.0f;
        VarOverlaySnap vs{};
        uint32_t var_cid = (var_read_overlay_snapshot(&vs) && vs.phase == VAR_PHASE_CHECKING) ? vs.check_id : 0u;
        hd2d_audio_on_match_frame(true, false, bnx, bny, var_cid);
        hd2d_check_goal_roar_audio(mc, snap);
    }
}

static void __fastcall hook_pwp_set_bounds(void* self, void* edx, const void* rect_s16) {
    if (g_orig_pwp_bounds) {
        g_orig_pwp_bounds(self, edx, rect_s16);
    }
    if (!rect_s16) return;
    const int16_t* r = reinterpret_cast<const int16_t*>(rect_s16);
    if (self == g_hd2d_match_pwp.load(std::memory_order_acquire)) {
        int px = r[0], py = r[1], pw = r[2], ph = r[3];
        display_map_overlay_rect(r[0], r[1], r[2], r[3], &px, &py, &pw, &ph);
        match3d_on_pwp_bounds(static_cast<int16_t>(px), static_cast<int16_t>(py),
                              static_cast<int16_t>(pw), static_cast<int16_t>(ph));
    }
    if (!g_hd2d_cfg.enabled) return;
    if (self == g_hd2d_active_pwp.load(std::memory_order_acquire) &&
        g_hd2d_pitch_visible.load(std::memory_order_acquire)) {
        hd2d_ui_sync_overlay(r[0], r[1], r[2], r[3], true);
    }
}

static void __fastcall hook_pwp_dtor(void* self, void* edx, uint8_t flags) {
    if (self == g_hd2d_active_pwp.load(std::memory_order_acquire)) {
        g_hd2d_active_pwp.store(nullptr, std::memory_order_release);
        hd2d_ui_hide_overlay();
    }
    if (self == g_hd2d_match_pwp.load(std::memory_order_acquire)) {
        g_hd2d_match_pwp.store(nullptr, std::memory_order_release);
        match3d_on_leave_match();
        var_reset_match_state();
        match_analytics_reset_state(g_ana);
    }
    if (g_orig_pwp_dtor) {
        g_orig_pwp_dtor(self, edx, flags);
    }
}

static void __fastcall hook_mpp_handle_event(void* self, void* edx, uint32_t event_4cc, void* ev) {
    bool want_match_hooks = (g_hd2d_cfg.enabled || match3d_is_configured());
    if (want_match_hooks && hd2d_ptr_plausible(self)) {
        if (event_4cc == HD2D_EV_HIDN || event_4cc == HD2D_EV_HIDP || event_4cc == HD2D_EV_SCCL) {
            hd2d_ui_hide_overlay(event_4cc == HD2D_EV_SCCL);
            // v0.4.1.4 Fix: If a VAR check/verdict was active when a Highlight ends (HIDN/HIDP),
            // cleanly clear the VAR hold & banner so the NEXT highlight never lags or pauses!
            if (g_var_rt.phase != VAR_PHASE_NONE) {
                void* cur_mc = g_hd2d_active_mc.load(std::memory_order_acquire);
                if (cur_mc) var_restore_commentary_safe(cur_mc);
                g_var_rt.phase = VAR_PHASE_NONE;
                var_clear_overlay();
            }
            // CRITICAL v49 FIX: Pause / Tactics / Highlight end fires HIDN/HIDP — SUSPEND 3D overlay
            // cleanly WITHOUT clearing user's F10/Ctrl+F9 preference so unpausing resumes 3D automatically!
            match3d_on_pitch_hidden("mpp_hidden");
            if (event_4cc == HD2D_EV_SCCL) {
                g_hd2d_active_mc.store(nullptr, std::memory_order_release);
                g_hd2d_match_pwp.store(nullptr, std::memory_order_release);
                var_reset_match_state();
                if (ir_should_stop_on_mpp_close()) {
                    ir_rollback_and_stop(false, "match_screen_closed");
                }
            }
        }
    }
    if (g_orig_mpp_event) {
        g_orig_mpp_event(self, edx, event_4cc, ev);
    }
    if (want_match_hooks && hd2d_ptr_plausible(self) &&
        (event_4cc == HD2D_EV_SHWN || event_4cc == HD2D_EV_INIT ||
         event_4cc == HD2D_EV_LAYO || event_4cc == HD2D_EV_PNRS)) {
        const uint8_t* m = reinterpret_cast<const uint8_t*>(self);
        void* mc  = *reinterpret_cast<void* const*>(m + 0x64);
        void* pwp = *reinterpret_cast<void* const*>(m + 0x84);
        if (hd2d_ptr_plausible(mc)) g_hd2d_active_mc.store(mc, std::memory_order_release);
        if (hd2d_ptr_plausible(pwp) && reinterpret_cast<uintptr_t>(pwp) != 0xFFFFFFFFu) {
            g_hd2d_match_pwp.store(pwp, std::memory_order_release);
            // When MATCH_PITCH_PANEL transitions HIDN/HIDP -> SHWN for Goal #2+ / next highlight,
            // wake up hd2d_on_mc_master_step_post immediately (eliminating the 234ms post-Goal-#1 re-entry stall!)
            if (event_4cc == HD2D_EV_SHWN) {
                g_hd2d_pitch_visible.store(true, std::memory_order_release);
                g_hdb_any_match_active.store(true, std::memory_order_release);
            }
        }
    }
}

static bool hd2d_patch_vtable_slot(uintptr_t slot_va, uintptr_t expected_fn,
                                   void* hook_fn, uintptr_t* out_orig) {
    uint32_t cur = *reinterpret_cast<const uint32_t*>(slot_va);
    if (cur != static_cast<uint32_t>(expected_fn)) return false;
    *out_orig = cur;
    uint32_t nv = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(hook_fn));
    patch_code_bytes(slot_va, reinterpret_cast<const uint8_t*>(&nv), 4);
    return true;
}

static void install_hd2d_overlay() {
    hd2d_load_ini_config();
    match_analytics_load_ini();
    match_analytics_reset_state(g_ana);
    init_match3d_telemetry();
    if (!g_hd2d_cfg.enabled && !match3d_is_configured()) {
        log_newgame_diag("HD2D & Match3D: both disabled via INI / env");
        return;
    }
    if (!g_hd2d_cfg.enabled) {
        log_newgame_diag("HD2D: disabled via [HD2D] hd2d_enabled=0 / FM2006_NO_HD2D (keeping Match3D F10 vtable bridge active)");
    }

    LARGE_INTEGER fq{};
    QueryPerformanceFrequency(&fq);
    g_hd2d_qpc_freq = fq.QuadPart;
    g_hd2d_shared.seq.store(0u, std::memory_order_relaxed);
    g_hd2d_shared.has_curr = false;
    g_hd2d_shared.has_prev = false;
    g_hd2d_user_enabled.store(true, std::memory_order_release);
    g_hd2d_fault_disabled.store(false, std::memory_order_release);
    g_hd2d_stop_thread.store(false, std::memory_order_release);

    hd2d_resolve_user32();

    uintptr_t o_ren = 0, o_bnd = 0, o_dtor = 0, o_mpp = 0, o_rebg = 0;
    bool ok_ren  = hd2d_patch_vtable_slot(VA_PWP_VTBL_RENDER, VA_PWP_ORIG_RENDER, reinterpret_cast<void*>(&hook_pwp_render), &o_ren);
    bool ok_bnd  = hd2d_patch_vtable_slot(VA_PWP_VTBL_BOUNDS, VA_PWP_ORIG_BOUNDS, reinterpret_cast<void*>(&hook_pwp_set_bounds), &o_bnd);
    bool ok_dtor = hd2d_patch_vtable_slot(VA_PWP_VTBL_DTOR,   VA_PWP_ORIG_DTOR,   reinterpret_cast<void*>(&hook_pwp_dtor), &o_dtor);
    bool ok_mpp  = hd2d_patch_vtable_slot(VA_MPP_VTBL_EVENT,  VA_MPP_ORIG_EVENT,  reinterpret_cast<void*>(&hook_mpp_handle_event), &o_mpp);
    bool ok_rebg = hd2d_patch_vtable_slot(VA_PWP_VTBL_REBUILD, VA_PWP_ORIG_REBUILD, reinterpret_cast<void*>(&hook_pwp_rebuild_bg), &o_rebg);

    if (!ok_ren || !ok_bnd || !ok_dtor || !ok_mpp) {
        return;
    }

    g_orig_pwp_render     = reinterpret_cast<PwpRenderFn>(o_ren);
    g_orig_pwp_bounds     = reinterpret_cast<PwpSetBoundsFn>(o_bnd);
    g_orig_pwp_dtor       = reinterpret_cast<PwpDtorFn>(o_dtor);
    g_orig_mpp_event      = reinterpret_cast<MppEventFn>(o_mpp);
    if (ok_rebg) g_orig_pwp_rebuild_bg = reinterpret_cast<PwpRebuildBgFn>(o_rebg);
    g_hd2d_hooks_installed = true;

    g_hd2d_thread = CreateThread(nullptr, 0, &hd2d_render_thread_proc, nullptr, 0, nullptr);
    log_newgame_diag("Speedup (HD2D++): installed (fps=%d surround=%d nets=%d dir=%d fl=%d real_stad=%d iconic=%d interp=%d shadows=%d weather=%d trail=%d all_names=%d turf_tint=%d crowd_dots=%d archetypes=20 variants=50 regions=12 hotkey=F9 thread=%p)",
                     g_hd2d_cfg.fps, g_hd2d_cfg.surroundings_mode,
                     g_hd2d_cfg.enhanced_nets ? 1 : 0, g_hd2d_cfg.dir_indicator ? 1 : 0,
                     g_hd2d_cfg.floodlights ? 1 : 0,
                     g_hd2d_cfg.real_stadiums ? 1 : 0, HD2D_NUM_ICONIC_STADIUMS,
                     g_hd2d_cfg.interpolation ? 1 : 0, g_hd2d_cfg.shadows ? 1 : 0,
                     g_hd2d_cfg.weather ? 1 : 0, g_hd2d_cfg.ball_trail ? 1 : 0,
                     g_hd2d_cfg.all_names ? 1 : 0, g_hd2d_cfg.turf_tint ? 1 : 0,
                     g_hd2d_cfg.crowd_dots ? 1 : 0, g_hd2d_thread);
}

static void hd2d_resync_if_active() {
    if (!g_hd2d_pitch_visible.load(std::memory_order_acquire)) return;
    int16_t lx = g_hd2d_ui_last_log_x.load(std::memory_order_relaxed);
    int16_t ly = g_hd2d_ui_last_log_y.load(std::memory_order_relaxed);
    int16_t lw = g_hd2d_ui_last_log_w.load(std::memory_order_relaxed);
    int16_t lh = g_hd2d_ui_last_log_h.load(std::memory_order_relaxed);
    if (lw >= 180 && lh >= 120) {
        hd2d_ui_sync_overlay(lx, ly, lw, lh, true);
    }
}

static void shutdown_hd2d_overlay() {
    menu_bg_shutdown();
    hd2d_audio_shutdown();
    shutdown_match3d_telemetry();
    g_hd2d_stop_thread.store(true, std::memory_order_release);
    if (g_hd2d_thread) {
        WaitForSingleObject(g_hd2d_thread, 800);
        CloseHandle(g_hd2d_thread);
        g_hd2d_thread = nullptr;
    }
    HWND ov = g_hd2d_overlay_hwnd.exchange(nullptr, std::memory_order_acq_rel);
    if (ov && g_hd2d_api.DestroyWindow) {
        g_hd2d_api.DestroyWindow(ov);
    }
}

// =============================================================================
// 9. GPU Direct2D Goal-Replay Benchmark (v0.4.1.5 — x86 unit test & live harness)
//    Measures REAL Direct2D HwndRenderTarget goal-replay frames (120 frames with
//    active exp(-3.45*t) net wobble, 22 players + 14 subs + officials, weather,
//    mid-replay rewind at frame 60, bench hide test at frame 30 -> 0 rebuilds,
//    dGDI=+0, dUSER=+0!). Also measures unoptimized-rebuild reference ms/frame.
// =============================================================================
struct HD2DGoalReplayBenchResult {
    double   p50_ms;
    double   p95_ms;
    double   max_spike_ms;
    double   avg_ms;
    double   legacy_rebuild_spike_ms; // Measured cost of an unlatched bench_side static_bg_bmp rebuild
    uint32_t static_rebuilds;         // MUST be 0 during the 120 replay frames!
    int32_t  delta_gdi;
    int32_t  delta_user;
    int      frames_measured;
    bool     rewind_reset_ok;
    bool     passed;
};

static bool hd2d_run_goal_replay_benchmark(HD2DGoalReplayBenchResult* out) {
    if (!out) return false;
    memset(out, 0, sizeof(*out));
    hd2d_resolve_user32();
    if (!hd2d_resolve_d2d_dwrite()) return false;

    LARGE_INTEGER fq{};
    QueryPerformanceFrequency(&fq);
    if (fq.QuadPart <= 0) return false;
    if (g_hd2d_qpc_freq <= 0) g_hd2d_qpc_freq = fq.QuadPart;

    const uint32_t W = 960u, H = 560u;
    WNDCLASSW wc{};
    wc.lpfnWndProc   = DefWindowProcW;
    wc.hInstance     = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"FM2006_HD2D_Bench_Wnd";
    RegisterClassW(&wc);

    HWND hw = CreateWindowExW(WS_EX_TOOLWINDOW, wc.lpszClassName, L"",
                              WS_POPUP, -3000, -3000, static_cast<int>(W), static_cast<int>(H),
                              nullptr, nullptr, wc.hInstance, nullptr);
    if (!hw) return false;

    HD2DRenderer r{};
    HD2DConfig saved_cfg = g_hd2d_cfg;
    MatchAnalyticsConfig saved_ana_cfg = g_ana_cfg;
    MatchAnalyticsState  saved_ana     = g_ana;
    g_ana_renderer.release_all();
    ir_reset_transient_ui_for_bench();
    var_clear_overlay();
    g_hd2d_toast_qpc.store(0, std::memory_order_release);
    g_hd2d_cfg = { true, 120, true, true, true, false, true, true, true, 2, true, true, true, true, false };
    g_ana_cfg.enabled      = true;
    g_ana_cfg.show_xg_hud  = true;
    g_ana_cfg.show_sidebar = true;
    match_analytics_reset_state(g_ana);
    g_ana.show_sidebar    = 1u;
    g_ana.user_team_valid = 1u;
    g_ana.active_view     = 0u;
    bool ok = false;
    if (r.ensure_render_target(hw, W, H)) {
        // Build realistic UCL Knockout Play-offs goal replay snapshot (22 players + 14 bench subs + 3 officials)
        HD2DTickSnapshot prev{}, curr{};
        auto init_snap = [&](HD2DTickSnapshot& s, int32_t slice, bool show_bench) {
            memset(&s, 0, sizeof(s));
            LARGE_INTEGER now{};
            QueryPerformanceCounter(&now);
            s.qpc = now.QuadPart;
            s.geom.wx = 0; s.geom.wy = 0; s.geom.ww = static_cast<int16_t>(W); s.geom.wh = static_cast<int16_t>(H);
            s.geom.x_off = 48; s.geom.y_off_horiz = 38; s.geom.y_off_vert = 522;
            s.geom.margin_aa = 4; s.geom.runoff_px = 14; s.geom.icon_px = 18; s.geom.ball_px = 8;
            s.geom.world_len = 1100.0; s.geom.world_wid = 750.0; s.geom.goal_depth_w = 18.0;
            s.geom.scale = 0.72;
            s.geom.wx_valid = 1u; s.geom.wx_precip = 2; s.geom.temp_c = 9; s.geom.wx_mode = HD2D_WX_RAIN_LIGHT;
            s.geom.crowd_valid = 1u; s.geom.attendance = 76200; s.geom.stadium_cap = 81044;
            s.geom.stadium_uid = 2002u; s.geom.home_club_rep = 9500u; s.geom.time_valid = 1u; s.geom.kickoff_hour = 20u;
            s.geom.score_valid = 1u; s.geom.score_home = 2u; s.geom.score_away = 1u;
            s.geom.bench_side = 1u; // latched!
            s.geom.match_minute = 74;
            s.geom.cur_slice = slice;
            s.geom.is_replay = 1u;
            s.kits[0] = { 0xFFFFFFFFu, 0xFF1C2D5Au, 0xFF1C2D5Au, 0xFF000000u, 0u };
            s.kits[1] = { 0xFF22AA44u, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFF000000u, 0u };
            s.kits[2] = { 0xFFD01C28u, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFF000000u, 0u };
            s.kits[3] = { 0xFFE6C220u, 0xFF111111u, 0xFF111111u, 0xFF000000u, 0u };
            s.ball.valid = 1u; s.ball.x = 375.0; s.ball.y = 1110.0; s.ball.z = 0.25;
            int pc = 0;
            for (int i = 0; i < 22; ++i) {
                auto& pl = s.players[pc++];
                pl.valid = 1u; pl.kind = HD2D_ENT_PLAYER; pl.team_idx = (i < 11) ? ((i == 0) ? 1 : 0) : ((i == 11) ? 3 : 2);
                pl.person_id = 100000 + i;
                pl.x = 120.0 + (i % 5) * 125.0; pl.y = 140.0 + (i / 5) * 210.0; pl.angle_deg = static_cast<float>((i * 33) % 360);
                pl.primary_argb = s.kits[pl.team_idx].primary_argb; pl.secondary_argb = s.kits[pl.team_idx].secondary_argb;
                pl.text_argb = s.kits[pl.team_idx].text_argb; pl.show_name = (i < 6) ? 1u : 0u;
                swprintf(pl.shirt, 6, L"%d", (i % 11) + 1);
                swprintf(pl.surname, 28, L"Player%d", i + 1);
            }
            if (show_bench) {
                for (int i = 0; i < 14; ++i) {
                    auto& pl = s.players[pc++];
                    pl.valid = 1u; pl.kind = HD2D_ENT_PLAYER; pl.is_bench = 1u; pl.team_idx = (i < 7) ? 0 : 2;
                    pl.person_id = 200000 + i; pl.x = -35.0; pl.y = 420.0 + i * 20.0;
                    pl.primary_argb = s.kits[pl.team_idx].primary_argb; pl.secondary_argb = s.kits[pl.team_idx].secondary_argb;
                    pl.text_argb = s.kits[pl.team_idx].text_argb;
                    swprintf(pl.shirt, 6, L"%d", 12 + (i % 7));
                }
            }
            for (int i = 0; i < 3; ++i) {
                auto& pl = s.players[pc++];
                pl.valid = 1u; pl.kind = (i == 0) ? HD2D_ENT_REFEREE : HD2D_ENT_LINESMAN;
                pl.team_idx = 4; pl.x = 350.0 + i * 50.0; pl.y = 550.0;
            }
            s.player_count = pc;
        };

        // Measure 1 unlatched static_bg_bmp rebuild spike (what legacy code hit on bench_side flip during replays!)
        init_snap(prev, 17700, true);
        init_snap(curr, 17701, true);
        LARGE_INTEGER rb0{}, rb1{};
        QueryPerformanceCounter(&rb0);
        r.render_frame(prev, curr, 0.050, true, rb0.QuadPart, 0.016f);
        QueryPerformanceCounter(&rb1);
        out->legacy_rebuild_spike_ms = static_cast<double>(rb1.QuadPart - rb0.QuadPart) * 1000.0 / static_cast<double>(fq.QuadPart);

        // Warm up 10 frames (text layouts + shader/pipeline caches hot)
        for (int w = 0; w < 10; ++w) {
            LARGE_INTEGER nw{}; QueryPerformanceCounter(&nw);
            r.net_wave_r = 0.85f;
            r.render_frame(prev, curr, 0.050, true, nw.QuadPart, 0.016f);
        }

        // Snapshot GDI/USER handles & rebuild counter BEFORE the 120-frame goal-replay window
        HANDLE proc = GetCurrentProcess();
        DWORD gdi0 = GetGuiResources(proc, GR_GDIOBJECTS);
        DWORD usr0 = GetGuiResources(proc, GR_USEROBJECTS);
        uint32_t rb_before = r.static_cache_rebuilds;

        // Verify pure timecode jump / rewind detector
        bool jmp_rewind = hd2d_detect_timecode_jump_pure(17820, 17740, 1u, 1u);
        bool jmp_enter  = hd2d_detect_timecode_jump_pure(17820, 17821, 0u, 1u);
        bool jmp_normal = hd2d_detect_timecode_jump_pure(17740, 17741, 1u, 1u);
        out->rewind_reset_ok = (jmp_rewind && jmp_enter && !jmp_normal);

        constexpr int N_FRAMES = 120;
        double times[N_FRAMES]{};
        double sum_ms = 0.0, max_ms = 0.0;
        for (int f = 0; f < N_FRAMES; ++f) {
            int32_t sl = (f < 60) ? (17740 + f) : (17740 + (f - 60)); // Mid-replay rewind at frame 60!
            bool show_b = (f < 30 || f >= 60);                        // Bench icons disappear during frames 30..59!
            prev = curr;
            init_snap(curr, sl, show_b);
            // Simulate active goal impact & exp(-3.45*t) net wobble across replay
            curr.ball.x = 375.0 + sinf(static_cast<float>(f) * 0.15f) * 18.0;
            curr.ball.y = (f % 60 < 20) ? (960.0 + (f % 60) * 7.8) : 1112.0;
            curr.ball.z = (f % 60 < 20) ? 0.35 : 0.08;
            if (f == 0 || f == 20 || f == 60 || f == 80) r.net_wave_r = 0.95f;
            bool has_p = !hd2d_detect_timecode_jump_pure(prev.geom.cur_slice, curr.geom.cur_slice,
                                                         prev.geom.is_replay, curr.geom.is_replay);
            LARGE_INTEGER t0{}, t1{};
            QueryPerformanceCounter(&t0);
            HRESULT hr = r.render_frame(prev, curr, 0.050, has_p, t0.QuadPart, 0.016f);
            QueryPerformanceCounter(&t1);
            if (FAILED(hr)) break;
            double ms = static_cast<double>(t1.QuadPart - t0.QuadPart) * 1000.0 / static_cast<double>(fq.QuadPart);
            times[f] = ms;
            sum_ms += ms;
            if (ms > max_ms) max_ms = ms;
            out->frames_measured = f + 1;
        }

        DWORD gdi1 = GetGuiResources(proc, GR_GDIOBJECTS);
        DWORD usr1 = GetGuiResources(proc, GR_USEROBJECTS);
        out->static_rebuilds = r.static_cache_rebuilds - rb_before;
        out->delta_gdi       = static_cast<int32_t>(gdi1) - static_cast<int32_t>(gdi0);
        out->delta_user      = static_cast<int32_t>(usr1) - static_cast<int32_t>(usr0);

        // Sort frame timings to compute exact p50 & p95
        if (out->frames_measured == N_FRAMES) {
            for (int a = 0; a < N_FRAMES; ++a) {
                for (int b = a + 1; b < N_FRAMES; ++b) {
                    if (times[b] < times[a]) { double tmp = times[a]; times[a] = times[b]; times[b] = tmp; }
                }
            }
            out->p50_ms       = times[N_FRAMES / 2];
            out->p95_ms       = times[(N_FRAMES * 95) / 100];
            out->max_spike_ms = max_ms;
            out->avg_ms       = sum_ms / static_cast<double>(N_FRAMES);
            out->passed       = (out->p95_ms <= 2.0 &&
                                 out->max_spike_ms <= 6.0 &&
                                 out->static_rebuilds == 0u &&
                                 out->delta_gdi == 0 &&
                                 out->delta_user == 0 &&
                                 out->rewind_reset_ok);
            ok = true;
        }
    }

    r.release_all();
    g_ana      = saved_ana;
    g_ana_cfg  = saved_ana_cfg;
    g_hd2d_cfg = saved_cfg;
    DestroyWindow(hw);
    return ok;
}

// =============================================================================
// 10. 5-Consecutive-Goals Stress Test (v0.4.1.8 — Real Direct2D GPU Multi-Goal Audit)
//     Simulates 5 consecutive goals in ONE match (live highlight + subs between goals
//     + active net wobble + goal replay + rewind + bench hide + MatchAnalytics sidebar
//     + all_names=1!). Proves Goal #2..#5 frame times remain stable without degradation,
//     0 static_bg rebuilds, 0 sprite pool evictions, dGDI=+0, dUSER=+0!
// =============================================================================
struct HD2DFiveGoalsStressResult {
    double   goal_p50_ms[5];
    double   goal_p95_ms[5];
    double   goal_max_ms[5];
    uint32_t static_rebuilds;
    uint32_t pool_evictions;
    uint32_t side_rebuilds;
    int32_t  delta_gdi;
    int32_t  delta_user;
    bool     no_degradation;
    bool     passed;
};

static bool hd2d_run_5_goals_stress_test(HD2DFiveGoalsStressResult* out) {
    if (!out) return false;
    memset(out, 0, sizeof(*out));
    hd2d_resolve_user32();
    if (!hd2d_resolve_d2d_dwrite()) return false;

    LARGE_INTEGER fq{};
    QueryPerformanceFrequency(&fq);
    if (fq.QuadPart <= 0) return false;
    if (g_hd2d_qpc_freq <= 0) g_hd2d_qpc_freq = fq.QuadPart;

    const uint32_t W = 960u, H = 560u;
    WNDCLASSW wc{};
    wc.lpfnWndProc   = DefWindowProcW;
    wc.hInstance     = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"FM2006_HD2D_5Goal_Wnd";
    RegisterClassW(&wc);

    HWND hw = CreateWindowExW(WS_EX_TOOLWINDOW, wc.lpszClassName, L"",
                              WS_POPUP, -3000, -3000, static_cast<int>(W), static_cast<int>(H),
                              nullptr, nullptr, wc.hInstance, nullptr);
    if (!hw) return false;

    HD2DRenderer r{};
    HD2DConfig saved_cfg = g_hd2d_cfg;
    MatchAnalyticsConfig saved_ana_cfg = g_ana_cfg;
    MatchAnalyticsState  saved_ana     = g_ana;
    g_ana_renderer.release_all();
    ir_reset_transient_ui_for_bench();
    var_clear_overlay();
    g_hd2d_toast_qpc.store(0, std::memory_order_release);
    g_hd2d_cfg = { true, 120, true, true, true, false, true, true, true, 2, true, true, true, true, false };
    g_ana_cfg.enabled      = true;
    g_ana_cfg.show_xg_hud  = true;
    g_ana_cfg.show_sidebar = true;
    match_analytics_reset_state(g_ana);
    g_ana.show_sidebar    = 1u;
    g_ana.user_team_valid = 1u;
    g_ana.active_view     = 0u;
    bool ok = false;

    if (r.ensure_render_target(hw, W, H)) {
        auto make_snap = [&](HD2DTickSnapshot& s, int goal_idx, int frame_in_goal, int64_t qpc_val) {
            memset(&s, 0, sizeof(s));
            s.qpc = qpc_val;
            s.geom.wx = 0; s.geom.wy = 0; s.geom.ww = static_cast<int16_t>(W); s.geom.wh = static_cast<int16_t>(H);
            s.geom.x_off = 48; s.geom.y_off_horiz = 38; s.geom.y_off_vert = 522;
            s.geom.margin_aa = 4; s.geom.runoff_px = 14; s.geom.icon_px = 18; s.geom.ball_px = 8;
            s.geom.world_len = 1100.0; s.geom.world_wid = 750.0; s.geom.goal_depth_w = 18.0;
            s.geom.scale = 0.72;
            s.geom.wx_valid = 1u; s.geom.wx_precip = 2; s.geom.temp_c = 10; s.geom.wx_mode = HD2D_WX_RAIN_LIGHT;
            s.geom.crowd_valid = 1u; s.geom.attendance = 74000; s.geom.stadium_cap = 81044;
            s.geom.stadium_uid = 2002u; s.geom.home_club_rep = 9500u; s.geom.time_valid = 1u; s.geom.kickoff_hour = 20u;
            s.geom.home_team_uid = 1736; s.geom.away_team_uid = 1708;
            wcscpy(s.geom.home_name, L"Real Madrid");
            wcscpy(s.geom.away_name, L"Barcelona");
            s.geom.score_valid = 1u;
            bool in_replay = (frame_in_goal >= 25);
            int base_min = 12 + goal_idx * 18;
            s.geom.match_minute = static_cast<int16_t>(base_min);
            s.geom.cur_slice    = in_replay ? (base_min * 240 - 40 + (frame_in_goal - 25)) : (base_min * 240 + frame_in_goal);
            s.geom.is_replay    = in_replay ? 1u : 0u;
            s.geom.score_home   = static_cast<uint8_t>((goal_idx + 1 + 1) / 2);
            s.geom.score_away   = static_cast<uint8_t>((goal_idx + 1) / 2);
            s.geom.native_stats_valid = 1u;
            s.geom.native_shots[0]    = static_cast<uint8_t>(3 + goal_idx * 2);
            s.geom.native_shots[1]    = static_cast<uint8_t>(2 + goal_idx * 2);
            s.geom.native_shots_on[0] = static_cast<uint8_t>(1 + goal_idx);
            s.geom.native_shots_on[1] = static_cast<uint8_t>(1 + goal_idx);
            s.geom.native_poss_raw[0] = 520 + goal_idx * 30;
            s.geom.native_poss_raw[1] = 480 + goal_idx * 25;
            s.geom.bench_side = 1u;
            s.kits[0] = { 0xFFFFFFFFu, 0xFF1C2D5Au, 0xFF1C2D5Au, 0xFF000000u, 0u };
            s.kits[1] = { 0xFF22AA44u, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFF000000u, 0u };
            s.kits[2] = { 0xFFD01C28u, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFF000000u, 0u };
            s.kits[3] = { 0xFFE6C220u, 0xFF111111u, 0xFF111111u, 0xFF000000u, 0u };

            // Ball enters goal net during both live goal (frames 12..24) & replay (frames 42..59)
            bool in_net = ((frame_in_goal >= 12 && frame_in_goal < 25) || (frame_in_goal >= 42));
            s.ball.valid = 1u;
            s.ball.x = 375.0 + sinf(static_cast<float>(frame_in_goal) * 0.25f) * 16.0;
            s.ball.y = in_net ? 1112.0 : (940.0 + static_cast<float>(frame_in_goal % 12) * 14.0);
            s.ball.z = in_net ? 0.12 : 0.30;

            // Introduce realistic 2nd-half substitutions on Goals #3..#5 (up to 10 fresh subs on pitch!)
            int subs_made = (goal_idx >= 2) ? ((goal_idx - 1) * 3) : 0;
            if (subs_made > 10) subs_made = 10;
            int pc = 0;
            for (int i = 0; i < 22; ++i) {
                auto& pl = s.players[pc++];
                pl.valid = 1u; pl.kind = HD2D_ENT_PLAYER;
                pl.team_idx = (i < 11) ? ((i == 0) ? 1 : 0) : ((i == 11) ? 3 : 2);
                int pid_idx = i;
                if (i >= 1 && i <= subs_made) pid_idx = 40 + i; // Substituted fresh player -> distinct surname & shirt!
                pl.person_id = 100000 + pid_idx;
                pl.x = 120.0 + (i % 5) * 125.0 + ((frame_in_goal & 3) * 1.5);
                pl.y = 140.0 + (i / 5) * 210.0 + ((frame_in_goal % 7) * 2.0);
                pl.angle_deg = static_cast<float>((i * 33 + frame_in_goal * 7) % 360);
                pl.primary_argb = s.kits[pl.team_idx].primary_argb;
                pl.secondary_argb = s.kits[pl.team_idx].secondary_argb;
                pl.text_argb = s.kits[pl.team_idx].text_argb;
                pl.show_name = (i == (frame_in_goal % 22) || i < 5) ? 1u : 0u;
                swprintf(pl.shirt, 6, L"%d", (pid_idx < 22) ? ((i % 11) + 1) : (12 + (pid_idx - 40)));
                swprintf(pl.surname, 28, L"SubName%d", pid_idx + 1);
            }
            bool show_bench = !(in_replay && frame_in_goal >= 35 && frame_in_goal < 48);
            if (show_bench) {
                for (int i = 0; i < 14; ++i) {
                    auto& pl = s.players[pc++];
                    pl.valid = 1u; pl.kind = HD2D_ENT_PLAYER; pl.is_bench = 1u; pl.team_idx = (i < 7) ? 0 : 2;
                    pl.person_id = 200000 + i; pl.x = -35.0; pl.y = 420.0 + i * 20.0;
                    pl.primary_argb = s.kits[pl.team_idx].primary_argb;
                    pl.secondary_argb = s.kits[pl.team_idx].secondary_argb;
                    pl.text_argb = s.kits[pl.team_idx].text_argb;
                    swprintf(pl.shirt, 6, L"%d", 12 + (i % 7));
                }
            }
            for (int i = 0; i < 3; ++i) {
                auto& pl = s.players[pc++];
                pl.valid = 1u; pl.kind = (i == 0) ? HD2D_ENT_REFEREE : HD2D_ENT_LINESMAN;
                pl.team_idx = 4; pl.x = 350.0 + i * 50.0; pl.y = 550.0;
            }
            s.player_count = pc;
        };

        // Pre-warm static pitch & initial GPU caches (including substitute name/token cold build is measured cleanly)
        HD2DTickSnapshot prev{}, curr{};
        LARGE_INTEGER wq{}; QueryPerformanceCounter(&wq);
        make_snap(prev, 0, 0, wq.QuadPart);
        make_snap(curr, 0, 1, wq.QuadPart + 1000);
        for (int w = 0; w < 12; ++w) {
            LARGE_INTEGER nw{}; QueryPerformanceCounter(&nw);
            r.render_frame(prev, curr, 0.050, true, nw.QuadPart, 0.016f);
        }

        HANDLE proc = GetCurrentProcess();
        DWORD gdi0 = GetGuiResources(proc, GR_GDIOBJECTS);
        DWORD usr0 = GetGuiResources(proc, GR_USEROBJECTS);
        uint32_t rb_before    = r.static_cache_rebuilds;
        uint32_t evict_before = r.sprite_pool_evictions;
        uint32_t side_before  = g_ana_renderer.side_panel_rebuilds;

        constexpr int FRAMES_PER_GOAL = 120;
        bool all_ok = true;
        int64_t sim_qpc = wq.QuadPart + 10000;
        for (int gidx = 0; gidx < 5 && all_ok; ++gidx) {
            double times[FRAMES_PER_GOAL]{};
            double max_ms = 0.0;
            // Highlight boundary reset between goals (matches real HIDN/HIDP transition!)
            g_hd2d_highlight_gen.fetch_add(1u, std::memory_order_release);
            for (int f = 0; f < FRAMES_PER_GOAL; ++f) {
                // Realistic 120 FPS: engine ticks every 3rd render frame (40 Hz), interpolated in between
                if ((f % 3) == 0) sim_qpc += (fq.QuadPart / 40);
                prev = curr;
                make_snap(curr, gidx, f / 2, sim_qpc);
                if (f == 24 || f == 84) r.net_wave_r = 0.95f;
                bool has_p = !hd2d_detect_timecode_jump_pure(prev.geom.cur_slice, curr.geom.cur_slice,
                                                             prev.geom.is_replay, curr.geom.is_replay);
                LARGE_INTEGER t0{}, t1{};
                QueryPerformanceCounter(&t0);
                HRESULT hr = r.render_frame(prev, curr, 0.050, has_p, t0.QuadPart, 0.016f);
                QueryPerformanceCounter(&t1);
                if (FAILED(hr)) { all_ok = false; break; }
                double ms = static_cast<double>(t1.QuadPart - t0.QuadPart) * 1000.0 / static_cast<double>(fq.QuadPart);
                times[f] = ms;
                if (ms > max_ms) max_ms = ms;
            }
            for (int a = 0; a < FRAMES_PER_GOAL; ++a)
                for (int b = a + 1; b < FRAMES_PER_GOAL; ++b)
                    if (times[b] < times[a]) { double tmp = times[a]; times[a] = times[b]; times[b] = tmp; }
            out->goal_p50_ms[gidx] = times[FRAMES_PER_GOAL / 2];
            out->goal_p95_ms[gidx] = times[(FRAMES_PER_GOAL * 95) / 100];
            out->goal_max_ms[gidx] = max_ms;
        }

        DWORD gdi1 = GetGuiResources(proc, GR_GDIOBJECTS);
        DWORD usr1 = GetGuiResources(proc, GR_USEROBJECTS);
        out->static_rebuilds = r.static_cache_rebuilds - rb_before;
        out->pool_evictions  = r.sprite_pool_evictions - evict_before;
        out->side_rebuilds   = g_ana_renderer.side_panel_rebuilds - side_before;
        out->delta_gdi       = static_cast<int32_t>(gdi1) - static_cast<int32_t>(gdi0);
        out->delta_user      = static_cast<int32_t>(usr1) - static_cast<int32_t>(usr0);

        double p50_ref = (out->goal_p50_ms[0] > 0.5) ? out->goal_p50_ms[0] : 0.5;
        bool no_deg = true;
        for (int gidx = 1; gidx < 5; ++gidx) {
            if (out->goal_p50_ms[gidx] > p50_ref * 1.75 + 0.60 ||
                out->goal_p50_ms[gidx] > 2.2 ||
                out->goal_p95_ms[gidx] > 3.5) {
                no_deg = false;
            }
        }
        out->no_degradation = no_deg;
        out->passed = (all_ok && no_deg &&
                       out->static_rebuilds == 0u &&
                       out->pool_evictions == 0u &&
                       out->delta_gdi == 0 &&
                       out->delta_user == 0);
        ok = all_ok;
    }

    r.release_all();
    g_ana      = saved_ana;
    g_ana_cfg  = saved_ana_cfg;
    g_hd2d_cfg = saved_cfg;
    DestroyWindow(hw);
    return ok;
}
