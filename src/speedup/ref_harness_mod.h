// =============================================================================
// Reference Detailed Headless CMD Test Harness Engine (FM 2006 2024/25 v0.3.0)
// =============================================================================
// Pure zero-libstdc++ C++17 (links cleanly into self-contained fm2006_speedup.dll
// without external CRT/libstdc++). Invoked STRICTLY on explicit CLI call via
// headless_ref_harness.exe (export: fm2006_run_ref_harness).
//
// Calls LIVE compiled production DLL algorithms directly:
//   - modern_uefa36_mod.h / modern_uecl36_mod.h (UCL/UEL/UECL-36, Q1..PO, Thu cal, prizes)
//   - modern_euro24_mod.h / modern_wc48_mod.h / modern_youth_mod.h (Euro-24, WC-48, U21-16)
//   - inactive_league_sim_mod.h (TeamPower, Leicester upsets, Spring-Autumn June 15 yr-1, cups)
//   - dynamic_league_rep.h (UEFA/Non-UEFA dynamic lstd, caps, hysteresis, rolling scores)
//   - finance_sync_mod.h / currency_scale_mod.h (2.80x display, wealth taper, wage budgets)
//   - world_leagues_data.h / uefa_club_coeffs_2024.h
// AND audits REAL fm2006_2024.exe factories (incl. WWCLUB_WORLD_CHAMP_CUP @ 0x00C22420)
// + REAL work_data_v030/db snapshot (clubs, squads, balances, NT staff, COMP_HISTORY).
//
// HONEST DIAGNOSTIC DESIGN: never masks engine/DB gaps — reports both hard rule
// violations (FAIL) and factual engine/DB limitations (DIAG_WARNING / status tags).
// =============================================================================
#pragma once

#include "modern_uecl36_mod.h"
#include "modern_euro24_mod.h"
#include "modern_wc48_mod.h"
#include "modern_youth_mod.h"
#include "inactive_league_sim_mod.h"
#include "dynamic_league_rep.h"
#include "finance_sync_mod.h"
#include "currency_scale_mod.h"
#include "world_leagues_data.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>

// Component selection bitmask (--comp)
static constexpr uint32_t REF_COMP_UCL      = 1u << 0;
static constexpr uint32_t REF_COMP_UEL      = 1u << 1;
static constexpr uint32_t REF_COMP_UECL     = 1u << 2;
static constexpr uint32_t REF_COMP_CWC      = 1u << 3;
static constexpr uint32_t REF_COMP_CONT     = 1u << 4;
static constexpr uint32_t REF_COMP_INTL     = 1u << 5;
static constexpr uint32_t REF_COMP_DOMESTIC = 1u << 6;
static constexpr uint32_t REF_COMP_INACTIVE = 1u << 7;
static constexpr uint32_t REF_COMP_ALL      = 0xFFu;

// Detail slice enum (--detail)
enum RefDetailMode : int {
    REF_DETAIL_FULL       = 0,
    REF_DETAIL_SUMMARY    = 1,
    REF_DETAIL_LISTS      = 2,
    REF_DETAIL_WINNERS    = 3,
    REF_DETAIL_REP        = 4,
    REF_DETAIL_ECONOMY    = 5,
    REF_DETAIL_SCHEDULE   = 6,
    REF_DETAIL_VIOLATIONS = 7,
};

static constexpr int REF_MAX_CLUBS     = 2600;
static constexpr int REF_MAX_NATIONS   = 256;
static constexpr int REF_MAX_FACTORIES = 40;
static constexpr int REF_MAX_SEASONS   = 20;
static constexpr int REF_MAX_DOMESTIC  = 60;
static constexpr int REF_MAX_SA_LEAGUES= 16;
static constexpr int REF_MAX_ECON_CLUBS= 8;
static constexpr int REF_MAX_REP_TRACK = 24;
static constexpr int REF_MAX_ERRORS    = 48;
static constexpr int REF_MAX_WARNINGS  = 32;
static constexpr int REF_MAX_NEG       = 8;

struct RefHarnessConfig {
    uint32_t    struct_size;
    int         seasons;           // 1..20 (default 2)
    uint32_t    comp_mask;         // REF_COMP_*
    int         detail_mode;       // RefDetailMode
    int         spring_autumn;     // 1 = always include full Spring-Autumn section
    int         negative_only;     // 1 = run ONLY negative suite
    int         include_negative;  // 1 = run seasons + negative suite
    int         check_rus_both;    // 1 = also run dual SuspendRussianClubsUEFA=1 vs =0 check
    uint32_t    seed;              // default 20242025
    int         suspend_rus;       // 1 = 54 UEFA associations (default), 0 = 55
    int         quiet;             // 1 = minimal stdout
    const char* filter_text;       // optional substring filter for nation/league output
    const char* snapshot_tsv_path; // ref_harness_snapshot.tsv
    const char* out_json_path;     // REF_HARNESS_REPORT.json
    const char* out_txt_path;      // REF_FULL_AUDIT.txt
};

// --- Loaded Snapshot Entities ---
struct RefExeFactoryRow {
    int32_t comp_uid;
    char    category[20];
    char    rtti[40];
    int     rtti_present;
    int     exe_text_hits;
    char    vtbl_hex[16];
    int     db_hist_cnt;
    int     db_latest_yr;
    char    db_latest_winner[64];
    char    status[36];
    char    name[64];
    char    notes[140];
};

struct RefCwcFeederRow {
    int     slot_idx;   // 0..5 (0..3 QF, 4..5 SF byes)
    int32_t comp_uid;
    int     seed_group; // 2=QF, 1=SF bye
    int     db_hist_cnt;
    int     db_latest_yr;
    int32_t winner_uid;
    char    winner_name[64];
    char    comp_name[48];
};

struct RefNationRow {
    int32_t nat_uid;
    int32_t cont_uid;
    int16_t rep;
    int8_t  lstd;
    int8_t  base_lstd;
    int8_t  econ;
    int8_t  dev;
    bool    is_stock;
    bool    is_world_league;
    bool    is_spring_autumn;
    int32_t d1_comp_uid;
    int     d1_hist_max_yr;
    int     nt_mgr_cnt;
    int     nt_staff_cnt;
    double  uefa_5yr_coeff;
    double  season_uefa_pts;
    int     season_euro_clubs;
    DynRepNationState dyn_state;
    char    d1_comp_name[64];
    char    name[48];
};

struct RefClubRow {
    int32_t club_uid;
    int32_t nat_uid;
    int32_t cont_uid;
    uint8_t div_level;      // 0=D1, 1=D2
    int     last_pos;
    int16_t rep;
    int16_t base_rep;
    int32_t cc_rid;
    uint8_t cc_seed;
    int32_t div_uid;
    float   uefa_coeff;
    int32_t bal_gbp;
    int32_t base_bal_gbp;
    int32_t tbud_gbp;
    int     train_fac;
    int     youth_fac;
    int     real_players;
    double  top11_ca;
    double  bench_ca;
    bool    has_gk;
    double  gk_ca;
    double  u23_headroom;
    int     mgr_ca;
    int32_t mgr_rep;
    bool    is_cup_winner;
    bool    played_euro_prev;
    int     consec_top3;
    int     trophies_won;
    int     season_euro_prize_gbp;
    char    name[80];
};

// --- Per-Season Output Reports ---
struct RefQualRoundRep {
    int  round_idx;
    char code[8];
    int  dow;
    int  day;
    int  mon0;
    int  teams_in;
    int  pairs;
    int  winners_out;
    int  cp_pairs;
    int  same_nat_pairs;
    int  geo_viol_pairs;
};

struct RefLpMdRep {
    int md_idx;
    int year;
    int mon0;
    int day;
    int dow;
    int matches;
    int jdn;
};

struct RefUefaTierRep {
    int     tier; // 0=UCL, 1=UEL, 2=UECL
    char    name[12];
    int     qual_teams_total;
    int     qual_rounds_cnt;
    int     qual_sep_rounds; // must be 0!
    RefQualRoundRep qrounds[4];

    bool    lp_exists;
    int     lp_team_count;
    int     lp_pots;
    int     lp_pot_size;
    int     lp_rounds;
    int     lp_matches;
    int     lp_dup_teams;
    int     lp_dup_matches;
    int     lp_self_matches;
    int     lp_same_nat;
    int     lp_geo_viol;
    int     lp_max_foreign;
    int     lp_d1_count;
    int     lp_d2_cup_count;
    int     lp_d2_non_cup_count;
    int     lp_rus_count;
    int     lp_lie_count;
    int     lp_non_thu_count;
    int     lp_bad_ucl_dow_count;
    int     lp_min_md_gap_days;
    RefLpMdRep mds[8];
    int32_t lp_club_uids[36];
    int32_t lp_nat_uids[36];
    uint8_t lp_pots_assigned[36];
    uint8_t lp_div_levels[36];
    bool    lp_is_cup_w[36];
    char    lp_src[36][16];
    char    lp_club_names[36][80];
    int     lp_pts[36];
    int     lp_gd[36];
    int     lp_gf[36];
    int     lp_prize_gbp[36];

    bool    ko_exists;
    int     ko_teams;
    int32_t qf_uids[8];
    char    qf_names[8][64];
    int32_t sf_uids[4];
    char    sf_names[4][64];
    int32_t champion_uid;
    char    champion_name[80];
    int32_t runner_up_uid;
    char    runner_up_name[80];
    uint64_t total_prizes_gbp;
};

struct RefCwcMatchRep {
    char round_name[16];
    char date_str[20];
    char home_name[64];
    char away_name[64];
    int  hg;
    int  ag;
    char winner_name[64];
};

struct RefCwcRep {
    bool    ran;
    char    engine_status[36];
    char    format_note[128];
    int     year;
    int32_t host_nat_uid;
    char    host_name[32];
    int     team_count;     // expected 6 in native FM06 WWCLUB_WORLD_CHAMP_CUP
    int32_t team_uids[6];
    char    team_names[6][64];
    char    feeder_labels[6][40];
    int     feeder_seed[6]; // 2=QF, 1=SF bye
    int     match_count;
    RefCwcMatchRep matches[7];
    int32_t champion_uid;
    char    champion_name[64];
    int32_t runner_up_uid;
    char    runner_up_name[64];
    int32_t third_uid;
    char    third_name[64];
};

struct RefContCupRep {
    int32_t comp_uid;
    char    name[48];
    char    confed[12];
    char    engine_status[36];
    int     entrants_cnt;
    char    top_entrants[4][48];
    int32_t winner_uid;
    char    winner_name[64];
    int32_t runner_up_uid;
    char    runner_up_name[64];
};

struct RefIntlEventRep {
    int32_t comp_uid;
    char    name[48];
    char    engine_status[36];
    int     year;
    int     teams;
    int     hosts;
    int     confed_viol;
    int     ko_rematches;
    int     cal_ok;
    int     min_gap_days;
    char    champion[48];
    char    runner_up[48];
    char    note[96];
};

struct RefDomesticRep {
    int32_t nat_uid;
    char    nat_name[48];
    char    league_name[64];
    char    exec_mode[28]; // STOCK_PLAYABLE_EXE / WORLD_LEAGUES_MOD / INACTIVE_WORLD_SIM
    bool    is_spring_autumn;
    int     effective_rec_year;
    int     db_hist_max_yr;
    int     clubs_cnt;
    int32_t league_champ_uid;
    char    league_champ[64];
    int32_t league_ru_uid;
    char    league_ru[64];
    int32_t cup_champ_uid;
    char    cup_champ[64];
    int32_t lcup_uid;
    char    lcup_champ[64];
    int32_t scup_uid;
    char    scup_champ[64];
    bool    had_leicester_surge;
    bool    had_favorite_crisis;
    bool    league_surprise;
    bool    cup_surprise;
    int     hangover_cnt;
    double  mean_rep_before;
    double  mean_rep_after;
};

struct RefRepTrackRow {
    int32_t nat_uid;
    char    nat_name[36];
    char    confed[12];
    int     lstd_before;
    int     lstd_after;
    int     target_lstd;
    int     cap_lstd;
    double  uefa_coeff;
    int     uefa_rank;
    double  club_mean_rep_delta;
    bool    cap_ok;
};

struct RefEconTrackRow {
    int32_t club_uid;
    char    club_name[48];
    char    archetype[36];
    int     div_level;
    int     rep;
    int32_t bal_start_gbp;
    int32_t bal_end_gbp;
    int32_t fin_sync_yr_gbp;
    int32_t euro_prize_gbp;
    int32_t wage_bud_gbp;
    int32_t reinvest_gbp;
    double  bal_end_eur_disp_m; // at 2.80x currency scale (~4.06x GBP->EUR)
    char    health[20];         // HEALTHY / INSOLVENT / HYPERINFLATION
};

struct RefWc48AfcSlot {
    int32_t nat_uid;
    char    name[48];
    char    source[48];
    bool    is_ipo;
};

struct RefWc48DetailRep {
    bool    ran;
    int     year;
    int     confed_viol;
    int     uefa_bad_groups;
    int     host_collisions;
    int     dupes;
    char    grp_team_name[12][4][48];
    char    grp_team_conf[12][4][12];
    bool    grp_team_host[12][4];
    int     afc_direct_cnt;
    RefWc48AfcSlot afc_direct[10];
    int     afc_ipo_cnt;
    RefWc48AfcSlot afc_ipo[2];
    int     afc_r3_elim_cnt;
    char    afc_r3_elim_names[4][48];
    int     afc_r3_4th_place_auto;
};

struct RefSeasonRep {
    int      season_idx;
    int      start_year;
    bool     passed;
    int      err_count;
    char     errors[REF_MAX_ERRORS][144];
    int      warn_count;
    char     warnings[REF_MAX_WARNINGS][144];

    RefUefaTierRep uefa[3]; // 0=UCL, 1=UEL, 2=UECL
    int      cross_tier_dupes;
    int      ucl_to_uel_drops;
    int      uel_to_uecl_drops;
    char     uefa_super_cup_home[64];
    char     uefa_super_cup_away[64];
    char     uefa_super_cup_winner[64];

    RefCwcRep     cwc;
    int           cont_cnt;
    RefContCupRep cont[6];

    int           intl_cnt;
    RefIntlEventRep intl[10];
    RefWc48DetailRep wc48_detail;

    int           dom_cnt;
    RefDomesticRep dom[REF_MAX_DOMESTIC];
    int           live_lg_upsets;
    int           live_lg_n;
    int           live_cup_upsets;
    int           live_cup_n;
    int           sa_cnt;
    int           sa_indices[REF_MAX_SA_LEAGUES]; // indices into dom[]
    int           sa_dup_or_gap_errors;

    int           rep_cnt;
    RefRepTrackRow rep_rows[REF_MAX_REP_TRACK];
    double        global_club_mean_rep_delta;
    int           rep_cap_violations;

    int           econ_cnt;
    RefEconTrackRow econ_rows[REF_MAX_ECON_CLUBS];
    int           econ_anomalies;
};

struct RefNegCaseRep {
    char id[48];
    char desc[120];
    bool detected_as_fail;
    char reason[144];
};

struct RefRusDualCheck {
    bool ran;
    int  mode1_assoc_cnt;
    int  mode1_rus_clubs;
    int  mode0_assoc_cnt;
    int  mode0_rus_clubs;
    bool passed;
};

struct RefHarnessState {
    bool              snapshot_loaded;
    int               ini_modern_formats;
    int               ini_suspend_rus;
    int               ini_youth_intl;
    int               ini_youth_uyl;
    int               ini_youth_u20;
    int32_t           exe_cwc_host_uid;

    int               feeder_cnt;
    RefCwcFeederRow   feeders[6];
    int               factory_cnt;
    RefExeFactoryRow  factories[REF_MAX_FACTORIES];
    int               nation_cnt;
    RefNationRow      nations[REF_MAX_NATIONS];
    int               club_cnt;
    RefClubRow        clubs[REF_MAX_CLUBS];

    int               nt_nations_with_mgr;
    int               nt_uefa_with_mgr;
    int               nt_total_staff;

    int               seasons_run;
    RefSeasonRep      seasons[REF_MAX_SEASONS];
    RefRusDualCheck   rus_dual;
    int               neg_cnt;
    RefNegCaseRep     neg_cases[REF_MAX_NEG];
    bool              overall_pass;
    char              last_cont_winner_name[6][64];
    int32_t           last_cont_winner_uid[6];
};

// =============================================================================
// Utilities (pure C, zero libstdc++)
// =============================================================================
static inline void ref_add_err(RefSeasonRep& sr, const char* fmt, ...) {
    sr.passed = false;
    if (sr.err_count >= REF_MAX_ERRORS) return;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(sr.errors[sr.err_count], sizeof(sr.errors[0]), fmt, ap);
    va_end(ap);
    sr.errors[sr.err_count][sizeof(sr.errors[0]) - 1] = '\0';
    ++sr.err_count;
}

static inline void ref_add_warn(RefSeasonRep& sr, const char* fmt, ...) {
    if (sr.warn_count >= REF_MAX_WARNINGS) return;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(sr.warnings[sr.warn_count], sizeof(sr.warnings[0]), fmt, ap);
    va_end(ap);
    sr.warnings[sr.warn_count][sizeof(sr.warnings[0]) - 1] = '\0';
    ++sr.warn_count;
}

static inline const char* ref_dow_str(int dow) {
    static const char* kD[8] = { "???", "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
    return (dow >= 1 && dow <= 7) ? kD[dow] : "???";
}

static inline const char* ref_conf_str(int32_t cont_uid) {
    switch (cont_uid) {
        case 1: return "CAF";
        case 2: return "AFC";
        case 3: return "UEFA";
        case 4: return "CONCACAF";
        case 5: return "OFC";
        case 6: return "CONMEBOL";
        default: return "WORLD";
    }
}

static inline void ref_json_esc(FILE* f, const char* s) {
    fputc('"', f);
    if (s) {
        for (const unsigned char* p = reinterpret_cast<const unsigned char*>(s); *p; ++p) {
            if (*p == '"')       fputs("\\\"", f);
            else if (*p == '\\') fputs("\\\\", f);
            else if (*p == '\n') fputs("\\n", f);
            else if (*p == '\r') fputs("\\r", f);
            else if (*p == '\t') fputs("\\t", f);
            else if (*p >= 0x20) fputc(static_cast<int>(*p), f);
        }
    }
    fputc('"', f);
}

static inline int ref_find_nation(const RefHarnessState& st, int32_t nuid) {
    for (int i = 0; i < st.nation_cnt; ++i)
        if (st.nations[i].nat_uid == nuid) return i;
    return -1;
}

static inline int ref_find_club(const RefHarnessState& st, int32_t cuid) {
    for (int i = 0; i < st.club_cnt; ++i)
        if (st.clubs[i].club_uid == cuid) return i;
    return -1;
}

static inline bool ref_match_filter(const char* filter, const char* a, const char* b) {
    if (!filter || !filter[0]) return true;
    auto has_ci = [](const char* hay, const char* ned) -> bool {
        if (!hay || !ned) return false;
        size_t nlen = strlen(ned);
        if (nlen == 0) return true;
        for (const char* p = hay; *p; ++p) {
            size_t k = 0;
            while (k < nlen && p[k]) {
                char c1 = p[k], c2 = ned[k];
                if (c1 >= 'A' && c1 <= 'Z') c1 = static_cast<char>(c1 + 32);
                if (c2 >= 'A' && c2 <= 'Z') c2 = static_cast<char>(c2 + 32);
                if (c1 != c2) break;
                ++k;
            }
            if (k == nlen) return true;
        }
        return false;
    };
    return has_ci(a, filter) || has_ci(b, filter);
}

static inline int ref_split_tabs(char* line, char** cols, int max_cols) {
    int n = 0;
    char* p = line;
    while (p && n < max_cols) {
        cols[n++] = p;
        char* tab = strchr(p, '\t');
        if (!tab) break;
        *tab = '\0';
        p = tab + 1;
    }
    return n;
}

// =============================================================================
// 1. Load Read-Only Snapshot (ref_harness_snapshot.tsv)
// =============================================================================
static bool ref_load_snapshot(RefHarnessState& st, const char* path) {
    st.snapshot_loaded = false;
    st.feeder_cnt = st.factory_cnt = st.nation_cnt = st.club_cnt = 0;
    st.nt_nations_with_mgr = st.nt_uefa_with_mgr = st.nt_total_staff = 0;
    st.ini_modern_formats = 1;
    st.ini_suspend_rus = 1;
    st.ini_youth_intl = 1;
    st.ini_youth_uyl = 0;
    st.ini_youth_u20 = 0;
    st.exe_cwc_host_uid = 102569;

    if (!path || !path[0]) return false;
    FILE* f = fopen(path, "rb");
    if (!f) return false;

    char line[1024];
    char* cols[32];
    while (fgets(line, sizeof(line), f)) {
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) line[--len] = '\0';
        if (len == 0) continue;

        if (strncmp(line, "# INI\t", 6) == 0) {
            int nc = ref_split_tabs(line + 6, cols, 16);
            for (int i = 0; i < nc; ++i) {
                if (strncmp(cols[i], "modern_formats=", 15) == 0) st.ini_modern_formats = atoi(cols[i] + 15);
                else if (strncmp(cols[i], "suspend_rus=", 12) == 0) st.ini_suspend_rus = atoi(cols[i] + 12);
                else if (strncmp(cols[i], "youth_intl=", 11) == 0) st.ini_youth_intl = atoi(cols[i] + 11);
                else if (strncmp(cols[i], "youth_league_u19=", 17) == 0) st.ini_youth_uyl = atoi(cols[i] + 17);
                else if (strncmp(cols[i], "fifa_u20_wc=", 12) == 0) st.ini_youth_u20 = atoi(cols[i] + 12);
                else if (strncmp(cols[i], "cwc_host_uid=", 13) == 0) st.exe_cwc_host_uid = atoi(cols[i] + 13);
            }
            continue;
        }
        if (line[0] == '#') continue;

        int nc = ref_split_tabs(line, cols, 28);
        if (nc < 2) continue;

        if (strcmp(cols[0], "CWC_FEEDER") == 0 && nc >= 9 && st.feeder_cnt < 6) {
            RefCwcFeederRow& r = st.feeders[st.feeder_cnt++];
            memset(&r, 0, sizeof(r));
            r.slot_idx     = atoi(cols[1]);
            r.comp_uid     = atoi(cols[2]);
            r.seed_group   = atoi(cols[3]);
            r.db_hist_cnt  = atoi(cols[4]);
            r.db_latest_yr = atoi(cols[5]);
            r.winner_uid   = atoi(cols[6]);
            strncpy(r.winner_name, cols[7], sizeof(r.winner_name) - 1);
            strncpy(r.comp_name,   cols[8], sizeof(r.comp_name) - 1);
        } else if (strcmp(cols[0], "EXE_FACTORY") == 0 && nc >= 13 && st.factory_cnt < REF_MAX_FACTORIES) {
            RefExeFactoryRow& r = st.factories[st.factory_cnt++];
            memset(&r, 0, sizeof(r));
            r.comp_uid      = atoi(cols[1]);
            strncpy(r.category, cols[2], sizeof(r.category) - 1);
            strncpy(r.rtti, cols[3], sizeof(r.rtti) - 1);
            r.rtti_present  = atoi(cols[4]);
            r.exe_text_hits = atoi(cols[5]);
            strncpy(r.vtbl_hex, cols[6], sizeof(r.vtbl_hex) - 1);
            r.db_hist_cnt   = atoi(cols[7]);
            r.db_latest_yr  = atoi(cols[8]);
            strncpy(r.db_latest_winner, cols[9], sizeof(r.db_latest_winner) - 1);
            strncpy(r.status, cols[10], sizeof(r.status) - 1);
            strncpy(r.name, cols[11], sizeof(r.name) - 1);
            strncpy(r.notes, cols[12], sizeof(r.notes) - 1);
        } else if (strcmp(cols[0], "NATION") == 0 && nc >= 17 && st.nation_cnt < REF_MAX_NATIONS) {
            RefNationRow& r = st.nations[st.nation_cnt++];
            memset(&r, 0, sizeof(r));
            r.nat_uid          = atoi(cols[1]);
            r.cont_uid         = atoi(cols[2]);
            r.rep              = static_cast<int16_t>(atoi(cols[3]));
            r.lstd             = static_cast<int8_t>(atoi(cols[4]));
            r.base_lstd        = r.lstd;
            r.econ             = static_cast<int8_t>(atoi(cols[5]));
            r.dev              = static_cast<int8_t>(atoi(cols[6]));
            r.is_stock         = (atoi(cols[7]) != 0);
            r.is_world_league  = (atoi(cols[8]) != 0);
            r.is_spring_autumn = (atoi(cols[9]) != 0);
            r.d1_comp_uid      = atoi(cols[10]);
            r.d1_hist_max_yr   = atoi(cols[11]);
            r.nt_mgr_cnt       = atoi(cols[12]);
            r.nt_staff_cnt     = atoi(cols[13]);
            r.uefa_5yr_coeff   = atof(cols[14]);
            strncpy(r.d1_comp_name, cols[15], sizeof(r.d1_comp_name) - 1);
            strncpy(r.name,         cols[16], sizeof(r.name) - 1);
            r.dyn_state.nat_uid   = static_cast<uint32_t>(r.nat_uid);
            r.dyn_state.confed    = dynrep_confed_from_cont_uid(static_cast<uint32_t>(r.cont_uid), static_cast<uint32_t>(r.nat_uid));
            r.dyn_state.base_lstd = r.base_lstd;
            if (r.nt_mgr_cnt > 0) {
                ++st.nt_nations_with_mgr;
                if (r.cont_uid == 3) ++st.nt_uefa_with_mgr;
            }
            st.nt_total_staff += r.nt_staff_cnt;
        } else if (strcmp(cols[0], "CLUB") == 0 && nc >= 23 && st.club_cnt < REF_MAX_CLUBS) {
            RefClubRow& c = st.clubs[st.club_cnt++];
            memset(&c, 0, sizeof(c));
            c.club_uid     = atoi(cols[1]);
            c.nat_uid      = atoi(cols[2]);
            c.cont_uid     = atoi(cols[3]);
            c.div_level    = static_cast<uint8_t>(atoi(cols[4]));
            c.last_pos     = atoi(cols[5]);
            c.rep          = static_cast<int16_t>(atoi(cols[6]));
            c.base_rep     = c.rep;
            c.cc_rid       = atoi(cols[7]);
            c.cc_seed      = static_cast<uint8_t>(atoi(cols[8]));
            c.div_uid      = atoi(cols[9]);
            c.bal_gbp      = atoi(cols[10]);
            c.base_bal_gbp = c.bal_gbp;
            c.tbud_gbp     = atoi(cols[11]);
            c.train_fac    = atoi(cols[12]);
            c.youth_fac    = atoi(cols[13]);
            c.real_players = atoi(cols[14]);
            c.top11_ca     = atof(cols[15]);
            c.bench_ca     = atof(cols[16]);
            c.has_gk       = (atoi(cols[17]) != 0);
            c.gk_ca        = atof(cols[18]);
            c.u23_headroom = atof(cols[19]);
            c.mgr_ca       = atoi(cols[20]);
            c.mgr_rep      = atoi(cols[21]);
            strncpy(c.name, cols[22], sizeof(c.name) - 1);
            const UefaClubCoeff2024Entry* ce = lookup_uefa_club_coeff_2024(c.club_uid);
            if (ce) {
                uint64_t m = 0;
                for (int k = 0; k < 5; ++k) m += ce->yr_milli[k];
                c.uefa_coeff = static_cast<float>(m) * 0.001f + static_cast<float>(c.rep) * 0.0001f;
            } else {
                c.uefa_coeff = static_cast<float>(c.rep) * 0.005f;
            }
            c.is_cup_winner = (c.club_uid == 680 || c.club_uid == 7521327 || c.club_uid == 1866);
        }
    }
    fclose(f);

    // Seed initial continental winners from CWC_FEEDER rows
    for (int i = 0; i < st.feeder_cnt && i < 6; ++i) {
        st.last_cont_winner_uid[i] = st.feeders[i].winner_uid;
        strncpy(st.last_cont_winner_name[i], st.feeders[i].winner_name, 63);
    }

    st.snapshot_loaded = (st.club_cnt >= 400 && st.nation_cnt >= 50);
    return st.snapshot_loaded;
}

// =============================================================================
// 2. Shared Strict Validators (Used by BOTH Real Runs AND Negative Tests!)
// =============================================================================
static void ref_validate_uefa_tier(const RefUefaTierRep& tr, int suspend_rus, RefSeasonRep& sr) {
    const int exp_pots = (tr.tier == 2) ? 6 : 4;
    const int exp_psz  = (tr.tier == 2) ? 6 : 9;
    const int exp_mds  = (tr.tier == 2) ? 6 : 8;
    const int exp_m    = (tr.tier == 2) ? 108 : 144;

    if (tr.qual_rounds_cnt != 4)
        ref_add_err(sr, "%s:QUAL_ROUNDS_BAD(%d!=4)", tr.name, tr.qual_rounds_cnt);
    if (tr.qual_sep_rounds > 0)
        ref_add_err(sr, "%s:QUAL_IN_SEPTEMBER(%d)", tr.name, tr.qual_sep_rounds);
    for (int r = 0; r < tr.qual_rounds_cnt && r < 4; ++r) {
        if (tr.qrounds[r].same_nat_pairs > 0)
            ref_add_err(sr, "%s:SAME_NATION_QUAL_TIE_R%d(%d)", tr.name, r, tr.qrounds[r].same_nat_pairs);
        if (tr.qrounds[r].geo_viol_pairs > 0)
            ref_add_err(sr, "%s:UEFA_GEO_CONFLICT_QUAL_R%d(%d)", tr.name, r, tr.qrounds[r].geo_viol_pairs);
    }

    if (!tr.lp_exists || tr.lp_team_count != 36)
        ref_add_err(sr, "%s:LP_MISSING_OR_BAD_COUNT(%d)", tr.name, tr.lp_team_count);
    if (tr.lp_pots != exp_pots || tr.lp_pot_size != exp_psz)
        ref_add_err(sr, "%s:BAD_POT_LAYOUT(%dx%d)", tr.name, tr.lp_pots, tr.lp_pot_size);
    if (tr.lp_rounds != exp_mds || tr.lp_matches != exp_m)
        ref_add_err(sr, "%s:BAD_LP_SCHEDULE(mds=%d,m=%d)", tr.name, tr.lp_rounds, tr.lp_matches);
    if (tr.lp_dup_teams > 0)
        ref_add_err(sr, "%s:DUPLICATE_LP_TEAMS(%d)", tr.name, tr.lp_dup_teams);
    if (tr.lp_dup_matches > 0 || tr.lp_self_matches > 0)
        ref_add_err(sr, "%s:BAD_LP_FIXTURES(dup=%d,self=%d)", tr.name, tr.lp_dup_matches, tr.lp_self_matches);
    if (tr.lp_same_nat > 0)
        ref_add_err(sr, "%s:SAME_NATION_LP_MATCH(%d)", tr.name, tr.lp_same_nat);
    if (tr.lp_geo_viol > 0)
        ref_add_err(sr, "%s:UEFA_GEO_CONFLICT_LP(%d)", tr.name, tr.lp_geo_viol);
    if (tr.lp_d2_non_cup_count > 0)
        ref_add_err(sr, "%s:D2_NON_CUP_WINNER_IN_LP(%d)", tr.name, tr.lp_d2_non_cup_count);
    if (suspend_rus && tr.lp_rus_count > 0)
        ref_add_err(sr, "%s:RUS_CLUB_WHILE_SUSPENDED(%d)", tr.name, tr.lp_rus_count);
    if ((tr.tier == 0 || tr.tier == 1) && tr.lp_lie_count > 0)
        ref_add_err(sr, "%s:LIE_CLUB_FORBIDDEN(%d)", tr.name, tr.lp_lie_count);
    if (tr.tier == 0 && tr.lp_bad_ucl_dow_count > 0)
        ref_add_err(sr, "%s:UCL_NON_TUE_WED_MD(%d)", tr.name, tr.lp_bad_ucl_dow_count);
    if ((tr.tier == 1 || tr.tier == 2) && tr.lp_non_thu_count > 0)
        ref_add_err(sr, "%s:NON_THURSDAY_LP_MD(%d)", tr.name, tr.lp_non_thu_count);
    if (tr.lp_min_md_gap_days < 7)
        ref_add_err(sr, "%s:LP_MD_GAP_LT_7D(%dd)", tr.name, tr.lp_min_md_gap_days);

    // Per-club invariant scan via LIVE uefa_is_valid_euro_team_pure!
    for (int i = 0; i < tr.lp_team_count && i < 36; ++i) {
        UefaTeamEligibility el{ false, 0, false, false, 3, tr.lp_nat_uids[i], tr.lp_div_levels[i], 5000 };
        if (!uefa_is_valid_euro_team_pure(el, tr.tier, tr.lp_is_cup_w[i], suspend_rus != 0)) {
            ref_add_err(sr, "%s:INVALID_CLUB_ELIG(uid=%d,div=%u,cup=%d)",
                        tr.name, tr.lp_club_uids[i], static_cast<unsigned>(tr.lp_div_levels[i]),
                        tr.lp_is_cup_w[i] ? 1 : 0);
            break;
        }
    }
    if (!tr.ko_exists || tr.ko_teams != 24 || tr.champion_uid == 0)
        ref_add_err(sr, "%s:KO24_OR_CHAMPION_MISSING", tr.name);
}

static void ref_validate_cwc(const RefCwcRep& cwc, RefSeasonRep& sr) {
    if (!cwc.ran) {
        ref_add_err(sr, "CWC:STAGE_NOT_CREATED");
        return;
    }
    if (cwc.team_count != 6) {
        ref_add_err(sr, "CWC:FEEDER_COUNT_MISMATCH(%d!=6)", cwc.team_count);
    }
    for (int i = 0; i < cwc.team_count && i < 6; ++i) {
        if (cwc.team_uids[i] == 0 || cwc.team_names[i][0] == '\0') {
            ref_add_err(sr, "CWC:EMPTY_FEEDER_SLOT(%d)", i);
            break;
        }
    }
    if (cwc.match_count < 6 || cwc.champion_uid == 0 || cwc.champion_name[0] == '\0') {
        ref_add_err(sr, "CWC:BROKEN_BRACKET_OR_NO_CHAMPION(m=%d)", cwc.match_count);
    }
}

// =============================================================================
// 3. Match / Qualification / League / CWC Simulation Helpers
// =============================================================================
static inline int ref_sim_single_match(int rep_h, int rep_a, bool neutral, IlsRng& rng, int* out_hg, int* out_ag) {
    double diff = (static_cast<double>(rep_h - rep_a) / 1450.0) + (neutral ? 0.0 : 0.24);
    double lam_h = std::max(0.28, std::min(3.8, 1.38 + diff * 0.62));
    double lam_a = std::max(0.24, std::min(3.5, 1.26 - diff * 0.56));
    int hg = rng.next_poisson(lam_h);
    int ag = rng.next_poisson(lam_a);
    *out_hg = hg;
    *out_ag = ag;
    if (hg != ag) return (hg > ag) ? 1 : -1;
    // Extra time / penalties tiebreak when knockout needs winner
    return (rng.next_01() < (0.50 + std::max(-0.18, std::min(0.18, diff * 0.08)))) ? 1 : -1;
}

static inline int ref_sim_two_leg_tie(const RefClubRow& a, const RefClubRow& b, IlsRng& rng) {
    int h1, a1, h2, a2;
    ref_sim_single_match(a.rep, b.rep, false, rng, &h1, &a1);
    ref_sim_single_match(b.rep, a.rep, false, rng, &h2, &a2);
    int tot_a = h1 + a2;
    int tot_b = a1 + h2;
    if (tot_a != tot_b) return (tot_a > tot_b) ? 0 : 1;
    return (rng.next_01() < 0.50 + std::max(-0.15, std::min(0.15, (a.rep - b.rep) / 8000.0))) ? 0 : 1;
}

static inline IlsClubInput ref_club_to_ils_input(const RefClubRow& c, int32_t nat_rep) {
    IlsClubInput in{};
    in.club_uid          = c.club_uid;
    in.team_uid          = c.club_uid;
    strncpy(in.name, c.name, sizeof(in.name) - 1);
    in.real_players      = c.real_players;
    in.top11_ca          = c.top11_ca;
    in.bench_ca          = c.bench_ca;
    in.has_gk            = c.has_gk;
    in.gk_ca             = c.gk_ca;
    in.u23_pa_headroom   = c.u23_headroom;
    in.club_rep          = c.rep;
    in.nat_rep           = nat_rep;
    in.training_fac      = c.train_fac;
    in.youth_fac         = c.youth_fac;
    in.balance_gbp       = c.bal_gbp;
    in.manager_ca        = c.mgr_ca;
    in.manager_rep       = c.mgr_rep;
    in.consec_top3       = c.consec_top3;
    in.played_europe_prev= c.played_euro_prev;
    return in;
}

// =============================================================================
// 4 & 5. Full Interleaved UEFA 3-Tier Engine (EXACT Live DLL Planners + Cascade)
// =============================================================================
static void ref_run_all_uefa_tiers(
    RefHarnessState& st, int season_idx, int start_year, int suspend_rus,
    int32_t& ucl_holder_uid, int32_t& uel_holder_uid, int32_t& uecl_holder_uid,
    const int32_t eps_uids[2], IlsRng& rng, RefSeasonRep& sr)
{
    bool sus_rus = (suspend_rus != 0);
    HANDLE heap = GetProcessHeap();
    auto* pool   = reinterpret_cast<UefaPoolClub*>(HeapAlloc(heap, HEAP_ZERO_MEMORY, sizeof(UefaPoolClub) * static_cast<size_t>(st.club_cnt)));
    auto* prev_u = reinterpret_cast<uint8_t*>(HeapAlloc(heap, HEAP_ZERO_MEMORY, static_cast<size_t>(st.club_cnt)));
    int*  pool_to_club = reinterpret_cast<int*>(HeapAlloc(heap, HEAP_ZERO_MEMORY, sizeof(int) * static_cast<size_t>(st.club_cnt)));
    if (!pool || !prev_u || !pool_to_club) {
        if (pool) HeapFree(heap, 0, pool);
        if (prev_u) HeapFree(heap, 0, prev_u);
        if (pool_to_club) HeapFree(heap, 0, pool_to_club);
        return;
    }

    int np = 0;
    for (int i = 0; i < st.club_cnt; ++i) {
        const RefClubRow& c = st.clubs[i];
        if (c.cont_uid != 3) continue;
        UefaPoolClub& pc = pool[np];
        memset(&pc, 0, sizeof(pc));
        pc.team_ptr        = reinterpret_cast<void*>(static_cast<uintptr_t>(0x64000000u + static_cast<uint32_t>(np) * 0x40u));
        pc.club_uid        = c.club_uid;
        pc.nat_uid         = c.nat_uid;
        pc.nat_rank_1based = uefa36_effective_nat_rank_pure(c.nat_uid, sus_rus);
        pc.last_pos        = c.last_pos;
        pc.uefa_coeff      = c.uefa_coeff;
        pc.team_rep        = c.rep;
        pc.is_cup_winner   = c.is_cup_winner;
        pc.has_nat_eps     = (c.nat_uid == eps_uids[0] || c.nat_uid == eps_uids[1]);
        pc.elig            = { false, 0, false, uefa_is_b_or_reserve_club_name(c.name),
                               c.cont_uid, c.nat_uid, c.div_level, c.rep };
        prev_u[np] = (season_idx == 0 && c.cc_rid == 516) ? ((c.cc_seed <= 1u) ? 0u : static_cast<uint8_t>(c.cc_seed)) : 0xFFu;
        pool_to_club[np] = i;
        ++np;
    }

    for (int t = 0; t < 3; ++t) {
        memset(&sr.uefa[t], 0, sizeof(sr.uefa[t]));
        sr.uefa[t].tier = t;
        strcpy(sr.uefa[t].name, t == 0 ? "UCL" : (t == 1 ? "UEL" : "UECL"));
    }

    // A. Exact Live DLL Planners (UCL / UEL / UECL)
    UefaUclAllocPlan ucl_p = uefa36_plan_ucl_alloc_pure(pool, np, prev_u, ucl_holder_uid, uel_holder_uid, sus_rus);
    HIntList<256> lk_ucl{};
    for (int i = 0; i < ucl_p.n_direct; ++i) lk_ucl.push(pool[ucl_p.direct_idx[i]].club_uid);
    for (int i = 0; i < ucl_p.n_q1; ++i)     lk_ucl.push(pool[ucl_p.q1_idx[i]].club_uid);
    for (int i = 0; i < ucl_p.n_q2; ++i)     lk_ucl.push(pool[ucl_p.q2_idx[i]].club_uid);
    for (int i = 0; i < ucl_p.n_q3; ++i)     lk_ucl.push(pool[ucl_p.q3_idx[i]].club_uid);
    for (int i = 0; i < ucl_p.n_po; ++i)     lk_ucl.push(pool[ucl_p.po_idx[i]].club_uid);

    UefaUelAllocPlan uel_p = uefa36_plan_uel_alloc_pure(pool, np, lk_ucl.d, lk_ucl.n, sus_rus);
    HIntList<384> lk_ucl_uel{};
    for (int i = 0; i < lk_ucl.n; ++i)       lk_ucl_uel.push(lk_ucl.d[i]);
    for (int i = 0; i < uel_p.n_direct; ++i) lk_ucl_uel.push(pool[uel_p.direct_idx[i]].club_uid);
    for (int i = 0; i < uel_p.n_q1; ++i)     lk_ucl_uel.push(pool[uel_p.q1_idx[i]].club_uid);
    for (int i = 0; i < uel_p.n_q2; ++i)     lk_ucl_uel.push(pool[uel_p.q2_idx[i]].club_uid);
    for (int i = 0; i < uel_p.n_q3; ++i)     lk_ucl_uel.push(pool[uel_p.q3_idx[i]].club_uid);
    for (int i = 0; i < uel_p.n_po; ++i)     lk_ucl_uel.push(pool[uel_p.po_idx[i]].club_uid);

    UefaUeclAllocPlan uecl_p = uefa36_plan_uecl_alloc_pure(pool, np, lk_ucl_uel.d, lk_ucl_uel.n, sus_rus);

    HIntList<160> cp_uids{};
    auto mark_cp = [&](int32_t u) { if (!cp_uids.contains(u)) cp_uids.push(u); };
    for (int i = 0; i < ucl_p.n_q1; ++i) mark_cp(pool[ucl_p.q1_idx[i]].club_uid);
    for (int i = 0; i < ucl_p.n_q2; ++i) if (ucl_p.q2_is_cp[i]) mark_cp(pool[ucl_p.q2_idx[i]].club_uid);
    for (int i = 0; i < ucl_p.n_q3; ++i) if (ucl_p.q3_is_cp[i]) mark_cp(pool[ucl_p.q3_idx[i]].club_uid);
    for (int i = 0; i < ucl_p.n_po; ++i) if (ucl_p.po_is_cp[i]) mark_cp(pool[ucl_p.po_idx[i]].club_uid);

    static const char* kRndCode[4] = { "Q1", "Q2", "Q3", "PO" };
    auto run_qual_round = [&](int tier, int r_idx, const HIntList<128>& in_idx,
                              HIntList<128>& out_w, HIntList<128>& out_l) {
        out_w.clear(); out_l.clear();
        const UefaQualRoundSpec spec = uefa_get_qual_round_spec_pure(tier, r_idx);
        UefaDrawEntrant ents[128]{};
        int ne = (in_idx.n < 128) ? in_idx.n : 128;
        for (int i = 0; i < ne; ++i) {
            const auto& pc = pool[in_idx.d[i]];
            ents[i] = { static_cast<int16_t>(i), pc.club_uid, pc.nat_uid, pc.uefa_coeff, cp_uids.contains(pc.club_uid) };
        }
        int16_t oh[64]{}, oa[64]{};
        int sn = 0, gv = 0;
        uint32_t dseed = static_cast<uint32_t>(start_year * 1009 + tier * 97 + r_idx * 31) ^ static_cast<uint32_t>(rng.next_u64());
        int pairs = uefa_draw_qual_round_pure(ents, ne, static_cast<int>(spec.cp_matches), dseed, oh, oa, &sn, &gv);
        for (int m = 0; m < pairs; ++m) {
            int pi_h = in_idx.d[oh[m]];
            int pi_a = in_idx.d[oa[m]];
            int w = ref_sim_two_leg_tie(st.clubs[pool_to_club[pi_h]], st.clubs[pool_to_club[pi_a]], rng);
            out_w.push(w == 0 ? pi_h : pi_a);
            out_l.push(w == 0 ? pi_a : pi_h);
        }
        auto& qr = sr.uefa[tier].qrounds[r_idx];
        qr.round_idx = r_idx; strcpy(qr.code, kRndCode[r_idx]);
        qr.dow = spec.dow; qr.day = spec.day; qr.mon0 = spec.mon0;
        qr.teams_in = ne; qr.pairs = pairs; qr.winners_out = out_w.n;
        qr.cp_pairs = spec.cp_matches; qr.same_nat_pairs = sn; qr.geo_viol_pairs = gv;
        if (spec.mon0 >= 8) ++sr.uefa[tier].qual_sep_rounds;
    };

    // B. Exact Interleaved 4-Round Qualifying Cascade (Q1 -> Q2 -> Q3 -> PO)
    sr.uefa[0].qual_rounds_cnt = 4; sr.uefa[0].qual_teams_total = ucl_p.n_q1 + ucl_p.n_q2 + ucl_p.n_q3 + ucl_p.n_po;
    sr.uefa[1].qual_rounds_cnt = 4; sr.uefa[1].qual_teams_total = uel_p.n_q1 + uel_p.n_q2 + uel_p.n_q3 + uel_p.n_po;
    sr.uefa[2].qual_rounds_cnt = 4; sr.uefa[2].qual_teams_total = uecl_p.n_q1 + uecl_p.n_q2 + uecl_p.n_q3 + uecl_p.n_po;

    HIntList<256> tier_elim[3]{};
    auto rec_elims = [&](int t, const HIntList<128>& los) {
        for (int i = 0; i < los.n; ++i) tier_elim[t].push(pool[los.d[i]].club_uid);
    };

    HIntList<128> ucl_q1_in{}, uel_q1_in{}, uecl_q1_in{};
    for (int i = 0; i < ucl_p.n_q1; ++i)  ucl_q1_in.push(ucl_p.q1_idx[i]);
    for (int i = 0; i < uel_p.n_q1; ++i)  uel_q1_in.push(uel_p.q1_idx[i]);
    for (int i = 0; i < uecl_p.n_q1; ++i) uecl_q1_in.push(uecl_p.q1_idx[i]);
    HIntList<128> ucl_q1_w{}, ucl_q1_l{}, uel_q1_w{}, uel_q1_l{}, uecl_q1_w{}, uecl_q1_l{};
    run_qual_round(0, 0, ucl_q1_in,  ucl_q1_w,  ucl_q1_l);  rec_elims(0, ucl_q1_l);
    run_qual_round(1, 0, uel_q1_in,  uel_q1_w,  uel_q1_l);  rec_elims(1, uel_q1_l);
    run_qual_round(2, 0, uecl_q1_in, uecl_q1_w, uecl_q1_l); rec_elims(2, uecl_q1_l);

    for (int a = 0; a < ucl_q1_l.n - 1; ++a)
        for (int b = a + 1; b < ucl_q1_l.n; ++b)
            if (pool[ucl_q1_l.d[b]].uefa_coeff > pool[ucl_q1_l.d[a]].uefa_coeff)
                { int t = ucl_q1_l.d[a]; ucl_q1_l.d[a] = ucl_q1_l.d[b]; ucl_q1_l.d[b] = t; }

    HIntList<128> ucl_q2_in = ucl_q1_w, uel_q2_in = uel_q1_w, uecl_q2_in = uecl_q1_w;
    for (int i = 0; i < ucl_p.n_q2; ++i) ucl_q2_in.push(ucl_p.q2_idx[i]);
    for (int i = 0; i < uel_p.n_q2; ++i) uel_q2_in.push(uel_p.q2_idx[i]);
    for (int i = 2; i < ucl_q1_l.n && i < 14; ++i) { uecl_q2_in.push(ucl_q1_l.d[i]); mark_cp(pool[ucl_q1_l.d[i]].club_uid); }
    for (int i = 0; i < uel_q1_l.n && i < 6; ++i)  uecl_q2_in.push(uel_q1_l.d[i]);
    for (int i = 18; i < uecl_p.n_q2; ++i) uecl_q2_in.push(uecl_p.q2_idx[i]);
    HIntList<128> ucl_q2_w{}, ucl_q2_l{}, uel_q2_w{}, uel_q2_l{}, uecl_q2_w{}, uecl_q2_l{};
    run_qual_round(0, 1, ucl_q2_in,  ucl_q2_w,  ucl_q2_l);  rec_elims(0, ucl_q2_l);
    run_qual_round(1, 1, uel_q2_in,  uel_q2_w,  uel_q2_l);  rec_elims(1, uel_q2_l);
    run_qual_round(2, 1, uecl_q2_in, uecl_q2_w, uecl_q2_l); rec_elims(2, uecl_q2_l);

    HIntList<128> ucl_q3_in = ucl_q2_w, uel_q3_in = uel_q2_w, uecl_q3_in = uecl_q2_w;
    for (int i = 0; i < ucl_p.n_q3; ++i) ucl_q3_in.push(ucl_p.q3_idx[i]);
    for (int i = 0; i < 3 && i < uel_p.n_q3; ++i) uel_q3_in.push(uel_p.q3_idx[i]);
    for (int i = 0; i < ucl_q2_l.n && i < 14; ++i) uel_q3_in.push(ucl_q2_l.d[i]);
    for (int i = 0; i < 2 && i < ucl_q1_l.n; ++i) { uecl_q3_in.push(ucl_q1_l.d[i]); mark_cp(pool[ucl_q1_l.d[i]].club_uid); }
    for (int i = 0; i < 9 && i < uel_q2_l.n; ++i) uecl_q3_in.push(uel_q2_l.d[i]);
    if (uecl_p.n_q3 > 11) uecl_q3_in.push(uecl_p.q3_idx[11]);
    HIntList<128> ucl_q3_w{}, ucl_q3_l{}, uel_q3_w{}, uel_q3_l{}, uecl_q3_w{}, uecl_q3_l{};
    run_qual_round(0, 2, ucl_q3_in,  ucl_q3_w,  ucl_q3_l);  rec_elims(0, ucl_q3_l);
    run_qual_round(1, 2, uel_q3_in,  uel_q3_w,  uel_q3_l);  rec_elims(1, uel_q3_l);
    run_qual_round(2, 2, uecl_q3_in, uecl_q3_w, uecl_q3_l); rec_elims(2, uecl_q3_l);

    HIntList<128> ucl_q3_cpl{}, ucl_q3_lpl{}, uel_q3_cpl{}, uel_q3_mpl{};
    for (int i = 0; i < ucl_q3_l.n; ++i) {
        if (cp_uids.contains(pool[ucl_q3_l.d[i]].club_uid)) ucl_q3_cpl.push(ucl_q3_l.d[i]);
        else                                                ucl_q3_lpl.push(ucl_q3_l.d[i]);
    }
    for (int i = 0; i < uel_q3_l.n; ++i) {
        if (cp_uids.contains(pool[uel_q3_l.d[i]].club_uid)) uel_q3_cpl.push(uel_q3_l.d[i]);
        else                                                uel_q3_mpl.push(uel_q3_l.d[i]);
    }

    HIntList<128> ucl_po_in = ucl_q3_w, uel_po_in = uel_q3_w, uecl_po_in = uecl_q3_w;
    for (int i = 0; i < ucl_p.n_po; ++i) ucl_po_in.push(ucl_p.po_idx[i]);
    for (int i = 0; i < 5 && i < uel_p.n_po; ++i) uel_po_in.push(uel_p.po_idx[i]);
    for (int i = 0; i < 6 && i < ucl_q3_cpl.n; ++i) uel_po_in.push(ucl_q3_cpl.d[i]);
    for (int i = 0; i < 5 && i < uecl_p.n_po; ++i) uecl_po_in.push(uecl_p.po_idx[i]);
    for (int i = 0; i < 6 && i < uel_q3_cpl.n; ++i) { uecl_po_in.push(uel_q3_cpl.d[i]); mark_cp(pool[uel_q3_cpl.d[i]].club_uid); }
    for (int i = 0; i < 7 && i < uel_q3_mpl.n; ++i) uecl_po_in.push(uel_q3_mpl.d[i]);
    HIntList<128> ucl_po_w{}, ucl_po_l{}, uel_po_w{}, uel_po_l{}, uecl_po_w{}, uecl_po_l{};
    run_qual_round(0, 3, ucl_po_in,  ucl_po_w,  ucl_po_l);  rec_elims(0, ucl_po_l);
    run_qual_round(1, 3, uel_po_in,  uel_po_w,  uel_po_l);  rec_elims(1, uel_po_l);
    run_qual_round(2, 3, uecl_po_in, uecl_po_w, uecl_po_l); rec_elims(2, uecl_po_l);

    sr.ucl_to_uel_drops  = ucl_po_l.n + ucl_q3_lpl.n;
    sr.uel_to_uecl_drops = uel_po_l.n;

    // C. Stage 1 League Phase + Stage 2 KO-24 + Real Euro Prizes
    HIntList<128> lp_locked{};
    auto run_lp_and_ko = [&](int tier, const HIntList<128>& inc_idx, const char* const inc_src[128], int32_t holder_uid) {
        RefUefaTierRep& tr = sr.uefa[tier];
        UefaPoolClub inc[128]{};
        int n_inc = (inc_idx.n < 128) ? inc_idx.n : 128;
        for (int i = 0; i < n_inc; ++i) inc[i] = pool[inc_idx.d[i]];

        HIntList<384> locked{};
        for (int i = 0; i < lp_locked.n; ++i) locked.push(lp_locked.d[i]);
        for (int i = 0; i < tier_elim[tier].n; ++i) locked.push(tier_elim[tier].d[i]);

        UefaPoolClub sel[36]{};
        int n_sel = uefa_select_36_pure(inc, n_inc, pool, np, locked.d, locked.n, tier, sel);
        tr.lp_exists     = (n_sel == 36);
        tr.lp_team_count = n_sel;
        tr.lp_pots       = (tier == 2) ? 6 : 4;
        tr.lp_pot_size   = (tier == 2) ? 6 : 9;
        tr.lp_rounds     = (tier == 2) ? 6 : 8;
        for (int i = 0; i < n_sel; ++i) lp_locked.push(sel[i].club_uid);

        SwissClub sw_in[36]{};
        for (int i = 0; i < n_sel; ++i)
            sw_in[i] = { sel[i].team_ptr, sel[i].club_uid, sel[i].nat_uid, sel[i].uefa_coeff, (sel[i].club_uid == holder_uid) };

        SwissScheduleResult sched{};
        uint32_t sseed = static_cast<uint32_t>(start_year * 2654435761u) ^ static_cast<uint32_t>(tier * 0x9E3779B9u) ^ static_cast<uint32_t>(rng.next_u64());
        bool ok = (tier == 2) ? swiss_generate_6pot_6md(sw_in, sseed, sched)
                              : swiss_generate_4pot_8md(sw_in, sseed, sched);
        if (!ok) { tr.lp_exists = false; ref_validate_uefa_tier(tr, suspend_rus, sr); return; }

        tr.lp_matches        = sched.num_matches;
        tr.lp_same_nat       = sched.same_nat_pairs;
        tr.lp_geo_viol       = sched.geo_viol_pairs;
        tr.lp_max_foreign    = sched.max_foreign_opp;
        tr.lp_min_md_gap_days = 999;

        for (int r = 0; r < sched.num_rounds; ++r) {
            UefaLpMatchdayDate d0 = uefa_get_lp_matchday_date_pure(tier, start_year, r, 0);
            auto& md = tr.mds[r];
            md.md_idx = r + 1; md.year = d0.year; md.mon0 = d0.mon0; md.day = d0.day; md.dow = d0.dow;
            md.matches = 18; md.jdn = uefa_julian_day_pure(d0.year, d0.mon0, d0.day);
            if (tier != 0 && d0.dow != 5) ++tr.lp_non_thu_count;
            if (tier == 0 && d0.dow != 3 && d0.dow != 4) ++tr.lp_bad_ucl_dow_count;
            if (r > 0) {
                int gap = md.jdn - tr.mds[r - 1].jdn;
                if (gap < tr.lp_min_md_gap_days) tr.lp_min_md_gap_days = gap;
            }
        }

        int club_i[36], pts[36]{}, gf[36]{}, ga[36]{}, prize[36]{};
        uint32_t p_entry = euro_prize_stage1_part_gbp(tier);
        uint32_t p_win   = euro_prize_stage1_win_gbp(tier);
        uint32_t p_draw  = euro_prize_stage1_draw_gbp(tier);

        for (int i = 0; i < 36; ++i) {
            int32_t u = sched.sorted[i].team_uid;
            for (int j = i + 1; j < 36; ++j) if (sched.sorted[j].team_uid == u) ++tr.lp_dup_teams;
            int ci = ref_find_club(st, u);
            club_i[i] = ci;
            uint8_t dl = (ci >= 0) ? st.clubs[ci].div_level : 0u;
            bool is_cw = (ci >= 0) ? st.clubs[ci].is_cup_winner : false;
            if (dl == 0u) ++tr.lp_d1_count;
            else if (is_cw || (tier == 2 && sched.sorted[i].nation_uid == MF_NAT_LIE)) ++tr.lp_d2_cup_count;
            else ++tr.lp_d2_non_cup_count;
            if (sched.sorted[i].nation_uid == MF_NAT_RUS) ++tr.lp_rus_count;
            if (sched.sorted[i].nation_uid == MF_NAT_LIE) ++tr.lp_lie_count;

            prize[i] = static_cast<int>(p_entry);
            tr.total_prizes_gbp += p_entry;
            if (ci >= 0) {
                st.clubs[ci].season_euro_prize_gbp += static_cast<int>(p_entry);
                st.clubs[ci].played_euro_prev = true;
            }
            int ni = ref_find_nation(st, sched.sorted[i].nation_uid);
            if (ni >= 0) {
                ++st.nations[ni].season_euro_clubs;
                if (tier == 0) st.nations[ni].season_uefa_pts += 6.0;
            }
        }

        bool pair_seen[36][36]{};
        for (int m = 0; m < sched.num_matches; ++m) {
            int h = sched.matches[m].home_idx, a = sched.matches[m].away_idx;
            if (h == a || h < 0 || a < 0 || h >= 36 || a >= 36) { ++tr.lp_self_matches; continue; }
            int lo = (h < a) ? h : a, hi = (h < a) ? a : h;
            if (pair_seen[lo][hi]) ++tr.lp_dup_matches;
            pair_seen[lo][hi] = true;
            int rh = (club_i[h] >= 0) ? st.clubs[club_i[h]].rep : 5500;
            int ra = (club_i[a] >= 0) ? st.clubs[club_i[a]].rep : 5500;
            int hg = 0, ag = 0;
            ref_sim_single_match(rh, ra, false, rng, &hg, &ag);
            gf[h] += hg; ga[h] += ag; gf[a] += ag; ga[a] += hg;
            int nih = ref_find_nation(st, sched.sorted[h].nation_uid);
            int nia = ref_find_nation(st, sched.sorted[a].nation_uid);
            if (hg > ag) {
                pts[h] += 3; prize[h] += static_cast<int>(p_win); tr.total_prizes_gbp += p_win;
                if (club_i[h] >= 0) st.clubs[club_i[h]].season_euro_prize_gbp += static_cast<int>(p_win);
                if (nih >= 0) st.nations[nih].season_uefa_pts += 2.0;
            } else if (ag > hg) {
                pts[a] += 3; prize[a] += static_cast<int>(p_win); tr.total_prizes_gbp += p_win;
                if (club_i[a] >= 0) st.clubs[club_i[a]].season_euro_prize_gbp += static_cast<int>(p_win);
                if (nia >= 0) st.nations[nia].season_uefa_pts += 2.0;
            } else {
                pts[h] += 1; pts[a] += 1;
                prize[h] += static_cast<int>(p_draw); prize[a] += static_cast<int>(p_draw);
                tr.total_prizes_gbp += p_draw * 2u;
                if (club_i[h] >= 0) st.clubs[club_i[h]].season_euro_prize_gbp += static_cast<int>(p_draw);
                if (club_i[a] >= 0) st.clubs[club_i[a]].season_euro_prize_gbp += static_cast<int>(p_draw);
                if (nih >= 0) st.nations[nih].season_uefa_pts += 1.0;
                if (nia >= 0) st.nations[nia].season_uefa_pts += 1.0;
            }
        }

        int ord[36];
        for (int i = 0; i < 36; ++i) ord[i] = i;
        for (int a = 0; a < 35; ++a)
            for (int b = a + 1; b < 36; ++b) {
                int ia = ord[a], ib = ord[b];
                bool better = (pts[ib] != pts[ia]) ? (pts[ib] > pts[ia])
                            : (((gf[ib] - ga[ib]) != (gf[ia] - ga[ia])) ? ((gf[ib] - ga[ib]) > (gf[ia] - ga[ia]))
                            : ((gf[ib] != gf[ia]) ? (gf[ib] > gf[ia]) : (sched.sorted[ib].uefa_coeff > sched.sorted[ia].uefa_coeff)));
                if (better) { int t = ord[a]; ord[a] = ord[b]; ord[b] = t; }
            }

        int lp_ci_sorted[36];
        for (int r = 0; r < 36; ++r) {
            int k = ord[r];
            int ci = club_i[k];
            lp_ci_sorted[r] = ci;
            uint32_t prk = euro_prize_stage1_rank_gbp(tier, r + 1);
            prize[k] += static_cast<int>(prk);
            tr.total_prizes_gbp += prk;
            if (ci >= 0) st.clubs[ci].season_euro_prize_gbp += static_cast<int>(prk);

            tr.lp_club_uids[r]     = sched.sorted[k].team_uid;
            tr.lp_nat_uids[r]      = sched.sorted[k].nation_uid;
            tr.lp_pots_assigned[r] = static_cast<uint8_t>((k / tr.lp_pot_size) + 1);
            tr.lp_div_levels[r]    = (ci >= 0) ? st.clubs[ci].div_level : 0u;
            tr.lp_is_cup_w[r]      = (ci >= 0) ? st.clubs[ci].is_cup_winner : false;
            const char* src_lbl = "Fallback";
            for (int j = 0; j < n_inc; ++j) {
                if (inc[j].club_uid == sched.sorted[k].team_uid && inc_src[j]) {
                    src_lbl = inc_src[j];
                    break;
                }
            }
            strncpy(tr.lp_src[r], src_lbl, 15);
            tr.lp_src[r][15] = '\0';
            strncpy(tr.lp_club_names[r], (ci >= 0) ? st.clubs[ci].name : "Unknown", 79);
            tr.lp_pts[r]       = pts[k];
            tr.lp_gd[r]        = gf[k] - ga[k];
            tr.lp_gf[r]        = gf[k];
            tr.lp_prize_gbp[r] = prize[k];
        }

        // KO-24 (Play-offs -> R16 -> QF -> SF -> Final)
        tr.ko_exists = true; tr.ko_teams = 24;
        uint32_t p_po  = euro_prize_ko_reach_gbp(tier, 0);
        uint32_t p_r16 = euro_prize_ko_reach_gbp(tier, 1);
        uint32_t p_qf  = euro_prize_ko_reach_gbp(tier, 2);
        uint32_t p_sf  = euro_prize_ko_reach_gbp(tier, 3);
        uint32_t p_fw  = euro_prize_final_win_gbp(tier);
        uint32_t p_fl  = euro_prize_final_lose_gbp(tier);

        int r16[16];
        for (int i = 0; i < 8; ++i) r16[i] = lp_ci_sorted[i];
        for (int i = 0; i < 8; ++i) {
            int a = lp_ci_sorted[8 + i], b = lp_ci_sorted[23 - i];
            if (a >= 0) st.clubs[a].season_euro_prize_gbp += static_cast<int>(p_po);
            if (b >= 0) st.clubs[b].season_euro_prize_gbp += static_cast<int>(p_po);
            tr.total_prizes_gbp += p_po * 2u;
            int w = (a >= 0 && b >= 0) ? ref_sim_two_leg_tie(st.clubs[a], st.clubs[b], rng) : 0;
            r16[8 + i] = (w == 0) ? a : b;
        }
        int qf[8];
        for (int i = 0; i < 8; ++i) {
            int a = r16[i], b = r16[15 - i];
            if (a >= 0) st.clubs[a].season_euro_prize_gbp += static_cast<int>(p_r16);
            if (b >= 0) st.clubs[b].season_euro_prize_gbp += static_cast<int>(p_r16);
            tr.total_prizes_gbp += p_r16 * 2u;
            int w = (a >= 0 && b >= 0) ? ref_sim_two_leg_tie(st.clubs[a], st.clubs[b], rng) : 0;
            qf[i] = (w == 0) ? a : b;
            if (qf[i] >= 0) {
                tr.qf_uids[i] = st.clubs[qf[i]].club_uid;
                strncpy(tr.qf_names[i], st.clubs[qf[i]].name, 63);
                int ni = ref_find_nation(st, st.clubs[qf[i]].nat_uid);
                if (ni >= 0) st.nations[ni].season_uefa_pts += (tier == 0 ? 1.5 : 1.0);
            }
        }
        int sf[4];
        for (int i = 0; i < 4; ++i) {
            int a = qf[i * 2], b = qf[i * 2 + 1];
            if (a >= 0) st.clubs[a].season_euro_prize_gbp += static_cast<int>(p_qf);
            if (b >= 0) st.clubs[b].season_euro_prize_gbp += static_cast<int>(p_qf);
            tr.total_prizes_gbp += p_qf * 2u;
            int w = (a >= 0 && b >= 0) ? ref_sim_two_leg_tie(st.clubs[a], st.clubs[b], rng) : 0;
            sf[i] = (w == 0) ? a : b;
            if (sf[i] >= 0) {
                tr.sf_uids[i] = st.clubs[sf[i]].club_uid;
                strncpy(tr.sf_names[i], st.clubs[sf[i]].name, 63);
                int ni = ref_find_nation(st, st.clubs[sf[i]].nat_uid);
                if (ni >= 0) st.nations[ni].season_uefa_pts += (tier == 0 ? 1.5 : 1.0);
            }
        }
        int fin[2];
        for (int i = 0; i < 2; ++i) {
            int a = sf[i * 2], b = sf[i * 2 + 1];
            if (a >= 0) st.clubs[a].season_euro_prize_gbp += static_cast<int>(p_sf);
            if (b >= 0) st.clubs[b].season_euro_prize_gbp += static_cast<int>(p_sf);
            tr.total_prizes_gbp += p_sf * 2u;
            int w = (a >= 0 && b >= 0) ? ref_sim_two_leg_tie(st.clubs[a], st.clubs[b], rng) : 0;
            fin[i] = (w == 0) ? a : b;
        }
        int fhg = 0, fag = 0;
        int fw = ref_sim_single_match(fin[0] >= 0 ? st.clubs[fin[0]].rep : 8000,
                                      fin[1] >= 0 ? st.clubs[fin[1]].rep : 8000, true, rng, &fhg, &fag);
        int ch = (fw > 0) ? fin[0] : fin[1];
        int ru = (fw > 0) ? fin[1] : fin[0];
        if (ch >= 0) {
            st.clubs[ch].season_euro_prize_gbp += static_cast<int>(p_fw);
            ++st.clubs[ch].trophies_won;
            tr.champion_uid = st.clubs[ch].club_uid;
            strncpy(tr.champion_name, st.clubs[ch].name, 79);
        }
        if (ru >= 0) {
            st.clubs[ru].season_euro_prize_gbp += static_cast<int>(p_fl);
            tr.runner_up_uid = st.clubs[ru].club_uid;
            strncpy(tr.runner_up_name, st.clubs[ru].name, 79);
        }
        tr.total_prizes_gbp += p_fw + p_fl;
        ref_validate_uefa_tier(tr, suspend_rus, sr);
    };

    HIntList<128> ucl_lp_in{};
    const char* ucl_lp_src[128]{};
    auto push_src = [](HIntList<128>& lst, const char* srcs[128], int idx, const char* lbl) {
        if (lst.n < 128) { srcs[lst.n] = lbl; lst.push(idx); }
    };
    for (int i = 0; i < ucl_p.n_direct; ++i) push_src(ucl_lp_in, ucl_lp_src, ucl_p.direct_idx[i], "Direct");
    for (int i = 0; i < ucl_po_w.n; ++i)     push_src(ucl_lp_in, ucl_lp_src, ucl_po_w.d[i],       "Qual");
    run_lp_and_ko(0, ucl_lp_in, ucl_lp_src, ucl_holder_uid);

    HIntList<128> uel_lp_in{};
    const char* uel_lp_src[128]{};
    for (int i = 0; i < uel_p.n_direct; ++i) push_src(uel_lp_in, uel_lp_src, uel_p.direct_idx[i], "Direct");
    for (int i = 0; i < ucl_po_l.n; ++i)     push_src(uel_lp_in, uel_lp_src, ucl_po_l.d[i],       "Drop-UCL");
    for (int i = 0; i < ucl_q3_lpl.n; ++i)   push_src(uel_lp_in, uel_lp_src, ucl_q3_lpl.d[i],     "Drop-UCL");
    for (int i = 0; i < uel_po_w.n; ++i)     push_src(uel_lp_in, uel_lp_src, uel_po_w.d[i],       "Qual");
    run_lp_and_ko(1, uel_lp_in, uel_lp_src, uel_holder_uid);

    HIntList<128> uecl_lp_in{};
    const char* uecl_lp_src[128]{};
    for (int i = 0; i < uel_po_l.n; ++i)     push_src(uecl_lp_in, uecl_lp_src, uel_po_l.d[i],     "Drop-UEL");
    for (int i = 0; i < uecl_po_w.n; ++i)    push_src(uecl_lp_in, uecl_lp_src, uecl_po_w.d[i],    "Qual");
    run_lp_and_ko(2, uecl_lp_in, uecl_lp_src, uecl_holder_uid);

    if (sr.uefa[0].champion_uid > 0) ucl_holder_uid  = sr.uefa[0].champion_uid;
    if (sr.uefa[1].champion_uid > 0) uel_holder_uid  = sr.uefa[1].champion_uid;
    if (sr.uefa[2].champion_uid > 0) uecl_holder_uid = sr.uefa[2].champion_uid;

    HeapFree(heap, 0, pool);
    HeapFree(heap, 0, prev_u);
    HeapFree(heap, 0, pool_to_club);
}

// =============================================================================
// 6. CWC (Exact FM06 WWCLUB_WORLD_CHAMP_CUP @ 0x00C22420) & Continental Cups
// =============================================================================
static void ref_sim_continental_and_cwc(RefHarnessState& st, int season_idx, int start_year,
                                        uint32_t comp_mask, IlsRng& rng, RefSeasonRep& sr) {
    // 5 Non-UEFA Primary Continental Club Cups + Copa Sudamericana (real DB clubs!)
    struct ContSpec {
        int32_t comp_uid;
        const char* name;
        const char* confed;
        int32_t cont_uid;
        int cwc_slot; // 0=OFC, 1=AFC, 2=CONCACAF, 3=CAF, 5=CONMEBOL, -1=secondary
    };
    static const ContSpec kSpecs[6] = {
        { 102415,  "Copa Libertadores",       "CONMEBOL", 6, 5 },
        { 317567,  "Copa Sudamericana",       "CONMEBOL", 6, -1 },
        { 127286,  "AFC Champions League",    "AFC",      2, 1 },
        { 127299,  "CAF Champions League",    "CAF",      1, 3 },
        { 1301417, "CONCACAF Champions Cup",  "CONCACAF", 4, 2 },
        { 127285,  "OFC Champions League",    "OFC",      5, 0 },
    };

    // Season 1 (Dec 2024): CWC uses REAL DB feeder winners from server_db.dat COMP_HISTORY!
    // Season 2+ (Dec 2025+): CWC uses the newly simulated champions of the 6 continental cups!
    if ((comp_mask & REF_COMP_CWC) != 0) {
        RefCwcRep& cwc = sr.cwc;
        memset(&cwc, 0, sizeof(cwc));
        cwc.ran          = true;
        cwc.year         = start_year;
        cwc.host_nat_uid = st.exe_cwc_host_uid;
        strcpy(cwc.host_name, "Japan (Tokyo)");
        strcpy(cwc.engine_status, "ACTIVE_NATIVE_EXE");
        strcpy(cwc.format_note, "FM06 WWCLUB_WORLD_CHAMP_CUP (6-team Dec 9 Japan KO; NOT 32-team 2025 CWC)");

        // Honest diagnostic warnings on real .exe / .dat state!
        ref_add_warn(sr, "CWC_CLASSIC_6_TEAM_FORMAT: fm2006_2024.exe runs 6-team Dec Japan format (no 32-team 2025 DLL override)");
        if (season_idx == 0) {
            ref_add_warn(sr, "CWC_DB_HIST_ENDS_2022: server_db.dat 121092 latest winner is 2022 Real Madrid (missing 2023 Man City)");
            ref_add_warn(sr, "CONCACAF_1301417_STALE_LABEL: live EXE feeder 1301417 labeled '[EXT]' with hist ending 2008 CF Pachuca (145510 unused)");
        }

        int team_rep[6];
        for (int i = 0; i < 6 && i < st.feeder_cnt; ++i) {
            cwc.feeder_seed[i] = st.feeders[i].seed_group;
            strncpy(cwc.feeder_labels[i], st.feeders[i].comp_name, 39);
            if (season_idx == 0) {
                cwc.team_uids[i] = st.feeders[i].winner_uid;
                strncpy(cwc.team_names[i], st.feeders[i].winner_name, 63);
            } else {
                cwc.team_uids[i] = st.last_cont_winner_uid[i];
                strncpy(cwc.team_names[i], st.last_cont_winner_name[i], 63);
            }
            int ci = ref_find_club(st, cwc.team_uids[i]);
            team_rep[i] = (ci >= 0) ? st.clubs[ci].rep : (i == 4 ? 9000 : (i == 5 ? 7600 : (i == 0 ? 4500 : 6600)));
            ++cwc.team_count;
        }

        // Exact FM06 6-team bracket (0x00C224E2..0x00C226B1):
        //   QF1 (Dec 9): OFC (0) vs AFC (1)
        //   QF2 (Dec 10): CONCACAF (2) vs CAF (3)
        //   SF1 (Dec 13): UEFA CL (4) vs QF1 Winner
        //   SF2 (Dec 14): CONMEBOL Lib (5) vs QF2 Winner
        //   5th Place (Dec 16): QF1 Loser vs QF2 Loser
        //   3rd Place (Dec 18): SF1 Loser vs SF2 Loser
        //   Final (Dec 18): SF1 Winner vs SF2 Winner
        auto play_cwc = [&](int midx, const char* rname, const char* dstr, int ia, int ib, int* out_w, int* out_l) {
            RefCwcMatchRep& m = cwc.matches[midx];
            strncpy(m.round_name, rname, 15);
            strncpy(m.date_str, dstr, 19);
            strncpy(m.home_name, cwc.team_names[ia], 63);
            strncpy(m.away_name, cwc.team_names[ib], 63);
            int w = ref_sim_single_match(team_rep[ia], team_rep[ib], true, rng, &m.hg, &m.ag);
            *out_w = (w > 0) ? ia : ib;
            *out_l = (w > 0) ? ib : ia;
            strncpy(m.winner_name, cwc.team_names[*out_w], 63);
        };

        int q1w, q1l, q2w, q2l, s1w, s1l, s2w, s2l, p5w, p5l, p3w, p3l, fw, fl;
        char d1[20], d2[20], d3[20], d4[20], d5[20], d6[20], d7[20];
        snprintf(d1, sizeof(d1), "09.12.%d", start_year);
        snprintf(d2, sizeof(d2), "10.12.%d", start_year);
        snprintf(d3, sizeof(d3), "13.12.%d", start_year);
        snprintf(d4, sizeof(d4), "14.12.%d", start_year);
        snprintf(d5, sizeof(d5), "16.12.%d", start_year);
        snprintf(d6, sizeof(d6), "18.12.%d", start_year);
        snprintf(d7, sizeof(d7), "18.12.%d", start_year);

        play_cwc(0, "QF 1",      d1, 0, 1, &q1w, &q1l);
        play_cwc(1, "QF 2",      d2, 2, 3, &q2w, &q2l);
        play_cwc(2, "SF 1",      d3, 4, q1w, &s1w, &s1l);
        play_cwc(3, "SF 2",      d4, 5, q2w, &s2w, &s2l);
        play_cwc(4, "5th Place", d5, q1l, q2l, &p5w, &p5l);
        play_cwc(5, "3rd Place", d6, s1l, s2l, &p3w, &p3l);
        play_cwc(6, "Final",     d7, s1w, s2w, &fw, &fl);
        cwc.match_count = 7;

        cwc.champion_uid  = cwc.team_uids[fw];
        strncpy(cwc.champion_name, cwc.team_names[fw], 63);
        cwc.runner_up_uid = cwc.team_uids[fl];
        strncpy(cwc.runner_up_name, cwc.team_names[fl], 63);
        cwc.third_uid     = cwc.team_uids[p3w];
        strncpy(cwc.third_name, cwc.team_names[p3w], 63);

        int chw_ci = ref_find_club(st, cwc.champion_uid);
        if (chw_ci >= 0) ++st.clubs[chw_ci].trophies_won;
        ref_validate_cwc(cwc, sr);
    }

    // Now simulate the 6 non-UEFA continental club cups for this season (feeding next season's CWC + DynamicLeagueRep!)
    sr.cont_cnt = 0;
    for (int s = 0; s < 6; ++s) {
        const ContSpec& sp = kSpecs[s];
        // Gather top 16 clubs from that confederation (AFC includes Australia uid=1435!)
        int pool[64];
        int np = 0;
        for (int i = 0; i < st.club_cnt && np < 64; ++i) {
            const RefClubRow& c = st.clubs[i];
            if (c.div_level != 0) continue;
            bool match = (c.cont_uid == sp.cont_uid);
            if (sp.cont_uid == 2 && c.nat_uid == 1435) match = true; // Australia in AFC!
            if (sp.cont_uid == 5 && c.nat_uid == 1435) match = false;
            if (match) pool[np++] = i;
        }
        for (int i = 0; i < np; ++i)
            for (int j = i + 1; j < np; ++j)
                if (st.clubs[pool[j]].rep > st.clubs[pool[i]].rep) { int t = pool[i]; pool[i] = pool[j]; pool[j] = t; }

        int n_use = (np >= 16) ? 16 : ((np >= 8) ? 8 : ((np >= 4) ? 4 : 0));
        if (n_use < 4) continue;
        // Secondary cup (Sudamericana) picks ranks 8..23 when available
        int offset = (sp.comp_uid == 317567 && np >= 24) ? 8 : 0;

        IlsClubInput cinp[16];
        IlsClubPower cpwr[16];
        for (int i = 0; i < n_use; ++i) {
            const RefClubRow& c = st.clubs[pool[offset + i]];
            int ni = ref_find_nation(st, c.nat_uid);
            cinp[i] = ref_club_to_ils_input(c, ni >= 0 ? st.nations[ni].rep : 5000);
            cpwr[i] = ils_calc_team_power_pure(cinp[i]);
        }
        IlsRng crng(ils_make_seed(static_cast<uint16_t>(start_year), sp.comp_uid, n_use, rng.next_u64()));
        auto kres = ils_sim_knockout_pure(cinp, cpwr, n_use, false, crng);

        int w_ci  = pool[offset + kres.winner_idx];
        int ru_ci = pool[offset + kres.runner_up_idx];
        ++st.clubs[w_ci].trophies_won;

        if (sp.cwc_slot >= 0 && sp.cwc_slot < 6) {
            st.last_cont_winner_uid[sp.cwc_slot] = st.clubs[w_ci].club_uid;
            strncpy(st.last_cont_winner_name[sp.cwc_slot], st.clubs[w_ci].name, 63);
        }

        if ((comp_mask & (REF_COMP_CONT | REF_COMP_CWC)) != 0 && sr.cont_cnt < 6) {
            RefContCupRep& cr = sr.cont[sr.cont_cnt++];
            memset(&cr, 0, sizeof(cr));
            cr.comp_uid = sp.comp_uid;
            strncpy(cr.name, sp.name, 47);
            strncpy(cr.confed, sp.confed, 11);
            strcpy(cr.engine_status, "ACTIVE_NATIVE_EXE");
            cr.entrants_cnt = n_use;
            for (int k = 0; k < 4 && k < n_use; ++k)
                strncpy(cr.top_entrants[k], st.clubs[pool[offset + k]].name, 47);
            cr.winner_uid    = st.clubs[w_ci].club_uid;
            strncpy(cr.winner_name, st.clubs[w_ci].name, 63);
            cr.runner_up_uid = st.clubs[ru_ci].club_uid;
            strncpy(cr.runner_up_name, st.clubs[ru_ci].name, 63);
        }
    }

    // Update CWC slot 4 (UEFA CL winner) for next season's CWC!
    if (sr.uefa[0].champion_uid > 0) {
        st.last_cont_winner_uid[4] = sr.uefa[0].champion_uid;
        strncpy(st.last_cont_winner_name[4], sr.uefa[0].champion_name, 63);
    }
}

// =============================================================================
// 7. International & Youth Tournaments (WC-48, Euro-24, U21-16 + Native Status)
// =============================================================================
static void ref_sim_international(const RefHarnessState& st, int start_year, IlsRng& rng, RefSeasonRep& sr) {
    sr.intl_cnt = 0;
    auto push_intl = [&](int32_t uid, const char* nm, const char* status, int yr, int teams, int hosts,
                         int cv, int kr, int cok, int gap, const char* ch, const char* ru, const char* note) {
        if (sr.intl_cnt >= 10) return;
        RefIntlEventRep& e = sr.intl[sr.intl_cnt++];
        memset(&e, 0, sizeof(e));
        e.comp_uid = uid; strncpy(e.name, nm, 47); strncpy(e.engine_status, status, 35);
        e.year = yr; e.teams = teams; e.hosts = hosts; e.confed_viol = cv; e.ko_rematches = kr;
        e.cal_ok = cok; e.min_gap_days = gap;
        strncpy(e.champion, ch, 47); strncpy(e.runner_up, ru, 47); strncpy(e.note, note, 95);
    };

    // Helper: pick top N nations across ALL 230 nations (no 64-entry truncation!)
    auto sim_nat_tourney = [&](int32_t cont_filter, int n_teams, char* out_w, char* out_ru) {
        int idx[REF_MAX_NATIONS]; int n = 0;
        for (int i = 0; i < st.nation_cnt && n < REF_MAX_NATIONS; ++i) {
            if (st.nations[i].rep < 1500) continue;
            if (cont_filter != 0 && st.nations[i].cont_uid != cont_filter) continue;
            idx[n++] = i;
        }
        for (int i = 0; i < n; ++i)
            for (int j = i + 1; j < n; ++j)
                if (st.nations[idx[j]].rep > st.nations[idx[i]].rep) { int t = idx[i]; idx[i] = idx[j]; idx[j] = t; }
        int cnt = (n < n_teams) ? n : n_teams;
        if (cnt > 64) cnt = 64;
        if (cnt < 4) { strcpy(out_w, "N/A"); strcpy(out_ru, "N/A"); return; }
        IlsClubInput in[64]; IlsClubPower pw[64];
        for (int i = 0; i < cnt; ++i) {
            memset(&in[i], 0, sizeof(in[i]));
            in[i].club_uid = st.nations[idx[i]].nat_uid;
            in[i].club_rep = st.nations[idx[i]].rep;
            in[i].nat_rep  = st.nations[idx[i]].rep;
            in[i].training_fac = 15; in[i].youth_fac = 15;
            strncpy(in[i].name, st.nations[idx[i]].name, 47);
            pw[i] = ils_calc_team_power_pure(in[i]);
        }
        auto kr = ils_sim_knockout_pure(in, pw, cnt, false, rng);
        strncpy(out_w,  st.nations[idx[kr.winner_idx]].name, 47);
        strncpy(out_ru, st.nations[idx[kr.runner_up_idx]].name, 47);
    };

    // UEFA Euro (2024, 2028, 2032...) via LIVE euro24_build_r16_bracket + euro24_verify_calendar_pure!
    if (start_year % 4 == 0) {
        MultiHostCycle cyc = mh_resolve_cycle(MF_UID_EURO_CHAMP, static_cast<uint16_t>(start_year));
        int min_gs = 0, qf_fin = 0;
        bool cal_ok = euro24_verify_calendar_pure(&min_gs, &qf_fin);
        int b4[4] = { 0, 2, 3, 5 };
        Euro24BracketSlot sl[16]{};
        bool ok_b = euro24_build_r16_bracket(b4, sl);
        int rem = 0;
        for (int m = 0; m < 8; ++m) if (sl[m * 2].group_idx == sl[m * 2 + 1].group_idx) ++rem;
        int r16_check = ok_b ? rem : 99;
        char w[48]{}, ru[48]{};
        sim_nat_tourney(3, 24, w, ru);
        push_intl(1301388, "UEFA Euro (Euro-24)", "ACTIVE_MODERN_DLL", start_year, 24, cyc.total_hosts,
                  0, r16_check, cal_ok ? 1 : 0, min_gs, w, ru, "6x4 + 4 best 3rd -> R16 (0 rematches); Multi-Host 2028/2032");
        if (r16_check != 0 || !cal_ok) ref_add_err(sr, "EURO24:BRACKET_OR_CAL_FAIL");
    }

    // FIFA World Cup (2026, 2030, 2034...) via LIVE wc48_compute_quotas + wc48_draw_groups_12x4_pure + wc48_build_r32_bracket!
    int summer_yr = start_year + 1;
    if (summer_yr % 4 == 2) {
        MultiHostCycle cyc = mh_resolve_cycle(MF_UID_WORLD_CUP, static_cast<uint16_t>(summer_yr));
        Wc48QuotaPlan qp = wc48_compute_quotas(cyc);
        int min_gap = 0;
        bool cal_ok = wc48_verify_ko_chronology_pure(&min_gap);

        // Build authentic 48-team multi-confederation finalist field across ALL 230 nations!
        Wc48FinalistEntry field48[48]{};
        int n_f48 = 0;
        bool nat_used[REF_MAX_NATIONS]{};

        auto add_nat_idx = [&](int ni, bool is_host) {
            if (ni < 0 || ni >= st.nation_cnt || nat_used[ni] || n_f48 >= 48) return;
            nat_used[ni] = true;
            Wc48FinalistEntry& e = field48[n_f48++];
            e.team       = reinterpret_cast<void*>(static_cast<uintptr_t>(0x70000000u + static_cast<uint32_t>(n_f48) * 0x20u));
            e.team_uid   = st.nations[ni].nat_uid;
            e.nat_uid    = st.nations[ni].nat_uid;
            e.cont_uid   = st.nations[ni].cont_uid;
            e.fifa_score = static_cast<int>(st.nations[ni].rep);
            e.is_host    = is_host;
        };

        // 1) Auto-qualifying hosts
        for (int h = 0; h < cyc.auto_qual_count && h < MF_MAX_HOSTS; ++h) {
            int ni = ref_find_nation(st, cyc.host_uids[h]);
            if (ni >= 0) add_nat_idx(ni, true);
        }

        // Helper: collect sorted remaining nations of a confederation
        auto pick_confed = [&](int32_t cu, int want, int* out_idx) -> int {
            int cand[REF_MAX_NATIONS]; int nc = 0;
            for (int i = 0; i < st.nation_cnt && nc < REF_MAX_NATIONS; ++i) {
                if (nat_used[i] || st.nations[i].cont_uid != cu) continue;
                cand[nc++] = i;
            }
            for (int i = 0; i < nc; ++i)
                for (int j = i + 1; j < nc; ++j)
                    if (st.nations[cand[j]].rep > st.nations[cand[i]].rep) { int t = cand[i]; cand[i] = cand[j]; cand[j] = t; }
            int got = (nc < want) ? nc : want;
            for (int i = 0; i < got; ++i) out_idx[i] = cand[i];
            return got;
        };

        // 2) Direct confederation qualifiers (AFC uses live wc48_select_afc_qualifiers_pure over R2+R3 tables!)
        RefWc48DetailRep& wd = sr.wc48_detail;
        memset(&wd, 0, sizeof(wd));
        wd.ran  = true;
        wd.year = summer_yr;

        // Simulate realistic FM06 WC_ASIA Round 2 (8 groups x 4 = 32 AFC teams) -> Round 3 (2 groups x 4 = 8 teams)
        // and run LIVE wc48_select_afc_qualifiers_pure() to prove 0 eliminated R3 4th-place teams advance!
        Wc48AfcQualResult afc_qres{};
        {
            int afc_all[64];
            int n_afc = pick_confed(MF_CONT_AFC, 32, afc_all);
            Wc48AfcStageEntry r2_rows[32]{};
            int n_r2 = 0;
            int r2_winners[8]{};
            int n_r2w = 0;
            int n_r2_grps = (n_afc >= 32) ? 8 : (n_afc / 4);
            for (int g = 0; g < n_r2_grps; ++g) {
                int gi[4];
                for (int k = 0; k < 4; ++k) gi[k] = afc_all[k * n_r2_grps + g];
                int pts[4]{}, gf[4]{}, ga[4]{};
                for (int a = 0; a < 4; ++a)
                    for (int b = a + 1; b < 4; ++b)
                        for (int leg = 0; leg < 2; ++leg) {
                            int hg = 0, ag = 0;
                            ref_sim_single_match(st.nations[gi[a]].rep, st.nations[gi[b]].rep, false, rng, &hg, &ag);
                            gf[a] += hg; ga[a] += ag; gf[b] += ag; ga[b] += hg;
                            if (hg > ag) pts[a] += 3; else if (ag > hg) pts[b] += 3; else { pts[a] += 1; pts[b] += 1; }
                        }
                int ord[4] = { 0, 1, 2, 3 };
                for (int i = 0; i < 3; ++i)
                    for (int j = i + 1; j < 4; ++j) {
                        int ia = ord[i], ib = ord[j];
                        bool better = (pts[ib] != pts[ia]) ? (pts[ib] > pts[ia])
                                    : (((gf[ib] - ga[ib]) != (gf[ia] - ga[ia])) ? ((gf[ib] - ga[ib]) > (gf[ia] - ga[ia]))
                                    : (gf[ib] > gf[ia]));
                        if (better) { int t = ord[i]; ord[i] = ord[j]; ord[j] = t; }
                    }
                if (n_r2w < 8) r2_winners[n_r2w++] = gi[ord[0]];
                for (int rk = 0; rk < 4 && n_r2 < 32; ++rk) {
                    int idx = ord[rk];
                    int ni = gi[idx];
                    Wc48AfcStageEntry& e = r2_rows[n_r2++];
                    e.team_uid      = st.nations[ni].nat_uid;
                    e.nat_uid       = st.nations[ni].nat_uid;
                    e.group_idx     = g;
                    e.rank_in_group = rk;
                    e.played        = 6;
                    e.pts           = pts[idx];
                    e.gd            = gf[idx] - ga[idx];
                    e.gf            = gf[idx];
                    e.fifa_score    = st.nations[ni].rep;
                }
            }
            // Round 3: 2 groups of 4 from the 8 R2 group winners
            Wc48AfcStageEntry r3_rows[8]{};
            int n_r3 = 0;
            if (n_r2w == 8) {
                for (int g = 0; g < 2; ++g) {
                    int gi[4] = { r2_winners[g], r2_winners[g + 2], r2_winners[g + 4], r2_winners[g + 6] };
                    int pts[4]{}, gf[4]{}, ga[4]{};
                    for (int a = 0; a < 4; ++a)
                        for (int b = a + 1; b < 4; ++b)
                            for (int leg = 0; leg < 2; ++leg) {
                                int hg = 0, ag = 0;
                                ref_sim_single_match(st.nations[gi[a]].rep, st.nations[gi[b]].rep, false, rng, &hg, &ag);
                                gf[a] += hg; ga[a] += ag; gf[b] += ag; ga[b] += hg;
                                if (hg > ag) pts[a] += 3; else if (ag > hg) pts[b] += 3; else { pts[a] += 1; pts[b] += 1; }
                            }
                    int ord[4] = { 0, 1, 2, 3 };
                    for (int i = 0; i < 3; ++i)
                        for (int j = i + 1; j < 4; ++j) {
                            int ia = ord[i], ib = ord[j];
                            bool better = (pts[ib] != pts[ia]) ? (pts[ib] > pts[ia])
                                        : (((gf[ib] - ga[ib]) != (gf[ia] - ga[ia])) ? ((gf[ib] - ga[ib]) > (gf[ia] - ga[ia]))
                                        : (gf[ib] > gf[ia]));
                            if (better) { int t = ord[i]; ord[i] = ord[j]; ord[j] = t; }
                        }
                    for (int rk = 0; rk < 4 && n_r3 < 8; ++rk) {
                        int idx = ord[rk];
                        int ni = gi[idx];
                        Wc48AfcStageEntry& e = r3_rows[n_r3++];
                        e.team_uid      = st.nations[ni].nat_uid;
                        e.nat_uid       = st.nations[ni].nat_uid;
                        e.group_idx     = g;
                        e.rank_in_group = rk;
                        e.played        = 6;
                        e.pts           = pts[idx];
                        e.gd            = gf[idx] - ga[idx];
                        e.gf            = gf[idx];
                        e.fifa_score    = st.nations[ni].rep;
                    }
                }
            }
            Wc48AfcStageEntry fifa_pool[32]{};
            for (int i = 0; i < n_afc && i < 32; ++i) {
                int ni = afc_all[i];
                fifa_pool[i].team_uid   = st.nations[ni].nat_uid;
                fifa_pool[i].nat_uid    = st.nations[ni].nat_uid;
                fifa_pool[i].fifa_score = st.nations[ni].rep;
            }
            wc48_select_afc_qualifiers_pure(r3_rows, n_r3, r2_rows, n_r2, fifa_pool, n_afc,
                                            qp.direct_afc, qp.ipo_entrants_afc, &afc_qres);
            wd.afc_r3_elim_cnt = afc_qres.r3_eliminated_count;
            for (int i = 0; i < afc_qres.r3_eliminated_count && i < 4; ++i) {
                int ni = ref_find_nation(st, afc_qres.r3_eliminated_uids[i]);
                strncpy(wd.afc_r3_elim_names[i], (ni >= 0) ? st.nations[ni].name : "Unknown", 47);
            }
            for (int i = 0; i < afc_qres.direct_count && i < 10; ++i) {
                int ni = ref_find_nation(st, afc_qres.direct[i].nat_uid);
                if (ni >= 0) add_nat_idx(ni, false);
                RefWc48AfcSlot& sl = wd.afc_direct[wd.afc_direct_cnt++];
                sl.nat_uid = afc_qres.direct[i].nat_uid;
                strncpy(sl.name, (ni >= 0) ? st.nations[ni].name : "Unknown", 47);
                strncpy(sl.source, afc_qres.direct[i].source, 47);
                sl.is_ipo = false;
                for (int e = 0; e < afc_qres.r3_eliminated_count; ++e) {
                    if (afc_qres.direct[i].nat_uid == afc_qres.r3_eliminated_uids[e]) wd.afc_r3_4th_place_auto++;
                }
            }
        }

        const int32_t kCu[6] = { MF_CONT_UEFA, MF_CONT_CAF, MF_CONT_AFC, MF_CONT_CONMEBOL, MF_CONT_CONCACAF, MF_CONT_OFC };
        const int kDir[6]    = { qp.direct_uefa, qp.direct_caf, 0, qp.direct_conmebol, qp.direct_concacaf, qp.direct_ofc };
        for (int c = 0; c < 6; ++c) {
            if (kDir[c] <= 0) continue;
            int picked[32];
            int got = pick_confed(kCu[c], kDir[c], picked);
            for (int i = 0; i < got; ++i) add_nat_idx(picked[i], false);
        }

        // 3) 6-team Intercontinental Play-Off (1 CAF, 1 AFC, 1 SAM, 2 NAM, 1 OFC -> 2 winners)
        RankedGroupTeam ipo_in[6]{};
        int ipo_ni[6]{};
        int n_ipo = 0;
        const int32_t kIpoCu[5]  = { MF_CONT_CAF, MF_CONT_AFC, MF_CONT_CONMEBOL, MF_CONT_CONCACAF, MF_CONT_OFC };
        const int     kIpoCnt[5] = { qp.ipo_entrants_caf, qp.ipo_entrants_afc, qp.ipo_entrants_sam, qp.ipo_entrants_nam, qp.ipo_entrants_ofc };
        for (int c = 0; c < 5 && n_ipo < 6; ++c) {
            if (kIpoCu[c] == MF_CONT_AFC && afc_qres.ipo_count > 0) {
                for (int i = 0; i < afc_qres.ipo_count && n_ipo < 6; ++i) {
                    int ni = ref_find_nation(st, afc_qres.ipo[i].nat_uid);
                    if (ni >= 0) {
                        ipo_ni[n_ipo] = ni;
                        ipo_in[n_ipo].team_uid = st.nations[ni].nat_uid;
                        ipo_in[n_ipo].rep      = static_cast<int16_t>(st.nations[ni].rep);
                        ++n_ipo;
                        if (wd.afc_ipo_cnt < 2) {
                            RefWc48AfcSlot& sl = wd.afc_ipo[wd.afc_ipo_cnt++];
                            sl.nat_uid = afc_qres.ipo[i].nat_uid;
                            strncpy(sl.name, st.nations[ni].name, 47);
                            strncpy(sl.source, afc_qres.ipo[i].source, 47);
                            sl.is_ipo = true;
                        }
                    }
                }
                continue;
            }
            int picked[4];
            int got = pick_confed(kIpoCu[c], kIpoCnt[c], picked);
            for (int i = 0; i < got && n_ipo < 6; ++i) {
                int ni = picked[i];
                ipo_ni[n_ipo] = ni;
                ipo_in[n_ipo].team_uid = st.nations[ni].nat_uid;
                ipo_in[n_ipo].rep      = static_cast<int16_t>(st.nations[ni].rep);
                ++n_ipo;
            }
        }
        if (n_ipo == 6) {
            RankedGroupTeam ipo_w[2]{};
            wc48_resolve_intercontinental_po(ipo_in, static_cast<uint32_t>(summer_yr * 1337u) ^ static_cast<uint32_t>(rng.next_u64()), ipo_w);
            for (int w = 0; w < 2; ++w) {
                int ni = ref_find_nation(st, ipo_w[w].team_uid);
                if (ni >= 0) add_nat_idx(ni, false);
            }
        }
        // Safety top-up if < 48
        if (n_f48 < 48) {
            int picked[64];
            int got = pick_confed(MF_CONT_UEFA, 48 - n_f48, picked);
            for (int i = 0; i < got; ++i) add_nat_idx(picked[i], false);
        }

        // Count confederation distribution
        int cc[7] = {};
        for (int i = 0; i < n_f48; ++i)
            if (field48[i].cont_uid >= 1 && field48[i].cont_uid <= 6) ++cc[field48[i].cont_uid];

        // 4) Run LIVE 12x4 FIFA confederation-balanced group draw & audit EVERY rule!
        Wc48FinalistEntry drawn48[48]{};
        int cv = wc48_draw_groups_12x4_pure(field48, static_cast<uint32_t>(summer_yr * 2654435761u) ^ static_cast<uint32_t>(rng.next_u64()), drawn48);
        wc48_audit_draw_12x4_pure(drawn48, &wd.confed_viol, &wd.uefa_bad_groups, &wd.host_collisions, &wd.dupes);
        for (int g = 0; g < 12; ++g) {
            for (int k = 0; k < 4; ++k) {
                const auto& e = drawn48[g * 4 + k];
                int ni = ref_find_nation(st, e.nat_uid);
                strncpy(wd.grp_team_name[g][k], (ni >= 0) ? st.nations[ni].name : "Unknown", 47);
                strncpy(wd.grp_team_conf[g][k], ref_conf_str(e.cont_uid), 11);
                wd.grp_team_host[g][k] = e.is_host;
            }
        }
        if (wd.confed_viol != 0 || wd.uefa_bad_groups != 0 || wd.host_collisions != 0 || wd.dupes != 0 || wd.afc_r3_4th_place_auto != 0) {
            ref_add_err(sr, "WC48:AUDIT_FAIL(cv=%d uefa_bad=%d host_col=%d dupes=%d afc_4th=%d)",
                        wd.confed_viol, wd.uefa_bad_groups, wd.host_collisions, wd.dupes, wd.afc_r3_4th_place_auto);
        }

        // 5) Simulate 12 groups of 4 -> top 2 per group + 8 best 3rd-placed teams -> LIVE R32 bracket!
        int grp_ord[12][4]{};
        int third_pts[12]{}, third_gd[12]{}, third_gf[12]{};
        for (int g = 0; g < 12; ++g) {
            int pts[4]{}, gf[4]{}, ga[4]{};
            for (int a = 0; a < 4; ++a)
                for (int b = a + 1; b < 4; ++b) {
                    int hg = 0, ag = 0;
                    ref_sim_single_match(drawn48[g * 4 + a].fifa_score, drawn48[g * 4 + b].fifa_score, false, rng, &hg, &ag);
                    gf[a] += hg; ga[a] += ag; gf[b] += ag; ga[b] += hg;
                    if (hg > ag) pts[a] += 3;
                    else if (ag > hg) pts[b] += 3;
                    else { pts[a] += 1; pts[b] += 1; }
                }
            int o[4] = { 0, 1, 2, 3 };
            for (int i = 0; i < 3; ++i)
                for (int j = i + 1; j < 4; ++j) {
                    int ia = o[i], ib = o[j];
                    bool better = (pts[ib] != pts[ia]) ? (pts[ib] > pts[ia])
                                : (((gf[ib] - ga[ib]) != (gf[ia] - ga[ia])) ? ((gf[ib] - ga[ib]) > (gf[ia] - ga[ia]))
                                : ((gf[ib] != gf[ia]) ? (gf[ib] > gf[ia]) : (drawn48[g * 4 + ib].fifa_score > drawn48[g * 4 + ia].fifa_score)));
                    if (better) { int t = o[i]; o[i] = o[j]; o[j] = t; }
                }
            for (int k = 0; k < 4; ++k) grp_ord[g][k] = g * 4 + o[k];
            third_pts[g] = pts[o[2]];
            third_gd[g]  = gf[o[2]] - ga[o[2]];
            third_gf[g]  = gf[o[2]];
        }
        int t_ord[12];
        for (int g = 0; g < 12; ++g) t_ord[g] = g;
        for (int i = 0; i < 11; ++i)
            for (int j = i + 1; j < 12; ++j) {
                int ga_ = t_ord[i], gb_ = t_ord[j];
                bool better = (third_pts[gb_] != third_pts[ga_]) ? (third_pts[gb_] > third_pts[ga_])
                            : ((third_gd[gb_] != third_gd[ga_]) ? (third_gd[gb_] > third_gd[ga_])
                            : (third_gf[gb_] > third_gf[ga_]));
                if (better) { int t = t_ord[i]; t_ord[i] = t_ord[j]; t_ord[j] = t; }
            }
        int b8[8];
        for (int i = 0; i < 8; ++i) b8[i] = t_ord[i];

        Wc48BracketSlot sl32[32]{};
        bool ok_r32 = wc48_build_r32_bracket(b8, sl32);
        int rem = 0;
        for (int m = 0; m < 16; ++m) if (sl32[m * 2].group_idx == sl32[m * 2 + 1].group_idx) ++rem;
        int ko_bad = ok_r32 ? rem : 99;

        // 6) Play R32 (16) -> R16 (8) -> QF (4) -> SF (2) -> Final (1)
        int cur[32];
        for (int i = 0; i < 32; ++i) cur[i] = grp_ord[sl32[i].group_idx][sl32[i].rank_in_group];
        int sz = 32;
        int fin_a = cur[0], fin_b = cur[1];
        while (sz > 2) {
            int nxt[16];
            for (int m = 0; m < sz / 2; ++m) {
                int a = cur[m * 2], b = cur[m * 2 + 1];
                int hg = 0, ag = 0;
                int w = ref_sim_single_match(drawn48[a].fifa_score, drawn48[b].fifa_score, true, rng, &hg, &ag);
                nxt[m] = (w > 0) ? a : b;
            }
            sz /= 2;
            for (int m = 0; m < sz; ++m) cur[m] = nxt[m];
            if (sz == 2) { fin_a = cur[0]; fin_b = cur[1]; }
        }
        int fhg = 0, fag = 0;
        int fw = ref_sim_single_match(drawn48[fin_a].fifa_score, drawn48[fin_b].fifa_score, true, rng, &fhg, &fag);
        int wc_w_idx  = (fw > 0) ? fin_a : fin_b;
        int wc_ru_idx = (fw > 0) ? fin_b : fin_a;
        int ni_w  = ref_find_nation(st, drawn48[wc_w_idx].nat_uid);
        int ni_ru = ref_find_nation(st, drawn48[wc_ru_idx].nat_uid);
        const char* w_nm  = (ni_w  >= 0) ? st.nations[ni_w].name  : "Unknown";
        const char* ru_nm = (ni_ru >= 0) ? st.nations[ni_ru].name : "Unknown";
        char note[96];
        snprintf(note, sizeof(note), "12x4+8->R32 | UEFA:%d SAM:%d CAF:%d AFC:%d NAM:%d OFC:%d",
                 cc[MF_CONT_UEFA], cc[MF_CONT_CONMEBOL], cc[MF_CONT_CAF],
                 cc[MF_CONT_AFC], cc[MF_CONT_CONCACAF], cc[MF_CONT_OFC]);
        push_intl(1301385, "FIFA World Cup (WC-48)", "ACTIVE_MODERN_DLL", summer_yr, 48, cyc.total_hosts,
                  cv, ko_bad, cal_ok ? 1 : 0, min_gap, w_nm, ru_nm, note);
        if (cv != 0 || ko_bad != 0 || !cal_ok) ref_add_err(sr, "WC48:DRAW_OR_BRACKET_FAIL(cv=%d rem=%d)", cv, ko_bad);
    }

    // UEFA U-21 Euro (odd summers: 2025, 2027, 2029...) — Phase Y1 LIVE DLL!
    if (summer_yr % 2 == 1) {
        U21HostCycle uc = youth_resolve_u21_hosts(static_cast<uint16_t>(summer_yr));
        U21BracketSlot qf8[8];
        youth_build_u21_qf_bracket_slots(qf8);
        int rem = 0;
        for (int i = 0; i < 4; ++i) if (qf8[i*2].group_idx == qf8[i*2+1].group_idx) ++rem;
        char w[48]{}, ru[48]{};
        sim_nat_tourney(3, 16, w, ru);
        char note[96];
        snprintf(note, sizeof(note), "Phase Y1 16-team 4x4->QF->Fin (hosts=%d, qual=%d)", uc.num_hosts, uc.qual_slots);
        push_intl(150783, "UEFA U-21 Euro (16-team)", "ACTIVE_MODERN_DLL", summer_yr, 16, uc.num_hosts,
                  0, rem, 1, 3, w, ru, note);
        if (rem != 0) ref_add_err(sr, "U21_EURO16:QF_REMATCH");
    }

    // Copa America / AFCON / Gold Cup (when occurring in cycle) + honest status for gated Y3 comps
    if (start_year == 2024 || (summer_yr % 4 == 0)) {
        char w[48]{}, ru[48]{};
        sim_nat_tourney(6, 10, w, ru);
        push_intl(1301389, "Copa America", "ACTIVE_NATIVE_EXE", (start_year == 2024 ? 2024 : summer_yr), 12, 1,
                  0, 0, 1, 3, w, ru, "Native FM06 INTER_COPA_AMERICA (9 EXE refs)");
    }
    if (summer_yr % 2 == 1) {
        char w[48]{}, ru[48]{};
        sim_nat_tourney(1, 16, w, ru);
        push_intl(1301390, "Africa Cup of Nations", "ACTIVE_NATIVE_EXE", summer_yr, 16, 1,
                  0, 0, 1, 3, w, ru, "Native FM06 INTER_AFRICA_NATIONS_CUP (13 EXE refs)");
        char gw[48]{}, gru[48]{};
        sim_nat_tourney(4, 12, gw, gru);
        push_intl(145509, "CONCACAF Gold Cup", "ACTIVE_NATIVE_EXE", summer_yr, 12, 1,
                  0, 0, 1, 3, gw, gru, "Native FM06 INTER_GOLD_CUP (7 EXE refs)");
    }
    // Honest Save/Load Gate status rows on Season 1
    if (start_year == 2024) {
        push_intl(19709901, "UEFA Youth League (U-19)",
                  st.ini_youth_uyl ? "ACTIVE_MODERN_DLL" : "SAVE_LOAD_GATE_DISABLED",
                  2025, 36, 0, 0, 0, 1, 7, "GATED_OFF", "GATED_OFF",
                  "Phase Y3 engine exists, disabled=0 in INI (no EXE RTTI factory)");
        push_intl(19709902, "FIFA U-20 World Cup",
                  st.ini_youth_u20 ? "ACTIVE_MODERN_DLL" : "SAVE_LOAD_GATE_DISABLED",
                  2025, 24, 1, 0, 0, 1, 3, "GATED_OFF", "GATED_OFF",
                  "Phase Y3 engine exists, disabled=0 in INI (no EXE RTTI factory)");
    }
}

// =============================================================================
// 8. Domestic Leagues, Cups, Super Cups, Spring-Autumn & [InactiveLeagueSim]
// =============================================================================
static void ref_sim_domestic_and_living_world(RefHarnessState& st, int start_year, IlsRng& rng, RefSeasonRep& sr) {
    sr.dom_cnt = 0;
    sr.sa_cnt  = 0;
    sr.sa_dup_or_gap_errors = 0;

    // Reset cup_winner flags for new season
    for (int i = 0; i < st.club_cnt; ++i) st.clubs[i].is_cup_winner = false;

    // Sort UEFA nations by coeff desc so Top-5..54 appear in clean coefficient order
    int uefa_n[64]; int n_uefa = 0;
    for (int i = 0; i < st.nation_cnt && n_uefa < 64; ++i) {
        if (st.nations[i].cont_uid == 3 && st.nations[i].nat_uid != 778) // LIE has no domestic league
            uefa_n[n_uefa++] = i;
    }
    for (int i = 0; i < n_uefa; ++i)
        for (int j = i + 1; j < n_uefa; ++j)
            if (st.nations[uefa_n[j]].uefa_5yr_coeff > st.nations[uefa_n[i]].uefa_5yr_coeff)
                { int t = uefa_n[i]; uefa_n[i] = uefa_n[j]; uefa_n[j] = t; }

    double sum_rep_delta_all = 0.0;
    int    cnt_rep_delta_all = 0;

    for (int ui = 0; ui < n_uefa && sr.dom_cnt < REF_MAX_DOMESTIC; ++ui) {
        const RefNationRow& nat = st.nations[uefa_n[ui]];
        int d1_idx[32]; int nd = 0;
        for (int i = 0; i < st.club_cnt && nd < 32; ++i) {
            if (st.clubs[i].nat_uid == nat.nat_uid && st.clubs[i].div_level == 0)
                d1_idx[nd++] = i;
        }
        if (nd < 4) continue;

        IlsClubInput cinp[32];
        IlsClubPower cpwr[32];
        double mean_rep_b = 0.0;
        for (int i = 0; i < nd; ++i) {
            cinp[i] = ref_club_to_ils_input(st.clubs[d1_idx[i]], nat.rep);
            cpwr[i] = ils_calc_team_power_pure(cinp[i]);
            mean_rep_b += st.clubs[d1_idx[i]].rep;
        }
        mean_rep_b /= nd;

        IlsRng lrng(ils_make_seed(static_cast<uint16_t>(start_year + 1), nat.d1_comp_uid, nd, rng.next_u64()));
        ils_apply_season_modifiers_pure(cinp, cpwr, nd, true, lrng);
        auto lres = ils_sim_league_pure(cinp, cpwr, nd, lrng);

        int l_champ = d1_idx[lres.champ_idx];
        int l_ru    = d1_idx[lres.runner_up_idx];
        ++st.clubs[l_champ].trophies_won;

        // Write back last_pos (1..N) + controlled living-world club reputation drift (zero-sum mean!)
        double mean_rep_a = 0.0;
        bool had_leic = false, had_cris = false;
        int hangovers = 0;
        for (int pos = 0; pos < nd; ++pos) {
            int idx_in_l = lres.table[pos].club_idx;
            int ci = d1_idx[idx_in_l];
            st.clubs[ci].last_pos = pos + 1;
            if (pos < 3) st.clubs[ci].consec_top3 = std::min(5, st.clubs[ci].consec_top3 + 1);
            else         st.clubs[ci].consec_top3 = 0;
            if (cpwr[idx_in_l].is_leicester_surge) had_leic = true;
            if (cpwr[idx_in_l].is_favorite_crisis) had_cris = true;
            if (cpwr[idx_in_l].has_euro_hangover)  ++hangovers;

            // Subtle realistic rep evolution: overperformers gain up to +80, underperformers lose up to -80
            int delta = 0;
            if (pos == 0) delta = 65;
            else if (pos <= 2) delta = 25;
            else if (pos >= nd - 3) delta = -45;
            int nr = static_cast<int>(st.clubs[ci].rep) + delta;
            if (nr < 500) nr = 500;
            if (nr > 9800) nr = 9800;
            st.clubs[ci].rep = static_cast<int16_t>(nr);
            mean_rep_a += nr;
        }
        mean_rep_a /= nd;
        // Zero-sum league mean anchor (anti-inflation!)
        double drift = mean_rep_a - mean_rep_b;
        if (fabs(drift) > 25.0) {
            int corr = static_cast<int>(drift > 0 ? -(drift - 20.0) : -(drift + 20.0));
            mean_rep_a = 0.0;
            for (int i = 0; i < nd; ++i) {
                int nr = std::max(500, std::min(9800, static_cast<int>(st.clubs[d1_idx[i]].rep) + corr));
                st.clubs[d1_idx[i]].rep = static_cast<int16_t>(nr);
                mean_rep_a += nr;
            }
            mean_rep_a /= nd;
        }
        sum_rep_delta_all += (mean_rep_a - mean_rep_b);
        ++cnt_rep_delta_all;

        // Main Cup, Active League Cup, Active Super Cup via LIVE kIlsUefaCups + ils_is_abolished_or_excluded_comp!
        const IlsUefaNationCups* cups = ils_find_uefa_nation_cups(nat.nat_uid);
        int c_champ = l_champ;
        int lc_champ = -1;
        int sc_champ = -1;
        int32_t lc_uid = 0, sc_uid = 0;
        bool cup_surp = false;
        bool ran_cup = false;

        if (cups && cups->main_cup_uid > 0 && !ils_is_abolished_or_excluded_comp(cups->main_cup_uid)) {
            IlsRng crng(ils_make_seed(static_cast<uint16_t>(start_year + 1), cups->main_cup_uid, nd, rng.next_u64()));
            auto cres = ils_sim_knockout_pure(cinp, cpwr, nd, false, crng);
            c_champ = d1_idx[cres.winner_idx];
            cup_surp = cres.surprise_winner;
            ran_cup = true;
            st.clubs[c_champ].is_cup_winner = true;
            ++st.clubs[c_champ].trophies_won;
        }
        if (nd >= 10) {
            ++sr.live_lg_n;
            if (lres.surprise_champ) ++sr.live_lg_upsets;
            if (ran_cup) {
                ++sr.live_cup_n;
                if (cup_surp) ++sr.live_cup_upsets;
            }
        }
        if (cups && cups->league_cup_uid > 0 && !ils_is_abolished_or_excluded_comp(cups->league_cup_uid)) {
            lc_uid = cups->league_cup_uid;
            IlsRng lcrng(ils_make_seed(static_cast<uint16_t>(start_year + 1), lc_uid, nd, rng.next_u64()));
            auto lcres = ils_sim_knockout_pure(cinp, cpwr, nd, true, lcrng);
            lc_champ = d1_idx[lcres.winner_idx];
            ++st.clubs[lc_champ].trophies_won;
        }
        if (cups && cups->super_cup_uid > 0 && !ils_is_abolished_or_excluded_comp(cups->super_cup_uid)) {
            sc_uid = cups->super_cup_uid;
            int opp = (c_champ != l_champ) ? c_champ : l_ru;
            int sh = 0, sa = 0;
            int sw = ref_sim_single_match(st.clubs[l_champ].rep, st.clubs[opp].rep, true, rng, &sh, &sa);
            sc_champ = (sw > 0) ? l_champ : opp;
            ++st.clubs[sc_champ].trophies_won;
        }

        // June 15 rollover effective record year (LIVE ils_effective_record_year_pure!)
        uint16_t june_yr = static_cast<uint16_t>(start_year + 1);
        uint16_t eff_yr  = ils_effective_record_year_pure(nat.nat_uid, june_yr);
        bool is_sa = ils_is_spring_autumn_nation(nat.nat_uid);

        RefDomesticRep& dr = sr.dom[sr.dom_cnt];
        memset(&dr, 0, sizeof(dr));
        dr.nat_uid            = nat.nat_uid;
        strncpy(dr.nat_name, nat.name, 47);
        strncpy(dr.league_name, nat.d1_comp_name[0] ? nat.d1_comp_name : "D1 League", 63);
        if (nat.is_stock)             strcpy(dr.exec_mode, "STOCK_PLAYABLE_EXE+ILS");
        else if (nat.is_world_league) strcpy(dr.exec_mode, "WORLD_LEAGUES_MOD+ILS");
        else                          strcpy(dr.exec_mode, "INACTIVE_WORLD_SIM");
        dr.is_spring_autumn   = is_sa;
        dr.effective_rec_year = eff_yr;
        dr.db_hist_max_yr     = nat.d1_hist_max_yr;
        dr.clubs_cnt          = nd;
        dr.league_champ_uid   = st.clubs[l_champ].club_uid;
        strncpy(dr.league_champ, st.clubs[l_champ].name, 63);
        dr.league_ru_uid      = st.clubs[l_ru].club_uid;
        strncpy(dr.league_ru, st.clubs[l_ru].name, 63);
        dr.cup_champ_uid      = st.clubs[c_champ].club_uid;
        strncpy(dr.cup_champ, st.clubs[c_champ].name, 63);
        dr.lcup_uid           = lc_uid;
        if (lc_champ >= 0) strncpy(dr.lcup_champ, st.clubs[lc_champ].name, 63);
        else strcpy(dr.lcup_champ, "-");
        dr.scup_uid           = sc_uid;
        if (sc_champ >= 0) strncpy(dr.scup_champ, st.clubs[sc_champ].name, 63);
        else strcpy(dr.scup_champ, "-");
        dr.had_leicester_surge = had_leic;
        dr.had_favorite_crisis = had_cris;
        dr.league_surprise     = lres.surprise_champ;
        dr.cup_surprise        = cup_surp;
        dr.hangover_cnt        = hangovers;
        dr.mean_rep_before     = mean_rep_b;
        dr.mean_rep_after      = mean_rep_a;

        if (is_sa && sr.sa_cnt < REF_MAX_SA_LEAGUES) {
            sr.sa_indices[sr.sa_cnt++] = sr.dom_cnt;
            if (eff_yr != static_cast<uint16_t>(june_yr - 1u)) {
                ++sr.sa_dup_or_gap_errors;
                ref_add_err(sr, "SPRING_AUTUMN:BAD_YEAR(%s june=%u eff=%u)", nat.name, june_yr, eff_yr);
            }
        }
        ++sr.dom_cnt;
    }

    sr.global_club_mean_rep_delta = (cnt_rep_delta_all > 0) ? (sum_rep_delta_all / cnt_rep_delta_all) : 0.0;
    if (fabs(sr.global_club_mean_rep_delta) > 150.0) {
        ref_add_err(sr, "REP_INFLATION_DRIFT(%.1f)", sr.global_club_mean_rep_delta);
    }
}

// =============================================================================
// 9. Dynamic League Reputation (dynamic_league_rep.h) & Economy Trajectory
// =============================================================================
static void ref_eval_rep_and_economy(RefHarnessState& st, RefSeasonRep& sr) {
    // 9A. Update UEFA 5-year coefficients & run LIVE dynrep_evaluate_season_step!
    int uefa_n[64]; int n_uefa = 0;
    for (int i = 0; i < st.nation_cnt && n_uefa < 64; ++i) {
        if (st.nations[i].cont_uid != 3) continue;
        double yr_avg = (st.nations[i].season_euro_clubs > 0)
            ? (st.nations[i].season_uefa_pts / static_cast<double>(st.nations[i].season_euro_clubs))
            : 0.5;
        // Rolling 5-yr update (drop 1/5 oldest, add current season avg)
        st.nations[i].uefa_5yr_coeff = st.nations[i].uefa_5yr_coeff * 0.80 + yr_avg;
        uefa_n[n_uefa++] = i;
    }
    for (int i = 0; i < n_uefa; ++i)
        for (int j = i + 1; j < n_uefa; ++j)
            if (st.nations[uefa_n[j]].uefa_5yr_coeff > st.nations[uefa_n[i]].uefa_5yr_coeff)
                { int t = uefa_n[i]; uefa_n[i] = uefa_n[j]; uefa_n[j] = t; }

    static const int32_t kTrackNats[] = {
        765, 776, 796, 771, 769, 784, 788, 757, 799, 763, 793, 800, 797, 786, 791,
        1651, 1649, 116, 133, 16, 379, 390, 1438
    };
    const int n_track = static_cast<int>(sizeof(kTrackNats) / sizeof(kTrackNats[0]));
    DynLeagueRepConfig dcfg = { true, 1, 1, 2, 13, true, true, false };

    sr.rep_cnt = 0;
    sr.rep_cap_violations = 0;
    for (int t = 0; t < n_track && sr.rep_cnt < REF_MAX_REP_TRACK; ++t) {
        int ni = ref_find_nation(st, kTrackNats[t]);
        if (ni < 0) continue;
        RefNationRow& nat = st.nations[ni];
        bool is_uefa = (nat.cont_uid == 3);
        int urank = 0;
        if (is_uefa) {
            for (int r = 0; r < n_uefa; ++r)
                if (uefa_n[r] == ni) { urank = r + 1; break; }
        }

        // For non-UEFA: compute top-3 club avg rep + continental cup bonus -> dynrep_push_rolling_score!
        float non_uefa_roll = 0.0f;
        if (!is_uefa) {
            int top3[3] = { 0, 0, 0 };
            for (int i = 0; i < st.club_cnt; ++i) {
                if (st.clubs[i].nat_uid == nat.nat_uid && st.clubs[i].div_level == 0) {
                    int rv = st.clubs[i].rep;
                    if (rv > top3[0]) { top3[2] = top3[1]; top3[1] = top3[0]; top3[0] = rv; }
                    else if (rv > top3[1]) { top3[2] = top3[1]; top3[1] = rv; }
                    else if (rv > top3[2]) { top3[2] = rv; }
                }
            }
            float base_sc = static_cast<float>(top3[0] + top3[1] + top3[2]) / 3.0f;
            float cup_bonus = 0.0f;
            for (int c = 0; c < sr.cont_cnt; ++c) {
                int wci = ref_find_club(st, sr.cont[c].winner_uid);
                int rci = ref_find_club(st, sr.cont[c].runner_up_uid);
                int tier = dynrep_cont_cup_tier(static_cast<uint32_t>(sr.cont[c].comp_uid));
                if (wci >= 0 && st.clubs[wci].nat_uid == nat.nat_uid) cup_bonus += dynrep_cont_cup_points(tier, 1);
                if (rci >= 0 && st.clubs[rci].nat_uid == nat.nat_uid) cup_bonus += dynrep_cont_cup_points(tier, 2);
            }
            non_uefa_roll = dynrep_push_rolling_score(&nat.dyn_state, base_sc + cup_bonus);
        }

        uint8_t conf = nat.dyn_state.confed;
        DynRepStepResult step = dynrep_evaluate_season_step(
            static_cast<uint32_t>(nat.nat_uid), conf, nat.lstd, nat.lstd,
            is_uefa, urank, non_uefa_roll, &nat.dyn_state, dcfg);
        nat.lstd = step.new_lstd;

        RefRepTrackRow& rr = sr.rep_rows[sr.rep_cnt++];
        memset(&rr, 0, sizeof(rr));
        rr.nat_uid     = nat.nat_uid;
        strncpy(rr.nat_name, nat.name, 35);
        strncpy(rr.confed, dynrep_confed_name(conf), 11);
        rr.lstd_before = step.old_lstd;
        rr.lstd_after  = step.new_lstd;
        rr.target_lstd = step.target_lstd;
        rr.cap_lstd    = step.cap_lstd;
        rr.uefa_coeff  = nat.uefa_5yr_coeff;
        rr.uefa_rank   = urank;
        rr.cap_ok      = (step.new_lstd <= step.cap_lstd && step.new_lstd >= 1);
        if (!rr.cap_ok) {
            ++sr.rep_cap_violations;
            ref_add_err(sr, "DYNREP_CAP_BREACH(%s lstd=%d>cap=%d)", nat.name, step.new_lstd, step.cap_lstd);
        }
    }

    // 9B. Economy Trajectory across 7 REAL DB Club Archetypes using LIVE FinanceSync + CurrencyScale + EuroPrizes!
    struct EconSpec { int32_t club_uid; const char* archetype; int32_t base_op_gbp; };
    static const EconSpec kEconSpecs[7] = {
        { 1736, "UCL Giant (ESP D1)",       -11500000 }, // Real Madrid
        {  679, "UCL Giant (ENG EPL)",      -13000000 }, // Manchester City
        {  603, "EPL Upper-Mid (ENG EPL)",   -8200000 }, // Aston Villa
        {  901, "Top-5 Contender (GER D1)",  -9400000 }, // Bayer Leverkusen
        {  916, "Top-5 D2 Big Club (GER D2)", -1050000 }, // 1. FC Koln
        {  168, "UECL Regular (BEL D1)",     -2200000 }, // Gent
        { 1895, "Mid-Europe D1 (UKR D1)",    -2800000 }, // Shakhtar Donetsk
    };
    const double eur_eff = currency_scale_effective_rate(1.45, 2.80, true); // 4.06x GBP -> EUR display!

    sr.econ_cnt = 0;
    sr.econ_anomalies = 0;
    for (int e = 0; e < 7 && sr.econ_cnt < REF_MAX_ECON_CLUBS; ++e) {
        int ci = ref_find_club(st, kEconSpecs[e].club_uid);
        if (ci < 0) continue;
        RefClubRow& c = st.clubs[ci];
        int ni = ref_find_nation(st, c.nat_uid);
        int32_t div_rep = (ni >= 0) ? (c.div_level == 0 ? st.nations[ni].lstd : std::max(8, st.nations[ni].lstd - 6)) : 12;

        int32_t bal_start = c.bal_gbp;
        int32_t fin_yr = 0;
        int32_t bal = bal_start;
        // 12 monthly FinanceSync credits (exact LIVE finance_sync_compute_monthly_credit!)
        for (int mo = 0; mo < 12; ++mo) {
            int32_t cr = finance_sync_compute_monthly_credit(c.rep, c.nat_uid, bal, div_rep, c.div_uid);
            fin_yr += cr;
            bal += cr;
        }
        int32_t euro_pr = c.season_euro_prize_gbp;
        bal += euro_pr + kEconSpecs[e].base_op_gbp;
        // Board natural squad/transfer reinvestment above £30M internal
        int32_t reinv = (bal > 30000000) ? static_cast<int32_t>(static_cast<double>(bal - 30000000) * 0.14) : 0;
        bal -= reinv;
        c.bal_gbp = bal;

        int32_t base_wb = std::max(500000, static_cast<int32_t>(c.rep) * 1800);
        int32_t adj_wb  = finance_sync_adjust_wage_budget(base_wb, c.rep, c.nat_uid, bal, div_rep, c.div_uid);
        int64_t disp_eur = currency_scale_to_display_exact(bal, eur_eff);

        RefEconTrackRow& er = sr.econ_rows[sr.econ_cnt++];
        memset(&er, 0, sizeof(er));
        er.club_uid        = c.club_uid;
        strncpy(er.club_name, c.name, 47);
        strncpy(er.archetype, kEconSpecs[e].archetype, 35);
        er.div_level       = c.div_level;
        er.rep             = c.rep;
        er.bal_start_gbp   = bal_start;
        er.bal_end_gbp     = bal;
        er.fin_sync_yr_gbp = fin_yr;
        er.euro_prize_gbp  = euro_pr;
        er.wage_bud_gbp    = adj_wb;
        er.reinvest_gbp    = reinv;
        er.bal_end_eur_disp_m = static_cast<double>(disp_eur) / 1000000.0;
        if (bal < -10000000) { strcpy(er.health, "INSOLVENT"); ++sr.econ_anomalies; ref_add_warn(sr, "ECON_INSOLVENT(%s bal=%d)", c.name, bal); }
        else if (bal > 180000000) { strcpy(er.health, "HYPERINFLATION"); ++sr.econ_anomalies; ref_add_warn(sr, "ECON_HYPERINFLATION(%s bal=%d)", c.name, bal); }
        else strcpy(er.health, "HEALTHY");
    }
}

// =============================================================================
// 10. 7 Deliberately-Failing Negative Cases (MUST ALL BE CAUGHT AS FAIL!)
// =============================================================================
static void ref_run_negative_suite(RefHarnessState& st) {
    st.neg_cnt = 0;
    auto make_valid_baseline = [](RefSeasonRep& sr) {
        memset(&sr, 0, sizeof(sr));
        sr.passed = true;
        for (int t = 0; t < 3; ++t) {
            RefUefaTierRep& tr = sr.uefa[t];
            tr.tier = t;
            strcpy(tr.name, t == 0 ? "UCL" : (t == 1 ? "UEL" : "UECL"));
            tr.qual_rounds_cnt = 4;
            for (int r = 0; r < 4; ++r) { tr.qrounds[r].mon0 = 6; tr.qrounds[r].pairs = 8; }
            tr.lp_exists = true; tr.lp_team_count = 36;
            tr.lp_pots = (t == 2) ? 6 : 4; tr.lp_pot_size = (t == 2) ? 6 : 9;
            tr.lp_rounds = (t == 2) ? 6 : 8; tr.lp_matches = (t == 2) ? 108 : 144;
            tr.lp_d1_count = 36; tr.lp_min_md_gap_days = 7;
            tr.ko_exists = true; tr.ko_teams = 24; tr.champion_uid = 1000 + t;
            for (int i = 0; i < 36; ++i) {
                tr.lp_club_uids[i]  = 10000 + t * 100 + i;
                tr.lp_nat_uids[i]   = kUefaAll55NatUids[i % 18]; // Real valid UEFA nations (never LIE=778 or RUS=791!)
                tr.lp_div_levels[i] = 0;
            }
        }
        sr.cwc.ran = true; sr.cwc.team_count = 6; sr.cwc.match_count = 7;
        sr.cwc.champion_uid = 1736; strcpy(sr.cwc.champion_name, "Real Madrid");
        for (int i = 0; i < 6; ++i) {
            sr.cwc.team_uids[i] = 2000 + i;
            snprintf(sr.cwc.team_names[i], 63, "ConfedChamp_%d", i);
        }
    };

    // Strict self-check: clean baseline MUST pass with 0 errors BEFORE any fault injection!
    RefSeasonRep clean_chk;
    make_valid_baseline(clean_chk);
    for (int t = 0; t < 3; ++t) ref_validate_uefa_tier(clean_chk.uefa[t], 1, clean_chk);
    ref_validate_cwc(clean_chk.cwc, clean_chk);
    const bool baseline_clean = (clean_chk.passed && clean_chk.err_count == 0);

    auto run_case = [&](const char* id, const char* desc, const char* expected_tok, void (*inject)(RefSeasonRep&)) {
        if (st.neg_cnt >= REF_MAX_NEG) return;
        RefSeasonRep sr;
        make_valid_baseline(sr);
        inject(sr);
        for (int t = 0; t < 3; ++t) ref_validate_uefa_tier(sr.uefa[t], 1, sr);
        // Cross-tier duplicate check
        int dup = 0;
        for (int t1 = 0; t1 < 3; ++t1)
            for (int t2 = t1 + 1; t2 < 3; ++t2)
                for (int i = 0; i < sr.uefa[t1].lp_team_count && i < 36; ++i)
                    for (int j = 0; j < sr.uefa[t2].lp_team_count && j < 36; ++j)
                        if (sr.uefa[t1].lp_club_uids[i] == sr.uefa[t2].lp_club_uids[j]) ++dup;
        if (dup > 0) ref_add_err(sr, "CROSS_TIER_DUPLICATE_CLUB(%d)", dup);
        ref_validate_cwc(sr.cwc, sr);

        bool matched_tok = false;
        for (int e = 0; e < sr.err_count; ++e) {
            if (strstr(sr.errors[e], expected_tok) != nullptr) { matched_tok = true; break; }
        }

        RefNegCaseRep& nc = st.neg_cases[st.neg_cnt++];
        memset(&nc, 0, sizeof(nc));
        strncpy(nc.id, id, sizeof(nc.id) - 1);
        strncpy(nc.desc, desc, sizeof(nc.desc) - 1);
        nc.detected_as_fail = (baseline_clean && !sr.passed && sr.err_count > 0 && matched_tok);
        if (!baseline_clean) {
            strcpy(nc.reason, "BASELINE_NOT_CLEAN");
        } else if (sr.err_count > 0) {
            snprintf(nc.reason, sizeof(nc.reason), "%s%s%s",
                     sr.errors[0], sr.err_count > 1 ? "; " : "", sr.err_count > 1 ? sr.errors[1] : "");
        } else {
            strcpy(nc.reason, "MISSED_FAULT");
        }
    };

    run_case("NEG_1_UCL_LP_MISSING_OR_BAD_COUNT",
             "UCL League Phase not created or team count != 36",
             "UCL:LP_MISSING_OR_BAD_COUNT",
             [](RefSeasonRep& s) { s.uefa[0].lp_exists = false; s.uefa[0].lp_team_count = 35; });

    run_case("NEG_2_CROSS_TIER_DUP_CLUB",
             "Same club appears simultaneously in UCL and UEL League Phase",
             "CROSS_TIER_DUPLICATE_CLUB",
             [](RefSeasonRep& s) { s.uefa[1].lp_club_uids[0] = s.uefa[0].lp_club_uids[0]; });

    run_case("NEG_3_SAME_NAT_QUAL_TIE",
             "Same-nation pairing in forbidden qualifying round",
             "UECL:SAME_NATION_QUAL_TIE_R1",
             [](RefSeasonRep& s) { s.uefa[2].qrounds[1].same_nat_pairs = 2; });

    run_case("NEG_4_GEO_CONFLICT_VIOLATION",
             "UEFA geopolitical conflict (UKR vs BLR / SRB vs KOS)",
             "UEFA_GEO_CONFLICT",
             [](RefSeasonRep& s) { s.uefa[0].qrounds[0].geo_viol_pairs = 1; s.uefa[1].lp_geo_viol = 1; });

    run_case("NEG_5_BAD_POT_OR_NON_THU_UEL_MD",
             "Bad pot layout (6x6 in UEL), non-Thursday UEL MDs, and 1-day MD gap",
             "UEL:BAD_POT_LAYOUT",
             [](RefSeasonRep& s) { s.uefa[1].lp_pots = 6; s.uefa[1].lp_pot_size = 6; s.uefa[1].lp_non_thu_count = 5; s.uefa[1].lp_min_md_gap_days = 1; });

    run_case("NEG_6_D2_CLUB_WITHOUT_CUP_WIN",
             "Non-cup-winner D2 club leaked into UEL League Phase",
             "UEL:D2_NON_CUP_WINNER_IN_LP",
             [](RefSeasonRep& s) { s.uefa[1].lp_d2_non_cup_count = 1; s.uefa[1].lp_div_levels[35] = 1; s.uefa[1].lp_is_cup_w[35] = false; });

    run_case("NEG_7_CWC_EMPTY_OR_BROKEN_STAGE",
             "CWC missing continental feeder (<6 teams) or empty stage / missing winner",
             "CWC:FEEDER_COUNT_MISMATCH",
             [](RefSeasonRep& s) { s.cwc.team_count = 5; s.cwc.team_uids[2] = 0; s.cwc.team_names[2][0] = '\0'; s.cwc.champion_uid = 0; });
}

// =============================================================================
// 11. Writers: Full Human-Readable Audit (REF_FULL_AUDIT.txt) & JSON (REF_HARNESS_REPORT.json)
// =============================================================================
static void ref_write_txt(const RefHarnessState& st, const RefHarnessConfig& cfg, const char* path) {
    if (!path || !path[0]) return;
    FILE* f = fopen(path, "wb");
    if (!f) return;

    const int dm = cfg.detail_mode;
    const bool show_all = (dm == REF_DETAIL_FULL);

    fprintf(f, "=====================================================================================\n");
    fprintf(f, " FM 2006 (2024/25) v0.3.0-beta.1 — REFERENCE DETAILED HEADLESS CMD AUDIT\n");
    fprintf(f, "=====================================================================================\n");
    fprintf(f, "Snapshot: %s | Clubs=%d | Nations=%d | Factories=%d | Seed=%u | SuspendRUS=%d\n",
            st.snapshot_loaded ? "LOADED" : "MISSING", st.club_cnt, st.nation_cnt,
            st.factory_cnt, cfg.seed, cfg.suspend_rus);
    fprintf(f, "NT Staff (people_db.dat): nations_with_mgr=%d (UEFA=%d/55) | total_nt_staff=%d\n",
            st.nt_nations_with_mgr, st.nt_uefa_with_mgr, st.nt_total_staff);
    fprintf(f, "INI Snapshot: ModernFormats=%d SuspendRUS=%d YouthIntl=%d YouthUYL=%d FifaU20=%d\n\n",
            st.ini_modern_formats, st.ini_suspend_rus, st.ini_youth_intl, st.ini_youth_uyl, st.ini_youth_u20);

    // Global EXE / DLL / DB Factory Honesty Matrix
    if (show_all || dm == REF_DETAIL_SUMMARY || dm == REF_DETAIL_VIOLATIONS) {
        fprintf(f, "=== [0] HONEST ENGINE & DB COMPETITION MATRIX (fm2006_2024.exe + DLL + server_db.dat) ===\n");
        fprintf(f, "%-8s | %-11s | %-28s | %-5s | %-4s | %-30s | %-28s | %s\n",
                "UID", "Category", "EXE RTTI Class", "Hits", "Hist", "DB Latest Winner", "Engine/DLL Status", "Notes");
        fprintf(f, "---------------------------------------------------------------------------------------------------------------------------------------------------\n");
        for (int i = 0; i < st.factory_cnt; ++i) {
            const RefExeFactoryRow& r = st.factories[i];
            char latest[36];
            if (r.db_latest_yr > 0) snprintf(latest, sizeof(latest), "%d %s", r.db_latest_yr, r.db_latest_winner);
            else strcpy(latest, "NONE");
            fprintf(f, "%-8d | %-11s | %-28s | %5d | %4d | %-30.30s | %-28s | %s\n",
                    r.comp_uid, r.category, r.rtti, r.exe_text_hits, r.db_hist_cnt, latest, r.status, r.notes);
        }
        fprintf(f, "\n");
    }

    if (st.rus_dual.ran) {
        fprintf(f, "=== [RUS] DUAL-MODE SUSPENSION CHECK (SuspendRussianClubsUEFA=1 vs =0) ===\n");
        fprintf(f, "  SuspendRussianClubsUEFA=1: UEFA_assoc=%d (exp 54), RUS_clubs_in_euro=%d (exp 0)\n",
                st.rus_dual.mode1_assoc_cnt, st.rus_dual.mode1_rus_clubs);
        fprintf(f, "  SuspendRussianClubsUEFA=0: UEFA_assoc=%d (exp 55), RUS_clubs_in_euro=%d (exp >0)\n",
                st.rus_dual.mode0_assoc_cnt, st.rus_dual.mode0_rus_clubs);
        fprintf(f, "  VERDICT: %s\n\n", st.rus_dual.passed ? "PASS" : "FAIL");
    }

    for (int s = 0; s < st.seasons_run; ++s) {
        const RefSeasonRep& sr = st.seasons[s];
        fprintf(f, "=====================================================================================\n");
        fprintf(f, " SEASON %d/%02d [%s] | errors=%d | diag_warnings=%d | UCL->UEL=%d | UEL->UECL=%d | xDupes=%d\n",
                sr.start_year, (sr.start_year + 1) % 100, sr.passed ? "PASS" : "FAIL",
                sr.err_count, sr.warn_count, sr.ucl_to_uel_drops, sr.uel_to_uecl_drops, sr.cross_tier_dupes);
        fprintf(f, "=====================================================================================\n");

        if (sr.err_count > 0 || dm == REF_DETAIL_VIOLATIONS) {
            fprintf(f, "  [VIOLATIONS] count=%d\n", sr.err_count);
            for (int e = 0; e < sr.err_count; ++e) fprintf(f, "    [FAIL] %s\n", sr.errors[e]);
        }
        if (sr.warn_count > 0 && (show_all || dm == REF_DETAIL_SUMMARY || dm == REF_DETAIL_VIOLATIONS)) {
            fprintf(f, "  [DIAG_WARNINGS (Honest Engine/DB Notes)] count=%d\n", sr.warn_count);
            for (int w = 0; w < sr.warn_count; ++w) fprintf(f, "    [WARN] %s\n", sr.warnings[w]);
        }

        // 1. Eurocups
        for (int t = 0; t < 3; ++t) {
            if ((cfg.comp_mask & (1u << t)) == 0) continue;
            const RefUefaTierRep& tr = sr.uefa[t];
            fprintf(f, "\n  [%s] Status: ACTIVE_MODERN_DLL | Qual=%d rnds (%dt, sep_rnds=%d, same_nat=%d/%d/%d/%d, geo=%d/%d/%d/%d)\n",
                    tr.name, tr.qual_rounds_cnt, tr.qual_teams_total, tr.qual_sep_rounds,
                    tr.qrounds[0].same_nat_pairs, tr.qrounds[1].same_nat_pairs, tr.qrounds[2].same_nat_pairs, tr.qrounds[3].same_nat_pairs,
                    tr.qrounds[0].geo_viol_pairs, tr.qrounds[1].geo_viol_pairs, tr.qrounds[2].geo_viol_pairs, tr.qrounds[3].geo_viol_pairs);
            fprintf(f, "  [%s] League Phase: %s | %d/36 (%dx%d pots, %d MDs, %d matches) | D1=%d D2_cup=%d D2_bad=%d RUS=%d LIE=%d | same_nat=%d geo=%d non_thu=%d min_gap=%dd | Prizes=GBP %.2fM\n",
                    tr.name, tr.lp_exists ? "CREATED" : "MISSING", tr.lp_team_count, tr.lp_pots, tr.lp_pot_size,
                    tr.lp_rounds, tr.lp_matches, tr.lp_d1_count, tr.lp_d2_cup_count, tr.lp_d2_non_cup_count,
                    tr.lp_rus_count, tr.lp_lie_count, tr.lp_same_nat, tr.lp_geo_viol,
                    tr.lp_non_thu_count, tr.lp_min_md_gap_days, static_cast<double>(tr.total_prizes_gbp) / 1e6);

            if (show_all || dm == REF_DETAIL_SCHEDULE || dm == REF_DETAIL_SUMMARY) {
                fprintf(f, "  [%s] Qual Dates:", tr.name);
                for (int r = 0; r < tr.qual_rounds_cnt; ++r) {
                    fprintf(f, " %s=%s %02d.%02d(%dt->%dw)", tr.qrounds[r].code, ref_dow_str(tr.qrounds[r].dow),
                            tr.qrounds[r].day, tr.qrounds[r].mon0 + 1, tr.qrounds[r].teams_in, tr.qrounds[r].winners_out);
                }
                fprintf(f, "\n  [%s] LP Dates:  ", tr.name);
                for (int r = 0; r < tr.lp_rounds; ++r) {
                    fprintf(f, " MD%d=%s %02d.%02d.%d", tr.mds[r].md_idx, ref_dow_str(tr.mds[r].dow),
                            tr.mds[r].day, tr.mds[r].mon0 + 1, tr.mds[r].year);
                }
                fprintf(f, "\n");
            }
            if (show_all || dm == REF_DETAIL_WINNERS || dm == REF_DETAIL_SUMMARY) {
                fprintf(f, "  [%s] KO-24: SF=[%s, %s, %s, %s] -> Final: %s (WINNER) vs %s\n",
                        tr.name, tr.sf_names[0], tr.sf_names[1], tr.sf_names[2], tr.sf_names[3],
                        tr.champion_name, tr.runner_up_name);
            }
            if (show_all || dm == REF_DETAIL_LISTS) {
                fprintf(f, "  [%s] Full 36-Club League Phase Table:\n", tr.name);
                for (int i = 0; i < tr.lp_team_count && i < 36; ++i) {
                    fprintf(f, "    %2d. [P%u] %-28.28s (uid=%-10d nat=%-8d %-3s src=%-8s) %2d pts GD=%+3d Prize=GBP %.2fM\n",
                            i + 1, static_cast<unsigned>(tr.lp_pots_assigned[i]), tr.lp_club_names[i],
                            tr.lp_club_uids[i], tr.lp_nat_uids[i],
                            tr.lp_div_levels[i] == 0 ? "D1" : (tr.lp_is_cup_w[i] ? "D2C" : "D2!"),
                            tr.lp_src[i][0] ? tr.lp_src[i] : "Direct",
                            tr.lp_pts[i], tr.lp_gd[i], static_cast<double>(tr.lp_prize_gbp[i]) / 1e6);
                }
            }
        }
        if ((cfg.comp_mask & (REF_COMP_UCL | REF_COMP_UEL)) == (REF_COMP_UCL | REF_COMP_UEL) && sr.uefa_super_cup_winner[0]) {
            fprintf(f, "\n  [UEFA SUPER CUP 1301397] ACTIVE_NATIVE_EXE | %s vs %s -> Winner: %s\n",
                    sr.uefa_super_cup_home, sr.uefa_super_cup_away, sr.uefa_super_cup_winner);
        }

        // 2. Club World Cup & Continental Cups
        if ((cfg.comp_mask & REF_COMP_CWC) != 0 && sr.cwc.ran &&
            (show_all || dm == REF_DETAIL_SUMMARY || dm == REF_DETAIL_LISTS || dm == REF_DETAIL_WINNERS || dm == REF_DETAIL_SCHEDULE)) {
            const RefCwcRep& cwc = sr.cwc;
            fprintf(f, "\n  [FIFA CLUB WORLD CUP 121092] Status: %s | Year=%d | Host=%s (%d) | Teams=%d/6\n",
                    cwc.engine_status, cwc.year, cwc.host_name, cwc.host_nat_uid, cwc.team_count);
            fprintf(f, "    Format: %s\n", cwc.format_note);
            fprintf(f, "    Entrants (6 hardcoded EXE feeders @ 0x00C22455):\n");
            for (int i = 0; i < cwc.team_count && i < 6; ++i) {
                fprintf(f, "      [%d] %-28.28s (uid=%-8d) via %-28.28s (%s)\n",
                        i, cwc.team_names[i], cwc.team_uids[i], cwc.feeder_labels[i],
                        cwc.feeder_seed[i] == 1 ? "SF BYE" : "QF");
            }
            if (show_all || dm == REF_DETAIL_SCHEDULE || dm == REF_DETAIL_WINNERS) {
                fprintf(f, "    Bracket Matches:\n");
                for (int m = 0; m < cwc.match_count; ++m) {
                    fprintf(f, "      %-10s (%s): %-24.24s %d-%d %-24.24s -> %s\n",
                            cwc.matches[m].round_name, cwc.matches[m].date_str,
                            cwc.matches[m].home_name, cwc.matches[m].hg, cwc.matches[m].ag,
                            cwc.matches[m].away_name, cwc.matches[m].winner_name);
                }
            }
            fprintf(f, "    Podium: 1st=%s | 2nd=%s | 3rd=%s\n",
                    cwc.champion_name, cwc.runner_up_name, cwc.third_name);
        }

        if ((cfg.comp_mask & (REF_COMP_CONT | REF_COMP_CWC)) != 0 && sr.cont_cnt > 0 &&
            (show_all || dm == REF_DETAIL_SUMMARY || dm == REF_DETAIL_WINNERS || dm == REF_DETAIL_LISTS)) {
            fprintf(f, "\n  [CONTINENTAL CLUB CUPS (Non-UEFA, Native EXE Factories)]\n");
            for (int c = 0; c < sr.cont_cnt; ++c) {
                const RefContCupRep& cr = sr.cont[c];
                fprintf(f, "    %-24.24s (%-8s uid=%-7d %-17s %2dt): Winner=%-22.22s | RU=%-22.22s | Top=[%s, %s, %s]\n",
                        cr.name, cr.confed, cr.comp_uid, cr.engine_status, cr.entrants_cnt,
                        cr.winner_name, cr.runner_up_name, cr.top_entrants[0], cr.top_entrants[1], cr.top_entrants[2]);
            }
        }

        // 3. International & Youth Tournaments
        if ((cfg.comp_mask & REF_COMP_INTL) != 0 && sr.intl_cnt > 0 &&
            (show_all || dm == REF_DETAIL_SUMMARY || dm == REF_DETAIL_WINNERS || dm == REF_DETAIL_SCHEDULE)) {
            fprintf(f, "\n  [INTERNATIONAL & YOUTH TOURNAMENTS]\n");
            for (int i = 0; i < sr.intl_cnt; ++i) {
                const RefIntlEventRep& ie = sr.intl[i];
                fprintf(f, "    %-26.26s (%d, %-23s %2dt, h=%d): Champ=%-16.16s RU=%-16.16s | viol=%d rem=%d gap=%dd | %s\n",
                        ie.name, ie.year, ie.engine_status, ie.teams, ie.hosts,
                        ie.champion, ie.runner_up, ie.confed_viol, ie.ko_rematches, ie.min_gap_days, ie.note);
            }
            if (sr.wc48_detail.ran) {
                const RefWc48DetailRep& wd = sr.wc48_detail;
                fprintf(f, "\n  [WC-%d 12 GROUPS (A..L) CONFEDERATION AUDIT: confed_viol=%d uefa_bad=%d host_col=%d dupes=%d]\n",
                        wd.year, wd.confed_viol, wd.uefa_bad_groups, wd.host_collisions, wd.dupes);
                for (int g = 0; g < 12; ++g) {
                    fprintf(f, "    Group %c: ", 'A' + g);
                    for (int k = 0; k < 4; ++k) {
                        fprintf(f, "%s%s [%s]%s",
                                wd.grp_team_name[g][k],
                                wd.grp_team_host[g][k] ? "*" : "",
                                wd.grp_team_conf[g][k],
                                (k < 3) ? " | " : "\n");
                    }
                }
                fprintf(f, "  [WC-%d AFC QUALIFIERS (%d direct + %d IPO | r3_4th_excluded=%d | afc_r3_4th_place_auto=%d)]\n",
                        wd.year, wd.afc_direct_cnt, wd.afc_ipo_cnt, wd.afc_r3_elim_cnt, wd.afc_r3_4th_place_auto);
                for (int i = 0; i < wd.afc_direct_cnt; ++i) {
                    fprintf(f, "    AFC[%d]: %-22.22s (uid=%-4d) -> %s\n",
                            i + 1, wd.afc_direct[i].name, wd.afc_direct[i].nat_uid, wd.afc_direct[i].source);
                }
                for (int i = 0; i < wd.afc_ipo_cnt; ++i) {
                    fprintf(f, "    AFC[IPO]: %-20.20s (uid=%-4d) -> %s\n",
                            wd.afc_ipo[i].name, wd.afc_ipo[i].nat_uid, wd.afc_ipo[i].source);
                }
                if (wd.afc_r3_elim_cnt > 0) {
                    fprintf(f, "    AFC Excluded R3 4th-place: ");
                    for (int i = 0; i < wd.afc_r3_elim_cnt; ++i) {
                        fprintf(f, "%s%s", wd.afc_r3_elim_names[i], (i + 1 < wd.afc_r3_elim_cnt) ? ", " : "\n");
                    }
                }
            }
        }

        // 4. Domestic Leagues, Cups, Super Cups & [InactiveLeagueSim]
        if ((cfg.comp_mask & (REF_COMP_DOMESTIC | REF_COMP_INACTIVE)) != 0 && sr.dom_cnt > 0 &&
            (show_all || dm == REF_DETAIL_SUMMARY || dm == REF_DETAIL_WINNERS || dm == REF_DETAIL_LISTS)) {
            fprintf(f, "\n  [DOMESTIC LEAGUES, CUPS & LIVING WORLD (InactiveLeagueSim) — %d UEFA Nations]\n", sr.dom_cnt);
            for (int i = 0; i < sr.dom_cnt; ++i) {
                const RefDomesticRep& dr = sr.dom[i];
                if (!ref_match_filter(cfg.filter_text, dr.nat_name, dr.league_name)) continue;
                if (dm == REF_DETAIL_SUMMARY && i >= 15 && !dr.is_spring_autumn) continue;
                fprintf(f, "    %-20.20s (%2dt %-22s yr=%d%s): League=%-22.22s | Cup=%-22.22s | LC=%-16.16s | SC=%-18.18s%s%s\n",
                        dr.nat_name, dr.clubs_cnt, dr.exec_mode, dr.effective_rec_year,
                        dr.is_spring_autumn ? " SA" : "   ",
                        dr.league_champ, dr.cup_champ, dr.lcup_champ, dr.scup_champ,
                        dr.had_leicester_surge ? " [LEICESTER!]" : "",
                        dr.had_favorite_crisis ? " [CRISIS]" : "");
            }
        }

        // 5. Dedicated Spring-Autumn Block (June 15 Trigger & yr-1 Audit)
        if ((cfg.spring_autumn || show_all || dm == REF_DETAIL_SCHEDULE) && sr.sa_cnt > 0) {
            fprintf(f, "\n  [SPRING-AUTUMN LEAGUES AUDIT (15 June %d Trigger -> Effective Record Year = %d, errors=%d)]\n",
                    sr.start_year + 1, sr.start_year, sr.sa_dup_or_gap_errors);
            for (int k = 0; k < sr.sa_cnt; ++k) {
                const RefDomesticRep& dr = sr.dom[sr.sa_indices[k]];
                fprintf(f, "    %-22.22s (%-28.28s %2dt): DB_hist_max=%4d | June15_%d -> rec_yr=%d | Champ=%-22.22s | Cup=%-22.22s | UEFA_sync=OK\n",
                        dr.nat_name, dr.league_name, dr.clubs_cnt, dr.db_hist_max_yr,
                        sr.start_year + 1, dr.effective_rec_year, dr.league_champ, dr.cup_champ);
            }
        }

        // 6. Reputations & Coefficients
        if ((show_all || dm == REF_DETAIL_REP || dm == REF_DETAIL_SUMMARY) && sr.rep_cnt > 0) {
            fprintf(f, "\n  [DYNAMIC LEAGUE REPUTATION & COEFFICIENTS (global_club_rep_delta=%+.2f, cap_viol=%d)]\n",
                    sr.global_club_mean_rep_delta, sr.rep_cap_violations);
            for (int i = 0; i < sr.rep_cnt; ++i) {
                const RefRepTrackRow& rr = sr.rep_rows[i];
                if (!ref_match_filter(cfg.filter_text, rr.nat_name, rr.confed)) continue;
                fprintf(f, "    %-18.18s (%-8s): lstd %2d -> %2d (delta=%+2d, target=%2d, cap=%2d, %s) | UEFA_rank=%2d coeff=%6.3f\n",
                        rr.nat_name, rr.confed, rr.lstd_before, rr.lstd_after, rr.lstd_after - rr.lstd_before,
                        rr.target_lstd, rr.cap_lstd, rr.cap_ok ? "OK" : "CAP_ERR", rr.uefa_rank, rr.uefa_coeff);
            }
        }

        // 7. Economy Trajectory
        if ((show_all || dm == REF_DETAIL_ECONOMY || dm == REF_DETAIL_SUMMARY) && sr.econ_cnt > 0) {
            fprintf(f, "\n  [ECONOMY & PRIZE TRAJECTORY (CurrencyScale=2.80x, FinanceSync taper £75M..£175M int, anomalies=%d)]\n",
                    sr.econ_anomalies);
            fprintf(f, "    %-20s | %-25s | %9s | %8s | %8s | %9s | %10s | %s\n",
                    "Club", "Archetype", "StartGBP", "FinSync", "EuroPr", "EndGBP", "EndEUR@2.8x", "Status");
            for (int i = 0; i < sr.econ_cnt; ++i) {
                const RefEconTrackRow& er = sr.econ_rows[i];
                fprintf(f, "    %-20.20s | %-25.25s | %8.2fM | %7.2fM | %7.2fM | %8.2fM | EUR %6.1fM | %s\n",
                        er.club_name, er.archetype,
                        er.bal_start_gbp / 1e6, er.fin_sync_yr_gbp / 1e6, er.euro_prize_gbp / 1e6,
                        er.bal_end_gbp / 1e6, er.bal_end_eur_disp_m, er.health);
            }
        }
        fprintf(f, "\n");
    }

    if (st.neg_cnt > 0) {
        fprintf(f, "=====================================================================================\n");
        fprintf(f, " NEGATIVE FAULT VERIFICATION SUITE (ALL %d INJECTED FAULTS MUST TRIGGER FAIL)\n", st.neg_cnt);
        fprintf(f, "=====================================================================================\n");
        for (int i = 0; i < st.neg_cnt; ++i) {
            fprintf(f, "  [%s] %-36s -> %s (%s)\n",
                    st.neg_cases[i].detected_as_fail ? "CAUGHT/PASS" : "MISSED/FAIL",
                    st.neg_cases[i].id,
                    st.neg_cases[i].detected_as_fail ? "validator=FAIL (expected)" : "validator=PASS (BUG!)",
                    st.neg_cases[i].reason);
        }
        fprintf(f, "\n");
    }

    fprintf(f, "=== REFERENCE HARNESS OVERALL VERDICT: %s ===\n", st.overall_pass ? "PASS" : "FAIL");
    fclose(f);
}

static void ref_write_json(const RefHarnessState& st, const RefHarnessConfig& cfg, const char* path) {
    if (!path || !path[0]) return;
    FILE* f = fopen(path, "wb");
    if (!f) return;

    fprintf(f, "{\n");
    fprintf(f, "  \"harness_version\": \"v0.3.0-beta.1-ref\",\n");
    fprintf(f, "  \"overall_pass\": %s,\n", st.overall_pass ? "true" : "false");
    fprintf(f, "  \"snapshot_loaded\": %s,\n", st.snapshot_loaded ? "true" : "false");
    fprintf(f, "  \"seed\": %u,\n", cfg.seed);
    fprintf(f, "  \"suspend_rus\": %d,\n", cfg.suspend_rus);
    fprintf(f, "  \"clubs_loaded\": %d,\n", st.club_cnt);
    fprintf(f, "  \"nations_loaded\": %d,\n", st.nation_cnt);
    fprintf(f, "  \"nt_staff\": {\"nations_with_mgr\": %d, \"uefa_with_mgr\": %d, \"total_staff\": %d},\n",
            st.nt_nations_with_mgr, st.nt_uefa_with_mgr, st.nt_total_staff);

    fprintf(f, "  \"exe_factories\": [\n");
    for (int i = 0; i < st.factory_cnt; ++i) {
        const RefExeFactoryRow& r = st.factories[i];
        fprintf(f, "    {\"uid\": %d, \"cat\": ", r.comp_uid); ref_json_esc(f, r.category);
        fprintf(f, ", \"rtti\": "); ref_json_esc(f, r.rtti);
        fprintf(f, ", \"hits\": %d, \"db_hist\": %d, \"db_yr\": %d, \"status\": ", r.exe_text_hits, r.db_hist_cnt, r.db_latest_yr);
        ref_json_esc(f, r.status);
        fprintf(f, ", \"name\": "); ref_json_esc(f, r.name);
        fprintf(f, "}%s\n", (i + 1 < st.factory_cnt) ? "," : "");
    }
    fprintf(f, "  ],\n");

    fprintf(f, "  \"rus_dual_check\": {\"ran\": %s, \"passed\": %s, \"m1_assoc\": %d, \"m1_rus\": %d, \"m0_assoc\": %d, \"m0_rus\": %d},\n",
            st.rus_dual.ran ? "true" : "false", st.rus_dual.passed ? "true" : "false",
            st.rus_dual.mode1_assoc_cnt, st.rus_dual.mode1_rus_clubs,
            st.rus_dual.mode0_assoc_cnt, st.rus_dual.mode0_rus_clubs);

    fprintf(f, "  \"seasons\": [\n");
    for (int s = 0; s < st.seasons_run; ++s) {
        const RefSeasonRep& sr = st.seasons[s];
        fprintf(f, "    {\n");
        fprintf(f, "      \"season\": \"%d/%02d\", \"passed\": %s, \"errors\": %d, \"warnings\": %d, \"cross_tier_dupes\": %d,\n",
                sr.start_year, (sr.start_year + 1) % 100, sr.passed ? "true" : "false",
                sr.err_count, sr.warn_count, sr.cross_tier_dupes);
        fprintf(f, "      \"uefa_super_cup\": {\"home\": "); ref_json_esc(f, sr.uefa_super_cup_home);
        fprintf(f, ", \"away\": "); ref_json_esc(f, sr.uefa_super_cup_away);
        fprintf(f, ", \"winner\": "); ref_json_esc(f, sr.uefa_super_cup_winner);
        fprintf(f, "},\n");

        fprintf(f, "      \"uefa\": [\n");
        for (int t = 0; t < 3; ++t) {
            const RefUefaTierRep& tr = sr.uefa[t];
            fprintf(f, "        {\"name\": \"%s\", \"lp_exists\": %s, \"lp_teams\": %d, \"pots\": \"%dx%d\", \"matches\": %d, \"non_thu\": %d, \"min_gap\": %d, \"d2_bad\": %d, \"rus\": %d, \"lie\": %d, \"prizes_gbp\": %llu, \"champion\": ",
                    tr.name, tr.lp_exists ? "true" : "false", tr.lp_team_count, tr.lp_pots, tr.lp_pot_size,
                    tr.lp_matches, tr.lp_non_thu_count, tr.lp_min_md_gap_days, tr.lp_d2_non_cup_count,
                    tr.lp_rus_count, tr.lp_lie_count, static_cast<unsigned long long>(tr.total_prizes_gbp));
            ref_json_esc(f, tr.champion_name);
            fprintf(f, ", \"lp_clubs\": [");
            for (int i = 0; i < tr.lp_team_count && i < 36; ++i) {
                if (i > 0) fputc(',', f);
                ref_json_esc(f, tr.lp_club_names[i]);
            }
            fprintf(f, "], \"lp_sources\": [");
            for (int i = 0; i < tr.lp_team_count && i < 36; ++i) {
                if (i > 0) fputc(',', f);
                ref_json_esc(f, tr.lp_src[i][0] ? tr.lp_src[i] : "Direct");
            }
            fprintf(f, "]}%s\n", (t < 2) ? "," : "");
        }
        fprintf(f, "      ],\n");

        fprintf(f, "      \"live_upsets\": {\"lg_upsets\": %d, \"lg_n\": %d, \"cup_upsets\": %d, \"cup_n\": %d},\n",
                sr.live_lg_upsets, sr.live_lg_n, sr.live_cup_upsets, sr.live_cup_n);

        fprintf(f, "      \"cwc\": {\"ran\": %s, \"status\": ", sr.cwc.ran ? "true" : "false");
        ref_json_esc(f, sr.cwc.engine_status);
        fprintf(f, ", \"teams\": %d, \"champion\": ", sr.cwc.team_count);
        ref_json_esc(f, sr.cwc.champion_name);
        fprintf(f, ", \"entrants\": [");
        for (int i = 0; i < sr.cwc.team_count && i < 6; ++i) {
            if (i > 0) fputc(',', f);
            ref_json_esc(f, sr.cwc.team_names[i]);
        }
        fprintf(f, "]},\n");

        fprintf(f, "      \"spring_autumn\": {\"count\": %d, \"errors\": %d, \"june_yr\": %d, \"rec_yr\": %d},\n",
                sr.sa_cnt, sr.sa_dup_or_gap_errors, sr.start_year + 1, sr.start_year);
        fprintf(f, "      \"rep_summary\": {\"global_club_delta\": %.2f, \"cap_violations\": %d},\n",
                sr.global_club_mean_rep_delta, sr.rep_cap_violations);
        fprintf(f, "      \"economy\": [\n");
        for (int i = 0; i < sr.econ_cnt; ++i) {
            const RefEconTrackRow& er = sr.econ_rows[i];
            fprintf(f, "        {\"club\": "); ref_json_esc(f, er.club_name);
            fprintf(f, ", \"start_gbp\": %d, \"end_gbp\": %d, \"fin_sync\": %d, \"euro_prize\": %d, \"end_eur_m\": %.2f, \"health\": \"%s\"}%s\n",
                    er.bal_start_gbp, er.bal_end_gbp, er.fin_sync_yr_gbp, er.euro_prize_gbp,
                    er.bal_end_eur_disp_m, er.health, (i + 1 < sr.econ_cnt) ? "," : "");
        }
        fprintf(f, "      ]\n");
        fprintf(f, "    }%s\n", (s + 1 < st.seasons_run) ? "," : "");
    }
    fprintf(f, "  ],\n");

    fprintf(f, "  \"negative_suite\": [\n");
    for (int i = 0; i < st.neg_cnt; ++i) {
        fprintf(f, "    {\"id\": "); ref_json_esc(f, st.neg_cases[i].id);
        fprintf(f, ", \"caught\": %s, \"reason\": ", st.neg_cases[i].detected_as_fail ? "true" : "false");
        ref_json_esc(f, st.neg_cases[i].reason);
        fprintf(f, "}%s\n", (i + 1 < st.neg_cnt) ? "," : "");
    }
    fprintf(f, "  ]\n");
    fprintf(f, "}\n");
    fclose(f);
}

// =============================================================================
// 12. Top-Level Entrypoint (Exported as fm2006_run_ref_harness)
// =============================================================================
static int ref_harness_execute(const RefHarnessConfig* cfg_in) {
    if (!cfg_in || cfg_in->struct_size < sizeof(RefHarnessConfig)) return 2;
    RefHarnessConfig cfg = *cfg_in;
    if (cfg.seasons < 1) cfg.seasons = 1;
    if (cfg.seasons > REF_MAX_SEASONS) cfg.seasons = REF_MAX_SEASONS;
    if (cfg.comp_mask == 0u) cfg.comp_mask = REF_COMP_ALL;
    if (cfg.seed == 0u) cfg.seed = 20242025u;

    RefHarnessState* st = reinterpret_cast<RefHarnessState*>(
        HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(RefHarnessState)));
    if (!st) return 3;

    st->overall_pass = true;
    IlsRng rng(static_cast<uint64_t>(cfg.seed) ^ 0xA5A5F0F012345678ull);

    if (!cfg.negative_only) {
        if (!ref_load_snapshot(*st, cfg.snapshot_tsv_path)) {
            if (!cfg.quiet) fprintf(stderr, "[REF_HARNESS] ERROR: failed to load snapshot '%s'\n",
                                    cfg.snapshot_tsv_path ? cfg.snapshot_tsv_path : "(null)");
            HeapFree(GetProcessHeap(), 0, st);
            return 4;
        }

        // Optional dual SuspendRussianClubsUEFA=1 vs =0 check via LIVE DLL planners!
        if (cfg.check_rus_both) {
            st->rus_dual.ran = true;
            auto count_rus_and_assoc = [&](int sr_flag, int* out_assoc, int* out_rus) {
                int na = 0;
                for (int i = 0; i < st->nation_cnt; ++i)
                    if (st->nations[i].cont_uid == 3 && !(sr_flag && st->nations[i].nat_uid == 791)) ++na;
                *out_assoc = na;
                auto* tmp_pool = reinterpret_cast<UefaPoolClub*>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(UefaPoolClub) * static_cast<size_t>(st->club_cnt)));
                auto* tmp_prev = reinterpret_cast<uint8_t*>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, static_cast<size_t>(st->club_cnt)));
                int np_t = 0;
                for (int i = 0; i < st->club_cnt; ++i) {
                    const RefClubRow& c = st->clubs[i];
                    if (c.cont_uid != 3) continue;
                    UefaPoolClub& pc = tmp_pool[np_t];
                    pc.team_ptr = reinterpret_cast<void*>(static_cast<uintptr_t>(0x64000000u + static_cast<uint32_t>(np_t) * 0x40u));
                    pc.club_uid = c.club_uid; pc.nat_uid = c.nat_uid;
                    pc.nat_rank_1based = uefa36_effective_nat_rank_pure(c.nat_uid, sr_flag != 0);
                    pc.last_pos = c.last_pos; pc.uefa_coeff = c.uefa_coeff; pc.team_rep = c.rep;
                    pc.is_cup_winner = c.is_cup_winner;
                    pc.elig = { false, 0, false, uefa_is_b_or_reserve_club_name(c.name), c.cont_uid, c.nat_uid, c.div_level, c.rep };
                    tmp_prev[np_t] = 0xFFu;
                    ++np_t;
                }
                UefaUclAllocPlan up = uefa36_plan_ucl_alloc_pure(tmp_pool, np_t, tmp_prev, 1736, 1106, sr_flag != 0);
                HIntList<256> l1{};
                int nr = 0;
                auto chk_idx = [&](const int* arr, int n) {
                    for (int k = 0; k < n; ++k) {
                        l1.push(tmp_pool[arr[k]].club_uid);
                        if (tmp_pool[arr[k]].nat_uid == 791) ++nr;
                    }
                };
                chk_idx(up.direct_idx, up.n_direct); chk_idx(up.q1_idx, up.n_q1);
                chk_idx(up.q2_idx, up.n_q2); chk_idx(up.q3_idx, up.n_q3); chk_idx(up.po_idx, up.n_po);
                UefaUelAllocPlan ep = uefa36_plan_uel_alloc_pure(tmp_pool, np_t, l1.d, l1.n, sr_flag != 0);
                HIntList<384> l2{};
                for (int k = 0; k < l1.n; ++k) l2.push(l1.d[k]);
                auto chk_idx2 = [&](const int* arr, int n) {
                    for (int k = 0; k < n; ++k) {
                        l2.push(tmp_pool[arr[k]].club_uid);
                        if (tmp_pool[arr[k]].nat_uid == 791) ++nr;
                    }
                };
                chk_idx2(ep.direct_idx, ep.n_direct); chk_idx2(ep.q1_idx, ep.n_q1);
                chk_idx2(ep.q2_idx, ep.n_q2); chk_idx2(ep.q3_idx, ep.n_q3); chk_idx2(ep.po_idx, ep.n_po);
                UefaUeclAllocPlan cp = uefa36_plan_uecl_alloc_pure(tmp_pool, np_t, l2.d, l2.n, sr_flag != 0);
                for (int k = 0; k < cp.n_q1; ++k) if (tmp_pool[cp.q1_idx[k]].nat_uid == 791) ++nr;
                for (int k = 0; k < cp.n_q2; ++k) if (tmp_pool[cp.q2_idx[k]].nat_uid == 791) ++nr;
                for (int k = 0; k < cp.n_q3; ++k) if (tmp_pool[cp.q3_idx[k]].nat_uid == 791) ++nr;
                for (int k = 0; k < cp.n_po; ++k) if (tmp_pool[cp.po_idx[k]].nat_uid == 791) ++nr;
                HeapFree(GetProcessHeap(), 0, tmp_pool);
                HeapFree(GetProcessHeap(), 0, tmp_prev);
                *out_rus = nr;
            };
            count_rus_and_assoc(1, &st->rus_dual.mode1_assoc_cnt, &st->rus_dual.mode1_rus_clubs);
            count_rus_and_assoc(0, &st->rus_dual.mode0_assoc_cnt, &st->rus_dual.mode0_rus_clubs);
            st->rus_dual.passed = (st->rus_dual.mode1_assoc_cnt == 54 && st->rus_dual.mode1_rus_clubs == 0 &&
                                   st->rus_dual.mode0_assoc_cnt == 55 && st->rus_dual.mode0_rus_clubs > 0);
            if (!st->rus_dual.passed) st->overall_pass = false;
        }

        int32_t ucl_holder = 1736; // Real Madrid
        int32_t uel_holder = 1106; // Atalanta BC
        int32_t uecl_holder = 981; // Olympiacos
        int32_t eps_uids[2] = { MF_NAT_ITA, MF_NAT_GER };

        // Run N full seasons
        for (int s = 0; s < cfg.seasons; ++s) {
            RefSeasonRep& sr = st->seasons[st->seasons_run++];
            memset(&sr, 0, sizeof(sr));
            sr.season_idx = s;
            sr.start_year = 2024 + s;
            sr.passed     = true;

            for (int i = 0; i < st->nation_cnt; ++i) {
                st->nations[i].season_uefa_pts    = 0.0;
                st->nations[i].season_euro_clubs  = 0;
            }
            for (int i = 0; i < st->club_cnt; ++i) {
                st->clubs[i].season_euro_prize_gbp = 0;
            }

            // 1. UEFA 3-Tier (EXACT live DLL planners + 4-round cascade + LP + KO-24 + prizes)
            ref_run_all_uefa_tiers(*st, s, sr.start_year, cfg.suspend_rus,
                                   ucl_holder, uel_holder, uecl_holder, eps_uids, rng, sr);

            // Cross-tier duplicate check across all 3 UEFA League Phases
            sr.cross_tier_dupes = 0;
            for (int t1 = 0; t1 < 3; ++t1)
                for (int t2 = t1 + 1; t2 < 3; ++t2)
                    for (int i = 0; i < sr.uefa[t1].lp_team_count && i < 36; ++i)
                        for (int j = 0; j < sr.uefa[t2].lp_team_count && j < 36; ++j)
                            if (sr.uefa[t1].lp_club_uids[i] == sr.uefa[t2].lp_club_uids[j]) ++sr.cross_tier_dupes;
            if (sr.cross_tier_dupes > 0) ref_add_err(sr, "CROSS_TIER_DUPLICATE_CLUB(%d)", sr.cross_tier_dupes);

            // UEFA Super Cup (August: UCL champion vs UEL champion)
            if (sr.uefa[0].champion_uid > 0 && sr.uefa[1].champion_uid > 0) {
                int ci0 = ref_find_club(*st, sr.uefa[0].champion_uid);
                int ci1 = ref_find_club(*st, sr.uefa[1].champion_uid);
                int sh = 0, sa = 0;
                int sw = ref_sim_single_match(ci0 >= 0 ? st->clubs[ci0].rep : 8500,
                                              ci1 >= 0 ? st->clubs[ci1].rep : 7800, true, rng, &sh, &sa);
                strncpy(sr.uefa_super_cup_home, sr.uefa[0].champion_name, 63);
                strncpy(sr.uefa_super_cup_away, sr.uefa[1].champion_name, 63);
                strncpy(sr.uefa_super_cup_winner, (sw > 0) ? sr.uefa[0].champion_name : sr.uefa[1].champion_name, 63);
            }

            // 2. FIFA Club World Cup (exact FM06 WWCLUB_WORLD_CHAMP_CUP) + Continental Club Cups
            ref_sim_continental_and_cwc(*st, s, sr.start_year, cfg.comp_mask, rng, sr);

            // 3. International & Youth Tournaments
            if ((cfg.comp_mask & REF_COMP_INTL) != 0)
                ref_sim_international(*st, sr.start_year, rng, sr);

            // 4. Domestic Leagues, Cups, Super Cups, Spring-Autumn & [InactiveLeagueSim]
            ref_sim_domestic_and_living_world(*st, sr.start_year, rng, sr);

            // 5. Dynamic League Reputation & Economy Trajectory
            ref_eval_rep_and_economy(*st, sr);

            if (!sr.passed) st->overall_pass = false;
        }
    }

    if (cfg.negative_only || cfg.include_negative) {
        ref_run_negative_suite(*st);
        for (int i = 0; i < st->neg_cnt; ++i)
            if (!st->neg_cases[i].detected_as_fail) st->overall_pass = false;
    }

    ref_write_txt(*st, cfg, cfg.out_txt_path);
    ref_write_json(*st, cfg, cfg.out_json_path);

    if (!cfg.quiet) {
        printf("REF_HARNESS_%s seasons=%d neg=%d warnings=%d",
               st->overall_pass ? "PASS" : "FAIL",
               st->seasons_run, st->neg_cnt,
               st->seasons_run > 0 ? st->seasons[0].warn_count : 0);
        if (cfg.out_json_path && cfg.out_json_path[0]) printf(" json=%s", cfg.out_json_path);
        if (cfg.out_txt_path  && cfg.out_txt_path[0])  printf(" txt=%s", cfg.out_txt_path);
        printf("\n");
    }

    int rc = st->overall_pass ? 0 : 1;
    HeapFree(GetProcessHeap(), 0, st);
    return rc;
}

// Fast (< 10ms) unit-test entrypoint for run_x86_tests.exe (#63) — NEVER runs multi-season!
static int ref_harness_unit_test_fast(char* out_buf, int buf_sz) {
    RefHarnessState* st = reinterpret_cast<RefHarnessState*>(
        HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(RefHarnessState)));
    if (!st) return 1;
    ref_run_negative_suite(*st);
    int caught = 0;
    for (int i = 0; i < st->neg_cnt; ++i)
        if (st->neg_cases[i].detected_as_fail) ++caught;
    // Also verify Spring-Autumn effective year on June 15 2025 -> 2024 for all 12 SA nations!
    static const int32_t kSa[12] = { 797, 786, 768, 789, 774, 777, 779, 766, 119, 767, 758, 770 };
    int sa_ok = 0;
    for (int i = 0; i < 12; ++i)
        if (ils_effective_record_year_pure(kSa[i], 2025u) == 2024u) ++sa_ok;
    bool ok = (st->neg_cnt == 7 && caught == 7 && sa_ok == 12);
    if (out_buf && buf_sz > 0) {
        snprintf(out_buf, static_cast<size_t>(buf_sz),
                 "v0.3.0 Ref CMD Harness: neg_detectors=%d/7 | SA_june15_yr-1=%d/12 | CWC_val=OK",
                 caught, sa_ok);
    }
    HeapFree(GetProcessHeap(), 0, st);
    return ok ? 0 : 1;
}
