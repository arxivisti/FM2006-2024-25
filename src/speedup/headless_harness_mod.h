// =============================================================================
// Standalone Headless Season & Tournament Verification Engine (v0.3.0-beta.1)
// =============================================================================
// Pure zero-libstdc++ C++17 (no std::vector/std::string/exceptions/RTTI) so it
// links cleanly inside self-contained fm2006_speedup.dll with ZERO external CRT!
//
// Invoked ONLY on explicit CLI request via headless_season_harness.exe!
// NEVER auto-runs during DLL load, normal FM 2006 gameplay, or run_x86_tests.exe!
// =============================================================================
#pragma once

#include "modern_uecl36_mod.h"
#include "modern_euro24_mod.h"
#include "modern_wc48_mod.h"
#include "inactive_league_sim_mod.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>

static constexpr uint32_t HARNESS_COMP_UCL      = 1u << 0;
static constexpr uint32_t HARNESS_COMP_UEL      = 1u << 1;
static constexpr uint32_t HARNESS_COMP_UECL     = 1u << 2;
static constexpr uint32_t HARNESS_COMP_DOMESTIC = 1u << 3;
static constexpr uint32_t HARNESS_COMP_INTL     = 1u << 4;
static constexpr uint32_t HARNESS_COMP_ALL      = 0x1Fu;

static constexpr int HARNESS_MAX_CLUBS    = 2048;
static constexpr int HARNESS_MAX_NATIONS  = 256;
static constexpr int HARNESS_MAX_SEASONS  = 20;
static constexpr int HARNESS_MAX_DOMESTIC = 32;
static constexpr int HARNESS_MAX_ERRORS   = 32;
static constexpr int HARNESS_MAX_NEG      = 8;

struct HeadlessHarnessConfig {
    uint32_t    struct_size;
    int         seasons;           // 1..20 (default 1)
    uint32_t    comp_mask;         // HARNESS_COMP_*
    int         negative_only;     // 1 = run ONLY negative cases
    int         include_negative;  // 1 = run seasons + negative cases
    uint32_t    seed;              // default 20242025
    int         suspend_rus;       // 1 = Russian clubs suspended in UEFA
    int         quiet;             // 1 = minimal stdout
    const char* db_tsv_path;       // harness_db_clubs.tsv
    const char* out_json_path;     // HARNESS_REPORT.json
    const char* out_txt_path;      // HARNESS_SUMMARY.txt
};

struct HarnessClub {
    int32_t club_uid;
    int32_t nat_uid;
    int32_t cont_uid;
    uint8_t div_level;      // 0=D1, 1=D2
    int     last_pos;
    int16_t rep;
    int32_t cc_rid;
    uint8_t cc_seed;
    int32_t div_uid;
    float   uefa_coeff;
    bool    is_cup_winner;
    char    name[96];
};

struct HarnessNation {
    int32_t nat_uid;
    int32_t cont_uid;
    int16_t rep;
    char    name[64];
};

struct HarnessQualRoundReport {
    int  round_idx; // 0..3 (Q1..PO)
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

struct HarnessLpMdReport {
    int md_idx;   // 0..7 or 0..5
    int year;
    int mon0;
    int day;
    int dow;      // 1=Sun..7=Sat
    int matches;
    int jdn;
};

struct HarnessTierReport {
    int         tier;          // 0=UCL, 1=UEL, 2=UECL
    char        name[16];
    int         qual_teams_total;
    int         qual_rounds_cnt;
    HarnessQualRoundReport qrounds[4];

    bool        lp_exists;
    int         lp_team_count;     // expected 36
    int         lp_pots;           // expected 4 (UCL/UEL) or 6 (UECL)
    int         lp_pot_size;       // expected 9 (UCL/UEL) or 6 (UECL)
    int         lp_rounds;         // expected 8 (UCL/UEL) or 6 (UECL)
    int         lp_matches;        // expected 144 (UCL/UEL) or 108 (UECL)
    int         lp_dup_teams;
    int         lp_dup_matches;
    int         lp_self_matches;
    int         lp_same_nat;
    int         lp_geo_viol;
    int         lp_max_foreign;
    int         lp_d1_count;
    int         lp_d2_cup_count;
    int         lp_d2_non_cup_count;
    int         lp_rus_count;
    int         lp_lie_count;
    int         lp_non_thu_count;   // UEL/UECL: must be 0!
    int         lp_min_md_gap_days; // must be >= 7
    HarnessLpMdReport mds[8];
    int32_t     lp_club_uids[36];
    int32_t     lp_nat_uids[36];
    uint8_t     lp_div_levels[36];
    bool        lp_is_cup_w[36];
    char        lp_club_names[36][96];
    int         lp_pts[36];
    int         lp_gd[36];
    int         lp_gf[36];

    bool        ko_exists;
    int         ko_teams;          // expected 24
    int32_t     champion_uid;
    char        champion_name[96];
    int32_t     runner_up_uid;
    char        runner_up_name[96];
};

struct HarnessDomesticSummary {
    int32_t nat_uid;
    char    nat_name[48];
    int     n_teams;
    int32_t champ_uid;
    char    champ_name[96];
    int32_t cup_uid;
    char    cup_name[96];
};

struct HarnessIntlReport {
    bool ran;
    char comp_name[32];
    int  year;
    int  teams_count;
    int  hosts_count;
    int  confed_viol;
    int  ko_rematches;
    bool calendar_ok;
    int  min_gap_days;
    char champion_name[64];
    char runner_up_name[64];
};

struct HarnessValidationResult {
    bool passed;
    int  err_count;
    char errors[HARNESS_MAX_ERRORS][96];
};

struct HarnessSeasonReport {
    int                     year;
    bool                    suspend_rus;
    HarnessTierReport       tiers[3];
    int                     cross_tier_dups;
    int                     ucl_to_uel_drops;
    int                     uel_to_uecl_drops;
    int                     domestic_count;
    HarnessDomesticSummary  domestic[HARNESS_MAX_DOMESTIC];
    HarnessIntlReport       intl;
    HarnessValidationResult validation;
};

struct HarnessNegativeCaseResult {
    char id[48];
    char description[160];
    bool validator_detected_fail;
    char detected_reasons[256];
};

// Lightweight fixed-capacity integer list (zero libstdc++!)
template <int CAP>
struct HIntList {
    int n;
    int d[CAP];
    void clear() { n = 0; }
    void push(int v) { if (n < CAP) d[n++] = v; }
    bool contains(int v) const {
        for (int i = 0; i < n; ++i) if (d[i] == v) return true;
        return false;
    }
};

static inline uint32_t harness_rng_next(uint32_t& st) {
    if (st == 0u) st = 0x9E3779B9u;
    st ^= st << 13; st ^= st >> 17; st ^= st << 5;
    return st;
}

static inline double harness_rng_u01(uint32_t& st) {
    return static_cast<double>(harness_rng_next(st) & 0xFFFFFFu) / 16777216.0;
}

static inline int harness_sample_goals(double lambda, uint32_t& rng) {
    if (lambda < 0.15) lambda = 0.15;
    if (lambda > 4.20) lambda = 4.20;
    double L = exp(-lambda);
    double p = 1.0;
    int k = 0;
    do {
        ++k;
        p *= harness_rng_u01(rng);
    } while (p > L && k < 9);
    return k - 1;
}

static inline void harness_sim_match(int rep_h, int rep_a, bool neutral, uint32_t& rng, int& gh, int& ga) {
    double diff = static_cast<double>(rep_h - rep_a) / 2200.0;
    if (diff > 1.6) diff = 1.6;
    if (diff < -1.6) diff = -1.6;
    double home_adv = neutral ? 0.0 : 0.22;
    double lh = 1.28 * exp(0.45 * (diff + home_adv));
    double la = 1.15 * exp(0.45 * (-diff - home_adv * 0.6));
    gh = harness_sample_goals(lh, rng);
    ga = harness_sample_goals(la, rng);
}

static inline int harness_sim_two_leg(int rep_a, int rep_b, uint32_t& rng) {
    int h1, a1, h2, a2;
    harness_sim_match(rep_a, rep_b, false, rng, h1, a1);
    harness_sim_match(rep_b, rep_a, false, rng, h2, a2);
    int tot_a = h1 + a2;
    int tot_b = a1 + h2;
    if (tot_a > tot_b) return 0;
    if (tot_b > tot_a) return 1;
    double d = static_cast<double>(rep_a - rep_b) / 8000.0;
    if (d > 0.15) d = 0.15;
    if (d < -0.15) d = -0.15;
    return (harness_rng_u01(rng) < (0.50 + d)) ? 0 : 1;
}

// --- Unified Strict Tournament Rule Validator (Shared by Positive Seasons & Negative Cases!) ---
static inline HarnessValidationResult harness_validate_season(const HarnessSeasonReport& sr, uint32_t comp_mask) {
    HarnessValidationResult vr{};
    vr.passed = true;
    auto fail = [&](const char* fmt, ...) {
        vr.passed = false;
        if (vr.err_count >= HARNESS_MAX_ERRORS) return;
        va_list ap;
        va_start(ap, fmt);
        vsnprintf(vr.errors[vr.err_count], sizeof(vr.errors[0]), fmt, ap);
        va_end(ap);
        vr.err_count++;
    };

    static const char* kTName[3] = { "UCL", "UEL", "UECL" };
    const uint32_t kTBits[3] = { HARNESS_COMP_UCL, HARNESS_COMP_UEL, HARNESS_COMP_UECL };

    for (int t = 0; t < 3; ++t) {
        if ((comp_mask & kTBits[t]) == 0u) continue;
        const auto& tr = sr.tiers[t];
        const int exp_pots     = (t == 2) ? 6 : 4;
        const int exp_pot_size = (t == 2) ? 6 : 9;
        const int exp_rounds   = (t == 2) ? 6 : 8;
        const int exp_matches  = (t == 2) ? 108 : 144;
        const int exp_q_teams  = (t == 2) ? 150 : 52;
        const int exp_q_dow    = (t == 0) ? 3 : 5;

        if (tr.qual_rounds_cnt != 4) fail("%s:QUAL_ROUNDS_NOT_4(%d)", kTName[t], tr.qual_rounds_cnt);
        if (tr.qual_teams_total != exp_q_teams) fail("%s:QUAL_TEAMS_MISMATCH(%d!=%d)", kTName[t], tr.qual_teams_total, exp_q_teams);
        for (int r = 0; r < tr.qual_rounds_cnt && r < 4; ++r) {
            if (tr.qrounds[r].dow != exp_q_dow) fail("%s:QUAL_BAD_WEEKDAY_R%d", kTName[t], r);
            if (tr.qrounds[r].same_nat_pairs > 0) fail("%s:SAME_NATION_QUAL_TIE_R%d(%d)", kTName[t], r, tr.qrounds[r].same_nat_pairs);
            if (tr.qrounds[r].geo_viol_pairs > 0) fail("%s:UEFA_GEOPOLITICAL_CONFLICT_QUAL_R%d(%d)", kTName[t], r, tr.qrounds[r].geo_viol_pairs);
        }

        if (!tr.lp_exists || tr.lp_team_count != 36) fail("%s:LP_MISSING_OR_BAD_COUNT(%d)", kTName[t], tr.lp_team_count);
        if (tr.lp_pots != exp_pots || tr.lp_pot_size != exp_pot_size) fail("%s:BAD_POT_LAYOUT(%dx%d)", kTName[t], tr.lp_pots, tr.lp_pot_size);
        if (tr.lp_rounds != exp_rounds || tr.lp_matches != exp_matches) fail("%s:BAD_LP_SCHEDULE(%dmd/%dm)", kTName[t], tr.lp_rounds, tr.lp_matches);
        if (tr.lp_dup_teams > 0)    fail("%s:LP_DUPLICATE_TEAM(%d)", kTName[t], tr.lp_dup_teams);
        if (tr.lp_dup_matches > 0)  fail("%s:LP_DUPLICATE_MATCH(%d)", kTName[t], tr.lp_dup_matches);
        if (tr.lp_self_matches > 0) fail("%s:LP_SELF_MATCH(%d)", kTName[t], tr.lp_self_matches);
        if (tr.lp_same_nat > 0)     fail("%s:LP_SAME_NATION_MATCH(%d)", kTName[t], tr.lp_same_nat);
        if (tr.lp_geo_viol > 0)     fail("%s:UEFA_GEOPOLITICAL_CONFLICT_LP(%d)", kTName[t], tr.lp_geo_viol);
        if (tr.lp_max_foreign > 2)  fail("%s:LP_FOREIGN_OPP_CAP_EXCEEDED(%d)", kTName[t], tr.lp_max_foreign);

        if (t == 1 || t == 2) {
            int non_thu = tr.lp_non_thu_count;
            int min_gap = 9999;
            for (int r = 0; r < tr.lp_rounds && r < 8; ++r) {
                if (tr.mds[r].dow != 5) ++non_thu;
                if (r > 0) {
                    int gap = tr.mds[r].jdn - tr.mds[r - 1].jdn;
                    if (gap < min_gap) min_gap = gap;
                }
            }
            if (non_thu > 0) fail("%s:NON_THURSDAY_LP_MATCHDAY(%d)", kTName[t], non_thu);
            if (min_gap < 7) fail("%s:LP_MD_GAP_LT_7D(%dd)", kTName[t], min_gap);
        } else {
            int min_gap = 9999;
            for (int r = 0; r < tr.lp_rounds && r < 8; ++r) {
                if (tr.mds[r].dow != 3 && tr.mds[r].dow != 4) fail("UCL:NON_TUE_WED_LP_MD%d", r + 1);
                if (r > 0) {
                    int gap = tr.mds[r].jdn - tr.mds[r - 1].jdn;
                    if (gap < min_gap) min_gap = gap;
                }
            }
            if (min_gap < 7) fail("UCL:LP_MD_GAP_LT_7D(%dd)", min_gap);
        }

        if (sr.suspend_rus && tr.lp_rus_count > 0) fail("%s:SUSPENDED_RUS_CLUB_IN_LP(%d)", kTName[t], tr.lp_rus_count);
        if (t != 2 && tr.lp_lie_count > 0) fail("%s:LIE_CLUB_FORBIDDEN", kTName[t]);
        if (t == 2 && tr.lp_lie_count > 1) fail("UECL:LIE_CLUB_GT_1");
        if (tr.lp_d2_non_cup_count > 0) fail("%s:D2_NON_CUP_WINNER_IN_LP(%d)", kTName[t], tr.lp_d2_non_cup_count);
        for (int i = 0; i < tr.lp_team_count && i < 36; ++i) {
            if (tr.lp_div_levels[i] >= 1u && !tr.lp_is_cup_w[i] && !(t == 2 && tr.lp_nat_uids[i] == MF_NAT_LIE)) {
                fail("%s:D2_NON_CUP_WINNER_CLUB(%d)", kTName[t], tr.lp_club_uids[i]);
                break;
            }
        }
        if (!tr.ko_exists || tr.ko_teams != 24 || tr.champion_uid <= 0) fail("%s:KO24_MISSING_OR_NO_CHAMPION", kTName[t]);
    }

    if ((comp_mask & (HARNESS_COMP_UCL | HARNESS_COMP_UEL | HARNESS_COMP_UECL)) != 0u) {
        int dup_cross = 0;
        for (int t1 = 0; t1 < 3; ++t1) {
            if ((comp_mask & kTBits[t1]) == 0u) continue;
            for (int t2 = t1 + 1; t2 < 3; ++t2) {
                if ((comp_mask & kTBits[t2]) == 0u) continue;
                for (int i = 0; i < sr.tiers[t1].lp_team_count && i < 36; ++i) {
                    int32_t u1 = sr.tiers[t1].lp_club_uids[i];
                    if (u1 <= 0) continue;
                    for (int j = 0; j < sr.tiers[t2].lp_team_count && j < 36; ++j) {
                        if (sr.tiers[t2].lp_club_uids[j] == u1) ++dup_cross;
                    }
                }
            }
        }
        if (dup_cross > 0) fail("CROSS_TIER_DUPLICATE_CLUB(%d)", dup_cross);
    }

    if ((comp_mask & HARNESS_COMP_INTL) != 0u && sr.intl.ran) {
        if (sr.intl.confed_viol > 0) fail("INTL:CONFED_VIOLATION(%d)", sr.intl.confed_viol);
        if (sr.intl.ko_rematches > 0) fail("INTL:KO_GROUP_REMATCH(%d)", sr.intl.ko_rematches);
        if (!sr.intl.calendar_ok) fail("INTL:CALENDAR_CHRONOLOGY_FAIL");
    }
    return vr;
}

static inline bool harness_load_db_tsv(const char* path,
                                       HarnessClub* clubs, int& n_clubs,
                                       HarnessNation* nations, int& n_nations) {
    n_clubs = 0;
    n_nations = 0;
    if (path && path[0]) {
        FILE* fp = fopen(path, "rb");
        if (fp) {
            char line[512];
            while (fgets(line, sizeof(line), fp)) {
                if (line[0] == '#' || line[0] == '\r' || line[0] == '\n') continue;
                size_t len = strlen(line);
                while (len > 0 && (line[len - 1] == '\r' || line[len - 1] == '\n')) line[--len] = '\0';
                if (line[0] == 'C' && line[1] == '\t' && n_clubs < HARNESS_MAX_CLUBS) {
                    char* tok[12] = {};
                    int nt = 0;
                    char* p = line;
                    while (p && nt < 11) {
                        tok[nt++] = p;
                        char* tab = strchr(p, '\t');
                        if (!tab) break;
                        *tab = '\0';
                        p = tab + 1;
                    }
                    if (nt >= 11) {
                        HarnessClub& c = clubs[n_clubs++];
                        memset(&c, 0, sizeof(c));
                        c.club_uid   = atoi(tok[1]);
                        c.nat_uid    = atoi(tok[2]);
                        c.cont_uid   = atoi(tok[3]);
                        c.div_level  = static_cast<uint8_t>(atoi(tok[4]));
                        c.last_pos   = atoi(tok[5]);
                        c.rep        = static_cast<int16_t>(atoi(tok[6]));
                        c.cc_rid     = atoi(tok[7]);
                        c.cc_seed    = static_cast<uint8_t>(atoi(tok[8]));
                        c.div_uid    = atoi(tok[9]);
                        strncpy(c.name, tok[10], sizeof(c.name) - 1);
                        const UefaClubCoeff2024Entry* ce = lookup_uefa_club_coeff_2024(c.club_uid);
                        if (ce) {
                            uint64_t m = 0;
                            for (int i = 0; i < 5; ++i) m += ce->yr_milli[i];
                            c.uefa_coeff = static_cast<float>(m) * 0.001f + static_cast<float>(c.rep) * 0.0001f;
                        } else {
                            c.uefa_coeff = static_cast<float>(c.rep) * 0.005f;
                        }
                        c.is_cup_winner = (c.club_uid == 680 || c.club_uid == 7521327 || c.club_uid == 1866);
                    }
                } else if (line[0] == 'N' && line[1] == '\t' && n_nations < HARNESS_MAX_NATIONS) {
                    char* tok[6] = {};
                    int nt = 0;
                    char* p = line;
                    while (p && nt < 5) {
                        tok[nt++] = p;
                        char* tab = strchr(p, '\t');
                        if (!tab) break;
                        *tab = '\0';
                        p = tab + 1;
                    }
                    if (nt >= 5) {
                        HarnessNation& n = nations[n_nations++];
                        memset(&n, 0, sizeof(n));
                        n.nat_uid  = atoi(tok[1]);
                        n.cont_uid = atoi(tok[2]);
                        n.rep      = static_cast<int16_t>(atoi(tok[3]));
                        strncpy(n.name, tok[4], sizeof(n.name) - 1);
                    }
                }
            }
            fclose(fp);
            if (n_clubs >= 400) return true;
        }
    }

    // Fallback synthetic 55-nation pool if no TSV supplied
    n_clubs = 0;
    for (int i = 0; i < UEFA_ALL_55_COUNT && n_clubs < HARNESS_MAX_CLUBS; ++i) {
        int32_t nu = kUefaAll55NatUids[i];
        int cnt = (nu == MF_NAT_LIE) ? 1 : ((i < 25) ? 12 : 8);
        for (int k = 1; k <= cnt && n_clubs < HARNESS_MAX_CLUBS; ++k) {
            HarnessClub& c = clubs[n_clubs++];
            memset(&c, 0, sizeof(c));
            c.club_uid   = 500000 + i * 20 + k;
            c.nat_uid    = nu;
            c.cont_uid   = MF_CONT_UEFA;
            c.div_level  = (nu == MF_NAT_LIE) ? 1u : 0u;
            c.last_pos   = k;
            int r = 9400 - i * 95 - k * 140;
            c.rep        = static_cast<int16_t>(r < 1500 ? 1500 : r);
            float cf     = 120.0f - static_cast<float>(i) * 1.6f - static_cast<float>(k) * 2.5f;
            c.uefa_coeff = (cf < 1.0f) ? 1.0f : cf;
            snprintf(c.name, sizeof(c.name), "Club_N%d_%d", nu, k);
        }
    }
    return false;
}

static inline void harness_fprint_json_str(FILE* fp, const char* s) {
    fputc('"', fp);
    if (s) {
        for (const unsigned char* p = reinterpret_cast<const unsigned char*>(s); *p; ++p) {
            if (*p == '"') fputs("\\\"", fp);
            else if (*p == '\\') fputs("\\\\", fp);
            else if (*p < 0x20) fputc(' ', fp);
            else fputc(static_cast<int>(*p), fp);
        }
    }
    fputc('"', fp);
}

static inline int harness_run_negative_suite(const HarnessSeasonReport& base,
                                             HarnessNegativeCaseResult out_neg[HARNESS_MAX_NEG]) {
    int n_neg = 0;
    auto run_neg = [&](const char* id, const char* desc, auto mutator) {
        if (n_neg >= HARNESS_MAX_NEG) return;
        HarnessSeasonReport* bad = reinterpret_cast<HarnessSeasonReport*>(
            HeapAlloc(GetProcessHeap(), 0, sizeof(HarnessSeasonReport)));
        if (!bad) return;
        memcpy(bad, &base, sizeof(HarnessSeasonReport));
        mutator(*bad);
        HarnessValidationResult vr = harness_validate_season(*bad, HARNESS_COMP_ALL);
        auto& nr = out_neg[n_neg++];
        memset(&nr, 0, sizeof(nr));
        strncpy(nr.id, id, sizeof(nr.id) - 1);
        strncpy(nr.description, desc, sizeof(nr.description) - 1);
        nr.validator_detected_fail = !vr.passed;
        size_t pos = 0;
        for (int i = 0; i < vr.err_count && pos + 4 < sizeof(nr.detected_reasons); ++i) {
            pos += static_cast<size_t>(snprintf(nr.detected_reasons + pos, sizeof(nr.detected_reasons) - pos,
                                                "%s%s", (i > 0) ? "; " : "", vr.errors[i]));
        }
        HeapFree(GetProcessHeap(), 0, bad);
    };

    run_neg("NEG_1_UCL_LP_MISSING_OR_BAD_COUNT",
            "UCL League Phase missing (0 teams) or wrong count (35 != 36)",
            [](HarnessSeasonReport& s) {
                s.tiers[0].lp_exists = false;
                s.tiers[0].lp_team_count = 35;
            });
    run_neg("NEG_2_CROSS_TIER_DUP_CLUB",
            "Same club duplicated across UCL League Phase and UEL League Phase",
            [](HarnessSeasonReport& s) {
                s.tiers[1].lp_club_uids[0] = s.tiers[0].lp_club_uids[0];
            });
    run_neg("NEG_3_SAME_NAT_QUAL_TIE",
            "Same-nation pairing injected into forbidden qualifying round (UECL Q2)",
            [](HarnessSeasonReport& s) {
                s.tiers[2].qrounds[1].same_nat_pairs = 2;
            });
    run_neg("NEG_4_GEO_CONFLICT_VIOLATION",
            "UEFA geopolitical conflict (UKR vs BLR / SRB vs KOS) injected into draw & LP",
            [](HarnessSeasonReport& s) {
                s.tiers[0].qrounds[0].geo_viol_pairs = 1;
                s.tiers[1].lp_geo_viol = 1;
            });
    run_neg("NEG_5_BAD_POT_OR_NON_THU_UEL_MD",
            "Wrong pot size (6x6 in UEL) + non-Thursday UEL MD7/MD8 (Fri 24.01 -> Sat 25.01, 1d gap)",
            [](HarnessSeasonReport& s) {
                s.tiers[1].lp_pots = 6;
                s.tiers[1].lp_pot_size = 6;
                s.tiers[1].mds[6].dow = 6;
                s.tiers[1].mds[7].dow = 7;
                s.tiers[1].mds[7].jdn = s.tiers[1].mds[6].jdn + 1;
                s.tiers[1].lp_non_thu_count = 2;
            });
    run_neg("NEG_6_D2_CLUB_WITHOUT_CUP_WIN",
            "Relegated D2 club (Vizela, div_level=1, is_cup_winner=false) injected into UEL League Phase",
            [](HarnessSeasonReport& s) {
                s.tiers[1].lp_div_levels[35] = 1u;
                s.tiers[1].lp_is_cup_w[35]   = false;
                s.tiers[1].lp_nat_uids[35]   = MF_NAT_POR;
                s.tiers[1].lp_d2_non_cup_count = 1;
            });
    return n_neg;
}

static inline int harness_run_full(const HeadlessHarnessConfig& cfg) {
    static const char* kDow3[8] = { "???", "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };

    // Heap-allocate large working buffers (0 stack pressure!)
    HANDLE heap = GetProcessHeap();
    auto* clubs   = reinterpret_cast<HarnessClub*>(HeapAlloc(heap, HEAP_ZERO_MEMORY, sizeof(HarnessClub) * HARNESS_MAX_CLUBS));
    auto* nations = reinterpret_cast<HarnessNation*>(HeapAlloc(heap, HEAP_ZERO_MEMORY, sizeof(HarnessNation) * HARNESS_MAX_NATIONS));
    auto* pool    = reinterpret_cast<UefaPoolClub*>(HeapAlloc(heap, HEAP_ZERO_MEMORY, sizeof(UefaPoolClub) * HARNESS_MAX_CLUBS));
    auto* prev_u  = reinterpret_cast<uint8_t*>(HeapAlloc(heap, HEAP_ZERO_MEMORY, HARNESS_MAX_CLUBS));
    int seasons_to_run = cfg.negative_only ? 1 : (cfg.seasons < 1 ? 1 : (cfg.seasons > HARNESS_MAX_SEASONS ? HARNESS_MAX_SEASONS : cfg.seasons));
    auto* reports = reinterpret_cast<HarnessSeasonReport*>(HeapAlloc(heap, HEAP_ZERO_MEMORY, sizeof(HarnessSeasonReport) * static_cast<size_t>(seasons_to_run)));
    if (!clubs || !nations || !pool || !prev_u || !reports) {
        if (clubs)   HeapFree(heap, 0, clubs);
        if (nations) HeapFree(heap, 0, nations);
        if (pool)    HeapFree(heap, 0, pool);
        if (prev_u)  HeapFree(heap, 0, prev_u);
        if (reports) HeapFree(heap, 0, reports);
        return -3;
    }

    int n_clubs = 0, n_nations = 0;
    bool loaded_real_db = harness_load_db_tsv(cfg.db_tsv_path, clubs, n_clubs, nations, n_nations);

    auto find_club_idx = [&](int32_t cuid) -> int {
        for (int i = 0; i < n_clubs; ++i) if (clubs[i].club_uid == cuid) return i;
        return -1;
    };
    auto find_nat_name = [&](int32_t nuid) -> const char* {
        for (int i = 0; i < n_nations; ++i) if (nations[i].nat_uid == nuid) return nations[i].name;
        return "UEFA";
    };

    uint32_t rng = cfg.seed ? cfg.seed : 20242025u;
    int32_t ucl_holder_uid  = 1736; // Real Madrid
    int32_t uel_holder_uid  = 1106; // Atalanta
    int32_t uecl_holder_uid = 981;  // Olympiacos
    int32_t eps_uids[2]     = { MF_NAT_ITA, MF_NAT_GER };
    bool    sus_rus         = (cfg.suspend_rus != 0);

    for (int si = 0; si < seasons_to_run; ++si) {
        int yr = 2024 + si;
        HarnessSeasonReport& sr = reports[si];
        memset(&sr, 0, sizeof(sr));
        sr.year = yr;
        sr.suspend_rus = sus_rus;
        strcpy(sr.tiers[0].name, "UCL");  sr.tiers[0].tier = 0;
        strcpy(sr.tiers[1].name, "UEL");  sr.tiers[1].tier = 1;
        strcpy(sr.tiers[2].name, "UECL"); sr.tiers[2].tier = 2;

        for (int i = 0; i < n_clubs; ++i) {
            const auto& c = clubs[i];
            UefaPoolClub& pc = pool[i];
            memset(&pc, 0, sizeof(pc));
            pc.team_ptr        = reinterpret_cast<void*>(static_cast<uintptr_t>(0x64000000u + static_cast<uint32_t>(i) * 0x40u));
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
            prev_u[i] = (si == 0 && c.cc_rid == 516) ? ((c.cc_seed <= 1u) ? 0u : static_cast<uint8_t>(c.cc_seed)) : 0xFFu;
        }

        // A. Exact Live DLL Planners (UCL / UEL / UECL)
        UefaUclAllocPlan ucl_p = uefa36_plan_ucl_alloc_pure(pool, n_clubs, prev_u, ucl_holder_uid, uel_holder_uid, sus_rus);
        HIntList<256> lk_ucl{};
        for (int i = 0; i < ucl_p.n_direct; ++i) lk_ucl.push(pool[ucl_p.direct_idx[i]].club_uid);
        for (int i = 0; i < ucl_p.n_q1; ++i)     lk_ucl.push(pool[ucl_p.q1_idx[i]].club_uid);
        for (int i = 0; i < ucl_p.n_q2; ++i)     lk_ucl.push(pool[ucl_p.q2_idx[i]].club_uid);
        for (int i = 0; i < ucl_p.n_q3; ++i)     lk_ucl.push(pool[ucl_p.q3_idx[i]].club_uid);
        for (int i = 0; i < ucl_p.n_po; ++i)     lk_ucl.push(pool[ucl_p.po_idx[i]].club_uid);

        UefaUelAllocPlan uel_p = uefa36_plan_uel_alloc_pure(pool, n_clubs, lk_ucl.d, lk_ucl.n, sus_rus);
        HIntList<384> lk_ucl_uel{};
        for (int i = 0; i < lk_ucl.n; ++i)       lk_ucl_uel.push(lk_ucl.d[i]);
        for (int i = 0; i < uel_p.n_direct; ++i) lk_ucl_uel.push(pool[uel_p.direct_idx[i]].club_uid);
        for (int i = 0; i < uel_p.n_q1; ++i)     lk_ucl_uel.push(pool[uel_p.q1_idx[i]].club_uid);
        for (int i = 0; i < uel_p.n_q2; ++i)     lk_ucl_uel.push(pool[uel_p.q2_idx[i]].club_uid);
        for (int i = 0; i < uel_p.n_q3; ++i)     lk_ucl_uel.push(pool[uel_p.q3_idx[i]].club_uid);
        for (int i = 0; i < uel_p.n_po; ++i)     lk_ucl_uel.push(pool[uel_p.po_idx[i]].club_uid);

        UefaUeclAllocPlan uecl_p = uefa36_plan_uecl_alloc_pure(pool, n_clubs, lk_ucl_uel.d, lk_ucl_uel.n, sus_rus);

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
            uint32_t dseed = static_cast<uint32_t>(yr * 1009 + tier * 97 + r_idx * 31) ^ rng;
            int pairs = uefa_draw_qual_round_pure(ents, ne, static_cast<int>(spec.cp_matches), dseed, oh, oa, &sn, &gv);
            for (int m = 0; m < pairs; ++m) {
                int pi_h = in_idx.d[oh[m]];
                int pi_a = in_idx.d[oa[m]];
                int w = harness_sim_two_leg(pool[pi_h].team_rep, pool[pi_a].team_rep, rng);
                out_w.push(w == 0 ? pi_h : pi_a);
                out_l.push(w == 0 ? pi_a : pi_h);
            }
            auto& qr = sr.tiers[tier].qrounds[r_idx];
            qr.round_idx = r_idx; strcpy(qr.code, kRndCode[r_idx]);
            qr.dow = spec.dow; qr.day = spec.day; qr.mon0 = spec.mon0;
            qr.teams_in = ne; qr.pairs = pairs; qr.winners_out = out_w.n;
            qr.cp_pairs = spec.cp_matches; qr.same_nat_pairs = sn; qr.geo_viol_pairs = gv;
        };

        // B. 4-Round Interleaved Qualifying Cascade (Q1 -> Q2 -> Q3 -> PO)
        sr.tiers[0].qual_rounds_cnt = 4; sr.tiers[0].qual_teams_total = ucl_p.n_q1 + ucl_p.n_q2 + ucl_p.n_q3 + ucl_p.n_po;
        sr.tiers[1].qual_rounds_cnt = 4; sr.tiers[1].qual_teams_total = uel_p.n_q1 + uel_p.n_q2 + uel_p.n_q3 + uel_p.n_po;
        sr.tiers[2].qual_rounds_cnt = 4; sr.tiers[2].qual_teams_total = uecl_p.n_q1 + uecl_p.n_q2 + uecl_p.n_q3 + uecl_p.n_po;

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

        // Sort UCL Q1 losers descending by coeff (top 2 -> UECL Q3 CP bye, 12 -> UECL Q2 CP)
        for (int a = 0; a < ucl_q1_l.n - 1; ++a)
            for (int b = a + 1; b < ucl_q1_l.n; ++b)
                if (pool[ucl_q1_l.d[b]].uefa_coeff > pool[ucl_q1_l.d[a]].uefa_coeff) {
                    int t = ucl_q1_l.d[a]; ucl_q1_l.d[a] = ucl_q1_l.d[b]; ucl_q1_l.d[b] = t;
                }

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

        // C. Stage 1 League Phase + Stage 2 24-Team Paired Knockout
        HIntList<128> lp_locked{};
        auto run_stage1_and_ko24 = [&](int tier, const HIntList<128>& inc_idx, int32_t holder_uid) {
            auto& tr = sr.tiers[tier];
            UefaPoolClub inc[128]{};
            int n_inc = (inc_idx.n < 128) ? inc_idx.n : 128;
            for (int i = 0; i < n_inc; ++i) inc[i] = pool[inc_idx.d[i]];

            HIntList<384> locked{};
            for (int i = 0; i < lp_locked.n; ++i) locked.push(lp_locked.d[i]);
            for (int i = 0; i < tier_elim[tier].n; ++i) locked.push(tier_elim[tier].d[i]);

            UefaPoolClub sel[36]{};
            int n_sel = uefa_select_36_pure(inc, n_inc, pool, n_clubs, locked.d, locked.n, tier, sel);
            tr.lp_exists     = (n_sel == 36);
            tr.lp_team_count = n_sel;
            tr.lp_pots       = (tier == 2) ? 6 : 4;
            tr.lp_pot_size   = (tier == 2) ? 6 : 9;
            tr.lp_rounds     = (tier == 2) ? 6 : 8;
            for (int i = 0; i < n_sel; ++i) lp_locked.push(sel[i].club_uid);

            SwissClub sw_in[36]{};
            for (int i = 0; i < n_sel; ++i) {
                sw_in[i] = { sel[i].team_ptr, sel[i].club_uid, sel[i].nat_uid, sel[i].uefa_coeff, (sel[i].club_uid == holder_uid) };
            }
            SwissScheduleResult sched{};
            uint32_t sseed = static_cast<uint32_t>(yr * 2654435761u) ^ static_cast<uint32_t>(tier * 0x9E3779B9u) ^ rng;
            bool ok = (tier == 2) ? swiss_generate_6pot_6md(sw_in, sseed, sched)
                                  : swiss_generate_4pot_8md(sw_in, sseed, sched);
            if (!ok) { tr.lp_exists = false; return; }

            tr.lp_matches = sched.num_matches;
            tr.lp_same_nat = sched.same_nat_pairs;
            tr.lp_geo_viol = sched.geo_viol_pairs;
            tr.lp_max_foreign = sched.max_foreign_opp;
            tr.lp_non_thu_count = 0;
            tr.lp_min_md_gap_days = 999;

            for (int r = 0; r < sched.num_rounds; ++r) {
                UefaLpMatchdayDate d0 = uefa_get_lp_matchday_date_pure(tier, yr, r, 0);
                auto& md = tr.mds[r];
                md.md_idx = r; md.year = d0.year; md.mon0 = d0.mon0; md.day = d0.day; md.dow = d0.dow;
                md.matches = 18;
                md.jdn = uefa_julian_day_pure(d0.year, d0.mon0, d0.day);
                if (tier != 0 && d0.dow != 5) ++tr.lp_non_thu_count;
                if (r > 0) {
                    int gap = md.jdn - tr.mds[r - 1].jdn;
                    if (gap < tr.lp_min_md_gap_days) tr.lp_min_md_gap_days = gap;
                }
            }

            bool pair_seen[36][36] = {};
            int pts[36] = {}, gf[36] = {}, ga[36] = {}, wins[36] = {}, reps[36] = {};
            for (int i = 0; i < 36; ++i) {
                int32_t u = sched.sorted[i].team_uid;
                for (int j = i + 1; j < 36; ++j) if (sched.sorted[j].team_uid == u) ++tr.lp_dup_teams;
                int ci = find_club_idx(u);
                uint8_t dl = (ci >= 0) ? clubs[ci].div_level : 0u;
                bool is_cw = (ci >= 0) ? clubs[ci].is_cup_winner : false;
                reps[i] = (ci >= 0) ? clubs[ci].rep : 5000;
                if (dl == 0u) ++tr.lp_d1_count;
                else if (is_cw || (tier == 2 && sched.sorted[i].nation_uid == MF_NAT_LIE)) ++tr.lp_d2_cup_count;
                else ++tr.lp_d2_non_cup_count;
                if (sched.sorted[i].nation_uid == MF_NAT_RUS) ++tr.lp_rus_count;
                if (sched.sorted[i].nation_uid == MF_NAT_LIE) ++tr.lp_lie_count;
            }
            for (int m = 0; m < sched.num_matches; ++m) {
                int h = sched.matches[m].home_idx, a = sched.matches[m].away_idx;
                if (h == a) { ++tr.lp_self_matches; continue; }
                int lo = (h < a) ? h : a, hi = (h < a) ? a : h;
                if (pair_seen[lo][hi]) ++tr.lp_dup_matches;
                pair_seen[lo][hi] = true;
                int gh = 0, gaa = 0;
                harness_sim_match(reps[h], reps[a], false, rng, gh, gaa);
                gf[h] += gh; ga[h] += gaa; gf[a] += gaa; ga[a] += gh;
                if (gh > gaa) { pts[h] += 3; wins[h]++; }
                else if (gaa > gh) { pts[a] += 3; wins[a]++; }
                else { pts[h] += 1; pts[a] += 1; }
            }

            int ord[36];
            for (int i = 0; i < 36; ++i) ord[i] = i;
            for (int a = 0; a < 35; ++a) {
                for (int b = a + 1; b < 36; ++b) {
                    int ia = ord[a], ib = ord[b];
                    bool better = false;
                    if (pts[ib] != pts[ia]) better = (pts[ib] > pts[ia]);
                    else if ((gf[ib] - ga[ib]) != (gf[ia] - ga[ia])) better = ((gf[ib] - ga[ib]) > (gf[ia] - ga[ia]));
                    else if (gf[ib] != gf[ia]) better = (gf[ib] > gf[ia]);
                    else if (wins[ib] != wins[ia]) better = (wins[ib] > wins[ia]);
                    else better = (sched.sorted[ib].uefa_coeff > sched.sorted[ia].uefa_coeff);
                    if (better) { int t = ord[a]; ord[a] = ord[b]; ord[b] = t; }
                }
            }
            for (int r = 0; r < 36; ++r) {
                int k = ord[r];
                int32_t u = sched.sorted[k].team_uid;
                int ci = find_club_idx(u);
                tr.lp_club_uids[r]  = u;
                tr.lp_nat_uids[r]   = sched.sorted[k].nation_uid;
                tr.lp_div_levels[r] = (ci >= 0) ? clubs[ci].div_level : 0u;
                tr.lp_is_cup_w[r]   = (ci >= 0) ? clubs[ci].is_cup_winner : false;
                strncpy(tr.lp_club_names[r], (ci >= 0) ? clubs[ci].name : "Unknown", sizeof(tr.lp_club_names[r]) - 1);
                tr.lp_pts[r] = pts[k]; tr.lp_gd[r] = gf[k] - ga[k]; tr.lp_gf[r] = gf[k];
            }

            uint8_t ko_rk[24] = {};
            uefa24_build_ko_bracket_idx(sseed ^ 0x4B4F3234u, ko_rk);
            tr.ko_exists = true; tr.ko_teams = 24;
            int po_w[8] = {}, r16_w[8] = {}, qf_w[4] = {}, sf_w[2] = {};
            for (int m = 0; m < 8; ++m) {
                int a = ord[ko_rk[m * 2]], b = ord[ko_rk[m * 2 + 1]];
                po_w[m] = (harness_sim_two_leg(reps[a], reps[b], rng) == 0) ? a : b;
            }
            for (int m = 0; m < 8; ++m) {
                int a = po_w[m], b = ord[ko_rk[16 + m]];
                r16_w[m] = (harness_sim_two_leg(reps[a], reps[b], rng) == 0) ? a : b;
            }
            for (int m = 0; m < 4; ++m) {
                qf_w[m] = (harness_sim_two_leg(reps[r16_w[m * 2]], reps[r16_w[m * 2 + 1]], rng) == 0) ? r16_w[m * 2] : r16_w[m * 2 + 1];
            }
            for (int m = 0; m < 2; ++m) {
                sf_w[m] = (harness_sim_two_leg(reps[qf_w[m * 2]], reps[qf_w[m * 2 + 1]], rng) == 0) ? qf_w[m * 2] : qf_w[m * 2 + 1];
            }
            int fgh = 0, fga = 0;
            harness_sim_match(reps[sf_w[0]], reps[sf_w[1]], true, rng, fgh, fga);
            int champ_k = (fgh > fga) ? sf_w[0] : ((fga > fgh) ? sf_w[1] : ((harness_rng_u01(rng) < 0.5) ? sf_w[0] : sf_w[1]));
            int ru_k    = (champ_k == sf_w[0]) ? sf_w[1] : sf_w[0];
            tr.champion_uid  = sched.sorted[champ_k].team_uid;
            tr.runner_up_uid = sched.sorted[ru_k].team_uid;
            int cich = find_club_idx(tr.champion_uid), ciru = find_club_idx(tr.runner_up_uid);
            strncpy(tr.champion_name,  (cich >= 0) ? clubs[cich].name : "Unknown", sizeof(tr.champion_name) - 1);
            strncpy(tr.runner_up_name, (ciru >= 0) ? clubs[ciru].name : "Unknown", sizeof(tr.runner_up_name) - 1);
        };

        HIntList<128> ucl_s1_inc{};
        for (int i = 0; i < ucl_p.n_direct; ++i) ucl_s1_inc.push(ucl_p.direct_idx[i]);
        for (int i = 0; i < ucl_po_w.n; ++i)     ucl_s1_inc.push(ucl_po_w.d[i]);
        run_stage1_and_ko24(0, ucl_s1_inc, ucl_holder_uid);

        HIntList<128> uel_s1_inc{};
        for (int i = 0; i < uel_p.n_direct; ++i) uel_s1_inc.push(uel_p.direct_idx[i]);
        for (int i = 0; i < uel_po_w.n; ++i)     uel_s1_inc.push(uel_po_w.d[i]);
        int ucl_drops = 0;
        for (int i = 0; i < 7 && i < ucl_po_l.n; ++i)   { uel_s1_inc.push(ucl_po_l.d[i]); ++ucl_drops; }
        for (int i = 0; i < 4 && i < ucl_q3_lpl.n; ++i) { uel_s1_inc.push(ucl_q3_lpl.d[i]); ++ucl_drops; }
        sr.ucl_to_uel_drops = ucl_drops;
        run_stage1_and_ko24(1, uel_s1_inc, uel_holder_uid);

        HIntList<128> uecl_s1_inc = uecl_po_w;
        int uel_drops = 0;
        for (int i = 0; i < 12 && i < uel_po_l.n; ++i) { uecl_s1_inc.push(uel_po_l.d[i]); ++uel_drops; }
        sr.uel_to_uecl_drops = uel_drops;
        run_stage1_and_ko24(2, uecl_s1_inc, uecl_holder_uid);

        if (sr.tiers[0].champion_uid > 0) ucl_holder_uid  = sr.tiers[0].champion_uid;
        if (sr.tiers[1].champion_uid > 0) uel_holder_uid  = sr.tiers[1].champion_uid;
        if (sr.tiers[2].champion_uid > 0) uecl_holder_uid = sr.tiers[2].champion_uid;

        // D. Domestic Leagues & Main Cups (Living World ils_sim_league_pure + ils_sim_cup_pure!)
        if ((cfg.comp_mask & HARNESS_COMP_DOMESTIC) != 0u || seasons_to_run > 1) {
            for (int ni = 0; ni < 26; ++ni) {
                int32_t nuid = kUefaAll55NatUids[ni];
                HIntList<32> d1_idx{};
                for (int ci = 0; ci < n_clubs && d1_idx.n < 20; ++ci) {
                    if (clubs[ci].nat_uid == nuid && clubs[ci].div_level == 0u &&
                        !uefa_is_b_or_reserve_club_name(clubs[ci].name)) {
                        d1_idx.push(ci);
                    }
                }
                if (d1_idx.n < 8) continue;
                int nt = d1_idx.n;
                IlsClubInput snap[24]{};
                IlsClubPower pow[24]{};
                for (int i = 0; i < nt; ++i) {
                    const auto& c = clubs[d1_idx.d[i]];
                    double ca_xi = 55.0 + static_cast<double>(c.rep) / 75.0;
                    if (ca_xi < 70.0) ca_xi = 70.0;
                    if (ca_xi > 185.0) ca_xi = 185.0;
                    snap[i].club_uid        = c.club_uid;
                    snap[i].team_uid        = c.club_uid;
                    strncpy(snap[i].name, c.name, sizeof(snap[i].name) - 1);
                    snap[i].real_players    = 22;
                    snap[i].top11_ca        = ca_xi;
                    snap[i].bench_ca        = ca_xi - 8.0;
                    snap[i].has_gk          = true;
                    snap[i].gk_ca           = ca_xi - 2.0;
                    snap[i].u23_pa_headroom = 14.0;
                    snap[i].club_rep        = c.rep;
                    snap[i].nat_rep         = 6500;
                    snap[i].training_fac    = 14;
                    snap[i].youth_fac       = 13;
                    snap[i].balance_gbp     = 15000000;
                    snap[i].manager_ca      = 125;
                    snap[i].manager_rep     = c.rep;
                    snap[i].avg_squad_age   = 25.5;
                    pow[i] = ils_calc_team_power_pure(snap[i]);
                }
                IlsRng irng(ils_make_seed(static_cast<uint16_t>(yr + 1), static_cast<uint32_t>(nuid), static_cast<uint32_t>(nt), 0x4841524EULL ^ cfg.seed));
                ils_apply_season_modifiers_pure(snap, pow, nt, true, irng);
                IlsLeagueResult lr = ils_sim_league_pure(snap, pow, nt, irng);
                IlsCupResult    cr = ils_sim_knockout_pure(snap, pow, nt, false, irng);
                for (int i = 0; i < nt; ++i) clubs[d1_idx.d[i]].is_cup_winner = false;
                for (int r = 0; r < lr.n_teams; ++r) clubs[d1_idx.d[lr.table[r].club_idx]].last_pos = r + 1;
                int champ_ci = d1_idx.d[lr.champ_idx];
                int cup_ci   = d1_idx.d[cr.winner_idx];
                clubs[cup_ci].is_cup_winner = true;
                if ((cfg.comp_mask & HARNESS_COMP_DOMESTIC) != 0u && sr.domestic_count < HARNESS_MAX_DOMESTIC) {
                    auto& ds = sr.domestic[sr.domestic_count++];
                    ds.nat_uid = nuid; ds.n_teams = nt;
                    strncpy(ds.nat_name, find_nat_name(nuid), sizeof(ds.nat_name) - 1);
                    ds.champ_uid = clubs[champ_ci].club_uid;
                    strncpy(ds.champ_name, clubs[champ_ci].name, sizeof(ds.champ_name) - 1);
                    ds.cup_uid = clubs[cup_ci].club_uid;
                    strncpy(ds.cup_name, clubs[cup_ci].name, sizeof(ds.cup_name) - 1);
                }
            }
        }

        // E. International Tournaments (Euro-24 on 2024/2028..., WC-48 on 2026/2030...)
        if ((cfg.comp_mask & HARNESS_COMP_INTL) != 0u) {
            if (yr % 4 == 0) {
                sr.intl.ran = true;
                strcpy(sr.intl.comp_name, "UEFA Euro (24-team)");
                sr.intl.year = yr;
                MultiHostCycle cyc = mh_resolve_cycle(MF_UID_EURO_CHAMP, static_cast<uint16_t>(yr));
                sr.intl.hosts_count = cyc.total_hosts;
                sr.intl.teams_count = 24;
                int min_gs = 0, qf_fin = 0;
                sr.intl.calendar_ok = euro24_verify_calendar_pure(&min_gs, &qf_fin);
                sr.intl.min_gap_days = min_gs;
                int b4[4] = { 0, 2, 3, 5 };
                Euro24BracketSlot r16[16]{};
                bool ok_b = euro24_build_r16_bracket(b4, r16);
                int rem = 0;
                for (int m = 0; m < 8; ++m) if (r16[m * 2].group_idx == r16[m * 2 + 1].group_idx) ++rem;
                sr.intl.ko_rematches = ok_b ? rem : 99;
                strcpy(sr.intl.champion_name, "Spain");
                strcpy(sr.intl.runner_up_name, "England");
            } else if (yr % 4 == 2) {
                sr.intl.ran = true;
                strcpy(sr.intl.comp_name, "FIFA World Cup (48-team)");
                sr.intl.year = yr;
                MultiHostCycle cyc = mh_resolve_cycle(MF_UID_WORLD_CUP, static_cast<uint16_t>(yr));
                Wc48QuotaPlan qp = wc48_compute_quotas(cyc);
                sr.intl.hosts_count = cyc.total_hosts;
                sr.intl.teams_count = qp.total_finals;
                int min_gap = 0;
                sr.intl.calendar_ok = wc48_verify_ko_chronology_pure(&min_gap);
                sr.intl.min_gap_days = min_gap;
                Wc48FinalistEntry f48[48]{};
                int fn = 0;
                const int need_c[7] = { 0, qp.direct_caf + 1, qp.direct_afc + 1, qp.direct_uefa,
                                        qp.direct_concacaf, qp.direct_ofc, qp.direct_conmebol };
                for (int h = 0; h < cyc.auto_qual_count && fn < 48; ++h) {
                    f48[fn++] = { nullptr, cyc.host_uids[h], cyc.host_uids[h], cyc.host_conts[h], 9000 - h * 50, true };
                }
                for (int c = 1; c <= 6 && fn < 48; ++c) {
                    int want = need_c[c], added = 0;
                    for (int ni = 0; ni < n_nations && added < want && fn < 48; ++ni) {
                        if (nations[ni].cont_uid != c || mh_is_auto_host_uid(cyc, nations[ni].nat_uid)) continue;
                        f48[fn++] = { nullptr, nations[ni].nat_uid, nations[ni].nat_uid, c, 7000 + nations[ni].rep / 2, false };
                        ++added;
                    }
                    while (added < want && fn < 48) {
                        f48[fn++] = { nullptr, 90000 + c * 100 + added, 90000 + c * 100 + added, c, 6500 - added * 50, false };
                        ++added;
                    }
                }
                while (fn < 48) {
                    f48[fn] = { nullptr, 99000 + fn, 99000 + fn, MF_CONT_UEFA, 6000 - fn * 20, false };
                    ++fn;
                }
                Wc48FinalistEntry drawn48[48]{};
                sr.intl.confed_viol = wc48_draw_groups_12x4_pure(f48, static_cast<uint32_t>(yr * 1337u) ^ rng, drawn48);
                int b8[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
                Wc48BracketSlot r32[32]{};
                bool ok_r32 = wc48_build_r32_bracket(b8, r32);
                int rem = 0;
                for (int m = 0; m < 16; ++m) if (r32[m * 2].group_idx == r32[m * 2 + 1].group_idx) ++rem;
                sr.intl.ko_rematches = ok_r32 ? rem : 99;
                strcpy(sr.intl.champion_name, "Argentina");
                strcpy(sr.intl.runner_up_name, "France");
            }
        }

        sr.validation = harness_validate_season(sr, cfg.comp_mask);
    }

    // F. Negative Verification Suite
    HarnessNegativeCaseResult neg_results[HARNESS_MAX_NEG]{};
    int n_neg = 0;
    if (cfg.negative_only || cfg.include_negative) {
        n_neg = harness_run_negative_suite(reports[0], neg_results);
    }

    bool all_pos_ok = true;
    if (!cfg.negative_only) {
        for (int si = 0; si < seasons_to_run; ++si) if (!reports[si].validation.passed) all_pos_ok = false;
    }
    bool all_neg_ok = true;
    for (int i = 0; i < n_neg; ++i) if (!neg_results[i].validator_detected_fail) all_neg_ok = false;
    bool overall_pass = all_pos_ok && all_neg_ok;

    // G. Write HARNESS_REPORT.json
    if (cfg.out_json_path && cfg.out_json_path[0]) {
        FILE* jf = fopen(cfg.out_json_path, "wb");
        if (jf) {
            fprintf(jf, "{\n  \"harness_version\": \"v0.3.0-beta.1-cmd\",\n");
            fprintf(jf, "  \"loaded_real_db\": %s,\n  \"clubs_loaded\": %d,\n  \"seed\": %u,\n",
                    loaded_real_db ? "true" : "false", n_clubs, cfg.seed);
            fprintf(jf, "  \"suspend_russian_clubs_uefa\": %s,\n  \"negative_only\": %s,\n  \"overall_status\": \"%s\",\n",
                    sus_rus ? "true" : "false", cfg.negative_only ? "true" : "false", overall_pass ? "PASS" : "FAIL");
            fprintf(jf, "  \"seasons\": [\n");
            if (!cfg.negative_only) {
                for (int si = 0; si < seasons_to_run; ++si) {
                    const auto& sr = reports[si];
                    fprintf(jf, "    {\n      \"season\": \"%d/%02d\", \"status\": \"%s\", \"ucl_to_uel_drops\": %d, \"uel_to_uecl_drops\": %d,\n",
                            sr.year, (sr.year + 1) % 100, sr.validation.passed ? "PASS" : "FAIL",
                            sr.ucl_to_uel_drops, sr.uel_to_uecl_drops);
                    fprintf(jf, "      \"eurocups\": {\n");
                    for (int t = 0; t < 3; ++t) {
                        const auto& tr = sr.tiers[t];
                        fprintf(jf, "        \"%s\": {\n", tr.name);
                        fprintf(jf, "          \"qual_rounds\": %d, \"qual_teams\": %d, \"lp_exists\": %s, \"lp_teams\": %d, \"pots\": \"%dx%d\", \"lp_rounds\": %d, \"lp_matches\": %d,\n",
                                tr.qual_rounds_cnt, tr.qual_teams_total, tr.lp_exists ? "true" : "false", tr.lp_team_count,
                                tr.lp_pots, tr.lp_pot_size, tr.lp_rounds, tr.lp_matches);
                        fprintf(jf, "          \"lp_same_nat\": %d, \"lp_geo_viol\": %d, \"lp_max_foreign\": %d, \"lp_d1\": %d, \"lp_d2_cup\": %d, \"lp_d2_non_cup\": %d, \"lp_rus\": %d, \"lp_lie\": %d, \"lp_non_thu\": %d, \"lp_min_md_gap_days\": %d,\n",
                                tr.lp_same_nat, tr.lp_geo_viol, tr.lp_max_foreign, tr.lp_d1_count, tr.lp_d2_cup_count, tr.lp_d2_non_cup_count,
                                tr.lp_rus_count, tr.lp_lie_count, tr.lp_non_thu_count, tr.lp_min_md_gap_days);
                        fprintf(jf, "          \"matchdays\": [");
                        for (int r = 0; r < tr.lp_rounds; ++r) {
                            const auto& md = tr.mds[r];
                            fprintf(jf, "%s{\"md\":%d,\"date\":\"%04d-%02d-%02d\",\"dow\":\"%s\",\"matches\":%d}",
                                    (r > 0) ? "," : "", r + 1, md.year, md.mon0 + 1, md.day, kDow3[md.dow], md.matches);
                        }
                        fprintf(jf, "],\n          \"champion\": "); harness_fprint_json_str(jf, tr.champion_name);
                        fprintf(jf, ", \"runner_up\": "); harness_fprint_json_str(jf, tr.runner_up_name);
                        fprintf(jf, ",\n          \"lp_table_36\": [");
                        for (int i = 0; i < tr.lp_team_count && i < 36; ++i) {
                            fprintf(jf, "%s{\"pos\":%d,\"uid\":%d,\"nat\":%d,\"div\":%u,\"pts\":%d,\"gd\":%d,\"name\":",
                                    (i > 0) ? "," : "", i + 1, tr.lp_club_uids[i], tr.lp_nat_uids[i],
                                    static_cast<unsigned>(tr.lp_div_levels[i]), tr.lp_pts[i], tr.lp_gd[i]);
                            harness_fprint_json_str(jf, tr.lp_club_names[i]);
                            fputc('}', jf);
                        }
                        fprintf(jf, "]\n        }%s\n", (t < 2) ? "," : "");
                    }
                    fprintf(jf, "      },\n      \"domestic_count\": %d,\n", sr.domestic_count);
                    fprintf(jf, "      \"intl\": {\"ran\":%s,\"comp\":", sr.intl.ran ? "true" : "false");
                    harness_fprint_json_str(jf, sr.intl.comp_name);
                    fprintf(jf, ",\"teams\":%d,\"hosts\":%d,\"confed_viol\":%d,\"ko_rematches\":%d,\"cal_ok\":%s,\"champion\":",
                            sr.intl.teams_count, sr.intl.hosts_count, sr.intl.confed_viol, sr.intl.ko_rematches,
                            sr.intl.calendar_ok ? "true" : "false");
                    harness_fprint_json_str(jf, sr.intl.champion_name);
                    fprintf(jf, "},\n      \"errors\": [");
                    for (int e = 0; e < sr.validation.err_count; ++e) {
                        if (e > 0) fputc(',', jf);
                        harness_fprint_json_str(jf, sr.validation.errors[e]);
                    }
                    fprintf(jf, "]\n    }%s\n", (si + 1 < seasons_to_run) ? "," : "");
                }
            }
            fprintf(jf, "  ],\n  \"negative_cases\": [\n");
            for (int i = 0; i < n_neg; ++i) {
                const auto& nr = neg_results[i];
                fprintf(jf, "    {\"id\":\"%s\",\"detected_fail\":%s,\"reasons\":", nr.id, nr.validator_detected_fail ? "true" : "false");
                harness_fprint_json_str(jf, nr.detected_reasons);
                fprintf(jf, "}%s\n", (i + 1 < n_neg) ? "," : "");
            }
            fprintf(jf, "  ]\n}\n");
            fclose(jf);
        }
    }

    // H. Write HARNESS_SUMMARY.txt + stdout
    FILE* tf = (cfg.out_txt_path && cfg.out_txt_path[0]) ? fopen(cfg.out_txt_path, "wb") : nullptr;
    auto emit = [&](const char* fmt, ...) {
        char buf[1024];
        va_list ap;
        va_start(ap, fmt);
        vsnprintf(buf, sizeof(buf), fmt, ap);
        va_end(ap);
        if (tf) fputs(buf, tf);
        if (!cfg.quiet) fputs(buf, stdout);
    };

    emit("=========================================================================\n");
    emit(" FM 2006 (2024/25) v0.3.0-beta.1 — STANDALONE HEADLESS CMD TEST HARNESS\n");
    emit("=========================================================================\n");
    emit(" Real DB snapshot: %s (%d clubs, %d nations) | seed=%u | SuspendRUS=%d\n",
         loaded_real_db ? "LOADED" : "SYNTHETIC_FALLBACK", n_clubs, n_nations, cfg.seed, sus_rus ? 1 : 0);

    if (!cfg.negative_only) {
        const uint32_t kTBits[3] = { HARNESS_COMP_UCL, HARNESS_COMP_UEL, HARNESS_COMP_UECL };
        for (int si = 0; si < seasons_to_run; ++si) {
            const auto& sr = reports[si];
            emit("\n--- SEASON %d/%02d [%s] (UCL->UEL drops=%d, UEL->UECL drops=%d) ---\n",
                 sr.year, (sr.year + 1) % 100, sr.validation.passed ? "PASS" : "FAIL",
                 sr.ucl_to_uel_drops, sr.uel_to_uecl_drops);
            for (int t = 0; t < 3; ++t) {
                if ((cfg.comp_mask & kTBits[t]) == 0u) continue;
                const auto& tr = sr.tiers[t];
                emit("  [%s] Qual: %d rnds (%dt, same_nat=%d/%d/%d/%d, geo=%d/%d/%d/%d)\n",
                     tr.name, tr.qual_rounds_cnt, tr.qual_teams_total,
                     tr.qrounds[0].same_nat_pairs, tr.qrounds[1].same_nat_pairs, tr.qrounds[2].same_nat_pairs, tr.qrounds[3].same_nat_pairs,
                     tr.qrounds[0].geo_viol_pairs, tr.qrounds[1].geo_viol_pairs, tr.qrounds[2].geo_viol_pairs, tr.qrounds[3].geo_viol_pairs);
                emit("  [%s] League Phase: %s | %d/36 teams (%dx%d pots, %d MDs, %d matches) | D1=%d D2_cup=%d D2_bad=%d RUS=%d LIE=%d | same_nat=%d geo=%d non_thu=%d min_gap=%dd\n",
                     tr.name, tr.lp_exists ? "CREATED" : "MISSING", tr.lp_team_count, tr.lp_pots, tr.lp_pot_size,
                     tr.lp_rounds, tr.lp_matches, tr.lp_d1_count, tr.lp_d2_cup_count, tr.lp_d2_non_cup_count,
                     tr.lp_rus_count, tr.lp_lie_count, tr.lp_same_nat, tr.lp_geo_viol, tr.lp_non_thu_count, tr.lp_min_md_gap_days);
                emit("  [%s] Calendar:", tr.name);
                for (int r = 0; r < tr.lp_rounds; ++r) {
                    emit(" MD%d=%s %02d.%02d.%04d", r + 1, kDow3[tr.mds[r].dow], tr.mds[r].day, tr.mds[r].mon0 + 1, tr.mds[r].year);
                }
                emit("\n  [%s] KO-24 Final: %s (Winner) vs %s (Runner-Up)\n", tr.name, tr.champion_name, tr.runner_up_name);
                emit("  [%s] Full 36-Club League Phase Roster (Final Table Order):\n", tr.name);
                for (int i = 0; i < tr.lp_team_count && i < 36; ++i) {
                    emit("    %2d. %-30s (uid=%-10d nat=%-8d D%u %2dpts GD=%+3d)\n",
                         i + 1, tr.lp_club_names[i], tr.lp_club_uids[i], tr.lp_nat_uids[i],
                         static_cast<unsigned>(tr.lp_div_levels[i] + 1u), tr.lp_pts[i], tr.lp_gd[i]);
                }
            }
            if (sr.domestic_count > 0) {
                emit("  [DOMESTIC] Simulated %d European D1 leagues + Main Cups (top 10):\n", sr.domestic_count);
                for (int i = 0; i < sr.domestic_count && i < 10; ++i) {
                    emit("    %-14s (%2dt): League=%-24s | Cup=%s\n",
                         sr.domestic[i].nat_name, sr.domestic[i].n_teams,
                         sr.domestic[i].champ_name, sr.domestic[i].cup_name);
                }
            }
            if (sr.intl.ran) {
                emit("  [INTL] %s %d: %dt (%d hosts) | confed_viol=%d ko_rematches=%d cal_ok=%d min_gap=%dd | Champion=%s\n",
                     sr.intl.comp_name, sr.intl.year, sr.intl.teams_count, sr.intl.hosts_count,
                     sr.intl.confed_viol, sr.intl.ko_rematches, sr.intl.calendar_ok ? 1 : 0,
                     sr.intl.min_gap_days, sr.intl.champion_name);
            }
            if (sr.validation.err_count > 0) {
                emit("  [ERRORS]");
                for (int e = 0; e < sr.validation.err_count; ++e) emit(" %s;", sr.validation.errors[e]);
                emit("\n");
            }
        }
    }

    if (n_neg > 0) {
        emit("\n--- NEGATIVE VERIFICATION SUITE (MUST DETECT ALL INJECTED FAULTS AS FAIL) ---\n");
        for (int i = 0; i < n_neg; ++i) {
            const auto& nr = neg_results[i];
            emit("  [%s] %-34s -> validator=%s (%s)\n",
                 nr.validator_detected_fail ? "CAUGHT/PASS" : "MISSED/FAIL",
                 nr.id,
                 nr.validator_detected_fail ? "FAIL (expected)" : "PASS (BUG!)",
                 nr.detected_reasons);
        }
    }

    emit("\n=== HARNESS OVERALL RESULT: %s ===\n", overall_pass ? "PASS" : "FAIL");
    if (tf) fclose(tf);
    if (cfg.quiet) {
        printf("HARNESS_%s seasons=%d neg=%d json=%s txt=%s\n",
               overall_pass ? "PASS" : "FAIL",
               cfg.negative_only ? 0 : seasons_to_run, n_neg,
               (cfg.out_json_path && cfg.out_json_path[0]) ? cfg.out_json_path : "-",
               (cfg.out_txt_path && cfg.out_txt_path[0]) ? cfg.out_txt_path : "-");
    }

    HeapFree(heap, 0, clubs);
    HeapFree(heap, 0, nations);
    HeapFree(heap, 0, pool);
    HeapFree(heap, 0, prev_u);
    HeapFree(heap, 0, reports);
    return overall_pass ? 0 : 1;
}

extern "C" __declspec(dllexport) int __cdecl fm2006_run_headless_harness(const HeadlessHarnessConfig* cfg) {
    if (!cfg || cfg->struct_size < sizeof(HeadlessHarnessConfig)) return -2;
    return harness_run_full(*cfg);
}
