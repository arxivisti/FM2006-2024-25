// =============================================================================
// pixel25d_mode.h - Pixel 2.5D as one more way to watch the match (F10).
//
// Included by match3d_telemetry_mod.h, see telemetry_edits.py. HD 2D++ (F9) is
// not involved: not a byte of its files changes, and it is not told to step
// aside either. The viewer is a program of its own that puts its picture over the
// pitch; underneath, HD 2D++ keeps running as in every match. So do the parts of
// the mod that live on its reading of the match: the five substitutions in three
// windows, the statistics, VAR and the sounds. F10 again takes the picture away.
//
// [Match3D] in fm2006_speedup.ini, all optional:
//   pixel25d=0                 F10 starts the old 3D viewers again
//   pixel25d_exe=PATH          relative to the folder of this DLL
// Kill switches of the whole module, as before: enabled=0, FM2006_NO_3D_VIEWER=1.
// CC0-1.0.
// =============================================================================
#pragma once

static bool    g_px25_enabled  = true;
static wchar_t g_px25_exe[128] = L"pixel25d\\fm2006_pixel25d_viewer.exe";
static bool    g_px25_starting = false;
static std::atomic<bool> g_px25_3d_covers{ false }; // a 3D viewer was started from here: only those ask HD 2D++ to pause
static std::atomic<bool> g_px25_closed{ false };    // our viewer has ended; the game's own thread switches the mode off

static bool        match3d_join_rel_path(const wchar_t* dir, const wchar_t* rel, wchar_t out_path[MAX_PATH]);
static inline bool match3d_file_exists_w(const wchar_t* p);
static bool        match3d_spawn_viewer_binary(const wchar_t* exe_path, const wchar_t* exe_dir, bool is_godot);
static void        match3d_set_enabled(bool enable, const char* reason);

static void pixel25d_load_ini(const char* ini_path) {
    g_px25_enabled = GetPrivateProfileIntA("Match3D", "pixel25d", 1, ini_path) != 0u;
    char exe[128] = {};
    const DWORD n = GetPrivateProfileStringA("Match3D", "pixel25d_exe", "", exe, sizeof(exe), ini_path);
    if (n > 0 && n < 120) {
        MultiByteToWideChar(CP_UTF8, 0, exe, -1, g_px25_exe, 128);
        g_px25_exe[127] = L'\0';
    }
}

// True when the viewer was started. If it is not installed the 3D viewers get their turn, as before.
static bool pixel25d_launch(const wchar_t* dll_dir) {
    wchar_t exe[MAX_PATH] = {};
    if (!g_px25_enabled || !match3d_join_rel_path(dll_dir, g_px25_exe, exe) || !match3d_file_exists_w(exe)) return false;
    g_px25_closed.store(false, std::memory_order_release);
    g_px25_starting = true;
    const bool ok   = match3d_spawn_viewer_binary(exe, dll_dir, false);
    g_px25_starting = false;
    if (!ok) return false;
    g_match3d_child_start_ms.store(0u, std::memory_order_release); // it is up in half a second: F10 may switch it off at once
    log_newgame_diag("PIXEL25D: viewer started; HD 2D++ keeps running underneath");
    return true;
}

// On the game's own thread only, so nobody can be halfway through a frame.
static void pixel25d_notice_closed_viewer() {
    if (g_px25_closed.exchange(false, std::memory_order_acq_rel)) match3d_set_enabled(false, "pixel25d_closed");
}

// The mod has windows of its own that open over the pitch: the instant result, the
// director's office, the Ecosystem screens. While one of them is open the picture
// steps aside. These functions are defined further down in the same program.
static inline bool ir_is_modal_open();
static bool        ir_is_simulating();
static inline bool dof_is_hub_open();
static inline bool eco_is_hub_open();
static bool        pixel25d_skip_button(D2D1_RECT_F* out);

static inline bool pixel25d_wanted() {
    return g_px25_3d_covers.load(std::memory_order_acquire) || !(ir_is_modal_open() || ir_is_simulating() || dof_is_hub_open() || eco_is_hub_open());
}
static void pixel25d_step_aside_or_return() { // sixty times a second, also while the match is paused
    if (g_px25_3d_covers.load() || !g_match3d_enabled_f10.load() || !g_match3d_shm_view) return;
    const uint32_t want = pixel25d_wanted() ? 1u : 0u;
    if (fm3d_atomic_load_u32(&g_match3d_shm_view->viewer_enabled) == want) return;
    __atomic_store_n(&g_match3d_shm_view->viewer_enabled, want, __ATOMIC_SEQ_CST);
    if (!g_match3d_enabled_f10.load()) __atomic_store_n(&g_match3d_shm_view->viewer_enabled, 0u, __ATOMIC_SEQ_CST); // switched off in this very moment
}

static int  run_guarded_call(void (__cdecl* fn)(void*), void* arg);
static void match3d_on_pwp_render(const void* pwp, const void* mc);
static void pixel25d_first_frame() { // a paused match repaints nothing by itself
    const void* pwp = g_hd2d_match_pwp.load(std::memory_order_acquire);
    if (pwp && g_hd2d_pitch_visible.load(std::memory_order_acquire)) match3d_on_pwp_render(pwp, g_hd2d_active_mc.load(std::memory_order_acquire));
}

// The contract has room for nine plain ASCII letters. A question mark in the middle
// of a name is worse than a missing accent, so letters lose their accents instead.
static inline char pixel25d_plain_letter(wchar_t ch) {
    static const char latin1[65] = "AAAAAAACEEEEIIIIDNOOOOO?OUUUUYTsaaaaaaaceeeeiiiidnooooo?ouuuuyty"; // U+00C0..U+00FF
    static const char latina[129] =                                                                    // U+0100..U+017F
        "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIiIiJjKkkLlLlLlLlLlNnNnNnnNnOoOoOoOo"
        "RrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";
    if (ch >= 0x00C0 && ch <= 0x00FF) return latin1[ch - 0x00C0];
    if (ch >= 0x0100 && ch <= 0x017F) return latina[ch - 0x0100];
    if (ch == 0x0218 || ch == 0x0219) return ch == 0x0218 ? 'S' : 's'; // Romanian S and T with a comma
    if (ch == 0x021A || ch == 0x021B) return ch == 0x021A ? 'T' : 't';
    if (ch == 0x2019) return '\'';
    return '?';
}

// =============================================================================
// The second channel: what HD 2D++ knows, copied for the viewer.
//
// Runs on HD 2D++'s own drawing thread, once a turn of its loop, because that is
// the thread the statistics belong to. Everything is only read. Where HD 2D++
// makes a choice (the ground, the eleven of the pass network, the rows of the
// table) its own functions are called, so both views always agree.
// =============================================================================
#include "pixel25d_extra.h"

// Tab folds the viewer's statistics away. The key is taken from the game only while the
// picture is there; the viewer reads how often it was pressed from the second section.
static std::atomic<uint32_t> g_px25_tabs{ 0u };
static bool pixel25d_takes_tab() { return !g_px25_3d_covers.load(std::memory_order_acquire) && pixel25d_wanted(); }
static void pixel25d_tab() { g_px25_tabs.fetch_add(1u, std::memory_order_acq_rel); }

static HANDLE     g_px25_section = nullptr;
static Px25Extra* g_px25_view    = nullptr;
static Px25Extra  g_px25_next    = {};
static uint64_t   g_px25_last_us = 0u;
static std::atomic<bool> g_px25_busy{ false };

static inline void pixel25d_text(uint16_t* out, int cap, const wchar_t* text) {
    int i = 0;
    for (; i < cap - 1 && text && text[i]; ++i) out[i] = static_cast<uint16_t>(text[i]);
    for (; i < cap; ++i) out[i] = 0u;
}
static inline float pixel25d_along(const HD2DPitchGeom& g, double wy) { // FM's y runs along the pitch: our x
    double len = g.world_len * 0.1;
    len = len < 90.0 ? 90.0 : (len > 120.0 ? 120.0 : len); // the limits of the telemetry module
    return static_cast<float>((wy / g.world_len - 0.5) * len);
}
static inline float pixel25d_across(const HD2DPitchGeom& g, double wx) {
    double wid = g.world_wid * 0.1;
    wid = wid < 45.0 ? 45.0 : (wid > 90.0 ? 90.0 : wid);
    return static_cast<float>((wx / g.world_wid - 0.5) * wid);
}

// Nationalities, noted by the telemetry on the game's thread while it has the match
// objects in its hands, and looked up by the other thread.
struct Px25Origin { std::atomic<uint32_t> uid, first, second; };
static Px25Origin g_px25_origin[64];
static void pixel25d_remember(int k, const uint8_t* match_player) {
    const uintptr_t vt = *reinterpret_cast<const uintptr_t*>(match_player);
    if (k < 0 || k >= 64 || (vt != VA_M3D_MATCH_PLAYER_VTBL && vt != VA_M3D_GAME_MATCH_PLAYER_VTBL)) return;
    const int32_t a = *reinterpret_cast<const int32_t*>(match_player + 0x390), b = *reinterpret_cast<const int32_t*>(match_player + 0x394);
    g_px25_origin[k].first.store(a > 0 ? static_cast<uint32_t>(a) : 0u, std::memory_order_relaxed);
    g_px25_origin[k].second.store(b > 0 ? static_cast<uint32_t>(b) : 0u, std::memory_order_relaxed);
    g_px25_origin[k].uid.store(*reinterpret_cast<const uint32_t*>(match_player + 0x0C), std::memory_order_release);
}

// The pattern of the strip a side has chosen for today, 0..33, lies in its MATCH_TEAM
// next to the colours (+0x5B4 which strip, +0x5B5 its pattern: set at 0x00637DF0 and
// after the check for a clash of colours at 0x0062AB90). FM's own pitch leaves it out.
static std::atomic<uint16_t> g_px25_strip[2] = {};
static void pixel25d_remember_strips(const uint8_t* match) {
    for (int side = 0; side < 2; ++side) {
        const uint8_t* team = *reinterpret_cast<const uint8_t* const*>(match + 0xA0 + side * 4);
        g_px25_strip[side].store(hd2d_ptr_plausible(team) ? static_cast<uint16_t>(team[0x5B5] | (team[0x5B4] << 8)) : uint16_t{ 0xFFFFu }, std::memory_order_relaxed);
    }
}
static void pixel25d_kits(Px25Extra& e, const HD2DTickSnapshot& s) {
    for (int side = 0; side < 2; ++side) {
        const HD2DKitColors& k = s.kits[side * 2];
        const uint16_t       strip = g_px25_strip[side].load(std::memory_order_relaxed);
        e.kits[side] = { fm3d_argb_to_rgba(k.primary_argb), fm3d_argb_to_rgba(k.text_argb), fm3d_argb_to_rgba(k.secondary_argb), static_cast<uint8_t>(strip & 0xFFu), static_cast<uint8_t>(strip >> 8), {} };
    }
}

static void pixel25d_people(Px25Extra& e, const HD2DTickSnapshot& s) {
    for (int i = 0; i < s.player_count; ++i) {
        const HD2DPlayerSnap& p = s.players[i];
        if (!p.valid) continue;
        if (p.kind == HD2D_ENT_PLAYER && !p.is_bench) {
            if (e.names_count >= static_cast<uint32_t>(PX25_PLAYERS)) continue;
            Px25Name& n = e.names[e.names_count++];
            n.uid = static_cast<uint32_t>(p.person_id);
            pixel25d_text(n.name, 26, p.surname);
            continue;
        }
        if (e.people_count >= static_cast<uint32_t>(PX25_PEOPLE)) continue;
        Px25Person& o = e.people[e.people_count++];
        o.x      = pixel25d_along(s.geom, p.y);
        o.y      = pixel25d_across(s.geom, p.x);
        o.facing = (p.angle_deg - 90.0f) * (3.14159265f / 180.0f);
        o.kind   = p.kind == HD2D_ENT_PLAYER ? PX25_SUBSTITUTE : (p.kind == HD2D_ENT_MEDICAL ? PX25_MEDIC : (p.kind == HD2D_ENT_LINESMAN ? PX25_LINESMAN : PX25_REFEREE));
        o.side   = (p.team_idx == 2 || p.team_idx == 3) ? 1u : 0u;
        o.uid    = p.kind == HD2D_ENT_PLAYER ? static_cast<uint32_t>(p.person_id) : 0xE0000000u + static_cast<uint32_t>(i);
        o.shirt  = fm3d_argb_to_rgba(p.primary_argb);
        o.trim   = fm3d_argb_to_rgba(p.secondary_argb);
        o.ink    = fm3d_argb_to_rgba(p.text_argb);
        o.number = match3d_parse_shirt_num(p.shirt);
        o.waiting = p.is_bench;
        if (p.kind == HD2D_ENT_PLAYER)
            for (const Px25Origin& n : g_px25_origin)
                if (n.uid.load(std::memory_order_acquire) == o.uid) { o.nation = n.first.load(std::memory_order_relaxed); o.nation2 = n.second.load(std::memory_order_relaxed); break; }
        pixel25d_text(o.name, 14, p.surname);
    }
}

// Follows HD2DRenderer::ensure_static_bg_bitmap step by step.
static void pixel25d_ground(Px25Ground& o, const HD2DTickSnapshot& s) {
    const HD2DPitchGeom& g = s.geom;
    const bool     known = g.crowd_valid != 0u;
    const uint8_t  wx    = g_hd2d_cfg.turf_tint ? g.wx_mode : static_cast<uint8_t>(HD2D_WX_DRY);
    uint32_t hp = s.kits[0].primary_argb & 0x00FFFFFFu, hs = s.kits[0].secondary_argb & 0x00FFFFFFu;
    uint32_t ap = s.kits[2].primary_argb & 0x00FFFFFFu, as = s.kits[2].secondary_argb & 0x00FFFFFFu;
    if (ap == 0u && as == 0u) { ap = 0x1E2A44u; as = 0xE6BE3Au; }
    const uint32_t seed = g.stadium_uid != 0u ? g.stadium_uid : hd2d_hash32(static_cast<uint32_t>(g.stadium_cap) ^ (hp * 17u) ^ 0x51F2A8C3u);
    uint8_t fill = 8u;
    if (known && g.stadium_cap >= 200) {
        int pct = g.attendance > 0 ? static_cast<int>(static_cast<double>(g.attendance) * 100.0 / static_cast<double>(g.stadium_cap)) : 0;
        pct  = pct < 0 ? 0 : (pct > 100 ? 100 : pct);
        fill = static_cast<uint8_t>((pct + 5) / 10);
        if (fill > 10u) fill = 10u;
    }
    const uint8_t tier   = hd2d_pick_stadium_tier4(known, g.stadium_cap, g.home_club_rep);
    const uint8_t rep    = hd2d_pick_rep_tier(g.home_club_rep);
    const uint8_t region = hd2d_classify_region(g.nation_uid, g.continent_uid, g.geo_valid != 0u, g.city_lat, g.city_lon, g.city_alt);
    uint8_t variant = 0u, arch = 0u;
    if (g.nation_uid != 0 || g.continent_uid != 0 || g.geo_valid != 0u) {
        variant = hd2d_pick_stadium_variant(known, g.stadium_cap, g.home_club_rep, seed, region);
        arch    = hd2d_get_stadium_variant_spec(variant).base_arch;
    } else {
        arch = hd2d_pick_stadium_archetype(known, g.stadium_cap, g.home_club_rep, seed);
        for (uint8_t v = 0u; v < static_cast<uint8_t>(HD2D_NUM_STADIUM_VARIANTS); ++v)
            if (hd2d_get_stadium_variant_spec(v).base_arch == arch) { variant = v; break; }
    }
    const HD2DStadiumVariantSpec vs = hd2d_get_stadium_variant_spec(variant);
    HD2DArchetypeSpec spec = hd2d_effective_archetype_from_variant(vs, rep);
    const HD2DIconicStadiumSpec ic = g_hd2d_cfg.real_stadiums ? hd2d_lookup_iconic_stadium(g.stadium_uid) : hd2d_lookup_iconic_stadium(0u);
    if (ic.iconic_id != HD2D_ICONIC_NONE) {
        arch = ic.arch_override;
        if (ic.track_mode == 2u) spec.apron_style = 5u;
        else if (ic.track_mode == 1u) spec.apron_style = 4u;
        else if (spec.apron_style == 4u || spec.apron_style == 5u) spec.apron_style = 3u;
        const HD2DArchetypeSpec base = hd2d_get_archetype_spec(arch); // the famous ground's own bowl
        spec.shape = base.shape; spec.stands_mask = base.stands_mask; spec.roof_shadow = base.roof_shadow; spec.tier4 = base.tier4; spec.corner_pylons = base.corner_pylons;
    }
    uint8_t wear = 0u;
    if ((g.pitch_cond & 0x50u) != 0u || wx == HD2D_WX_RAIN_HEAVY) wear = 2u;
    else if ((g.pitch_cond & 0x08u) != 0u || wx >= HD2D_WX_DAMP) wear = 1u;

    o.stadium_uid = g.stadium_uid; o.seed = seed;
    o.capacity = g.stadium_cap;    o.attendance = g.attendance;
    o.known = known ? 1u : 0u;     o.tier = spec.tier4;         o.shape = spec.shape;          o.apron = spec.apron_style;
    o.barrier = spec.barrier_style; o.roof = spec.roof_shadow;  o.banners = spec.has_banners;  o.stands = spec.stands_mask;
    o.pylons = spec.corner_pylons; o.archetype = arch;          o.variant = variant;           o.region = region;
    o.reputation = rep;            o.details = vs.detail_bits;
    o.mow     = hd2d_pick_mow_pattern(seed, tier, g.home_club_rep);
    o.quality = hd2d_pick_pitch_quality(g.home_club_rep, g.stadium_cap, g.pitch_cond, wx, g.match_month);
    o.wear = wear; o.fill = fill;  o.iconic = ic.iconic_id;
    o.surface = (vs.apron_override == 7u || vs.apron_override == 8u) ? vs.apron_override : 0u;
    o.bench_far = g.bench_side;    o.weather = wx;
    o.floodlights = (g.time_valid != 0u && (g.kickoff_hour >= 18u || g.kickoff_hour <= 5u)) ? 1u : 0u;
    o.turf_r = vs.turf_dr; o.turf_g = vs.turf_dg; o.turf_b = vs.turf_db;
    o.home_primary = hp; o.home_secondary = hs; o.away_primary = ap; o.away_secondary = as;
}

static void pixel25d_var(Px25Var& o, const HD2DPitchGeom* g, int64_t now_qpc) {
    VarOverlaySnap v{};
    if (var_read_overlay_snapshot(&v)) {
        o.phase = v.phase; o.reason = v.reason; o.verdict = v.verdict; o.positive = v.verdict_is_positive;
        o.extended = v.is_extended_check; o.skip_hint = v.skip_hint_enabled; o.check_id = v.check_id; o.duration_ms = v.phase_duration_ms;
        const int64_t gone = now_qpc - v.phase_start_qpc;
        o.elapsed_ms = (gone > 0 && g_hd2d_qpc_freq > 0) ? static_cast<uint32_t>(gone * 1000 / g_hd2d_qpc_freq) : 0u;
    }
    const AnaVarOffsideSnap& a = g_ana.var_offside;
    if (g && g_ana_cfg.enabled && g_ana_cfg.auto_var_offside_lines && a.valid) {
        o.lines = 1u; o.offside = a.is_offside; o.margin_cm = a.margin_cm;
        o.defender_x = pixel25d_along(*g, a.def_line_wy);
        o.attacker_x = pixel25d_along(*g, a.att_line_wy);
        o.attacker_y = pixel25d_across(*g, a.att_wx);
    }
}

static void pixel25d_stats(Px25Stats& o, const HD2DPitchGeom& g) {
    const MatchAnalyticsState& a = g_ana;
    o.view = a.active_view; o.heat_mode = a.heatmap_mode; o.net_side = a.pass_net_side; o.own_side = a.user_team_side;
    o.panel = ana_is_sidebar_visible_pure(a, g_ana_cfg.show_xg_hud) ? 1u : 0u;
    o.shape = a.show_tactical;
    o.table = (a.show_live_table && a.standings.valid && a.standings.row_count >= 4) ? 1u : 0u;
    o.minute = a.cur_minute;
    o.territory = ana_field_tilt_home_pct(a);
    int subs_h = 0, subs_a = 0, subs_max = 5, breaks_h = 0, breaks_a = 0, breaks_max = 3;
    mr_get_live_sub_hud(0, &subs_h, &subs_max, &breaks_h, &breaks_max);
    mr_get_live_sub_hud(1, &subs_a, &subs_max, &breaks_a, &breaks_max);
    o.subs = static_cast<uint8_t>(subs_h);        o.subs_away = static_cast<uint8_t>(subs_a);
    o.subs_max = static_cast<uint8_t>(subs_max);
    o.breaks = static_cast<uint8_t>(breaks_h);    o.breaks_away = static_cast<uint8_t>(breaks_a);
    o.breaks_max = static_cast<uint8_t>(breaks_max);

    o.shot_count = static_cast<uint16_t>(a.shot_count < PX25_SHOTS ? a.shot_count : PX25_SHOTS);
    int seen[2] = { 0, 0 }, on[2] = { 0, 0 };
    for (int i = 0; i < o.shot_count; ++i) {
        const AnaShotEvent& e = a.shots[i];
        const int minute = e.minute < 0 ? 0 : (e.minute > 200 ? 200 : e.minute), xg = static_cast<int>(e.xg * 100.0f + 0.5f);
        o.shot[i] = { pixel25d_along(g, e.raw_wy), pixel25d_across(g, e.raw_wx), e.team_side, e.outcome,
                      static_cast<uint8_t>(xg < 0 ? 0 : (xg > 100 ? 100 : xg)), static_cast<uint8_t>(minute) };
        const int s = e.team_side == 0u ? 0 : 1;
        ++seen[s];
        on[s] += (e.outcome == ANA_SHOT_GOAL || e.outcome == ANA_SHOT_SAVE) ? 1 : 0;
    }
    for (int s = 0; s < 2; ++s) {
        o.xg[s] = a.xg_total[s]; o.possession[s] = a.native_poss_pct[s]; o.pressing[s] = ana_ppda_side(a, s);
        o.shots[s]     = a.native_stats_valid ? a.native_shots[s] : static_cast<uint8_t>(seen[s]);
        o.on_target[s] = a.native_stats_valid ? a.native_shots_on[s] : static_cast<uint8_t>(on[s]);
        o.line_valid[s] = a.tactical.valid[s];
        o.length_m[s]   = a.tactical.compactness_m[s];
        o.line_x[s][0] = pixel25d_along(g, a.tactical.def_wy[s]);
        o.line_x[s][1] = pixel25d_along(g, a.tactical.mid_wy[s]);
        o.line_x[s][2] = pixel25d_along(g, a.tactical.att_wy[s]);
    }

    // Momentum: the same three-minute smoothing and scale as draw_momentum_chart.
    int last = a.cur_minute > 90 ? a.cur_minute : 90;
    if (last >= ANA_MAX_MINUTES) last = ANA_MAX_MINUTES - 1;
    float net[ANA_MAX_MINUTES], peak = 3.0f;
    for (int m = 0; m <= last; ++m) {
        const float v = a.mom_home[m] - a.mom_away[m];
        const float l = m > 0 ? a.mom_home[m - 1] - a.mom_away[m - 1] : v, r = m < last ? a.mom_home[m + 1] - a.mom_away[m + 1] : v;
        net[m] = 0.25f * l + 0.5f * v + 0.25f * r;
        if (fabsf(net[m]) > peak) peak = fabsf(net[m]);
    }
    for (int m = 0; m <= last; ++m) o.momentum[m] = static_cast<int8_t>(net[m] / peak * 100.0f);
    o.momentum_count = static_cast<uint8_t>(last + 1);

    if (o.view == ANA_VIEW_PASS_NETWORK) {
        const uint8_t side = a.pass_net_side != 0u ? 1u : 0u;
        int top[11] = {};
        const int n = ana_select_pass_network_top11_pure(a, side, top);
        for (int i = 0; i < n && i < PX25_NODES; ++i) {
            const AnaPlayerTrack& p = a.players[top[i]];
            Px25Node& d = o.node[o.node_count++];
            const double k = p.pos_samples ? 1.0 / static_cast<double>(p.pos_samples) : 0.0;
            float r = 10.5f + sqrtf(static_cast<float>(p.passes_completed + p.touches + 1u)) * 1.10f;
            if (r > 17.5f) r = 17.5f;
            d.x = pixel25d_along(g, p.sum_wy * k); d.y = pixel25d_across(g, p.sum_wx * k);
            d.size = static_cast<uint8_t>(r * 10.0f); d.number = match3d_parse_shirt_num(p.shirt);
            pixel25d_text(d.name, 14, p.surname);
            for (int j = i + 1; j < n && o.edge_count < PX25_EDGES; ++j) {
                const int total = a.pass_matrix[top[i]][top[j]] + a.pass_matrix[top[j]][top[i]];
                if (total >= 3) o.edge[o.edge_count++] = { static_cast<uint8_t>(i), static_cast<uint8_t>(j), static_cast<uint8_t>(total > 255 ? 255 : total), 0u };
            }
        }
    }
    for (int i = 0; i < ANA_MAX_TRAILS && i < PX25_TRAILS; ++i) {
        const AnaPassTrail& t = a.trails[i];
        const float fade = 1.0f - t.age_s / 3.6f;
        if (!g_ana_cfg.show_pass_trails || !t.active || fade <= 0.03f) continue;
        o.trail[i] = { pixel25d_along(g, t.y0_w), pixel25d_across(g, t.x0_w), pixel25d_along(g, t.y1_w), pixel25d_across(g, t.x1_w),
                       t.team_side, t.is_progressive, static_cast<uint8_t>(fade > 1.0f ? 255.0f : fade * 255.0f), 0u };
    }
    if (o.table) {
        int rows = 0;
        const int first = MatchAnalyticsRenderer::table_start(a.standings, &rows);
        for (int i = 0; i < rows && i < PX25_ROWS; ++i) {
            const AnaStandingsRow& r = a.standings.rows[first + i];
            Px25Row& t = o.row[o.rows++];
            t.place = static_cast<int16_t>(first + i + 1); t.difference = static_cast<int16_t>(r.gf - r.ga); t.points = r.pts;
            t.zone = r.zone; t.own = (r.is_home || r.is_away) ? 1u : 0u;
            pixel25d_text(t.name, 16, r.name);
        }
    }

    // The heat map is HD 2D++'s own finished picture: its opacity rises evenly with the heat.
    static uint8_t  s_bgra[ANA_HEAT_TEX_W * ANA_HEAT_TEX_H * 4];
    static uint8_t  s_heat[PX25_HEAT_W * PX25_HEAT_H];
    static uint32_t s_version = 0u, s_count = 0u;
    static uint64_t s_baked_us = 0u;
    static uint8_t  s_mode = 0xFFu;
    static int32_t  s_pid = 0;
    static_assert(ANA_HEAT_TEX_W == PX25_HEAT_W && ANA_HEAT_TEX_H == PX25_HEAT_H, "heat map size");
    if (o.view == ANA_VIEW_HEATMAP) {
        const bool other = s_mode != a.heatmap_mode || s_pid != a.selected_pid;
        const uint64_t now = match3d_now_us();
        if (other || (s_version != a.heat_version && now - s_baked_us >= 450000u)) {
            ana_bake_heatmap_bgra(a, s_bgra);
            for (int i = 0; i < PX25_HEAT_W * PX25_HEAT_H; ++i) s_heat[i] = s_bgra[i * 4 + 3];
            s_version = a.heat_version; s_mode = a.heatmap_mode; s_pid = a.selected_pid; s_baked_us = now;
            ++s_count;
        }
        memcpy(o.heat, s_heat, sizeof(s_heat));
        o.heat_version = s_count;
        if (a.heatmap_mode == ANA_HM_PLAYER)
            for (int i = 0; i < a.player_count; ++i)
                if (a.players[i].used && a.players[i].person_id == a.selected_pid) { pixel25d_text(o.heat_who, 24, a.players[i].surname); break; }
    }
}

// ---- what the game itself says ----------------------------------------------------------
// FM 2006 plays a match back from a list of events that is ready before the first of them is
// seen: [mc + 0x31D0], the entries laid out as var_mod.h describes them. This reads the few
// entries round the present moment, the way the mod's video referee does, on the game's own
// thread and behind the same guard. Nothing is ever written there. The other thread publishes
// a copy. After three faults it gives up, and the viewer falls back on its own eyes.
struct Px25Heard { uint64_t at_us; int32_t index, slice; uint16_t id; uint8_t side, slot; bool over; };
static Px25Heard             g_px25_heard[PX25_EVENTS] = {};
static int                   g_px25_heard_n = 0;
static std::atomic<uint32_t> g_px25_heard_seq{ 0u };  // odd while the game's thread writes
static std::atomic<bool>     g_px25_heard_ok{ false };
static uint32_t              g_px25_heard_faults = 0u, g_px25_heard_logged = 0u;
static uint64_t              g_px25_heard_us = 0u, g_px25_pace_us = 0u;
static int32_t               g_px25_pace_from = 0;
static double                g_px25_pace = 5.4;       // steps of the engine in a second; 4 of them are one of its own seconds

static inline bool pixel25d_visible_event(int32_t id) {
    return (id >= 52 && id <= 64) || (id >= 136 && id <= 139) || id == 141 || (id >= 163 && id <= 185) || id == 192 || (id >= 404 && id <= 406) || id == 429 || (id >= 463 && id <= 466) ||
           id == 482 || (id >= 488 && id <= 491) || id == 496 || id == 497 || (id >= 512 && id <= 514) || id == 547 || id == 595 || id == 597 || id == 598;
}

static void __cdecl pixel25d_listen_inner(void* arg) {
    const uint8_t* mc = reinterpret_cast<const uint8_t*>(arg);
    const uint8_t* mi = *reinterpret_cast<const uint8_t* const*>(mc + 0x38);
    void* list = *reinterpret_cast<void* const*>(mc + 0x31D0);
    if (!hd2d_ptr_plausible(mi) || !hd2d_ptr_plausible(list)) return;
    const int32_t now_slice = *reinterpret_cast<const int32_t*>(mi + 0xC8), count = *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(list) + 0x08);
    if (now_slice <= 0 || count <= 0 || count > 16384) return;
    using At = void*(__fastcall*)(void* list, void* edx, int32_t index);
    void* const* table = *reinterpret_cast<void* const* const*>(list);
    if (!hd2d_ptr_plausible(table) || !hd2d_ptr_plausible(table[0x28 / 4])) return;
    const At at = reinterpret_cast<At>(table[0x28 / 4]);

    // How fast does the match run? Measured over most of a second; a jump begins anew.
    const uint64_t now = match3d_now_us();
    const double   gone = static_cast<double>(now - g_px25_pace_us) * 1e-6;
    if (g_px25_pace_us == 0u || now_slice < g_px25_pace_from || now_slice > g_px25_pace_from + 60 || gone > 2.0) { g_px25_pace_us = now; g_px25_pace_from = now_slice; }
    else if (gone > 0.7) {
        const double pace = static_cast<double>(now_slice - g_px25_pace_from) / gone;
        if (pace > 1.5 && pace < 60.0) g_px25_pace += (pace - g_px25_pace) * 0.5;
        g_px25_pace_us = now; g_px25_pace_from = now_slice;
    }

    const int32_t here = *reinterpret_cast<const int16_t*>(mc + 0x303E); // the entry that was commented on last
    const int32_t from = here > 8 ? here - 8 : 0, till = from + 48 < count ? from + 48 : count;
    for (int32_t i = from; i < till; ++i) {
        const uint8_t* ev = reinterpret_cast<const uint8_t*>(at(list, nullptr, i));
        if (!hd2d_ptr_plausible(ev)) continue;
        const int32_t slice = *reinterpret_cast<const int32_t*>(ev + 0x04);
        if (slice > now_slice + static_cast<int32_t>(g_px25_pace * 2.2)) break;
        const int32_t id = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(ev)) - VAR_EVENT_BASE_OFFSET;
        if (slice < now_slice - static_cast<int32_t>(g_px25_pace * 2.0) || !pixel25d_visible_event(id)) continue;
        const uint64_t when = now + static_cast<uint64_t>(static_cast<int64_t>(static_cast<double>(slice - now_slice) / g_px25_pace * 1e6));
        Px25Heard* known = nullptr;
        for (int k = 0; k < g_px25_heard_n; ++k) if (g_px25_heard[k].index == i && g_px25_heard[k].slice == slice && g_px25_heard[k].id == static_cast<uint16_t>(id)) { known = &g_px25_heard[k]; break; }
        if (known) { if (!known->over) known->at_us = when; known->over = known->over || slice <= now_slice; continue; }
        if (g_px25_heard_n == PX25_EVENTS) { for (int k = 1; k < PX25_EVENTS; ++k) g_px25_heard[k - 1] = g_px25_heard[k]; --g_px25_heard_n; }
        const uint8_t side = ev[0x0D] <= 1u ? ev[0x0D] : 0xFFu, slot = ev[0x0C] <= 32u ? ev[0x0C] : 0u;
        g_px25_heard[g_px25_heard_n++] = { when, i, slice, static_cast<uint16_t>(id), side, slot, slice <= now_slice };
        if (((id >= 52 && id <= 64) || (id >= 181 && id <= 185)) && ++g_px25_heard_logged <= 60u)
            log_newgame_diag("PIXEL25D_EVENT: id=%d index=%d of %d slice=%d now=%d pace=%.1f side=%u slot=%u", id, i, count, slice, now_slice, g_px25_pace, static_cast<unsigned>(side), static_cast<unsigned>(slot));
    }
    g_px25_heard_ok.store(true, std::memory_order_release);
}

static void pixel25d_on_discontinuity() {
    g_px25_heard_seq.fetch_add(1u, std::memory_order_acq_rel);
    g_px25_heard_n    = 0;
    g_px25_pace_us    = 0u;
    g_px25_pace_from  = 0;
    g_px25_heard_seq.fetch_add(1u, std::memory_order_acq_rel);
}

static void pixel25d_reset_match_state() {
    g_px25_heard_seq.fetch_add(1u, std::memory_order_acq_rel);
    g_px25_heard_n      = 0;
    g_px25_heard_us     = 0u;
    g_px25_pace_us      = 0u;
    g_px25_pace_from    = 0;
    g_px25_pace         = 5.4;
    g_px25_last_us      = 0u;
    g_px25_heard_logged = 0u;
    g_px25_heard_seq.fetch_add(1u, std::memory_order_acq_rel);
}

static void pixel25d_listen(const void* mc) { // about twenty-five times a second, and only while the mode is on
    const uint64_t now = match3d_now_us();
    if (!g_px25_enabled || g_px25_heard_faults >= 3u || now - g_px25_heard_us < 40000u || !hd2d_ptr_plausible(mc) || g_match3d_work_frame.match_phase == FM3D_PHASE_REPLAY) return;
    g_px25_heard_us = now;
    g_px25_heard_seq.fetch_add(1u, std::memory_order_acq_rel);
    const int ok = run_guarded_call(&pixel25d_listen_inner, const_cast<void*>(mc));
    g_px25_heard_seq.fetch_add(1u, std::memory_order_acq_rel);
    if (!ok && ++g_px25_heard_faults >= 3u) { g_px25_heard_ok.store(false, std::memory_order_release); log_newgame_diag("PIXEL25D: the game's events cannot be read, the viewer looks for itself"); }
}
static void pixel25d_events(Px25Extra& e, uint64_t now) {
    if (!g_px25_heard_ok.load(std::memory_order_acquire)) return;
    static Px25Heard copy[PX25_EVENTS];
    for (int tries = 0; tries < 4; ++tries) {
        const uint32_t a = g_px25_heard_seq.load(std::memory_order_acquire);
        if (a & 1u) { YieldProcessor(); continue; }
        const int n = g_px25_heard_n;
        memcpy(copy, g_px25_heard, sizeof(copy));
        std::atomic_thread_fence(std::memory_order_acquire);
        if (g_px25_heard_seq.load(std::memory_order_acquire) != a || n < 0 || n > PX25_EVENTS) continue;
        e.events_known = 1u;
        const int64_t base = static_cast<int64_t>(e.stamp_us ? e.stamp_us : now);
        for (int i = 0; i < n; ++i) {
            const int64_t ms = (static_cast<int64_t>(copy[i].at_us) - base) / 1000;
            if (ms < -20000 || ms > 20000) continue;
            e.event[e.event_count++] = { static_cast<int32_t>(ms), copy[i].index, copy[i].id, copy[i].side, copy[i].slot };
        }
        return;
    }
}

static Px25Box pixel25d_box(const D2D1_RECT_F& r) {
    return { static_cast<int16_t>(r.left), static_cast<int16_t>(r.top), static_cast<int16_t>(r.right - r.left), static_cast<int16_t>(r.bottom - r.top) };
}
static void pixel25d_places(Px25Extra& e, int64_t now_qpc) { // only what HD 2D++ shows right now
    if (!g_hd2d_user_enabled.load(std::memory_order_acquire)) return;
    D2D1_RECT_F r{};
    if (pixel25d_skip_button(&r)) e.skip_button = pixel25d_box(r);
    if (g_ana_cfg.enabled && g_ana.show_sidebar && g_ana.btn_save_valid) e.save_button = pixel25d_box(g_ana.btn_save_rect);
    const int64_t age = now_qpc - g_ana.export_toast_qpc;
    if (g_ana.export_toast_qpc > 0 && age >= 0 && age * 10 < g_hd2d_qpc_freq * 28) pixel25d_text(e.toast, 48, g_ana.export_toast_msg);
}

static bool pixel25d_open_section() {
    if (g_px25_view) return true;
    g_px25_section = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, static_cast<DWORD>(sizeof(Px25Extra)), PX25_NAME);
    if (!g_px25_section) return false;
    g_px25_view = static_cast<Px25Extra*>(MapViewOfFile(g_px25_section, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(Px25Extra)));
    if (!g_px25_view) { CloseHandle(g_px25_section); g_px25_section = nullptr; return false; }
    memset(g_px25_view, 0, sizeof(Px25Extra));
    g_px25_view->version = PX25_VERSION;
    g_px25_view->size    = static_cast<uint32_t>(sizeof(Px25Extra));
    __atomic_store_n(&g_px25_view->magic, PX25_MAGIC, __ATOMIC_RELEASE);
    return true;
}

// Match 60 Hz pace with Fm3dMatchFrame while Pixel 2.5D is active (eliminates 33 Hz channel desync!).
static void pixel25d_publish_extra_inner() {
    if (!g_px25_enabled || !g_match3d_enabled_f10.load()) return;
    const uint64_t now = match3d_now_us();
    if (now - g_px25_last_us < 15000u || !pixel25d_open_section()) return;
    g_px25_last_us = now;
    static HD2DTickSnapshot s_before, s_now;
    double step = 0.0;
    bool   two  = false;
    Px25Extra& e = g_px25_next;
    memset(&e, 0, sizeof(e));
    e.game_pid = static_cast<uint32_t>(GetCurrentProcessId());
    e.russian  = ana_ui_ru() ? 1u : 0u;
    e.panel_key = static_cast<uint8_t>(1u + g_px25_tabs.load(std::memory_order_acquire) % 255u);
    LARGE_INTEGER q{};
    QueryPerformanceCounter(&q);
    if (hd2d_read_seqlock(&s_before, &s_now, &step, &two) && s_now.geom.world_len > 200.0 && s_now.geom.world_wid > 150.0) {
        e.stamp_us = g_hd2d_qpc_freq > 0 ? static_cast<uint64_t>(s_now.qpc / g_hd2d_qpc_freq * 1000000 + s_now.qpc % g_hd2d_qpc_freq * 1000000 / g_hd2d_qpc_freq) : now;
        pixel25d_text(e.home_name, 24, s_now.geom.home_name);
        pixel25d_text(e.away_name, 24, s_now.geom.away_name);
        pixel25d_people(e, s_now);
        pixel25d_kits(e, s_now);
        pixel25d_ground(e.ground, s_now);
        e.has_ground = 1u;
        if (g_ana_cfg.enabled) { pixel25d_stats(e.stats, s_now.geom); e.has_stats = 1u; }
    }
    pixel25d_events(e, now);
    pixel25d_var(e.var, e.has_ground ? &s_now.geom : nullptr, q.QuadPart);
    pixel25d_places(e, q.QuadPart);
    px25_write(g_px25_view, e);
}

static void pixel25d_publish_extra() {
    pixel25d_step_aside_or_return();
    g_px25_busy.store(true);
    pixel25d_publish_extra_inner();
    g_px25_busy.store(false);
}

static void pixel25d_close_section() { // the mode is off already; only a turn in progress has to end
    for (int i = 0; i < 200 && g_px25_busy.load(); ++i) Sleep(1);
    if (g_px25_view) UnmapViewOfFile(g_px25_view);
    if (g_px25_section) CloseHandle(g_px25_section);
    g_px25_view = nullptr;
    g_px25_section = nullptr;
}

// =============================================================================
// A rehearsal without the game, in the manner of the mod's other test exports.
// tests/stage.cpp lays out a make-believe match in its own memory, at the addresses
// and offsets of FM 2006, and calls the hooks the way the game would. Inside the
// real game this does nothing.
// =============================================================================
static void ir_test_open_window(bool open);
extern "C" __declspec(dllexport) int __cdecl fm2006_test_pixel25d_stage(int op, intptr_t a, intptr_t b, intptr_t c) {
    if (g_in_fm2006_host) return -1;
    switch (op) {
        case 0: { // a: the window that plays the game
            if (g_hd2d_hooks_installed) return -2;
            install_hd2d_overlay();
            if (!g_hd2d_hooks_installed) return -3;
            hd2d_register_game_hwnd(reinterpret_cast<HWND>(a));
            return 0;
        }
        case 1: // a: the logical size of the interface, b: its real size, both as width | height << 16
            g_disp_log_w.store(static_cast<int>(a & 0xFFFF));  g_disp_log_h.store(static_cast<int>((a >> 16) & 0xFFFF));
            g_disp_phys_w.store(static_cast<int>(b & 0xFFFF)); g_disp_phys_h.store(static_cast<int>((b >> 16) & 0xFFFF));
            return 0;
        case 2: return ana_handle_wndproc_key(WM_KEYDOWN, static_cast<WPARAM>(a), 0, hd2d_is_match_analytics_input_active()) ? 1 : 0; // F6, F7, F8
        case 3: { // a: phase, b: reason, c: verdict of a video referee's check
            VarOverlaySnap v{};
            LARGE_INTEGER  q{};
            QueryPerformanceCounter(&q);
            v.phase = static_cast<uint8_t>(a); v.reason = static_cast<uint8_t>(b); v.verdict = static_cast<uint8_t>(c);
            v.verdict_is_positive = var_verdict_is_green(v.verdict) ? 1u : 0u;
            v.overlay_enabled = 1u; v.phase_start_qpc = q.QuadPart; v.phase_duration_ms = 2600u; v.check_id = 7u;
            var_publish_overlay(v);
            return 0;
        }
        case 4: // counters: 0 HD 2D++ frames, 1 its read faults, 2 telemetry faults, 3 telemetry frames, 4 mode on, 5 HD 2D++ resting, 6 shots, 7 heat samples
            switch (a) {
                case 0: return static_cast<int>(g_hd2d_frames_rendered.load());
                case 1: return static_cast<int>(g_hd2d_snap_faults.load());
                case 2: return static_cast<int>(g_match3d_extract_faults.load());
                case 3: return static_cast<int>(g_match3d_ticks_published.load());
                case 4: return g_match3d_enabled_f10.load() ? 1 : 0;
                case 5: return (g_match3d_cfg.enabled && g_match3d_enabled_f10.load() && g_px25_3d_covers.load()) ? 1 : 0;
                case 6: return g_ana.shot_count;
                case 7: return static_cast<int>(g_ana.heat_version);
                default: return -4;
            }
        case 6: ir_test_open_window(a != 0); return ir_is_modal_open() ? 1 : 0; // a: the instant-result window open or closed
        case 5: { // a..b: puts a shot on the map, as a finished attack would (coordinates in tenths of a yard); c: outcome | side << 8
            if (g_ana.shot_count >= ANA_MAX_SHOTS) return -5;
            AnaShotEvent& s = g_ana.shots[g_ana.shot_count];
            s = {};
            s.raw_wx = static_cast<float>(a); s.raw_wy = static_cast<float>(b);
            s.outcome = static_cast<uint8_t>(c & 0xFF); s.team_side = static_cast<uint8_t>((c >> 8) & 1);
            s.xg = 0.05f + 0.08f * static_cast<float>(g_ana.shot_count % 6); s.minute = static_cast<int16_t>(4 + g_ana.shot_count * 7);
            g_ana.xg_total[s.team_side] += s.xg;
            return ++g_ana.shot_count;
        }
        default: return -4;
    }
}
