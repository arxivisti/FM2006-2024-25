// =============================================================================
// Module 46: Optional UEFA Nations League v1 (Opt-In: [NationsLeague] Enabled=0)
// =============================================================================
// Clean-Room (CC0 1.0). Zero .dat edits. Zero .fm binary format changes.
// Zero Pixel 2.5D edits. 100% opt-in default OFF ([NationsLeague] Enabled=0).
//
// Architecture (verified directly against fm2006_2024.exe v6.0.2f72973):
//   1. Host COMP slot: INTER_FIFA_CONFED (UID 131306 / 0x200EA, vtable 0x0115D21C),
//      abolished in real life after 2017 and unconditionally instantiated in every
//      New Game & existing .fm save -> 100% native ACTUAL_COMP stage serialization!
//   2. 4-Tier League A/B/C/D + Stage 4 (QF & Pro/Rel PO, 2 legs) + Stage 5 (Finals,
//      SF + 3rd Place + Final) with 6 distinct unused STAGE_NAME UIDs:
//        0x9E = League A | 0x9F = League B | 0xA0 = League C | 0xA1 = League D
//        0xA3 = Quarter-Finals & Play-Offs | 0xA7 = Finals
//   3. Supports BOTH 54 UEFA nations (include_russia_in_europe=0: A 4x4, B 4x4,
//      C 4x4, D 2x3) AND 55 UEFA nations (include_russia_in_europe=1: A 4x4, B 4x4,
//      C 4x4, D 1x4 + 1x3 with PPG normalization via mf_ranked_team_better).
//   4. Companion UEFA Qualifier Compression (active ONLY when NL is enabled):
//      - Compresses WC_EUROPE (100105) & INTER_EURO_CHAMP_QUAL (100109) strictly
//        into odd-year windows (Feb 05, Jun 12/16/20, Sep 04/07, Oct 09/12,
//        Nov 13/16; 7-team extras Jun 24/28, Aug 31, Oct 16), with Play-Offs in
//        even-year March (Mar 21 & Mar 25) and WC-48/Euro-28 draws shifted to Apr 10.
//      - Guarantees ZERO same-day or <3-day team collisions with NL (Sep 5/8,
//        Oct 10/13, Nov 14/17 even yrs; Mar 20/23 & Jun 04/08 odd yrs), ZERO
//        UCL/UEL/UECL-36 collisions, Big-5 auto-dodge via 0x00AF6610, and 100%
//        Euro U-21 Qualifying (150784) & Finals (150783, Jun 11-28) compatibility!
//   5. Save-Scoped Lock (<save>.fm.nl.json) + pre-NL cycle-boundary gate +
//      always-on lightweight defensive guard in 131306::slot[71]/slot[72] so
//      manually flipping Enabled=1 -> 0 on an active NL save NEVER crashes.
//   6. FIFA World Ranking dampening hook (0x00C48F50): reduces 131306 weight from
//      vanilla 1.75x to 1.25x (Stages 0..4) and 1.50x (Stage 5 Finals).
//   7. v1 Scope: Decoupled from WC-48 (16-team) and Euro-24 (24-team) qualification
//      quotas (standalone trophy + full A<->B<->C<->D promotion/relegation).
// =============================================================================
#pragma once

#include "modern_fifa_ranking_mod.h"

// Verified FM 2006 v6.0.2f72973 constants for UEFA Nations League
static constexpr int32_t   NL_HOST_COMP_UID         = 131306;        // 0x0200EA INTER_FIFA_CONFED
static constexpr uintptr_t VA_NL_CONFED_VTBL        = 0x0115D21Cu;
static constexpr uintptr_t VA_NL_CONFED_VT_SLOT69   = VA_NL_CONFED_VTBL + 69u * 4u; // orig 0x00C30580
static constexpr uintptr_t VA_NL_CONFED_VT_SLOT71   = VA_NL_CONFED_VTBL + 71u * 4u; // orig 0x00C348B0
static constexpr uintptr_t VA_NL_CONFED_VT_SLOT72   = VA_NL_CONFED_VTBL + 72u * 4u; // orig 0x00C2DD70
static constexpr uintptr_t VA_NL_CONFED_VT_SLOT73   = VA_NL_CONFED_VTBL + 73u * 4u; // orig 0x00C28570
static constexpr uintptr_t VA_NL_CONFED_VT_SLOT108  = VA_NL_CONFED_VTBL + 108u * 4u;// orig 0x00C28790
static constexpr uintptr_t VA_NL_HOST_SEL_131306_YR = 0x00B53075u;                  // 5B: 68 D1 07 00 00 (2001 -> 2000 even!)

static constexpr uintptr_t VA_NL_WC_EUR_VTBL        = 0x0115F034u;
static constexpr uintptr_t VA_NL_WC_EUR_VT_SLOT73   = VA_NL_WC_EUR_VTBL + 73u * 4u; // orig 0x00C3A5A0
static constexpr uintptr_t VA_NL_EURO_Q_VTBL        = 0x0115BEBCu;
static constexpr uintptr_t VA_NL_EURO_Q_VT_SLOT73   = VA_NL_EURO_Q_VTBL + 73u * 4u; // orig 0x00C23FE0

static constexpr uintptr_t VA_NL_COMP_REG_DATE      = 0x00AC2770u; // __thiscall(comp, hhmm, dow, day, mon0, yr, stg, md, f1, f2, f3)
static constexpr uintptr_t VA_NL_COMP_REG_INIT      = 0x00AC2540u; // __thiscall(comp, 2000)
static constexpr uintptr_t VA_NL_COMP_RESERVE_STGS  = 0x00AC24F0u; // __thiscall(comp, u8 n_stages)
static constexpr uintptr_t VA_NL_FIFA_GET_IMP       = 0x00C48F50u; // float __thiscall(fifa_mgr*, fixture*) (5B: 83 EC 08 53 56)
static constexpr uintptr_t VA_NL_ME_CHOOSE_SP_TAKER = 0x00947290u; // void* __thiscall(match_team*, u8 a1, u8 a2) (5B: 83 EC 18 53 55)
static constexpr uintptr_t VA_NL_ME_SP_DELIVERY_GET = 0x0091C4D0u; // int   __thiscall(match_player*) (5B: 8B 41 68 85 C0)
static constexpr uintptr_t VA_NL_COMP_HIST_GET_LIST = 0x00AFDB70u; // void* __thiscall(hist_mgr*, comp*) (5B: 53 8B 5C 24 08)
static constexpr uintptr_t VA_NL_BUILD_CMPS_MENU    = 0x004C3F40u; // void  __thiscall(menu_ui*) (6B: 55 8B EC 83 E4 F8)
static constexpr uintptr_t VA_NL_LSS_ADD_RELEG_RULE = 0x00B0FEB0u; // void  __thiscall(lss*, int32_t comp_uid, u8 a2, u8 a3)
static constexpr uint8_t   NL_LEAGUE_VENUE_TYPE     = 1u;          // 1 = Home Team National Stadium (NEVER 0 = neutral/NULL!)
static constexpr uintptr_t VA_NL_GAME_FREE          = 0x00C4E060u; // void  __cdecl(void*)
static constexpr uintptr_t VA_NL_CONT_DB_TABLE      = 0x014EAA38u; // CONTINENT DbTable**
static constexpr uintptr_t VA_NL_CONFED_CTOR_SETUP_MD = 0x00C284D5u; // 4B: 6A 0B 6A 0C (Dec 12 -> Aug 1, post-WC!)
static constexpr uintptr_t VA_NL_CONFED_CTOR_BASEYR   = 0x00C2850Au; // 9B: 66 C7 86 AA 00 00 00 D1 07
static constexpr uintptr_t VA_NL_CONFED_CTOR_SMON     = 0x00C28513u; // 7B: C6 86 85 00 00 00 04 (May -> Sep)
static constexpr uintptr_t VA_NL_CONFED_CTOR_EMON     = 0x00C28520u; // 7B: C6 86 87 00 00 00 06 (Jul -> Jun)
static constexpr uintptr_t VA_NL_CONFED_CTOR_EYR      = 0x00C28527u; // 12B: 88 86 88 00 00 00 88 86 80 00 00 00 (end_yr_off=1)
static constexpr uintptr_t VA_NL_CONFED_CTOR_SYROFF   = 0x00C28547u; // 7B: C6 86 B6 00 00 00 FF (setup_yr_off: -1 -> 0)
static constexpr uintptr_t VA_NL_WC_CTOR_SETUP_MD     = 0x00C3E3A5u; // 4B: 6A 0B 6A 14 (Dec 20 -> Apr 10)
static constexpr uintptr_t VA_NL_WC_CTOR_SYROFF       = 0x00C3E411u; // 7B: C6 86 B6 00 00 00 FF (setup_yr_off: -1 -> 0)
static constexpr uintptr_t VA_NL_EURO_CTOR_SETUP_MD   = 0x00C23495u; // 4B: 6A 0B 6A 0A (Dec 10 -> Apr 10)
static constexpr uintptr_t VA_NL_EURO_CTOR_SYROFF     = 0x00C23501u; // 7B: C6 86 B6 00 00 00 FF (setup_yr_off: -1 -> 0)

// Six binary-verified unused STAGE_NAME UIDs present in server_db.dat (0 .text collisions!)
static constexpr uint8_t NL_STAGE_ID_LEAGUE_A       = 0x9Eu;
static constexpr uint8_t NL_STAGE_ID_LEAGUE_B       = 0x9Fu;
static constexpr uint8_t NL_STAGE_ID_LEAGUE_C       = 0xA0u;
static constexpr uint8_t NL_STAGE_ID_LEAGUE_D       = 0xA1u;
static constexpr uint8_t NL_STAGE_ID_QF_PO          = 0xA3u;
static constexpr uint8_t NL_STAGE_ID_FINALS         = 0xA7u;

static constexpr uint8_t NL_STAGE_IDX_A             = 0u;
static constexpr uint8_t NL_STAGE_IDX_B             = 1u;
static constexpr uint8_t NL_STAGE_IDX_C             = 2u;
static constexpr uint8_t NL_STAGE_IDX_D             = 3u;
static constexpr uint8_t NL_STAGE_IDX_QF_PO         = 4u;
static constexpr uint8_t NL_STAGE_IDX_FINALS        = 5u;

// Authoritative 55 UEFA Nation UIDs (audited directly from data\db\client_db.dat cont_idx==2)
static constexpr int NL_UEFA_TOTAL_WITH_RUS = 55;
static constexpr int NL_UEFA_TOTAL_NO_RUS   = 54;

static const int32_t kNlUefa55Uids[NL_UEFA_TOTAL_WITH_RUS] = {
    119, 752, 753, 754, 755, 756, 757, 758, 759, 760,
    761, 762, 763, 764, 765, 766, 767, 768, 769, 770,
    771, 772, 773, 774, 775, 776, 777, 778, 779, 780,
    781, 782, 783, 784, 785, 786, 787, 788, 789, 790,
    791, 792, 793, 794, 795, 796, 797, 798, 799, 800,
    801, 802, 68002127, 68002128, 68002129
};

// =============================================================================
// 1. Configuration ([NationsLeague] Enabled=0 by default — STRICT OPT-IN!)
// =============================================================================
struct NationsLeagueConfig {
    bool ini_enabled;     // [NationsLeague] Enabled=0 default
    bool active_in_save;  // Effective save-scoped active state (locked on save entry!)
    bool log_events;      // [NationsLeague] LogEvents=1
    bool hooks_installed; // Runtime hooks installed flag
};

static NationsLeagueConfig g_nl_cfg = { false, false, true, false };
static bool g_nl_cfg_loaded = false;

static inline bool nl_resolve_enabled_pure(bool ini_enabled, bool env_enable, bool env_disable, bool master_disable) {
    if (master_disable || env_disable) return false;
    if (env_enable) return true;
    return ini_enabled;
}

static inline bool nl_is_active_runtime() {
    return era_is_nations_league_enabled() && (g_nl_cfg.active_in_save || g_nl_cfg.ini_enabled);
}

// Pure cycle-boundary Nations League predicate (activates at 2018/19 in retro saves after Confed 2017!)
static inline bool nl_is_active_for_year_pure(bool era_nl_enabled, bool dyn_en,
                                              bool nl_allowed, uint16_t yr) {
    if (!nl_allowed) return false;
    if (era_nl_enabled) return true;
    return dyn_en && (yr >= 2018u);
}

static inline uint16_t nl_live_game_year() {
    if (g_in_fm2006_host) {
        uint16_t ly = *reinterpret_cast<const volatile uint16_t*>(0x014EAB3Au);
        if (ly >= 1990u && ly <= 2150u) return ly;
    }
    return era_start_year();
}

static inline bool nl_is_active_for_year(uint16_t yr) {
    return nl_is_active_for_year_pure(
        era_is_nations_league_enabled(),
        era_dynamic_format_evolution_enabled(),
        (g_nl_cfg.active_in_save || g_nl_cfg.ini_enabled),
        yr);
}

// Pure target cycle-year computation for Confed Cup (<=2017) -> UEFA Nations League (>=2018/19):
//   * Strictly 0 before July 2017 (NEVER disrupts Confederations Cup 2017!)
//   * July..Dec 2017 or Jan..Jul 2018 -> 2018 (exact 2018/19 inaugural cycle -> Final Four Jun 2019!)
//   * Later dates (e.g. old retro save loaded in 2019/2020) -> next clean even cycle year!
static inline uint16_t nl_compute_confed_to_nl_target_year_pure(uint16_t cur_year, uint8_t cur_month) {
    if (cur_year < 2017u || (cur_year == 2017u && cur_month < 7u)) return 0u;
    if (cur_year <= 2017u) return 2018u;
    if ((cur_year & 1u) == 0u && cur_month < 8u) return cur_year;
    return static_cast<uint16_t>((cur_year + 2u) & ~1u);
}

static void nl_load_ini_config() {
    if (g_nl_cfg_loaded) return;
    g_nl_cfg_loaded = true;
    g_nl_cfg = { false, false, true, false };

    bool ini_en  = false;
    bool log_ev  = true;

    char ini_path[MAX_PATH] = {};
    HMODULE hm = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&nl_load_ini_config), &hm) && hm) {
        DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 24) {
            char* slash = strrchr(ini_path, '\\');
            if (slash) {
                strcpy(slash + 1, "fm2006_speedup.ini");
                ini_en = (GetPrivateProfileIntA("NationsLeague", "Enabled",   0, ini_path) != 0u);
                log_ev = (GetPrivateProfileIntA("NationsLeague", "LogEvents", 1, ini_path) != 0u);
            }
        }
    }

    bool env_en  = mf_env_disabled("FM2006_NATIONS_LEAGUE");
    bool env_dis = mf_env_disabled("FM2006_NO_NATIONS_LEAGUE");
    bool mst_dis = mf_env_disabled("FM2006_NO_MODERN_FORMATS");

    g_nl_cfg.ini_enabled    = nl_resolve_enabled_pure(ini_en, env_en, env_dis, mst_dis);
    g_nl_cfg.active_in_save = g_nl_cfg.ini_enabled;
    g_nl_cfg.log_events     = log_ev;
}

// =============================================================================
// 2. Save-Scoped Lock & Sidecar JSON (<save>.fm.nl.json)
// =============================================================================
struct NlHistoryEntry {
    uint16_t cycle_year; // Even year of cycle start (2024 -> 2024/25 Finals in Jun 2025)
    int32_t  champion_uid;
    int32_t  runner_up_uid;
    int32_t  third_uid;
};

struct NlSidecarState {
    bool           enabled;
    bool           locked;
    bool           deferred_until_next_cycle;
    uint16_t       defer_target_year;
    uint16_t       cycle_year;          // Active cycle even start year (2024, 2026, 2028...)
    bool           include_russia;      // 0 -> 54 teams (D=6), 1 -> 55 teams (D=7)
    uint8_t        stage_done_mask;     // 4-bit parallel completion barrier for Stages 0..3 (0x0F = all done)
    bool           stage4_spawned;
    bool           stage5_spawned;
    uint16_t       cycles_completed;
    int32_t        tier_a[16];
    int32_t        tier_b[16];
    int32_t        tier_c[16];
    int32_t        tier_d[7];
    uint8_t        tier_d_count;        // 6 (54 teams) or 7 (55 teams)
    int32_t        stage4_ties[14][2];  // 0..3 QF, 4..7 A/B PO, 8..11 B/C PO, 12..13 C/D PO
    int32_t        qf_winners[4];
    int32_t        finals_host_uid;     // Single selected host nation among the 4 League A finalists!
    int32_t        ab_po_winners[4];
    int32_t        bc_po_winners[4];
    int32_t        cd_po_winners[2];
    int32_t        champion_uid;
    int32_t        runner_up_uid;
    int32_t        third_uid;
    int32_t        fourth_uid;
    uint8_t        history_count;
    NlHistoryEntry history[16];
};

static NlSidecarState g_nl_state = {};
static wchar_t        g_nl_active_fm_path[MAX_PATH] = {};
static uint32_t       g_nl_defensive_guard_hits = 0u;

static inline void nl_build_sidecar_path_w(const wchar_t* fm_path, wchar_t* out_path, size_t cap) {
    if (!out_path || cap == 0) return;
    out_path[0] = L'\0';
    if (!fm_path || !fm_path[0]) return;
    _snwprintf(out_path, cap - 1, L"%ls.nl.json", fm_path);
    out_path[cap - 1] = L'\0';
}

// Pure cycle-boundary activation gate for pre-NL saves loaded with [NationsLeague] Enabled=1:
//   - If vanilla Confed Cup (131306) has an active 2-group stage -> defer until next clean even year!
//   - If vanilla WC_EUROPE (100105) or EURO_QUAL (100109) already has Stage 0 live in the current
//     even-year autumn (before Nov 30) -> defer until next even year (+2) so zero fixtures clash!
static inline bool nl_can_activate_on_save_pure(uint16_t cur_year, uint8_t cur_mon1,
                                                bool confed_mid_vanilla_2grp,
                                                bool wcq_or_euroq_mid_vanilla_cycle,
                                                uint16_t* out_next_clean_even_year) {
    uint16_t next_even = (cur_year % 2u == 0u)
        ? ((cur_mon1 <= 8u) ? cur_year : static_cast<uint16_t>(cur_year + 2u))
        : static_cast<uint16_t>(cur_year + 1u);
    if (confed_mid_vanilla_2grp || wcq_or_euroq_mid_vanilla_cycle) {
        if (next_even <= cur_year) next_even = static_cast<uint16_t>((cur_year % 2u == 0u) ? (cur_year + 2u) : (cur_year + 1u));
        if (out_next_clean_even_year) *out_next_clean_even_year = next_even;
        return false;
    }
    if (out_next_clean_even_year) *out_next_clean_even_year = next_even;
    return true;
}

static inline bool nl_serialize_sidecar_json(const NlSidecarState& st, char* buf, size_t cap, size_t* out_len) {
    if (!buf || cap < 1024) return false;
    int pos = 0;
    auto app = [&](const char* fmt, ...) -> bool {
        if (pos < 0 || static_cast<size_t>(pos) >= cap) return false;
        va_list ap;
        va_start(ap, fmt);
        int w = vsnprintf(buf + pos, cap - static_cast<size_t>(pos), fmt, ap);
        va_end(ap);
        if (w < 0 || static_cast<size_t>(pos + w) >= cap) return false;
        pos += w;
        return true;
    };
    auto app_arr = [&](const char* key, const int32_t* arr, int n, bool comma) -> bool {
        if (!app("  \"%s\": [", key)) return false;
        for (int i = 0; i < n; ++i) {
            if (!app("%s%d", (i > 0) ? "," : "", arr[i])) return false;
        }
        return app("]%s\n", comma ? "," : "");
    };

    if (!app("{\n"
             "  \"schema\": \"fm2006_nations_league_v1\",\n"
             "  \"enabled\": %s,\n"
             "  \"locked\": %s,\n"
             "  \"deferred\": %s,\n"
             "  \"defer_target_year\": %u,\n"
             "  \"cycle_year\": %u,\n"
             "  \"include_russia\": %s,\n"
             "  \"stage_done_mask\": %u,\n"
             "  \"stage4_spawned\": %s,\n"
             "  \"stage5_spawned\": %s,\n"
             "  \"cycles_completed\": %u,\n"
             "  \"tier_d_count\": %u,\n"
             "  \"champion_uid\": %d,\n"
             "  \"runner_up_uid\": %d,\n"
             "  \"third_uid\": %d,\n"
             "  \"fourth_uid\": %d,\n"
             "  \"finals_host_uid\": %d,\n",
             st.enabled ? "true" : "false",
             st.locked ? "true" : "false",
             st.deferred_until_next_cycle ? "true" : "false",
             static_cast<unsigned>(st.defer_target_year),
             static_cast<unsigned>(st.cycle_year),
             st.include_russia ? "true" : "false",
             static_cast<unsigned>(st.stage_done_mask),
             st.stage4_spawned ? "true" : "false",
             st.stage5_spawned ? "true" : "false",
             static_cast<unsigned>(st.cycles_completed),
             static_cast<unsigned>(st.tier_d_count),
             st.champion_uid, st.runner_up_uid, st.third_uid, st.fourth_uid,
             st.finals_host_uid)) return false;

    if (!app_arr("tier_a", st.tier_a, 16, true)) return false;
    if (!app_arr("tier_b", st.tier_b, 16, true)) return false;
    if (!app_arr("tier_c", st.tier_c, 16, true)) return false;
    int dc = (st.tier_d_count >= 6u && st.tier_d_count <= 7u) ? static_cast<int>(st.tier_d_count) : 6;
    if (!app_arr("tier_d", st.tier_d, dc, true)) return false;
    if (!app_arr("qf_winners", st.qf_winners, 4, true)) return false;

    // Recent champion history array (compact flat triples: [yr, champ, ru, ...])
    int hc = (st.history_count <= 16u) ? static_cast<int>(st.history_count) : 16;
    if (!app("  \"history\": [")) return false;
    for (int i = 0; i < hc; ++i) {
        if (!app("%s{\"y\":%u,\"w\":%d,\"r\":%d,\"t\":%d}",
                 (i > 0) ? "," : "",
                 static_cast<unsigned>(st.history[i].cycle_year),
                 st.history[i].champion_uid,
                 st.history[i].runner_up_uid,
                 st.history[i].third_uid)) return false;
    }
    if (!app("]\n}\n")) return false;
    if (out_len) *out_len = static_cast<size_t>(pos);
    return true;
}

static inline bool nl_parse_sidecar_json(const char* buf, NlSidecarState& out) {
    if (!buf || !strstr(buf, "fm2006_nations_league_v1")) return false;
    NlSidecarState tmp{};
    auto find_val = [&](const char* key) -> const char* {
        char pat[64];
        snprintf(pat, sizeof(pat), "\"%s\"", key);
        const char* p = strstr(buf, pat);
        if (!p) return nullptr;
        p += strlen(pat);
        while (*p == ' ' || *p == '\t' || *p == ':' || *p == '\r' || *p == '\n') ++p;
        return p;
    };
    auto read_bool = [&](const char* key, bool def_v) -> bool {
        const char* p = find_val(key);
        if (!p) return def_v;
        if (strncmp(p, "true", 4) == 0) return true;
        if (strncmp(p, "false", 5) == 0) return false;
        return def_v;
    };
    auto read_int = [&](const char* key, int32_t def_v) -> int32_t {
        const char* p = find_val(key);
        if (!p) return def_v;
        return static_cast<int32_t>(strtol(p, nullptr, 10));
    };
    auto read_arr = [&](const char* key, int32_t* dst, int max_n) -> int {
        const char* p = find_val(key);
        if (!p || *p != '[') return 0;
        ++p;
        int cnt = 0;
        while (*p && *p != ']' && cnt < max_n) {
            while (*p == ' ' || *p == ',' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
            if (*p == ']' || !*p) break;
            char* endp = nullptr;
            long v = strtol(p, &endp, 10);
            if (endp == p) break;
            dst[cnt++] = static_cast<int32_t>(v);
            p = endp;
        }
        return cnt;
    };

    tmp.enabled                   = read_bool("enabled", false);
    tmp.locked                    = read_bool("locked", false);
    tmp.deferred_until_next_cycle = read_bool("deferred", false);
    tmp.defer_target_year         = static_cast<uint16_t>(read_int("defer_target_year", 0));
    tmp.cycle_year                = static_cast<uint16_t>(read_int("cycle_year", static_cast<int>(era_start_year())));
    tmp.include_russia            = read_bool("include_russia", false);
    tmp.stage_done_mask           = static_cast<uint8_t>(read_int("stage_done_mask", 0) & 0x0F);
    tmp.stage4_spawned            = read_bool("stage4_spawned", false);
    tmp.stage5_spawned            = read_bool("stage5_spawned", false);
    tmp.cycles_completed          = static_cast<uint16_t>(read_int("cycles_completed", 0));
    tmp.tier_d_count              = static_cast<uint8_t>(read_int("tier_d_count", 6));
    tmp.champion_uid              = read_int("champion_uid", 0);
    tmp.runner_up_uid             = read_int("runner_up_uid", 0);
    tmp.third_uid                 = read_int("third_uid", 0);
    tmp.fourth_uid                = read_int("fourth_uid", 0);
    tmp.finals_host_uid           = read_int("finals_host_uid", 0);

    read_arr("tier_a", tmp.tier_a, 16);
    read_arr("tier_b", tmp.tier_b, 16);
    read_arr("tier_c", tmp.tier_c, 16);
    int dn = read_arr("tier_d", tmp.tier_d, 7);
    if (dn >= 6 && dn <= 7) tmp.tier_d_count = static_cast<uint8_t>(dn);
    read_arr("qf_winners", tmp.qf_winners, 4);

    // Parse compact history entries
    const char* hp = find_val("history");
    if (hp && *hp == '[') {
        const char* cur = hp + 1;
        while (*cur && *cur != ']' && tmp.history_count < 16u) {
            const char* obj = strchr(cur, '{');
            const char* arr_end = strchr(cur, ']');
            if (!obj || (arr_end && obj > arr_end)) break;
            const char* obj_end = strchr(obj, '}');
            if (!obj_end) break;
            NlHistoryEntry he{};
            const char* py = strstr(obj, "\"y\":");
            const char* pw = strstr(obj, "\"w\":");
            const char* pr = strstr(obj, "\"r\":");
            const char* pt = strstr(obj, "\"t\":");
            if (py && py < obj_end) he.cycle_year    = static_cast<uint16_t>(strtol(py + 4, nullptr, 10));
            if (pw && pw < obj_end) he.champion_uid  = static_cast<int32_t>(strtol(pw + 4, nullptr, 10));
            if (pr && pr < obj_end) he.runner_up_uid = static_cast<int32_t>(strtol(pr + 4, nullptr, 10));
            if (pt && pt < obj_end) he.third_uid     = static_cast<int32_t>(strtol(pt + 4, nullptr, 10));
            if (he.cycle_year >= era_start_year() && he.champion_uid > 0) {
                tmp.history[tmp.history_count++] = he;
            }
            cur = obj_end + 1;
        }
    }

    out = tmp;
    return true;
}

static inline bool nl_write_sidecar_atomic_w(const wchar_t* sidecar_path, const NlSidecarState& st) {
    if (!sidecar_path || !sidecar_path[0]) return false;
    char json_buf[8192] = {};
    size_t jlen = 0;
    if (!nl_serialize_sidecar_json(st, json_buf, sizeof(json_buf), &jlen)) return false;

    wchar_t tmp_path[MAX_PATH] = {};
    _snwprintf(tmp_path, MAX_PATH - 1, L"%ls.tmp", sidecar_path);
    tmp_path[MAX_PATH - 1] = L'\0';

    HANDLE hf = CreateFileW(tmp_path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0u;
    BOOL ok_w = WriteFile(hf, json_buf, static_cast<DWORD>(jlen), &written, nullptr);
    if (ok_w) FlushFileBuffers(hf);
    CloseHandle(hf);
    if (!ok_w || written != static_cast<DWORD>(jlen)) {
        DeleteFileW(tmp_path);
        return false;
    }
    if (!MoveFileExW(tmp_path, sidecar_path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(tmp_path);
        return false;
    }
    return true;
}

static inline bool nl_read_sidecar_safe_w(const wchar_t* sidecar_path, NlSidecarState& out) {
    if (!sidecar_path || !sidecar_path[0]) return false;
    HANDLE hf = CreateFileW(sidecar_path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                            nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return false;
    DWORD fsz = GetFileSize(hf, nullptr);
    if (fsz == INVALID_FILE_SIZE || fsz == 0u || fsz > 65536u) {
        CloseHandle(hf);
        return false;
    }
    char buf[8192] = {};
    DWORD to_read = (fsz < sizeof(buf) - 1u) ? fsz : static_cast<DWORD>(sizeof(buf) - 1u);
    DWORD got = 0u;
    BOOL ok_r = ReadFile(hf, buf, to_read, &got, nullptr);
    CloseHandle(hf);
    if (!ok_r || got == 0u) return false;
    buf[got] = '\0';
    return nl_parse_sidecar_json(buf, out);
}

// =============================================================================
// 3. Pure Deterministic 4-Tier Seeding, Group Draw, Parallel Barrier & Pro/Rel
// =============================================================================
struct NlNationScore {
    int32_t nat_uid;
    int32_t fifa_pts;
};

struct NlTierPartition {
    int32_t tier_a[16];
    int32_t tier_b[16];
    int32_t tier_c[16];
    int32_t tier_d[7];
    uint8_t tier_d_count; // 6 (54 teams) or 7 (55 teams)
    uint8_t total_teams;  // 54 or 55
};

// Seed Cycle 1 (2024/25) strictly by FIFA World Ranking descending into A(16), B(16), C(16), D(6 or 7)
static inline NlTierPartition nl_seed_initial_tiers_pure(bool include_russia,
                                                         const int32_t* override_pts = nullptr) {
    NlNationScore list[NL_UEFA_TOTAL_WITH_RUS]{};
    int n = 0;
    for (int i = 0; i < NL_UEFA_TOTAL_WITH_RUS; ++i) {
        int32_t uid = kNlUefa55Uids[i];
        if (!include_russia && uid == MF_NAT_RUS) continue;
        int32_t pts = override_pts ? override_pts[i] : static_cast<int32_t>(fifa24_compute_nation_points(uid, 2000, true));
        list[n++] = { uid, pts };
    }
    // Deterministic descending sort by FIFA points (tie-break by UID ascending)
    for (int i = 1; i < n; ++i) {
        NlNationScore key = list[i];
        int j = i - 1;
        while (j >= 0 && (key.fifa_pts > list[j].fifa_pts ||
                          (key.fifa_pts == list[j].fifa_pts && key.nat_uid < list[j].nat_uid))) {
            list[j + 1] = list[j];
            --j;
        }
        list[j + 1] = key;
    }
    NlTierPartition p{};
    p.total_teams  = static_cast<uint8_t>(n);
    p.tier_d_count = static_cast<uint8_t>(n - 48);
    for (int i = 0; i < 16; ++i) p.tier_a[i] = list[i].nat_uid;
    for (int i = 0; i < 16; ++i) p.tier_b[i] = list[16 + i].nat_uid;
    for (int i = 0; i < 16; ++i) p.tier_c[i] = list[32 + i].nat_uid;
    for (int i = 0; i < p.tier_d_count && i < 7; ++i) p.tier_d[i] = list[48 + i].nat_uid;
    return p;
}

// Pure seeded 4x4 group draw for Leagues A/B/C with unconditional UEFA geopolitical separation
static inline void nl_draw_league_4x4_pure(const int32_t tier16[16], uint32_t seed, int32_t out_groups[4][4]) {
    uint32_t rng = seed ? seed : 0x4E4C3234u;
    auto next_u32 = [&]() -> uint32_t {
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        return rng;
    };
    // 4 pots of 4 (Pot 0 = [0..3], Pot 1 = [4..7], Pot 2 = [8..11], Pot 3 = [12..15])
    int32_t best_g[4][4]{};
    int best_viol = 999;
    for (int attempt = 0; attempt < 64; ++attempt) {
        int32_t cur[4][4]{};
        for (int pot = 0; pot < 4; ++pot) {
            int perm[4] = { 0, 1, 2, 3 };
            for (int i = 3; i > 0; --i) {
                int j = static_cast<int>(next_u32() % static_cast<uint32_t>(i + 1));
                int t = perm[i]; perm[i] = perm[j]; perm[j] = t;
            }
            for (int g = 0; g < 4; ++g) {
                cur[g][pot] = tier16[pot * 4 + perm[g]];
            }
        }
        int viol = 0;
        for (int g = 0; g < 4; ++g) {
            for (int a = 0; a < 4; ++a) {
                for (int b = a + 1; b < 4; ++b) {
                    if (mf_is_uefa_geopolitical_conflict(cur[g][a], cur[g][b])) ++viol;
                }
            }
        }
        if (viol < best_viol) {
            best_viol = viol;
            memcpy(best_g, cur, sizeof(best_g));
            if (viol == 0) break;
        }
    }
    memcpy(out_groups, best_g, sizeof(best_g));
}

// Pure League D draw: 6 teams -> 2x3 (g0=3, g1=3); 7 teams -> 1x4 + 1x3 (g0=4, g1=3)!
struct NlLeagueDDraw {
    uint8_t grp_sizes[2]; // {3,3} for 54 teams; {4,3} for 55 teams
    int32_t groups[2][4];
};

static inline NlLeagueDDraw nl_draw_league_d_pure(const int32_t tier_d[7], uint8_t d_count, uint32_t seed) {
    NlLeagueDDraw d{};
    uint8_t cnt = (d_count == 7u) ? 7u : 6u;
    d.grp_sizes[0] = (cnt == 7u) ? 4u : 3u;
    d.grp_sizes[1] = 3u;

    uint32_t rng = seed ? seed : 0x4E4C4432u;
    auto next_u32 = [&]() -> uint32_t {
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        return rng;
    };
    int32_t best[2][4]{};
    int best_viol = 999;
    for (int attempt = 0; attempt < 32; ++attempt) {
        int32_t cur[2][4]{};
        // Pot 0 = [0,1], Pot 1 = [2,3], Pot 2 = [4,5], extra Pot 3 = [6] (into Group D1 of size 4!)
        for (int pot = 0; pot < 3; ++pot) {
            int flip = static_cast<int>(next_u32() & 1u);
            cur[0][pot] = tier_d[pot * 2 + flip];
            cur[1][pot] = tier_d[pot * 2 + (1 - flip)];
        }
        if (cnt == 7u) cur[0][3] = tier_d[6];
        int viol = 0;
        for (int g = 0; g < 2; ++g) {
            for (int a = 0; a < d.grp_sizes[g]; ++a) {
                for (int b = a + 1; b < d.grp_sizes[g]; ++b) {
                    if (mf_is_uefa_geopolitical_conflict(cur[g][a], cur[g][b])) ++viol;
                }
            }
        }
        if (viol < best_viol) {
            best_viol = viol;
            memcpy(best, cur, sizeof(best));
            if (viol == 0) break;
        }
    }
    memcpy(d.groups, best, sizeof(best));
    return d;
}

// 4-Stage Parallel Completion Barrier (Stages 0..3: Leagues A, B, C, D)
struct NlParallelBarrier {
    uint8_t done_mask;      // Bit 0=A, 1=B, 2=C, 3=D -> 0x0F when all 4 complete
    bool    stage4_spawned;
    bool    stage5_spawned;
};

static inline bool nl_barrier_mark_stage_done_pure(NlParallelBarrier& b, uint8_t stg_idx) {
    if (stg_idx > NL_STAGE_IDX_D) return false;
    b.done_mask |= static_cast<uint8_t>(1u << stg_idx);
    if ((b.done_mask & 0x0Fu) == 0x0Fu && !b.stage4_spawned) {
        b.stage4_spawned = true;
        return true; // Caller should spawn Stage 4 (QF & Pro/Rel Play-Offs) NOW!
    }
    return false;
}

// Pure Stage 4 Pairings (14 two-legged ties = 28 teams on odd-year Mar 20 & Mar 23):
//   - Ties  0..3 : League A Quarter-Finals (1A vs 2B, 1B vs 2A, 1C vs 2D, 1D vs 2C -> 0 rematches!)
//   - Ties  4..7 : League A/B Pro/Rel Play-Offs (A 3rd [0..3] vs B 2nd [0..3])
//   - Ties  8..11: League B/C Pro/Rel Play-Offs (B 3rd [0..3] vs C 2nd [0..3])
//   - Ties 12..13: League C/D Pro/Rel Play-Offs (2 best C 4th vs 2 D 2nd, PPG-normalized!)
struct NlStage4Plan {
    int32_t ties[14][2];       // [tie][0]=home_leg1 (seeded/higher or lower per UEFA), [tie][1]=away_leg1
    int32_t direct_c_releg[2]; // 2 worst League C 4th-placed teams -> direct relegation to League D!
    int32_t c_4th_to_po[2];    // 2 best League C 4th-placed teams -> C/D Pro/Rel Play-Off!
    bool    valid;
};

struct NlLeaguePhaseResults {
    RankedGroupTeam a_rows[4][4]; // [group][rank 0..3]
    RankedGroupTeam b_rows[4][4];
    RankedGroupTeam c_rows[4][4];
    RankedGroupTeam d_rows[2][4];
    uint8_t         d_grp_sizes[2]; // {3,3} or {4,3}
};

static inline NlStage4Plan nl_build_stage4_pairings_pure(const NlLeaguePhaseResults& res) {
    NlStage4Plan p{};

    // 1. League A Quarter-Finals (Ties 0..3): strictly zero same-group rematches!
    p.ties[0][0] = res.a_rows[0][0].team_uid; p.ties[0][1] = res.a_rows[1][1].team_uid; // 1A vs 2B
    p.ties[1][0] = res.a_rows[1][0].team_uid; p.ties[1][1] = res.a_rows[0][1].team_uid; // 1B vs 2A
    p.ties[2][0] = res.a_rows[2][0].team_uid; p.ties[2][1] = res.a_rows[3][1].team_uid; // 1C vs 2D
    p.ties[3][0] = res.a_rows[3][0].team_uid; p.ties[3][1] = res.a_rows[2][1].team_uid; // 1D vs 2C

    // 2. League A/B Pro/Rel Play-Offs (Ties 4..7): ranked A-3rd vs B-2nd
    RankedGroupTeam a3[4], b2[4];
    for (int g = 0; g < 4; ++g) { a3[g] = res.a_rows[g][2]; b2[g] = res.b_rows[g][1]; }
    mf_sort_ranked_teams(a3, 4, true);
    mf_sort_ranked_teams(b2, 4, true);
    for (int i = 0; i < 4; ++i) {
        p.ties[4 + i][0] = a3[i].team_uid;
        p.ties[4 + i][1] = b2[3 - i].team_uid;
    }

    // 3. League B/C Pro/Rel Play-Offs (Ties 8..11): ranked B-3rd vs C-2nd
    RankedGroupTeam b3[4], c2[4];
    for (int g = 0; g < 4; ++g) { b3[g] = res.b_rows[g][2]; c2[g] = res.c_rows[g][1]; }
    mf_sort_ranked_teams(b3, 4, true);
    mf_sort_ranked_teams(c2, 4, true);
    for (int i = 0; i < 4; ++i) {
        p.ties[8 + i][0] = b3[i].team_uid;
        p.ties[8 + i][1] = c2[3 - i].team_uid;
    }

    // 4. League C/D Pro/Rel Play-Offs (Ties 12..13): 2 best C-4th vs 2 D-2nd (PPG-normalized!)
    RankedGroupTeam c4[4], d2[2];
    for (int g = 0; g < 4; ++g) c4[g] = res.c_rows[g][3];
    for (int g = 0; g < 2; ++g) d2[g] = res.d_rows[g][1];
    mf_sort_ranked_teams(c4, 4, true);
    mf_sort_ranked_teams(d2, 2, true); // Handles 55-team mixed 4-team (6 GP) vs 3-team (4 GP) League D!

    p.c_4th_to_po[0]    = c4[0].team_uid;
    p.c_4th_to_po[1]    = c4[1].team_uid;
    p.direct_c_releg[0] = c4[2].team_uid;
    p.direct_c_releg[1] = c4[3].team_uid;

    p.ties[12][0] = c4[0].team_uid; p.ties[12][1] = d2[1].team_uid;
    p.ties[13][0] = c4[1].team_uid; p.ties[13][1] = d2[0].team_uid;

    // Validate 28 unique non-zero team UIDs across all 14 ties
    p.valid = true;
    for (int i = 0; i < 14; ++i) {
        if (p.ties[i][0] <= 0 || p.ties[i][1] <= 0) { p.valid = false; break; }
        for (int j = 0; j < 2; ++j) {
            int32_t u = p.ties[i][j];
            for (int k = i; k < 14; ++k) {
                for (int m = (k == i ? j + 1 : 0); m < 2; ++m) {
                    if (p.ties[k][m] == u) p.valid = false;
                }
            }
        }
    }
    return p;
}

// Pure Next-Cycle Promotion/Relegation Resolver (exact 16 / 16 / 16 / (6|7) conservation!)
struct NlStage4Outcomes {
    int32_t tie_winners[14]; // 0..3 QF, 4..7 A/B PO, 8..11 B/C PO, 12..13 C/D PO
    int32_t tie_losers[14];
};

static inline NlTierPartition nl_compute_next_cycle_tiers_pure(const NlLeaguePhaseResults& res,
                                                               const NlStage4Plan& s4,
                                                               const NlStage4Outcomes& out4,
                                                               bool next_include_russia) {
    NlTierPartition next{};
    int ia = 0, ib = 0, ic = 0, id = 0;

    // League A (16): 4 QF winners + 4 QF losers + 4 A/B PO winners + 4 League B winners
    for (int i = 0; i < 4; ++i) next.tier_a[ia++] = out4.tie_winners[i];
    for (int i = 0; i < 4; ++i) next.tier_a[ia++] = out4.tie_losers[i];
    for (int i = 0; i < 4; ++i) next.tier_a[ia++] = out4.tie_winners[4 + i];
    for (int g = 0; g < 4; ++g) next.tier_a[ia++] = res.b_rows[g][0].team_uid;

    // League B (16): 4 League A 4th + 4 A/B PO losers + 4 B/C PO winners + 4 League C winners
    for (int g = 0; g < 4; ++g) next.tier_b[ib++] = res.a_rows[g][3].team_uid;
    for (int i = 0; i < 4; ++i) next.tier_b[ib++] = out4.tie_losers[4 + i];
    for (int i = 0; i < 4; ++i) next.tier_b[ib++] = out4.tie_winners[8 + i];
    for (int g = 0; g < 4; ++g) next.tier_b[ib++] = res.c_rows[g][0].team_uid;

    // League C (16): 4 League B 4th + 4 B/C PO losers + 4 League C 3rd + 2 C/D PO winners + 2 League D winners
    for (int g = 0; g < 4; ++g) next.tier_c[ic++] = res.b_rows[g][3].team_uid;
    for (int i = 0; i < 4; ++i) next.tier_c[ic++] = out4.tie_losers[8 + i];
    for (int g = 0; g < 4; ++g) next.tier_c[ic++] = res.c_rows[g][2].team_uid;
    for (int i = 0; i < 2; ++i) next.tier_c[ic++] = out4.tie_winners[12 + i];
    for (int g = 0; g < 2; ++g) next.tier_c[ic++] = res.d_rows[g][0].team_uid;

    // League D (6 or 7): 2 worst League C 4th + 2 C/D PO losers + remaining D 3rd/4th
    for (int i = 0; i < 2; ++i) next.tier_d[id++] = s4.direct_c_releg[i];
    for (int i = 0; i < 2; ++i) next.tier_d[id++] = out4.tie_losers[12 + i];
    for (int g = 0; g < 2; ++g) {
        for (int r = 2; r < static_cast<int>(res.d_grp_sizes[g]) && id < 7; ++r) {
            next.tier_d[id++] = res.d_rows[g][r].team_uid;
        }
    }

    // Reconcile if include_russia_in_europe toggled between cycles (54 <-> 55)
    bool has_rus = false;
    auto check_rus = [&](const int32_t* arr, int n) {
        for (int i = 0; i < n; ++i) if (arr[i] == MF_NAT_RUS) has_rus = true;
    };
    check_rus(next.tier_a, ia); check_rus(next.tier_b, ib); check_rus(next.tier_c, ic); check_rus(next.tier_d, id);
    if (next_include_russia && !has_rus && id < 7) {
        next.tier_d[id++] = MF_NAT_RUS;
    } else if (!next_include_russia && has_rus) {
        // Remove Russia cleanly & pull top League D nation up if removed from A/B/C
        auto erase_from = [](int32_t* arr, int& n, int32_t target) -> bool {
            for (int i = 0; i < n; ++i) {
                if (arr[i] == target) {
                    for (int j = i; j + 1 < n; ++j) arr[j] = arr[j + 1];
                    --n;
                    return true;
                }
            }
            return false;
        };
        if (erase_from(next.tier_a, ia, MF_NAT_RUS) && ib > 0) { next.tier_a[ia++] = next.tier_b[0]; erase_from(next.tier_b, ib, next.tier_b[0]); }
        if (ib < 16 && ic > 0) { next.tier_b[ib++] = next.tier_c[0]; erase_from(next.tier_c, ic, next.tier_c[0]); }
        if (ic < 16 && id > 0) { next.tier_c[ic++] = next.tier_d[0]; erase_from(next.tier_d, id, next.tier_d[0]); }
        erase_from(next.tier_d, id, MF_NAT_RUS);
    }

    next.tier_d_count = static_cast<uint8_t>(id);
    next.total_teams  = static_cast<uint8_t>(ia + ib + ic + id);
    return next;
}

// =============================================================================
// 4. Authoritative Zero-Collision Calendar Specs & Global 5-Season Auditor
// =============================================================================
struct NlDateSpec {
    uint8_t  yr_off; // Relative to competition cycle year (0, 1, or 2)
    uint8_t  mon0;   // 0=Jan .. 11=Dec
    uint8_t  day;    // 1..31
    uint16_t hhmm;
    uint8_t  stg_id;
    int8_t   md_idx;
};

// Nations League (131306, even base_year=2000, step=2 -> 2024/25, 2026/27, 2028/29...)
static constexpr int NL_NUM_LEAGUE_DATES = 6;
static const NlDateSpec kNlLeagueDates[NL_NUM_LEAGUE_DATES] = {
    { 0u,  8u,  5u, 1945u, 0x49u, 0 }, // Even yr Sep 05 (12d before UCL MD1 Sep 17)
    { 0u,  8u,  8u, 1945u, 0x49u, 1 }, // Even yr Sep 08 (+3d rest, 9d before UCL MD1)
    { 0u,  9u, 10u, 1945u, 0x49u, 2 }, // Even yr Oct 10 (7d after UEL MD2 Oct 3, 12d before UCL MD3)
    { 0u,  9u, 13u, 1945u, 0x49u, 3 }, // Even yr Oct 13 (+3d rest, 9d before UCL MD3)
    { 0u, 10u, 14u, 1945u, 0x49u, 4 }, // Even yr Nov 14 (7d after UEL MD4 Nov 7, 12d before UCL MD5)
    { 0u, 10u, 17u, 1945u, 0x49u, 5 }, // Even yr Nov 17 (+3d rest, 9d before UCL MD5)
};

// Stage 4 (QF & Pro/Rel PO, 2 legs) & Stage 5 (Finals: SF + 3rd + Final) — Odd year (yr+1)
static const NlDateSpec kNlKnockoutDates[4] = {
    { 1u, 2u, 20u, 1945u, NL_STAGE_ID_QF_PO,  0 }, // Odd yr Mar 20 (Leg 1: 7d after UCL/UEL/UECL R16 L2)
    { 1u, 2u, 23u, 1945u, NL_STAGE_ID_QF_PO,  1 }, // Odd yr Mar 23 (Leg 2: +3d rest, 16d before UCL QF Apr 8)
    { 1u, 5u,  4u, 1945u, 0x12u,              0 }, // Odd yr Jun 04 (SF: 4d after UCL Final May 31, 8d+ after Big-5)
    { 1u, 5u,  8u, 1945u, 0x14u,              0 }, // Odd yr Jun 08 (3rd Place & Final: +4d rest, 3d BEFORE Euro U-21 Jun 11!)
};

// Compressed UEFA WCQ (100105, cycle yr=2024/2028) & EuroQ (100109, cycle yr=2026/2030)
// STRICTLY ODD-YEAR GROUPS (yr+1: 2025 / 2027 / 2029) + EVEN-YEAR MARCH PLAY-OFFS (yr+2: 2026 / 2028)!
// ZERO overlap with NL Sep/Oct/Nov (even yr), ZERO overlap with NL Mar 20/23 (odd yr),
// and >= 4 days rest after NL Finals Jun 08 (odd yr -> WCQ/EuroQ starts Jun 12)!
static constexpr int NL_COMP_QUAL_DATES = 16;
static const NlDateSpec kNlCompressedUefaQualDates[NL_COMP_QUAL_DATES] = {
    // 10 Standard Group Matchdays (md=0..9 — used by ALL 5-team and 6-team groups):
    { 1u,  1u,  5u, 1945u, 0x49u,  0 }, // Odd yr Feb 05 (6d before UCL KO PO Feb 11)
    { 1u,  5u, 12u, 1945u, 0x49u,  1 }, // Odd yr Jun 12 (+4d after NL Final Jun 08; club off-season!)
    { 1u,  5u, 16u, 1945u, 0x49u,  2 }, // Odd yr Jun 16 (+4d rest)
    { 1u,  5u, 20u, 1945u, 0x49u,  3 }, // Odd yr Jun 20 (+4d rest)
    { 1u,  8u,  4u, 1945u, 0x49u,  4 }, // Odd yr Sep 04 (13d before UCL MD1 Sep 17)
    { 1u,  8u,  7u, 1945u, 0x49u,  5 }, // Odd yr Sep 07 (+3d rest, 10d before UCL MD1)
    { 1u,  9u,  9u, 1945u, 0x49u,  6 }, // Odd yr Oct 09 (6d after UEL MD2 Oct 3, 13d before UCL MD3)
    { 1u,  9u, 12u, 1945u, 0x49u,  7 }, // Odd yr Oct 12 (+3d rest, 10d before UCL MD3)
    { 1u, 10u, 13u, 1945u, 0x49u,  8 }, // Odd yr Nov 13 (6d after UEL MD4 Nov 7, 13d before UCL MD5)
    { 1u, 10u, 16u, 1945u, 0x49u,  9 }, // Odd yr Nov 16 (+3d rest, 10d before UCL MD5)
    // 4 Extra Matchdays (md=10..13 — used ONLY if 55-nation WCQ creates a 7-team group):
    { 1u,  5u, 24u, 1945u, 0x49u, 10 }, // Odd yr Jun 24 (+4d after Jun 20; club off-season)
    { 1u,  5u, 28u, 1945u, 0x49u, 11 }, // Odd yr Jun 28 (+4d after Jun 24; before Jun 30 rollover)
    { 1u,  7u, 31u, 1945u, 0x49u, 12 }, // Odd yr Aug 31 (after UEFA Q-PO Aug 29; +4d before Sep 04)
    { 1u,  9u, 16u, 1945u, 0x49u, 13 }, // Odd yr Oct 16 (+4d after Oct 12; 6d before UCL MD3 Oct 22)
    // 2 Play-Off Legs (stg=0x15, md=3 & 4 — Even year March 2026 / 2028!):
    { 2u,  2u, 21u, 1945u, 0x15u,  3 }, // Even yr Mar 21 (8d after R16 L2 Mar 11-13; 0 NL matches!)
    { 2u,  2u, 25u, 1945u, 0x15u,  4 }, // Even yr Mar 25 (+4d rest; 14d before UCL QF Apr 8; 16d before Apr 10 Draw!)
};

// Pure Gregorian absolute day number (for exact gap verification across month/year boundaries!)
static inline int32_t nl_abs_day_num(int y, int m1, int d) {
    int a = (14 - m1) / 12;
    int yy = y + 4800 - a;
    int mm = m1 + 12 * a - 3;
    return d + (153 * mm + 2) / 5 + 365 * yy + yy / 4 - yy / 100 + yy / 400 - 32045;
}

// Pure FIFA World Ranking Importance Multiplier Resolver (0x00C48F50):
//   - Vanilla 131306 (type=0x0A) yields confed_weight * 1.75f.
//   - When NL is active on 131306:
//       * Stages 0..4 (Leagues A/B/C/D + QF/PO) -> 1.25f (scaled by 1.25f / 1.75f)
//       * Stage  5    (Finals: SF/3rd/Final)    -> 1.50f (scaled by 1.50f / 1.75f)
//   - All other competitions (or when NL is disabled) -> exact vanilla multiplier unchanged!
static inline float nl_adjust_fifa_importance_pure(float orig_imp, int32_t comp_uid,
                                                   uint8_t stage_idx, bool nl_active) {
    if (!nl_active || comp_uid != NL_HOST_COMP_UID) return orig_imp;
    float target = (stage_idx >= NL_STAGE_IDX_FINALS) ? 1.50f : 1.25f;
    return orig_imp * (target / 1.75f);
}

// Pure 5-Season Global Calendar & Team-Collision Verifier (2024/25 -> 2028/29):
// Audits EVERY senior match date for ALL 55 nations across:
//   - Nations League (2024/25, 2026/27, 2028/29)
//   - Compressed WC-48 Qualifying (2025 + Mar 2026 PO) & WC-48 Finals (Jun 11-Jul 19, 2026)
//   - Compressed Euro-28 Qualifying (2027 + Mar 2028 PO) & Euro-28 Finals (Jun 14-Jul 14, 2028)
//   - Euro U-21 Finals (150783: Jun 11-28 in 2025, 2027, 2029) & U-21 Qualifying (150784)
//   - UCL / UEL / UECL-36 League Phase + KO + Finals
//   - Big-5 Domestic Leagues (season bounds May 05..27 + auto-dodge of registered dates)
struct NlCalendarAuditResult {
    int same_day_collisions;
    int under_3day_rest_violations;
    int uefa_club_collisions;
    int big5_june_collisions;
    int u21_finals_overlaps;
    int u21_qual_pair_failures;
    int min_senior_rest_days;
    int total_dates_checked;
};

static inline NlCalendarAuditResult nl_audit_5season_calendar_pure(bool include_russia) {
    NlCalendarAuditResult r{};
    r.min_senior_rest_days = 999;

    // Collect EVERY senior international date for the worst-case maximally-booked nation
    // (a nation in League A Finals + a 7-team WCQ/EuroQ group + WCQ/EuroQ Play-Offs!)
    struct SeniorEvt { int32_t abs_d; int y, m1, d; uint8_t kind; /*0=NL, 1=WCQ/EuroQ*/ };
    SeniorEvt evts[256]{};
    int ne = 0;

    // 1. Nations League cycles: 2024/25, 2026/27, 2028/29
    const int nl_cycles[3] = { 2024, 2026, 2028 };
    for (int ci = 0; ci < 3; ++ci) {
        int cy = nl_cycles[ci];
        for (int i = 0; i < NL_NUM_LEAGUE_DATES; ++i) {
            int y = cy + kNlLeagueDates[i].yr_off;
            int m1 = kNlLeagueDates[i].mon0 + 1;
            int d = kNlLeagueDates[i].day;
            evts[ne++] = { nl_abs_day_num(y, m1, d), y, m1, d, 0u };
        }
        if (cy <= 2026) { // Mar & Jun 2025, 2027 (and Mar/Jun 2029)
            for (int i = 0; i < 4; ++i) {
                int y = cy + kNlKnockoutDates[i].yr_off;
                int m1 = kNlKnockoutDates[i].mon0 + 1;
                int d = kNlKnockoutDates[i].day;
                evts[ne++] = { nl_abs_day_num(y, m1, d), y, m1, d, 0u };
            }
        }
    }
    // Also add Mar/Jun 2029 from 2028/29 cycle!
    for (int i = 0; i < 4; ++i) {
        int y = 2028 + kNlKnockoutDates[i].yr_off;
        int m1 = kNlKnockoutDates[i].mon0 + 1;
        int d = kNlKnockoutDates[i].day;
        evts[ne++] = { nl_abs_day_num(y, m1, d), y, m1, d, 0u };
    }

    // 2. Compressed WCQ (cycle=2024 -> 2025 groups + Mar 2026 PO) & EuroQ (cycle=2026 -> 2027 groups + Mar 2028 PO)
    const int q_cycles[2] = { 2024, 2026 };
    int max_md = include_russia ? 14 : 10; // 7-team group possible when 55 nations!
    for (int qi = 0; qi < 2; ++qi) {
        int cy = q_cycles[qi];
        for (int i = 0; i < max_md; ++i) {
            int y = cy + kNlCompressedUefaQualDates[i].yr_off;
            int m1 = kNlCompressedUefaQualDates[i].mon0 + 1;
            int d = kNlCompressedUefaQualDates[i].day;
            evts[ne++] = { nl_abs_day_num(y, m1, d), y, m1, d, 1u };
        }
        // Play-Offs (indices 14 & 15)
        for (int i = 14; i < 16; ++i) {
            int y = cy + kNlCompressedUefaQualDates[i].yr_off;
            int m1 = kNlCompressedUefaQualDates[i].mon0 + 1;
            int d = kNlCompressedUefaQualDates[i].day;
            evts[ne++] = { nl_abs_day_num(y, m1, d), y, m1, d, 1u };
        }
    }

    // Sort chronologically
    for (int i = 1; i < ne; ++i) {
        SeniorEvt key = evts[i];
        int j = i - 1;
        while (j >= 0 && key.abs_d < evts[j].abs_d) { evts[j + 1] = evts[j]; --j; }
        evts[j + 1] = key;
    }
    r.total_dates_checked = ne;

    // Pairwise rest & same-day check across ALL senior dates
    for (int i = 1; i < ne; ++i) {
        int gap = evts[i].abs_d - evts[i - 1].abs_d;
        if (gap == 0) ++r.same_day_collisions;
        if (gap < 3) ++r.under_3day_rest_violations;
        if (gap < r.min_senior_rest_days) r.min_senior_rest_days = gap;
    }

    // Check EVERY date against UEFA Club dates (UCL/UEL/UECL-36) and Big-5 domestic June end (May 27)
    struct ClubRange { int m1, d_lo, d_hi; };
    static const ClubRange kUefaClubWindows[] = {
        { 7,  9, 31 }, { 8,  1, 29 }, // Q1..PO (ends Aug 29)
        { 9, 17, 18 }, { 9, 26, 26 }, // LP MD1
        { 10, 1,  3 }, { 10, 22, 24 }, // LP MD2, MD3
        { 11, 5,  7 }, { 11, 26, 28 }, // LP MD4, MD5
        { 12, 10, 19 },                // LP MD6
        { 1, 21, 30 },                 // LP MD7, MD8
        { 2, 11, 20 },                 // KO Play-offs
        { 3,  4, 13 },                 // R16
        { 4,  8, 17 }, { 4, 29, 30 },  // QF, SF L1
        { 5,  1,  8 }, { 5, 21, 31 },  // SF L2, Finals (UEL May 21, UECL May 28, UCL May 31)
    };
    for (int i = 0; i < ne; ++i) {
        for (const auto& cw : kUefaClubWindows) {
            if (evts[i].m1 == cw.m1 && evts[i].d >= cw.d_lo && evts[i].d <= cw.d_hi) {
                ++r.uefa_club_collisions;
            }
        }
        // Check NL June dates vs Big-5 (must be >= Jun 01) AND vs Euro U-21 Finals (Jun 11..28)
        if (evts[i].kind == 0u && evts[i].m1 == 6) {
            if (evts[i].d < 1) ++r.big5_june_collisions;
            if (evts[i].d >= 11 && evts[i].d <= 28) ++r.u21_finals_overlaps;
        }
        // Check WC-48 (2026 Jun 11..Jul 19) & Euro-28 (2028 Jun 14..Jul 14) have 0 overlap
        if ((evts[i].y == 2026 || evts[i].y == 2028) && evts[i].m1 == 6 && evts[i].d >= 11) {
            ++r.same_day_collisions;
        }
    }

    // Verify Euro U-21 Qualifying (150784) pairing via youth_pick_u21q_senior_uid_pure for 2025, 2027, 2029!
    if (youth_pick_u21q_senior_uid_pure(2025u, 2022u, false, 2024u, true) != MF_UID_WC_QUAL_EUR) ++r.u21_qual_pair_failures;
    if (youth_pick_u21q_senior_uid_pure(2027u, 2026u, true,  2024u, false) != MF_UID_EURO_QUAL)   ++r.u21_qual_pair_failures;
    if (youth_pick_u21q_senior_uid_pure(2029u, 2026u, false, 2028u, true) != MF_UID_WC_QUAL_EUR) ++r.u21_qual_pair_failures;

    return r;
}

// =============================================================================
// 5. Runtime RU/EN Stage Names & Competition Rename ("UEFA Nations League")
// =============================================================================
struct NlStageNameEntry {
    int32_t        uid;
    const wchar_t* en_long;
    const wchar_t* en_short;
    const wchar_t* ru_long;
    const wchar_t* ru_short;
};

static constexpr int NL_STAGE_NAME_COUNT = 6;
static const NlStageNameEntry kNlStageNames[NL_STAGE_NAME_COUNT] = {
    { NL_STAGE_ID_LEAGUE_A, L"League A",                    L"League A",  L"\x041B\x0438\x0433\x0430 A",                                     L"\x041B\x0438\x0433\x0430 A" },
    { NL_STAGE_ID_LEAGUE_B, L"League B",                    L"League B",  L"\x041B\x0438\x0433\x0430 B",                                     L"\x041B\x0438\x0433\x0430 B" },
    { NL_STAGE_ID_LEAGUE_C, L"League C",                    L"League C",  L"\x041B\x0438\x0433\x0430 C",                                     L"\x041B\x0438\x0433\x0430 C" },
    { NL_STAGE_ID_LEAGUE_D, L"League D",                    L"League D",  L"\x041B\x0438\x0433\x0430 D",                                     L"\x041B\x0438\x0433\x0430 D" },
    { NL_STAGE_ID_QF_PO,    L"Quarter-Finals & Play-Offs",  L"QF & PO",   L"\x0427\x0435\x0442\x0432\x0435\x0440\x0442\x044C\x0444\x0438\x043D\x0430\x043B\x044B \x0438 \x0441\x0442\x044B\x043A\x0438", L"1/4 \x0438 \x0441\x0442\x044B\x043A\x0438" },
    { NL_STAGE_ID_FINALS,   L"Finals",                      L"Finals",    L"\x0424\x0438\x043D\x0430\x043B\x044C\x043D\x044B\x0439 \x0442\x0443\x0440\x043D\x0438\x0440", L"\x0424\x0438\x043D\x0430\x043B" },
};

alignas(4) static StaticSiString     g_nl_ui_str[3 + NL_STAGE_NAME_COUNT * 2]   = {};
alignas(4) static StaticSiStringData g_nl_ui_sdata[3 + NL_STAGE_NAME_COUNT * 2] = {};
static bool                          g_nl_ui_str_init = false;
static bool                          g_nl_ui_str_is_ru = false;

alignas(4) static const wchar_t kNlCompNameLong[]  = L"UEFA Nations League";
alignas(4) static const wchar_t kNlCompNameShort[] = L"Nations League";
alignas(4) static const wchar_t kNlCompName3Let[]  = L"UNL";

static inline int nl_find_stage_name_idx(int32_t uid) {
    for (int i = 0; i < NL_STAGE_NAME_COUNT; ++i) {
        if (kNlStageNames[i].uid == uid) return i;
    }
    return -1;
}

static void nl_init_static_ui_strings(bool is_ru) {
    if (g_nl_ui_str_init && g_nl_ui_str_is_ru == is_ru) return;
    auto set_one = [](int slot, const wchar_t* ws) {
        uint16_t len = static_cast<uint16_t>(wcslen(ws));
        g_nl_ui_sdata[slot].ref_cnt  = 0xFFFFu;
        g_nl_ui_sdata[slot].pool_idx = 0u;
        g_nl_ui_sdata[slot].len      = len;
        g_nl_ui_sdata[slot].cap      = static_cast<uint16_t>(len + 1u);
        g_nl_ui_sdata[slot].wbuf     = ws;
        g_nl_ui_str[slot].vtbl0      = static_cast<uint32_t>(VA_SI_STR_VTBL0);
        g_nl_ui_str[slot].vtbl4      = static_cast<uint32_t>(VA_SI_STR_VTBL4);
        g_nl_ui_str[slot].data       = &g_nl_ui_sdata[slot];
        g_nl_ui_str[slot].pad        = 0u;
    };
    set_one(0, kNlCompNameLong);
    set_one(1, kNlCompNameShort);
    set_one(2, kNlCompName3Let);
    for (int i = 0; i < NL_STAGE_NAME_COUNT; ++i) {
        set_one(3 + i * 2 + 0, is_ru ? kNlStageNames[i].ru_long  : kNlStageNames[i].en_long);
        set_one(3 + i * 2 + 1, is_ru ? kNlStageNames[i].ru_short : kNlStageNames[i].en_short);
    }
    g_nl_ui_str_init  = true;
    g_nl_ui_str_is_ru = is_ru;
}

static inline bool nl_patch_single_stage_name_if_active(void* st_obj, int32_t uid, bool is_ru) {
    if (!nl_is_active_for_year(nl_live_game_year()) || !is_plausible_ptr(st_obj)) return false;
    int idx = nl_find_stage_name_idx(uid);
    if (idx < 0) return false;
    nl_init_static_ui_strings(is_ru);
    auto assign_fn = reinterpret_cast<FmStrAssignFn>(VA_FM_STR_ASSIGN);
    uint8_t* sb = reinterpret_cast<uint8_t*>(st_obj);
    const wchar_t* wl = is_ru ? kNlStageNames[idx].ru_long  : kNlStageNames[idx].en_long;
    const wchar_t* ws = is_ru ? kNlStageNames[idx].ru_short : kNlStageNames[idx].en_short;
    int base = 3 + idx * 2;
    bool mod = false;
    if (!fm_str_equals_wstr(sb + 0x1C, wl)) { assign_fn(sb + 0x1C, &g_nl_ui_str[base + 0]); mod = true; }
    if (!fm_str_equals_wstr(sb + 0x2C, ws)) { assign_fn(sb + 0x2C, &g_nl_ui_str[base + 1]); mod = true; }
    if (!fm_str_equals_wstr(sb + 0x3C, wl)) { assign_fn(sb + 0x3C, &g_nl_ui_str[base + 0]); mod = true; }
    return mod;
}

static inline bool nl_should_apply_early_branding_pure(bool nl_active, bool deferred) {
    return nl_active && !deferred;
}

static void __cdecl nl_apply_runtime_branding_inner(void* /*arg*/) {
    if (!nl_should_apply_early_branding_pure(nl_is_active_for_year(nl_live_game_year()), g_nl_state.deferred_until_next_cycle)) return;
    bool is_ru = mf_v02_detect_is_russian_live();
    nl_init_static_ui_strings(is_ru);
    auto assign_fn  = reinterpret_cast<FmStrAssignFn>(VA_FM_STR_ASSIGN);
    auto changed_fn = reinterpret_cast<DbOnNameChangedFn>(VA_DB_ON_NAME_CHANGED);

    // 1. Runtime-rename COMP(131306) -> "UEFA Nations League" & map continent (+0x54) -> UEFA (3)
    DbTable* comp_db = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
    if (is_plausible_ptr(comp_db)) {
        void* nl_comp = hook_find_by_uid(comp_db, nullptr, NL_HOST_COMP_UID);
        if (is_plausible_ptr(nl_comp)) {
            uint8_t* cb = reinterpret_cast<uint8_t*>(nl_comp);
            bool mod = false;
            if (!fm_str_equals_wstr(cb + 0x34, kNlCompNameLong))  { assign_fn(cb + 0x34, &g_nl_ui_str[0]); mod = true; }
            if (!fm_str_equals_wstr(cb + 0x24, kNlCompNameShort)) { assign_fn(cb + 0x24, &g_nl_ui_str[1]); mod = true; }
            if (!fm_str_equals_wstr(cb + 0x44, kNlCompName3Let))  { assign_fn(cb + 0x44, &g_nl_ui_str[2]); mod = true; }
            // Point COMP+0x54 (continent*) -> UEFA (cont_uid=3) so Nations League displays cleanly under Europe!
            DbTable* cont_db = *reinterpret_cast<DbTable**>(VA_NL_CONT_DB_TABLE);
            if (is_plausible_ptr(cont_db)) {
                void* uefa_cont = hook_find_by_uid(cont_db, nullptr, MF_CONT_UEFA);
                if (is_plausible_ptr(uefa_cont) && *reinterpret_cast<void**>(cb + 0x54) != uefa_cont) {
                    *reinterpret_cast<void**>(cb + 0x54) = uefa_cont;
                    mod = true;
                }
            }
            // Configure 2-year even-year cycle fields (Sep yr+0 -> Jun yr+1, setup_doy=Aug 1, setup_yr_off=0)
            // Aug 1 initializes Cycle 1 (Aug 2024) and Cycle 2 (Aug 2026) cleanly AFTER World Cup (Jun-Jul) and 35d BEFORE MD1 (Sep 5)!
            cb[0xA9] = 2u;
            *reinterpret_cast<uint16_t*>(cb + 0xAA) = 2000u;
            cb[0x85] = 8u; // Sep (safe for Jun/Jul/Aug New Game starts; matches WC_EUR/EURO_Q!)
            cb[0x86] = 0u;
            cb[0x87] = 5u; // Jun
            cb[0x88] = 1u; // yr+1
            *reinterpret_cast<uint16_t*>(cb + 0xB4) = mf_gregorian_doy0(2000, 8, 1);
            cb[0xB6] = 0u; // setup_yr_off = 0 (Aug 2024 / Aug 2026 / Aug 2028 — NEVER yr-1 and NEVER during June WC!)
            if (mod) changed_fn(reinterpret_cast<void*>(VA_DATABASE_INST), nl_comp);
        }

        // Shift WC-48 (1301385) and Euro-24/28 (1301388) draw setup_doy (+0xB4) -> Apr 10 AND setup_yr_off (+0xB6) -> 0
        // so WC-48 2026 draws on Apr 10/11, 2026 (AFTER Mar 25, 2026 UEFA PO — NEVER Apr 2025!)
        for (int32_t fuid : { MF_UID_WORLD_CUP, MF_UID_EURO_CHAMP }) {
            void* fc = hook_find_by_uid(comp_db, nullptr, fuid);
            if (is_plausible_ptr(fc)) {
                uint8_t* fcb = reinterpret_cast<uint8_t*>(fc);
                *reinterpret_cast<uint16_t*>(fcb + 0xB4) = mf_gregorian_doy0(2000, 4, 10);
                fcb[0xB6] = 0u;
            }
        }
    }

    // 2. Patch all 6 distinct Nations League STAGE_NAME records
    void* stage_db = *reinterpret_cast<void* const*>(VA_STAGE_NAME_DB_TABLE);
    if (is_plausible_ptr(stage_db)) {
        using StageFindFn = void* (__thiscall*)(void* db, int32_t uid);
        auto stage_find = reinterpret_cast<StageFindFn>(VA_STAGE_NAME_FIND_BY_UID);
        for (int i = 0; i < NL_STAGE_NAME_COUNT; ++i) {
            nl_patch_single_stage_name_if_active(stage_find(stage_db, kNlStageNames[i].uid), kNlStageNames[i].uid, is_ru);
        }
    }
}

// =============================================================================
// 6. Pure Helpers for Crash Rescue, Stage 4 Dates, Table Zones & History Filter
// =============================================================================

// 6A. PRIORITY #0: Match Engine Set-Piece Taker Rescue (Fixes 0xC0000005 @ 0x0091C4D0!)
// Root cause verified from crash_newgame.log / crash_minidump.dmp (tid=6116):
//   0x009048C1 calls 0x00947290(team, arg1=0, arg2=1), which returns NULL when
//   tactical filters/injuries/GK exclusions eliminate candidates and [MATCH_SIM+0xC]!=0
//   skips the arg2=0 retry at 0x00947E6A. Six callers (0x009048C1->0x00904955,
//   0x00904ACA, 0x00904DE2, 0x00905107, 0x00906249, 0x0092F875) omit NULL checks and
//   call 0x0091C4D0(ECX=NULL) -> mov eax, [ecx+0x68] -> ACCESS_VIOLATION @ 0x00000068!
static inline void* nl_rescue_set_piece_taker_pure(void* match_team) {
    if (!is_plausible_ptr(match_team)) return nullptr;
    const uint8_t* tb = reinterpret_cast<const uint8_t*>(match_team);
    uint8_t cnt = tb[0x614];
    if (cnt > 23u) cnt = 23u;
    void* const* players = reinterpret_cast<void* const*>(tb + 0x5B8);

    void* best_onpitch_outfield = nullptr;
    void* best_onpitch_any      = nullptr;
    void* best_valid_person     = nullptr;
    void* best_any_nonnull      = nullptr;

    for (uint8_t i = 0u; i < cnt; ++i) {
        void* p = players[i];
        if (!is_plausible_ptr(p)) continue;
        if (!best_any_nonnull) best_any_nonnull = p;
        const uint8_t* pb = reinterpret_cast<const uint8_t*>(p);
        uint32_t person_ptr = *reinterpret_cast<const uint32_t*>(pb + 0x868);
        if (person_ptr == 0u) continue;
        if (!best_valid_person) best_valid_person = p;
        if (pb[0xA7C] != 1u) continue; // not currently on pitch
        if (!best_onpitch_any) best_onpitch_any = p;
        if ((pb[0x982] & 1u) == 0u && !best_onpitch_outfield) {
            best_onpitch_outfield = p;
            break; // Tier 1 found: active on-pitch outfield player
        }
    }
    if (best_onpitch_outfield) return best_onpitch_outfield;
    if (best_onpitch_any)      return best_onpitch_any;
    if (best_valid_person)     return best_valid_person;
    return best_any_nonnull;
}

// 6B. FIX 1: Stage 4 Two-Legged QF & Pro/Rel PO Schedule Spec (Zero Same-Day Legs!)
struct NlStage4RoundSchedule {
    uint16_t leg1_year;
    uint8_t  leg1_month1;       // 3 = March
    uint8_t  leg1_day;          // 20
    uint16_t leg1_hhmm;         // 1945
    uint8_t  dow_arg;           // 0 = exact calendar date (verified @ 0x00C586A6)
    uint8_t  use_cur_date_flag; // 0 = use explicit date (NEVER 1!)
    uint16_t leg2_offset_days;  // 3 (written to cb+0x36!)
    uint16_t leg2_hhmm;         // 1945 (written to cb+0x38!)
    uint16_t leg2_year;
    uint8_t  leg2_month1;       // 3 = March
    uint8_t  leg2_day;          // 23
    int      leg_gap_days;      // exact leg2 - leg1 in days (>= 3)
};

static inline NlStage4RoundSchedule nl_stage4_round_schedule_pure(uint16_t cycle_year) {
    NlStage4RoundSchedule s{};
    uint16_t oy          = static_cast<uint16_t>(cycle_year + 1u);
    s.leg1_year          = oy;
    s.leg1_month1        = 3u;
    s.leg1_day           = 20u;
    s.leg1_hhmm          = 1945u;
    s.dow_arg            = 0u;
    s.use_cur_date_flag  = 0u;
    s.leg2_offset_days   = 3u;
    s.leg2_hhmm          = 1945u;
    s.leg2_year          = oy;
    s.leg2_month1        = 3u;
    s.leg2_day           = 23u;
    int a1 = nl_abs_day_num(s.leg1_year, s.leg1_month1, s.leg1_day);
    int a2 = nl_abs_day_num(s.leg2_year, s.leg2_month1, s.leg2_day);
    s.leg_gap_days = a2 - a1;
    return s;
}

// 6B-2. Binary-Verified CUP_ROUND_SETTINGS Tie-Breaker Spec (Zero Replays EVER!)
// Verified directly from VA_CS_CTOR (0x00B49AB0), CUP_STAGE::init_fixture_rules (0x00B430C0..0x00B4315F),
// CUP_STAGE::on_match_result (0x00B48630..0x00B48DF0), CUP_STAGE::update_leg2_rules (0x00B4B610..0x00B4B6EF),
// UCL KO (0x00B6AC38), and CONFED Stage 1 (0x00C34B9D):
//   * cb+0x20 (uint16_t) = draw flags (0x0004 = fixed bracket, NOT extra-time rules!)
//   * cb+0x22 (uint16_t) = Leg 1 / Single-Leg fixture+0x6C tie-breaker (0x0000 for 2-leg L1; 0x0003 = ET+Pens for 1-leg)
//   * cb+0x2E (uint16_t) = Leg 2 (and 1st Replay) fixture+0x6C tie-breaker (0x0003 = ET+Pens, NO away goals, 0 replays!)
//   * cb+0x30 (uint16_t) = 2nd Replay fixture+0x6C tie-breaker (0x0003 defensive fallback)
// Previously leaving cb+0x2E == 0 on Stage 4 caused tied 2nd legs (e.g. NED-CZE 3:3, SWE-POL 2:2) to spawn
// Replay 1 (+7d) and Replay 2 (+3d), hitting 0x00B48667 (cmp al, 3; jge abort) which deadlocked Stage 4 forever
// and blocked Stage 5 June Final Four from ever spawning!
static constexpr uint16_t NL_CUP_DRAW_FIXED_BRACKET = 0x0004u;
static constexpr uint16_t NL_CUP_TIEBREAK_NONE      = 0x0000u;
static constexpr uint16_t NL_CUP_TIEBREAK_ET_PENS   = 0x0003u; // Extra Time + Penalties (NO away goals, NO replays!)

struct NlCupTiebreakSpec {
    uint16_t draw_flags_20;   // cb+0x20
    uint16_t leg1_flags_22;   // cb+0x22
    uint16_t leg2_flags_2e;   // cb+0x2E (CRITICAL for 2-legged ties!)
    uint16_t replay_flags_30; // cb+0x30 (defensive ET+Pens)
    uint8_t  venue_type_32;   // cb[0x32] (1 = Home stadium; safe non-NULL for all UEFA nations)
    uint8_t  replay_flag_33;  // cb[0x33] (0 = no replay)
    uint8_t  legs_34;         // cb[0x34] (2 for Stage 4, 1 for Stage 5)
    bool     replays_allowed; // MUST be false for both Stage 4 and Stage 5!
};

static inline NlCupTiebreakSpec nl_stage4_tiebreak_spec_pure() {
    return NlCupTiebreakSpec{
        NL_CUP_DRAW_FIXED_BRACKET,
        NL_CUP_TIEBREAK_NONE,    // Leg 1: regular 90 min
        NL_CUP_TIEBREAK_ET_PENS, // Leg 2: Extra Time + Penalties on aggregate tie (0 replays!)
        NL_CUP_TIEBREAK_ET_PENS, // Defensive fallback
        1u,                      // Home & Away national stadiums
        0u,                      // No replay mode
        2u,                      // Two legs
        false                    // Replays strictly forbidden
    };
}

// Pure deterministic single-host selector for UEFA Nations League Final Four (Stage 5):
// Picks ONE valid host nation strictly from the 4 League A QF winners, avoiding back-to-back repeat hosts
// whenever at least one other finalist is available (matching real UEFA Nations League Finals hosting!).
static inline int32_t nl_select_finals_host_pure(const int32_t qf_winners[4],
                                                 uint16_t cycle_year,
                                                 int32_t prev_host_uid) {
    if (!qf_winners) return 0;
    int32_t valid[4] = {};
    int nv = 0;
    for (int i = 0; i < 4; ++i) {
        if (qf_winners[i] > 0) {
            bool dup = false;
            for (int k = 0; k < nv; ++k) if (valid[k] == qf_winners[i]) { dup = true; break; }
            if (!dup) valid[nv++] = qf_winners[i];
        }
    }
    if (nv == 0) return 0;
    if (nv == 1) return valid[0];
    int32_t fresh[4] = {};
    int nf = 0;
    for (int i = 0; i < nv; ++i) {
        if (valid[i] != prev_host_uid) fresh[nf++] = valid[i];
    }
    const int32_t* pool = (nf > 0) ? fresh : valid;
    int np = (nf > 0) ? nf : nv;
    uint32_t h = (static_cast<uint32_t>(cycle_year) * 2654435761u) ^
                 static_cast<uint32_t>(pool[0] * 131u) ^
                 static_cast<uint32_t>(pool[np - 1] * 17u);
    return pool[h % static_cast<uint32_t>(np)];
}

static inline NlCupTiebreakSpec nl_stage5_tiebreak_spec_pure() {
    return NlCupTiebreakSpec{
        NL_CUP_DRAW_FIXED_BRACKET,
        NL_CUP_TIEBREAK_ET_PENS, // Single-leg SF / 3rd Place / Final: Extra Time + Penalties (0 replays!)
        NL_CUP_TIEBREAK_ET_PENS, // Defensive fallback
        NL_CUP_TIEBREAK_ET_PENS, // Defensive fallback
        1u,                      // Safe non-NULL fallback; hook_mh_assign_stadium routes ALL 4 matches to single chosen host nation!
        0u,                      // No replay mode
        1u,                      // Single leg
        false                    // Replays strictly forbidden
    };
}

// Stage 5 Finals Schedule Spec (Exact Gregorian odd-year Jun 04 SF / Jun 08 3rd & Final, 0 weekday drift!)
struct NlStage5FinalsSchedule {
    uint16_t base_year;    // cycle_year (2024, 2026, 2028...) passed to VA_CS_CTOR!
    uint16_t finals_year;  // cycle_year + 1 (2025, 2027, 2029...) passed to VA_CS_SET_ROUND_DATE!
    uint8_t  sf_month1;    // 6 = June
    uint8_t  sf_day;       // 4
    uint16_t sf_hhmm;      // 1945
    uint8_t  p3_month1;    // 6 = June
    uint8_t  p3_day;       // 8
    uint16_t p3_hhmm;      // 1700
    uint8_t  fin_month1;   // 6 = June
    uint8_t  fin_day;      // 8
    uint16_t fin_hhmm;     // 1945
    int      sf_to_fin_gap;// exact 4 days rest
};

static inline NlStage5FinalsSchedule nl_stage5_finals_schedule_pure(uint16_t cycle_year) {
    NlStage5FinalsSchedule s{};
    uint16_t oy     = static_cast<uint16_t>(cycle_year + 1u);
    s.base_year     = cycle_year;
    s.finals_year   = oy;
    s.sf_month1     = 6u; s.sf_day  = 4u; s.sf_hhmm  = 1945u;
    s.p3_month1     = 6u; s.p3_day  = 8u; s.p3_hhmm  = 1700u;
    s.fin_month1    = 6u; s.fin_day = 8u; s.fin_hhmm = 1945u;
    s.sf_to_fin_gap = nl_abs_day_num(oy, s.fin_month1, s.fin_day) - nl_abs_day_num(oy, s.sf_month1, s.sf_day);
    return s;
}

// 6C. FIX 2: Group Table Qualification / Play-Off / Relegation Shading & Legend Spec
// Binary-verified against 0x00B074C0 (LEAGUE_STAGE::get_position_zone) and
// 0x00B111E2..0x00B11395 (bottom legend / "Подвал" emitter -> 0x00B6D2D0):
//   - lss+0x0C = 0x0004 (Qualification bit -> Top lss[0x11] rows get Zone 5 GREEN +
//     mode=5 legend "Qualified for <STAGE_NAME>" / "Выход в <STAGE_NAME>")
//   - lss[0x12] > 0 -> Zone 2 YELLOW + mode=2 legend (0x15 Play-Off / Плей-офф)
//   - lss[0x13] > 0 -> Zone 3 YELLOW + mode=3 legend (0x6F Relegation Play-Off / Стыковые матчи)
//   - lss[0x14] > 0 -> Zone 4 RED    + 0x00B0FEB0 type=2 rule ("Relegation" / "Вылет")
struct NlLeagueZoneSpec {
    uint16_t lss_flags_0c;      // 0x0004 (Qualification flag, NOT grp_sz!)
    uint8_t  top_green_cnt;     // lss[0x11]
    uint8_t  promo_po_cnt;      // lss[0x12]
    uint8_t  releg_po_cnt;      // lss[0x13]
    uint8_t  releg_cnt;         // lss[0x14]
    uint8_t  green_stage_id;    // mode=5 stage name UID
    uint8_t  promo_po_stage_id; // mode=2 stage name UID (0 if unused)
    uint8_t  releg_po_stage_id; // mode=3 stage name UID (0 if unused)
    bool     add_releg_rule;    // calls 0x00B0FEB0(lss, 131306, 1, 0)
    uint8_t  col_codes[4];      // 0x00B08C00 per-row highlight codes
};

static inline NlLeagueZoneSpec nl_get_league_zone_spec_pure(uint8_t stg_idx) {
    NlLeagueZoneSpec z{};
    z.lss_flags_0c = 0x0004u;
    if (stg_idx == NL_STAGE_IDX_A) {
        // League A: Pos 1-2 = Quarter-Finals (green), Pos 3 = Play-Offs (yellow), Pos 4 = Relegation (red)
        z.top_green_cnt     = 2u;
        z.promo_po_cnt      = 0u;
        z.releg_po_cnt      = 1u;
        z.releg_cnt         = 1u;
        z.green_stage_id    = 0x11u; // Native Quarter Final / Четвертьфинал
        z.promo_po_stage_id = 0u;
        z.releg_po_stage_id = 0x6Fu; // Native Relegation Playoff / Стыковые матчи
        z.add_releg_rule    = true;
        z.col_codes[0] = 5u; z.col_codes[1] = 5u; z.col_codes[2] = 6u; z.col_codes[3] = 7u;
    } else if (stg_idx == NL_STAGE_IDX_B) {
        // League B: Pos 1 = Promotion to League A (green), Pos 2-3 = Play-Offs (yellow), Pos 4 = Relegation (red)
        z.top_green_cnt     = 1u;
        z.promo_po_cnt      = 1u;
        z.releg_po_cnt      = 1u;
        z.releg_cnt         = 1u;
        z.green_stage_id    = NL_STAGE_ID_LEAGUE_A; // League A / Лига A
        z.promo_po_stage_id = 0x15u;                // Native Playoff / Плей-офф
        z.releg_po_stage_id = 0x6Fu;                // Native Relegation Playoff / Стыковые матчи
        z.add_releg_rule    = true;
        z.col_codes[0] = 5u; z.col_codes[1] = 6u; z.col_codes[2] = 6u; z.col_codes[3] = 7u;
    } else if (stg_idx == NL_STAGE_IDX_C) {
        // League C: Pos 1 = Promotion to League B (green), Pos 2 = Play-Offs (yellow), Pos 3 = safe, Pos 4 = Relegation (red)
        z.top_green_cnt     = 1u;
        z.promo_po_cnt      = 1u;
        z.releg_po_cnt      = 0u;
        z.releg_cnt         = 1u;
        z.green_stage_id    = NL_STAGE_ID_LEAGUE_B; // League B / Лига B
        z.promo_po_stage_id = 0x15u;
        z.releg_po_stage_id = 0u;
        z.add_releg_rule    = true;
        z.col_codes[0] = 5u; z.col_codes[1] = 6u; z.col_codes[2] = 0u; z.col_codes[3] = 7u;
    } else {
        // League D: Pos 1 = Promotion to League C (green), Pos 2 = C-D Play-Offs (yellow), Pos 3(-4) = safe
        z.top_green_cnt     = 1u;
        z.promo_po_cnt      = 1u;
        z.releg_po_cnt      = 0u;
        z.releg_cnt         = 0u;
        z.green_stage_id    = NL_STAGE_ID_LEAGUE_C; // League C / Лига C
        z.promo_po_stage_id = 0x15u;
        z.releg_po_stage_id = 0u;
        z.add_releg_rule    = false;
        z.col_codes[0] = 5u; z.col_codes[1] = 6u; z.col_codes[2] = 0u; z.col_codes[3] = 0u;
    }
    return z;
}

// Exact software mirror of FM 2006's LEAGUE_STAGE::get_position_zone (0x00B074C0)
// Returns: 5=Green Qualify, 2=Yellow Promo PO, 3=Yellow Releg PO, 4=Red Relegation, 6=Plain
static inline int8_t nl_eval_lss_position_zone_pure(const NlLeagueZoneSpec& z, uint8_t grp_sz, uint8_t pos_0based) {
    if (pos_0based == 0u && (z.lss_flags_0c & 1u)) return -1;
    if (pos_0based < z.top_green_cnt) {
        if (z.lss_flags_0c & 2u) return 1;
        if (z.lss_flags_0c & 4u) return 5;
        return 6;
    }
    if (pos_0based < static_cast<uint8_t>(z.top_green_cnt + z.promo_po_cnt)) return 2;
    int n = static_cast<int>(grp_sz);
    int p = static_cast<int>(pos_0based);
    if (p >= n - static_cast<int>(z.releg_cnt)) return 4;
    if (p >= n - static_cast<int>(z.releg_cnt) - static_cast<int>(z.releg_po_cnt)) return 3;
    return 6;
}

// 6D. FIX 3: Past Winners History Filter (Read-Only UI Filter on 0x00AFDB70)
// Exact binary layout verified from 0x00AFD050, 0x00AFDB70, and 0x007A6660:
struct NlCompHistNode {
    void*           rec;  // +0x00: COMP_HISTORY* (uint16_t year at +0x20)
    NlCompHistNode* next; // +0x04
    NlCompHistNode* prev; // +0x08
};

struct NlCompHistList {
    uint16_t        count; // +0x00
    uint16_t        pad;   // +0x02
    NlCompHistNode* head;  // +0x04
    NlCompHistNode* tail;  // +0x08
    NlCompHistNode* cur;   // +0x0C
};

static constexpr uint16_t NL_HISTORY_MIN_KEEP_YEAR = 2018u; // Hides 1992..2017 Confed Cup rows

static inline int nl_filter_comp_history_list_pure(
    NlCompHistList* list,
    uint16_t min_keep_year,
    void (*destroy_rec_fn)(void*),
    void (*free_node_fn)(void*)) {
    if (!list) return 0;
    int removed = 0;
    NlCompHistNode* node = list->head;
    while (node) {
        NlCompHistNode* nxt = node->next;
        bool drop = false;
        if (node->rec) {
            uint16_t yr = *reinterpret_cast<const uint16_t*>(reinterpret_cast<const uint8_t*>(node->rec) + 0x20);
            if (yr < min_keep_year) drop = true;
        }
        if (drop) {
            if (node->prev) node->prev->next = node->next;
            else            list->head       = node->next;
            if (node->next) node->next->prev = node->prev;
            else            list->tail       = node->prev;
            if (list->cur == node) list->cur = node->next ? node->next : node->prev;
            if (list->count > 0u) --list->count;
            if (node->rec && destroy_rec_fn) destroy_rec_fn(node->rec);
            if (free_node_fn) free_node_fn(node);
            ++removed;
        }
        node = nxt;
    }
    return removed;
}

// 6E-0. Pure Cycle Transition & Round-Robin Math Helpers (Binary-Verified against 0x00C46370 & 0x00AD3A48)
// Mirror of FM 2006 ROUND_ROBIN_TABLE::build (0x00C46378..0x00C4638D):
//   Odd grp_sz (e.g. 3 teams in League D) adds a virtual BYE slot -> width = 4!
//   Therefore a double round-robin (rounds=2) requires 2 * (width - 1) = 6 matchday dates
//   for BOTH 4-team AND 3-team groups (giving only 4 dates drops 2 matches & deadlocks Stage 3 forever!).
static inline uint8_t nl_required_matchdays_pure(uint8_t grp_sz, uint8_t rounds) {
    if (grp_sz < 2u || rounds == 0u) return 0u;
    uint8_t width = (grp_sz & 1u) ? static_cast<uint8_t>(grp_sz + 1u) : grp_sz;
    return static_cast<uint8_t>(rounds * (width - 1u));
}

// Mirror of RULE_GROUP setup date evaluation (0x00AD0D32..0x00AD0D49 & 0x00AD3A48..0x00AD3A74)
struct NlSetupDateEval {
    uint16_t setup_year;
    uint16_t setup_doy;
};

static inline NlSetupDateEval nl_compute_setup_date_pure(uint16_t comp_year, uint16_t setup_doy, int8_t setup_yr_off) {
    NlSetupDateEval r{};
    r.setup_year = static_cast<uint16_t>(static_cast<int32_t>(comp_year) + static_cast<int32_t>(setup_yr_off));
    r.setup_doy  = setup_doy;
    return r;
}

// Mirror of ACTUAL_COMP::advance_year (0x00AC2E04: skips cycle if start_date < cur_date + 8 days)
static inline uint16_t nl_advance_cycle_year_pure(uint16_t base_yr, uint8_t step, uint8_t start_mon0,
                                                  uint16_t cur_yr, uint8_t cur_mon1, uint8_t cur_day) {
    if (step == 0u) return base_yr;
    int32_t cur_abs_plus8 = nl_abs_day_num(cur_yr, cur_mon1, cur_day) + 8;
    uint16_t yr = base_yr;
    while (yr < 2100u) {
        int32_t start_abs = nl_abs_day_num(yr, static_cast<int>(start_mon0) + 1, 1);
        if (start_abs >= cur_abs_plus8) return yr;
        yr = static_cast<uint16_t>(yr + step);
    }
    return yr;
}

// =============================================================================
// 6E. Native Engine Stage Settings Builders (Stages 0..5)
// =============================================================================
static inline void* nl_build_league_group_stage_settings(void* comp, uint8_t stg_idx, uint8_t d_count) {
    using GameNewFn      = void* (__cdecl*)(uint32_t);
    using GsCtorFn       = void* (__thiscall*)(void*);
    using LssCtorFn      = void* (__thiscall*)(void*);
    using LsBuilderCtor  = void  (__thiscall*)(void*, uint16_t, void*, void*);
    using LsBuilderDtor  = void  (__thiscall*)(void*);
    using LsSetDiscFn    = void  (__thiscall*)(void*, const uint8_t*, const uint8_t*, const uint8_t*);
    using LsAddCondFn    = void  (__thiscall*)(void*, uint32_t, const void*);
    using LsAddRelegFn   = void  (__thiscall*)(void*, int32_t, uint8_t, uint8_t);
    using LsSetDrawFn    = void  (__thiscall*)(void*, uint8_t, uint16_t, uint8_t);
    using LsAddDateFn    = void  (__thiscall*)(void*, uint8_t, uint8_t, uint16_t, uint16_t, uint8_t, uint8_t);
    using SetStageNameFn = void  (__thiscall*)(void*, uint8_t);
    using GsAddGrpFn     = void  (__thiscall*)(void*, int32_t, void*);

    auto gnew = reinterpret_cast<GameNewFn>(VA_GAME_NEW);
    void* gss_mem = gnew(0x24u);
    if (!gss_mem) return nullptr;
    uint8_t* gss = reinterpret_cast<uint8_t*>(reinterpret_cast<GsCtorFn>(VA_MF_GS_SETTINGS_CTOR)(gss_mem));
    if (!gss) return nullptr;

    uint8_t n_groups = (stg_idx == NL_STAGE_IDX_D) ? 2u : 4u;
    uint8_t stg_name = (stg_idx == 0u) ? NL_STAGE_ID_LEAGUE_A
                     : (stg_idx == 1u) ? NL_STAGE_ID_LEAGUE_B
                     : (stg_idx == 2u) ? NL_STAGE_ID_LEAGUE_C
                     :                   NL_STAGE_ID_LEAGUE_D;

    gss[0x08] = n_groups;
    gss[0x09] = 0u;
    *reinterpret_cast<uint16_t*>(gss + 0x0A) = 0x0004u; // international group stage flag
    reinterpret_cast<SetStageNameFn>(VA_MF_GS_SET_STAGE_NAME)(gss, stg_name);

    const NlLeagueZoneSpec zspec = nl_get_league_zone_spec_pure(stg_idx);

    for (uint8_t g = 0u; g < n_groups; ++g) {
        uint8_t grp_sz = 4u;
        if (stg_idx == NL_STAGE_IDX_D) {
            grp_sz = (d_count == 7u && g == 0u) ? 4u : 3u;
        }
        void* lss_mem = gnew(0xA8u);
        if (!lss_mem) return nullptr;
        uint8_t* lss = reinterpret_cast<uint8_t*>(reinterpret_cast<LssCtorFn>(VA_LSS_CTOR)(lss_mem));
        if (!lss) return nullptr;
        uint8_t builder[0x60] = {};
        reinterpret_cast<LsBuilderCtor>(VA_LS_CTOR)(builder, 2000u, comp, lss);

        *reinterpret_cast<uint32_t*>(lss + 0x04) = 0u;
        *reinterpret_cast<uint16_t*>(lss + 0x08) = 0u;
        lss[0x0A] = 2u;      // double round-robin (home & away: 6 MDs for 4-team, 4 MDs for 3-team)
        lss[0x0B] = grp_sz;
        *reinterpret_cast<uint16_t*>(lss + 0x0C) = zspec.lss_flags_0c; // 0x0004 Qualification shading/legend flag!
        lss[0x11] = zspec.top_green_cnt;
        lss[0x12] = zspec.promo_po_cnt;
        lss[0x13] = zspec.releg_po_cnt;
        lss[0x14] = zspec.releg_cnt;
        lss[0x15] = 3u;
        lss[0x18] = 1u;
        lss[0x2C] = 9u;
        lss[0x2D] = 0u;
        lss[0x2E] = 0u;

        void* tb_arr = lss + 0x1C;
        void** tb_vt = *reinterpret_cast<void***>(tb_arr);
        using PushU8Fn = void (__thiscall*)(void*, uint8_t);
        auto tb_push = reinterpret_cast<PushU8Fn>(tb_vt[0]);
        tb_push(tb_arr, 3u); // Head-to-head (UEFA Nations League primary tiebreaker!)
        tb_push(tb_arr, 0u); // GD
        tb_push(tb_arr, 1u); // GF

        // FIX 2: Native per-row highlight colors + bottom legend ("Подвал") rules in lss+0x8C!
        reinterpret_cast<LsSetDiscFn>(VA_MF_LS_SET_RULE_ARR)(lss, zspec.col_codes, zspec.col_codes, zspec.col_codes);
        if (zspec.top_green_cnt > 0u && zspec.green_stage_id != 0u) {
            uint32_t qcond[4] = { 0x01117604u, 0x011175F8u, static_cast<uint32_t>(zspec.green_stage_id), 0xFFFFFFFFu };
            reinterpret_cast<LsAddCondFn>(VA_MF_LS_ADD_RULE_COND)(lss, 5u, qcond);
        }
        if (zspec.promo_po_cnt > 0u && zspec.promo_po_stage_id != 0u) {
            uint32_t pcond[4] = { 0x01117604u, 0x011175F8u, static_cast<uint32_t>(zspec.promo_po_stage_id), 0xFFFFFFFFu };
            reinterpret_cast<LsAddCondFn>(VA_MF_LS_ADD_RULE_COND)(lss, 2u, pcond);
        }
        if (zspec.releg_po_cnt > 0u && zspec.releg_po_stage_id != 0u) {
            uint32_t rcond[4] = { 0x01117604u, 0x011175F8u, static_cast<uint32_t>(zspec.releg_po_stage_id), 0xFFFFFFFFu };
            reinterpret_cast<LsAddCondFn>(VA_MF_LS_ADD_RULE_COND)(lss, 3u, rcond);
        }
        if (zspec.add_releg_rule && zspec.releg_cnt > 0u) {
            // Adds type=2 rule (0x00B0C770 -> 0x00B6D365): renders native Red row + "Relegation" / "Вылет" legend!
            reinterpret_cast<LsAddRelegFn>(VA_NL_LSS_ADD_RELEG_RULE)(lss, NL_HOST_COMP_UID, 1u, 0u);
        }

        reinterpret_cast<LsSetDrawFn>(VA_MF_LS_SET_DRAW_RULE)(builder, 0u, 1945u, 8u);

        // FIX 2026 #1: FM 2006 ROUND_ROBIN_TABLE (0x00C46370) pads odd grp_sz=3 to width=4 (virtual BYE),
        // so double round-robin strictly requires 2*(4-1) = 6 matchday dates for BOTH 4-team AND 3-team groups!
        // Passing only 4 dates dropped 2 of 6 League D matches, permanently deadlocking Stage 3 at done_mask=7!
        const int n_mds = static_cast<int>(nl_required_matchdays_pure(grp_sz, 2u));
        for (int m = 0; m < n_mds && m < NL_NUM_LEAGUE_DATES; ++m) {
            const auto& ds = kNlLeagueDates[m];
            reinterpret_cast<LsAddDateFn>(VA_MF_LS_ADD_MATCH_DATE)(
                builder, ds.day, ds.mon0, static_cast<uint16_t>(2000u + ds.yr_off),
                ds.hhmm, 0u /* exact calendar date! */, NL_LEAGUE_VENUE_TYPE /* 1u = Home Team National Stadium! */);
        }
        reinterpret_cast<GsAddGrpFn>(VA_MF_GS_ADD_GROUP)(gss, g, lss);
        reinterpret_cast<LsBuilderDtor>(VA_LS_DTOR_OFF8)(builder + 8);
    }
    return gss;
}

// Stage 4: 28 teams -> 14 two-legged ties (4 League A QF + 4 A/B PO + 4 B/C PO + 2 C/D PO) on odd-yr Mar 20 & Mar 23!
static inline void* nl_build_stage4_qf_po_settings(void* comp) {
    using GameNewFn     = void* (__cdecl*)(uint32_t);
    using CssCtorFn     = void* (__thiscall*)(void*);
    using CsBuilderCtor = void  (__thiscall*)(void*, uint16_t, void*, void*);
    using CsSetRoundFn  = void  (__thiscall*)(void*, uint8_t);
    using CsSetDrawFn   = void  (__thiscall*)(void*, void*);
    using CsSetDateFn   = void  (__thiscall*)(void*, uint16_t, uint8_t, uint8_t, uint16_t, uint8_t, uint8_t);
    using CsSetETFn     = void  (__thiscall*)(void*, uint8_t, uint8_t, int32_t, int32_t);
    using CsCommitFn    = void  (__thiscall*)(void*);
    using CsDtorFn      = void  (__thiscall*)(void*);
    using CssFlagsFn    = void  (__thiscall*)(void*, uint8_t, uint8_t);
    using CssOutcomeFn  = void  (__thiscall*)(void*, uint8_t, uint8_t, int32_t, int32_t);

    auto gnew = reinterpret_cast<GameNewFn>(VA_GAME_NEW);
    void* css_mem = gnew(0x48u);
    if (!css_mem) return nullptr;
    uint8_t* css = reinterpret_cast<uint8_t*>(reinterpret_cast<CssCtorFn>(VA_CSS_CTOR)(css_mem));
    if (!css) return nullptr;
    *reinterpret_cast<uint32_t*>(css + 0x04) = 0u;
    *reinterpret_cast<uint16_t*>(css + 0x08) = 28u; // 14 two-legged ties

    uint8_t cb[0x98] = {};
    // Pass exact cycle year `yr` (NOT 2000u!) so 0x00AF5280(yr) - 0x00AF5280(yr) == 0 -> ZERO 2-day weekday shift!
    uint16_t yr = mf_comp_year(comp);
    if (yr < 2000u) yr = 2000u;
    reinterpret_cast<CsBuilderCtor>(VA_CS_CTOR)(cb, yr, comp, css);

    const NlStage4RoundSchedule s4sch = nl_stage4_round_schedule_pure(yr);
    const NlCupTiebreakSpec     s4tb  = nl_stage4_tiebreak_spec_pure();

    *reinterpret_cast<uint16_t*>(cb + 0x20) = s4tb.draw_flags_20;   // 0x0004: fixed bracket (QF + Pro/Rel pairings)
    *reinterpret_cast<uint16_t*>(cb + 0x22) = s4tb.leg1_flags_22;   // 0x0000: Leg 1 regular time
    cb[0x25] = 9u;
    *reinterpret_cast<uint16_t*>(cb + 0x2E) = s4tb.leg2_flags_2e;   // 0x0003: Leg 2 Extra Time + Penalties (NO away goals, 0 replays!)
    *reinterpret_cast<uint16_t*>(cb + 0x30) = s4tb.replay_flags_30; // 0x0003: Defensive ET+Pens
    cb[0x32] = s4tb.venue_type_32;                                  // 1: Home & Away national stadiums
    cb[0x33] = s4tb.replay_flag_33;                                 // 0: Replays disabled
    cb[0x34] = s4tb.legs_34;                                        // 2: Two legs!
    // Leg 2 offset (+3 days -> Mar 20 -> Mar 23) & kickoff time (19:45), matching uefa36_build_ko24_settings!
    *reinterpret_cast<uint16_t*>(cb + 0x36) = s4sch.leg2_offset_days;
    *reinterpret_cast<uint16_t*>(cb + 0x38) = s4sch.leg2_hhmm;
    cb[0x3E] = 8u;
    cb[0x4D] = 0xFEu;
    cb[0x4E] = 0xFEu;

    reinterpret_cast<CsSetRoundFn>(VA_CS_SET_ROUND)(cb, NL_STAGE_ID_QF_PO);
    reinterpret_cast<CsSetDrawFn>(VA_MF_CS_SET_DRAW_DATE)(cb, reinterpret_cast<void*>(0x014EAB34u));
    // Call VA_CS_SET_ROUND_DATE ONCE for Leg 1 (Thu 20.3.(yr+1), dow=0 exact date, use_cur_date=0);
    // Leg 2 is automatically generated at Leg 1 + cb[0x36] = Sun 23.3.(yr+1) with fixture+0x6C = cb+0x2E (0x0003 ET+Pens)!
    reinterpret_cast<CsSetDateFn>(VA_CS_SET_ROUND_DATE)(
        cb, s4sch.leg1_hhmm, s4sch.leg1_day, static_cast<uint8_t>(s4sch.leg1_month1 - 1u),
        s4sch.leg1_year, s4sch.dow_arg, s4sch.use_cur_date_flag);
    *reinterpret_cast<uint16_t*>(cb + 0x26) = 28u;
    *reinterpret_cast<uint16_t*>(cb + 0x28) = 14u;
    *reinterpret_cast<uint16_t*>(cb + 0x2A) = 28u;
    reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 0u, 0u, -1, -1);
    reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 1u, 4u, -1, -1);
    reinterpret_cast<CsCommitFn>(VA_CS_COMMIT_ROUND)(cb);

    reinterpret_cast<CssFlagsFn>(VA_CSS_SET_FLAGS)(css, 0u, 0u);
    reinterpret_cast<CssOutcomeFn>(VA_CSS_ADD_OUTCOME)(css, NL_STAGE_ID_QF_PO, 0u, -1, -1);
    reinterpret_cast<CssOutcomeFn>(VA_CSS_ADD_OUTCOME)(css, NL_STAGE_ID_QF_PO, 1u, -1, -1);
    reinterpret_cast<CsDtorFn>(VA_CS_DTOR)(cb);
    return css;
}

// Stage 5: Finals (4 League A QF winners -> SF Jun 04, 3rd Place & Final Jun 08, single leg ET+Pens, 0 replays!)
static inline void* nl_build_stage5_finals_settings(void* comp) {
    using GameNewFn     = void* (__cdecl*)(uint32_t);
    using CssCtorFn     = void* (__thiscall*)(void*);
    using CsBuilderCtor = void  (__thiscall*)(void*, uint16_t, void*, void*);
    using CsSetRoundFn  = void  (__thiscall*)(void*, uint8_t);
    using CsSetDrawFn   = void  (__thiscall*)(void*, void*);
    using CsLinkPrevFn  = void  (__thiscall*)(void*, uint16_t, uint8_t, uint8_t);
    using CsSetDateFn   = void  (__thiscall*)(void*, uint16_t, uint8_t, uint8_t, uint16_t, uint8_t, uint8_t);
    using CsSetETFn     = void  (__thiscall*)(void*, uint8_t, uint8_t, int32_t, int32_t);
    using CsCommitFn    = void  (__thiscall*)(void*);
    using CsDtorFn      = void  (__thiscall*)(void*);
    using CssFlagsFn    = void  (__thiscall*)(void*, uint8_t, uint8_t);
    using CssOutcomeFn  = void  (__thiscall*)(void*, uint8_t, uint8_t, int32_t, int32_t);
    using SetStageNameFn= void  (__thiscall*)(void*, uint8_t);

    auto gnew = reinterpret_cast<GameNewFn>(VA_GAME_NEW);
    void* css_mem = gnew(0x48u);
    if (!css_mem) return nullptr;
    uint8_t* css = reinterpret_cast<uint8_t*>(reinterpret_cast<CssCtorFn>(VA_CSS_CTOR)(css_mem));
    if (!css) return nullptr;
    *reinterpret_cast<uint32_t*>(css + 0x04) = 0u;
    *reinterpret_cast<uint16_t*>(css + 0x08) = 4u;
    reinterpret_cast<SetStageNameFn>(VA_MF_GS_SET_STAGE_NAME)(css, NL_STAGE_ID_FINALS);

    uint8_t cb[0x98] = {};
    // Pass exact cycle year `yr` (NOT 2000u!) -> exact Gregorian Wed Jun 04 (SF) & Sun Jun 08 (3rd/Final), 0 weekday drift!
    uint16_t yr = mf_comp_year(comp);
    if (yr < 2000u) yr = 2000u;
    const NlStage5FinalsSchedule s5sch = nl_stage5_finals_schedule_pure(yr);
    const NlCupTiebreakSpec      s5tb  = nl_stage5_tiebreak_spec_pure();

    reinterpret_cast<CsBuilderCtor>(VA_CS_CTOR)(cb, s5sch.base_year, comp, css);

    *reinterpret_cast<uint16_t*>(cb + 0x20) = s5tb.draw_flags_20;   // 0x0004: fixed bracket
    *reinterpret_cast<uint16_t*>(cb + 0x22) = s5tb.leg1_flags_22;   // 0x0003: Single-leg ET + Penalties (0 replays!)
    cb[0x25] = 9u;
    *reinterpret_cast<uint16_t*>(cb + 0x2E) = s5tb.leg2_flags_2e;   // 0x0003: Defensive ET+Pens
    *reinterpret_cast<uint16_t*>(cb + 0x30) = s5tb.replay_flags_30; // 0x0003: Defensive ET+Pens
    cb[0x32] = s5tb.venue_type_32;                                  // 1: Home finalist's national stadium (non-NULL!)
    cb[0x33] = s5tb.replay_flag_33;                                 // 0: Replays disabled
    cb[0x34] = s5tb.legs_34;                                        // 1: Single leg
    cb[0x3E] = 8u;

    // Round 0: Semi-Finals (0x12) -> Wed Jun 04 (yr+1), winner -> Round 2 (Final), loser -> Round 1 (3rd Place)!
    reinterpret_cast<CsSetRoundFn>(VA_CS_SET_ROUND)(cb, 0x12u);
    reinterpret_cast<CsSetDrawFn>(VA_MF_CS_SET_DRAW_DATE)(cb, reinterpret_cast<void*>(0x014EAB34u));
    reinterpret_cast<CsSetDateFn>(VA_CS_SET_ROUND_DATE)(
        cb, s5sch.sf_hhmm, s5sch.sf_day, static_cast<uint8_t>(s5sch.sf_month1 - 1u), s5sch.finals_year, 0u, 0u);
    *reinterpret_cast<uint16_t*>(cb + 0x26) = 4u;
    *reinterpret_cast<uint16_t*>(cb + 0x28) = 2u;
    *reinterpret_cast<uint16_t*>(cb + 0x2A) = 4u;
    cb[0x4D] = 2u; // Winner -> Final (round idx 2, matching CONFED 0x00C34BFB!)
    cb[0x4E] = 1u; // Loser  -> 3rd Place (round idx 1)
    reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 0u, 0u, 1, 0);
    reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 1u, 2u, 3, 2);
    reinterpret_cast<CsCommitFn>(VA_CS_COMMIT_ROUND)(cb);

    // Round 1: 3rd Place Match (0x13) -> Sun Jun 08 (yr+1) 17:00
    reinterpret_cast<CsSetRoundFn>(VA_CS_SET_ROUND)(cb, 0x13u);
    reinterpret_cast<CsLinkPrevFn>(VA_CS_LINK_PREV_ROUND)(cb, 2100u, 0x12u, 0u);
    reinterpret_cast<CsSetDateFn>(VA_CS_SET_ROUND_DATE)(
        cb, s5sch.p3_hhmm, s5sch.p3_day, static_cast<uint8_t>(s5sch.p3_month1 - 1u), s5sch.finals_year, 0u, 0u);
    *reinterpret_cast<uint16_t*>(cb + 0x26) = 2u;
    *reinterpret_cast<uint16_t*>(cb + 0x28) = 1u;
    *reinterpret_cast<uint16_t*>(cb + 0x2A) = 0u;
    cb[0x4D] = 0xFEu;
    cb[0x4E] = 0xFEu;
    reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 0u, 2u, -1, -1);
    reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 1u, 3u, -1, -1);
    reinterpret_cast<CsCommitFn>(VA_CS_COMMIT_ROUND)(cb);

    // Round 2: Final (0x14) -> Sun Jun 08 (yr+1) 19:45
    reinterpret_cast<CsSetRoundFn>(VA_CS_SET_ROUND)(cb, 0x14u);
    reinterpret_cast<CsLinkPrevFn>(VA_CS_LINK_PREV_ROUND)(cb, 2100u, 0x12u, 0u);
    reinterpret_cast<CsSetDateFn>(VA_CS_SET_ROUND_DATE)(
        cb, s5sch.fin_hhmm, s5sch.fin_day, static_cast<uint8_t>(s5sch.fin_month1 - 1u), s5sch.finals_year, 0u, 0u);
    *reinterpret_cast<uint16_t*>(cb + 0x26) = 2u;
    *reinterpret_cast<uint16_t*>(cb + 0x28) = 1u;
    *reinterpret_cast<uint16_t*>(cb + 0x2A) = 0u;
    cb[0x4D] = 0xFEu;
    cb[0x4E] = 0xFEu;
    reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 0u, 0u, -1, -1);
    reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 1u, 1u, -1, -1);
    reinterpret_cast<CsCommitFn>(VA_CS_COMMIT_ROUND)(cb);

    // Register official outcomes matching WC-48 (0x00C45A90): ONLY Final (0x14) registers Champion outcome (0u)!
    reinterpret_cast<CssFlagsFn>(VA_CSS_SET_FLAGS)(css, 0u, 0u);
    reinterpret_cast<CssOutcomeFn>(VA_CSS_ADD_OUTCOME)(css, 0x13u, 1u, -1, -1);
    reinterpret_cast<CssOutcomeFn>(VA_CSS_ADD_OUTCOME)(css, 0x14u, 1u, -1, -1);
    reinterpret_cast<CssOutcomeFn>(VA_CSS_ADD_OUTCOME)(css, 0x14u, 0u, -1, -1);
    reinterpret_cast<CsDtorFn>(VA_CS_DTOR)(cb);
    return css;
}

// =============================================================================
// 7. Runtime Engine Hooks (131306, Companion Qualifier Compression, FIFA Weight)
// =============================================================================
using NlSlot69Fn = void  (__thiscall*)(void* comp, uint32_t arg);
using NlSlot71Fn = void* (__thiscall*)(void* comp, uint8_t stg_idx, uint16_t* p_cnt);
using NlSlot72Fn  = void    (__thiscall*)(void* comp, void* stage);
using NlSlot73Fn  = void    (__thiscall*)(void* comp);
using NlSlot108Fn = uint8_t (__thiscall*)(void* comp, uint8_t idx, void* out_rec, uint8_t* out_tot);
using NlFifaImpFn      = float (__thiscall*)(void* fifa_mgr, void* fixture);
using MeChooseSpFn     = void* (__thiscall*)(void* match_team, uint8_t arg1, uint8_t arg2);
using MeSpDeliveryFn   = int   (__thiscall*)(void* match_player);
using NlGetHistListFn  = NlCompHistList* (__thiscall*)(void* hist_mgr, void* comp);
using NlBuildCmpsMenuFn= void (__thiscall*)(void* menu_ui);

static NlSlot69Fn       g_orig_nl_confed_s69        = nullptr;
static NlSlot71Fn       g_orig_nl_confed_s71        = nullptr;
static NlSlot72Fn       g_orig_nl_confed_s72        = nullptr;
static NlSlot73Fn       g_orig_nl_confed_s73        = nullptr;
static NlSlot108Fn      g_orig_nl_confed_s108       = nullptr;
static NlSlot73Fn       g_orig_nl_wc_eur_s73        = nullptr;
static NlSlot73Fn       g_orig_nl_euro_q_s73        = nullptr;
static NlFifaImpFn      g_orig_nl_fifa_get_imp      = nullptr;
static MeChooseSpFn     g_orig_me_choose_sp_taker   = nullptr;
static MeSpDeliveryFn   g_orig_me_sp_delivery_get   = nullptr;
static NlGetHistListFn  g_orig_nl_get_comp_hist_list= nullptr;
static NlBuildCmpsMenuFn g_orig_nl_build_cmps_menu  = nullptr;
static volatile LONG    g_me_sp_taker_rescues       = 0;
static volatile LONG    g_me_91c4d0_null_guards     = 0;
static volatile LONG    g_nl_hist_rows_filtered     = 0;
static volatile LONG    g_nl_early_brand_calls      = 0;

static void nl_apply_early_branding_if_active(const char* trigger) {
    if (!g_in_fm2006_host) return;
    if (!nl_should_apply_early_branding_pure(nl_is_active_for_year(nl_live_game_year()), g_nl_state.deferred_until_next_cycle)) return;
    if (run_guarded_call(&nl_apply_runtime_branding_inner, nullptr)) {
        LONG n = InterlockedIncrement(&g_nl_early_brand_calls);
        if (n <= 8 && g_nl_cfg.log_events) {
            log_newgame_diag("NL_EARLY_BRANDING #%ld (%s): COMP(131306) -> UEFA Nations League / UEFA + 6 STAGE_NAMEs",
                             n, trigger ? trigger : "?");
        }
    }
}

// Pure tier synchronization when transitioning Russia policy (55 -> 54 in 2022/23 or 54 -> 55):
// Preserves all non-Russia tier assignments while cleanly cascading 1 promoted nation up if Russia leaves A/B/C!
static inline void nl_sync_tiers_russia_policy_pure(NlSidecarState& st, bool inc_rus) {
    if (st.tier_a[0] <= 0 || st.tier_b[0] <= 0 || st.tier_c[0] <= 0) return;
    int32_t all[60] = {};
    int n = 0;
    bool has_rus = false;
    auto push_u = [&](int32_t u) {
        if (u <= 0 || n >= 60) return;
        for (int k = 0; k < n; ++k) if (all[k] == u) return;
        if (u == MF_NAT_RUS) {
            if (!inc_rus) return; // drop Russia cleanly!
            has_rus = true;
        }
        all[n++] = u;
    };
    for (int i = 0; i < 16; ++i) push_u(st.tier_a[i]);
    for (int i = 0; i < 16; ++i) push_u(st.tier_b[i]);
    for (int i = 0; i < 16; ++i) push_u(st.tier_c[i]);
    int dc = (st.tier_d_count <= 7u) ? static_cast<int>(st.tier_d_count) : 7;
    for (int i = 0; i < dc; ++i) push_u(st.tier_d[i]);
    if (inc_rus && !has_rus) push_u(MF_NAT_RUS);

    int expect = inc_rus ? 55 : 54;
    if (n != expect) {
        NlTierPartition fb = nl_seed_initial_tiers_pure(inc_rus);
        memcpy(st.tier_a, fb.tier_a, sizeof(st.tier_a));
        memcpy(st.tier_b, fb.tier_b, sizeof(st.tier_b));
        memcpy(st.tier_c, fb.tier_c, sizeof(st.tier_c));
        memcpy(st.tier_d, fb.tier_d, sizeof(st.tier_d));
        st.tier_d_count = fb.tier_d_count;
        return;
    }
    for (int i = 0; i < 16; ++i) st.tier_a[i] = all[i];
    for (int i = 0; i < 16; ++i) st.tier_b[i] = all[16 + i];
    for (int i = 0; i < 16; ++i) st.tier_c[i] = all[32 + i];
    memset(st.tier_d, 0, sizeof(st.tier_d));
    int new_dc = n - 48;
    for (int i = 0; i < new_dc; ++i) st.tier_d[i] = all[48 + i];
    st.tier_d_count = static_cast<uint8_t>(new_dc);
}

// Live cycle-boundary wake-up of COMP(131306) after Confederations Cup 2017 finishes (called from era_timeline_on_date_tick_live)
struct NlTrans2018Ctx { uint16_t cur_year; uint8_t cur_month; uint8_t cur_day; };
static void __cdecl nl_transition_2018_inner(void* raw) {
    auto* c = reinterpret_cast<NlTrans2018Ctx*>(raw);
    uint16_t target_yr = nl_compute_confed_to_nl_target_year_pure(c->cur_year, c->cur_month);
    if (target_yr < 2018u) return;
    DbTable* comp_db = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
    if (!is_plausible_ptr(comp_db)) return;
    void* nl_comp = hook_find_by_uid(comp_db, nullptr, NL_HOST_COMP_UID);
    if (!is_plausible_ptr(nl_comp)) return;
    uint8_t* cb = reinterpret_cast<uint8_t*>(nl_comp);
    if (cb[0x98] != 0u) return; // NEVER mutate while Confed 2017 or an active NL cycle has running stages!

    uint16_t cur_comp_yr = *reinterpret_cast<const uint16_t*>(cb + 0x9C);
    bool needs_reconfig = (cb[0xA9] != 2u) ||
                          (*reinterpret_cast<const uint16_t*>(cb + 0xAA) != 2000u) ||
                          ((cur_comp_yr & 1u) != 0u) ||
                          (cur_comp_yr < target_yr) ||
                          (cur_comp_yr > target_yr && cur_comp_yr <= 2021u);
    if (!needs_reconfig && !g_nl_state.deferred_until_next_cycle) return;

    cb[0xA9] = 2u;
    *reinterpret_cast<uint16_t*>(cb + 0xAA) = 2000u;
    *reinterpret_cast<uint16_t*>(cb + 0x9C) = target_yr;
    cb[0x85] = 8u; cb[0x86] = 0u;
    cb[0x87] = 5u; cb[0x88] = 1u;
    *reinterpret_cast<uint16_t*>(cb + 0xB4) = mf_gregorian_doy0(2000, 8, 1);
    cb[0xB6] = 0u;
    g_nl_state.deferred_until_next_cycle = false;
    g_nl_state.enabled = true;
    g_nl_state.locked  = true;
    g_nl_cfg.active_in_save = true;
    g_nl_modern_history_active = true;
    nl_apply_runtime_branding_inner(nullptr);
    log_newgame_diag("ERA_TIMELINE_NL_ACTIVATED: date=%04u-%02u-%02u COMP(131306) Confed(<=2017) -> UEFA Nations League target_cycle=%u/%u!",
                     static_cast<unsigned>(c->cur_year), static_cast<unsigned>(c->cur_month), static_cast<unsigned>(c->cur_day),
                     static_cast<unsigned>(target_yr), static_cast<unsigned>((target_yr + 1u) % 100u));
}

static void nl_timeline_check_2018_transition_live(uint16_t cur_year, uint8_t cur_month, uint8_t cur_day) {
    if (!g_in_fm2006_host || era_is_nations_league_enabled()) return;
    if (!nl_is_active_for_year(2018u)) return;
    if (cur_year < 2017u || (cur_year == 2017u && (cur_month < 7u || (cur_month == 7u && cur_day < 15u)))) return;
    NlTrans2018Ctx ctx{ cur_year, cur_month, cur_day };
    run_guarded_call(&nl_transition_2018_inner, &ctx);
}

static void __fastcall hook_nl_build_cmps_menu(void* menu_ui, void* /*edx*/) {
    nl_apply_early_branding_if_active("build_cmps_menu");
    if (era_start_year() < 2024u) {
        era_timeline_maybe_apply_renames_live();
    }
    if (g_orig_nl_build_cmps_menu) g_orig_nl_build_cmps_menu(menu_ui);
}

// Helper: convert Nation UID -> live senior TEAM*
static inline void* nl_get_senior_team_by_nat_uid(int32_t nat_uid) {
    void* nat = mf_find_nation_by_uid(nat_uid);
    return is_plausible_ptr(nat) ? mf_get_senior_team_of_nation(nat) : nullptr;
}

// Helper: check if 131306 already has >2 stages (active NL save loaded even if Enabled flipped to 0!)
static inline bool nl_comp_has_multistage_nl_layout(const void* comp) {
    if (!is_plausible_ptr(comp)) return false;
    const uint8_t* cb = reinterpret_cast<const uint8_t*>(comp);
    return (cb[0x98] > 2u || cb[0x100] > 2u);
}

// --- Hook 131306::slot[73] (Register NL dates into [0x014EB678] + 0x60C for Big-5 auto-dodge!) ---
// Stage 4/5 cached league-phase results (used on Stage 4 completion to compute next-cycle Pro/Rel!)
static NlLeaguePhaseResults g_nl_last_league_res = {};
static NlStage4Plan         g_nl_last_stage4_plan = {};
static bool                 g_nl_has_last_league_res = false;

static void __cdecl nl_confed_s73_inner(void* raw) {
    void* comp = raw;
    if (!is_plausible_ptr(comp)) return;
    // Ensure 2-year even-year season span (Sep yr+0 -> Jun yr+1, setup=Aug 1 yr+0, post-WC!) is set before COMP::init_year runs!
    uint8_t* cb = reinterpret_cast<uint8_t*>(comp);
    cb[0xA9] = 2u;
    *reinterpret_cast<uint16_t*>(cb + 0xAA) = 2000u;
    cb[0x85] = 8u; cb[0x86] = 0u;
    cb[0x87] = 5u; cb[0x88] = 1u;
    *reinterpret_cast<uint16_t*>(cb + 0xB4) = mf_gregorian_doy0(2000, 8, 1);
    cb[0xB6] = 0u;
    using RegInitFn = void (__thiscall*)(void*, uint16_t);
    using RegDateFn = void (__thiscall*)(void*, uint16_t, uint8_t, uint8_t, uint8_t, uint16_t, uint8_t, int32_t, int32_t, int32_t, int32_t);
    reinterpret_cast<RegInitFn>(VA_NL_COMP_REG_INIT)(comp, 2000u);
    auto reg = reinterpret_cast<RegDateFn>(VA_NL_COMP_REG_DATE);
    for (int i = 0; i < NL_NUM_LEAGUE_DATES; ++i) {
        const auto& ds = kNlLeagueDates[i];
        reg(comp, ds.hhmm, 0u, ds.day, ds.mon0, static_cast<uint16_t>(2000u + ds.yr_off),
            ds.stg_id, ds.md_idx, 0, -1, -1);
    }
    for (int i = 0; i < 4; ++i) {
        const auto& ds = kNlKnockoutDates[i];
        reg(comp, ds.hhmm, 0u, ds.day, ds.mon0, static_cast<uint16_t>(2000u + ds.yr_off),
            ds.stg_id, ds.md_idx, 0, -1, -1);
    }
}

static void __fastcall hook_nl_confed_s73(void* comp, void* /*edx*/) {
    if (is_plausible_ptr(comp)) {
        uint16_t cyr = mf_comp_year(comp);
        if (nl_is_active_for_year(cyr) && !g_nl_state.deferred_until_next_cycle) {
            // Post-Confed-2017 rollover snap: if FM jumped 2017+4=2021 (odd), snap cleanly to 2018 (or next even cycle)!
            if (!era_is_nations_league_enabled() && (cyr & 1u) != 0u) {
                uint16_t snap = nl_compute_confed_to_nl_target_year_pure(nl_live_game_year(), 7u);
                if (snap >= 2018u) {
                    *reinterpret_cast<uint16_t*>(reinterpret_cast<uint8_t*>(comp) + 0x9C) = snap;
                }
            }
            run_guarded_call(&nl_confed_s73_inner, comp);
            return;
        }
        if (!nl_is_active_for_year(cyr) && g_nl_cfg.ini_enabled) {
            // Restore vanilla Confed Cup defaults when classic era (<=2017) runs under NL-enabled INI!
            uint8_t* cb = reinterpret_cast<uint8_t*>(comp);
            cb[0xA9] = (era_start_year() < 2005u && cyr < 2005u) ? 2u : 4u;
            *reinterpret_cast<uint16_t*>(cb + 0xAA) = 2001u;
            cb[0x85] = 4u; cb[0x86] = 0u;
            cb[0x87] = 6u; cb[0x88] = 0u;
            *reinterpret_cast<uint16_t*>(cb + 0xB4) = mf_gregorian_doy0(2000, 12, 12);
            cb[0xB6] = 0xFFu;
        }
    }
    if (g_orig_nl_confed_s73) g_orig_nl_confed_s73(comp);
}

// --- Companion Qualifier Compression Hooks: WC_EUROPE (100105) & EURO_QUAL (100109) slot[73] ---
static void __cdecl nl_register_compressed_qual_dates_inner(void* raw) {
    void* comp = raw;
    if (!is_plausible_ptr(comp)) return;
    using RegInitFn = void (__thiscall*)(void*, uint16_t);
    using RegDateFn = void (__thiscall*)(void*, uint16_t, uint8_t, uint8_t, uint8_t, uint16_t, uint8_t, int32_t, int32_t, int32_t, int32_t);
    reinterpret_cast<RegInitFn>(VA_NL_COMP_REG_INIT)(comp, 2000u);
    auto reg = reinterpret_cast<RegDateFn>(VA_NL_COMP_REG_DATE);
    for (int i = 0; i < NL_COMP_QUAL_DATES; ++i) {
        const auto& ds = kNlCompressedUefaQualDates[i];
        reg(comp, ds.hhmm, 0u, ds.day, ds.mon0, static_cast<uint16_t>(2000u + ds.yr_off),
            ds.stg_id, ds.md_idx, 0, -1, -1);
    }
}

static void __fastcall hook_nl_wc_eur_s73(void* comp, void* /*edx*/) {
    if (is_plausible_ptr(comp) && nl_is_active_for_year(mf_comp_year(comp)) &&
        !g_nl_state.deferred_until_next_cycle) {
        run_guarded_call(&nl_register_compressed_qual_dates_inner, comp);
        return;
    }
    if (g_orig_nl_wc_eur_s73) g_orig_nl_wc_eur_s73(comp);
}

static void __fastcall hook_nl_euro_q_s73(void* comp, void* /*edx*/) {
    if (is_plausible_ptr(comp) && nl_is_active_for_year(mf_comp_year(comp)) &&
        !g_nl_state.deferred_until_next_cycle) {
        run_guarded_call(&nl_register_compressed_qual_dates_inner, comp);
        return;
    }
    if (g_orig_nl_euro_q_s73) g_orig_nl_euro_q_s73(comp);
}

// --- Hook 131306::slot[69] (Setup 4 Parallel League GROUP_STAGEs: A, B, C, D) ---
struct NlSlot69Ctx { void* comp; bool handled; };
static void __cdecl nl_confed_s69_inner(void* raw) {
    auto* c = reinterpret_cast<NlSlot69Ctx*>(raw);
    c->handled = false;
    if (!is_plausible_ptr(c->comp) || safe_get_uid(c->comp) != NL_HOST_COMP_UID) return;

    uint16_t yr = mf_comp_year(c->comp);
    if (g_nl_state.deferred_until_next_cycle && yr < g_nl_state.defer_target_year) return;
    g_nl_state.deferred_until_next_cycle = false;

    nl_apply_runtime_branding_inner(nullptr);

    // Historical Russia eligibility: included in 2018/19 & 2020/21 in retro saves; from 2022/23+ follows INI!
    bool inc_rus = (!era_is_nations_league_enabled() && yr < 2022u) ? true : g_mf_cfg.include_russia_in_europe;
    // Seed Cycle 1 if tiers are not yet populated from a previous cycle's Pro/Rel
    if (g_nl_state.tier_a[0] <= 0 || g_nl_state.tier_b[0] <= 0 || g_nl_state.tier_c[0] <= 0) {
        if (g_era_fifa_init.has_nl_tiers && !inc_rus) {
            memcpy(g_nl_state.tier_a, g_era_fifa_init.nl_tier_a, sizeof(g_nl_state.tier_a));
            memcpy(g_nl_state.tier_b, g_era_fifa_init.nl_tier_b, sizeof(g_nl_state.tier_b));
            memcpy(g_nl_state.tier_c, g_era_fifa_init.nl_tier_c, sizeof(g_nl_state.tier_c));
            memset(g_nl_state.tier_d, 0, sizeof(g_nl_state.tier_d));
            int dn = g_era_fifa_init.n_nl_d;
            if (dn > 7) dn = 7;
            for (int i = 0; i < dn; ++i) g_nl_state.tier_d[i] = g_era_fifa_init.nl_tier_d[i];
            g_nl_state.tier_d_count = static_cast<uint8_t>(dn);
        } else {
            NlTierPartition init_p = nl_seed_initial_tiers_pure(inc_rus);
            memcpy(g_nl_state.tier_a, init_p.tier_a, sizeof(g_nl_state.tier_a));
            memcpy(g_nl_state.tier_b, init_p.tier_b, sizeof(g_nl_state.tier_b));
            memcpy(g_nl_state.tier_c, init_p.tier_c, sizeof(g_nl_state.tier_c));
            memcpy(g_nl_state.tier_d, init_p.tier_d, sizeof(g_nl_state.tier_d));
            g_nl_state.tier_d_count = init_p.tier_d_count;
        }
    } else if (g_nl_state.include_russia != inc_rus) {
        nl_sync_tiers_russia_policy_pure(g_nl_state, inc_rus);
    }

    g_nl_state.enabled        = true;
    g_nl_state.locked         = true;
    g_nl_state.cycle_year     = yr;
    g_nl_state.include_russia = inc_rus;
    g_nl_state.stage_done_mask= 0u;
    g_nl_state.stage4_spawned = false;
    g_nl_state.stage5_spawned = false;
    g_nl_finals_host_nat_uid  = 0;
    g_nl_finals_host_cycle_yr = yr;
    g_nl_finals_host_sf_seq   = 0u;
    memset(g_nl_state.stage4_ties, 0, sizeof(g_nl_state.stage4_ties));
    memset(&g_nl_last_league_res,  0, sizeof(g_nl_last_league_res));
    memset(&g_nl_last_stage4_plan, 0, sizeof(g_nl_last_stage4_plan));
    g_nl_has_last_league_res  = false;

    // Reserve all 6 stages (0=A, 1=B, 2=C, 3=D, 4=QF/PO, 5=Finals)
    using ReserveFn = void (__thiscall*)(void*, uint8_t);
    reinterpret_cast<ReserveFn>(VA_NL_COMP_RESERVE_STGS)(c->comp, 6u);

    using GameNewFn = void*   (__cdecl*)(uint32_t);
    using GsCtorFn  = void*   (__thiscall*)(void*, uint8_t, void*, const uint8_t*);
    using AttachFn  = uint8_t (__thiscall*)(void*, void*, uint8_t);

    auto attach_league_stage = [&](uint8_t stg_idx, const int32_t* uids_row_major, int total_n) -> bool {
        FmTeamVec tvec;
        fm_team_vec_init(&tvec);
        for (int i = 0; i < total_n; ++i) {
            void* tm = nl_get_senior_team_by_nat_uid(uids_row_major[i]);
            if (tm) fm_team_vec_push(&tvec, tm);
        }
        if (tvec.count < static_cast<uint16_t>(total_n)) {
            fm_team_vec_destroy(&tvec);
            return false;
        }
        void* gs_mem = reinterpret_cast<GameNewFn>(VA_GAME_NEW)(0x34u);
        void* gs = gs_mem ? reinterpret_cast<GsCtorFn>(VA_MF_GS_CTOR)(gs_mem, stg_idx, &tvec, nullptr) : nullptr;
        bool ok = false;
        if (gs) {
            reinterpret_cast<AttachFn>(VA_COMP_ATTACH_STAGE)(c->comp, gs, 1u);
            ok = true;
        }
        fm_team_vec_destroy(&tvec);
        return ok;
    };

    uint32_t seed = 0x554E4C31u ^ (static_cast<uint32_t>(yr) * 2654435761u);
    const int32_t* abc_tiers[3] = { g_nl_state.tier_a, g_nl_state.tier_b, g_nl_state.tier_c };
    int attached = 0;
    for (uint8_t s = 0u; s < 3u; ++s) {
        int32_t g4[4][4]{};
        nl_draw_league_4x4_pure(abc_tiers[s], seed + s * 97u, g4);
        int32_t flat[16]{};
        for (int g = 0; g < 4; ++g)
            for (int k = 0; k < 4; ++k) flat[g * 4 + k] = g4[g][k];
        if (attach_league_stage(s, flat, 16)) ++attached;
    }

    NlLeagueDDraw dd = nl_draw_league_d_pure(g_nl_state.tier_d, g_nl_state.tier_d_count, seed + 401u);
    int32_t flat_d[7]{};
    int df = 0;
    for (int g = 0; g < 2; ++g)
        for (int k = 0; k < dd.grp_sizes[g]; ++k) flat_d[df++] = dd.groups[g][k];
    if (attach_league_stage(NL_STAGE_IDX_D, flat_d, df)) ++attached;

    if (attached == 4) {
        c->handled = true;
        if (g_nl_cfg.log_events) {
            log_newgame_diag("NATIONS_LEAGUE_SETUP: cycle=%u/%u teams=%d (A=16 B=16 C=16 D=%u) prev_cycles=%u A[0..3]=%d,%d,%d,%d B[0..1]=%d,%d C[0..1]=%d,%d D[0..1]=%d,%d -> 4 parallel GROUP_STAGEs attached!",
                             static_cast<unsigned>(yr), static_cast<unsigned>((yr + 1u) % 100u),
                             48 + static_cast<int>(g_nl_state.tier_d_count),
                             static_cast<unsigned>(g_nl_state.tier_d_count),
                             static_cast<unsigned>(g_nl_state.cycles_completed),
                             g_nl_state.tier_a[0], g_nl_state.tier_a[1], g_nl_state.tier_a[2], g_nl_state.tier_a[3],
                             g_nl_state.tier_b[0], g_nl_state.tier_b[1],
                             g_nl_state.tier_c[0], g_nl_state.tier_c[1],
                             g_nl_state.tier_d[0], g_nl_state.tier_d[1]);
        }
    }
}

static void __fastcall hook_nl_confed_s69(void* comp, void* /*edx*/, uint32_t arg) {
    if (is_plausible_ptr(comp)) {
        uint16_t yr = mf_comp_year(comp);
        if (nl_is_active_for_year(yr)) {
            NlSlot69Ctx ctx{ comp, false };
            if (run_guarded_call(&nl_confed_s69_inner, &ctx) && ctx.handled) return;
        }
        if (!nl_is_active_for_year(yr) && era_start_year() < 2024u && yr > 2017u) {
            log_newgame_diag("ERA_TIMELINE_CONFED_RETIRED: classic era Confederations Cup retired for yr=%u (> 2017)",
                             static_cast<unsigned>(yr));
            return;
        }
    }
    if (g_orig_nl_confed_s69) g_orig_nl_confed_s69(comp, arg);
}

// --- Hook 131306::slot[71] (Stage Settings + Always-On Defensive Guard for Enabled=1->0!) ---
struct NlSlot71Ctx { void* comp; uint8_t stg_idx; uint16_t* p_cnt; void* out; };
static void __cdecl nl_confed_s71_inner(void* raw) {
    auto* c = reinterpret_cast<NlSlot71Ctx*>(raw);
    c->out = nullptr;
    if (!is_plausible_ptr(c->comp) || safe_get_uid(c->comp) != NL_HOST_COMP_UID) return;
    uint8_t dc = (g_nl_state.tier_d_count == 7u) ? 7u : 6u;
    if (c->stg_idx <= NL_STAGE_IDX_D) {
        c->out = nl_build_league_group_stage_settings(c->comp, c->stg_idx, dc);
    } else if (c->stg_idx == NL_STAGE_IDX_QF_PO) {
        if (c->p_cnt && *c->p_cnt == 0xFFFFu) *c->p_cnt = 28u;
        c->out = nl_build_stage4_qf_po_settings(c->comp);
    } else if (c->stg_idx == NL_STAGE_IDX_FINALS) {
        if (c->p_cnt && *c->p_cnt == 0xFFFFu) *c->p_cnt = 4u;
        c->out = nl_build_stage5_finals_settings(c->comp);
    }
}

static void* __fastcall hook_nl_confed_s71(void* comp, void* /*edx*/, uint8_t stg_idx, uint16_t* p_cnt) {
    bool is_multistage = nl_comp_has_multistage_nl_layout(comp);
    uint16_t cyr = is_plausible_ptr(comp) ? mf_comp_year(comp) : nl_live_game_year();
    bool active = nl_is_active_for_year(cyr);
    if ((active && !g_nl_state.deferred_until_next_cycle) || stg_idx >= 2u || is_multistage) {
        if (!active) ++g_nl_defensive_guard_hits; // Enabled=1 -> 0 manual toggle caught safely!
        NlSlot71Ctx ctx{ comp, stg_idx, p_cnt, nullptr };
        if (run_guarded_call(&nl_confed_s71_inner, &ctx) && ctx.out) return ctx.out;
        if (!active && (stg_idx >= 2u || is_multistage)) return nullptr; // Never crash vanilla Confed!
    }
    return g_orig_nl_confed_s71 ? g_orig_nl_confed_s71(comp, stg_idx, p_cnt) : nullptr;
}

// Helper: read Stages 0..3 standings live from comp (reload-safe across Nov->Mar save/load!)
static bool nl_read_live_league_phase_results(void* comp, NlLeaguePhaseResults* out) {
    if (!is_plausible_ptr(comp) || !out) return false;
    memset(out, 0, sizeof(*out));
    out->d_grp_sizes[0] = (g_nl_state.tier_d_count == 7u) ? 4u : 3u;
    out->d_grp_sizes[1] = 3u;
    void* stg_ptrs[4] = {
        mf_comp_get_stage_safe(comp, 0u),
        mf_comp_get_stage_safe(comp, 1u),
        mf_comp_get_stage_safe(comp, 2u),
        mf_comp_get_stage_safe(comp, 3u),
    };
    for (int s = 0; s < 4; ++s) {
        if (!is_plausible_ptr(stg_ptrs[s])) return false;
    }
    for (int g = 0; g < 4; ++g) {
        for (int r = 0; r < 4; ++r) {
            if (!mf_read_group_row(stg_ptrs[0], g, r, &out->a_rows[g][r])) return false;
            if (!mf_read_group_row(stg_ptrs[1], g, r, &out->b_rows[g][r])) return false;
            if (!mf_read_group_row(stg_ptrs[2], g, r, &out->c_rows[g][r])) return false;
        }
    }
    for (int g = 0; g < 2; ++g) {
        for (int r = 0; r < out->d_grp_sizes[g]; ++r) {
            if (!mf_read_group_row(stg_ptrs[3], g, r, &out->d_rows[g][r])) return false;
        }
    }
    return true;
}

// Helper: extract exact 1st/2nd/3rd/4th Nation UIDs from Stage 5 CUP_STAGE finish_pos (rec[6] == 0,1,2,3)
static bool nl_read_stage5_top4_uids(void* cup_stg, int32_t out_top4[4]) {
    out_top4[0] = out_top4[1] = out_top4[2] = out_top4[3] = 0;
    if (!is_plausible_ptr(cup_stg)) return false;
    if (*reinterpret_cast<const uintptr_t*>(cup_stg) != VA_WC48_CUP_STAGE_VT) return false;
    void** cvt = *reinterpret_cast<void***>(cup_stg);
    if (!is_plausible_ptr(cvt)) return false;
    using CntFn = int16_t (__thiscall*)(void*);
    using RowFn = void*   (__thiscall*)(void*, int32_t);
    int16_t n = reinterpret_cast<CntFn>(cvt[0xA0 / 4])(cup_stg);
    if (n < 4 || n > 16) return false;
    int got = 0;
    for (int16_t i = 0; i < n; ++i) {
        uint8_t* rec = reinterpret_cast<uint8_t*>(reinterpret_cast<RowFn>(cvt[0xA4 / 4])(cup_stg, i));
        if (!is_plausible_ptr(rec)) continue;
        void* tm = *reinterpret_cast<void* const*>(rec);
        uint8_t pos = rec[6];
        if (is_plausible_ptr(tm) && pos < 4u && out_top4[pos] == 0) {
            out_top4[pos] = mf_get_team_nation_uid(tm);
            if (out_top4[pos] > 0) ++got;
        }
    }
    return (got >= 2);
}

// --- Hook 131306::slot[72] (Parallel 4-Stage Barrier -> Stage 4 -> Stage 5 -> Champion & Pro/Rel + Defensive Guard!) ---
struct NlSlot72Ctx { void* comp; void* stage; bool handled; };
static void __cdecl nl_confed_s72_inner(void* raw) {
    auto* c = reinterpret_cast<NlSlot72Ctx*>(raw);
    c->handled = false;
    if (!is_plausible_ptr(c->comp) || !is_plausible_ptr(c->stage)) return;
    if (safe_get_uid(c->comp) != NL_HOST_COMP_UID) return;

    uint8_t stg_idx = reinterpret_cast<const uint8_t*>(c->stage)[0x08];
    // Pre-NL mid-June vanilla Confed Cup guard: if Stage 0 has only 2 groups, let vanilla finish cleanly!
    if (stg_idx == 0u && reinterpret_cast<const uint8_t*>(c->stage)[0x30] == 2u && !nl_comp_has_multistage_nl_layout(c->comp)) {
        return;
    }

    // 1. Parallel Completion Barrier for Stages 0..3 (Leagues A, B, C, D)
    if (stg_idx <= NL_STAGE_IDX_D) {
        NlParallelBarrier bar{ g_nl_state.stage_done_mask, g_nl_state.stage4_spawned, g_nl_state.stage5_spawned };
        bool ready_s4 = nl_barrier_mark_stage_done_pure(bar, stg_idx);
        g_nl_state.stage_done_mask = bar.done_mask;
        g_nl_state.stage4_spawned  = bar.stage4_spawned;
        c->handled = true;
        if (g_nl_cfg.log_events) {
            log_newgame_diag("NATIONS_LEAGUE_LEAGUE_DONE: cycle=%u stg=%u mask=0x%X ready_s4=%d",
                             static_cast<unsigned>(g_nl_state.cycle_year),
                             static_cast<unsigned>(stg_idx),
                             static_cast<unsigned>(g_nl_state.stage_done_mask),
                             ready_s4 ? 1 : 0);
        }
        if (!ready_s4) return;

        // Read all 4 League stages to construct Stage 4 (14 two-legged ties = 28 teams)!
        NlLeaguePhaseResults lres{};
        if (!nl_read_live_league_phase_results(c->comp, &lres)) return;

        NlStage4Plan s4 = nl_build_stage4_pairings_pure(lres);
        if (!s4.valid) return;
        g_nl_last_league_res     = lres;
        g_nl_last_stage4_plan    = s4;
        g_nl_has_last_league_res = true;
        memcpy(g_nl_state.stage4_ties, s4.ties, sizeof(g_nl_state.stage4_ties));

        FmTeamVec ko_vec;
        fm_team_vec_init(&ko_vec);
        for (int t = 0; t < 14; ++t) {
            void* h = nl_get_senior_team_by_nat_uid(s4.ties[t][0]);
            void* a = nl_get_senior_team_by_nat_uid(s4.ties[t][1]);
            if (h) fm_team_vec_push(&ko_vec, h);
            if (a) fm_team_vec_push(&ko_vec, a);
        }
        if (ko_vec.count == 28u) {
            using GameNewFn = void*   (__cdecl*)(uint32_t);
            using CupCtorFn = void*   (__thiscall*)(void*, uint8_t, void*, void*, uint8_t);
            using AttachFn  = uint8_t (__thiscall*)(void*, void*, uint8_t);
            void* cs_mem = reinterpret_cast<GameNewFn>(VA_GAME_NEW)(0x30u);
            void* cs = cs_mem ? reinterpret_cast<CupCtorFn>(VA_CUP_STAGE_CTOR)(cs_mem, NL_STAGE_IDX_QF_PO, &ko_vec, nullptr, 0u) : nullptr;
            if (cs) {
                reinterpret_cast<AttachFn>(VA_COMP_ATTACH_STAGE)(c->comp, cs, 1u);
                if (g_nl_cfg.log_events) {
                    log_newgame_diag("NATIONS_LEAGUE_STAGE4: cycle=%u -> 14 two-legged QF & Pro/Rel PO ties attached (Mar 20/23)!",
                                     static_cast<unsigned>(g_nl_state.cycle_year));
                }
            }
        }
        fm_team_vec_destroy(&ko_vec);
        return;
    }

    // 2. Stage 4 Finished -> Collect 4 QF Winners for Stage 5 Finals + Resolve Pro/Rel!
    if (stg_idx == NL_STAGE_IDX_QF_PO && !g_nl_state.stage5_spawned) {
        g_nl_state.stage5_spawned = true;
        c->handled = true;

        // Reload-safe fallback: if saved/reloaded between Nov and Mar, rebuild league results & stage4_ties live!
        if (!g_nl_has_last_league_res) {
            NlLeaguePhaseResults rebuilt{};
            if (nl_read_live_league_phase_results(c->comp, &rebuilt)) {
                NlStage4Plan s4_rebuilt = nl_build_stage4_pairings_pure(rebuilt);
                if (s4_rebuilt.valid) {
                    g_nl_last_league_res     = rebuilt;
                    g_nl_last_stage4_plan    = s4_rebuilt;
                    g_nl_has_last_league_res = true;
                    if (g_nl_state.stage4_ties[0][0] <= 0) {
                        memcpy(g_nl_state.stage4_ties, s4_rebuilt.ties, sizeof(g_nl_state.stage4_ties));
                    }
                }
            }
        }

        // Read REAL Stage 4 CUP_STAGE winners via wc48_read_cup_stage_outcomes (finish_pos classifier!)
        NlStage4Outcomes out4{};
        void* cw[32]{}; void* cl[32]{};
        int nw = 0, nl = 0;
        int got_cup = wc48_read_cup_stage_outcomes(c->stage, cw, &nw, cl, &nl);
        auto is_in_winner_set = [&](int32_t nat_uid) -> bool {
            for (int i = 0; i < nw; ++i) {
                if (mf_get_team_nation_uid(cw[i]) == nat_uid) return true;
            }
            return false;
        };
        for (int t = 0; t < 14; ++t) {
            int32_t u0 = g_nl_state.stage4_ties[t][0];
            int32_t u1 = g_nl_state.stage4_ties[t][1];
            bool u0_w = (got_cup > 0) ? is_in_winner_set(u0) : true;
            bool u1_w = (got_cup > 0) ? is_in_winner_set(u1) : false;
            if (u1_w && !u0_w) {
                out4.tie_winners[t] = u1;
                out4.tie_losers[t]  = u0;
            } else {
                out4.tie_winners[t] = u0;
                out4.tie_losers[t]  = u1;
            }
        }
        for (int i = 0; i < 4; ++i) g_nl_state.qf_winners[i]    = out4.tie_winners[i];
        for (int i = 0; i < 4; ++i) g_nl_state.ab_po_winners[i] = out4.tie_winners[4 + i];
        for (int i = 0; i < 4; ++i) g_nl_state.bc_po_winners[i] = out4.tie_winners[8 + i];
        for (int i = 0; i < 2; ++i) g_nl_state.cd_po_winners[i] = out4.tie_winners[12 + i];

        // Compute & persist next cycle's A/B/C/D tiers from real League Phase + Stage 4 Pro/Rel PO outcomes!
        if (g_nl_has_last_league_res) {
            int32_t old_a[16], old_b[16], old_c[16], old_d[7];
            memcpy(old_a, g_nl_state.tier_a, sizeof(old_a));
            memcpy(old_b, g_nl_state.tier_b, sizeof(old_b));
            memcpy(old_c, g_nl_state.tier_c, sizeof(old_c));
            memcpy(old_d, g_nl_state.tier_d, sizeof(old_d));
            bool nxt_inc_rus = (!era_is_nations_league_enabled() && (g_nl_state.cycle_year + 2u) < 2022u)
                ? true : g_mf_cfg.include_russia_in_europe;
            NlTierPartition nxt = nl_compute_next_cycle_tiers_pure(
                g_nl_last_league_res, g_nl_last_stage4_plan, out4, nxt_inc_rus);
            if (nxt.total_teams == 54u || nxt.total_teams == 55u) {
                auto count_diff = [](const int32_t* prev, const int32_t* cur, int n) -> int {
                    int diff = 0;
                    for (int i = 0; i < n; ++i) {
                        bool found = false;
                        for (int j = 0; j < n; ++j) if (prev[j] == cur[i]) { found = true; break; }
                        if (!found) ++diff;
                    }
                    return diff;
                };
                int ch_a = count_diff(old_a, nxt.tier_a, 16);
                int ch_b = count_diff(old_b, nxt.tier_b, 16);
                int ch_c = count_diff(old_c, nxt.tier_c, 16);
                int ch_d = count_diff(old_d, nxt.tier_d, static_cast<int>(nxt.tier_d_count));
                memcpy(g_nl_state.tier_a, nxt.tier_a, sizeof(g_nl_state.tier_a));
                memcpy(g_nl_state.tier_b, nxt.tier_b, sizeof(g_nl_state.tier_b));
                memcpy(g_nl_state.tier_c, nxt.tier_c, sizeof(g_nl_state.tier_c));
                memcpy(g_nl_state.tier_d, nxt.tier_d, sizeof(g_nl_state.tier_d));
                g_nl_state.tier_d_count = nxt.tier_d_count;
                if (g_nl_cfg.log_events) {
                    log_newgame_diag("NATIONS_LEAGUE_PROREL: cycle=%u -> next-cycle tiers computed (total=%u new_in_A=%d new_in_B=%d new_in_C=%d new_in_D=%d)!",
                                     static_cast<unsigned>(g_nl_state.cycle_year),
                                     static_cast<unsigned>(nxt.total_teams), ch_a, ch_b, ch_c, ch_d);
                }
            }
        }

        FmTeamVec fin_vec;
        fm_team_vec_init(&fin_vec);
        int32_t picked_qf[4] = {};
        int n_picked = 0;
        auto try_pick_finalist = [&](int32_t nuid) {
            if (n_picked >= 4 || nuid <= 0) return;
            for (int k = 0; k < n_picked; ++k) if (picked_qf[k] == nuid) return;
            void* tm = nl_get_senior_team_by_nat_uid(nuid);
            if (!tm) return;
            picked_qf[n_picked++] = nuid;
            fm_team_vec_push(&fin_vec, tm);
        };
        for (int i = 0; i < 4; ++i) try_pick_finalist(g_nl_state.qf_winners[i]);
        // Defensive reload fallback: if any QF winner UID was empty/stale, backfill from verified Stage 4 winners!
        for (int i = 0; i < nw && n_picked < 4; ++i) {
            try_pick_finalist(mf_get_team_nation_uid(cw[i]));
        }
        for (int i = 0; i < 4; ++i) g_nl_state.qf_winners[i] = picked_qf[i];

        // Select ONE single host nation among the 4 League A finalists for ALL 4 Stage 5 matches
        // (both Semi-Finals, 3rd Place, and Final -> stadium(s) of that chosen host country!).
        int32_t chosen_host = nl_select_finals_host_pure(
            g_nl_state.qf_winners, g_nl_state.cycle_year, g_nl_state.finals_host_uid);
        g_nl_state.finals_host_uid = chosen_host;
        g_nl_finals_host_nat_uid   = chosen_host;
        g_nl_finals_host_cycle_yr  = g_nl_state.cycle_year;
        g_nl_finals_host_sf_seq    = 0u;

        if (fin_vec.count == 4u) {
            using GameNewFn = void*   (__cdecl*)(uint32_t);
            using CupCtorFn = void*   (__thiscall*)(void*, uint8_t, void*, void*, uint8_t);
            using AttachFn  = uint8_t (__thiscall*)(void*, void*, uint8_t);
            void* cs_mem = reinterpret_cast<GameNewFn>(VA_GAME_NEW)(0x30u);
            void* cs = cs_mem ? reinterpret_cast<CupCtorFn>(VA_CUP_STAGE_CTOR)(cs_mem, NL_STAGE_IDX_FINALS, &fin_vec, nullptr, 0u) : nullptr;
            if (cs) {
                reinterpret_cast<AttachFn>(VA_COMP_ATTACH_STAGE)(c->comp, cs, 1u);
                g_nl_modern_history_active = true;
                if (g_nl_cfg.log_events) {
                    log_newgame_diag("NATIONS_LEAGUE_STAGE5: cycle=%u -> 4-team Finals attached (Jun 04/08, host=%d, teams=%d,%d,%d,%d, cup_w=%d/%d)!",
                                     static_cast<unsigned>(g_nl_state.cycle_year),
                                     chosen_host,
                                     g_nl_state.qf_winners[0], g_nl_state.qf_winners[1],
                                     g_nl_state.qf_winners[2], g_nl_state.qf_winners[3], nw, nl);
                }
            }
        }
        fm_team_vec_destroy(&fin_vec);
        return;
    }

    // 3. Stage 5 Finals Finished -> Record Champion via COMP_HISTORY_MGR & Persist Sidecar!
    if (stg_idx == NL_STAGE_IDX_FINALS) {
        c->handled = true;
        g_nl_modern_history_active = true;
        mf_record_cup_stage_winner_once(c->comp, c->stage);
        int32_t top4[4] = {};
        if (nl_read_stage5_top4_uids(c->stage, top4)) {
            g_nl_state.champion_uid  = top4[0] ? top4[0] : g_nl_state.qf_winners[0];
            g_nl_state.runner_up_uid = top4[1] ? top4[1] : g_nl_state.qf_winners[1];
            g_nl_state.third_uid     = top4[2] ? top4[2] : g_nl_state.qf_winners[2];
            g_nl_state.fourth_uid    = top4[3] ? top4[3] : g_nl_state.qf_winners[3];
        } else {
            void* cw[32]{}; void* cl[32]{}; void* cru[32]{}; void* cdl[32]{};
            int nw = 0, nl = 0, nru = 0, ndl = 0;
            if (wc48_read_cup_stage_outcomes(c->stage, cw, &nw, cl, &nl, cru, &nru, cdl, &ndl) > 0) {
                g_nl_state.champion_uid  = (nw > 0)  ? mf_get_team_nation_uid(cw[0])  : g_nl_state.qf_winners[0];
                g_nl_state.runner_up_uid = (nru > 0) ? mf_get_team_nation_uid(cru[0]) : g_nl_state.qf_winners[1];
                g_nl_state.third_uid     = (ndl > 0) ? mf_get_team_nation_uid(cdl[0]) : g_nl_state.qf_winners[2];
            }
        }
        if (g_nl_state.history_count < 16u && g_nl_state.champion_uid > 0) {
            g_nl_state.history[g_nl_state.history_count++] = {
                g_nl_state.cycle_year, g_nl_state.champion_uid, g_nl_state.runner_up_uid, g_nl_state.third_uid
            };
        }
        ++g_nl_state.cycles_completed;
        if (g_nl_active_fm_path[0]) {
            wchar_t sc[MAX_PATH] = {};
            nl_build_sidecar_path_w(g_nl_active_fm_path, sc, MAX_PATH);
            nl_write_sidecar_atomic_w(sc, g_nl_state);
        }
        if (g_nl_cfg.log_events) {
            log_newgame_diag("NATIONS_LEAGUE_COMPLETE: cycle=%u/%u champ=%d ru=%d third=%d fourth=%d (total_cycles=%u)!",
                             static_cast<unsigned>(g_nl_state.cycle_year),
                             static_cast<unsigned>((g_nl_state.cycle_year + 1u) % 100u),
                             g_nl_state.champion_uid, g_nl_state.runner_up_uid,
                             g_nl_state.third_uid, g_nl_state.fourth_uid,
                             static_cast<unsigned>(g_nl_state.cycles_completed));
        }
    }
}

static void __fastcall hook_nl_confed_s72(void* comp, void* /*edx*/, void* stage) {
    bool is_multistage = nl_comp_has_multistage_nl_layout(comp);
    uint16_t cyr = is_plausible_ptr(comp) ? mf_comp_year(comp) : nl_live_game_year();
    bool active = nl_is_active_for_year(cyr);
    uint8_t stg_idx = is_plausible_ptr(stage) ? reinterpret_cast<const uint8_t*>(stage)[0x08] : 0u;
    if ((active && !g_nl_state.deferred_until_next_cycle) || stg_idx >= 2u || is_multistage) {
        if (!active) {
            // Always-on defensive guard: never fall into vanilla Confed slot72 (which expects 2x4!)
            ++g_nl_defensive_guard_hits;
            return;
        }
        NlSlot72Ctx ctx{ comp, stage, false };
        if (run_guarded_call(&nl_confed_s72_inner, &ctx) && ctx.handled) return;
    }
    if (g_orig_nl_confed_s72) g_orig_nl_confed_s72(comp, stage);
}

// --- Hook 131306::slot[108] (0x00C28790): Nations League 6-tier board/media expectations ---
static uint8_t __fastcall hook_nl_confed_s108(void* comp, void* /*edx*/,
                                              uint8_t idx, void* out_rec, uint8_t* out_tot) {
    uint16_t cyr = is_plausible_ptr(comp) ? mf_comp_year(comp) : nl_live_game_year();
    if (!nl_is_active_for_year(cyr) || g_nl_state.deferred_until_next_cycle) {
        return g_orig_nl_confed_s108 ? g_orig_nl_confed_s108(comp, idx, out_rec, out_tot) : 0u;
    }
    if (out_tot) *out_tot = 6u;
    if (!out_rec) return 1u;
    if (idx >= 6u) return 0u;
    struct Meta { uint16_t cnt; uint32_t stage_id; uint8_t a8; uint8_t a9; };
    static const Meta kMeta[6] = {
        { 1u, 0x14u,                0u,    0u }, // Finals Winner
        { 1u, 0x14u,                1u,    0u }, // Finals Runner-Up
        { 2u, 0x12u,                1u,    0u }, // Finals Semi-Final (3rd/4th)
        { 4u, NL_STAGE_ID_QF_PO,    1u,    0u }, // Quarter-Finals & Play-Offs
        { 4u, NL_STAGE_ID_LEAGUE_A, 0x0Cu, 0u }, // League A Group Stage
        { 4u, NL_STAGE_ID_LEAGUE_B, 0x0Cu, 0u }, // League B/C/D Group Stage
    };
    uint8_t* r = reinterpret_cast<uint8_t*>(out_rec);
    *reinterpret_cast<uint16_t*>(r + 0x00) = kMeta[idx].cnt;
    *reinterpret_cast<uint32_t*>(r + 0x04) = kMeta[idx].stage_id;
    r[0x08] = kMeta[idx].a8;
    r[0x09] = kMeta[idx].a9;
    return 1u;
}

// --- Hook FIFA_RANKINGS::get_match_importance (0x00C48F50): 1.25f (League/PO) / 1.50f (Finals) ---
struct NlFifaImpCtx { void* fixture; int32_t comp_uid; uint8_t stage_idx; };
static void __cdecl nl_read_fixture_meta_inner(void* raw) {
    auto* c = reinterpret_cast<NlFifaImpCtx*>(raw);
    c->comp_uid  = 0;
    c->stage_idx = 0u;
    if (!is_plausible_ptr(c->fixture)) return;
    const uint8_t* fb = reinterpret_cast<const uint8_t*>(c->fixture);
    void* comp = *reinterpret_cast<void* const*>(fb + 0x08);
    if (is_plausible_ptr(comp)) c->comp_uid = safe_get_uid(comp);
    c->stage_idx = fb[0x68];
}

static float __fastcall hook_nl_fifa_get_imp(void* fifa_mgr, void* /*edx*/, void* fixture) {
    float orig_val = g_orig_nl_fifa_get_imp ? g_orig_nl_fifa_get_imp(fifa_mgr, fixture) : 1.0f;
    if (!nl_is_active_for_year(nl_live_game_year()) || !is_plausible_ptr(fixture)) return orig_val;
    NlFifaImpCtx ctx{ fixture, 0, 0u };
    if (run_guarded_call(&nl_read_fixture_meta_inner, &ctx) && ctx.comp_uid == NL_HOST_COMP_UID) {
        return nl_adjust_fifa_importance_pure(orig_val, ctx.comp_uid, ctx.stage_idx, true);
    }
    return orig_val;
}

// --- PRIORITY #0 Hooks: Match Engine Set-Piece Taker NULL Crash Fix (0x00947290 & 0x0091C4D0) ---
struct MeSpRescueCtx { void* team; void* out; };
static void __cdecl me_sp_rescue_inner(void* raw) {
    auto* c = reinterpret_cast<MeSpRescueCtx*>(raw);
    c->out = nl_rescue_set_piece_taker_pure(c->team);
}

static void* __fastcall hook_me_choose_sp_taker(void* match_team, void* /*edx*/, uint8_t arg1, uint8_t arg2) {
    void* res = g_orig_me_choose_sp_taker ? g_orig_me_choose_sp_taker(match_team, arg1, arg2) : nullptr;
    if (res != nullptr) return res;
    // CRITICAL: arg1 == 1 is the penalty-shootout list builder (0x00949354), which expects NULL to terminate!
    if (arg1 != 0u || !is_plausible_ptr(match_team)) return nullptr;

    // 1. Retry with arg2 = 0 (ignores tactical stay-back/lurk flags even when [MATCH_SIM+0xC] != 0!)
    if (arg2 != 0u && g_orig_me_choose_sp_taker) {
        res = g_orig_me_choose_sp_taker(match_team, 0u, 0u);
    }
    // 2. Deterministic 3-tier fallback (on-pitch outfield -> on-pitch any incl. GK -> any valid squad player)
    if (!res) {
        MeSpRescueCtx rctx{ match_team, nullptr };
        if (run_guarded_call(&me_sp_rescue_inner, &rctx)) res = rctx.out;
    }
    if (res) {
        LONG n = InterlockedIncrement(&g_me_sp_taker_rescues);
        if (n <= 8) {
            log_newgame_diag("ME_SET_PIECE_TAKER_RESCUE #%ld: team=%p arg2=%u -> rescued player=%p (prevented 0x0091C4D0 NULL crash!)",
                             n, match_team, static_cast<unsigned>(arg2), res);
        }
    }
    return res;
}

static int __fastcall hook_me_sp_delivery_get(void* match_player, void* /*edx*/) {
    if (!is_plausible_ptr(match_player)) {
        LONG n = InterlockedIncrement(&g_me_91c4d0_null_guards);
        if (n <= 8) {
            log_newgame_diag("ME_0091C4D0_NULL_GUARD #%ld: prevented [NULL+0x68] AV (returned neutral 70)", n);
        }
        return 0x46; // Exact neutral default returned by 0x009362F0
    }
    return g_orig_me_sp_delivery_get ? g_orig_me_sp_delivery_get(match_player) : 0x46;
}

// --- FIX 3 Hook: Past Winners History Filter (0x00AFDB70 -> hides 1992-2017 Confed Cup rows on 131306) ---
static void nl_destroy_game_comp_hist_rec(void* rec) {
    if (!is_plausible_ptr(rec)) return;
    void** vt = *reinterpret_cast<void***>(rec);
    if (!is_plausible_ptr(vt) || !is_plausible_ptr(vt[0])) return;
    using ScalarDelDtorFn = void (__thiscall*)(void*, uint32_t);
    reinterpret_cast<ScalarDelDtorFn>(vt[0])(rec, 1u); // Exact match to 0x007A6680..0x007A6684!
}

static void nl_free_game_mem(void* ptr) {
    if (!ptr) return;
    using GameFreeFn = void (__cdecl*)(void*);
    reinterpret_cast<GameFreeFn>(VA_NL_GAME_FREE)(ptr); // Exact match to 0x007A6687!
}

struct NlHistFilterCtx { void* comp; NlCompHistList* list; int removed; };
static void __cdecl nl_filter_hist_inner(void* raw) {
    auto* c = reinterpret_cast<NlHistFilterCtx*>(raw);
    c->removed = 0;
    if (!is_plausible_ptr(c->comp) || !is_plausible_ptr(c->list)) return;
    if (safe_get_uid(c->comp) != NL_HOST_COMP_UID) return;
    c->removed = nl_filter_comp_history_list_pure(
        c->list, NL_HISTORY_MIN_KEEP_YEAR, &nl_destroy_game_comp_hist_rec, &nl_free_game_mem);
}

static NlCompHistList* __fastcall hook_nl_get_comp_hist_list(void* hist_mgr, void* /*edx*/, void* comp) {
    NlCompHistList* list = g_orig_nl_get_comp_hist_list ? g_orig_nl_get_comp_hist_list(hist_mgr, comp) : nullptr;
    if (!list || !nl_is_active_for_year(nl_live_game_year()) || g_nl_state.deferred_until_next_cycle || !is_plausible_ptr(comp)) {
        return list;
    }
    NlHistFilterCtx ctx{ comp, list, 0 };
    if (run_guarded_call(&nl_filter_hist_inner, &ctx) && ctx.removed > 0) {
        InterlockedExchangeAdd(&g_nl_hist_rows_filtered, ctx.removed);
    }
    return list;
}

// =============================================================================
// 8. Save / Load / Main Menu Lifecycle Callbacks (Wired from dof_mode_mod.h)
// =============================================================================
static void nl_on_return_to_main_menu() {
    g_nl_active_fm_path[0] = L'\0';
    g_nl_cfg.active_in_save = g_nl_cfg.ini_enabled;
    g_nl_modern_history_active = g_nl_cfg.ini_enabled;
    memset(&g_nl_state, 0, sizeof(g_nl_state));
    g_nl_finals_host_nat_uid  = 0;
    g_nl_finals_host_cycle_yr = 0u;
    g_nl_finals_host_sf_seq   = 0u;
    memset(&g_nl_last_league_res,  0, sizeof(g_nl_last_league_res));
    memset(&g_nl_last_stage4_plan, 0, sizeof(g_nl_last_stage4_plan));
    g_nl_has_last_league_res = false;
}

static void nl_on_fm_save_loaded_w(const wchar_t* fm_path) {
    if (!fm_path || !fm_path[0]) return;
    wcsncpy(g_nl_active_fm_path, fm_path, MAX_PATH - 1);
    g_nl_active_fm_path[MAX_PATH - 1] = L'\0';
    wchar_t sc[MAX_PATH] = {};
    nl_build_sidecar_path_w(fm_path, sc, MAX_PATH);
    NlSidecarState parsed{};
    if (nl_read_sidecar_safe_w(sc, parsed)) {
        g_nl_state = parsed;
        g_nl_finals_host_nat_uid  = (parsed.enabled && parsed.finals_host_uid > 0) ? parsed.finals_host_uid : 0;
        g_nl_finals_host_cycle_yr = parsed.cycle_year;
        g_nl_finals_host_sf_seq   = 0u;
        g_nl_cfg.active_in_save = parsed.enabled;
        g_nl_modern_history_active = parsed.enabled && !parsed.deferred_until_next_cycle;
        if (parsed.enabled && g_in_fm2006_host && nl_is_active_for_year(nl_live_game_year())) {
            run_guarded_call(&nl_apply_runtime_branding_inner, nullptr);
        }
    } else {
        // Pre-NL save loaded: honor ini_enabled ONLY at next clean even-year boundary (>= 2018 in retro saves)!
        memset(&g_nl_state, 0, sizeof(g_nl_state));
        g_nl_finals_host_nat_uid  = 0;
        g_nl_finals_host_cycle_yr = 0u;
        g_nl_finals_host_sf_seq   = 0u;
        g_nl_cfg.active_in_save = g_nl_cfg.ini_enabled;
        g_nl_modern_history_active = false;
        if (g_nl_cfg.ini_enabled) {
            g_nl_state.enabled = true;
            g_nl_state.locked  = true;
            g_nl_state.deferred_until_next_cycle = true;
            uint16_t cur_yr = nl_live_game_year();
            uint16_t next_even = static_cast<uint16_t>((cur_yr + 2u) & ~1u);
            if (!era_is_nations_league_enabled() && next_even < 2018u) next_even = 2018u;
            g_nl_state.defer_target_year = next_even;
        }
    }
}

static void nl_on_fm_save_committed_w(const wchar_t* fm_path) {
    if (!fm_path || !fm_path[0]) return;
    wcsncpy(g_nl_active_fm_path, fm_path, MAX_PATH - 1);
    g_nl_active_fm_path[MAX_PATH - 1] = L'\0';
    bool should_persist = nl_is_active_for_year(nl_live_game_year()) ||
                          g_nl_state.cycles_completed > 0u ||
                          g_nl_state.cycle_year >= 2018u;
    if (!should_persist) return;
    g_nl_state.enabled = true;
    g_nl_state.locked  = true;
    wchar_t sc[MAX_PATH] = {};
    nl_build_sidecar_path_w(fm_path, sc, MAX_PATH);
    nl_write_sidecar_atomic_w(sc, g_nl_state);
}

// =============================================================================
// 9. Installer (ZERO NL/Qualifier Hooks Active When [NationsLeague] Enabled=0!)
// =============================================================================
static void install_uefa_nations_league_hooks() {
    nl_load_ini_config();
    if (!g_in_fm2006_host) return;

    // PRIORITY #0 (General FM 2006 Match Engine Crash Fix — active regardless of NL opt-in):
    // Prevents 0xC0000005 @ 0x0091C4D0 ([NULL+0x68]) when 0x00947290 returns NULL to unguarded callers!
    static const uint8_t exp_sp_taker[5]  = { 0x83, 0xEC, 0x18, 0x53, 0x55 };
    static const uint8_t exp_sp_rating[5] = { 0x8B, 0x41, 0x68, 0x85, 0xC0 };
    g_orig_me_choose_sp_taker = reinterpret_cast<MeChooseSpFn>(
        install_hook(VA_NL_ME_CHOOSE_SP_TAKER, exp_sp_taker, sizeof(exp_sp_taker),
                     reinterpret_cast<void*>(&hook_me_choose_sp_taker), true));
    g_orig_me_sp_delivery_get = reinterpret_cast<MeSpDeliveryFn>(
        install_hook(VA_NL_ME_SP_DELIVERY_GET, exp_sp_rating, sizeof(exp_sp_rating),
                     reinterpret_cast<void*>(&hook_me_sp_delivery_get), true));
    log_newgame_diag("ME_SET_PIECE_CRASH_GUARD: sp_taker(0x00947290)=%d sp_rating(0x0091C4D0)=%d",
                     g_orig_me_choose_sp_taker ? 1 : 0, g_orig_me_sp_delivery_get ? 1 : 0);

    // Always-on ultra-lightweight defensive guard on 131306::slot[71] & slot[72] (4B vtable swap only!):
    //   - When Enabled=0 and num_stages <= 2: 100% transparent pass-through to vanilla Confed Cup.
    //   - If an active NL save (num_stages > 2) is loaded after flipping Enabled=1 -> 0: prevents crash!
    auto patch_vt_slot = [](uintptr_t slot_va, uintptr_t expected_orig, void* hook_fn, void** out_orig) -> bool {
        DWORD old_prot = 0;
        uintptr_t cur = *reinterpret_cast<uintptr_t*>(slot_va);
        if (cur != expected_orig) return false;
        if (!VirtualProtect(reinterpret_cast<void*>(slot_va), 4u, PAGE_READWRITE, &old_prot)) return false;
        *out_orig = reinterpret_cast<void*>(cur);
        *reinterpret_cast<uintptr_t*>(slot_va) = reinterpret_cast<uintptr_t>(hook_fn);
        VirtualProtect(reinterpret_cast<void*>(slot_va), 4u, old_prot, &old_prot);
        return true;
    };

    patch_vt_slot(VA_NL_CONFED_VT_SLOT71, 0x00C348B0u, reinterpret_cast<void*>(&hook_nl_confed_s71),
                  reinterpret_cast<void**>(&g_orig_nl_confed_s71));
    patch_vt_slot(VA_NL_CONFED_VT_SLOT72, 0x00C2DD70u, reinterpret_cast<void*>(&hook_nl_confed_s72),
                  reinterpret_cast<void**>(&g_orig_nl_confed_s72));

    // Always-on lightweight pre-hook on 0x004C3F40 (build 'cmps' / 'wrld' top dropdown menu) + DB-ready callback:
    // Transparent pass-through when NL is inactive; ensures Day-1 & dropdown menus NEVER cache "Confederations Cup"
    // when NL is enabled on New Game OR when loading an active NL save!
    g_comp_db_ready_nl_branding_cb = &nl_apply_early_branding_if_active;
    static const uint8_t exp_cmps_menu[6] = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
    g_orig_nl_build_cmps_menu = reinterpret_cast<NlBuildCmpsMenuFn>(
        install_hook(VA_NL_BUILD_CMPS_MENU, exp_cmps_menu, sizeof(exp_cmps_menu),
                     reinterpret_cast<void*>(&hook_nl_build_cmps_menu), true));

    if (!g_nl_cfg.ini_enabled) {
        g_nl_modern_history_active = false;
        log_newgame_diag("Module 46 (UEFA Nations League v1): opt-in OFF ([NationsLeague] Enabled=0 -> 0 NL/qualifier hooks active; defensive guard armed)");
        return;
    }

    g_nl_modern_history_active = true;

    // Active opt-in installation (ONLY when [NationsLeague] Enabled=1!)
    // 1. Patch INTER_FIFA_CONFED constructor defaults -> 2-year even-year cycle (Sep yr+0 .. Jun yr+1, setup=Aug 1 yr+0, post-WC!)
    //    + HOST_SELECTOR 131306 base_year (2001 odd -> 2000 even!)
    //    + WORLD_CUP (1301385) & EURO_CHAMP (1301388) constructors -> setup=Apr 10 yr+0 (AFTER Mar 25 Play-Offs, NEVER yr-1!)
    static const uint8_t exp_nl_md[4]    = { 0x6A, 0x0B, 0x6A, 0x0C }; // Dec 12
    static const uint8_t pat_nl_md[4]    = { 0x6A, 0x07, 0x6A, 0x01 }; // Aug 1 (Aug 2024 / Aug 2026 / Aug 2028 — cleanly AFTER June/July World Cup!)
    static const uint8_t exp_byr[9]      = { 0x66, 0xC7, 0x86, 0xAA, 0x00, 0x00, 0x00, 0xD1, 0x07 };
    static const uint8_t pat_byr[9]      = { 0x66, 0xC7, 0x86, 0xAA, 0x00, 0x00, 0x00, 0xD0, 0x07 }; // 2000 (even!)
    static const uint8_t exp_hs_byr[5]   = { 0x68, 0xD1, 0x07, 0x00, 0x00 }; // HOST_SELECTOR 131306: push 2001 (odd)
    static const uint8_t pat_hs_byr[5]   = { 0x68, 0xD0, 0x07, 0x00, 0x00 }; // HOST_SELECTOR 131306: push 2000 (even!)
    static const uint8_t exp_smon[7]     = { 0xC6, 0x86, 0x85, 0x00, 0x00, 0x00, 0x04 };
    static const uint8_t pat_smon[7]     = { 0xC6, 0x86, 0x85, 0x00, 0x00, 0x00, 0x08 }; // Sep (safe for Jun/Jul/Aug starts!)
    static const uint8_t exp_emon[7]     = { 0xC6, 0x86, 0x87, 0x00, 0x00, 0x00, 0x06 };
    static const uint8_t pat_emon[7]     = { 0xC6, 0x86, 0x87, 0x00, 0x00, 0x00, 0x05 }; // Jun
    static const uint8_t exp_eyr[12]     = { 0x88, 0x86, 0x88, 0x00, 0x00, 0x00, 0x88, 0x86, 0x80, 0x00, 0x00, 0x00 };
    static const uint8_t pat_eyr[12]     = { 0xC6, 0x86, 0x88, 0x00, 0x00, 0x00, 0x01, 0x90, 0x90, 0x90, 0x90, 0x90 }; // end_yr_off=1
    static const uint8_t exp_syroff[7]   = { 0xC6, 0x86, 0xB6, 0x00, 0x00, 0x00, 0xFF };
    static const uint8_t pat_syroff[7]   = { 0xC6, 0x86, 0xB6, 0x00, 0x00, 0x00, 0x00 }; // setup_yr_off=0
    static const uint8_t exp_wc_md[4]    = { 0x6A, 0x0B, 0x6A, 0x14 }; // Dec 20
    static const uint8_t exp_eu_md[4]    = { 0x6A, 0x0B, 0x6A, 0x0A }; // Dec 10
    static const uint8_t pat_apr10_md[4] = { 0x6A, 0x03, 0x6A, 0x0A }; // Apr 10

    int ctor_patched = 0;
    auto try_patch = [&](uintptr_t va, const uint8_t* exp, const uint8_t* pat, size_t n) {
        if (memcmp(reinterpret_cast<const void*>(va), exp, n) == 0) {
            patch_code_bytes(va, pat, n);
            ++ctor_patched;
        }
    };
    try_patch(VA_NL_CONFED_CTOR_SETUP_MD, exp_nl_md,  pat_nl_md,    sizeof(exp_nl_md));
    try_patch(VA_NL_CONFED_CTOR_BASEYR,   exp_byr,    pat_byr,      sizeof(exp_byr));
    try_patch(VA_NL_HOST_SEL_131306_YR,   exp_hs_byr, pat_hs_byr,   sizeof(exp_hs_byr));
    try_patch(VA_NL_CONFED_CTOR_SMON,     exp_smon,   pat_smon,     sizeof(exp_smon));
    try_patch(VA_NL_CONFED_CTOR_EMON,     exp_emon,   pat_emon,     sizeof(exp_emon));
    try_patch(VA_NL_CONFED_CTOR_EYR,      exp_eyr,    pat_eyr,      sizeof(exp_eyr));
    try_patch(VA_NL_CONFED_CTOR_SYROFF,   exp_syroff, pat_syroff,   sizeof(exp_syroff));
    try_patch(VA_NL_WC_CTOR_SETUP_MD,     exp_wc_md,  pat_apr10_md, sizeof(exp_wc_md));
    try_patch(VA_NL_WC_CTOR_SYROFF,       exp_syroff, pat_syroff,   sizeof(exp_syroff));
    try_patch(VA_NL_EURO_CTOR_SETUP_MD,   exp_eu_md,  pat_apr10_md, sizeof(exp_eu_md));
    try_patch(VA_NL_EURO_CTOR_SYROFF,     exp_syroff, pat_syroff,   sizeof(exp_syroff));

    // 2. Hook 131306::slot[69] (4-tier parallel setup), slot[73] (NL calendar dates) & slot[108] (6-tier expectations)
    bool ok69  = patch_vt_slot(VA_NL_CONFED_VT_SLOT69,  0x00C30580u, reinterpret_cast<void*>(&hook_nl_confed_s69),
                               reinterpret_cast<void**>(&g_orig_nl_confed_s69));
    bool ok73  = patch_vt_slot(VA_NL_CONFED_VT_SLOT73,  0x00C28570u, reinterpret_cast<void*>(&hook_nl_confed_s73),
                               reinterpret_cast<void**>(&g_orig_nl_confed_s73));
    bool ok108 = patch_vt_slot(VA_NL_CONFED_VT_SLOT108, 0x00C28790u, reinterpret_cast<void*>(&hook_nl_confed_s108),
                               reinterpret_cast<void**>(&g_orig_nl_confed_s108));

    // 3. Companion UEFA Qualifier Compression: WC_EUROPE (100105) & EURO_QUAL (100109) slot[73]
    bool ok_wcq = patch_vt_slot(VA_NL_WC_EUR_VT_SLOT73, 0x00C3A5A0u, reinterpret_cast<void*>(&hook_nl_wc_eur_s73),
                                reinterpret_cast<void**>(&g_orig_nl_wc_eur_s73));
    bool ok_eq  = patch_vt_slot(VA_NL_EURO_Q_VT_SLOT73, 0x00C23FE0u, reinterpret_cast<void*>(&hook_nl_euro_q_s73),
                                reinterpret_cast<void**>(&g_orig_nl_euro_q_s73));

    // Shift WC_EUROPE & EURO_QUAL Play-Off draw dates from Jun 1 (6A 05 6A 01) -> Nov 20 (6A 0A 6A 14) of yr+1!
    static const uint8_t exp_po_draw[4] = { 0x6A, 0x05, 0x6A, 0x01 };
    static const uint8_t pat_po_draw[4] = { 0x6A, 0x0A, 0x6A, 0x14 };
    if (memcmp(reinterpret_cast<const void*>(0x00C44C00u), exp_po_draw, 4) == 0) {
        patch_code_bytes(0x00C44C00u, pat_po_draw, 4);
    }
    if (memcmp(reinterpret_cast<const void*>(0x00C328ACu), exp_po_draw, 4) == 0) {
        patch_code_bytes(0x00C328ACu, pat_po_draw, 4);
    }

    // Wire RU/EN Nations League STAGE_NAME persistence callback into modern_uecl36 STAGE_NAME hooks!
    g_mf_v02_extra_stage_name_cb = &nl_patch_single_stage_name_if_active;

    // Wire optional MD1 standings dump callback for FM2006_AUDIT_UEFA55_NT=1
    g_comp_audit_nl_md1_cb = [](FILE* f) {
        if (!f) return;
        DbTable* cdb = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
        void* comp = is_plausible_ptr(cdb) ? hook_find_by_uid(cdb, nullptr, 131306) : nullptr;
        NlLeaguePhaseResults res{};
        if (!is_plausible_ptr(comp) || !nl_read_live_league_phase_results(comp, &res)) {
            fprintf(f, "NL_MD1_STANDINGS: unavailable (comp=%p)\n", comp);
            return;
        }
        fprintf(f, "--- NATIONS LEAGUE MD1 LIVE STANDINGS (131306 Stages 0..3) ---\n");
        int played_rows = 0, max_gd = 0, blowout_rows = 0;
        auto dump_grp = [&](const char* tier, int g, const RankedGroupTeam* rows, int cnt) {
            for (int r = 0; r < cnt; ++r) {
                int gd = rows[r].gf - rows[r].ga;
                int agd = gd < 0 ? -gd : gd;
                if (rows[r].played > 0) {
                    ++played_rows;
                    if (agd > max_gd) max_gd = agd;
                    if (agd >= 7) ++blowout_rows;
                }
                int32_t nuid = mf_get_team_nation_uid(rows[r].team);
                void* nat = (nuid > 0) ? find_nation_by_uid(static_cast<uint32_t>(nuid)) : nullptr;
                char nm[48] = {};
                if (is_plausible_ptr(nat)) read_nation_best_name(nat, nm, sizeof(nm));
                fprintf(f, "  %s-G%d: uid=%-8d %-18.18s P=%d W=%d Pts=%d GF=%d GA=%d GD=%+d\n",
                        tier, g + 1, nuid, nm,
                        rows[r].played, rows[r].won, rows[r].pts,
                        rows[r].gf, rows[r].ga, gd);
            }
        };
        for (int g = 0; g < 4; ++g) dump_grp("A", g, res.a_rows[g], 4);
        for (int g = 0; g < 4; ++g) dump_grp("B", g, res.b_rows[g], 4);
        for (int g = 0; g < 4; ++g) dump_grp("C", g, res.c_rows[g], 4);
        for (int g = 0; g < 2; ++g) dump_grp("D", g, res.d_rows[g], res.d_grp_sizes[g]);
        fprintf(f, "NL_MD1_SUMMARY: played_rows=%d max_abs_gd=%d blowouts_ge7=%d\n",
                played_rows, max_gd, blowout_rows);
    };

    // 4. FIFA World Ranking dampening hook (0x00C48F50: 5B exact prologue 83 EC 08 53 56)
    static const uint8_t exp_fifa[5] = { 0x83, 0xEC, 0x08, 0x53, 0x56 };
    g_orig_nl_fifa_get_imp = reinterpret_cast<NlFifaImpFn>(
        install_hook(VA_NL_FIFA_GET_IMP, exp_fifa, sizeof(exp_fifa),
                     reinterpret_cast<void*>(&hook_nl_fifa_get_imp), true));

    // 5. FIX 3: Past Winners read-only filter on 0x00AFDB70 (5B prologue 53 8B 5C 24 08 -> hides 1992-2017 Confed Cup rows!)
    static const uint8_t exp_hist_list[5] = { 0x53, 0x8B, 0x5C, 0x24, 0x08 };
    g_orig_nl_get_comp_hist_list = reinterpret_cast<NlGetHistListFn>(
        install_hook(VA_NL_COMP_HIST_GET_LIST, exp_hist_list, sizeof(exp_hist_list),
                     reinterpret_cast<void*>(&hook_nl_get_comp_hist_list), true));

    g_nl_cfg.hooks_installed = (ok69 && ok73 && ok108 && ok_wcq && ok_eq &&
                                g_orig_nl_fifa_get_imp != nullptr &&
                                g_orig_nl_get_comp_hist_list != nullptr);
    log_newgame_diag("Module 46 (UEFA Nations League v1): ACTIVE (ctor=%d/11 s69=%d s73=%d s108=%d wcq73=%d eq73=%d fifa=%d hist=%d rus=%d)",
                     ctor_patched, ok69 ? 1 : 0, ok73 ? 1 : 0, ok108 ? 1 : 0, ok_wcq ? 1 : 0, ok_eq ? 1 : 0,
                     g_orig_nl_fifa_get_imp ? 1 : 0, g_orig_nl_get_comp_hist_list ? 1 : 0,
                     g_mf_cfg.include_russia_in_europe ? 1 : 0);
}
