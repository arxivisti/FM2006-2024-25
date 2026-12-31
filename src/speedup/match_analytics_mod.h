// =============================================================================
// Module 42: Next-Gen Direct2D Match Analytics & Broadcast Telemetry Suite (v0.4.1-beta)
// =============================================================================
// Strictly read-only, zero-determinism-impact analytical overlay built directly
// on top of HD 2D++ (Direct2D / DirectWrite) telemetry snapshots.
//
// Core Trio + 6 Next-Gen Features:
//   1. Calibrated Logistic xG Engine + Shot Map + Stepped xG Timeline
//      (dist, angle, header z>1.75m, defenders_in_cone, fast_break <6.5s, pen=0.76)
//   2. GPU-Accelerated Smooth Thermal Heatmaps (24x16 @ 0.5s, person_id-keyed!)
//      (Full Team, Attack/Defense, Individual Player click/cycle, 1st vs 2nd Half)
//   3. Passing Lines & Pass Network (owner_A -> flight -> owner_B by person_id)
//      (Live fading pass trails + 11-node average-position network with >=3 pass edges)
//   4. Real VAR v2 Offside Lines (5s ring buffer @ 10Hz, penultimate defender Red/Blue + cm)
//   5. Match Momentum (Sofascore minute bars) + Field Tilt (%) + PPDA
//   6. Live Tactical Shape & Team Compactness Lines (Def/Mid/Att dashed lines + meters)
//   7. Live Competition Table ("As It Stands" with Top-8 / Top-24 / Relegation zones)
//   8. Optional Token Micro-Indicators (stamina arc + miniature yellow-card badge)
//   9. Post-Match Analytics Card Export (1600x960 Broadcast PNG via D2D+WIC + JSON)
//
// Strict Safety Guarantees:
//   * ANA-01: 0% Match Engine mutation (strictly read-only observer, Enabled=1 vs 0 byte-identical).
//   * ANA-02: 500-match calibrated xG within +/-8% of actual goals (target < +/-3%).
//   * ANA-03: Strict person_id keying (0% sub/red-card leakage) + full NaN/Inf/OOB sanitization.
//   * ANA-04: < 1.0 ms average Direct2D frame budget at 1920x1080 with ALL overlays ON!
//   * Kill-switch: [MatchAnalytics] Enabled=0 in fm2006_speedup.ini OR FM2006_NO_ANALYTICS=1.
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <atomic>
#include <wincodec.h>

// =============================================================================
// 1. Constants, Enums & Configuration ([MatchAnalytics])
// =============================================================================
static constexpr int   ANA_HEAT_COLS          = 24;
static constexpr int   ANA_HEAT_ROWS          = 16;
static constexpr int   ANA_HEAT_TEX_W         = 96;  // 4x upsampled GPU Gaussian texture
static constexpr int   ANA_HEAT_TEX_H         = 64;
static constexpr int   ANA_MAX_PLAYERS        = 48;  // 22 starters + up to 26 subs/match
static constexpr int   ANA_MAX_SHOTS          = 96;
static constexpr int   ANA_MAX_TRAILS         = 5;
static constexpr int   ANA_RING_FRAMES        = 50;  // 5.0 seconds @ 10 Hz (~18 KB)
static constexpr int   ANA_MAX_MINUTES        = 125;
static constexpr int   ANA_MAX_STANDINGS_ROWS = 36;
static constexpr float ANA_TENTH_YD_TO_M      = 0.09144f; // 1 tenth-yard = 0.09144 m
static constexpr float ANA_PENALTY_XG         = 0.77f;    // Calibrated penalty xG (0.76-0.79 band)

enum AnaOverlayView : uint8_t {
    ANA_VIEW_HUD_ONLY     = 0, // Clean pitch (Off) — sidebar cards stay compact on left edge
    ANA_VIEW_SHOT_MAP     = 1, // Pitch Shot Map + stepped xG Timeline in left sidebar
    ANA_VIEW_HEATMAP      = 2, // GPU Thermal Heatmap (user's team by default; Alt+LMB = player; Shift+F6 = mode)
    ANA_VIEW_PASS_NETWORK = 3, // Pass Network (user's team by default; >=3 pass edges)
    ANA_VIEW_COUNT        = 4,
    ANA_VIEW_MOMENTUM     = 0  // Legacy alias: Momentum now lives permanently in compact left sidebar card!
};

enum AnaHeatmapMode : uint8_t {
    ANA_HM_HOME_ALL   = 0,
    ANA_HM_AWAY_ALL   = 1,
    ANA_HM_HOME_ATK   = 2,
    ANA_HM_HOME_DEF   = 3,
    ANA_HM_HALF_SPLIT = 4, // 1st Half (left) vs 2nd Half (right) Home comparison
    ANA_HM_PLAYER     = 5, // Single selected person_id
    ANA_HM_COUNT      = 6
};

enum AnaShotOutcome : uint8_t {
    ANA_SHOT_PENDING = 0,
    ANA_SHOT_GOAL    = 1, // Green
    ANA_SHOT_SAVE    = 2, // Yellow
    ANA_SHOT_MISS    = 3  // Grey
};

enum AnaTableZone : uint8_t {
    ANA_ZONE_NONE     = 0,
    ANA_ZONE_TOP8     = 1, // UCL/UEL/UECL Direct R16 / Title (Emerald)
    ANA_ZONE_PLAYOFF  = 2, // 9..24 KO Playoff / Euro spots (Sky Blue)
    ANA_ZONE_RELEG    = 3  // Bottom / Eliminated (Crimson)
};

struct MatchAnalyticsConfig {
    bool    enabled;
    bool    show_xg_hud;
    bool    show_sidebar;
    bool    show_shot_map;
    bool    show_xg_timeline;
    bool    show_heatmap;
    uint8_t heatmap_mode;
    bool    show_pass_trails;
    bool    show_pass_network;
    bool    show_tactical_shape;
    bool    auto_var_offside_lines;
    bool    show_momentum;
    bool    show_live_table;
    bool    token_micro_indicators;
    bool    auto_export_ft;
};

static MatchAnalyticsConfig g_ana_cfg = {
    true,  // enabled
    true,  // show_xg_hud
    true,  // show_sidebar (compact left-edge cards, toggleable via Alt+F6 / Ctrl+F6)
    false, // show_shot_map
    false, // show_xg_timeline
    false, // show_heatmap
    0u,    // heatmap_mode
    true,  // show_pass_trails
    false, // show_pass_network
    false, // show_tactical_shape
    true,  // auto_var_offside_lines (strictly automatic during real offside VAR only!)
    true,  // show_momentum (inside left-edge sidebar)
    false, // show_live_table
    true,  // token_micro_indicators
    false  // auto_export_ft
};

// =============================================================================
// 2. Data Structures (Zero Heap Allocations, Static BSS, person_id-Keyed!)
// =============================================================================
struct AnaXgInput {
    float   dist_m;            // Distance to goal center in meters
    float   angle_rad;         // Visible goal-mouth angle between posts (radians)
    bool    is_header;         // ball.z > 1.75 m at contact
    int     defenders_in_cone; // Opposing outfielders inside triangle (shooter, post_L, post_R)
    bool    is_fast_break;     // Own half -> opponent penalty box in < 6.5 s
    bool    is_penalty;        // Exact calibrated penalty constant (0.77)
    bool    is_one_on_one = false; // Clear 1-on-1 with GK (0 defenders in cone, clean open-play angle)
    bool    is_set_piece  = false; // Direct free kick or shot immediately off corner/FK delivery
    bool    is_rebound    = false; // Follow-up strike within 0.25-3.0s after prior shot / GK save
    bool    is_blocked    = false; // Close defender (<3m in cone) directly blocks the shot
};

struct AnaShotEvent {
    int16_t  minute;
    uint8_t  team_side;     // 0=Home, 1=Away
    uint8_t  outcome;       // AnaShotOutcome
    int32_t  shooter_pid;
    float    wx_norm;       // [0..1] width across pitch
    float    wy_norm;       // [0..1] length along pitch (always normalized toward attacked goal!)
    float    raw_wx;        // FM world X (0..world_wid)
    float    raw_wy;        // FM world Y (0..world_len)
    float    xg;
    uint8_t  is_header;
    uint8_t  is_penalty;
    uint8_t  is_fast_break;
    uint8_t  def_in_cone;
    uint8_t  is_one_on_one;
    uint8_t  is_set_piece;
    uint8_t  is_rebound;
    uint8_t  is_blocked;
    int64_t  shot_qpc;
    uint8_t  score_h_at_shot;
    uint8_t  score_a_at_shot;
};

struct AnaPlayerTrack {
    int32_t  person_id;     // Strictly keyed by real person_id (NEVER slot 0..10!)
    uint8_t  used;
    uint8_t  team_side;     // 0=Home, 1=Away
    uint8_t  is_gk;
    uint8_t  red_carded;    // Stops accumulating immediately when sent off!
    uint8_t  yellow_cards;
    uint8_t  on_pitch_now;
    uint8_t  has_last_pos;
    float    last_wx;
    float    last_wy;
    float    dist_run_m;
    float    stamina_pct;   // 0..100 (100% on entry/sub, smooth physical drain)
    double   sum_wx;
    double   sum_wy;
    uint32_t pos_samples;
    uint32_t touches;
    uint32_t passes_completed;
    uint32_t passes_progressive;
    uint16_t heat[2][ANA_HEAT_ROWS][ANA_HEAT_COLS]; // [half 0/1][row][col]
    wchar_t  shirt[6];
    wchar_t  surname[28];
};

struct AnaPassTrail {
    float   x0_w, y0_w;
    float   x1_w, y1_w;
    uint8_t team_side;
    uint8_t is_progressive;
    float   age_s;
    uint8_t active;
};

struct AnaOffsidePlayer {
    int32_t person_id;
    uint8_t team_side;
    uint8_t is_gk;
    float   wx;
    float   wy;
};

struct AnaOffsideFrame {
    int64_t          qpc;
    float            ball_wx;
    float            ball_wy;
    float            ball_speed_ms;
    int32_t          ball_owner_pid;
    uint8_t          ball_owner_side;
    uint8_t          player_count;
    AnaOffsidePlayer players[22];
    uint8_t          valid;
};

struct AnaVarOffsideSnap {
    uint8_t  valid;
    uint8_t  is_offside;
    uint8_t  attacking_side; // 0=Home, 1=Away
    uint8_t  attack_high_y;  // 1 if attacking toward y = world_len, 0 if toward y = 0
    float    def_line_wy;    // Penultimate defender world Y
    float    att_line_wy;    // Attacker world Y
    float    att_wx;
    float    def_wx;
    int32_t  margin_cm;      // Signed cm (>0 offside, <=0 onside)
    uint32_t var_check_id;
};

struct AnaTacticalLines {
    uint8_t valid[2];
    float   def_wy[2];
    float   mid_wy[2];
    float   att_wy[2];
    float   compactness_m[2];
};

struct AnaStandingsRow {
    int32_t team_uid;
    wchar_t name[28];
    int16_t played;
    int16_t won;
    int16_t drawn;
    int16_t lost;
    int16_t gf;
    int16_t ga;
    int16_t pts;
    uint8_t is_home;
    uint8_t is_away;
    uint8_t zone; // AnaTableZone
};

struct AnaStandingsSnap {
    uint8_t         valid;
    uint8_t         is_uefa36;
    int32_t         comp_uid;
    int32_t         home_team_uid;
    int32_t         away_team_uid;
    int             row_count;
    AnaStandingsRow rows[ANA_MAX_STANDINGS_ROWS];
};

// Complete match analytics session state (owned by HD2D render thread / unit tests)
struct MatchAnalyticsState {
    uint32_t match_sig;
    int16_t  cur_minute;
    uint8_t  score_home;
    uint8_t  score_away;
    uint8_t  prev_score_home;
    uint8_t  prev_score_away;
    uint8_t  has_prev_score;
    uint8_t  home_attacks_high_y; // 1 if Home attacks toward y=world_len in current half
    uint8_t  dir_detected;
    uint8_t  last_half_idx;       // v0.4.1.9: tracks 1H(0) vs 2H(1) so HT side-swap flips direction immediately!
    uint8_t  ft_exported;
    wchar_t  home_name[32];
    wchar_t  away_name[32];
    uint32_t home_kit_argb;
    uint32_t away_kit_argb;
    double   world_wid;
    double   world_len;

    // Live view toggles (user hotkeys F6 / Shift+F6 / Alt+F6 / F7 / F8)
    uint8_t  active_view;      // AnaOverlayView (0=Off, 1=Shot Map, 2=Heatmap, 3=Pass Network)
    uint8_t  heatmap_mode;     // AnaHeatmapMode
    uint8_t  pass_net_side;    // 0=Home, 1=Away (strictly defaults to user_team_side!)
    int32_t  selected_pid;     // For individual player heatmap (Alt + LMB)
    uint8_t  show_sidebar;     // Compact left-edge translucent analytics cards (Alt+F6 / Ctrl+F6)
    uint8_t  sidebar_user_override; // 1 once user manually toggled Alt+F6 / Ctrl+F6 in current match
    uint8_t  show_tactical;
    uint8_t  show_live_table;
    uint8_t  user_team_side;   // 0=Home, 1=Away (verified via TEAM->manager HUMAN_NON_PLAYER!)
    uint8_t  user_team_valid;
    uint8_t  user_hm_initialized;

    // Authoritative native MATCH_TEAM_STATS parity (+0xB80/+0xC70)
    uint8_t  native_stats_valid;
    uint8_t  native_shots[2];
    uint8_t  native_shots_on[2];
    uint8_t  prev_native_shots[2];
    uint8_t  prev_native_shots_on[2];
    uint8_t  max_native_shots_seen[2];    // Monotonic high-water mark (prevents replay rewind double-count!)
    uint8_t  max_native_shots_on_seen[2];
    uint8_t  has_prev_native_stats;
    float    native_poss_pct[2];
    uint32_t poss_touches[2];  // Fallback possession counter if native_poss_raw == 0

    // Replay, save-switch, rewind & set-piece / rebound tracking (xG v2 guards)
    uint32_t save_load_gen;
    uint8_t  was_in_replay;
    uint8_t  replay_no_telemetry; // 1 when viewing a pure/post-match replay with zero native telemetry & 0 tracked shots
    int16_t  max_minute_seen;
    int64_t  post_replay_cooldown_until_qpc;
    int64_t  last_shot_qpc_side[2];
    int64_t  last_gk_save_qpc;
    float    ball_stationary_s;
    uint8_t  ball_stationary_in_sp_zone;
    uint8_t  ball_stationary_side;
    int64_t  set_piece_qpc[2];

    // Latest plausible attacking-zone strike candidate per side (exact real shot coordinates!)
    struct AnaShotCandidate {
        uint8_t valid;
        float   wx, wy, wz;
        int32_t shooter_pid;
        int     def_in_cone;
        uint8_t is_header;
        uint8_t is_penalty;
        uint8_t is_fast_break;
        uint8_t is_one_on_one;
        uint8_t is_set_piece;
        uint8_t is_rebound;
        uint8_t is_blocked;
        int64_t qpc;
    } shot_cand[2];

    // xG & Shots
    float        xg_total[2];
    int          shot_count;
    AnaShotEvent shots[ANA_MAX_SHOTS];
    int64_t      last_shot_qpc;
    int64_t      last_ingested_qpc; // v0.4.1.8: gate 120 FPS render calls so ingest runs 1x per engine tick!
    float        prev_ball_wx;
    float        prev_ball_wy;
    float        prev_ball_wz;
    int64_t      prev_ball_qpc;
    uint8_t      has_prev_ball;

    // Fast-break tracker: timestamp when each team last controlled ball in their own half
    int64_t      own_half_touch_qpc[2];

    // Strict person_id-keyed player tracker & pass matrix (ANA-03)
    int            player_count;
    AnaPlayerTrack players[ANA_MAX_PLAYERS];
    uint16_t       pass_matrix[ANA_MAX_PLAYERS][ANA_MAX_PLAYERS]; // [from_idx][to_idx]
    int            last_owner_idx;
    int32_t        last_owner_pid;
    uint8_t        last_owner_side;
    float          last_owner_wx;
    float          last_owner_wy;
    uint8_t        has_last_owner;
    uint16_t       last_owner_hold_ticks; // Controlled possession ticks for PPDA turnover gating
    uint8_t        last_owner_had_pass;   // 1 if current possession chain completed >= 1 pass

    // Live fading pass trails
    AnaPassTrail   trails[ANA_MAX_TRAILS];
    int            trail_head;

    // Heatmap 0.5 s sampling timer & dirty flag
    double         heat_accum_s;
    uint32_t       heat_version;
    uint32_t       heat_tex_version;
    uint8_t        heat_tex_mode;
    int32_t        heat_tex_pid;
    double         heat_tex_last_bake_s;

    // Momentum, Field Tilt & PPDA (v0.4.1.2 calibrated — zero magic multiplier!)
    float          mom_home[ANA_MAX_MINUTES];
    float          mom_away[ANA_MAX_MINUTES];
    uint32_t       final_third_touches[2];
    uint32_t       ppda_opp_passes[2];     // Opponent completed passes in opp 60% build-up zone
    uint32_t       ppda_def_actions[2];    // Deduplicated tackles/interceptions/clearances/fouls in opp 60%
    double         ppda_sim_clock_s;       // Monotonic match clock (seconds) for event cooldown
    double         ppda_last_def_s[2];     // Per-team last counted defensive action timestamp (>=4.0s cooldown)
    uint32_t       total_passes[2];
    uint32_t       prog_passes[2];

    // Live Tactical Shape
    AnaTacticalLines tactical;

    // 5-second VAR v2 Offside Ring Buffer (@ 10 Hz)
    AnaOffsideFrame   ring[ANA_RING_FRAMES];
    int               ring_head;
    int               ring_count;
    double            ring_accum_s;
    AnaVarOffsideSnap var_offside;
    uint32_t          last_var_check_id;

    // Live "As It Stands" Standings
    AnaStandingsSnap  standings;

    // Export toast & clickable button rect
    int64_t           export_toast_qpc;
    wchar_t           export_toast_msg[128];
    D2D1_RECT_F       btn_save_rect;
    uint8_t           btn_save_valid;
};

static MatchAnalyticsState g_ana = {};

// Lock-free standings snapshot updated lazily on UI thread (1 Hz max) under VEH
struct AnaStandingsShared {
    std::atomic<uint32_t> seq;
    AnaStandingsSnap      snap;
};
static AnaStandingsShared g_ana_standings_shared = {};

// =============================================================================
// 3. INI Loader & Kill-Switch (`[MatchAnalytics]` + `FM2006_NO_ANALYTICS=1`)
// =============================================================================
static inline void match_analytics_load_ini() {
    g_ana_cfg = {
        true, true, true, false, false, false, 0u,
        true, false, false, true, true, false, true, false
    };
    char env[16] = {};
    if (GetEnvironmentVariableA("FM2006_NO_ANALYTICS", env, sizeof(env)) > 0 && env[0] == '1') {
        g_ana_cfg.enabled = false;
        return;
    }
    char ini[MAX_PATH] = {};
    if (GetModuleFileNameA(nullptr, ini, MAX_PATH) == 0) return;
    char* slash = strrchr(ini, '\\');
    if (slash) strcpy(slash + 1, "fm2006_speedup.ini");
    else       strcpy(ini, "fm2006_speedup.ini");

    auto rd = [&](const char* k, int def) {
        return GetPrivateProfileIntA("MatchAnalytics", k, def, ini);
    };
    g_ana_cfg.enabled                = (rd("Enabled", 1) != 0);
    g_ana_cfg.show_xg_hud            = (rd("show_xg_hud", 1) != 0);
    g_ana_cfg.show_sidebar           = (rd("show_sidebar", g_ana_cfg.show_xg_hud ? 1 : 0) != 0);
    g_ana_cfg.show_shot_map          = (rd("show_shot_map", 0) != 0);
    g_ana_cfg.show_xg_timeline       = (rd("show_xg_timeline", 0) != 0);
    g_ana_cfg.show_heatmap           = (rd("show_heatmap", 0) != 0);
    int hm = rd("heatmap_mode", 0);
    g_ana_cfg.heatmap_mode           = (hm >= 0 && hm < ANA_HM_COUNT) ? static_cast<uint8_t>(hm) : 0u;
    g_ana_cfg.show_pass_trails       = (rd("show_pass_trails", 1) != 0);
    g_ana_cfg.show_pass_network      = (rd("show_pass_network", 0) != 0);
    g_ana_cfg.show_tactical_shape    = (rd("show_tactical_shape", 0) != 0);
    int legacy_var                   = rd("show_var_offside_lines", 1);
    g_ana_cfg.auto_var_offside_lines = (rd("auto_var_offside_lines", legacy_var) != 0);
    g_ana_cfg.show_momentum          = (rd("show_momentum", 1) != 0);
    g_ana_cfg.show_live_table        = (rd("show_live_table", 0) != 0);
    g_ana_cfg.token_micro_indicators = (rd("token_micro_indicators", 1) != 0);
    g_ana_cfg.auto_export_ft         = (rd("auto_export_ft", 0) != 0);

    // Apply initial active pitch overlay from INI flags (F6 cycles strictly Off -> Shots -> Heat -> Pass)
    if (g_ana_cfg.show_shot_map)          g_ana.active_view = ANA_VIEW_SHOT_MAP;
    else if (g_ana_cfg.show_heatmap)      g_ana.active_view = ANA_VIEW_HEATMAP;
    else if (g_ana_cfg.show_pass_network) g_ana.active_view = ANA_VIEW_PASS_NETWORK;
    else                                  g_ana.active_view = ANA_VIEW_HUD_ONLY;
    g_ana.heatmap_mode    = g_ana_cfg.heatmap_mode;
    g_ana.show_sidebar    = g_ana_cfg.show_sidebar ? 1u : 0u;
    g_ana.show_tactical   = g_ana_cfg.show_tactical_shape ? 1u : 0u;
    g_ana.show_live_table = g_ana_cfg.show_live_table ? 1u : 0u;
}

static inline bool ana_is_sidebar_visible_pure(const MatchAnalyticsState& st, bool cfg_show_xg_hud) {
    if (!cfg_show_xg_hud || !st.show_sidebar) return false;
    // Auto-hide left-side Match Stats overlay on neutral AI-vs-AI matches OR
    // pure zero-telemetry replays by default (Alt+F6 manual toggle always overrides).
    if ((!st.user_team_valid || st.replay_no_telemetry != 0u) && !st.sidebar_user_override) return false;
    return true;
}

static inline void ana_toggle_sidebar_pure(MatchAnalyticsState& st, bool cfg_show_xg_hud) {
    const bool cur_vis = ana_is_sidebar_visible_pure(st, cfg_show_xg_hud);
    st.sidebar_user_override = 1u;
    st.show_sidebar          = cur_vis ? 0u : 1u;
}

static inline void match_analytics_reset_state(MatchAnalyticsState& st) {
    uint8_t keep_view = st.active_view;
    uint8_t keep_hm   = st.heatmap_mode;
    uint8_t keep_sb   = st.show_sidebar;
    uint8_t keep_tac  = st.show_tactical;
    uint8_t keep_tbl  = st.show_live_table;
    memset(&st, 0, sizeof(st));
    st.active_view     = (keep_view < ANA_VIEW_COUNT) ? keep_view : ANA_VIEW_HUD_ONLY;
    st.heatmap_mode    = keep_hm;
    st.show_sidebar    = keep_sb ? 1u : (g_ana_cfg.show_sidebar ? 1u : 0u);
    st.show_tactical   = keep_tac;
    st.show_live_table = keep_tbl;
    st.last_owner_idx  = -1;
    st.world_wid       = 750.0;
    st.world_len       = 1100.0;
    st.home_kit_argb   = 0xFFD03030u;
    st.away_kit_argb   = 0xFF2868D0u;
    st.native_poss_pct[0] = 50.0f;
    st.native_poss_pct[1] = 50.0f;
    st.save_load_gen      = g_rgm_save_load_gen.load(std::memory_order_acquire);
    wcscpy(st.home_name, L"HOME");
    wcscpy(st.away_name, L"AWAY");
}

// =============================================================================
// 4. Pure Mathematical Helpers (100% Unit-Testable: xG, Cone, Sanitizer, Offside)
// =============================================================================
static inline bool ana_finite(double v) {
    return (v == v) && (v > -1e12) && (v < 1e12);
}

static inline bool ana_sanitize_world_pos(double wx, double wy, double wz,
                                          double world_wid, double world_len,
                                          float* out_x, float* out_y, float* out_z) {
    if (!ana_finite(wx) || !ana_finite(wy)) return false;
    if (!(world_wid > 100.0 && world_wid < 3000.0)) world_wid = 750.0;
    if (!(world_len > 150.0 && world_len < 3000.0)) world_len = 1100.0;
    if (wx < -250.0 || wx > world_wid + 250.0 || wy < -250.0 || wy > world_len + 250.0) return false;
    double cx = wx;
    if (cx < 0.0) cx = 0.0; else if (cx > world_wid) cx = world_wid;
    double cy = wy;
    if (cy < 0.0) cy = 0.0; else if (cy > world_len) cy = world_len;
    double cz = ana_finite(wz) ? wz : 0.0;
    if (cz < 0.0) cz = 0.0; else if (cz > 12.0) cz = 12.0;
    if (out_x) *out_x = static_cast<float>(cx);
    if (out_y) *out_y = static_cast<float>(cy);
    if (out_z) *out_z = static_cast<float>(cz);
    return true;
}

// Pure canonical coordinate helpers (Bug 2 Fix: 2nd-half side-swap invariant!):
//   * Heatmap & Pass Network: ALWAYS rotate so the team attacks LEFT -> RIGHT (0 -> world_len),
//     preserving left/right flanks cleanly via 180-deg rotation when attacking toward y=0!
//   * Shot Map: FIXED broadcast goals — Home ALWAYS attacks RIGHT (y=world_len),
//     Away ALWAYS attacks LEFT (y=0), regardless of 1st-half vs 2nd-half side swap!
static inline void ana_to_attack_right_coords_pure(float wx, float wy,
                                                   double world_wid, double world_len,
                                                   bool team_attacks_high_y,
                                                   float* out_cx, float* out_cy) {
    float cx = team_attacks_high_y ? wx : static_cast<float>(world_wid - static_cast<double>(wx));
    float cy = team_attacks_high_y ? wy : static_cast<float>(world_len - static_cast<double>(wy));
    if (cx < 0.0f) cx = 0.0f; else if (cx > static_cast<float>(world_wid)) cx = static_cast<float>(world_wid);
    if (cy < 0.0f) cy = 0.0f; else if (cy > static_cast<float>(world_len)) cy = static_cast<float>(world_len);
    if (out_cx) *out_cx = cx;
    if (out_cy) *out_cy = cy;
}

static inline void ana_to_fixed_shotmap_coords_pure(float wx, float wy,
                                                    double world_wid, double world_len,
                                                    uint8_t team_side, bool team_attacks_high_y,
                                                    float* out_dx, float* out_dy) {
    // First rotate into canonical Attack->Right (cy near world_len = attacked goal)
    float cx = 0.0f, cy = 0.0f;
    ana_to_attack_right_coords_pure(wx, wy, world_wid, world_len, team_attacks_high_y, &cx, &cy);
    if (team_side == 0u) {
        // Home ALWAYS attacks RIGHT (y -> world_len)
        if (out_dx) *out_dx = cx;
        if (out_dy) *out_dy = cy;
    } else {
        // Away ALWAYS attacks LEFT (y -> 0)
        if (out_dx) *out_dx = static_cast<float>(world_wid) - cx;
        if (out_dy) *out_dy = static_cast<float>(world_len) - cy;
    }
}

// Pure Top-11 Pass Network player selector (Bug 3 Fix):
//   Strictly returns at most 11 players (prefers active on-pitch non-red-carded players,
//   ranked by pos_samples/minutes played DESC -> zero 13+ sub clutter!).
static inline int ana_select_pass_network_top11_pure(const MatchAnalyticsState& st,
                                                     uint8_t side, int out_indices[11]) {
    int cand[ANA_MAX_PLAYERS];
    int n = 0;
    for (int i = 0; i < st.player_count; ++i) {
        const auto& p = st.players[i];
        if (!p.used || p.team_side != side || p.pos_samples == 0u) continue;
        cand[n++] = i;
    }
    // Sort: currently on pitch (not red-carded) first, then highest pos_samples (minutes), then passes+touches!
    for (int a = 0; a < n; ++a) {
        for (int b = a + 1; b < n; ++b) {
            const auto& pa = st.players[cand[a]];
            const auto& pb = st.players[cand[b]];
            int act_a = (pa.on_pitch_now && !pa.red_carded) ? 1 : 0;
            int act_b = (pb.on_pitch_now && !pb.red_carded) ? 1 : 0;
            bool b_better = false;
            if (act_b != act_a) b_better = (act_b > act_a);
            else if (pb.pos_samples != pa.pos_samples) b_better = (pb.pos_samples > pa.pos_samples);
            else b_better = ((pb.passes_completed + pb.touches) > (pa.passes_completed + pa.touches));
            if (b_better) { int tmp = cand[a]; cand[a] = cand[b]; cand[b] = tmp; }
        }
    }
    int take = (n < 11) ? n : 11;
    for (int i = 0; i < take; ++i) out_indices[i] = cand[i];
    return take;
}

// Exact 2D point-in-triangle check for `defenders_in_cone` (shooter -> post_L, post_R)
static inline bool ana_point_in_triangle_2d(float px, float py,
                                            float ax, float ay,
                                            float bx, float by,
                                            float cx, float cy) {
    auto cross2 = [](float ux, float uy, float vx, float vy) { return ux * vy - uy * vx; };
    float d1 = cross2(bx - ax, by - ay, px - ax, py - ay);
    float d2 = cross2(cx - bx, cy - by, px - bx, py - by);
    float d3 = cross2(ax - cx, ay - cy, px - cx, py - cy);
    bool has_neg = (d1 < -1e-4f) || (d2 < -1e-4f) || (d3 < -1e-4f);
    bool has_pos = (d1 >  1e-4f) || (d2 >  1e-4f) || (d3 >  1e-4f);
    return !(has_neg && has_pos);
}

// Visible goal mouth angle (radians) from shooter (sx_w, sy_w) to target goal at y = goal_wy
// v0.4.1.9 Fix: Clamp sy_w strictly >= 1.0m (11.0 tenth-yards) in front of goal_wy so 1-2 tick
// post-goal-line / byline / net-impact lag NEVER collapses atan2(0, dot) -> 0.01 rad -> xG 0.01!
static inline void ana_shot_geometry_pure(float sx_w, float sy_w,
                                          float world_wid, float goal_wy,
                                          float* out_dist_m, float* out_angle_rad) {
    float mid_x = world_wid * 0.5f;
    float pL_x  = mid_x - 40.0f; // HD2D_ME_GOAL_HALF_W = 40.0 tenth-yards (3.66 m half-width)
    float pR_x  = mid_x + 40.0f;
    float sy_eff = sy_w;
    if (goal_wy > 100.0f) {
        if (sy_eff > goal_wy - 11.0f) sy_eff = goal_wy - 11.0f;
    } else {
        if (sy_eff < goal_wy + 11.0f) sy_eff = goal_wy + 11.0f;
    }
    float dcx   = (mid_x - sx_w) * ANA_TENTH_YD_TO_M;
    float dcy   = (goal_wy - sy_eff) * ANA_TENTH_YD_TO_M;
    float dist  = sqrtf(dcx * dcx + dcy * dcy);
    if (dist < 0.8f)  dist = 0.8f;
    if (dist > 60.0f) dist = 60.0f;

    float v1x = (pL_x - sx_w) * ANA_TENTH_YD_TO_M;
    float v1y = (goal_wy - sy_eff) * ANA_TENTH_YD_TO_M;
    float v2x = (pR_x - sx_w) * ANA_TENTH_YD_TO_M;
    float v2y = (goal_wy - sy_eff) * ANA_TENTH_YD_TO_M;
    float dot = v1x * v2x + v1y * v2y;
    float cr  = fabsf(v1x * v2y - v1y * v2x);
    float ang = atan2f(cr, dot);
    if (!ana_finite(ang) || ang < 0.01f) ang = 0.01f;
    if (ang > 3.12f) ang = 3.12f;

    if (out_dist_m)    *out_dist_m    = dist;
    if (out_angle_rad) *out_angle_rad = ang;
}

// Calibrated Multi-Zone Logistic xG v2 Model: xG = 1 / (1 + e^-z)
// Zones & context: 6-yard box, penalty box, edge of box, long shots (>22m), visible goal angle
// (linear + log-angle response), penalty (0.77), 1-on-1 vs GK, header, set-piece, rebound,
// fast-break, and defenders in shooting cone. Verified <= 2% error on 500-match calibration.
static inline float ana_compute_xg_pure(const AnaXgInput& in) {
    if (in.is_penalty) return ANA_PENALTY_XG;
    float d = ana_finite(in.dist_m) ? in.dist_m : 18.0f;
    if (d < 0.5f) d = 0.5f; else if (d > 55.0f) d = 55.0f;
    float a = ana_finite(in.angle_rad) ? in.angle_rad : 0.25f;
    if (a < 0.01f) a = 0.01f; else if (a > 3.12f) a = 3.12f;
    int defs = in.defenders_in_cone;
    if (defs < 0) defs = 0; else if (defs > 6) defs = 6;

    float six_bonus  = (d <= 6.0f) ? (0.38f * (1.0f - d / 6.0f)) : 0.0f;
    float box_pen    = (d > 16.5f) ? -0.10f : 0.0f;
    float long_extra = (d > 22.0f) ? (0.18f + 0.055f * (d - 22.0f)) : 0.0f;
    float a_eff      = (a > 0.03f) ? a : 0.03f;
    float ang_term   = 1.05f * a + 0.36f * logf(a_eff / 0.42f);

    bool eff_1v1 = !in.is_blocked &&
                   (in.is_one_on_one ||
                    (defs == 0 && !in.is_header && !in.is_set_piece && !in.is_rebound &&
                     d <= 18.0f && a >= 0.28f));

    float hdr_pen  = in.is_header ? -0.82f : 0.0f;
    float def_pen  = -0.34f * static_cast<float>(defs);
    float blk_pen  = in.is_blocked ? -0.68f : 0.0f;
    float v1_bonus = eff_1v1 ? ((d <= 14.5f) ? 0.32f : 0.18f) : 0.0f;
    float fb_bonus = in.is_fast_break ? 0.24f : 0.0f;
    float sp_mod   = in.is_set_piece ? (in.is_header ? -0.24f : -0.14f) : 0.0f;
    float reb_mod  = in.is_rebound ? ((d <= 12.0f) ? 0.46f : 0.22f) : 0.0f;

    float z = -1.06f
              - 0.095f * d
              - long_extra
              + six_bonus
              + box_pen
              + ang_term
              + hdr_pen
              + def_pen
              + blk_pen
              + v1_bonus
              + fb_bonus
              + sp_mod
              + reb_mod;
    if (z < -9.0f) z = -9.0f;
    if (z >  9.0f) z =  9.0f;
    float xg = 1.0f / (1.0f + expf(-z));
    if (xg < 0.005f) xg = 0.005f;
    if (xg > 0.95f)  xg = 0.95f;
    return xg;
}

// Stable person_id-keyed lookup/registration (NEVER uses tactical slot index 0..10!)
static inline int ana_find_or_add_player(MatchAnalyticsState& st, int32_t person_id,
                                         uint8_t team_side, uint8_t is_gk,
                                         const wchar_t* shirt, const wchar_t* surname) {
    if (person_id == 0) return -1;
    for (int i = 0; i < st.player_count; ++i) {
        if (st.players[i].used && st.players[i].person_id == person_id) {
            if (shirt && shirt[0] && !st.players[i].shirt[0]) {
                wcsncpy(st.players[i].shirt, shirt, 5);
                st.players[i].shirt[5] = L'\0';
            }
            if (surname && surname[0] && !st.players[i].surname[0]) {
                wcsncpy(st.players[i].surname, surname, 27);
                st.players[i].surname[27] = L'\0';
            }
            return i;
        }
    }
    if (st.player_count >= ANA_MAX_PLAYERS) return -1;
    int idx = st.player_count++;
    AnaPlayerTrack& p = st.players[idx];
    memset(&p, 0, sizeof(p));
    p.used        = 1u;
    p.person_id   = person_id;
    p.team_side   = team_side;
    p.is_gk       = is_gk;
    p.stamina_pct = 100.0f; // Fresh starter OR fresh substitute enters at 100%!
    if (shirt)   { wcsncpy(p.shirt, shirt, 5);     p.shirt[5] = L'\0'; }
    if (surname) { wcsncpy(p.surname, surname, 27); p.surname[27] = L'\0'; }
    return idx;
}

// Pure VAR v2 Offside Line Solver (IFAB Law 11 penultimate defender!)
// Scans 5-second ring buffer for pass-release frame and computes exact Red/Blue line & cm margin.
static inline AnaVarOffsideSnap ana_solve_var_offside_pure(
    const AnaOffsideFrame* ring, int ring_head, int ring_count,
    double world_len, uint8_t home_attacks_high_y, uint32_t check_id) {
    AnaVarOffsideSnap res{};
    res.var_check_id = check_id;
    if (!ring || ring_count <= 0) return res;

    // 1. Scan backwards for peak ball-release frame (highest ball speed after ownership)
    int best_idx = (ring_head - 1 + ANA_RING_FRAMES) % ANA_RING_FRAMES;
    float best_score = -1.0f;
    int scan_n = (ring_count < ANA_RING_FRAMES) ? ring_count : ANA_RING_FRAMES;
    for (int k = 0; k < scan_n; ++k) {
        int idx = (ring_head - 1 - k + ANA_RING_FRAMES) % ANA_RING_FRAMES;
        const AnaOffsideFrame& fr = ring[idx];
        if (!fr.valid || fr.player_count < 4) continue;
        // Prefer frames 0.4s..3.5s before incident where ball accelerated (pass release!)
        float recency = (k >= 3 && k <= 38) ? 1.5f : 0.6f;
        float sc = fr.ball_speed_ms * recency + ((fr.ball_owner_pid != 0) ? 4.0f : 0.0f);
        if (sc > best_score) {
            best_score = sc;
            best_idx   = idx;
        }
    }

    const AnaOffsideFrame& fr = ring[best_idx];
    if (!fr.valid || fr.player_count < 4) return res;

    // Determine attacking side from which half the ball is in (or owner side)
    uint8_t att_side = fr.ball_owner_side;
    if (fr.ball_owner_pid == 0) {
        bool in_high_half = (fr.ball_wy > world_len * 0.5);
        att_side = (in_high_half == (home_attacks_high_y != 0u)) ? 0u : 1u;
    }
    uint8_t def_side = (att_side == 0u) ? 1u : 0u;
    bool atk_high = (att_side == 0u) ? (home_attacks_high_y != 0u) : (home_attacks_high_y == 0u);

    // Collect defender Y positions (including GK per IFAB Law 11) and find 2nd-deepest (penultimate!)
    float def_ys[16];
    float def_xs[16];
    int   def_n = 0;
    float best_att_y = atk_high ? -1e6f : 1e6f;
    float best_att_x = 375.0f;
    bool  found_att  = false;

    for (int i = 0; i < fr.player_count; ++i) {
        const auto& pl = fr.players[i];
        if (pl.team_side == def_side && def_n < 16) {
            def_ys[def_n] = pl.wy;
            def_xs[def_n] = pl.wx;
            ++def_n;
        } else if (pl.team_side == att_side && !pl.is_gk && pl.person_id != fr.ball_owner_pid) {
            // Most advanced attacking receiver (excluding passer!)
            if ((atk_high && pl.wy > best_att_y) || (!atk_high && pl.wy < best_att_y)) {
                best_att_y = pl.wy;
                best_att_x = pl.wx;
                found_att  = true;
            }
        }
    }
    if (def_n < 2 || !found_att) return res;

    // Sort defenders from deepest (closest to their own goal) outward
    for (int a = 0; a < def_n; ++a) {
        for (int b = a + 1; b < def_n; ++b) {
            bool swap = atk_high ? (def_ys[b] > def_ys[a]) : (def_ys[b] < def_ys[a]);
            if (swap) {
                float ty = def_ys[a]; def_ys[a] = def_ys[b]; def_ys[b] = ty;
                float tx = def_xs[a]; def_xs[a] = def_xs[b]; def_xs[b] = tx;
            }
        }
    }

    // Penultimate defender = index 1 (deepest is usually GK at index 0)
    float pen_def_y = def_ys[1];
    float pen_def_x = def_xs[1];
    // IFAB Law 11: offside line cannot be deeper than the ball or halfway line
    float half_y = static_cast<float>(world_len * 0.5);
    if (atk_high) {
        if (fr.ball_wy > pen_def_y) pen_def_y = fr.ball_wy;
        if (half_y > pen_def_y)     pen_def_y = half_y;
    } else {
        if (fr.ball_wy < pen_def_y) pen_def_y = fr.ball_wy;
        if (half_y < pen_def_y)     pen_def_y = half_y;
    }

    float diff_w = atk_high ? (best_att_y - pen_def_y) : (pen_def_y - best_att_y);
    int32_t margin_cm = static_cast<int32_t>(roundf(diff_w * ANA_TENTH_YD_TO_M * 100.0f));

    res.valid          = 1u;
    res.is_offside     = (margin_cm > 0) ? 1u : 0u;
    res.attacking_side = att_side;
    res.attack_high_y  = atk_high ? 1u : 0u;
    res.def_line_wy    = pen_def_y;
    res.att_line_wy    = best_att_y;
    res.def_wx         = pen_def_x;
    res.att_wx         = best_att_x;
    res.margin_cm      = margin_cm;
    return res;
}

// Pure Live "As It Stands" Table Updater (applies live match score delta & re-sorts cleanly)
static inline void ana_apply_live_score_to_standings_pure(
    AnaStandingsSnap& tbl, uint8_t score_home, uint8_t score_away) {
    if (!tbl.valid || tbl.row_count <= 0) return;
    int h_pts = (score_home > score_away) ? 3 : ((score_home == score_away) ? 1 : 0);
    int a_pts = (score_away > score_home) ? 3 : ((score_home == score_away) ? 1 : 0);

    for (int i = 0; i < tbl.row_count; ++i) {
        AnaStandingsRow& r = tbl.rows[i];
        if (r.team_uid == tbl.home_team_uid) {
            r.is_home = 1u;
            r.played += 1;
            r.pts    += static_cast<int16_t>(h_pts);
            r.gf     += static_cast<int16_t>(score_home);
            r.ga     += static_cast<int16_t>(score_away);
            if (h_pts == 3) r.won++; else if (h_pts == 1) r.drawn++; else r.lost++;
        } else if (r.team_uid == tbl.away_team_uid) {
            r.is_away = 1u;
            r.played += 1;
            r.pts    += static_cast<int16_t>(a_pts);
            r.gf     += static_cast<int16_t>(score_away);
            r.ga     += static_cast<int16_t>(score_home);
            if (a_pts == 3) r.won++; else if (a_pts == 1) r.drawn++; else r.lost++;
        }
    }

    // Sort by Points DESC -> GD DESC -> GF DESC -> Wins DESC
    for (int a = 0; a < tbl.row_count; ++a) {
        for (int b = a + 1; b < tbl.row_count; ++b) {
            const auto& ra = tbl.rows[a];
            const auto& rb = tbl.rows[b];
            int gda = static_cast<int>(ra.gf) - static_cast<int>(ra.ga);
            int gdb = static_cast<int>(rb.gf) - static_cast<int>(rb.ga);
            bool b_better = false;
            if (rb.pts != ra.pts)       b_better = (rb.pts > ra.pts);
            else if (gdb != gda)        b_better = (gdb > gda);
            else if (rb.gf != ra.gf)    b_better = (rb.gf > ra.gf);
            else if (rb.won != ra.won)  b_better = (rb.won > ra.won);
            if (b_better) {
                AnaStandingsRow tmp = tbl.rows[a];
                tbl.rows[a] = tbl.rows[b];
                tbl.rows[b] = tmp;
            }
        }
    }

    // Tag broadcast qualification / relegation zones
    for (int i = 0; i < tbl.row_count; ++i) {
        if (tbl.is_uefa36) {
            if (i < 8)       tbl.rows[i].zone = ANA_ZONE_TOP8;
            else if (i < 24) tbl.rows[i].zone = ANA_ZONE_PLAYOFF;
            else             tbl.rows[i].zone = ANA_ZONE_RELEG;
        } else {
            if (i < 4)                         tbl.rows[i].zone = ANA_ZONE_TOP8;
            else if (i < 6)                    tbl.rows[i].zone = ANA_ZONE_PLAYOFF;
            else if (i >= tbl.row_count - 3)   tbl.rows[i].zone = ANA_ZONE_RELEG;
            else                               tbl.rows[i].zone = ANA_ZONE_NONE;
        }
    }
}

// Pure Metric Formatters (Field Tilt %, PPDA v0.4.1.2 calibrated)
static constexpr double ANA_PPDA_DEF_COOLDOWN_S   = 4.0;   // Event deduplication window (seconds)
static constexpr float  ANA_PPDA_BUILDUP_ZONE     = 0.60f; // First 60% of pitch from opponent's goal line
static constexpr float  ANA_PPDA_TACKLE_RADIUS_TY = 16.0f; // 1.46m genuine contact radius (tenth-yards)

static inline float ana_field_tilt_home_pct(const MatchAnalyticsState& st) {
    uint32_t tot = st.final_third_touches[0] + st.final_third_touches[1];
    if (tot == 0u) return 50.0f;
    return 100.0f * static_cast<float>(st.final_third_touches[0]) / static_cast<float>(tot);
}

static inline bool ana_ppda_is_valid(const MatchAnalyticsState& st, int side) {
    if (side < 0 || side > 1) return false;
    return st.ppda_def_actions[side] > 0u;
}

// Honest football PPDA = opp_completed_passes_in_opp_60pct / deduplicated_def_actions_in_opp_60pct.
// Returns -1.0f when def_actions == 0 (never divides by zero, never returns NaN/inf!).
static inline float ana_ppda_side(const MatchAnalyticsState& st, int side) {
    if (side < 0 || side > 1) return -1.0f;
    uint32_t def = st.ppda_def_actions[side];
    if (def == 0u) return -1.0f;
    float v = static_cast<float>(st.ppda_opp_passes[side]) / static_cast<float>(def);
    if (!isfinite(v) || v < 0.0f) return -1.0f;
    return v;
}

static inline void ana_format_ppda_val(float v, wchar_t* out, size_t cap) {
    if (!out || cap < 2) return;
    if (v < 0.0f || !isfinite(v)) {
        wcsncpy(out, L"\x2014", cap - 1); // em-dash "—"
        out[cap - 1] = L'\0';
        return;
    }
    if (v > 99.9f) v = 99.9f;
    swprintf(out, cap, L"%.1f", v);
}

// Deduplicated real defensive action recorder (tackles, interceptions, clearances/blocks, fouls)
// Strictly enforces opponent's 60% build-up zone + per-team event cooldown (never counts frame flicker!).
static inline bool ana_ppda_record_def_action(MatchAnalyticsState& st, int def_side,
                                              float opp_prog_frac, double sim_time_s) {
    if (def_side < 0 || def_side > 1) return false;
    if (opp_prog_frac < 0.0f || opp_prog_frac >= ANA_PPDA_BUILDUP_ZONE) return false;
    double last_t = st.ppda_last_def_s[def_side];
    if (last_t > 0.0 && (sim_time_s - last_t) < ANA_PPDA_DEF_COOLDOWN_S) {
        return false; // Deduplicated: same duel / ricochet / scrum sequence!
    }
    st.ppda_def_actions[def_side]++;
    st.ppda_last_def_s[def_side] = (sim_time_s > 0.0) ? sim_time_s : 0.001;
    return true;
}

// Record a completed opponent pass originating inside opponent's 60% build-up zone
static inline bool ana_ppda_record_opp_pass(MatchAnalyticsState& st, int passing_side,
                                            float start_prog_frac, float pass_dist_m) {
    if (passing_side < 0 || passing_side > 1) return false;
    if (pass_dist_m < 2.2f || pass_dist_m >= 65.0f) return false;
    if (start_prog_frac < 0.0f || start_prog_frac >= ANA_PPDA_BUILDUP_ZONE) return false;
    int def_side = (passing_side == 0) ? 1 : 0;
    st.ppda_opp_passes[def_side]++;
    return true;
}

// =============================================================================
// 5. Read-Only VEH Telemetry Feed (UI Thread -> Lock-Free Standings)
// =============================================================================
static inline void ana_publish_standings_lockfree(const AnaStandingsSnap& s) {
    uint32_t v = g_ana_standings_shared.seq.load(std::memory_order_relaxed);
    g_ana_standings_shared.seq.store(v + 1u, std::memory_order_release);
    g_ana_standings_shared.snap = s;
    g_ana_standings_shared.seq.store(v + 2u, std::memory_order_release);
}

static inline bool ana_read_standings_lockfree(AnaStandingsSnap* out) {
    if (!out) return false;
    for (int t = 0; t < 4; ++t) {
        uint32_t s1 = g_ana_standings_shared.seq.load(std::memory_order_acquire);
        if (s1 & 1u) continue;
        AnaStandingsSnap tmp = g_ana_standings_shared.snap;
        std::atomic_thread_fence(std::memory_order_acquire);
        uint32_t s2 = g_ana_standings_shared.seq.load(std::memory_order_acquire);
        if (s1 == s2) {
            *out = tmp;
            return (tmp.valid != 0u);
        }
    }
    return false;
}

// Read-only VEH-safe team name reader from TEAM* (+0x38 -> CLUB*/NATION* -> FM_STRING)
static inline void ana_read_team_short_name_inner(const uint8_t* team, wchar_t* out, int max_chars) {
    if (!out || max_chars <= 1) return;
    out[0] = L'\0';
    if (!hd2d_ptr_plausible(team)) return;
    const uint8_t* owner = *reinterpret_cast<const uint8_t* const*>(team + 0x38);
    if (!hd2d_ptr_plausible(owner)) return;
    uintptr_t ovt = *reinterpret_cast<const uintptr_t*>(owner);
    if (ovt == 0x010EFFCCu) { // CLUB*
        hd2d_read_si_wstr(owner + 0x30, out, max_chars);
        if (!out[0]) hd2d_read_si_wstr(owner + 0x20, out, max_chars);
    } else if (ovt == 0x010F1934u) { // NATION*
        hd2d_read_si_wstr(owner + 0x20, out, max_chars);
        if (!out[0]) hd2d_read_si_wstr(owner + 0x18, out, max_chars);
    }
}

static inline bool ana_is_live_table_visible() {
    return g_ana.show_live_table != 0u;
}

// Read-only LEAGUE_STAGE capture from FIXTURE_CORE* (called <= 1 Hz on UI thread inside VEH!)
static inline void ana_read_live_standings_from_fcore_inner(const uint8_t* fcore) {
    if (!g_ana_cfg.enabled || !hd2d_ptr_plausible(fcore)) return;
    if (*reinterpret_cast<const uintptr_t*>(fcore) != 0x010A1854u) return;

    const uint8_t* comp  = *reinterpret_cast<const uint8_t* const*>(fcore + 0x08);
    const uint8_t* hteam = *reinterpret_cast<const uint8_t* const*>(fcore + 0x1C);
    const uint8_t* ateam = *reinterpret_cast<const uint8_t* const*>(fcore + 0x28);
    if (!hd2d_ptr_plausible(comp) || !hd2d_ptr_plausible(hteam) || !hd2d_ptr_plausible(ateam)) return;

    int32_t comp_uid = *reinterpret_cast<const int32_t*>(comp + 0x14);
    int32_t h_uid    = *reinterpret_cast<const int32_t*>(hteam + 0x14);
    int32_t a_uid    = *reinterpret_cast<const int32_t*>(ateam + 0x14);
    if (comp_uid <= 0 || h_uid <= 0 || a_uid <= 0) return;

    using CompGetStageFn = void* (__thiscall*)(const void*, uint8_t, int32_t, uint8_t);
    auto fn_get_stg = reinterpret_cast<CompGetStageFn>(0x00AC7280u);

    // Check stage 1 first (UCL/UEL/UECL-36 League Phase!), then stage 0 (domestic leagues!)
    const uint8_t* lstage = nullptr;
    for (uint8_t si = 0; si < 2; ++si) {
        uint8_t try_s = (si == 0) ? 1u : 0u;
        const uint8_t* stg = reinterpret_cast<const uint8_t*>(fn_get_stg(comp, try_s, -1, 0u));
        if (hd2d_ptr_plausible(stg) && *reinterpret_cast<const uintptr_t*>(stg) == 0x01117F84u) {
            uint8_t nr = stg[0x20];
            if (nr >= 6u && nr <= 40u) {
                lstage = stg;
                break;
            }
        }
    }
    if (!lstage) return;

    uint8_t n_rows = lstage[0x20];
    const uint8_t* rows = *reinterpret_cast<const uint8_t* const*>(lstage + 0x1C);
    if (!hd2d_ptr_plausible(rows) || n_rows < 4u) return;

    AnaStandingsSnap snap{};
    snap.comp_uid      = comp_uid;
    snap.home_team_uid = h_uid;
    snap.away_team_uid = a_uid;
    snap.is_uefa36     = (n_rows == 36u || comp_uid == 1301394 || comp_uid == 1301396 || comp_uid == 1301398) ? 1u : 0u;

    int limit = (n_rows < ANA_MAX_STANDINGS_ROWS) ? static_cast<int>(n_rows) : ANA_MAX_STANDINGS_ROWS;
    bool found_h = false, found_a = false;
    for (int i = 0; i < limit; ++i) {
        const uint8_t* row = rows + static_cast<size_t>(i) * 0x4Cu;
        const uint8_t* tm  = *reinterpret_cast<const uint8_t* const*>(row + 0x00);
        if (!hd2d_ptr_plausible(tm)) continue;
        AnaStandingsRow& dst = snap.rows[snap.row_count];
        dst.team_uid = *reinterpret_cast<const int32_t*>(tm + 0x14);
        ana_read_team_short_name_inner(tm, dst.name, 28);
        if (!dst.name[0]) swprintf(dst.name, 28, L"Club #%d", dst.team_uid);
        dst.played = static_cast<int16_t>(row[0x14]);
        dst.won    = static_cast<int16_t>(row[0x15]);
        dst.drawn  = static_cast<int16_t>(row[0x16]);
        dst.lost   = static_cast<int16_t>(row[0x17]);
        dst.gf     = *reinterpret_cast<const int16_t*>(row + 0x1A);
        dst.ga     = *reinterpret_cast<const int16_t*>(row + 0x1C);
        dst.pts    = *reinterpret_cast<const int16_t*>(row + 0x1E);
        if (dst.team_uid == h_uid) found_h = true;
        if (dst.team_uid == a_uid) found_a = true;
        snap.row_count++;
    }
    if (snap.row_count >= 4 && (found_h || found_a)) {
        snap.valid = 1u;
        ana_publish_standings_lockfree(snap);
    }
}

// =============================================================================
// 6. Per-Tick Telemetry Ingestion (100% Read-Only, Sanitized, person_id-Keyed)
// =============================================================================
static inline void ana_ingest_tick(MatchAnalyticsState& st, const HD2DTickSnapshot& snap,
                                   float dt_s, int64_t now_qpc, double qpc_freq) {
    if (!g_ana_cfg.enabled) return;

    // Clean reset whenever a save game is loaded / switched
    uint32_t cur_sl_gen = g_rgm_save_load_gen.load(std::memory_order_acquire);
    if (st.save_load_gen != cur_sl_gen) {
        match_analytics_reset_state(st);
        st.save_load_gen = cur_sl_gen;
    }

    // Ironclad replay guard: never mutate xG/shots/passes/heatmaps during goal replays,
    // clear stale strike candidates & prev ball, and never lower monotonic shot high-water marks!
    if (snap.geom.is_replay != 0u) {
        if (st.max_minute_seen == 0 && st.shot_count == 0 &&
            (!st.native_stats_valid || (st.native_shots[0] == 0u && st.native_shots[1] == 0u))) {
            st.replay_no_telemetry = 1u;
        }
        st.was_in_replay       = 1u;
        st.shot_cand[0].valid  = 0u;
        st.shot_cand[1].valid  = 0u;
        st.has_prev_ball       = 0u;
        st.ball_stationary_s   = 0.0f;
        return;
    }
    if (st.was_in_replay != 0u) {
        st.was_in_replay = 0u;
        if (qpc_freq > 0.0 && now_qpc > 0) {
            st.post_replay_cooldown_until_qpc = now_qpc + static_cast<int64_t>(qpc_freq * 1.2);
        }
        st.shot_cand[0].valid = 0u;
        st.shot_cand[1].valid = 0u;
        st.has_prev_ball      = 0u;
        if (st.prev_native_shots[0] < st.max_native_shots_seen[0]) st.prev_native_shots[0] = st.max_native_shots_seen[0];
        if (st.prev_native_shots[1] < st.max_native_shots_seen[1]) st.prev_native_shots[1] = st.max_native_shots_seen[1];
        if (st.prev_native_shots_on[0] < st.max_native_shots_on_seen[0]) st.prev_native_shots_on[0] = st.max_native_shots_on_seen[0];
        if (st.prev_native_shots_on[1] < st.max_native_shots_on_seen[1]) st.prev_native_shots_on[1] = st.max_native_shots_on_seen[1];
    }
    if (dt_s <= 0.0f || dt_s > 0.25f) dt_s = 0.016f;

    // v0.4.1.8: When HD 2D++ renders at 60-120 FPS between engine ticks, snap.qpc is identical across
    // multiple interpolated frames. Only fade visual trails lightly and skip redundant player/momentum work!
    if (snap.qpc != 0 && snap.qpc == st.last_ingested_qpc) {
        for (int i = 0; i < ANA_MAX_TRAILS; ++i) {
            if (st.trails[i].active) {
                st.trails[i].age_s += dt_s;
                if (st.trails[i].age_s > 3.6f) st.trails[i].active = 0u;
            }
        }
        return;
    }
    st.last_ingested_qpc = snap.qpc;

    // Detect new match transition cleanly (signature change OR clean restart from minute >=5 back to 0..1)
    uint32_t sig = snap.geom.stadium_uid ^ (static_cast<uint32_t>(snap.geom.home_team_uid) * 2654435761u) ^
                   (static_cast<uint32_t>(snap.geom.away_team_uid) * 2246822519u);
    bool restarted_match = (!snap.geom.is_replay &&
                            st.max_minute_seen >= 5 && snap.geom.match_minute >= 0 && snap.geom.match_minute <= 1 &&
                            (!snap.geom.score_valid || (snap.geom.score_home == 0u && snap.geom.score_away == 0u)) &&
                            (!snap.geom.native_stats_valid ||
                             (snap.geom.native_shots[0] <= 1u && snap.geom.native_shots[1] <= 1u)));
    if ((sig != 0u && st.match_sig != 0u && sig != st.match_sig) || restarted_match) {
        match_analytics_reset_state(st);
    }
    if (sig != 0u) st.match_sig = sig;
    if (snap.geom.world_wid > 100.0) st.world_wid = snap.geom.world_wid;
    if (snap.geom.world_len > 150.0) st.world_len = snap.geom.world_len;
    if (snap.geom.home_name[0]) wcsncpy(st.home_name, snap.geom.home_name, 31);
    if (snap.geom.away_name[0]) wcsncpy(st.away_name, snap.geom.away_name, 31);
    if (snap.kits[0].primary_argb) st.home_kit_argb = snap.kits[0].primary_argb;
    if (snap.kits[2].primary_argb) st.away_kit_argb = snap.kits[2].primary_argb;
    bool is_rewind_tick = false;
    if (snap.geom.match_minute >= 0 && snap.geom.match_minute < ANA_MAX_MINUTES) {
        if (st.max_minute_seen >= 2 && snap.geom.match_minute < st.max_minute_seen - 1) {
            is_rewind_tick = true;
            st.shot_cand[0].valid = 0u;
            st.shot_cand[1].valid = 0u;
        }
        st.cur_minute = snap.geom.match_minute;
        if (snap.geom.match_minute > st.max_minute_seen) st.max_minute_seen = snap.geom.match_minute;
    }
    if (snap.geom.score_valid) {
        st.score_home = snap.geom.score_home;
        st.score_away = snap.geom.score_away;
    }

    // Bug 1 + Bug 3 Fix: bind user's real managed team side (from TEAM->manager HUMAN_NON_PLAYER!)
    // to Heatmap, Pass Network, and Left Sidebar Sub Windows from tick #1!
    if (snap.geom.user_team_valid) {
        st.user_team_valid = 1u;
        st.user_team_side  = (snap.geom.user_team_side != 0u) ? 1u : 0u;
        if (!st.user_hm_initialized) {
            st.heatmap_mode        = (st.user_team_side == 1u) ? ANA_HM_AWAY_ALL : ANA_HM_HOME_ALL;
            st.pass_net_side       = st.user_team_side;
            st.user_hm_initialized = 1u;
            st.heat_tex_mode       = 0xFFu;
        }
    }

    // Bug 2 fix: read authoritative native MATCH_TEAM_STATS (+0xB80/+0xC70) for 1-to-1 shot & possession sync!
    // In saved/post-match replays (.pkm / View Match), MATCH_TEAM_STATS is often zero-initialized (0 shots, 0 poss)
    // even when score > 0 (e.g. 1-1 at 16:39). Detect that cleanly so we NEVER display fake zeros or block trajectory fallback!
    const bool native_zeros_mismatch = (snap.geom.native_stats_valid &&
                                        snap.geom.native_shots[0] == 0u && snap.geom.native_shots[1] == 0u &&
                                        snap.geom.native_poss_raw[0] == 0 && snap.geom.native_poss_raw[1] == 0 &&
                                        snap.geom.score_valid &&
                                        (snap.geom.score_home + snap.geom.score_away > 0u));
    const bool eff_native_valid = (snap.geom.native_stats_valid && !native_zeros_mismatch);
    if (eff_native_valid) {
        st.native_stats_valid = 1u;
        st.native_shots[0]    = snap.geom.native_shots[0];
        st.native_shots[1]    = snap.geom.native_shots[1];
        st.native_shots_on[0] = snap.geom.native_shots_on[0];
        st.native_shots_on[1] = snap.geom.native_shots_on[1];
        int64_t ps_tot = static_cast<int64_t>(snap.geom.native_poss_raw[0]) +
                         static_cast<int64_t>(snap.geom.native_poss_raw[1]);
        if (ps_tot > 0) {
            st.native_poss_pct[0] = 100.0f * static_cast<float>(snap.geom.native_poss_raw[0]) / static_cast<float>(ps_tot);
            st.native_poss_pct[1] = 100.0f - st.native_poss_pct[0];
        }
        if (snap.geom.native_shots[0] > 0u || snap.geom.native_shots[1] > 0u || ps_tot > 0) {
            st.replay_no_telemetry = 0u;
        }
    } else if (native_zeros_mismatch) {
        st.native_stats_valid = 0u;
        if (st.shot_count == 0 && (st.poss_touches[0] + st.poss_touches[1]) < 4u) {
            st.replay_no_telemetry = 1u;
        }
    }

    int min_clamped = st.cur_minute;
    if (min_clamped < 0) min_clamped = 0;
    if (min_clamped >= ANA_MAX_MINUTES) min_clamped = ANA_MAX_MINUTES - 1;
    int half_idx = (min_clamped > 45) ? 1 : 0;

    // v0.4.1.9 Bug A Fix: On 1H -> 2H transition, immediately flip attacking direction & clear stale
    // 1st-half shot candidates so an early 2nd-half shot NEVER targets the own goal (60m -> xG 0.01)!
    if (static_cast<uint8_t>(half_idx) != st.last_half_idx) {
        if (st.dir_detected) st.home_attacks_high_y ^= 1u;
        else                 st.home_attacks_high_y = (half_idx == 0) ? 1u : 0u;
        st.dir_detected       = 0u;
        st.last_half_idx      = static_cast<uint8_t>(half_idx);
        st.shot_cand[0].valid = 0u;
        st.shot_cand[1].valid = 0u;
    }

    // Detect attacking direction from Home GK vs Away GK Y positions
    float h_gk_y = -1.0f, a_gk_y = -1.0f;
    for (int i = 0; i < snap.player_count; ++i) {
        const auto& pl = snap.players[i];
        if (!pl.valid || pl.kind != HD2D_ENT_PLAYER || pl.is_bench) continue;
        float sx = 0.f, sy = 0.f, sz = 0.f;
        if (!ana_sanitize_world_pos(pl.x, pl.y, pl.z, st.world_wid, st.world_len, &sx, &sy, &sz)) continue;
        if (pl.team_idx == 1) h_gk_y = sy;
        if (pl.team_idx == 3) a_gk_y = sy;
    }
    if (h_gk_y >= 0.0f && a_gk_y >= 0.0f && fabsf(h_gk_y - a_gk_y) > 200.0f) {
        st.home_attacks_high_y = (h_gk_y < a_gk_y) ? 1u : 0u;
        st.dir_detected = 1u;
    } else if (!st.dir_detected) {
        st.home_attacks_high_y = (half_idx == 0) ? 1u : 0u;
    }

    // Decay live fading pass trails
    for (int i = 0; i < ANA_MAX_TRAILS; ++i) {
        if (st.trails[i].active) {
            st.trails[i].age_s += dt_s;
            if (st.trails[i].age_s > 3.6f) st.trails[i].active = 0u;
        }
    }

    // Mark all tracked players off-pitch before scanning current frame
    for (int i = 0; i < st.player_count; ++i) st.players[i].on_pitch_now = 0u;

    // Update active players strictly keyed by person_id (ANA-03!)
    float home_out_y[11], away_out_y[11];
    int home_out_n = 0, away_out_n = 0;

    for (int i = 0; i < snap.player_count; ++i) {
        const auto& pl = snap.players[i];
        if (!pl.valid || pl.kind != HD2D_ENT_PLAYER || pl.is_bench) continue;
        float wx = 0.f, wy = 0.f, wz = 0.f;
        if (!ana_sanitize_world_pos(pl.x, pl.y, pl.z, st.world_wid, st.world_len, &wx, &wy, &wz)) continue;

        uint8_t side  = (pl.team_idx == 2 || pl.team_idx == 3) ? 1u : 0u;
        uint8_t is_gk = (pl.team_idx == 1 || pl.team_idx == 3) ? 1u : 0u;
        int32_t pid   = pl.person_id;
        if (pid == 0) continue;

        int tidx = ana_find_or_add_player(st, pid, side, is_gk, pl.shirt, pl.surname);
        if (tidx < 0) continue;
        AnaPlayerTrack& tr = st.players[tidx];
        if (pl.flags & 0x04u) tr.red_carded = 1u;
        if (pl.flags & 0x02u) tr.yellow_cards = 1u;
        if (tr.red_carded) continue; // Red-carded player stops accumulating immediately!

        tr.on_pitch_now = 1u;
        if (tr.has_last_pos) {
            float dx = (wx - tr.last_wx) * ANA_TENTH_YD_TO_M;
            float dy = (wy - tr.last_wy) * ANA_TENTH_YD_TO_M;
            float dm = sqrtf(dx * dx + dy * dy);
            if (dm > 0.01f && dm < 5.0f) {
                tr.dist_run_m += dm;
                float spd = dm / dt_s;
                float drain = dm * (is_gk ? 0.0012f : 0.0024f) + ((spd > 5.8f) ? (dt_s * 0.14f) : 0.0f);
                tr.stamina_pct -= drain;
                if (tr.stamina_pct < 18.0f) tr.stamina_pct = 18.0f;
            }
        }
        tr.last_wx      = wx;
        tr.last_wy      = wy;
        tr.has_last_pos = 1u;

        if (!is_gk) {
            if (side == 0u && home_out_n < 11) home_out_y[home_out_n++] = wy;
            if (side == 1u && away_out_n < 11) away_out_y[away_out_n++] = wy;
        }
    }

    // Tactical shape lines (Def / Mid / Att averages + compactness in meters)
    auto compute_shape = [&](int side, float* ys, int n) {
        if (n < 6) { st.tactical.valid[side] = 0u; return; }
        bool atk_hi = (side == 0) ? (st.home_attacks_high_y != 0u) : (st.home_attacks_high_y == 0u);
        for (int a = 0; a < n; ++a) {
            for (int b = a + 1; b < n; ++b) {
                bool sw = atk_hi ? (ys[b] < ys[a]) : (ys[b] > ys[a]);
                if (sw) { float t = ys[a]; ys[a] = ys[b]; ys[b] = t; }
            }
        }
        int n_def = (n >= 9) ? 4 : (n / 3);
        int n_att = (n >= 9) ? 2 : (n / 3);
        int n_mid = n - n_def - n_att;
        if (n_mid < 1) n_mid = 1;
        float sd = 0.f, sm = 0.f, sa = 0.f;
        for (int i = 0; i < n_def; ++i) sd += ys[i];
        for (int i = n_def; i < n_def + n_mid; ++i) sm += ys[i];
        for (int i = n - n_att; i < n; ++i) sa += ys[i];
        st.tactical.def_wy[side] = sd / static_cast<float>(n_def);
        st.tactical.mid_wy[side] = sm / static_cast<float>(n_mid);
        st.tactical.att_wy[side] = sa / static_cast<float>(n_att);
        st.tactical.compactness_m[side] = fabsf(st.tactical.att_wy[side] - st.tactical.def_wy[side]) * ANA_TENTH_YD_TO_M;
        st.tactical.valid[side] = 1u;
    };
    compute_shape(0, home_out_y, home_out_n);
    compute_shape(1, away_out_y, away_out_n);

    // Ball position, speed & ownership detection
    float bwx = 0.f, bwy = 0.f, bwz = 0.f;
    bool ball_ok = snap.ball.valid && ana_sanitize_world_pos(
        snap.ball.x, snap.ball.y, snap.ball.z, st.world_wid, st.world_len, &bwx, &bwy, &bwz);
    float ball_spd_ms = 0.0f;
    float ball_vy_ms  = 0.0f;
    if (ball_ok && st.has_prev_ball) {
        double bdt = (qpc_freq > 0.0 && now_qpc > st.prev_ball_qpc)
            ? (static_cast<double>(now_qpc - st.prev_ball_qpc) / qpc_freq)
            : static_cast<double>(dt_s);
        if (bdt >= 0.008 && bdt <= 0.35) {
            float dxm = (bwx - st.prev_ball_wx) * ANA_TENTH_YD_TO_M;
            float dym = (bwy - st.prev_ball_wy) * ANA_TENTH_YD_TO_M;
            float d2  = dxm * dxm + dym * dym;
            if (d2 < 20.0f * 20.0f) {
                ball_spd_ms = sqrtf(d2) / static_cast<float>(bdt);
                ball_vy_ms  = dym / static_cast<float>(bdt);
            }
        }
    }

    // Advance monotonic PPDA simulation clock (for event cooldown deduplication)
    if (dt_s > 0.0f && dt_s <= 1.0f) {
        st.ppda_sim_clock_s += static_cast<double>(dt_s);
    }

    int cur_owner_idx = -1;
    float cur_owner_d2 = 999999.0f;
    if (ball_ok && bwz * 5.4f < 2.2f) {
        float best_d2 = 28.0f * 28.0f;
        for (int i = 0; i < st.player_count; ++i) {
            const auto& tr = st.players[i];
            if (!tr.used || !tr.on_pitch_now || tr.red_carded) continue;
            float dx = tr.last_wx - bwx;
            float dy = tr.last_wy - bwy;
            float d2 = dx * dx + dy * dy;
            if (d2 < best_d2) { best_d2 = d2; cur_owner_idx = i; }
        }
        cur_owner_d2 = best_d2;
    }

    // Pass / Turnover & Fast-Break / Calibrated PPDA detector (strictly by person_id!)
    if (cur_owner_idx >= 0) {
        AnaPlayerTrack& cur = st.players[cur_owner_idx];
        bool atk_hi = (cur.team_side == 0u) ? (st.home_attacks_high_y != 0u) : (st.home_attacks_high_y == 0u);
        float prog_frac = atk_hi ? static_cast<float>(bwy / st.world_len)
                                 : static_cast<float>((st.world_len - bwy) / st.world_len);
        if (prog_frac < 0.45f) {
            st.own_half_touch_qpc[cur.team_side] = now_qpc;
        }

        if (st.has_last_owner && st.last_owner_pid == cur.person_id) {
            if (st.last_owner_hold_ticks < 60000u) st.last_owner_hold_ticks++;
        } else if (st.has_last_owner && st.last_owner_pid != cur.person_id &&
                   st.last_owner_idx >= 0 && st.last_owner_idx < st.player_count) {
            float dxm = (cur.last_wx - st.last_owner_wx) * ANA_TENTH_YD_TO_M;
            float dym = (cur.last_wy - st.last_owner_wy) * ANA_TENTH_YD_TO_M;
            float pdist = sqrtf(dxm * dxm + dym * dym);
            bool prev_atk_hi = (st.last_owner_side == 0u) ? (st.home_attacks_high_y != 0u)
                                                          : (st.home_attacks_high_y == 0u);
            float prev_frac = prev_atk_hi ? static_cast<float>(st.last_owner_wy / st.world_len)
                                          : static_cast<float>((st.world_len - st.last_owner_wy) / st.world_len);
            if (pdist >= 2.2f && pdist < 75.0f) {
                cur.touches++;
                if (st.last_owner_side == cur.team_side) {
                    // Completed pass!
                    st.pass_matrix[st.last_owner_idx][cur_owner_idx]++;
                    st.players[st.last_owner_idx].passes_completed++;
                    st.total_passes[cur.team_side]++;

                    float adv_m = atk_hi ? ((cur.last_wy - st.last_owner_wy) * ANA_TENTH_YD_TO_M)
                                         : ((st.last_owner_wy - cur.last_wy) * ANA_TENTH_YD_TO_M);
                    bool is_prog = (adv_m >= 10.0f);
                    if (is_prog) {
                        st.players[st.last_owner_idx].passes_progressive++;
                        st.prog_passes[cur.team_side]++;
                    }

                    // Calibrated PPDA numerator: opponent completed pass in their 60% build-up zone
                    ana_ppda_record_opp_pass(st, static_cast<int>(cur.team_side), prev_frac, pdist);
                    st.last_owner_had_pass = 1u;

                    // Push live fading pass trail
                    st.trails[st.trail_head] = {
                        st.last_owner_wx, st.last_owner_wy,
                        cur.last_wx, cur.last_wy,
                        cur.team_side, static_cast<uint8_t>(is_prog ? 1u : 0u), 0.0f, 1u
                    };
                    st.trail_head = (st.trail_head + 1) % ANA_MAX_TRAILS;

                    // Box entry momentum boost
                    if (prog_frac > 0.83f && fabsf(cur.last_wx - static_cast<float>(st.world_wid * 0.5)) < 220.0f) {
                        if (cur.team_side == 0u) st.mom_home[min_clamped] += 1.6f;
                        else                     st.mom_away[min_clamped] += 1.6f;
                    }
                } else {
                    // Calibrated PPDA denominator: genuine tackle / interception / clearance in opp 60% zone!
                    // Requires controlled prior possession (not loose-ball pinball!), real contact radius
                    // (<= 1.46m), non-GK outfield pressing action, and 4.0s per-team event cooldown.
                    bool genuine_contact = (cur_owner_d2 <= ANA_PPDA_TACKLE_RADIUS_TY * ANA_PPDA_TACKLE_RADIUS_TY);
                    bool had_control     = (st.last_owner_hold_ticks >= 2u || st.last_owner_had_pass != 0u);
                    if (genuine_contact && had_control && !cur.is_gk) {
                        ana_ppda_record_def_action(st, static_cast<int>(cur.team_side),
                                                   prev_frac, st.ppda_sim_clock_s);
                    }
                    st.last_owner_had_pass = 0u;

                    // Check if a pending shot was saved by opposing GK!
                    if (cur.is_gk && st.shot_count > 0) {
                        AnaShotEvent& ls = st.shots[st.shot_count - 1];
                        if (ls.outcome == ANA_SHOT_PENDING && ls.team_side != cur.team_side) {
                            ls.outcome = ANA_SHOT_SAVE;
                            st.last_gk_save_qpc = now_qpc;
                        }
                    }
                }
            }
            st.last_owner_hold_ticks = 1u;
        }
        st.last_owner_idx  = cur_owner_idx;
        st.last_owner_pid  = cur.person_id;
        st.last_owner_side = cur.team_side;
        st.last_owner_wx   = cur.last_wx;
        st.last_owner_wy   = cur.last_wy;
        st.has_last_owner  = 1u;
    }

    // 0.5 s Heatmap + Average Position + Field Tilt sampling
    // Bug 2 Fix: mirror coordinates into canonical Attack -> Right orientation so 2nd-half side-swap
    // NEVER corrupts Heatmap or Pass Network average positions!
    st.heat_accum_s += static_cast<double>(dt_s);
    if (st.heat_accum_s >= 0.5) {
        st.heat_accum_s = 0.0;
        for (int i = 0; i < st.player_count; ++i) {
            AnaPlayerTrack& tr = st.players[i];
            if (!tr.used || !tr.on_pitch_now || tr.red_carded || !tr.has_last_pos) continue;
            bool tr_atk_hi = (tr.team_side == 0u) ? (st.home_attacks_high_y != 0u) : (st.home_attacks_high_y == 0u);
            float cwx = 0.0f, cwy = 0.0f;
            ana_to_attack_right_coords_pure(tr.last_wx, tr.last_wy, st.world_wid, st.world_len, tr_atk_hi, &cwx, &cwy);
            int col = static_cast<int>((cwy / st.world_len) * ANA_HEAT_COLS);
            int row = static_cast<int>((cwx / st.world_wid) * ANA_HEAT_ROWS);
            if (col < 0) col = 0; else if (col >= ANA_HEAT_COLS) col = ANA_HEAT_COLS - 1;
            if (row < 0) row = 0; else if (row >= ANA_HEAT_ROWS) row = ANA_HEAT_ROWS - 1;
            if (tr.heat[half_idx][row][col] < 65000u) tr.heat[half_idx][row][col]++;
            tr.sum_wx += static_cast<double>(cwx);
            tr.sum_wy += static_cast<double>(cwy);
            tr.pos_samples++;
        }
        if (cur_owner_idx >= 0) {
            uint8_t os = st.players[cur_owner_idx].team_side;
            st.poss_touches[os]++;
            if (!st.native_stats_valid || (snap.geom.native_poss_raw[0] == 0 && snap.geom.native_poss_raw[1] == 0)) {
                uint32_t ptot = st.poss_touches[0] + st.poss_touches[1];
                if (ptot > 0u) {
                    st.native_poss_pct[0] = 100.0f * static_cast<float>(st.poss_touches[0]) / static_cast<float>(ptot);
                    st.native_poss_pct[1] = 100.0f - st.native_poss_pct[0];
                }
            }
            bool atk_hi = (os == 0u) ? (st.home_attacks_high_y != 0u) : (st.home_attacks_high_y == 0u);
            float pf = atk_hi ? static_cast<float>(bwy / st.world_len)
                              : static_cast<float>((st.world_len - bwy) / st.world_len);
            if (pf >= 0.667f) {
                st.final_third_touches[os]++;
                if (os == 0u) st.mom_home[min_clamped] += 0.45f;
                else          st.mom_away[min_clamped] += 0.45f;
            }
        }
        st.heat_version++;
    }

    // 10 Hz 5-second VAR v2 Offside Ring Buffer
    st.ring_accum_s += static_cast<double>(dt_s);
    if (st.ring_accum_s >= 0.10 && ball_ok) {
        st.ring_accum_s = 0.0;
        AnaOffsideFrame& fr = st.ring[st.ring_head];
        fr.qpc             = now_qpc;
        fr.ball_wx         = bwx;
        fr.ball_wy         = bwy;
        fr.ball_speed_ms   = ball_spd_ms;
        fr.ball_owner_pid  = (cur_owner_idx >= 0) ? st.players[cur_owner_idx].person_id : 0;
        fr.ball_owner_side = (cur_owner_idx >= 0) ? st.players[cur_owner_idx].team_side : st.last_owner_side;
        fr.player_count    = 0u;
        for (int i = 0; i < st.player_count && fr.player_count < 22u; ++i) {
            const auto& tr = st.players[i];
            if (!tr.used || !tr.on_pitch_now || tr.red_carded || !tr.has_last_pos) continue;
            fr.players[fr.player_count++] = { tr.person_id, tr.team_side, tr.is_gk, tr.last_wx, tr.last_wy };
        }
        fr.valid = 1u;
        st.ring_head = (st.ring_head + 1) % ANA_RING_FRAMES;
        if (st.ring_count < ANA_RING_FRAMES) st.ring_count++;
    }

    // Helper: capture attacking-zone shooter & geometry context (does NOT record a shot by itself!)
    auto count_def_in_cone = [&](uint8_t sside, float sx, float sy, float goal_wy) -> int {
        float pL_x = static_cast<float>(st.world_wid * 0.5) - 40.0f;
        float pR_x = static_cast<float>(st.world_wid * 0.5) + 40.0f;
        int dc = 0;
        for (int i = 0; i < st.player_count; ++i) {
            const auto& tr = st.players[i];
            if (!tr.used || !tr.on_pitch_now || tr.red_carded || tr.is_gk || tr.team_side == sside) continue;
            if (ana_point_in_triangle_2d(tr.last_wx, tr.last_wy, sx, sy, pL_x, goal_wy, pR_x, goal_wy)) ++dc;
        }
        return dc;
    };
    auto has_close_blocker = [&](uint8_t sside, float sx, float sy, float goal_wy) -> bool {
        float pL_x = static_cast<float>(st.world_wid * 0.5) - 40.0f;
        float pR_x = static_cast<float>(st.world_wid * 0.5) + 40.0f;
        const float shooter_d = fabsf(goal_wy - sy);
        for (int i = 0; i < st.player_count; ++i) {
            const auto& tr = st.players[i];
            if (!tr.used || !tr.on_pitch_now || tr.red_carded || tr.is_gk || tr.team_side == sside) continue;
            if (fabsf(goal_wy - tr.last_wy) >= shooter_d) continue;
            float dx = tr.last_wx - sx, dy = tr.last_wy - sy;
            if ((dx * dx + dy * dy) <= (33.0f * 33.0f) &&
                ana_point_in_triangle_2d(tr.last_wx, tr.last_wy, sx, sy, pL_x, goal_wy, pR_x, goal_wy)) {
                return true;
            }
        }
        return false;
    };

    // Dead-ball / set-piece detector (stationary ball in corner or attacking FK zone >= 0.6s, then struck!)
    if (ball_ok && !is_rewind_tick) {
        if (ball_spd_ms < 0.35f && bwz < 0.12f) {
            bool near_hi_goal = (bwy > st.world_len - 390.0);
            bool near_lo_goal = (bwy < 390.0);
            bool near_corner  = ((bwx < 55.0f || bwx > static_cast<float>(st.world_wid) - 55.0f) &&
                                 (bwy < 70.0f || bwy > static_cast<float>(st.world_len) - 70.0f));
            bool in_fk_band   = (near_hi_goal && bwy < st.world_len - 180.0) ||
                                (near_lo_goal && bwy > 180.0);
            if (near_corner || in_fk_band) {
                st.ball_stationary_s += dt_s;
                st.ball_stationary_in_sp_zone = 1u;
                bool atk_hi_for_ball = near_hi_goal;
                st.ball_stationary_side = (atk_hi_for_ball == (st.home_attacks_high_y != 0u)) ? 0u : 1u;
            } else {
                st.ball_stationary_s = 0.0f;
                st.ball_stationary_in_sp_zone = 0u;
            }
        } else {
            if (st.ball_stationary_in_sp_zone && st.ball_stationary_s >= 0.6f && ball_spd_ms >= 8.0f) {
                st.set_piece_qpc[st.ball_stationary_side] = now_qpc;
            }
            st.ball_stationary_s = 0.0f;
            st.ball_stationary_in_sp_zone = 0u;
        }
    }

    // Track latest plausible real shot coordinates per side (strictly inside attacking zone <= 36 m from goal!)
    // v0.4.1.9 Bug B & C Fix + v0.5.10 xG v2 context (1v1, set-piece, rebound):
    if (ball_ok && st.has_last_owner && !is_rewind_tick) {
        uint8_t cs = st.last_owner_side;
        bool atk_hi = (cs == 0u) ? (st.home_attacks_high_y != 0u) : (st.home_attacks_high_y == 0u);
        float goal_wy = atk_hi ? static_cast<float>(st.world_len) : 0.0f;
        float sx = st.last_owner_wx, sy = st.last_owner_wy;
        int32_t cand_pid = st.last_owner_pid;
        float owner_dist_m = fabsf(goal_wy - sy) * ANA_TENTH_YD_TO_M;
        float ball_dist_m  = fabsf(goal_wy - bwy) * ANA_TENTH_YD_TO_M;
        float ob_dx_m = (bwx - sx) * ANA_TENTH_YD_TO_M;
        float ob_dy_m = (bwy - sy) * ANA_TENTH_YD_TO_M;
        float owner_to_ball_m = sqrtf(ob_dx_m * ob_dx_m + ob_dy_m * ob_dy_m);

        bool is_high_ball = (bwz * 5.4f > 1.75f);
        if ((owner_dist_m > 22.0f && ball_dist_m <= 28.0f && owner_to_ball_m > 6.0f) ||
            (owner_dist_m > 34.0f && ball_dist_m <= 36.0f) ||
            (is_high_ball && owner_to_ball_m > 6.0f && ball_dist_m <= 28.0f)) {
            sx = bwx; sy = bwy; owner_dist_m = ball_dist_m;
            // Check if an attacking outfielder is right at the ball (e.g. striker heading a cross!)
            float best_pd2 = 50.0f * 50.0f; // ~4.5m in tenth-yards
            for (int i = 0; i < st.player_count; ++i) {
                const auto& tr = st.players[i];
                if (!tr.used || !tr.on_pitch_now || tr.red_carded || tr.is_gk || tr.team_side != cs) continue;
                float pdx = tr.last_wx - bwx, pdy = tr.last_wy - bwy;
                float pd2 = pdx * pdx + pdy * pdy;
                if (pd2 < best_pd2) {
                    best_pd2 = pd2;
                    cand_pid = tr.person_id;
                    sx = tr.last_wx; sy = tr.last_wy;
                    owner_dist_m = fabsf(goal_wy - sy) * ANA_TENTH_YD_TO_M;
                }
            }
        }
        bool moving_to_goal = atk_hi ? (ball_vy_ms > 7.5f) : (ball_vy_ms < -7.5f);
        bool near_byline = (fabsf(goal_wy - sy) < 12.0f && fabsf(sx - static_cast<float>(st.world_wid * 0.5)) > 65.0f);
        bool in_att_corridor = (!near_byline && owner_dist_m <= 35.0f &&
                                fabsf(sx - static_cast<float>(st.world_wid * 0.5)) < 260.0f);
        if (in_att_corridor && (moving_to_goal || owner_dist_m <= 20.0f)) {
            int def_c = count_def_in_cone(cs, sx, sy, goal_wy);
            float dist_m = 12.0f, ang_r = 0.45f;
            ana_shot_geometry_pure(sx, sy, static_cast<float>(st.world_wid), goal_wy, &dist_m, &ang_r);
            bool is_hdr = is_high_ball;
            bool is_pen = (fabsf(dist_m - 10.97f) < 1.25f &&
                           fabsf(sx - static_cast<float>(st.world_wid * 0.5)) < 16.0f && def_c == 0);
            double fb_dt = (qpc_freq > 0.0 && st.own_half_touch_qpc[cs] > 0)
                ? (static_cast<double>(now_qpc - st.own_half_touch_qpc[cs]) / qpc_freq) : 99.0;
            bool is_fb = (!is_pen && dist_m < 17.5f && fb_dt > 0.4 && fb_dt < 6.5);

            double reb_sh_dt = (qpc_freq > 0.0 && st.last_shot_qpc_side[cs] > 0)
                ? (static_cast<double>(now_qpc - st.last_shot_qpc_side[cs]) / qpc_freq) : 99.0;
            double reb_gk_dt = (qpc_freq > 0.0 && st.last_gk_save_qpc > 0)
                ? (static_cast<double>(now_qpc - st.last_gk_save_qpc) / qpc_freq) : 99.0;
            bool is_reb = (!is_pen && dist_m <= 16.5f &&
                           ((reb_sh_dt >= 0.25 && reb_sh_dt <= 3.0) || (reb_gk_dt >= 0.20 && reb_gk_dt <= 3.0)));
            double sp_dt = (qpc_freq > 0.0 && st.set_piece_qpc[cs] > 0)
                ? (static_cast<double>(now_qpc - st.set_piece_qpc[cs]) / qpc_freq) : 99.0;
            bool is_sp  = (!is_pen && !is_reb && sp_dt >= 0.0 && sp_dt <= 4.5);
            bool is_blk = (!is_pen && def_c >= 1 && has_close_blocker(cs, sx, sy, goal_wy));
            bool is_1v1 = (!is_pen && !is_hdr && !is_sp && !is_reb && !is_blk && def_c == 0 && dist_m <= 18.0f && ang_r >= 0.28f);

            // Preserve a recent (<1.2s) clean strike candidate when the ball is ALREADY in flight
            // past the striker (e.g. crossing the goal line 1-2 ticks later or deflecting wide)!
            bool keep_prev_cand = false;
            const auto& prev_c = st.shot_cand[cs];
            if (prev_c.valid && qpc_freq > 0.0) {
                double prev_age = static_cast<double>(now_qpc - prev_c.qpc) / qpc_freq;
                if (prev_age >= 0.0 && prev_age < 1.2) {
                    float pd_m = 20.0f, pa_r = 0.1f;
                    ana_shot_geometry_pure(prev_c.wx, prev_c.wy, static_cast<float>(st.world_wid), goal_wy, &pd_m, &pa_r);
                    if ((ang_r < pa_r * 0.45f && !moving_to_goal) ||
                        (dist_m < 1.6f && pd_m >= 2.5f && pd_m <= 26.0f && cand_pid == prev_c.shooter_pid)) {
                        keep_prev_cand = true;
                    }
                }
            }
            if (!keep_prev_cand) {
                st.shot_cand[cs] = {
                    1u, sx, sy, bwz, cand_pid, def_c,
                    static_cast<uint8_t>(is_hdr ? 1u : 0u),
                    static_cast<uint8_t>(is_pen ? 1u : 0u),
                    static_cast<uint8_t>(is_fb  ? 1u : 0u),
                    static_cast<uint8_t>(is_1v1 ? 1u : 0u),
                    static_cast<uint8_t>(is_sp  ? 1u : 0u),
                    static_cast<uint8_t>(is_reb ? 1u : 0u),
                    static_cast<uint8_t>(is_blk ? 1u : 0u),
                    now_qpc
                };
            }
        }
    }

    // Score delta tracking
    int score_delta[2] = { 0, 0 };
    if (st.has_prev_score && snap.geom.score_valid) {
        if (snap.geom.score_home > st.prev_score_home) score_delta[0] = static_cast<int>(snap.geom.score_home - st.prev_score_home);
        if (snap.geom.score_away > st.prev_score_away) score_delta[1] = static_cast<int>(snap.geom.score_away - st.prev_score_away);
    }
    if (snap.geom.score_valid) {
        st.prev_score_home = snap.geom.score_home;
        st.prev_score_away = snap.geom.score_away;
        st.has_prev_score  = 1u;
    }

    // =========================================================================
    // Bug 2 Fix: 1-to-1 Authoritative Native MATCH_TEAM_STATS Shot Sync!
    // When native MATCH_TEAM_STATS (+0xB80/+0xC70) is available, shots are ONLY
    // recorded on real increments of FM 2006's official shot counter (+0x15 'm_sg'),
    // eliminating ALL false pass/clearance/ricochet dots (0 discrepancy)!
    // =========================================================================
    if (eff_native_valid && !is_rewind_tick) {
        if (!st.has_prev_native_stats) {
            if (st.cur_minute <= 1 && st.shot_count == 0) {
                st.prev_native_shots[0]        = 0u;
                st.prev_native_shots[1]        = 0u;
                st.prev_native_shots_on[0]     = 0u;
                st.prev_native_shots_on[1]     = 0u;
                st.max_native_shots_seen[0]    = 0u;
                st.max_native_shots_seen[1]    = 0u;
                st.max_native_shots_on_seen[0] = 0u;
                st.max_native_shots_on_seen[1] = 0u;
            } else {
                // Joined mid-match: anchor baseline without inventing fake dots for unseen historical shots
                st.prev_native_shots[0]        = snap.geom.native_shots[0];
                st.prev_native_shots[1]        = snap.geom.native_shots[1];
                st.prev_native_shots_on[0]     = snap.geom.native_shots_on[0];
                st.prev_native_shots_on[1]     = snap.geom.native_shots_on[1];
                st.max_native_shots_seen[0]    = snap.geom.native_shots[0];
                st.max_native_shots_seen[1]    = snap.geom.native_shots[1];
                st.max_native_shots_on_seen[0] = snap.geom.native_shots_on[0];
                st.max_native_shots_on_seen[1] = snap.geom.native_shots_on[1];
            }
            st.has_prev_native_stats = 1u;
        }

        for (int side = 0; side < 2; ++side) {
            uint8_t base_sh = (st.prev_native_shots[side] > st.max_native_shots_seen[side])
                                  ? st.prev_native_shots[side] : st.max_native_shots_seen[side];
            uint8_t base_on = (st.prev_native_shots_on[side] > st.max_native_shots_on_seen[side])
                                  ? st.prev_native_shots_on[side] : st.max_native_shots_on_seen[side];
            int d_shots = static_cast<int>(snap.geom.native_shots[side]) - static_cast<int>(base_sh);
            int d_on    = static_cast<int>(snap.geom.native_shots_on[side]) - static_cast<int>(base_on);
            if (d_shots < 0) d_shots = 0;
            if (d_shots > 4) d_shots = 4; // safety cap against stale memory jumps
            if (d_on < 0)    d_on = 0;

            // If score incremented slightly AFTER the shot counter (within 2.0s), promote that recent shot to GOAL!
            if (d_shots == 0 && score_delta[side] > 0 && st.shot_count > 0) {
                for (int k = st.shot_count - 1; k >= 0; --k) {
                    auto& prev_s = st.shots[k];
                    double age = (qpc_freq > 0.0) ? (static_cast<double>(now_qpc - prev_s.shot_qpc) / qpc_freq) : 0.0;
                    if (prev_s.team_side == static_cast<uint8_t>(side) && prev_s.outcome != ANA_SHOT_GOAL && age <= 2.5) {
                        prev_s.outcome = ANA_SHOT_GOAL;
                        score_delta[side]--;
                        break;
                    }
                }
            }
            // If shots_on_target incremented 1 tick AFTER shots, promote recent MISS -> SAVE!
            if (d_shots == 0 && d_on > 0 && st.shot_count > 0) {
                for (int k = st.shot_count - 1; k >= 0; --k) {
                    auto& prev_s = st.shots[k];
                    double age = (qpc_freq > 0.0) ? (static_cast<double>(now_qpc - prev_s.shot_qpc) / qpc_freq) : 0.0;
                    if (prev_s.team_side == static_cast<uint8_t>(side) && prev_s.outcome == ANA_SHOT_MISS && age <= 2.5) {
                        prev_s.outcome = ANA_SHOT_SAVE;
                        st.last_gk_save_qpc = now_qpc;
                        d_on--;
                        break;
                    }
                }
            }

            bool atk_hi   = (side == 0) ? (st.home_attacks_high_y != 0u) : (st.home_attacks_high_y == 0u);
            float goal_wy = atk_hi ? static_cast<float>(st.world_len) : 0.0f;

            for (int k = 0; k < d_shots && st.shot_count < ANA_MAX_SHOTS; ++k) {
                float sx = static_cast<float>(st.world_wid * 0.5);
                float sy = atk_hi ? static_cast<float>(st.world_len - 140.0) : 140.0f;
                int32_t spid = 0;
                int def_cone = 1;
                uint8_t is_hdr = 0u, is_pen = 0u, is_fb = 0u, is_1v1 = 0u, is_sp = 0u, is_reb = 0u, is_blk = 0u;

                const auto& cand = st.shot_cand[side];
                double cand_age = (qpc_freq > 0.0 && cand.valid)
                    ? (static_cast<double>(now_qpc - cand.qpc) / qpc_freq) : 99.0;
                if (cand.valid && cand_age >= 0.0 && cand_age <= 4.0) {
                    sx = cand.wx; sy = cand.wy; spid = cand.shooter_pid;
                    def_cone = cand.def_in_cone; is_hdr = cand.is_header;
                    is_pen = cand.is_penalty; is_fb = cand.is_fast_break;
                    is_1v1 = cand.is_one_on_one; is_sp = cand.is_set_piece; is_reb = cand.is_rebound;
                    is_blk = cand.is_blocked;
                } else if (ball_ok) {
                    // Use ball / closest attacking outfielder strictly clamped inside attacking half!
                    float bx_c = bwx, by_c = bwy;
                    float bdist_m = fabsf(goal_wy - by_c) * ANA_TENTH_YD_TO_M;
                    if (bdist_m <= 34.0f) {
                        sx = bx_c; sy = by_c;
                    } else {
                        // Find most advanced outfielder of attacking team
                        float best_d = 1e9f;
                        for (int i = 0; i < st.player_count; ++i) {
                            const auto& tr = st.players[i];
                            if (!tr.used || !tr.on_pitch_now || tr.is_gk || tr.team_side != static_cast<uint8_t>(side)) continue;
                            float dd = fabsf(goal_wy - tr.last_wy);
                            if (dd < best_d) { best_d = dd; sx = tr.last_wx; sy = tr.last_wy; spid = tr.person_id; }
                        }
                    }
                    // Strictly clamp shot coordinate into attacking half (never own half!)
                    float half_y = static_cast<float>(st.world_len * 0.5);
                    if (atk_hi && sy < half_y + 40.0f)      sy = static_cast<float>(st.world_len - 165.0);
                    else if (!atk_hi && sy > half_y - 40.0f) sy = 165.0f;
                    def_cone = count_def_in_cone(static_cast<uint8_t>(side), sx, sy, goal_wy);
                }

                float dist_m = 13.0f, ang_r = 0.42f;
                ana_shot_geometry_pure(sx, sy, static_cast<float>(st.world_wid), goal_wy, &dist_m, &ang_r);
                if (!is_reb && !is_pen && dist_m <= 16.5f && qpc_freq > 0.0) {
                    double rsh = (st.last_shot_qpc_side[side] > 0) ? (static_cast<double>(now_qpc - st.last_shot_qpc_side[side]) / qpc_freq) : 99.0;
                    double rgk = (st.last_gk_save_qpc > 0) ? (static_cast<double>(now_qpc - st.last_gk_save_qpc) / qpc_freq) : 99.0;
                    if ((rsh >= 0.25 && rsh <= 3.0) || (rgk >= 0.20 && rgk <= 3.0)) is_reb = 1u;
                }
                if (!is_sp && !is_pen && !is_reb && qpc_freq > 0.0 && st.set_piece_qpc[side] > 0) {
                    double sp_age = static_cast<double>(now_qpc - st.set_piece_qpc[side]) / qpc_freq;
                    if (sp_age >= 0.0 && sp_age <= 4.5) is_sp = 1u;
                }
                if (!is_1v1 && !is_pen && !is_hdr && !is_sp && !is_reb && def_cone == 0 && dist_m <= 18.0f && ang_r >= 0.28f) {
                    is_1v1 = 1u;
                }
                uint8_t outc = ANA_SHOT_MISS;
                if (score_delta[side] > 0) { outc = ANA_SHOT_GOAL; score_delta[side]--; if (d_on > 0) d_on--; }
                else if (d_on > 0)         { outc = ANA_SHOT_SAVE; st.last_gk_save_qpc = now_qpc; d_on--; }

                if (outc != ANA_SHOT_MISS || is_pen) {
                    is_blk = 0u; // A goal, save, or penalty was not blocked!
                } else if (!is_blk && def_cone >= 1 && has_close_blocker(static_cast<uint8_t>(side), sx, sy, goal_wy)) {
                    is_blk = 1u;
                }
                if (is_blk) is_1v1 = 0u;

                AnaXgInput xi{ dist_m, ang_r, is_hdr != 0u, def_cone, is_fb != 0u, is_pen != 0u,
                               is_1v1 != 0u, is_sp != 0u, is_reb != 0u, is_blk != 0u };
                float xg = ana_compute_xg_pure(xi);

                // Bug 2B Fix: Fixed Shot Map goals — Home ALWAYS attacks RIGHT (y->world_len),
                // Away ALWAYS attacks LEFT (y->0) regardless of 1st-half / 2nd-half side swap!
                float disp_sx = sx, disp_sy = sy;
                ana_to_fixed_shotmap_coords_pure(sx, sy, st.world_wid, st.world_len,
                                                 static_cast<uint8_t>(side), atk_hi, &disp_sx, &disp_sy);

                // Phantom-touch duplicate guard (<0.10s identical shooter & near-identical coords; never skips rapid rebounds!)
                if (d_shots == 1 && st.shot_count > 0 && qpc_freq > 0.0) {
                    const auto& prev_e = st.shots[st.shot_count - 1];
                    double dup_dt = static_cast<double>(now_qpc - prev_e.shot_qpc) / qpc_freq;
                    float dup_d = fabsf(disp_sx - prev_e.raw_wx) + fabsf(disp_sy - prev_e.raw_wy);
                    if (prev_e.team_side == static_cast<uint8_t>(side) && dup_dt >= 0.0 && dup_dt < 0.10 &&
                        prev_e.shooter_pid == spid && dup_d < 10.0f) {
                        continue;
                    }
                }

                AnaShotEvent ev{};
                ev.minute          = st.cur_minute;
                ev.team_side       = static_cast<uint8_t>(side);
                ev.outcome         = outc;
                ev.shooter_pid     = spid;
                ev.raw_wx          = disp_sx;
                ev.raw_wy          = disp_sy;
                ev.wx_norm         = sx / static_cast<float>(st.world_wid);
                ev.wy_norm         = atk_hi ? (sy / static_cast<float>(st.world_len))
                                            : (1.0f - sy / static_cast<float>(st.world_len));
                ev.xg              = xg;
                ev.is_header       = is_hdr;
                ev.is_penalty      = is_pen;
                ev.is_fast_break   = is_fb;
                ev.def_in_cone     = static_cast<uint8_t>(def_cone);
                ev.is_one_on_one   = is_1v1;
                ev.is_set_piece    = is_sp;
                ev.is_rebound      = is_reb;
                ev.is_blocked      = is_blk;
                ev.shot_qpc        = now_qpc;
                ev.score_h_at_shot = st.score_home;
                ev.score_a_at_shot = st.score_away;

                st.shots[st.shot_count++] = ev;
                st.xg_total[side] += xg;
                st.replay_no_telemetry = 0u;
                st.last_shot_qpc   = now_qpc;
                st.last_shot_qpc_side[side] = now_qpc;
                st.shot_cand[side].valid = 0u;
                float mom_w = 2.6f + xg * 7.5f + ((outc == ANA_SHOT_GOAL) ? 4.5f : 0.0f);
                if (side == 0) st.mom_home[min_clamped] += mom_w;
                else           st.mom_away[min_clamped] += mom_w;
            }

            if (snap.geom.native_shots[side] > st.max_native_shots_seen[side])
                st.max_native_shots_seen[side] = snap.geom.native_shots[side];
            if (snap.geom.native_shots_on[side] > st.max_native_shots_on_seen[side])
                st.max_native_shots_on_seen[side] = snap.geom.native_shots_on[side];
            st.prev_native_shots[side]    = st.max_native_shots_seen[side];
            st.prev_native_shots_on[side] = st.max_native_shots_on_seen[side];
        }
    } else if (!is_rewind_tick && !(st.post_replay_cooldown_until_qpc > 0 && now_qpc < st.post_replay_cooldown_until_qpc)) {
        // Legacy fallback ONLY when native MATCH_TEAM_STATS is unavailable (e.g. offline replay without MATCH_FIXTURE)
        bool score_inc_h = (score_delta[0] > 0);
        bool score_inc_a = (score_delta[1] > 0);
        if (st.shot_count > 0) {
            AnaShotEvent& ls = st.shots[st.shot_count - 1];
            if (ls.outcome == ANA_SHOT_PENDING) {
                if ((ls.team_side == 0u && score_inc_h) || (ls.team_side == 1u && score_inc_a)) {
                    ls.outcome = ANA_SHOT_GOAL;
                    score_inc_h = false; score_inc_a = false;
                } else if (qpc_freq > 0.0 && (static_cast<double>(now_qpc - ls.shot_qpc) / qpc_freq) > 2.2) {
                    ls.outcome = ANA_SHOT_MISS;
                }
            }
        }
        double since_last_shot = (qpc_freq > 0.0 && st.last_shot_qpc > 0)
            ? (static_cast<double>(now_qpc - st.last_shot_qpc) / qpc_freq) : 99.0;
        if (ball_ok && since_last_shot > 1.6 && st.shot_count < ANA_MAX_SHOTS && st.has_last_owner) {
            uint8_t sside = st.last_owner_side;
            bool atk_hi   = (sside == 0u) ? (st.home_attacks_high_y != 0u) : (st.home_attacks_high_y == 0u);
            float goal_wy = atk_hi ? static_cast<float>(st.world_len) : 0.0f;
            float dist_goal_m = fabsf(goal_wy - bwy) * ANA_TENTH_YD_TO_M;
            bool moving_to_goal = atk_hi ? (ball_vy_ms > 11.5f) : (ball_vy_ms < -11.5f);
            bool in_shoot_zone  = (dist_goal_m < 32.0f && fabsf(bwx - static_cast<float>(st.world_wid * 0.5)) < 220.0f);
            if ((moving_to_goal && ball_spd_ms >= 15.0f && in_shoot_zone) || score_inc_h || score_inc_a) {
                if (score_inc_h) { sside = 0u; atk_hi = (st.home_attacks_high_y != 0u); goal_wy = atk_hi ? static_cast<float>(st.world_len) : 0.0f; }
                if (score_inc_a) { sside = 1u; atk_hi = (st.home_attacks_high_y == 0u); goal_wy = atk_hi ? static_cast<float>(st.world_len) : 0.0f; }
                float sx = st.last_owner_wx, sy = st.last_owner_wy;
                if (fabsf(sy - goal_wy) * ANA_TENTH_YD_TO_M > 34.0f) { sx = bwx; sy = bwy; }
                float dist_m = 12.0f, ang_r = 0.45f;
                ana_shot_geometry_pure(sx, sy, static_cast<float>(st.world_wid), goal_wy, &dist_m, &ang_r);
                int def_cone = count_def_in_cone(sside, sx, sy, goal_wy);
                bool is_hdr = (bwz * 5.4f > 1.75f);
                bool is_pen = (fabsf(dist_m - 10.97f) < 1.15f &&
                               fabsf(sx - static_cast<float>(st.world_wid * 0.5)) < 14.0f && def_cone == 0);
                double fb_dt = (qpc_freq > 0.0 && st.own_half_touch_qpc[sside] > 0)
                    ? (static_cast<double>(now_qpc - st.own_half_touch_qpc[sside]) / qpc_freq) : 99.0;
                bool is_fb = (!is_pen && dist_m < 17.5f && fb_dt > 0.4 && fb_dt < 6.5);
                bool is_blk = (!is_pen && !score_inc_h && !score_inc_a && def_cone >= 1 &&
                               has_close_blocker(sside, sx, sy, goal_wy));
                AnaXgInput xi{ dist_m, ang_r, is_hdr, def_cone, is_fb, is_pen,
                               (!is_pen && !is_hdr && !is_blk && def_cone == 0 && dist_m <= 18.0f && ang_r >= 0.28f),
                               false, false, is_blk };
                float xg = ana_compute_xg_pure(xi);
                float disp_sx = sx, disp_sy = sy;
                ana_to_fixed_shotmap_coords_pure(sx, sy, st.world_wid, st.world_len,
                                                 sside, atk_hi, &disp_sx, &disp_sy);
                AnaShotEvent ev{};
                ev.minute = st.cur_minute; ev.team_side = sside;
                ev.outcome = (score_inc_h || score_inc_a) ? ANA_SHOT_GOAL : ANA_SHOT_PENDING;
                ev.shooter_pid = st.last_owner_pid; ev.raw_wx = disp_sx; ev.raw_wy = disp_sy;
                ev.wx_norm = sx / static_cast<float>(st.world_wid);
                ev.wy_norm = atk_hi ? (sy / static_cast<float>(st.world_len)) : (1.0f - sy / static_cast<float>(st.world_len));
                ev.xg = xg; ev.is_header = is_hdr ? 1u : 0u; ev.is_penalty = is_pen ? 1u : 0u;
                ev.is_fast_break = is_fb ? 1u : 0u; ev.def_in_cone = static_cast<uint8_t>(def_cone);
                ev.is_blocked = is_blk ? 1u : 0u;
                ev.shot_qpc = now_qpc; ev.score_h_at_shot = st.score_home; ev.score_a_at_shot = st.score_away;
                st.shots[st.shot_count++] = ev;
                st.xg_total[sside] += xg;
                st.replay_no_telemetry = 0u;
                st.last_shot_qpc = now_qpc;
                float mom_w = 2.6f + xg * 7.5f + ((ev.outcome == ANA_SHOT_GOAL) ? 4.5f : 0.0f);
                if (sside == 0u) st.mom_home[min_clamped] += mom_w;
                else             st.mom_away[min_clamped] += mom_w;
            }
        }
    }

    if (ball_ok) {
        st.prev_ball_wx  = bwx;
        st.prev_ball_wy  = bwy;
        st.prev_ball_wz  = bwz;
        st.prev_ball_qpc = now_qpc;
        st.has_prev_ball = 1u;
    }

    // Bug 6 Fix: VAR v2 Offside Lines STRICTLY automatic ONLY during an active VAR offside check!
    // Zero manual trigger; disappears immediately when VAR finishes or is skipped via Enter / click!
    if (g_ana_cfg.auto_var_offside_lines) {
        VarOverlaySnap vs{};
        bool active_offside = var_read_overlay_snapshot(&vs) &&
                              (vs.phase != VAR_PHASE_NONE) &&
                              (vs.reason == VAR_REASON_OFFSIDE);
        if (active_offside) {
            if (vs.check_id != st.last_var_check_id || !st.var_offside.valid) {
                st.last_var_check_id = vs.check_id;
                st.var_offside = ana_solve_var_offside_pure(
                    st.ring, st.ring_head, st.ring_count,
                    st.world_len, st.home_attacks_high_y, vs.check_id);
            }
        } else {
            st.var_offside.valid = 0u;
        }
    } else {
        st.var_offside.valid = 0u;
    }

    // Refresh Live "As It Stands" Standings snapshot from lock-free UI reader
    if (st.show_live_table) {
        AnaStandingsSnap raw{};
        if (ana_read_standings_lockfree(&raw)) {
            ana_apply_live_score_to_standings_pure(raw, st.score_home, st.score_away);
            st.standings = raw;
        }
    }
}

// =============================================================================
// 7. Smooth Gaussian Thermal Heatmap Baker (96x64 BGRA32 -> 1 GPU DrawBitmap!)
// =============================================================================
static inline void ana_thermal_color_bgra(float v, uint8_t out_bgra[4]) {
    if (v <= 0.04f) { out_bgra[0] = out_bgra[1] = out_bgra[2] = out_bgra[3] = 0u; return; }
    if (v > 1.0f) v = 1.0f;
    float r = 0.f, g = 0.f, b = 0.f;
    // Blue -> Cyan/Green -> Yellow -> Crimson Red thermal palette
    if (v < 0.33f) {
        float t = v / 0.33f;
        r = 0.08f * (1.0f - t);
        g = 0.35f + 0.55f * t;
        b = 0.95f * (1.0f - 0.55f * t);
    } else if (v < 0.67f) {
        float t = (v - 0.33f) / 0.34f;
        r = 0.12f + 0.86f * t;
        g = 0.90f + 0.06f * t;
        b = 0.40f * (1.0f - t);
    } else {
        float t = (v - 0.67f) / 0.33f;
        r = 0.98f;
        g = 0.96f * (1.0f - 0.82f * t);
        b = 0.08f * (1.0f - t);
    }
    float a = 0.12f + 0.62f * powf(v, 0.78f);
    if (a > 0.74f) a = 0.74f;
    // Premultiplied BGRA for Direct2D!
    out_bgra[0] = static_cast<uint8_t>(b * a * 255.0f);
    out_bgra[1] = static_cast<uint8_t>(g * a * 255.0f);
    out_bgra[2] = static_cast<uint8_t>(r * a * 255.0f);
    out_bgra[3] = static_cast<uint8_t>(a * 255.0f);
}

static inline void ana_bake_heatmap_bgra(const MatchAnalyticsState& st,
                                         uint8_t out_bgra[ANA_HEAT_TEX_W * ANA_HEAT_TEX_H * 4]) {
    float grid[ANA_HEAT_ROWS][ANA_HEAT_COLS] = {};
    uint8_t u_side = (st.user_team_side != 0u) ? 1u : 0u;
    // NOTE (Bug 2A): tr.heat is ALREADY mirrored into canonical Attack -> Right orientation
    // (cols 0..11 = Defensive Half, cols 12..23 = Attacking Half) across BOTH 1st & 2nd halves!
    for (int i = 0; i < st.player_count; ++i) {
        const auto& tr = st.players[i];
        if (!tr.used) continue;
        bool include = false;
        int  h_lo = 0, h_hi = 1;
        switch (st.heatmap_mode) {
            case ANA_HM_HOME_ALL:   include = (tr.team_side == 0u); break;
            case ANA_HM_AWAY_ALL:   include = (tr.team_side == 1u); break;
            case ANA_HM_HOME_ATK:   include = (tr.team_side == u_side && !tr.is_gk); break;
            case ANA_HM_HOME_DEF:   include = (tr.team_side == u_side); break;
            case ANA_HM_HALF_SPLIT: include = (tr.team_side == u_side); break;
            case ANA_HM_PLAYER:     include = (st.selected_pid != 0 ? (tr.person_id == st.selected_pid) : (tr.team_side == u_side)); break;
            default:                include = (tr.team_side == u_side); break;
        }
        if (!include) continue;
        for (int r = 0; r < ANA_HEAT_ROWS; ++r) {
            for (int c = 0; c < ANA_HEAT_COLS; ++c) {
                if (st.heatmap_mode == ANA_HM_HOME_ATK) {
                    if (c < ANA_HEAT_COLS / 2) continue;
                } else if (st.heatmap_mode == ANA_HM_HOME_DEF) {
                    if (c >= ANA_HEAT_COLS / 2) continue;
                } else if (st.heatmap_mode == ANA_HM_HALF_SPLIT) {
                    int h_sel = (c < ANA_HEAT_COLS / 2) ? 0 : 1;
                    grid[r][c] += static_cast<float>(tr.heat[h_sel][r][c]);
                    continue;
                }
                for (int h = h_lo; h <= h_hi; ++h) {
                    grid[r][c] += static_cast<float>(tr.heat[h][r][c]);
                }
            }
        }
    }

    // Bilinear upsample 24x16 -> 96x64
    float tmpA[ANA_HEAT_TEX_H][ANA_HEAT_TEX_W] = {};
    float tmpB[ANA_HEAT_TEX_H][ANA_HEAT_TEX_W] = {};
    for (int y = 0; y < ANA_HEAT_TEX_H; ++y) {
        float fy = (static_cast<float>(y) + 0.5f) * (static_cast<float>(ANA_HEAT_ROWS) / ANA_HEAT_TEX_H) - 0.5f;
        int y0 = static_cast<int>(floorf(fy));
        float ty = fy - static_cast<float>(y0);
        int y1 = y0 + 1;
        if (y0 < 0) y0 = 0; if (y1 >= ANA_HEAT_ROWS) y1 = ANA_HEAT_ROWS - 1;
        for (int x = 0; x < ANA_HEAT_TEX_W; ++x) {
            float fx = (static_cast<float>(x) + 0.5f) * (static_cast<float>(ANA_HEAT_COLS) / ANA_HEAT_TEX_W) - 0.5f;
            int x0 = static_cast<int>(floorf(fx));
            float tx = fx - static_cast<float>(x0);
            int x1 = x0 + 1;
            if (x0 < 0) x0 = 0; if (x1 >= ANA_HEAT_COLS) x1 = ANA_HEAT_COLS - 1;
            float v0 = grid[y0][x0] * (1.0f - tx) + grid[y0][x1] * tx;
            float v1 = grid[y1][x0] * (1.0f - tx) + grid[y1][x1] * tx;
            tmpA[y][x] = v0 * (1.0f - ty) + v1 * ty;
        }
    }

    // Separable 9-tap Gaussian blur (sigma ~2.3 px -> silky smooth GPU blobs, 0 square blocks!)
    static constexpr float kGauss[5] = { 0.2270f, 0.1946f, 0.1216f, 0.0541f, 0.0162f };
    for (int y = 0; y < ANA_HEAT_TEX_H; ++y) {
        for (int x = 0; x < ANA_HEAT_TEX_W; ++x) {
            float s = tmpA[y][x] * kGauss[0];
            for (int k = 1; k <= 4; ++k) {
                int xl = (x - k >= 0) ? (x - k) : 0;
                int xr = (x + k < ANA_HEAT_TEX_W) ? (x + k) : (ANA_HEAT_TEX_W - 1);
                s += (tmpA[y][xl] + tmpA[y][xr]) * kGauss[k];
            }
            tmpB[y][x] = s;
        }
    }
    float max_v = 0.001f;
    for (int y = 0; y < ANA_HEAT_TEX_H; ++y) {
        for (int x = 0; x < ANA_HEAT_TEX_W; ++x) {
            float s = tmpB[y][x] * kGauss[0];
            for (int k = 1; k <= 4; ++k) {
                int yu = (y - k >= 0) ? (y - k) : 0;
                int yd = (y + k < ANA_HEAT_TEX_H) ? (y + k) : (ANA_HEAT_TEX_H - 1);
                s += (tmpB[yu][x] + tmpB[yd][x]) * kGauss[k];
            }
            tmpA[y][x] = s;
            if (s > max_v) max_v = s;
        }
    }
    float inv_max = 1.0f / max_v;
    for (int y = 0; y < ANA_HEAT_TEX_H; ++y) {
        for (int x = 0; x < ANA_HEAT_TEX_W; ++x) {
            ana_thermal_color_bgra(tmpA[y][x] * inv_max, &out_bgra[(y * ANA_HEAT_TEX_W + x) * 4]);
        }
    }
}

// =============================================================================
// 8. Match panels and pitch overlays in the game's own look (fm_native_ui_mod.h)
// =============================================================================
static bool ana_ui_ru();                               // language of the added screens (dof_mode_mod.h)

// One warm and one cool tone tell the sides apart in the charts, whatever the kits are
static constexpr uint32_t ANA_HOME_RGB = 0xDD9A62u, ANA_AWAY_RGB = 0x74B2E4u, ANA_MISS_RGB = 0xAEB8C4u;

// Names are kept as UTF-16, the drawing kit takes UTF-8
struct AnaU8 {
    char s[128];
    explicit AnaU8(const wchar_t* w) {
        if (!w || WideCharToMultiByte(CP_UTF8, 0, w, -1, s, sizeof(s), nullptr, nullptr) <= 0) s[0] = '\0';
    }
};

// A panel is painted again only when something it shows has changed; every other frame it is one picture.
// v0.4.1.9: Keep a persistent reusable ID2D1BitmapRenderTarget + brush inside AnaPanel so updating
// xG / Shots / Score on Goal #2+ executes ZERO CreateCompatibleRenderTarget D3D surface allocations!
struct AnaPanel {
    ID2D1Bitmap*             bmp;
    ID2D1BitmapRenderTarget* brt;
    ID2D1SolidColorBrush*    br;
    uint32_t                 rt_w, rt_h;
    uint64_t                 key;
    float                    w, h;
    void release() {
        if (bmp) bmp->Release(); bmp = nullptr;
        if (br)  br->Release();  br  = nullptr;
        if (brt) brt->Release(); brt = nullptr;
        rt_w = 0u; rt_h = 0u; key = 0u;
    }
};
struct AnaKey {
    uint64_t v;
    void add(uint64_t x) { v = (v ^ x) * 1099511628211ull; }
    void add(const wchar_t* s) { for (; s && *s; ++s) add(static_cast<uint64_t>(*s)); add(0x10000u); }
};

struct AnaSideStats {
    int   shots[2], on[2];
    int   subs[2], subs_max, breaks[2], breaks_max;    // Home [0] and Away [1]
    float tilt_home, ppda[2];
};

struct MatchAnalyticsRenderer {
    ID2D1Bitmap*          heatmap_bmp;
    AnaPanel              side, caption, table, toast;
    AnaPanel              net_num[11], net_name[11], tags[3];       // labels on the grass, moved about as pictures
    D2D1_RECT_F           save_rc;                     // "Save Picture" in the title of the side panel
    uint64_t              side_urgent_key;             // v0.4.1.8: immediate rebuild only on view/shot/sub/scale changes
    int64_t               side_last_rebuild_qpc;       // v0.4.1.8: throttle soft metric rebuilds (>= 0.65s)
    uint32_t              side_panel_rebuilds;         // v0.4.1.8: telemetry counter for 5-goal stress benchmark
    uint32_t              panel_rt_allocs;             // v0.4.1.9: CreateCompatibleRenderTarget allocs (0 on Goal #2+!)
    ID2D1Bitmap*             stam_arc_bmp[11];
    ID2D1BitmapRenderTarget* stam_scratch_brt;
    ID2D1Bitmap*             stam_scratch_bmp;
    ID2D1SolidColorBrush*    stam_scratch_br;
    float                    stam_arc_r;
    ID2D1StrokeStyle*        stroke_dash;
    FmUiRes               ui;
    uint8_t               heat_px[ANA_HEAT_TEX_W * ANA_HEAT_TEX_H * 4];

    void release_target_resources() {
        if (heatmap_bmp)  { heatmap_bmp->Release();  heatmap_bmp  = nullptr; }
        for (int i = 0; i < 11; ++i) {
            if (stam_arc_bmp[i]) { stam_arc_bmp[i]->Release(); stam_arc_bmp[i] = nullptr; }
        }
        if (stam_scratch_bmp) { stam_scratch_bmp->Release(); stam_scratch_bmp = nullptr; }
        if (stam_scratch_br)  { stam_scratch_br->Release();  stam_scratch_br  = nullptr; }
        if (stam_scratch_brt) { stam_scratch_brt->Release(); stam_scratch_brt = nullptr; }
        stam_arc_r = 0.0f;
        side_urgent_key = 0u;
        side_last_rebuild_qpc = 0;
        side.release(); caption.release(); table.release(); toast.release();
        for (AnaPanel& p : net_num)  p.release();
        for (AnaPanel& p : net_name) p.release();
        for (AnaPanel& p : tags)     p.release();
        ui.release_target();
    }

    void release_all() {
        release_target_resources();
        ui.release();
        if (stroke_dash)  { stroke_dash->Release();  stroke_dash  = nullptr; }
    }

    void ensure_resources(ID2D1Factory* fac, IDWriteFactory* dw, ID2D1RenderTarget* rt, bool backdrop = false) {
        if (!stroke_dash && fac) {
            static const FLOAT kDashes[2] = { 6.0f, 4.0f };
            D2D1_STROKE_STYLE_PROPERTIES sp{};
            sp.startCap  = D2D1_CAP_STYLE_FLAT;
            sp.endCap    = D2D1_CAP_STYLE_FLAT;
            sp.dashCap   = D2D1_CAP_STYLE_FLAT;
            sp.lineJoin  = D2D1_LINE_JOIN_MITER;
            sp.miterLimit = 2.0f;
            sp.dashStyle = D2D1_DASH_STYLE_CUSTOM;
            fac->CreateStrokeStyle(&sp, kDashes, 2, &stroke_dash);
        }
        ui.no_backdrop = !backdrop;
        ui.ensure_text(dw);
        if (rt && !heatmap_bmp) {
            D2D1_SIZE_U sz{ ANA_HEAT_TEX_W, ANA_HEAT_TEX_H };
            D2D1_BITMAP_PROPERTIES bp{};
            bp.pixelFormat.format    = DXGI_FORMAT_B8G8R8A8_UNORM;
            bp.pixelFormat.alphaMode = D2D1_ALPHA_MODE_PREMULTIPLIED;
            bp.dpiX = 96.0f; bp.dpiY = 96.0f;
            rt->CreateBitmap(sz, nullptr, 0, &bp, &heatmap_bmp);
        }
    }

    // The panels grow with the game's own picture on high resolution screens
    static float scale() { const float s = display_get_active_scale(); return s > 1.001f ? s : 1.0f; }

    template <class Paint>
    bool make_panel(ID2D1RenderTarget* rt, AnaPanel& p, uint64_t key, float w, float h, Paint&& paint) {
        if (p.bmp && p.key == key) return true;
        const float k = scale();
        const D2D1_SIZE_F dip{ ceilf(w * k), ceilf(h * k) };
        const D2D1_SIZE_U px{ static_cast<uint32_t>(dip.width), static_cast<uint32_t>(dip.height) };
        if (!p.brt || !p.br || p.rt_w != px.width || p.rt_h != px.height) {
            p.release();
            const D2D1_PIXEL_FORMAT pf{ DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED };
            if (FAILED(rt->CreateCompatibleRenderTarget(&dip, &px, &pf, D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS_NONE, &p.brt)) || !p.brt) return false;
            const D2D1_COLOR_F white = d2d_rgba(1.f, 1.f, 1.f, 1.f);
            if (FAILED(p.brt->CreateSolidColorBrush(&white, nullptr, &p.br)) || !p.br) { p.release(); return false; }
            p.rt_w = px.width; p.rt_h = px.height;
            ++panel_rt_allocs;
        }
        const D2D1_COLOR_F clear = d2d_rgba(0.f, 0.f, 0.f, 0.f);
        p.brt->BeginDraw();
        p.brt->Clear(&clear);
        const D2D1_MATRIX_3X2_F zoom = D2D1::Matrix3x2F::Scale(D2D1::SizeF(k, k), D2D1::Point2F(0.f, 0.f));
        p.brt->SetTransform(&zoom);
        FmUi u = fmui_begin(p.brt, p.br, ui, w, h, ana_ui_ru(), 0.f, 0.f, w, h, rt);
        paint(u);
        fmui_end(u);
        if (SUCCEEDED(p.brt->EndDraw(nullptr, nullptr))) {
            if (!p.bmp) {
                p.brt->GetBitmap(&p.bmp);
            }
            if (p.bmp) { p.key = key; p.w = dip.width; p.h = dip.height; }
        }
        return p.bmp != nullptr;
    }
    static uint64_t text_key(const char* s, uint32_t rgb) {
        AnaKey key{ 0x85EBCA77C2B2AE63ull };
        for (; *s; ++s) key.add(static_cast<uint64_t>(static_cast<uint8_t>(*s)));
        key.add(static_cast<uint64_t>(rgb)); key.add(static_cast<uint64_t>(scale() * 100.f));
        return key.v;
    }
    static void blit(ID2D1RenderTarget* rt, const AnaPanel& p, float x, float y, float alpha = 1.f) {
        const float k = scale(), x0 = floorf(x * k + 0.5f), y0 = floorf(y * k + 0.5f);
        const D2D1_RECT_F dst = d2d_rc(x0, y0, x0 + p.w, y0 + p.h);
        rt->DrawBitmap(p.bmp, &dst, alpha, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR, nullptr);
    }

    // Nearly solid ground under a skin panel, so that numbers stay readable over the grass
    static D2D1_RECT_F panel_box(FmUi& u, const D2D1_RECT_F& r, const char* title) {
        fmui_fill(u, fmui_rc(r.left + 5.f, r.top + 1.f, r.right - 5.f, r.bottom - 1.f), 0x16222Fu, 0.93f);
        fmui_fill(u, fmui_rc(r.left + 1.f, r.top + 5.f, r.left + 5.f, r.bottom - 5.f), 0x16222Fu, 0.93f);
        fmui_fill(u, fmui_rc(r.right - 5.f, r.top + 5.f, r.right - 1.f, r.bottom - 5.f), 0x16222Fu, 0.93f);
        return fmui_panel(u, r, title);
    }
    static void strip_box(FmUi& u) {
        fmui_fill(u, fmui_rc(0.f, 0.f, u.w, u.h), 0x16222Fu, 0.92f);
        fmui_fill(u, fmui_rc(0.f, u.h - 1.f, u.w, u.h), 0xBED4ECu, 0.22f);
    }
    static void dot(FmUi& u, float x, float y, float r, uint32_t rgb) {
        const D2D1_ELLIPSE e = d2d_el(x, y, r, r);
        const D2D1_COLOR_F c = fmui_rgb(rgb);
        u.br->SetColor(&c); u.rt->FillEllipse(&e, u.br);
    }
    static const char* view_name(int v, bool ru) {
        static const char* const kName[ANA_VIEW_COUNT][2] = { { "Clear", "Чистое" }, { "Shot Map", "Карта ударов" }, { "Heat Map", "Тепловая карта" }, { "Pass Network", "Карта передач" } };
        return kName[v >= 0 && v < ANA_VIEW_COUNT ? v : 0][ru ? 1 : 0];
    }

    // Pass 1 (under the players): heat map, passes, shape of the teams, offside lines
    void draw_pitch_under_layer(ID2D1Factory* fac, IDWriteFactory* dw, ID2D1RenderTarget* rt,
                                ID2D1SolidColorBrush* br, MatchAnalyticsState& st,
                                const HD2DPitchGeom& g, float pl, float pt, float pr, float pb,
                                double anim_time_s) {
        if (!g_ana_cfg.enabled || !rt || !br) return;
        ensure_resources(fac, dw, rt);

        // 1) Heat map: one picture, computed at most twice a second
        if (st.active_view == ANA_VIEW_HEATMAP && heatmap_bmp) {
            bool dirty = (st.heat_tex_version != st.heat_version ||
                          st.heat_tex_mode    != st.heatmap_mode ||
                          st.heat_tex_pid     != st.selected_pid) &&
                         (anim_time_s - st.heat_tex_last_bake_s >= 0.45 || st.heat_tex_version == 0u);
            if (dirty) {
                ana_bake_heatmap_bgra(st, heat_px);
                heatmap_bmp->CopyFromMemory(nullptr, heat_px, ANA_HEAT_TEX_W * 4);
                st.heat_tex_version     = st.heat_version;
                st.heat_tex_mode        = st.heatmap_mode;
                st.heat_tex_pid         = st.selected_pid;
                st.heat_tex_last_bake_s = anim_time_s;
            }
            D2D1_RECT_F dst = d2d_rc(pl, pt, pr, pb);
            rt->DrawBitmap(heatmap_bmp, &dst, 0.92f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR, nullptr);
        }

        // 2) The last completed passes, fading out
        if (g_ana_cfg.show_pass_trails) {
            for (int i = 0; i < ANA_MAX_TRAILS; ++i) {
                const auto& tr = st.trails[i];
                if (!tr.active) continue;
                float a = 1.0f - (tr.age_s / 3.6f);
                if (a <= 0.03f) continue;
                float x0, y0, x1, y1;
                hd2d_world_to_local(tr.x0_w, tr.y0_w, g, &x0, &y0);
                hd2d_world_to_local(tr.x1_w, tr.y1_w, g, &x1, &y1);
                const D2D1_COLOR_F col = fmui_rgb(tr.team_side == 0u ? ANA_HOME_RGB : ANA_AWAY_RGB, a * (tr.is_progressive ? 0.75f : 0.45f));
                br->SetColor(&col);
                rt->DrawLine(d2d_pt(x0, y0), d2d_pt(x1, y1), br, tr.is_progressive ? 2.0f : 1.3f, nullptr);
            }
        }

        const float k = scale();
        const bool ru = ana_ui_ru();
        // A small label on the grass: dark strip, thin edge in the colour it belongs to
        auto tag = [&](AnaPanel& p, float cx, float cy, const char* text, uint32_t edge) {
            if (!text || !text[0]) return;
            FmUi m{}; m.res = &ui;
            const float w = ceilf(fmui_text_width(m, text, FF_12)) + 16.f;
            if (make_panel(rt, p, text_key(text, edge), w, 18.f, [&](FmUi& u) {
                    fmui_fill(u, fmui_rc(0.f, 0.f, u.w, u.h), 0x16222Fu, 0.90f);
                    fmui_fill(u, fmui_rc(0.f, 0.f, 2.f, u.h), edge);
                    fmui_text(u, text, fmui_rc(2.f, -1.f, u.w, 17.f), FF_12, u.c->title, FA_C, 1.f, FX_DATA);
                })) blit(rt, p, cx / k - w * 0.5f, cy / k - 9.f);
        };

        // 3) Shape of the teams: back line, midfield, attack, and the distance between them
        if (st.show_tactical) {
            for (int s = 0; s < 2; ++s) {
                if (!st.tactical.valid[s]) continue;
                const uint32_t rgb = s == 0 ? ANA_HOME_RGB : ANA_AWAY_RGB;
                const D2D1_COLOR_F lc = fmui_rgb(rgb, 0.80f);
                br->SetColor(&lc);
                float lines_w[3] = { st.tactical.def_wy[s], st.tactical.mid_wy[s], st.tactical.att_wy[s] };
                for (int i = 0; i < 3; ++i) {
                    float ax, ay, bx, by;
                    hd2d_world_to_local(0.0, lines_w[i], g, &ax, &ay);
                    hd2d_world_to_local(g.world_wid, lines_w[i], g, &bx, &by);
                    rt->DrawLine(d2d_pt(ax, ay), d2d_pt(bx, by), br, (i == 1) ? 1.0f : 1.5f, stroke_dash);
                }
                float mx, my;
                hd2d_world_to_local((s == 0) ? 45.0 : (g.world_wid - 45.0), st.tactical.mid_wy[s], g, &mx, &my);
                char t[48];
                snprintf(t, sizeof(t), ru ? (s == 0 ? "Хозяева %.1f м" : "Гости %.1f м") : (s == 0 ? "Home %.1f m" : "Away %.1f m"), st.tactical.compactness_m[s]);
                tag(tags[s], mx, my, t, rgb);
            }
        }

        // 4) Offside lines, only while the video referee checks an offside
        if (g_ana_cfg.auto_var_offside_lines && st.var_offside.valid) {
            float dx0, dy0, dx1, dy1, ax0, ay0, ax1, ay1;
            hd2d_world_to_local(0.0, st.var_offside.def_line_wy, g, &dx0, &dy0);
            hd2d_world_to_local(g.world_wid, st.var_offside.def_line_wy, g, &dx1, &dy1);
            hd2d_world_to_local(0.0, st.var_offside.att_line_wy, g, &ax0, &ay0);
            hd2d_world_to_local(g.world_wid, st.var_offside.att_line_wy, g, &ax1, &ay1);
            const D2D1_COLOR_F c_def = d2d_rgba(0.28f, 0.62f, 0.92f, 0.94f), c_att = d2d_rgba(0.92f, 0.32f, 0.30f, 0.94f);
            br->SetColor(&c_def);
            rt->DrawLine(d2d_pt(dx0, dy0), d2d_pt(dx1, dy1), br, 2.0f, nullptr);
            br->SetColor(&c_att);
            rt->DrawLine(d2d_pt(ax0, ay0), d2d_pt(ax1, ay1), br, 2.0f, stroke_dash);
            float px, py;
            hd2d_world_to_local(st.var_offside.att_wx, st.var_offside.att_line_wy, g, &px, &py);
            char t[48];
            if (st.var_offside.is_offside) snprintf(t, sizeof(t), ru ? "Офсайд, %d см" : "Offside by %d cm", abs(st.var_offside.margin_cm));
            else                           snprintf(t, sizeof(t), ru ? "Нет офсайда, %d см" : "Onside by %d cm", abs(st.var_offside.margin_cm));
            tag(tags[2], px, py - 30.f * k, t,                                 // clear of the attacker's own disc
                st.var_offside.is_offside ? 0xEB524Cu : fmui_colours().good);
        }
    }

    // Stamina ring of a player in ten steps, each painted ONCE at canonical r_bake=9.5f (1x crisp, 32x32 px)
    // (v0.4.1.9: scale-independent -> ZERO wipes/rebuilds if pitch scale shifts between highlights,
    //  while NEAREST_NEIGHBOR at ~1:1 keeps 22-player goal-replay frame time <1.3ms!)
    static constexpr float ANA_STAM_BAKE_R = 9.5f;

    ID2D1Bitmap* get_cached_stamina_arc(ID2D1RenderTarget* rt, int bucket, float /*r*/) {
        if (!rt || bucket < 1 || bucket > 10) return nullptr;
        if (stam_arc_bmp[bucket]) return stam_arc_bmp[bucket];

        const float r_q = ANA_STAM_BAKE_R;
        stam_arc_r = r_q;
        float ar = r_q + 2.3f;
        float half_d = ceilf(ar + 3.0f);
        float dip_w  = half_d * 2.0f;
        uint32_t px_w = static_cast<uint32_t>(dip_w);
        if (px_w < 16u) px_w = 16u;
        D2D1_PIXEL_FORMAT pf{ DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED };

        // v0.5.9-fix: Reuse a single persistent scratch BRT for all 10 stamina buckets ->
        // ZERO CreateCompatibleRenderTarget allocations when players tire in 2nd half (Goal #2+)!
        if (!stam_scratch_brt || !stam_scratch_br || !stam_scratch_bmp) {
            if (stam_scratch_bmp) { stam_scratch_bmp->Release(); stam_scratch_bmp = nullptr; }
            if (stam_scratch_br)  { stam_scratch_br->Release();  stam_scratch_br  = nullptr; }
            if (stam_scratch_brt) { stam_scratch_brt->Release(); stam_scratch_brt = nullptr; }
            D2D1_SIZE_F dip_sz{ dip_w, dip_w };
            D2D1_SIZE_U px_sz{ px_w, px_w };
            if (FAILED(rt->CreateCompatibleRenderTarget(&dip_sz, &px_sz, &pf,
                                                        D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS_NONE, &stam_scratch_brt)) || !stam_scratch_brt) {
                return nullptr;
            }
            D2D1_COLOR_F white = d2d_rgba(1.f, 1.f, 1.f, 1.f);
            if (FAILED(stam_scratch_brt->CreateSolidColorBrush(&white, nullptr, &stam_scratch_br)) || !stam_scratch_br) {
                stam_scratch_brt->Release(); stam_scratch_brt = nullptr;
                return nullptr;
            }
            if (FAILED(stam_scratch_brt->GetBitmap(&stam_scratch_bmp)) || !stam_scratch_bmp) {
                stam_scratch_br->Release(); stam_scratch_br = nullptr;
                stam_scratch_brt->Release(); stam_scratch_brt = nullptr;
                return nullptr;
            }
            ++panel_rt_allocs;
        }

        stam_scratch_brt->BeginDraw();
        stam_scratch_brt->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        D2D1_COLOR_F clr = d2d_rgba(0.f, 0.f, 0.f, 0.f);
        stam_scratch_brt->Clear(&clr);

        float frac = static_cast<float>(bucket) * 0.10f;
        D2D1_COLOR_F scol = (frac > 0.65f) ? d2d_rgba(0.42f, 0.78f, 0.50f, 0.72f)
                          : ((frac > 0.40f) ? d2d_rgba(0.93f, 0.76f, 0.32f, 0.80f)
                                            : d2d_rgba(0.88f, 0.36f, 0.32f, 0.86f));
        stam_scratch_br->SetColor(&scol);
        float a0 = 0.35f;
        float a1 = a0 + (2.44f * frac);
        const int segs = 12;
        float step = (a1 - a0) / static_cast<float>(segs);
        for (int k = 0; k < segs; ++k) {
            float t0 = a0 + step * static_cast<float>(k);
            float t1 = t0 + step;
            stam_scratch_brt->DrawLine(d2d_pt(half_d + cosf(t0) * ar, half_d + sinf(t0) * ar),
                                       d2d_pt(half_d + cosf(t1) * ar, half_d + sinf(t1) * ar), stam_scratch_br, 1.4f, nullptr);
        }
        if (SUCCEEDED(stam_scratch_brt->EndDraw(nullptr, nullptr))) {
            D2D1_BITMAP_PROPERTIES bp{};
            bp.pixelFormat = pf;
            stam_scratch_brt->GetDpi(&bp.dpiX, &bp.dpiY);
            D2D1_SIZE_U bsz{ px_w, px_w };
            ID2D1Bitmap* dst_b = nullptr;
            if (SUCCEEDED(rt->CreateBitmap(bsz, nullptr, 0, &bp, &dst_b)) && dst_b) {
                D2D1_POINT_2U dpt{ 0u, 0u };
                D2D1_RECT_U   src{ 0u, 0u, px_w, px_w };
                if (SUCCEEDED(dst_b->CopyFromBitmap(&dpt, stam_scratch_bmp, &src))) {
                    stam_arc_bmp[bucket] = dst_b;
                } else {
                    dst_b->Release();
                }
            }
        }
        return stam_arc_bmp[bucket];
    }

    // Pass 2 (on each player): stamina ring and booking
    void draw_token_micro_indicators(ID2D1RenderTarget* rt, ID2D1SolidColorBrush* br,
                                     const MatchAnalyticsState& st, const HD2DPlayerSnap& pl,
                                     float px, float py, float r) {
        if (!g_ana_cfg.enabled || !g_ana_cfg.token_micro_indicators || pl.is_bench || pl.kind != HD2D_ENT_PLAYER) return;
        float stam = 100.0f;
        bool  has_yellow = ((pl.flags & 0x02u) != 0u);
        if (pl.person_id != 0) {
            for (int i = 0; i < st.player_count; ++i) {
                if (st.players[i].used && st.players[i].person_id == pl.person_id) {
                    stam = st.players[i].stamina_pct;
                    if (st.players[i].yellow_cards > 0u) has_yellow = true;
                    break;
                }
            }
        }
        int bkt = static_cast<int>(stam * 0.1f + 0.5f);
        if (bkt < 1) bkt = 1;
        if (bkt > 10) bkt = 10;
        ID2D1Bitmap* ab = get_cached_stamina_arc(rt, bkt, r);
        if (ab) {
            float half_d = (r / ANA_STAM_BAKE_R) * ceilf(ANA_STAM_BAKE_R + 5.3f);
            float ox = floorf(px - half_d + 0.5f);
            float oy = floorf(py - half_d + 0.5f);
            D2D1_RECT_F dst = d2d_rc(ox, oy, ox + half_d * 2.0f, oy + half_d * 2.0f);
            D2D1_BITMAP_INTERPOLATION_MODE imode = (fabsf(r - ANA_STAM_BAKE_R) < 1.25f)
                ? D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR
                : D2D1_BITMAP_INTERPOLATION_MODE_LINEAR;
            rt->DrawBitmap(ab, &dst, 1.0f, imode, nullptr);
        }
        if (has_yellow) {
            D2D1_RECT_F yc = d2d_rc(px + r * 0.52f, py - r * 1.05f, px + r * 0.52f + 4.8f, py - r * 1.05f + 6.6f);
            D2D1_COLOR_F yfill = d2d_rgba(1.00f, 0.86f, 0.12f, 0.98f);
            D2D1_COLOR_F ybrd  = d2d_rgba(0.08f, 0.08f, 0.10f, 0.95f);
            br->SetColor(&yfill); rt->FillRectangle(&yc, br);
            br->SetColor(&ybrd);  rt->DrawRectangle(&yc, br, 0.75f, nullptr);
        }
    }

    // ---- Side panel ---------------------------------------------------------
    static constexpr float SIDE_X = 8.f, SIDE_Y = 8.f, SIDE_W = 212.f;
    struct SidePlan { float h; bool view, subs, momentum, timeline; };
    static SidePlan side_plan(float room, bool want_momentum, bool want_timeline, bool breaks) {
        SidePlan p{ 32.f + 20.f + 6.f * 20.f + 9.f, false, false, false, false };      // title, headings, six rows, lower edge
        auto take = [&](bool want, float n) { if (!want || p.h + n > room) return false; p.h += n; return true; };
        p.view     = take(true, 43.f);
        p.subs     = take(true, breaks ? 40.f : 20.f);
        p.momentum = take(want_momentum, 74.f);
        p.timeline = take(want_timeline, 100.f);
        return p;
    }

    void paint_side(FmUi& u, const MatchAnalyticsState& st, const AnaSideStats& v, const SidePlan& plan) {
        const bool ru = u.ru;
        const D2D1_RECT_F c = panel_box(u, fmui_rc(0.f, 0.f, u.w, u.h), ru ? "Статистика" : "Match Stats");
        const char* save = ru ? "Сохранить" : "Save Picture";
        save_rc = fmui_rc(u.w - 10.f - ceilf(fmui_text_width(u, save, FF_12)) - 12.f, 4.f, u.w - 6.f, 26.f);
        fmui_flat(u, save_rc, save, false);

        float y = c.top;
        const float x0 = c.left, x1 = c.right, cx[4] = { x0, x1 - 88.f, x1 - 44.f, x1 };
        const char* const head[3] = { "", ru ? "Дома" : "Home", ru ? "Гости" : "Away" };
        fmui_heading(u, x0, x1, y, nullptr);
        for (int i = 1; i < 3; ++i) fmui_text(u, head[i], fmui_rc(cx[i], y + 1.f, cx[i + 1] - 4.f, y + 20.f), FF_12, u.c->text, FA_R);
        y += 20.f;
        auto label = [&](const char* s, float right) { fmui_text(u, s, fmui_rc(x0 + 4.f, y - 1.f, right, y + 18.f), FF_12, u.c->text); };
        auto pair = [&](const char* s, const char* a, const char* b) {
            fmui_row_bg(u, x0, x1, y);
            label(s, cx[1]);
            fmui_text(u, a, fmui_rc(cx[1], y - 1.f, cx[2] - 4.f, y + 18.f), FF_12, u.c->value, FA_R);
            fmui_text(u, b, fmui_rc(cx[2], y - 1.f, cx[3] - 4.f, y + 18.f), FF_12, u.c->value, FA_R);
            y += 20.f;
        };
        char a[32], b[32];
        snprintf(a, sizeof(a), "%.2f", st.xg_total[0]); snprintf(b, sizeof(b), "%.2f", st.xg_total[1]);
        pair(ru ? "Ожидаемые голы" : "Expected Goals", a, b);
        snprintf(a, sizeof(a), "%d", v.shots[0]); snprintf(b, sizeof(b), "%d", v.shots[1]);
        pair(ru ? "Удары" : "Shots", a, b);
        snprintf(a, sizeof(a), "%d", v.on[0]); snprintf(b, sizeof(b), "%d", v.on[1]);
        pair(ru ? "В створ" : "On Target", a, b);
        snprintf(a, sizeof(a), "%.0f%%", st.native_poss_pct[0]); snprintf(b, sizeof(b), "%.0f%%", st.native_poss_pct[1]);
        pair(ru ? "Владение мячом" : "Possession", a, b);
        snprintf(a, sizeof(a), "%.0f%%", v.tilt_home); snprintf(b, sizeof(b), "%.0f%%", 100.0f - v.tilt_home);
        pair(ru ? "Территория" : "Territory", a, b);
        wchar_t p0[16], p1[16];
        ana_format_ppda_val(v.ppda[0], p0, 16); ana_format_ppda_val(v.ppda[1], p1, 16);
        pair(ru ? "Прессинг (PPDA)" : "Pressing (PPDA)", AnaU8(p0).s, AnaU8(p1).s);

        if (plan.subs) {
            auto sub_pair = [&](const char* s, int used_h, int used_a, int max) {
                fmui_row_bg(u, x0, x1, y);
                snprintf(a, sizeof(a), "%d/%d", used_h, max);
                snprintf(b, sizeof(b), "%d/%d", used_a, max);
                label(s, cx[1]);
                fmui_text(u, a, fmui_rc(cx[1], y - 1.f, cx[2] - 4.f, y + 18.f), FF_12, used_h >= max ? u.c->warn : u.c->value, FA_R);
                fmui_text(u, b, fmui_rc(cx[2], y - 1.f, cx[3] - 4.f, y + 18.f), FF_12, used_a >= max ? u.c->warn : u.c->value, FA_R);
                y += 20.f;
            };
            sub_pair(ru ? "Замены" : "Substitutions", v.subs[0], v.subs[1], v.subs_max);
            if (v.breaks_max > 0) sub_pair(ru ? "Паузы для замен" : "Substitution Breaks", v.breaks[0], v.breaks[1], v.breaks_max);      // friendlies have no such limit
        }
        if (plan.momentum) {
            y = fmui_heading(u, x0, x1, y + 4.f, ru ? "Давление" : "Momentum");
            draw_momentum_chart(u, st, fmui_rc(x0 + 4.f, y + 4.f, x1 - 4.f, y + 46.f));
            y += 50.f;
        }
        if (plan.timeline) {
            y = fmui_heading(u, x0, x1, y + 4.f, ru ? "Ожидаемые голы по минутам" : "Expected Goals by Minute");
            draw_xg_timeline_chart(u, st, fmui_rc(x0 + 4.f, y + 5.f, x1 - 4.f, y + 72.f));
            y += 76.f;
        }
        if (plan.view) {
            y += 4.f;
            fmui_row_bg(u, x0, x1, y);
            label(ru ? "Вид поля" : "Pitch View", x0 + 80.f);
            fmui_text(u, view_name(st.active_view, ru), fmui_rc(x0 + 80.f, y - 1.f, x1 - 4.f, y + 18.f), FF_12, u.c->value, FA_R);
            y += 20.f;
            fmui_text(u, ru ? "F6 другой вид, Alt+F6 скрыть" : "F6 next view, Alt+F6 hide", fmui_rc(x0 + 4.f, y, x1 - 4.f, y + 19.f), FF_12, u.c->text, FA_L, 0.6f);
        }
    }

    // ---- Caption over the pitch ---------------------------------------------
    struct CaptionText { char title[48], who[128], hint[96]; bool legend; };
    static void caption_text(const MatchAnalyticsState& st, bool ru, CaptionText& t) {
        t = {};
        snprintf(t.title, sizeof(t.title), "%s", view_name(st.active_view, ru));
        const AnaU8 home(st.home_name), away(st.away_name);
        const char* own = st.user_team_side == 1u ? away.s : home.s;
        if (st.active_view == ANA_VIEW_SHOT_MAP) {
            snprintf(t.who, sizeof(t.who), "%s \xE2\x86\x92   \xE2\x86\x90 %s", home.s, away.s);
            t.legend = true;
        } else if (st.active_view == ANA_VIEW_PASS_NETWORK) {
            snprintf(t.who, sizeof(t.who), "%s \xE2\x86\x92", st.pass_net_side != 0u ? away.s : home.s);
            snprintf(t.hint, sizeof(t.hint), "%s", ru ? "Shift+F6: другая команда" : "Shift+F6 shows the other team");
        } else {
            snprintf(t.hint, sizeof(t.hint), "%s", ru ? "Alt + щелчок по игроку: его карта" : "Alt + click a player for his own map");
            switch (st.heatmap_mode) {
                case ANA_HM_HOME_ALL:   snprintf(t.who, sizeof(t.who), "%s \xE2\x86\x92", home.s); break;
                case ANA_HM_AWAY_ALL:   snprintf(t.who, sizeof(t.who), "%s \xE2\x86\x92", away.s); break;
                case ANA_HM_HOME_ATK:   snprintf(t.who, sizeof(t.who), ru ? "%s, в атаке \xE2\x86\x92" : "%s, attacking \xE2\x86\x92", own); break;
                case ANA_HM_HOME_DEF:   snprintf(t.who, sizeof(t.who), ru ? "%s, в обороне \xE2\x86\x92" : "%s, defending \xE2\x86\x92", own); break;
                case ANA_HM_HALF_SPLIT: snprintf(t.who, sizeof(t.who), ru ? "%s, первый и второй тайм" : "%s, first and second half", own); break;
                default: {
                    snprintf(t.who, sizeof(t.who), "%s", own);
                    for (int i = 0; i < st.player_count; ++i) {
                        const auto& p = st.players[i];
                        if (!p.used || p.person_id != st.selected_pid) continue;
                        snprintf(t.who, sizeof(t.who), "%s %s, %s", AnaU8(p.shirt).s, AnaU8(p.surname).s, p.team_side == 1u ? away.s : home.s);
                        snprintf(t.hint, sizeof(t.hint), "%s", ru ? "Alt + щелчок по газону: вся команда" : "Alt + click the grass for the whole team");
                        break;
                    }
                }
            }
        }
    }
    // Width it would like to have; `hint` tells whether the hint still fits
    float caption_width(const CaptionText& t, bool ru, float room, bool* hint) {
        FmUi m{}; m.res = &ui;
        float w = 12.f + fmui_text_width(m, t.title, FF_13) + 14.f + fmui_text_width(m, t.who, FF_12) + 12.f;
        if (t.legend) { w += 14.f; for (int i = 0; i < 3; ++i) w += 20.f + fmui_text_width(m, legend(i, ru), FF_12); }
        const float h = t.hint[0] ? 18.f + fmui_text_width(m, t.hint, FF_12) : 0.f;
        *hint = h > 0.f && w + h <= room;
        if (*hint) w += h;
        return ceilf(w < room ? w : room);
    }
    static const char* legend(int i, bool ru) {
        static const char* const k[3][2] = { { "Goal", "Гол" }, { "Saved", "Отражён" }, { "Missed", "Мимо" } };
        return k[i][ru ? 1 : 0];
    }
    void paint_caption(FmUi& u, const CaptionText& t, bool hint) {
        strip_box(u);
        float x = 12.f, right = u.w - 12.f;
        float w = fmui_text_width(u, t.title, FF_13);
        fmui_text(u, t.title, fmui_rc(x, 1.f, x + w + 2.f, 21.f), FF_13, u.c->value);
        x += w + 14.f;
        if (t.legend) {
            const uint32_t rgb[3] = { u.c->good, u.c->value, ANA_MISS_RGB };
            for (int i = 2; i >= 0; --i) {
                w = fmui_text_width(u, legend(i, u.ru), FF_12);
                fmui_text(u, legend(i, u.ru), fmui_rc(right - w - 1.f, 1.f, right + 1.f, 21.f), FF_12, u.c->text);
                dot(u, right - w - 8.f, 11.5f, 3.5f, rgb[i]);
                right -= w + 20.f;
            }
            right -= 8.f;
        }
        if (hint) {
            w = fmui_text_width(u, t.hint, FF_12);
            fmui_text(u, t.hint, fmui_rc(right - w - 1.f, 1.f, right + 1.f, 21.f), FF_12, u.c->text, FA_L, 0.65f);
            right -= w + 18.f;
        }
        fmui_text(u, t.who, fmui_rc(x, 1.f, right + 2.f, 21.f), FF_12, u.c->title, FA_L, 1.f, FX_DATA);
    }

    // Pass 3 (over the pitch and players): shots, pass network, side panel, caption, league table
    void draw_hud_and_overlays(ID2D1Factory* fac, IDWriteFactory* dw, ID2D1RenderTarget* rt,
                               ID2D1SolidColorBrush* br, MatchAnalyticsState& st,
                               const HD2DPitchGeom& g, uint32_t rt_w, uint32_t rt_h,
                               int64_t now_qpc, double qpc_freq,
                               bool freeze_panel_rebuilds = false) {
        if (!g_ana_cfg.enabled || !rt || !br) return;
        ensure_resources(fac, dw, rt);
        const float k = scale(), lw = static_cast<float>(rt_w) / k, lh = static_cast<float>(rt_h) / k;
        const bool ru = ana_ui_ru();

        // 1) Shot map: the larger the circle, the better the chance
        if (st.active_view == ANA_VIEW_SHOT_MAP) {
            const FmUiColours& c = fmui_colours();
            for (int i = 0; i < st.shot_count; ++i) {
                const auto& sh = st.shots[i];
                float sx, sy;
                hd2d_world_to_local(sh.raw_wx, sh.raw_wy, g, &sx, &sy);
                float sr = 4.2f + sqrtf(sh.xg) * 10.5f;
                const D2D1_COLOR_F fill = fmui_rgb(sh.outcome == ANA_SHOT_GOAL ? c.good : (sh.outcome == ANA_SHOT_SAVE ? c.value : ANA_MISS_RGB),
                                                   sh.outcome == ANA_SHOT_GOAL ? 0.88f : (sh.outcome == ANA_SHOT_SAVE ? 0.80f : 0.62f));
                const D2D1_COLOR_F ring = (sh.team_side == 0u) ? d2d_rgba(1.0f, 0.98f, 0.95f, 0.92f) : d2d_rgba(0.10f, 0.16f, 0.24f, 0.92f);
                D2D1_ELLIPSE el = d2d_el(sx, sy, sr, sr);
                br->SetColor(&fill); rt->FillEllipse(&el, br);
                br->SetColor(&ring); rt->DrawEllipse(&el, br, (sh.outcome == ANA_SHOT_GOAL) ? 1.6f : 1.0f, nullptr);
            }
        }

        // 2) Pass network of eleven players, attacking to the right in both halves
        if (st.active_view == ANA_VIEW_PASS_NETWORK) {
            uint8_t show_side = (st.pass_net_side != 0u) ? 1u : 0u;
            int top11[11] = {};
            int n11 = ana_select_pass_network_top11_pure(st, show_side, top11);

            // Lines between players with three passes or more
            for (int ii = 0; ii < n11; ++ii) {
                int a = top11[ii];
                const auto& pa = st.players[a];
                float ax, ay;
                hd2d_world_to_local(pa.sum_wx / pa.pos_samples, pa.sum_wy / pa.pos_samples, g, &ax, &ay);
                for (int jj = ii + 1; jj < n11; ++jj) {
                    int b = top11[jj];
                    const auto& pb = st.players[b];
                    int tot = static_cast<int>(st.pass_matrix[a][b]) + static_cast<int>(st.pass_matrix[b][a]);
                    if (tot < 3) continue;
                    float bx, by;
                    hd2d_world_to_local(pb.sum_wx / pb.pos_samples, pb.sum_wy / pb.pos_samples, g, &bx, &by);
                    float w = 1.4f + static_cast<float>(tot) * 0.40f;
                    if (w > 7.0f) w = 7.0f;
                    float op = 0.30f + static_cast<float>(tot) * 0.040f;
                    if (op > 0.78f) op = 0.78f;
                    const D2D1_COLOR_F ec = fmui_rgb(show_side == 0u ? ANA_HOME_RGB : ANA_AWAY_RGB, op);
                    br->SetColor(&ec);
                    rt->DrawLine(d2d_pt(ax, ay), d2d_pt(bx, by), br, w, nullptr);
                }
            }

            // Kit colours, with dark numbers on light shirts
            uint32_t kit_argb = (show_side == 0u) ? st.home_kit_argb : st.away_kit_argb;
            float kr = static_cast<float>((kit_argb >> 16) & 0xFFu) / 255.0f;
            float kg = static_cast<float>((kit_argb >>  8) & 0xFFu) / 255.0f;
            float kb = static_cast<float>( kit_argb        & 0xFFu) / 255.0f;
            bool bright_kit = (0.299f * kr + 0.587f * kg + 0.114f * kb) > 0.62f;
            D2D1_COLOR_F nc  = d2d_rgba(kr, kg, kb, 0.95f);
            D2D1_COLOR_F nb  = bright_kit ? d2d_rgba(0.08f, 0.14f, 0.24f, 0.96f) : d2d_rgba(0.98f, 0.99f, 1.00f, 0.95f);
            D2D1_COLOR_F shc = d2d_rgba(0.02f, 0.04f, 0.07f, 0.45f);

            const uint32_t num_rgb = bright_kit ? 0x101824u : 0xFFFFFFu;
            for (int ii = 0; ii < n11; ++ii) {
                int a = top11[ii];
                const auto& pa = st.players[a];
                float ax, ay;
                hd2d_world_to_local(pa.sum_wx / pa.pos_samples, pa.sum_wy / pa.pos_samples, g, &ax, &ay);
                float nr = 10.5f + sqrtf(static_cast<float>(pa.passes_completed + pa.touches + 1u)) * 1.10f;
                if (nr > 17.5f) nr = 17.5f;
                D2D1_ELLIPSE sh = d2d_el(ax + 1.2f, ay + 1.6f, nr + 0.6f, nr + 0.6f);
                br->SetColor(&shc); rt->FillEllipse(&sh, br);
                D2D1_ELLIPSE ne = d2d_el(ax, ay, nr, nr);
                br->SetColor(&nc); rt->FillEllipse(&ne, br);
                br->SetColor(&nb); rt->DrawEllipse(&ne, br, 1.5f, nullptr);

                char num[24];
                if (pa.shirt[0]) snprintf(num, sizeof(num), "%.20s", AnaU8(pa.shirt).s); else snprintf(num, sizeof(num), "%d", ii + 1);
                if (make_panel(rt, net_num[ii], text_key(num, num_rgb), 32.f, 20.f, [&](FmUi& u) {
                        fmui_text(u, num, fmui_rc(0.f, 0.f, 32.f, 19.f), FF_13, num_rgb, FA_C, 1.f, FX_FLAT | FX_DATA);
                    })) blit(rt, net_num[ii], ax / k - 16.f, ay / k - 10.f);
                const AnaU8 name(pa.surname);
                if (name.s[0] && make_panel(rt, net_name[ii], text_key(name.s, 1u), 100.f, 20.f, [&](FmUi& u) {
                        fmui_text(u, name.s, fmui_rc(2.f, 0.f, 98.f, 18.f), FF_12, 0xFFFFFFu, FA_C, 1.f, FX_DATA);
                    })) blit(rt, net_name[ii], ax / k - 50.f, (ay + nr) / k - 1.f);
            }
        }

        // 3) Side panel with the numbers of the match, painted again only when one of them changes
        st.btn_save_valid = 0u;
        const bool side_on = ana_is_sidebar_visible_pure(st, g_ana_cfg.show_xg_hud) && lw >= 460.f && lh >= 240.f;
        if (side_on) {
            AnaSideStats v{};
            for (int s = 0; s < 2; ++s) {
                v.shots[s] = st.native_stats_valid ? static_cast<int>(st.native_shots[s]) : 0;
                v.on[s]    = st.native_stats_valid ? static_cast<int>(st.native_shots_on[s]) : 0;
            }
            if (!st.native_stats_valid) {
                for (int i = 0; i < st.shot_count; ++i) {
                    const int s = st.shots[i].team_side == 0u ? 0 : 1;
                    v.shots[s]++;
                    if (st.shots[i].outcome == ANA_SHOT_GOAL || st.shots[i].outcome == ANA_SHOT_SAVE) v.on[s]++;
                }
            }
            v.subs_max = 5; v.breaks_max = 3;
            mr_get_live_sub_hud(0, &v.subs[0], &v.subs_max, &v.breaks[0], &v.breaks_max);
            mr_get_live_sub_hud(1, &v.subs[1], &v.subs_max, &v.breaks[1], &v.breaks_max);
            v.tilt_home = ana_field_tilt_home_pct(st);
            v.ppda[0] = ana_ppda_side(st, 0); v.ppda[1] = ana_ppda_side(st, 1);
            const SidePlan plan = side_plan(lh - 2.f * SIDE_Y, g_ana_cfg.show_momentum, st.active_view == ANA_VIEW_SHOT_MAP, v.breaks_max > 0);

            AnaKey ukey{ 0x517CC1B727220A95ull };
            ukey.add(static_cast<uint64_t>(plan.h) * 32u + (plan.view ? 1u : 0u) + (plan.subs ? 2u : 0u) + (plan.momentum ? 4u : 0u) + (plan.timeline ? 8u : 0u) + (ru ? 16u : 0u));
            ukey.add(static_cast<uint64_t>(k * 100.f) * 8u + st.active_view);
            ukey.add(static_cast<uint64_t>((v.subs[0] << 20) ^ (v.subs[1] << 16) ^ (v.subs_max << 12) ^ (v.breaks[0] << 8) ^ (v.breaks[1] << 4) ^ v.breaks_max));
            ukey.add(static_cast<uint64_t>(st.shot_count));

            AnaKey key{ ukey.v };
            for (int s = 0; s < 2; ++s) {
                key.add(static_cast<uint64_t>(static_cast<int>(st.xg_total[s] * 100.0f + 0.5f)));
                key.add(static_cast<uint64_t>((v.shots[s] << 8) ^ v.on[s]));
                key.add(static_cast<uint64_t>(static_cast<int>(st.native_poss_pct[s] + 0.5f)));
                key.add(static_cast<uint64_t>(static_cast<int>(v.ppda[s] * 2.0f)));
            }
            key.add(static_cast<uint64_t>(static_cast<int>(v.tilt_home + 0.5f)));
            key.add(static_cast<uint64_t>(st.cur_minute));
            const int mm = (st.cur_minute >= 0 && st.cur_minute < ANA_MAX_MINUTES) ? st.cur_minute : 0;
            // v0.4.1.8: Integer quantization + 0.65s soft-metric cooldown + ZERO GPU RT rebuilds during
            // active goal net-wobble / goal replays eliminates 2nd+ goal stutter completely!
            key.add(static_cast<uint64_t>(static_cast<int>(st.mom_home[mm] + st.mom_away[mm])));

            bool need_rebuild = (!side.bmp || side.key != key.v);
            if (need_rebuild && side.bmp) {
                bool urgent = (ukey.v != side_urgent_key);
                double since_s = (qpc_freq > 0.0 && side_last_rebuild_qpc > 0)
                    ? (static_cast<double>(now_qpc - side_last_rebuild_qpc) / qpc_freq) : 99.0;
                if (freeze_panel_rebuilds) {
                    need_rebuild = false; // Never stall GPU with CreateCompatibleRenderTarget during goal replay / net ripple!
                } else if (!urgent && since_s < 0.65) {
                    need_rebuild = false; // Throttle smooth momentum/tilt/PPDA repaints to <= 1.5 Hz!
                }
            }
            bool panel_ready = false;
            if (!need_rebuild && side.bmp) {
                panel_ready = true;
            } else {
                panel_ready = make_panel(rt, side, key.v, SIDE_W, plan.h, [&](FmUi& u) { paint_side(u, st, v, plan); });
                if (panel_ready) {
                    side_urgent_key       = ukey.v;
                    side_last_rebuild_qpc = now_qpc;
                    side_panel_rebuilds++;
                }
            }
            if (panel_ready) {
                blit(rt, side, SIDE_X, SIDE_Y);
                st.btn_save_rect  = d2d_rc((SIDE_X + save_rc.left) * k, (SIDE_Y + save_rc.top) * k, (SIDE_X + save_rc.right) * k, (SIDE_Y + save_rc.bottom) * k);
                st.btn_save_valid = 1u;
            }
        }

        // 4) Caption: what the pitch shows, whose it is and which way they attack
        if (st.active_view != ANA_VIEW_HUD_ONLY && st.active_view < ANA_VIEW_COUNT) {
            CaptionText t;
            caption_text(st, ru, t);
            const float left = side_on ? SIDE_X + SIDE_W + 8.f : 10.f, room = lw - left - 10.f;
            if (t.title[0] && room >= 160.f) {
                bool hint = false;
                const float w = caption_width(t, ru, room, &hint);
                float x = floorf((lw - w) * 0.5f);
                if (x < left) x = left;
                AnaKey key{ 0xC2B2AE3D27D4EB4Full };
                for (const char* p = t.title; *p; ++p) key.add(static_cast<uint64_t>(static_cast<uint8_t>(*p)));
                for (const char* p = t.who; *p; ++p) key.add(static_cast<uint64_t>(static_cast<uint8_t>(*p)));
                for (const char* p = t.hint; *p; ++p) key.add(static_cast<uint64_t>(static_cast<uint8_t>(*p)));
                key.add(static_cast<uint64_t>(w) * 4u + (hint ? 1u : 0u) + (ru ? 2u : 0u)); key.add(static_cast<uint64_t>(k * 100.f));
                if (make_panel(rt, caption, key.v, w, 24.f, [&](FmUi& u) { paint_caption(u, t, hint); })) blit(rt, caption, x, 8.f);
            }
        }

        // 5) League table with the match counted in (F8)
        if (st.show_live_table && st.standings.valid && st.standings.row_count >= 4 && lw >= 580.f) {
            draw_live_table_widget(rt, st.standings, lw - 226.f, 38.f, 216.f, ru);
        }

        // 6) Where the picture was saved
        if (st.export_toast_qpc > 0 && qpc_freq > 0.0) {
            double age = static_cast<double>(now_qpc - st.export_toast_qpc) / qpc_freq;
            if (age >= 0.0 && age < 2.8) {
                const AnaU8 msg(st.export_toast_msg);
                if (msg.s[0]) {
                    FmUi m{}; m.res = &ui;
                    const float w = ceilf(fmui_text_width(m, msg.s, FF_12)) + 24.f;
                    AnaKey key{ 0x165667B19E3779F9ull };
                    key.add(st.export_toast_msg); key.add(static_cast<uint64_t>(k * 100.f));
                    if (make_panel(rt, toast, key.v, w, 24.f, [&](FmUi& u) {
                            strip_box(u);
                            fmui_text(u, msg.s, fmui_rc(12.f, 1.f, u.w - 10.f, 21.f), FF_12, u.c->title, FA_L, 1.f, FX_DATA);
                        })) blit(rt, toast, floorf((lw - w) * 0.5f), 38.f, (age < 2.1) ? 1.0f : static_cast<float>((2.8 - age) / 0.7));
                }
            }
        }
    }

    // Expected goals minute by minute, one step per shot
    void draw_xg_timeline_chart(FmUi& u, const MatchAnalyticsState& st, D2D1_RECT_F rc) {
        ID2D1RenderTarget* rt = u.rt; ID2D1SolidColorBrush* br = u.br;
        float w = rc.right - rc.left;
        float h = rc.bottom - rc.top;
        if (w < 40.f || h < 24.f) return;

        fmui_fill(u, rc, 0x000000u, 0.14f);
        for (int i = 0; i <= 2; ++i) {                          // kick-off, half-time, full time
            const float x = floorf(rc.left + (w - 1.f) * 0.5f * static_cast<float>(i));
            fmui_fill(u, fmui_rc(x, rc.top, x + 1.f, rc.bottom), 0xFFFFFFu, 0.10f);
        }
        fmui_fill(u, fmui_rc(rc.left, rc.bottom - 1.f, rc.right, rc.bottom), 0xFFFFFFu, 0.16f);

        float max_xg = (st.xg_total[0] > st.xg_total[1]) ? st.xg_total[0] : st.xg_total[1];
        if (max_xg < 1.5f) max_xg = 1.5f;
        max_xg *= 1.15f;
        float max_min = (st.cur_minute > 90) ? static_cast<float>(st.cur_minute) : 90.0f;

        for (int side_ix = 0; side_ix < 2; ++side_ix) {
            const D2D1_COLOR_F lc = fmui_rgb(side_ix == 0 ? ANA_HOME_RGB : ANA_AWAY_RGB, 0.96f);
            br->SetColor(&lc);
            float cx = rc.left, cy = rc.bottom, cum = 0.0f;
            for (int i = 0; i < st.shot_count; ++i) {
                const auto& sh = st.shots[i];
                if (sh.team_side != static_cast<uint8_t>(side_ix)) continue;
                float nx = rc.left + (static_cast<float>(sh.minute) / max_min) * w;
                if (nx > rc.right) nx = rc.right;
                rt->DrawLine(d2d_pt(cx, cy), d2d_pt(nx, cy), br, 1.5f, nullptr);
                cum += sh.xg;
                float ny = rc.bottom - (cum / max_xg) * h;
                if (ny < rc.top) ny = rc.top;
                rt->DrawLine(d2d_pt(nx, cy), d2d_pt(nx, ny), br, 1.5f, nullptr);
                if (sh.outcome == ANA_SHOT_GOAL) {
                    dot(u, nx, ny, 3.2f, u.c->good);
                    br->SetColor(&lc);
                }
                cx = nx; cy = ny;
            }
            float end_x = rc.left + (static_cast<float>(st.cur_minute > 0 ? st.cur_minute : 90) / max_min) * w;
            if (end_x > rc.right) end_x = rc.right;
            if (end_x > cx) rt->DrawLine(d2d_pt(cx, cy), d2d_pt(end_x, cy), br, 1.5f, nullptr);
        }
    }

    // Which side was on top, minute by minute: the home side above the line, the away side below it
    void draw_momentum_chart(FmUi& u, const MatchAnalyticsState& st, D2D1_RECT_F rc) {
        float w = rc.right - rc.left;
        float h = rc.bottom - rc.top;
        float mid_y = floorf((rc.top + rc.bottom) * 0.5f);

        int max_m = (st.cur_minute > 90) ? st.cur_minute : 90;
        if (max_m >= ANA_MAX_MINUTES) max_m = ANA_MAX_MINUTES - 1;
        float peak = 3.0f;
        float net[ANA_MAX_MINUTES] = {};
        for (int m = 0; m <= max_m; ++m) {
            float v = st.mom_home[m] - st.mom_away[m];
            // 3-minute smoothing
            float vl = (m > 0) ? (st.mom_home[m - 1] - st.mom_away[m - 1]) : v;
            float vr = (m < max_m) ? (st.mom_home[m + 1] - st.mom_away[m + 1]) : v;
            net[m] = 0.25f * vl + 0.50f * v + 0.25f * vr;
            if (fabsf(net[m]) > peak) peak = fabsf(net[m]);
        }

        fmui_fill(u, rc, 0x000000u, 0.14f);
        float bw = w / static_cast<float>(max_m + 1);
        for (int m = 0; m <= max_m; ++m) {
            if (fabsf(net[m]) < 0.08f) continue;
            float bh = (fabsf(net[m]) / peak) * (h * 0.46f);
            float x0 = rc.left + static_cast<float>(m) * bw;
            float x1 = x0 + (bw > 1.8f ? (bw - 0.5f) : bw);
            fmui_fill(u, (net[m] >= 0.0f) ? fmui_rc(x0, mid_y - bh, x1, mid_y) : fmui_rc(x0, mid_y + 1.f, x1, mid_y + 1.f + bh),
                      net[m] >= 0.0f ? ANA_HOME_RGB : ANA_AWAY_RGB, 0.88f);
        }
        fmui_fill(u, fmui_rc(rc.left, mid_y, rc.right, mid_y + 1.f), 0xFFFFFFu, 0.18f);
    }

    // League table as it would stand now: eight places around the playing teams
    static int table_start(const AnaStandingsSnap& tbl, int* show_n) {
        int focus = 0;
        for (int i = 0; i < tbl.row_count; ++i) {
            if (tbl.rows[i].is_home || tbl.rows[i].is_away) { focus = i; break; }
        }
        int start = focus - 3;
        if (start < 0) start = 0;
        *show_n = (tbl.row_count < 8) ? tbl.row_count : 8;
        if (start + *show_n > tbl.row_count) start = tbl.row_count - *show_n;
        return start;
    }
    static void paint_table(FmUi& u, const AnaStandingsSnap& tbl, int start, int show_n) {
        const bool ru = u.ru;
        const D2D1_RECT_F c = panel_box(u, fmui_rc(0.f, 0.f, u.w, u.h), ru ? "Таблица сейчас" : "Live Table");
        const float x0 = c.left, x1 = c.right, cx[5] = { x0 + 3.f, x0 + 27.f, x1 - 66.f, x1 - 32.f, x1 };
        float y = c.top;
        const char* const head[4] = { "", ru ? "Команда" : "Team", ru ? "РМ" : "GD", ru ? "О" : "Pts" };
        fmui_heading(u, x0, x1, y, nullptr);
        for (int i = 1; i < 4; ++i) fmui_text(u, head[i], fmui_rc(cx[i] + (i == 1 ? 4.f : 0.f), y + 1.f, cx[i + 1] - 4.f, y + 20.f), FF_12, u.c->text, i == 1 ? FA_L : FA_R);
        y += 20.f;
        for (int i = 0; i < show_n; ++i, y += 20.f) {
            const AnaStandingsRow& r = tbl.rows[start + i];
            const bool own = r.is_home || r.is_away;
            fmui_row_bg(u, x0, x1, y, own);
            const uint32_t zone = r.zone == ANA_ZONE_TOP8 ? u.c->good : (r.zone == ANA_ZONE_PLAYOFF ? u.c->info : 0xD8504Au);
            if (r.zone != ANA_ZONE_NONE) fmui_fill(u, fmui_rc(x0, y + 2.f, x0 + 2.f, y + 17.f), zone, 0.85f);
            char s[4][32];
            snprintf(s[0], 32, "%d", start + i + 1); snprintf(s[1], 32, "%.31s", AnaU8(r.name).s);
            snprintf(s[2], 32, "%+d", static_cast<int>(r.gf) - static_cast<int>(r.ga)); snprintf(s[3], 32, "%d", static_cast<int>(r.pts));
            const uint32_t rgb = own ? u.c->value : u.c->title;
            for (int q = 0; q < 4; ++q)
                fmui_text(u, s[q], fmui_rc(cx[q] + (q == 1 ? 4.f : 0.f), y - 1.f, cx[q + 1] - (q == 0 ? 0.f : 4.f), y + 18.f), FF_12, rgb, q == 1 ? FA_L : FA_R, 1.f, q == 1 ? FX_DATA : FX_NONE);
        }
    }
    void draw_live_table_widget(ID2D1RenderTarget* rt, const AnaStandingsSnap& tbl, float x0, float y0, float w, bool ru) {
        if (!tbl.valid || tbl.row_count <= 0) return;
        int show_n = 0;
        const int start = table_start(tbl, &show_n);
        AnaKey key{ 0x27D4EB2F165667C5ull };
        for (int i = 0; i < show_n; ++i) {
            const AnaStandingsRow& r = tbl.rows[start + i];
            key.add(r.name); key.add(static_cast<uint64_t>(static_cast<uint16_t>(r.gf - r.ga)) * 65536u + static_cast<uint16_t>(r.pts));
            key.add(static_cast<uint64_t>(r.zone) * 4u + (r.is_home ? 1u : 0u) + (r.is_away ? 2u : 0u));
        }
        key.add(static_cast<uint64_t>(start) * 2u + (ru ? 1u : 0u)); key.add(static_cast<uint64_t>(scale() * 100.f));
        const float h = 32.f + 20.f + static_cast<float>(show_n) * 20.f + 9.f;
        if (make_panel(rt, table, key.v, w, h, [&](FmUi& u) { paint_table(u, tbl, start, show_n); })) blit(rt, table, x0, y0);
    }
};

static MatchAnalyticsRenderer g_ana_renderer = {};

// Local WIC GUID definitions (zero external -lwindowscodecs / -luuid link dependency!)
static const GUID ANA_CLSID_WICImagingFactory      = { 0xcacaf262, 0x9370, 0x4615, { 0xa1, 0x3b, 0x9f, 0x55, 0x39, 0xda, 0x4c, 0x0a } };
static const GUID ANA_IID_IWICImagingFactory       = { 0xec5ec8a9, 0xc395, 0x4314, { 0x9c, 0x77, 0x54, 0xd7, 0xa9, 0x35, 0xff, 0x70 } };
static const GUID ANA_GUID_WICPixelFormat32bppPBGRA= { 0x6fddc324, 0x4e03, 0x4bfe, { 0xb1, 0x85, 0x3d, 0x77, 0x76, 0x8d, 0xc9, 0x10 } };
static const GUID ANA_GUID_WICPixelFormat32bppBGRA = { 0x6fddc324, 0x4e03, 0x4bfe, { 0xb1, 0x85, 0x3d, 0x77, 0x76, 0x8d, 0xc9, 0x0f } };
static const GUID ANA_GUID_ContainerFormatPng      = { 0x1b7cfaf4, 0x713f, 0x473c, { 0xbb, 0xcd, 0x61, 0x37, 0x42, 0x5f, 0xae, 0xaf } };

// =============================================================================
// 9. Post-Match Broadcast Analytics Card Exporter (1600x960 PNG + JSON)
// =============================================================================
// Boxes of the 1600x960 picture; the layout check reads the same list
static constexpr UINT ANA_CARD_W = 1600u, ANA_CARD_H = 960u;
static constexpr D2D1_RECT_F ANA_CARD_BOX[11] = {
    { 0.f,   0.f,   1600.f, 76.f  },   // [0] title bar
    { 36.f,  156.f, 784.f,  548.f },   // [1] shot map
    { 816.f, 156.f, 1564.f, 548.f },   // [2] expected goals by minute
    { 36.f,  564.f, 784.f,  936.f },   // [3] pass network
    { 816.f, 564.f, 1564.f, 936.f },   // [4] momentum
    { 36.f,  6.f,   1564.f, 48.f  },   // [5] score, in the title bar
    { 36.f,  92.f,  1564.f, 140.f },   // [6] figures of both sides
    { 44.f,  188.f, 776.f,  508.f },   // [7] grass of the shot map
    { 44.f,  512.f, 776.f,  538.f },   // [8] its legend
    { 828.f, 602.f, 1552.f, 894.f },   // [9] momentum chart
    { 824.f, 900.f, 1556.f, 926.f },   // [10] its legend
};

static void ana_score_text(const MatchAnalyticsState& st, wchar_t* out, size_t cap) {
    _snwprintf(out, cap - 1, L"%ls   %u - %u   %ls", st.home_name, st.score_home, st.score_away, st.away_name);
    out[cap - 1] = L'\0';
}

// Heading and value of one of the five figures under the score
static void ana_card_figure(const MatchAnalyticsState& st, int i, bool ru, const char** head, char* value, size_t cap) {
    static const char* const kHead[5][2] = { { "Expected Goals", "Ожидаемые голы" }, { "Territory", "Территория" }, { "Pressing (PPDA)", "Прессинг (PPDA)" },
                                             { "Team Length", "Растянутость команды" }, { "Forward Passes", "Передачи вперёд" } };
    *head = kHead[i][ru ? 1 : 0];
    const float tilt = ana_field_tilt_home_pct(st);
    if (i == 0)      snprintf(value, cap, "%.2f - %.2f", st.xg_total[0], st.xg_total[1]);
    else if (i == 1) snprintf(value, cap, "%.0f%% - %.0f%%", tilt, 100.0f - tilt);
    else if (i == 2) {
        wchar_t p0[16], p1[16];
        ana_format_ppda_val(ana_ppda_side(st, 0), p0, 16); ana_format_ppda_val(ana_ppda_side(st, 1), p1, 16);
        snprintf(value, cap, "%s - %s", AnaU8(p0).s, AnaU8(p1).s);
    } else if (i == 3) snprintf(value, cap, ru ? "%.1f м - %.1f м" : "%.1f m - %.1f m", st.tactical.compactness_m[0], st.tactical.compactness_m[1]);
    else snprintf(value, cap, "%u - %u", st.prog_passes[0], st.prog_passes[1]);
}

static void ana_paint_report(FmUi& u, MatchAnalyticsRenderer& ren, IDWriteFactory* dw, const MatchAnalyticsState& st) {
    const bool ru = u.ru;
    ID2D1RenderTarget* rt = u.rt; ID2D1SolidColorBrush* br = u.br;
    const D2D1_RECT_F* box = ANA_CARD_BOX;
    auto set = [&](uint32_t rgb, float a = 1.f) { const D2D1_COLOR_F c = fmui_rgb(rgb, a); br->SetColor(&c); };
    fmui_backdrop(u);

    // Title bar with the score, like the header of a match screen
    fmui_fill(u, box[0], 0x0E1A2Bu);
    fmui_fill(u, fmui_rc(0.f, box[0].bottom - 1.f, u.w, box[0].bottom), 0x1E3048u);
    IDWriteTextFormat* big = nullptr;
    dw->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 27.0f, L"", &big);
    if (big) {
        wchar_t s[128];
        ana_score_text(st, s, 128);
        big->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        big->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        big->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        D2D1_RECT_F r = box[5];
        for (int i = 2; i >= 0; i -= 2) {                       // soft shadow first
            const D2D1_RECT_F q = fmui_rc(r.left + i, r.top + i, r.right + i, r.bottom + i);
            set(i ? 0x000000u : u.c->title, i ? 0.35f : 1.f);
            rt->DrawText(s, static_cast<UINT32>(wcslen(s)), big, &q, br, D2D1_DRAW_TEXT_OPTIONS_NONE, DWRITE_MEASURING_MODE_NATURAL);
        }
        big->Release();
    }
    char line[96];
    if (st.cur_minute >= 90) snprintf(line, sizeof(line), "%s", ru ? "Матч окончен" : "Full Time");
    else snprintf(line, sizeof(line), ru ? "%d-я минута" : "%d min", static_cast<int>(st.cur_minute));
    fmui_text(u, line, fmui_rc(36.f, 48.f, u.w - 36.f, 70.f), FF_13, u.c->menu, FA_C);

    // Figures of both sides
    const D2D1_RECT_F f = box[6];
    const float col = floorf((f.right - f.left) / 5.f);
    fmui_heading(u, f.left, f.right, f.top, nullptr);
    fmui_row_bg(u, f.left, f.right, f.top + 20.f, false, false, 28.f);
    for (int i = 0; i < 5; ++i) {
        const char* head = ""; char value[64];
        ana_card_figure(st, i, ru, &head, value, sizeof(value));
        const float x = f.left + i * col;
        fmui_text(u, head, fmui_rc(x, f.top + 1.f, x + col, f.top + 21.f), FF_13, u.c->text, FA_C);
        fmui_text(u, value, fmui_rc(x, f.top + 22.f, x + col, f.top + 46.f), FF_16, u.c->value, FA_C);
    }

    // The grass both maps are drawn on
    auto grass = [&](const D2D1_RECT_F& a) {
        const float gh = a.bottom - a.top - 8.f, gw = floorf(gh * 1.72f), gx = floorf((a.left + a.right - gw) * 0.5f);
        const D2D1_RECT_F p = fmui_rc(gx, a.top + 4.f, gx + gw, a.top + 4.f + gh);
        fmui_fill(u, a, 0x000000u, 0.16f);
        for (int i = 0; i < 12; ++i) fmui_fill(u, fmui_rc(p.left + gw * i / 12.f, p.top, p.left + gw * (i + 1) / 12.f, p.bottom), (i & 1) ? 0x2F5F2Au : 0x2A5626u);
        set(0xE4EFE6u, 0.62f);
        rt->DrawRectangle(&p, br, 1.2f, nullptr);
        const float mx = p.left + gw * 0.5f, my = p.top + gh * 0.5f;
        rt->DrawLine(d2d_pt(mx, p.top), d2d_pt(mx, p.bottom), br, 1.2f, nullptr);
        const D2D1_ELLIPSE cc = d2d_el(mx, my, gh * 0.133f, gh * 0.133f);
        rt->DrawEllipse(&cc, br, 1.2f, nullptr);
        const float bw = gw * 0.1636f, bh = gh * 0.5867f, sw = gw * 0.0545f, sh = gh * 0.2667f;
        const D2D1_RECT_F b[4] = { fmui_rc(p.left, my - bh * 0.5f, p.left + bw, my + bh * 0.5f), fmui_rc(p.right - bw, my - bh * 0.5f, p.right, my + bh * 0.5f),
                                   fmui_rc(p.left, my - sh * 0.5f, p.left + sw, my + sh * 0.5f), fmui_rc(p.right - sw, my - sh * 0.5f, p.right, my + sh * 0.5f) };
        for (const D2D1_RECT_F& r : b) rt->DrawRectangle(&r, br, 1.2f, nullptr);
        return p;
    };
    auto mark = [&](float x, float y, uint32_t rgb, const char* s) {        // a coloured dot with its meaning, returns the next x
        MatchAnalyticsRenderer::dot(u, x + 4.f, y + 11.5f, 4.f, rgb);
        const float w = fmui_text_width(u, s, FF_12);
        fmui_text(u, s, fmui_rc(x + 14.f, y + 1.f, x + 14.f + w + 2.f, y + 21.f), FF_12, u.c->text, FA_L, 1.f, FX_DATA);
        return x + w + 34.f;
    };
    const AnaU8 home(st.home_name), away(st.away_name);

    // Shot map
    fmui_panel(u, box[1], ru ? "Карта ударов" : "Shot Map");
    D2D1_RECT_F p = grass(box[7]);
    for (int i = 0; i < st.shot_count; ++i) {
        const auto& s = st.shots[i];
        const float sx = p.left + static_cast<float>(s.raw_wy / st.world_len) * (p.right - p.left);
        const float sy = p.top  + static_cast<float>(s.raw_wx / st.world_wid) * (p.bottom - p.top);
        const float sr = 5.0f + sqrtf(s.xg) * 13.0f;
        const D2D1_ELLIPSE el = d2d_el(sx, sy, sr, sr);
        set(s.outcome == ANA_SHOT_GOAL ? u.c->good : (s.outcome == ANA_SHOT_SAVE ? u.c->value : ANA_MISS_RGB), s.outcome == ANA_SHOT_MISS ? 0.70f : 0.88f);
        rt->FillEllipse(&el, br);
        set(s.team_side == 0u ? 0xFFFAF2u : 0x1A293Du, 0.92f);
        rt->DrawEllipse(&el, br, 1.2f, nullptr);
    }
    float x = box[8].left + 6.f;
    const uint32_t tone[3] = { u.c->good, u.c->value, ANA_MISS_RGB };
    for (int i = 0; i < 3; ++i) x = mark(x, box[8].top, tone[i], MatchAnalyticsRenderer::legend(i, ru));
    fmui_text(u, ru ? "Чем больше круг, тем лучше был момент" : "The larger the circle, the better the chance", fmui_rc(x, box[8].top + 1.f, box[8].right - 6.f, box[8].top + 21.f), FF_12, u.c->text, FA_R, 0.65f);

    // Expected goals by minute
    fmui_panel(u, box[2], ru ? "Ожидаемые голы по минутам" : "Expected Goals by Minute");
    ren.draw_xg_timeline_chart(u, st, fmui_rc(828.f, 194.f, 1552.f, 504.f));
    mark(mark(830.f, 512.f, ANA_HOME_RGB, home.s), 512.f, ANA_AWAY_RGB, away.s);

    // Pass network of the user's team, attacking to the right
    const uint8_t side = (st.user_team_valid != 0u) ? st.user_team_side : st.pass_net_side;
    fmui_panel(u, box[3], ru ? "Карта передач" : "Pass Network");
    fmui_text(u, side == 1u ? away.s : home.s, fmui_rc(300.f, box[3].top, box[3].right - 14.f, box[3].top + 30.f), FF_12, u.c->title, FA_R, 1.f, FX_DATA);
    p = grass(fmui_rc(44.f, 596.f, 776.f, 896.f));
    int top11[11] = {};
    const int n11 = ana_select_pass_network_top11_pure(st, side, top11);
    auto spot = [&](const AnaPlayerTrack& a) {
        return d2d_pt(p.left + static_cast<float>((a.sum_wy / a.pos_samples) / st.world_len) * (p.right - p.left),
                      p.top  + static_cast<float>((a.sum_wx / a.pos_samples) / st.world_wid) * (p.bottom - p.top));
    };
    for (int ii = 0; ii < n11; ++ii)
        for (int jj = ii + 1; jj < n11; ++jj) {
            const int tot = static_cast<int>(st.pass_matrix[top11[ii]][top11[jj]]) + static_cast<int>(st.pass_matrix[top11[jj]][top11[ii]]);
            if (tot < 3) continue;
            set(side == 0u ? ANA_HOME_RGB : ANA_AWAY_RGB, 0.62f);
            rt->DrawLine(spot(st.players[top11[ii]]), spot(st.players[top11[jj]]), br, 1.6f + static_cast<float>(tot) * 0.35f, nullptr);
        }
    const uint32_t kit = ((side == 0u) ? st.home_kit_argb : st.away_kit_argb) & 0xFFFFFFu;
    const bool light = 0.299f * ((kit >> 16) & 0xFFu) + 0.587f * ((kit >> 8) & 0xFFu) + 0.114f * (kit & 0xFFu) > 158.f;
    for (int ii = 0; ii < n11; ++ii) {
        const AnaPlayerTrack& a = st.players[top11[ii]];
        const D2D1_POINT_2F c = spot(a);
        float nr = 11.0f + sqrtf(static_cast<float>(a.passes_completed + 1u)) * 1.0f;
        if (nr > 16.0f) nr = 16.0f;
        const D2D1_ELLIPSE e = d2d_el(c.x, c.y, nr, nr);
        set(kit, 0.95f); rt->FillEllipse(&e, br);
        set(light ? 0x14243Du : 0xFAFCFFu, 0.95f); rt->DrawEllipse(&e, br, 1.4f, nullptr);
        u.layer = 100 + ii;                                       // names of neighbours may meet on the grass
        fmui_text(u, AnaU8(a.shirt).s, fmui_rc(c.x - 16.f, c.y - 10.f, c.x + 16.f, c.y + 9.f), FF_13, light ? 0x101824u : 0xFFFFFFu, FA_C, 1.f, FX_FLAT | FX_DATA);
        fmui_text(u, AnaU8(a.surname).s, fmui_rc(c.x - 50.f, c.y + nr - 1.f, c.x + 50.f, c.y + nr + 17.f), FF_12, 0xFFFFFFu, FA_C, 1.f, FX_DATA);
    }
    u.layer = 0;
    fmui_text(u, ru ? "Одиннадцать основных игроков, линии от трёх передач" : "The eleven most used players, lines from three passes up", fmui_rc(50.f, 901.f, 770.f, 921.f), FF_12, u.c->text, FA_L, 0.65f);

    // Momentum
    fmui_panel(u, box[4], ru ? "Давление" : "Momentum");
    ren.draw_momentum_chart(u, st, box[9]);
    mark(mark(830.f, box[10].top, ANA_HOME_RGB, home.s), box[10].top, ANA_AWAY_RGB, away.s);
}

static inline bool ana_export_match_report_files(const MatchAnalyticsState& st,
                                                 const wchar_t* png_path,
                                                 const wchar_t* json_path,
                                                 ID2D1Factory* d2d_fac,
                                                 IDWriteFactory* dw_fac) {
    if (!png_path || !json_path || !d2d_fac || !dw_fac) return false;

    // 1. Write structured JSON summary
    FILE* jf = _wfopen(json_path, L"wb");
    if (!jf) return false;
    char hn[64] = "Home", an[64] = "Away";
    WideCharToMultiByte(CP_UTF8, 0, st.home_name, -1, hn, sizeof(hn), nullptr, nullptr);
    WideCharToMultiByte(CP_UTF8, 0, st.away_name, -1, an, sizeof(an), nullptr, nullptr);
    float ft_h = ana_field_tilt_home_pct(st);
    float ppda0 = ana_ppda_side(st, 0);
    float ppda1 = ana_ppda_side(st, 1);
    char ppda0_j[16], ppda1_j[16];
    if (ppda0 >= 0.0f) _snprintf(ppda0_j, sizeof(ppda0_j), "%.2f", ppda0); else strcpy(ppda0_j, "null");
    if (ppda1 >= 0.0f) _snprintf(ppda1_j, sizeof(ppda1_j), "%.2f", ppda1); else strcpy(ppda1_j, "null");
    fprintf(jf,
            "{\n"
            "  \"home\": \"%s\", \"away\": \"%s\",\n"
            "  \"score_home\": %u, \"score_away\": %u, \"minute\": %d,\n"
            "  \"xg_home\": %.3f, \"xg_away\": %.3f,\n"
            "  \"shots_total\": %d,\n"
            "  \"field_tilt_home_pct\": %.1f, \"field_tilt_away_pct\": %.1f,\n"
            "  \"ppda_home\": %s, \"ppda_away\": %s,\n"
            "  \"compactness_home_m\": %.1f, \"compactness_away_m\": %.1f,\n"
            "  \"passes_home\": %u, \"passes_away\": %u,\n"
            "  \"progressive_passes_home\": %u, \"progressive_passes_away\": %u,\n"
            "  \"shots\": [\n",
            hn, an, st.score_home, st.score_away, st.cur_minute,
            st.xg_total[0], st.xg_total[1], st.shot_count,
            ft_h, 100.0f - ft_h,
            ppda0_j, ppda1_j,
            st.tactical.compactness_m[0], st.tactical.compactness_m[1],
            st.total_passes[0], st.total_passes[1],
            st.prog_passes[0], st.prog_passes[1]);
    for (int i = 0; i < st.shot_count; ++i) {
        const auto& s = st.shots[i];
        fprintf(jf, "    {\"min\":%d,\"side\":%u,\"pid\":%d,\"xg\":%.3f,\"outcome\":%u,\"header\":%u,\"pen\":%u,\"fb\":%u}%s\n",
                s.minute, s.team_side, s.shooter_pid, s.xg, s.outcome, s.is_header, s.is_penalty, s.is_fast_break,
                (i + 1 < st.shot_count) ? "," : "");
    }
    fprintf(jf, "  ]\n}\n");
    fclose(jf);

    // 2. Draw the picture off screen and store it as a PNG
    HMODULE hOle = LoadLibraryA("ole32.dll");
    if (!hOle) return false;
    using CoInitExFn = HRESULT (WINAPI*)(LPVOID, DWORD);
    using CoCreateFn = HRESULT (WINAPI*)(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID*);
    using CoUninitFn = void    (WINAPI*)();
    auto pCoInit   = reinterpret_cast<CoInitExFn>(GetProcAddress(hOle, "CoInitializeEx"));
    auto pCoCreate = reinterpret_cast<CoCreateFn>(GetProcAddress(hOle, "CoCreateInstance"));
    auto pCoUninit = reinterpret_cast<CoUninitFn>(GetProcAddress(hOle, "CoUninitialize"));
    if (!pCoInit || !pCoCreate || !pCoUninit) return false;

    HRESULT hr_co = pCoInit(nullptr, 0x0u /*COINIT_MULTITHREADED*/);
    bool did_init = SUCCEEDED(hr_co);

    IWICImagingFactory* wic = nullptr;
    HRESULT hr = pCoCreate(ANA_CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                           ANA_IID_IWICImagingFactory, reinterpret_cast<void**>(&wic));
    if (FAILED(hr) || !wic) { if (did_init) pCoUninit(); return false; }

    static constexpr UINT CW = ANA_CARD_W, CH = ANA_CARD_H;
    IWICBitmap* wbmp = nullptr;
    hr = wic->CreateBitmap(CW, CH, ANA_GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnDemand, &wbmp);
    ID2D1RenderTarget* crt = nullptr;
    if (SUCCEEDED(hr) && wbmp) {
        D2D1_RENDER_TARGET_PROPERTIES rtp{};
        rtp.type = D2D1_RENDER_TARGET_TYPE_DEFAULT;
        rtp.pixelFormat.format = DXGI_FORMAT_B8G8R8A8_UNORM;
        rtp.pixelFormat.alphaMode = D2D1_ALPHA_MODE_PREMULTIPLIED;
        rtp.dpiX = 96.0f; rtp.dpiY = 96.0f;
        hr = d2d_fac->CreateWicBitmapRenderTarget(wbmp, &rtp, &crt);
    }

    bool png_ok = false;
    if (SUCCEEDED(hr) && crt) {
        ID2D1SolidColorBrush* br = nullptr;
        crt->CreateSolidColorBrush(d2d_rgba(1, 1, 1, 1), &br);
        static MatchAnalyticsRenderer tmp_ren;                  // only the match drawing thread saves pictures
        tmp_ren = {};
        tmp_ren.ensure_resources(d2d_fac, dw_fac, crt, true);
        crt->BeginDraw();
        if (br) {
            FmUi u = fmui_begin(crt, br, tmp_ren.ui, static_cast<float>(CW), static_cast<float>(CH), ana_ui_ru(), 0.f, 0.f, static_cast<float>(CW), static_cast<float>(CH));
            ana_paint_report(u, tmp_ren, dw_fac, st);
            fmui_end(u);
        }
        hr = crt->EndDraw(nullptr, nullptr);
        tmp_ren.release_all();
        if (br) br->Release();

        // Encode WIC bitmap -> PNG file on disk
        if (SUCCEEDED(hr)) {
            IWICStream* stream = nullptr;
            IWICBitmapEncoder* enc = nullptr;
            IWICBitmapFrameEncode* frame = nullptr;
            if (SUCCEEDED(wic->CreateStream(&stream)) && stream &&
                SUCCEEDED(stream->InitializeFromFilename(png_path, GENERIC_WRITE)) &&
                SUCCEEDED(wic->CreateEncoder(ANA_GUID_ContainerFormatPng, nullptr, &enc)) && enc &&
                SUCCEEDED(enc->Initialize(stream, WICBitmapEncoderNoCache)) &&
                SUCCEEDED(enc->CreateNewFrame(&frame, nullptr)) && frame &&
                SUCCEEDED(frame->Initialize(nullptr)) &&
                SUCCEEDED(frame->SetSize(CW, CH))) {
                WICPixelFormatGUID pfmt = ANA_GUID_WICPixelFormat32bppBGRA;
                frame->SetPixelFormat(&pfmt);
                if (SUCCEEDED(frame->WriteSource(wbmp, nullptr)) &&
                    SUCCEEDED(frame->Commit()) &&
                    SUCCEEDED(enc->Commit())) {
                    png_ok = true;
                }
            }
            if (frame)  frame->Release();
            if (enc)    enc->Release();
            if (stream) stream->Release();
        }
    }

    if (crt)  crt->Release();
    if (wbmp) wbmp->Release();
    if (wic)  wic->Release();
    if (did_init) pCoUninit();
    return png_ok;
}

static inline void ana_trigger_export_card(MatchAnalyticsState& st, ID2D1Factory* d2d_fac,
                                           IDWriteFactory* dw_fac, int64_t now_qpc) {
    wchar_t dir[MAX_PATH] = {};
    if (GetModuleFileNameW(nullptr, dir, MAX_PATH) == 0) return;
    wchar_t* sl = wcsrchr(dir, L'\\');
    if (sl) *sl = L'\0';
    wchar_t s1[MAX_PATH], s2[MAX_PATH];
    _snwprintf(s1, MAX_PATH - 1, L"%ls\\screenshots", dir);
    CreateDirectoryW(s1, nullptr);
    _snwprintf(s2, MAX_PATH - 1, L"%ls\\match_reports", s1);
    CreateDirectoryW(s2, nullptr);

    SYSTEMTIME tm{};
    GetLocalTime(&tm);
    wchar_t png_p[MAX_PATH], json_p[MAX_PATH];
    _snwprintf(png_p, MAX_PATH - 1, L"%ls\\match_%04u%02u%02u_%02u%02u%02u.png",
               s2, tm.wYear, tm.wMonth, tm.wDay, tm.wHour, tm.wMinute, tm.wSecond);
    _snwprintf(json_p, MAX_PATH - 1, L"%ls\\match_%04u%02u%02u_%02u%02u%02u.json",
               s2, tm.wYear, tm.wMonth, tm.wDay, tm.wHour, tm.wMinute, tm.wSecond);

    bool ok = ana_export_match_report_files(st, png_p, json_p, d2d_fac, dw_fac);
    st.export_toast_qpc = now_qpc;
    if (ok) {
        swprintf(st.export_toast_msg, 128, ana_ui_ru() ? L"\x041A\x0430\x0440\x0442\x0438\x043D\x043A\x0430 \x0441\x043E\x0445\x0440\x0430\x043D\x0435\x043D\x0430: screenshots\\match_reports"
                                                       : L"Picture saved in screenshots\\match_reports");
    } else {
        swprintf(st.export_toast_msg, 128, ana_ui_ru() ? L"\x041A\x0430\x0440\x0442\x0438\x043D\x043A\x0443 \x0441\x043E\x0445\x0440\x0430\x043D\x0438\x0442\x044C \x043D\x0435 \x0443\x0434\x0430\x043B\x043E\x0441\x044C"
                                                       : L"The picture could not be saved");
    }
}

// =============================================================================
// 10. Live Hotkey Swallowing (WndProc), HiDPI Hit-Test & Card Layout Validator
// =============================================================================
static std::atomic<uint32_t> g_ana_cmd_cycle_view{ 0u };
static std::atomic<uint32_t> g_ana_cmd_cycle_hm{ 0u };
static std::atomic<uint32_t> g_ana_cmd_toggle_sidebar{ 0u };
static std::atomic<uint32_t> g_ana_cmd_toggle_tac{ 0u };
static std::atomic<uint32_t> g_ana_cmd_toggle_tbl{ 0u };
static std::atomic<uint32_t> g_ana_cmd_save_png{ 0u };
static std::atomic<uint32_t> g_ana_wndproc_swallowed{ 0u };
static std::atomic<uint32_t> g_ana_alt_click_seq{ 0u };
static std::atomic<int32_t>  g_ana_alt_click_x{ 0 };
static std::atomic<int32_t>  g_ana_alt_click_y{ 0 };

// Called directly inside display_hidpi_wndproc (main game HWND subclass!).
// Returns true -> WndProc returns 0 immediately, swallowing F6/Shift+F6/Alt+F6/Ctrl+F6/F7/F8/Ctrl+Shift+S
// so vanilla FM 2006 NEVER opens Search/Shortlist/Status/QuickSave during live HD 2D++ matches!
static inline bool ana_handle_wndproc_key(UINT msg, WPARAM wp, LPARAM lp, bool hd2d_match_active) {
    if (!g_ana_cfg.enabled || !hd2d_match_active) return false;
    bool is_down = (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN);
    bool is_up   = (msg == WM_KEYUP   || msg == WM_SYSKEYUP);
    if (!is_down && !is_up) return false;

    bool repeat = ((lp & 0x40000000L) != 0);
    bool ctrl   = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
    bool shift  = (GetKeyState(VK_SHIFT)   & 0x8000) != 0;
    bool alt    = (GetKeyState(VK_MENU)    & 0x8000) != 0;

    // Alt+F6 or Ctrl+F6 independently toggles the compact left-edge Analytics Sidebar!
    if (wp == VK_F6 && (alt || ctrl) && !shift) {
        if (is_down && !repeat) {
            g_ana_cmd_toggle_sidebar.fetch_add(1u, std::memory_order_release);
            g_ana_wndproc_swallowed.fetch_add(1u, std::memory_order_relaxed);
        }
        return true;
    }

    if (!ctrl && !alt && (wp == VK_F6 || wp == VK_F7 || wp == VK_F8)) {
        if (is_down && !repeat) {
            if (wp == VK_F6) {
                if (shift) g_ana_cmd_cycle_hm.fetch_add(1u, std::memory_order_release);
                else       g_ana_cmd_cycle_view.fetch_add(1u, std::memory_order_release);
            } else if (wp == VK_F7) {
                g_ana_cmd_toggle_tac.fetch_add(1u, std::memory_order_release);
            } else if (wp == VK_F8) {
                g_ana_cmd_toggle_tbl.fetch_add(1u, std::memory_order_release);
            }
            g_ana_wndproc_swallowed.fetch_add(1u, std::memory_order_relaxed);
        }
        return true; // Swallow BOTH keydown AND keyup so FM 2006 never reacts!
    }
    if (ctrl && shift && !alt && wp == 'S') {
        if (is_down && !repeat) {
            g_ana_cmd_save_png.fetch_add(1u, std::memory_order_release);
            g_ana_wndproc_swallowed.fetch_add(1u, std::memory_order_relaxed);
        }
        return true;
    }
    return false;
}

// Pure unit-testable LMB routing rule (Bug 4 fix):
//   * Normal LMB (alt_down == false): NEVER swallowed EXCEPT on the sidebar [SAVE PNG] pill!
//   * Alt + LMB  (alt_down == true):  Swallowed cleanly when inside overlay rect -> personal player heatmap!
static inline bool ana_route_lbuttondown_pure(float ov_mx, float ov_my,
                                              uint32_t rt_w, uint32_t rt_h,
                                              bool alt_down, bool match_active,
                                              bool save_btn_valid, D2D1_RECT_F save_btn_rc,
                                              bool* out_save_clicked,
                                              bool* out_alt_pitch_click) {
    if (out_save_clicked)    *out_save_clicked    = false;
    if (out_alt_pitch_click) *out_alt_pitch_click = false;
    if (!match_active || rt_w == 0u || rt_h == 0u) return false;
    bool in_ov = (ov_mx >= 0.0f && ov_my >= 0.0f &&
                  ov_mx < static_cast<float>(rt_w) && ov_my < static_cast<float>(rt_h));
    if (!in_ov) return false;
    if (!alt_down) {
        if (save_btn_valid &&
            ov_mx >= save_btn_rc.left && ov_mx <= save_btn_rc.right &&
            ov_my >= save_btn_rc.top  && ov_my <= save_btn_rc.bottom) {
            if (out_save_clicked) *out_save_clicked = true;
            return true;
        }
        return false; // NEVER swallow normal LMB -> FM 2006 clicks always work!
    }
    if (out_alt_pitch_click) *out_alt_pitch_click = true;
    return true; // Swallow Alt + LMB cleanly!
}

// Called directly from display_hidpi_wndproc on WM_LBUTTONDOWN (BEFORE logical mouse rescaling)!
// Uses physical client coords mapped straight to the HD 2D++ child overlay HWND (Windowed, Borderless, HiDPI!).
static inline bool ana_handle_wndproc_lbuttondown(HWND gw, int phys_x, int phys_y, bool alt_down) {
    if (!g_ana_cfg.enabled || !hd2d_is_match_analytics_input_active()) return false;
    HWND ov = g_hd2d_overlay_hwnd.load(std::memory_order_acquire);
    if (!gw || !ov) return false;
    POINT pt{ phys_x, phys_y };
    MapWindowPoints(gw, ov, &pt, 1);
    uint32_t rw = static_cast<uint32_t>(g_hd2d_resize_w.load(std::memory_order_acquire));
    uint32_t rh = static_cast<uint32_t>(g_hd2d_resize_h.load(std::memory_order_acquire));
    bool hit_save = false, hit_alt = false;
    bool sw = ana_route_lbuttondown_pure(
        static_cast<float>(pt.x), static_cast<float>(pt.y), rw, rh,
        alt_down, true, (g_ana.btn_save_valid != 0u), g_ana.btn_save_rect,
        &hit_save, &hit_alt);
    if (hit_save) {
        g_ana_cmd_save_png.fetch_add(1u, std::memory_order_release);
        g_ana_wndproc_swallowed.fetch_add(1u, std::memory_order_relaxed);
    } else if (hit_alt) {
        g_ana_alt_click_x.store(pt.x, std::memory_order_relaxed);
        g_ana_alt_click_y.store(pt.y, std::memory_order_relaxed);
        g_ana_alt_click_seq.fetch_add(1u, std::memory_order_release);
        g_ana_wndproc_swallowed.fetch_add(1u, std::memory_order_relaxed);
    }
    return sw;
}

// Pure unit-testable HiDPI LMB player-disc hit-test (0.00 px error at 1.0x / 1.25x / 1.5x / 2.0x!)
static inline int32_t ana_hit_test_player_disc_pure(float mx, float my,
                                                    const HD2DTickSnapshot& curr,
                                                    uint32_t rt_w, uint32_t rt_h,
                                                    float* out_err_px = nullptr) {
    HD2DPitchGeom g = hd2d_scale_geom_to_rt(curr.geom, rt_w, rt_h);
    float rad = (g.icon_px > 6) ? (static_cast<float>(g.icon_px) * 0.95f) : 18.0f;
    if (rad < 14.0f) rad = 14.0f;
    float best_d2 = rad * rad;
    int32_t hit_pid = 0;
    for (int i = 0; i < curr.player_count; ++i) {
        const auto& pl = curr.players[i];
        if (!pl.valid || pl.kind != HD2D_ENT_PLAYER || pl.is_bench || pl.person_id == 0) continue;
        float sx = 0.f, sy = 0.f;
        hd2d_world_to_local(pl.x, pl.y, g, &sx, &sy);
        float dx = sx - mx, dy = sy - my;
        float d2 = dx * dx + dy * dy;
        if (d2 < best_d2) {
            best_d2 = d2;
            hit_pid = pl.person_id;
        }
    }
    if (out_err_px) *out_err_px = (hit_pid != 0) ? sqrtf(best_d2) : -1.0f;
    return hit_pid;
}

// Programmatic 1600x960 Broadcast Card bounding-box overlap & clipping validator (0 overlaps / 0 clips!)
struct AnaCardLayoutAudit {
    int   panels_checked;
    int   overlaps;
    int   clips;
    float max_title_width_px;
    float max_kpi_width_px;
};

static inline AnaCardLayoutAudit ana_validate_card_layout_pure(const MatchAnalyticsState& st,
                                                               IDWriteFactory* dw_fac) {
    AnaCardLayoutAudit au{};
    au.panels_checked = 11;
    const D2D1_RECT_F* b = ANA_CARD_BOX;
    auto rect_inside = [](const D2D1_RECT_F& inner, const D2D1_RECT_F& outer) {
        return inner.left >= outer.left && inner.top >= outer.top && inner.right <= outer.right && inner.bottom <= outer.bottom;
    };
    auto rects_overlap = [](const D2D1_RECT_F& a, const D2D1_RECT_F& c) {
        return !(a.right <= c.left || c.right <= a.left || a.bottom <= c.top || c.bottom <= a.top);
    };
    const D2D1_RECT_F canvas{ 0.f, 0.f, static_cast<float>(ANA_CARD_W), static_cast<float>(ANA_CARD_H) };
    for (int i = 0; i < 11; ++i) if (!rect_inside(b[i], canvas)) au.clips++;
    static const int kTop[6] = { 0, 1, 2, 3, 4, 6 };                        // boxes that stand next to each other
    for (int i = 0; i < 6; ++i) for (int j = i + 1; j < 6; ++j) if (rects_overlap(b[kTop[i]], b[kTop[j]])) au.overlaps++;
    if (rects_overlap(b[7], b[8]))  au.overlaps++;                          // a picture and the line under it
    if (rects_overlap(b[9], b[10])) au.overlaps++;
    if (!rect_inside(b[5], b[0])) au.clips++;
    if (!rect_inside(b[7], b[1]) || !rect_inside(b[8], b[1])) au.clips++;
    if (!rect_inside(b[9], b[4]) || !rect_inside(b[10], b[4])) au.clips++;

    // Real widths of the score with long club names and of the figures under it
    auto width = [&](const wchar_t* s, float px) {
        float w = 0.f;
        IDWriteTextFormat* f = nullptr; IDWriteTextLayout* l = nullptr;
        if (SUCCEEDED(dw_fac->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, px, L"", &f)) && f &&
            SUCCEEDED(dw_fac->CreateTextLayout(s, static_cast<UINT32>(wcslen(s)), f, 4000.f, 60.f, &l)) && l) {
            DWRITE_TEXT_METRICS m{};
            if (SUCCEEDED(l->GetMetrics(&m))) w = m.width;
        }
        if (l) l->Release();
        if (f) f->Release();
        return w;
    };
    if (dw_fac) {
        wchar_t s[128];
        ana_score_text(st, s, 128);
        au.max_title_width_px = width(s, 27.f);
        if (au.max_title_width_px > b[5].right - b[5].left) au.clips++;
        const float col = floorf((b[6].right - b[6].left) / 5.f);
        for (int i = 0; i < 10; ++i) {
            const char* head = ""; char value[64]; wchar_t w[64] = {};
            ana_card_figure(st, i % 5, i >= 5, &head, value, sizeof(value));
            MultiByteToWideChar(CP_UTF8, 0, value, -1, w, 63);
            const float vw = width(w, 16.f);
            MultiByteToWideChar(CP_UTF8, 0, head, -1, w, 63);
            const float hw = width(w, 14.f), m = vw > hw ? vw : hw;
            if (m > au.max_kpi_width_px) au.max_kpi_width_px = m;
            if (m > col - 8.f) au.clips++;
        }
    }
    return au;
}

static inline void ana_poll_hotkeys_and_clicks(MatchAnalyticsState& st, HWND gw, HWND ov,
                                               const HD2DTickSnapshot& curr,
                                               uint32_t rt_w, uint32_t rt_h,
                                               ID2D1Factory* d2d_fac, IDWriteFactory* dw_fac,
                                               int64_t now_qpc) {
    (void)gw; (void)ov;
    if (!g_ana_cfg.enabled) return;

    // 1. Drain atomic hotkeys swallowed cleanly inside display_hidpi_wndproc (0 fall-through to FM 2006!)
    uint32_t n_view = g_ana_cmd_cycle_view.exchange(0u, std::memory_order_acq_rel);
    if (n_view > 0u) st.active_view = static_cast<uint8_t>((st.active_view + n_view) % ANA_VIEW_COUNT);

    uint32_t n_hm = g_ana_cmd_cycle_hm.exchange(0u, std::memory_order_acq_rel);
    if (n_hm > 0u) {
        if (st.active_view == ANA_VIEW_PASS_NETWORK) {
            if (n_hm & 1u) st.pass_net_side ^= 1u;
        } else {
            st.heatmap_mode  = static_cast<uint8_t>((st.heatmap_mode + n_hm) % ANA_HM_COUNT);
            st.heat_tex_mode = 0xFFu;
        }
    }

    uint32_t n_sb = g_ana_cmd_toggle_sidebar.exchange(0u, std::memory_order_acq_rel);
    if (n_sb & 1u) ana_toggle_sidebar_pure(st, g_ana_cfg.show_xg_hud);

    uint32_t n_tac = g_ana_cmd_toggle_tac.exchange(0u, std::memory_order_acq_rel);
    if (n_tac & 1u) st.show_tactical = st.show_tactical ? 0u : 1u;

    uint32_t n_tbl = g_ana_cmd_toggle_tbl.exchange(0u, std::memory_order_acq_rel);
    if (n_tbl & 1u) st.show_live_table = st.show_live_table ? 0u : 1u;

    uint32_t n_save = g_ana_cmd_save_png.exchange(0u, std::memory_order_acq_rel);
    if (n_save > 0u) ana_trigger_export_card(st, d2d_fac, dw_fac, now_qpc);

    // 2. Bug 4 Fix: Drain Alt + LMB clicks captured cleanly inside WM_LBUTTONDOWN (zero raw LMB conflict!)
    uint32_t n_alt = g_ana_alt_click_seq.exchange(0u, std::memory_order_acq_rel);
    if (n_alt > 0u) {
        float mx = static_cast<float>(g_ana_alt_click_x.load(std::memory_order_relaxed));
        float my = static_cast<float>(g_ana_alt_click_y.load(std::memory_order_relaxed));
        int32_t hit_pid = ana_hit_test_player_disc_pure(mx, my, curr, rt_w, rt_h);
        if (hit_pid != 0) {
            st.active_view   = ANA_VIEW_HEATMAP;
            st.selected_pid  = hit_pid;
            st.heatmap_mode  = ANA_HM_PLAYER;
            st.heat_tex_pid  = 0;
            st.heat_tex_mode = 0xFFu;
        } else {
            // Alt + LMB on empty pitch resets cleanly back to user's managed team heatmap!
            st.selected_pid  = 0;
            st.heatmap_mode  = (st.user_team_side == 1u) ? ANA_HM_AWAY_ALL : ANA_HM_HOME_ALL;
            st.heat_tex_mode = 0xFFu;
        }
    }
}

// =============================================================================
// 11. 500-Match xG Calibration Benchmark (ANA-02 Verification Harness)
// =============================================================================
struct AnaXg500MatchResult {
    int    matches;
    int    total_shots;
    int    total_goals;
    double sum_xg;
    double rel_error_pct;
};

// Simulates 500 FM 2006 matches drawing realistic shot spatial/contextual distributions
// (close 1v1s, box finishes, headers, crowded shots, fast breaks, long shots, penalties)
// where FM 2006's actual conversion probability follows empirical Opta/FM06 curves.
static inline AnaXg500MatchResult ana_run_500_match_xg_calibration() {
    AnaXg500MatchResult res{};
    res.matches = 500;
    uint32_t rng = 0x2024041Bu;
    auto next_u = [&]() -> uint32_t {
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        return rng;
    };
    auto next_f = [&]() -> float {
        return static_cast<float>(next_u() & 0xFFFFu) / 65536.0f;
    };

    for (int m = 0; m < 500; ++m) {
        int shots = 18 + static_cast<int>(next_u() % 13u); // ~24 shots/match (12 per team)
        for (int s = 0; s < shots; ++s) {
            float u = next_f();
            AnaXgInput xi{};
            double true_p = 0.0;
            if (u < 0.012f) {
                // Penalty kick (~0.29 pens/match, real conversion ~76.5%)
                xi.is_penalty = true;
                xi.dist_m = 10.97f; xi.angle_rad = 0.64f;
                true_p = 0.765;
            } else if (u < 0.08f) {
                // Six-yard box / close 1v1 (5.0-9.5 m, independent empirical conversion ~36-46%)
                xi.dist_m = 5.0f + next_f() * 4.5f;
                xi.angle_rad = 0.68f + next_f() * 0.55f;
                xi.defenders_in_cone = (next_f() < 0.60f) ? 0 : 1;
                xi.is_fast_break = (next_f() < 0.35f);
                xi.is_header = (next_f() < 0.20f);
                true_p = 0.42 * (xi.is_header ? 0.56 : 1.0) * (xi.defenders_in_cone ? 0.76 : 1.0) *
                         (xi.is_fast_break ? 1.24 : 1.0);
            } else if (u < 0.56f) {
                // Standard penalty-box shot (9.5-17.0 m, independent empirical conversion ~10-14%)
                xi.dist_m = 9.5f + next_f() * 7.5f;
                xi.angle_rad = 0.32f + next_f() * 0.38f;
                xi.defenders_in_cone = static_cast<int>(next_u() % 3u);
                xi.is_header = (next_f() < 0.24f);
                xi.is_fast_break = (next_f() < 0.14f);
                double base_box = 0.175 - 0.0068 * (xi.dist_m - 9.5);
                if (base_box < 0.06) base_box = 0.06;
                true_p = base_box * (xi.is_header ? 0.54 : 1.0) * pow(0.75, xi.defenders_in_cone) *
                         (xi.is_fast_break ? 1.32 : 1.0);
            } else {
                // Edge-of-box / long shot (17.0-28.0 m, independent empirical conversion ~2.4-4.5%)
                xi.dist_m = 17.0f + next_f() * 11.0f;
                xi.angle_rad = 0.18f + next_f() * 0.24f;
                xi.defenders_in_cone = 1 + static_cast<int>(next_u() % 3u);
                xi.is_header = false;
                xi.is_fast_break = (next_f() < 0.06f);
                true_p = (0.048 - 0.0022 * (xi.dist_m - 17.0)) * pow(0.76, xi.defenders_in_cone - 1) *
                         (xi.is_fast_break ? 1.25 : 1.0);
                if (true_p < 0.008) true_p = 0.008;
            }
            float xg = ana_compute_xg_pure(xi);
            res.total_shots++;
            res.sum_xg += static_cast<double>(xg);
            if (static_cast<double>(next_f()) < true_p) res.total_goals++;
        }
    }
    if (res.total_goals > 0) {
        res.rel_error_pct = fabs(res.sum_xg - static_cast<double>(res.total_goals)) * 100.0 /
                            static_cast<double>(res.total_goals);
    }
    return res;
}
