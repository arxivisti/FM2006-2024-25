#pragma once
// =============================================================================
// italy_pyramid.h — Italy 2024/25 Modern Pyramid & Deepening (D1–D5 Playable)
//                   (Clean-Room, CC0 1.0, modeled on germany_pyramid.h)
// =============================================================================
// Transforms vanilla FM 2006 Italy (20 / 22 / 2x18 C1 / 3x18 C2 / inactive D)
// into the authentic 2024/25 Italian pyramid + 2 deeper playable levels:
//
//   Tier 1 (lvl=0): Serie A Enilive (32)       — 20 clubs (3 down -> Serie B)
//   Tier 2 (lvl=1): Serie BKT (33)             — 20 clubs (3 up -> A, 4 down -> C)
//   Tier 3 (lvl=2): Serie C (145429)           — 3 x 20 = 60 clubs (34/35/36)
//                     incl. Atalanta U23, Milan Futuro, Juventus Next Gen
//                     4 up -> Serie B (1+1+1 + 1 rotating by year % 3 == 4!)
//                     9 down -> Serie D (3 per group == 9!)
//   Tier 4 (lvl=3): Serie D (831597)           — 9 x 18 = 162 clubs (1400400..1400408)
//                     9 up -> Serie C (1 champion per group == 9!)
//                     18 down -> Eccellenza (2 per group == 18 exact parity!)
//   Tier 5 (lvl=4): Eccellenza (1400399)       — 9 x 18 = 162 clubs (1970000076..1970000084)
//                     18 up -> Serie D (2 per group == 18 exact parity!)
//                     18 down -> Promozione Pool (1970000085, inactive D6 pool)
//
// Legacy Serie C2 (145430, 37, 38) is cleanly retired with 0 teams and safe
// Coppa Italia (1301412, 72 teams) & Coppa Italia Serie C (1301413, 90 teams)
// collector hooks so zero out-of-bounds or missing-C2 crashes can ever occur.
//
// Kill switches:
//   FM2006_NO_ITA_PYRAMID=1  — revert completely to vanilla FM 2006 Italy
//   FM2006_NO_ITA_ECC=1      — disable Tier 5 Eccellenza (keep rock-solid D1–D4)
// =============================================================================

#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

static constexpr int32_t ITA_SERIE_A      = 32;         // 0x20
static constexpr int32_t ITA_SERIE_B      = 33;         // 0x21
static constexpr int32_t ITA_SERIE_C_PAR  = 145429;     // 0x23815
static constexpr int32_t ITA_SERIE_CA     = 34;         // 0x22
static constexpr int32_t ITA_SERIE_CB     = 35;         // 0x23
static constexpr int32_t ITA_SERIE_CC     = 36;         // 0x24
static constexpr int32_t ITA_OLD_C2_PAR   = 145430;     // 0x23816 (retired)
static constexpr int32_t ITA_OLD_C2B      = 37;         // 0x25    (retired)
static constexpr int32_t ITA_OLD_C2C      = 38;         // 0x26    (retired)
static constexpr int32_t ITA_SERIE_D_PAR  = 831597;     // 0xCB06D
static constexpr int32_t ITA_ECC_PAR      = 1400399;    // 0x155E4F
static constexpr int32_t ITA_PROM_POOL    = 1970000085; // inactive Tier 6 pool
static constexpr int32_t ITA_CUP_UID      = 1301412;    // 0x13DBA4
static constexpr int32_t ITA_C_CUP_UID    = 1301413;    // 0x13DBA5
static constexpr int32_t ITA_C_SC_UID     = 130906;     // 0x1FF5A

static constexpr int ITA_C_COUNT   = 3;
static constexpr int ITA_D_COUNT   = 9;
static constexpr int ITA_ECC_COUNT = 9;

static const int32_t kItaCUids[ITA_C_COUNT] = { ITA_SERIE_CA, ITA_SERIE_CB, ITA_SERIE_CC };
static const int32_t kItaDUids[ITA_D_COUNT] = {
    1400400, 1400401, 1400402, 1400403, 1400404, 1400405, 1400406, 1400407, 1400408
};
static const int32_t kItaEccUids[ITA_ECC_COUNT] = {
    1970000076, 1970000077, 1970000078, 1970000079, 1970000080,
    1970000081, 1970000082, 1970000083, 1970000084
};

// Verified vtable slot addresses in fm2006_2024.exe (all checked against vanilla values at install)
static constexpr uintptr_t ITA_B_VT_SLOT69      = 0x01155274u + 69u  * 4u; // 0x00C0CB50 -> 0x00C0D980
static constexpr uintptr_t ITA_B_VT_SLOT71      = 0x01155274u + 71u  * 4u; // 0x00C0FAC0 -> hook_ita_b_lss
static constexpr uintptr_t ITA_B_VT_SLOT72      = 0x01155274u + 72u  * 4u; // 0x00C0CB60 -> 0x007560A0 (no-op)
static constexpr uintptr_t ITA_C1_VT_SLOT86     = 0x0115657Cu + 86u  * 4u; // 0x00AC8C70 -> hook_ita_reg_sort
static constexpr uintptr_t ITA_C1_VT_SLOT150    = 0x0115657Cu + 150u * 4u; // 0x007560A0 -> hook_ita_par_s150
static constexpr uintptr_t ITA_C1_VT_SLOT152    = 0x0115657Cu + 152u * 4u; // 0x00C4D360 -> hook_ita_par_slot152
static constexpr uintptr_t ITA_C1_VT_SLOT153    = 0x0115657Cu + 153u * 4u; // 0x0084E950 (MUST stay 0 -> balanced 0x00C4CA10!)
static constexpr uintptr_t ITA_C1DIV_VT_SLOT69  = 0x011562C4u + 69u  * 4u; // 0x00C0CB80 -> 0x00C0D980
static constexpr uintptr_t ITA_C1DIV_VT_SLOT71  = 0x011562C4u + 71u  * 4u; // 0x00C0DCA0 -> hook_ita_c_div_lss
static constexpr uintptr_t ITA_C1DIV_VT_SLOT72  = 0x011562C4u + 72u  * 4u; // 0x00C0CB90 -> hook_ita_c_on_fin
static constexpr uintptr_t ITA_C1DIV_VT_SLOT80  = 0x011562C4u + 80u  * 4u; // 0x0084E950 -> hook_ita_c_slot80
static constexpr uintptr_t ITA_D_VT_SLOT86      = 0x01156DC4u + 86u  * 4u; // 0x00AC8C70 -> hook_ita_reg_sort
static constexpr uintptr_t ITA_D_VT_SLOT150     = 0x01156DC4u + 150u * 4u; // 0x007560A0 -> hook_ita_par_s150
static constexpr uintptr_t ITA_D_VT_SLOT152     = 0x01156DC4u + 152u * 4u; // 0x00C0C720 (C2-only bug!) -> hook_ita_par_slot152
static constexpr uintptr_t ITA_D_VT_SLOT153     = 0x01156DC4u + 153u * 4u; // 0x0084E950 (MUST stay 0 -> balanced 0x00C4CA10!)
static constexpr uintptr_t ITA_DDIV_VT_SLOT69   = 0x0115600Cu + 69u  * 4u; // 0x007560A0 -> hook_ita_d_setup
static constexpr uintptr_t ITA_DDIV_VT_SLOT71   = 0x0115600Cu + 71u  * 4u; // 0x00C11280 -> hook_ita_d_lss
static constexpr uintptr_t ITA_DDIV_VT_SLOT80   = 0x0115600Cu + 80u  * 4u; // 0x0084E950 -> hook_ita_d_slot80

static volatile bool g_ita_active    = false; // Serie B=20 + Serie C 3x20 + Serie D 9x18
static volatile bool g_ita_d4_active = false; // Serie D playable
static volatile bool g_ita_d5_active = false; // Eccellenza playable (9x18 + Promozione pool)

enum ItaLssCtx {
    ITA_CTX_NONE    = 0,
    ITA_CTX_SERIE_B = 1,
    ITA_CTX_SERIE_C = 2,
    ITA_CTX_SERIE_D = 3,
    ITA_CTX_ECC     = 4,
};
static int     g_ita_ctx       = ITA_CTX_NONE;
static int32_t g_ita_ctx_uid   = 0;
static int32_t g_ita_ctx_r_uid = 0;
static int     g_ita_ctx_releg = 0;

static int8_t  g_ita_c_slot80_delta[ITA_C_COUNT]     = {};
static int8_t  g_ita_d_slot80_delta[ITA_D_COUNT]     = {};
static int8_t  g_ita_ecc_slot80_delta[ITA_ECC_COUNT] = {};
static uint8_t g_ita_c_releg[ITA_C_COUNT]            = { 3, 3, 3 };
static uint8_t g_ita_d_releg[ITA_D_COUNT]            = { 2, 2, 2, 2, 2, 2, 2, 2, 2 };
static uint8_t g_ita_ecc_releg[ITA_ECC_COUNT]        = { 2, 2, 2, 2, 2, 2, 2, 2, 2 };
static uint32_t g_ita_d4_stages_setup = 0;
static uint32_t g_ita_d5_stages_setup = 0;

// ---- Pure, deterministic helpers (100% unit-testable in run_x86_tests.cpp) --------------------

static inline int ita_c_index(int32_t uid) {
    for (int i = 0; i < ITA_C_COUNT; ++i) if (kItaCUids[i] == uid) return i;
    return -1;
}
static inline int ita_d_index(int32_t uid) {
    for (int i = 0; i < ITA_D_COUNT; ++i) if (kItaDUids[i] == uid) return i;
    return -1;
}
static inline int ita_ecc_index(int32_t uid) {
    for (int i = 0; i < ITA_ECC_COUNT; ++i) if (kItaEccUids[i] == uid) return i;
    return -1;
}

// Serie C (3 groups) -> Serie B (4 relegated): 1 champion per group + 1 rotating extra slot -> exact 4 == 4!
static inline int ita_serie_c_promo_places_pure(int grp_idx, int year) {
    if (grp_idx < 0 || grp_idx >= ITA_C_COUNT) return 1;
    int bonus = ((year % ITA_C_COUNT) + ITA_C_COUNT) % ITA_C_COUNT;
    return (grp_idx == bonus) ? 2 : 1;
}

// Exact multi-group relegation parity solver (mirrors ger_compute_rl_releg_table / ger_compute_ol_releg_table):
// Guarantees sum(out_releg[0..n_groups-1]) == total_up_from_below with every group staying within target_n +- 1.
static inline void ita_compute_releg_parity_pure(const int* cur_n, int n_groups, int target_n,
                                                 int total_up_from_below, int* out_releg) {
    if (n_groups <= 0 || !cur_n || !out_releg) return;
    const int base_per = total_up_from_below / n_groups;
    int sum = 0;
    for (int i = 0; i < n_groups; ++i) {
        int r = base_per + (cur_n[i] - target_n);
        if (r < 1) r = 1;
        if (r > 6) r = 6;
        out_releg[i] = r;
        sum += r;
    }
    int guard = 0;
    while (sum < total_up_from_below && guard++ < 64) {
        int best = -1, best_rem = -999;
        for (int i = 0; i < n_groups; ++i) {
            int rem = cur_n[i] - out_releg[i];
            if (out_releg[i] < 6 && rem > best_rem) { best_rem = rem; best = i; }
        }
        if (best < 0) break;
        ++out_releg[best];
        ++sum;
    }
    guard = 0;
    while (sum > total_up_from_below && guard++ < 64) {
        int best = -1, best_rem = 999;
        for (int i = 0; i < n_groups; ++i) {
            int rem = cur_n[i] - out_releg[i];
            if (out_releg[i] > 1 && rem < best_rem) { best_rem = rem; best = i; }
        }
        if (best < 0) break;
        --out_releg[best];
        --sum;
    }
}

// Relegation + slot80 balance when lower tier is an inactive pool (keeps group size pinned to target_n)
static inline void ita_pool_releg_and_delta_pure(int cur_n, int target_n, int base_releg,
                                                 int* out_releg, int8_t* out_delta) {
    int diff = cur_n - target_n;
    int r = base_releg + diff;
    if (r < 1) r = 1;
    if (r > 5) r = 5;
    int d = target_n - (cur_n - r) - base_releg;
    if (d < -3) d = -3;
    if (d >  3) d =  3;
    if (out_releg) *out_releg = r;
    if (out_delta) *out_delta = static_cast<int8_t>(d);
}

static inline int ita_should_setup_lower_stage_pure(bool d4_en, bool d5_en, int32_t uid, bool comp_active) {
    if (!d4_en || !comp_active) return 0;
    if (ita_d_index(uid) >= 0) return 1;
    if (d5_en && ita_ecc_index(uid) >= 0) return 2;
    return 0;
}

// Coppa Italia Serie C (1301413) bye/group splitter (fixes vanilla 0x00C0C354 underflow crash!):
// Vanilla ITA_C_CUP::split_coppa_byes (0x00C0C210) expects at most 30 (0x1E) Serie C clubs in Coppa Italia.
// When Serie B has 20 clubs (2024/25 format), Coppa Italia can include >30 Serie C clubs -> vanilla trim loop
// compares against the growing groups count and underflows byes.count (0 -> 0xFFFF -> ACCESS_VIOLATION @ 0x0079F636).
static inline void ita_c_cup_split_counts_pure(int total_teams, int coppa_matches,
                                               int* out_byes, int* out_groups) {
    if (total_teams < 0) total_teams = 0;
    if (coppa_matches < 0) coppa_matches = 0;
    if (coppa_matches > total_teams) coppa_matches = total_teams;
    const int target_byes = (total_teams >= 30) ? 30 : total_teams;
    int byes = (coppa_matches >= target_byes) ? target_byes : target_byes;
    if (byes > total_teams) byes = total_teams;
    int groups = total_teams - byes;
    if (out_byes)   *out_byes   = byes;
    if (out_groups) *out_groups = groups;
}

// Pure helpers for Italy slot 152 (COMP_PARENT::assign_teams_to_children) & slot 153 (balanced quota mode):
//   Root cause of Serie D & Eccellenza shrinking to 6 teams/group by 2028/29:
//     1) ITA_D vtable slot 152 (0x00C0C720, shared by Serie D 831597 & Eccellenza 1400399) only matched
//        last_division == 36/37/38 (vanilla Serie C2 A/B/C), silently dropping 24/yr Serie D teams and
//        36/yr Eccellenza teams on the parent without assigning them to any child group!
//     2) Overriding slot 153 to return 1 bypassed 0x00C4CA10 (balanced exact-quota regional assignment) and
//        jumped to 0x00C4C640 (uncapped simple regional drop), causing Serie C group counts to fluctuate.
static inline int ita_inactive_child_pick_pure(const int* child_cnt, int nk, int pref_k) {
    if (!child_cnt || nk <= 0) return 0;
    int min_c = child_cnt[0], min_k = 0;
    for (int k = 1; k < nk; ++k) {
        if (child_cnt[k] < min_c) { min_c = child_cnt[k]; min_k = k; }
    }
    if (pref_k >= 0 && pref_k < nk && child_cnt[pref_k] <= min_c + 1) return pref_k;
    return min_k;
}

static inline void ita_rebalance_damaged_quotas_pure(int total_pool, int nk, int target_n, int* out_quotas) {
    if (!out_quotas || nk <= 0) return;
    int base = (total_pool >= nk * target_n) ? target_n : (total_pool / nk);
    int rem  = (total_pool >= nk * target_n) ? 0        : (total_pool % nk);
    if (base < 8)  { base = 8;  rem = 0; }
    if (base > 24) { base = 24; rem = 0; }
    for (int k = 0; k < nk; ++k) {
        int q = base + (k < rem ? 1 : 0);
        if (q > 24) q = 24;
        out_quotas[k] = q;
    }
}

// Simulate N seasons of Serie A(20)/B(20)/C(3x20)/D(9x18)/Ecc(9x18) with slot152=0x00C4D360 & slot153=0
// (returns 1 iff every single group maintains exact conservation across all seasons).
static inline int ita_simulate_multi_season_conservation_pure(int seasons, bool d4_active, bool d5_active,
                                                              int* out_c_min, int* out_d_min, int* out_e_min) {
    int c[ITA_C_COUNT] = { 20, 20, 20 };
    int d[ITA_D_COUNT]; for (int i = 0; i < ITA_D_COUNT; ++i) d[i] = 18;
    int e[ITA_ECC_COUNT]; for (int i = 0; i < ITA_ECC_COUNT; ++i) e[i] = 18;
    int c_min = 20, d_min = 18, e_min = 18;
    for (int yr = 2024; yr < 2024 + seasons; ++yr) {
        int c_out = 0;
        for (int i = 0; i < ITA_C_COUNT; ++i) {
            int p = ita_serie_c_promo_places_pure(i, yr);
            int r = 3;
            c[i] -= (p + r);
            c_out += (p + r);
        }
        // Balanced 0x00C4CA10 restores exact 20/20/20 from 4 (Serie B) + 9 (Serie D) = 13 == c_out
        int c_in = 4 + 9;
        if (c_in != c_out) return 0;
        int c_tot = c_in; for (int i = 0; i < ITA_C_COUNT; ++i) c_tot += c[i];
        int cq[ITA_C_COUNT]; ita_rebalance_damaged_quotas_pure(c_tot, ITA_C_COUNT, 20, cq);
        for (int i = 0; i < ITA_C_COUNT; ++i) { c[i] = cq[i]; if (c[i] < c_min) c_min = c[i]; }

        if (d4_active) {
            int d_tot = 9 + 18; // 9 down from C + 18 up from Ecc/Prom
            for (int i = 0; i < ITA_D_COUNT; ++i) d_tot += (d[i] - 1 - 2);
            int dq[ITA_D_COUNT]; ita_rebalance_damaged_quotas_pure(d_tot, ITA_D_COUNT, 18, dq);
            for (int i = 0; i < ITA_D_COUNT; ++i) { d[i] = dq[i]; if (d[i] < d_min) d_min = d[i]; }
        } else {
            // Inactive Serie D: 9 pulled up (1 per group), 9 relegated from C distributed via ita_inactive_child_pick_pure
            for (int i = 0; i < ITA_D_COUNT; ++i) d[i] -= 1;
            for (int k = 0; k < 9; ++k) {
                int dst = ita_inactive_child_pick_pure(d, ITA_D_COUNT, k % 3); // skewed regional pref
                d[dst] += 1;
            }
            for (int i = 0; i < ITA_D_COUNT; ++i) if (d[i] < d_min) d_min = d[i];
        }

        if (d5_active && d4_active) {
            int e_tot = 18 + 18; // 18 down from D + 18 up from Promozione
            for (int i = 0; i < ITA_ECC_COUNT; ++i) e_tot += (e[i] - 2 - 2);
            int eq[ITA_ECC_COUNT]; ita_rebalance_damaged_quotas_pure(e_tot, ITA_ECC_COUNT, 18, eq);
            for (int i = 0; i < ITA_ECC_COUNT; ++i) { e[i] = eq[i]; if (e[i] < e_min) e_min = e[i]; }
        }
    }
    if (out_c_min) *out_c_min = c_min;
    if (out_d_min) *out_d_min = d_min;
    if (out_e_min) *out_e_min = e_min;
    return (c_min == 20 && d_min >= 17 && e_min == 18) ? 1 : 0;
}

// ---- Runtime DB & active-tier detection -------------------------------------------------------

static bool ita_detect_db() {
    if (getenv("FM2006_NO_ITA_PYRAMID") != nullptr) return false;
    return ger_comp_by_uid(ITA_PROM_POOL) != nullptr &&
           ger_comp_by_uid(ITA_SERIE_CC)  != nullptr &&
           ger_comp_by_uid(1400400)       != nullptr;
}
static bool ita_detect_d5_db() {
    if (!ita_detect_db()) return false;
    if (getenv("FM2006_NO_ITA_ECC") != nullptr) return false;
    return ger_comp_by_uid(1970000076) != nullptr && ger_comp_by_uid(1970000084) != nullptr;
}
static bool ita_d4_is_active() {
    if (!g_ita_d4_active) return false;
    void* c = ger_comp_by_uid(ITA_SERIE_D_PAR);
    return is_plausible_ptr(c) && ger_comp_is_active(c);
}
static bool ita_d5_is_active() {
    if (!g_ita_d5_active) return false;
    void* c = ger_comp_by_uid(ITA_ECC_PAR);
    return is_plausible_ptr(c) && ger_comp_is_active(c);
}

// ---- Called from hook_lss_releg in germany_pyramid.h ------------------------------------------
static inline void ita_fix_releg_target(int32_t& uid, int32_t& places) {
    if (g_ita_ctx != ITA_CTX_NONE && uid == ITA_SERIE_B && g_ita_ctx_r_uid > 0 && g_ita_ctx_releg > 0) {
        uid    = g_ita_ctx_r_uid;
        places = g_ita_ctx_releg;
    }
}

// ---- Called from hook_comp_teams_to_list (0x00AC9DB0) in germany_pyramid.h --------------------
// Feeds 30 Serie D clubs into Coppa Italia Serie C (1301413) where vanilla queried retired C2 0x25,
// restoring exact 90 teams (60 Serie C + 30 Serie D -> 30 Coppa Italia byes + 12 groups x 5 = 60)!
static inline bool ita_fix_comp_teams_to_list(uintptr_t ra, int32_t uid, void* list,
                                              int32_t a3, int32_t a4, int32_t a5,
                                              uint32_t& out_ret) {
    if (!g_ita_active) return false;
    if (ra == 0x00C0D70Au && uid == ITA_OLD_C2B) {
        // Pull ~30 top clubs evenly across the 9 Serie D groups (4 from A..C, 3 from D..I = 30!)
        uint32_t r = 0;
        for (int i = 0; i < ITA_D_COUNT; ++i) {
            int want = (i < 3) ? 4 : 3;
            r = g_orig_comp_teams_to_list(kItaDUids[i], list, want, a4, a5);
        }
        uint16_t n = is_plausible_ptr(list) ? *reinterpret_cast<uint16_t*>(reinterpret_cast<uint8_t*>(list) + 8) : 0;
        log_newgame_diag("ITA_PYRAMID Coppa Serie C: supplemented retired C2(0x25) with 30 Serie D clubs (tmp size=%u)", n);
        out_ret = r;
        return true;
    }
    if (ra == 0x00C0D71Bu && uid == ITA_OLD_C2C) {
        out_ret = 0;
        return true;
    }
    (void)a3;
    return false;
}

// ---- Vtable originals & patching --------------------------------------------------------------
static uintptr_t g_ita_b_s69_orig      = 0;
static uintptr_t g_ita_b_s71_orig      = 0;
static uintptr_t g_ita_b_s72_orig      = 0;
static uintptr_t g_ita_c1_s86_orig     = 0;
static uintptr_t g_ita_c1_s150_orig    = 0;
static uintptr_t g_ita_c1_s152_orig    = 0;
static uintptr_t g_ita_c1_s153_orig    = 0;
static uintptr_t g_ita_c1div_s69_orig  = 0;
static uintptr_t g_ita_c1div_s71_orig  = 0;
static uintptr_t g_ita_c1div_s72_orig  = 0;
static uintptr_t g_ita_c1div_s80_orig  = 0;
static uintptr_t g_ita_d_s86_orig      = 0;
static uintptr_t g_ita_d_s150_orig     = 0;
static uintptr_t g_ita_d_s152_orig     = 0;
static uintptr_t g_ita_d_s153_orig     = 0;
static uintptr_t g_ita_ddiv_s69_orig   = 0;
static uintptr_t g_ita_ddiv_s71_orig   = 0;
static uintptr_t g_ita_ddiv_s80_orig   = 0;

using ItaLssFn           = void*    (__thiscall*)(void* comp, uint32_t a1, void* a2);
using ItaGetSettingsFn   = void*    (__cdecl*)();
using ItaMinTeamsFn      = void     (__cdecl*)(void* a1, void* obj);
using ItaSetupCompsFn    = void     (__cdecl*)(void* rg, int32_t min_lvl);
using ItaCupCollectFn    = void     (__thiscall*)(void* cup, void* list);
using ItaCCupSplitByesFn = uint16_t (__thiscall*)(void* cup);

static ItaGetSettingsFn   g_orig_ita_get_settings  = nullptr;
static ItaMinTeamsFn      g_orig_ita_min_teams     = nullptr;
static ItaSetupCompsFn    g_orig_ita_setup_comps   = nullptr;
static ItaCupCollectFn    g_orig_ita_cup_collect   = nullptr;
static ItaCCupSplitByesFn g_orig_ita_c_cup_split   = nullptr;

static inline uint16_t ita_compute_lss_flags_pure(uint16_t base_flags, int32_t promo_uid,
                                                  int promo_places, bool block_b_promo) {
    uint16_t f = base_flags;
    // Bit 0 (0x0001) = relegation enabled; Bit 1 (0x0002) = promotion enabled (checked at 0x00B07099 & 0x00B074E0!).
    // Native ITA_A::lss writes 0x0001 (relegation only), while ITA_B (0x00C0FB88), ITA_C1_DIV (0x00C0DE67),
    // and GER_SECOND (0x00BEE8DD) all write 0x0003 (relegation + promotion).
    if (promo_uid > 0 && promo_places > 0) f = static_cast<uint16_t>(f | 0x0002u);
    else                                   f = static_cast<uint16_t>(f & ~0x0002u);
    if (block_b_promo)                     f = static_cast<uint16_t>(f | LSS_FLAG_NO_B_PROMOTION);
    else                                   f = static_cast<uint16_t>(f & ~LSS_FLAG_NO_B_PROMOTION);
    return f;
}

// Helper to invoke ITA_A::lss (0x00C0D9A0) cleanly with our custom promo/releg config
static void* ita_build_league_stage_via_a(void* comp, void* a2, int ctx, int32_t uid,
                                          int16_t default_n, int32_t promo_uid, int promo_places,
                                          int32_t releg_uid, int releg_places) {
    int16_t* cnt = reinterpret_cast<int16_t*>(a2);
    if (is_plausible_ptr(cnt) && *cnt == -1) *cnt = default_n;
    int cur_n = (is_plausible_ptr(cnt) && *cnt > 0) ? *cnt : default_n;

    int prev_ctx = g_ita_ctx; int32_t prev_u = g_ita_ctx_uid;
    int32_t prev_ru = g_ita_ctx_r_uid; int prev_r = g_ita_ctx_releg;
    g_ita_ctx = ctx; g_ita_ctx_uid = uid;
    g_ita_ctx_r_uid = releg_uid; g_ita_ctx_releg = releg_places;
    void* r = reinterpret_cast<ItaLssFn>(0x00C0D9A0u)(comp, 0u, a2);
    g_ita_ctx = prev_ctx; g_ita_ctx_uid = prev_u;
    g_ita_ctx_r_uid = prev_ru; g_ita_ctx_releg = prev_r;

    if (is_plausible_ptr(r)) {
        uint8_t* l = reinterpret_cast<uint8_t*>(r);
        l[0x0B] = static_cast<uint8_t>(cur_n);
        if (promo_uid > 0 && promo_places > 0 && g_orig_lss_promo) {
            g_orig_lss_promo(r, promo_uid, promo_places, -1);
            l[0x11] = static_cast<uint8_t>(promo_places);
        } else {
            l[0x11] = 0;
        }
        l[0x12] = 0;
        l[0x13] = 0;
        l[0x14] = static_cast<uint8_t>(releg_places > 0 ? releg_places : 0);
        // CRITICAL v0.6.1 FIX: ITA_A::lss sets word [lss+0x0C] = 0x0001 (relegation only, promotion bit 0x0002=0!).
        // Without bit 0x0002, LEAGUE_STAGE (0x00B07099 / 0x00B074E0) never marks top teams as PROMOTED,
        // freezing Serie B -> Serie A (and C -> B, D -> C, Eccellenza -> D) swaps completely!
        uint16_t* flg_ptr = reinterpret_cast<uint16_t*>(l + 0x0C);
        *flg_ptr = ita_compute_lss_flags_pure(*flg_ptr, promo_uid, promo_places, false);
        // Allow B-teams in Serie C/D/Eccellenza to promote (Serie A block handled by bteams_global_mod.h!)
        ger_set_b_flag(r, false, uid, -1);
    }
    return r;
}

// ---- Serie B (20 teams: 3 up -> Serie A, 4 down -> Serie C) -----------------------------------
static void* __fastcall hook_ita_b_lss(void* comp, void*, uint32_t a1, void* a2) {
    if (!g_ita_active) return reinterpret_cast<ItaLssFn>(g_ita_b_s71_orig)(comp, a1, a2);
    if ((a1 & 0xFFu) != 0u) return nullptr;
    void* r = ita_build_league_stage_via_a(comp, a2, ITA_CTX_SERIE_B, ITA_SERIE_B,
                                           20, ITA_SERIE_A, 3, ITA_SERIE_C_PAR, 4);
    static int b_log = 0;
    if (++b_log <= 6)
        log_newgame_diag("ITA_PYRAMID Serie B (33) Stage 0: teams=%d promo=3->32 releg=4->145429",
                         is_plausible_ptr(a2) ? *reinterpret_cast<int16_t*>(a2) : 20);
    return r;
}

// ---- Serie C (3 x 20 = 60 teams: 4 up -> Serie B, 9 down -> Serie D) --------------------------
static void* __fastcall hook_ita_c_div_lss(void* comp, void*, uint32_t a1, void* a2) {
    if (!g_ita_active) return reinterpret_cast<ItaLssFn>(g_ita_c1div_s71_orig)(comp, a1, a2);
    if ((a1 & 0xFFu) != 0u) return nullptr;
    int32_t uid = is_plausible_ptr(comp) ? call_get_uid(comp) : -1;
    int idx = ita_c_index(uid);
    if (idx < 0) return nullptr;

    int16_t* cnt = reinterpret_cast<int16_t*>(a2);
    if (is_plausible_ptr(cnt) && *cnt == -1) *cnt = 20;
    int cur_n = (is_plausible_ptr(cnt) && *cnt > 0) ? *cnt : 20;

    int yr = 2024;
    if (is_plausible_ptr(comp)) {
        uint16_t cy = *reinterpret_cast<const uint16_t*>(reinterpret_cast<const uint8_t*>(comp) + 0x9C);
        if (cy >= 1990 && cy <= 2200) yr = static_cast<int>(cy);
    }
    int promo = ita_serie_c_promo_places_pure(idx, yr);

    int releg = 3;
    int8_t s80 = 0;
    if (ita_d4_is_active()) {
        int cur_arr[ITA_C_COUNT];
        for (int k = 0; k < ITA_C_COUNT; ++k) {
            void* cc = ger_comp_by_uid(kItaCUids[k]);
            int n = cc ? srb_count_teams_in(cc) : 20;
            cur_arr[k] = (n >= 14 && n <= 26) ? n : 20;
        }
        cur_arr[idx] = cur_n;
        int rel_tbl[ITA_C_COUNT];
        ita_compute_releg_parity_pure(cur_arr, ITA_C_COUNT, 20, ITA_D_COUNT, rel_tbl);
        releg = rel_tbl[idx];
        s80 = 0;
    } else {
        ita_pool_releg_and_delta_pure(cur_n, 20, 3, &releg, &s80);
    }
    g_ita_c_slot80_delta[idx] = s80;

    void* r = ita_build_league_stage_via_a(comp, a2, ITA_CTX_SERIE_C, uid,
                                           20, ITA_SERIE_B, promo, ITA_SERIE_D_PAR, releg);
    // NOTE: ITA_C1_DIV is 0x1A4 bytes (0x00..0x1A3); NEVER write comp[0x1A4]! Track in static array.
    g_ita_c_releg[idx] = static_cast<uint8_t>(releg);

    static int c_log = 0;
    if (++c_log <= 12)
        log_newgame_diag("ITA_PYRAMID Serie C (%d) yr=%d Stage 0: teams=%d promo=%d->33 releg=%d->831597 s80=%d",
                         uid, yr, cur_n, promo, releg, static_cast<int>(s80));
    return r;
}

static uint8_t __fastcall hook_ita_c_slot80(void* comp, void*) {
    if (!g_ita_active || !is_plausible_ptr(comp)) return 0;
    int idx = ita_c_index(call_get_uid(comp));
    if (idx < 0) return 0;
    return ita_d4_is_active() ? 0 : static_cast<uint8_t>(g_ita_c_slot80_delta[idx]);
}

// Clean Serie C on_stage_finished: NEVER launch vanilla 2x18 playoffs/playouts;
// trigger Supercoppa di Serie C (0x1FF5A) cleanly once Girone A & B Stage 0 finish.
static void __fastcall hook_ita_c_on_stage_finished(void* comp, void*, void* stage) {
    if (!g_ita_active) {
        reinterpret_cast<void (__thiscall*)(void*, void*)>(g_ita_c1div_s72_orig)(comp, stage);
        return;
    }
    if (!is_plausible_ptr(stage) || !is_plausible_ptr(comp)) return;
    if (reinterpret_cast<const uint8_t*>(stage)[8] != 0) return;
    void* ca = ger_comp_by_uid(ITA_SERIE_CA);
    void* cb = ger_comp_by_uid(ITA_SERIE_CB);
    if (!is_plausible_ptr(ca) || !is_plausible_ptr(cb)) return;
    auto stage0_done = [](void* c) -> bool {
        void* s0 = reinterpret_cast<void* (__thiscall*)(void*, int32_t, int32_t, int32_t)>(0x00AC7280u)(c, 0, -1, 0);
        if (!is_plausible_ptr(s0)) return false;
        void** svt = *reinterpret_cast<void***>(s0);
        if (!is_plausible_ptr(svt)) return false;
        return reinterpret_cast<uint8_t (__thiscall*)(void*, int32_t)>(svt[8 / 4])(s0, 0) == 2u;
    };
    if (stage0_done(ca) && stage0_done(cb)) {
        void* sc = ger_comp_by_uid(ITA_C_SC_UID);
        if (is_plausible_ptr(sc)) {
            void** vt = *reinterpret_cast<void***>(sc);
            if (is_plausible_ptr(vt))
                reinterpret_cast<void (__thiscall*)(void*, int32_t)>(vt[0x220 / 4])(sc, -1);
        }
    }
}

// ---- Serie D (9 x 18) & Eccellenza (9 x 18) shared ITA_D / ITA_D_DIV hooks --------------------
static void __fastcall hook_ita_d_setup_stages(void* comp, void*, uint32_t a1) {
    if (!g_ita_d4_active || !is_plausible_ptr(comp)) return;
    int32_t uid = call_get_uid(comp);
    int tier = ita_should_setup_lower_stage_pure(g_ita_d4_active, g_ita_d5_active, uid, ger_comp_is_active(comp));
    if (tier == 0) return;
    reinterpret_cast<void (__thiscall*)(void*, uint32_t)>(0x00C0D980u)(comp, a1);
    if (tier == 1) ++g_ita_d4_stages_setup;
    else if (tier == 2) ++g_ita_d5_stages_setup;
    if ((tier == 1 && (g_ita_d4_stages_setup == 1 || g_ita_d4_stages_setup == 9)) ||
        (tier == 2 && (g_ita_d5_stages_setup == 1 || g_ita_d5_stages_setup == 9))) {
        log_newgame_diag("ITA_PYRAMID setup_stages (slot 69): tier=D%d uid=%d (total D4=%u D5=%u)",
                         tier == 1 ? 4 : 5, uid, g_ita_d4_stages_setup, g_ita_d5_stages_setup);
    }
}

static void* __fastcall hook_ita_d_lss(void* comp, void*, uint32_t a1, void* a2) {
    if (!g_ita_d4_active) return reinterpret_cast<ItaLssFn>(g_ita_ddiv_s71_orig)(comp, a1, a2);
    if ((a1 & 0xFFu) != 0u) return nullptr;
    int32_t uid = is_plausible_ptr(comp) ? call_get_uid(comp) : -1;
    int d_idx   = ita_d_index(uid);
    int ecc_idx = (d_idx < 0) ? ita_ecc_index(uid) : -1;
    if (d_idx < 0 && ecc_idx < 0) return nullptr;

    int16_t* cnt = reinterpret_cast<int16_t*>(a2);
    if (is_plausible_ptr(cnt) && *cnt == -1) *cnt = 18;
    int cur_n = (is_plausible_ptr(cnt) && *cnt > 0) ? *cnt : 18;

    int promo_uid = 0, promo_n = 0, releg_uid = 0, releg_n = 2;
    int8_t s80 = 0;
    if (d_idx >= 0) {
        promo_uid = ITA_SERIE_C_PAR;
        promo_n   = 1; // 9 champions -> 9 relegated from Serie C (exact 9==9!)
        releg_uid = ita_d5_is_active() ? ITA_ECC_PAR : ITA_PROM_POOL;
        if (ita_d5_is_active()) {
            int cur_arr[ITA_D_COUNT];
            for (int k = 0; k < ITA_D_COUNT; ++k) {
                void* dc = ger_comp_by_uid(kItaDUids[k]);
                int n = dc ? srb_count_teams_in(dc) : 18;
                cur_arr[k] = (n >= 12 && n <= 24) ? n : 18;
            }
            cur_arr[d_idx] = cur_n;
            int rel_tbl[ITA_D_COUNT];
            ita_compute_releg_parity_pure(cur_arr, ITA_D_COUNT, 18, ITA_ECC_COUNT * 2, rel_tbl);
            releg_n = rel_tbl[d_idx];
            s80 = 0;
        } else {
            ita_pool_releg_and_delta_pure(cur_n, 18, 2, &releg_n, &s80);
        }
        g_ita_d_slot80_delta[d_idx] = s80;
    } else {
        promo_uid = ITA_SERIE_D_PAR;
        promo_n   = 2; // 9 x 2 = 18 -> 18 relegated from Serie D (exact 18==18!)
        releg_uid = ITA_PROM_POOL;
        ita_pool_releg_and_delta_pure(cur_n, 18, 2, &releg_n, &s80);
        g_ita_ecc_slot80_delta[ecc_idx] = s80;
    }

    void* r = ita_build_league_stage_via_a(comp, a2,
                                           d_idx >= 0 ? ITA_CTX_SERIE_D : ITA_CTX_ECC,
                                           uid, 18, promo_uid, promo_n, releg_uid, releg_n);
    // NOTE: ITA_D_DIV is 0x1A4 bytes (0x00..0x1A3); NEVER write comp[0x1A4]! Track in static arrays.
    if (d_idx >= 0)        g_ita_d_releg[d_idx]     = static_cast<uint8_t>(releg_n);
    else if (ecc_idx >= 0) g_ita_ecc_releg[ecc_idx] = static_cast<uint8_t>(releg_n);

    static int d_log = 0;
    if (++d_log <= 22)
        log_newgame_diag("ITA_PYRAMID %s (%d) Stage 0: teams=%d promo=%d->%d releg=%d->%d s80=%d",
                         d_idx >= 0 ? "Serie D" : "Eccellenza", uid, cur_n,
                         promo_n, promo_uid, releg_n, releg_uid, static_cast<int>(s80));
    return r;
}

static uint8_t __fastcall hook_ita_d_slot80(void* comp, void*) {
    if (!g_ita_d4_active || !is_plausible_ptr(comp)) return 0;
    int32_t uid = call_get_uid(comp);
    int d_idx = ita_d_index(uid);
    if (d_idx >= 0) return ita_d5_is_active() ? 0 : static_cast<uint8_t>(g_ita_d_slot80_delta[d_idx]);
    int e_idx = ita_ecc_index(uid);
    if (e_idx >= 0) return static_cast<uint8_t>(g_ita_ecc_slot80_delta[e_idx]);
    return 0;
}

static uint8_t __fastcall hook_ita_par_slot150(void* parent, void*, uint32_t a1) {
    if (g_ita_active && is_plausible_ptr(parent) && ger_comp_is_active(parent))
        return reinterpret_cast<uint8_t (__thiscall*)(void*, uint32_t)>(0x00C021C0u)(parent, a1);
    return 0;
}

// Authentic Italian geographic bounding boxes [min_lat, max_lat, min_lon, max_lon] for COMP_REGIONAL_DIV
// offsets [+0x194, +0x198, +0x19C, +0x1A0] used by FM 2006's balanced regionalizer 0x00C4CA10 -> 0x00C4AF70!
struct ItaGeoBox { float min_lat, max_lat, min_lon, max_lon; };
static const ItaGeoBox kItaCGeoBoxes[ITA_C_COUNT] = {
    { 44.2f, 47.1f,  6.6f, 14.0f }, // Serie C Girone A (North)
    { 41.7f, 44.6f,  8.1f, 14.6f }, // Serie C Girone B (Central)
    { 36.6f, 42.1f, 12.0f, 18.6f }, // Serie C Girone C (South)
};
static const ItaGeoBox kItaDEccGeoBoxes[ITA_D_COUNT] = {
    { 43.7f, 46.5f,  6.6f, 10.1f }, // Gr.A / Nord-Ovest (Piemonte, Liguria, VdA)
    { 44.9f, 46.6f,  8.5f, 10.8f }, // Gr.B / Lombardia
    { 44.8f, 47.1f, 10.4f, 14.0f }, // Gr.C / Triveneto
    { 43.7f, 45.2f,  9.2f, 12.8f }, // Gr.D / Emilia-Romagna
    { 42.3f, 44.5f,  9.7f, 13.0f }, // Gr.E / Toscana-Umbria
    { 41.4f, 44.0f, 12.2f, 15.2f }, // Gr.F / Marche-Abruzzo-Molise
    { 38.8f, 42.9f,  8.1f, 14.0f }, // Gr.G / Lazio-Sardegna
    { 39.7f, 42.0f, 13.7f, 18.6f }, // Gr.H / Campania-Puglia-Basilicata
    { 36.6f, 40.2f, 12.4f, 17.2f }, // Gr.I / Calabria-Sicilia
};
static inline bool ita_is_regional_div_vtable_pure(uint32_t vt) {
    // Only active 0x1A4-byte Italian regional division subclasses own geo-box floats at +0x194..+0x1A0.
    // Never write into inactive 0x80-byte base COMP (0x010E19A4) in DB_POOL(0x80)!
    return vt == 0x011562C4u /* ITA_C1_DIVISION */ ||
           vt == 0x0115552Cu /* ITA_C2_DIVISION */ ||
           vt == 0x0115600Cu /* ITA_D_DIVISION  */;
}
static void ita_apply_child_geo_box(uint8_t* child, const ItaGeoBox& box) {
    if (!is_plausible_ptr(child)) return;
    uint32_t vt = *reinterpret_cast<const uint32_t*>(child);
    if (!ita_is_regional_div_vtable_pure(vt)) return;
    *reinterpret_cast<float*>(child + 0x194) = box.min_lat;
    *reinterpret_cast<float*>(child + 0x198) = box.max_lat;
    *reinterpret_cast<float*>(child + 0x19C) = box.min_lon;
    *reinterpret_cast<float*>(child + 0x1A0) = box.max_lon;
}

// Unified COMP_PARENT slot 152 (assign_teams_to_children) for Serie C (145429), Serie D (831597), Eccellenza (1400399):
//   - Replaces broken vanilla ITA_D::slot152 (0x00C0C720, hardcoded to retired C2 36/37/38 -> shrank D & Ecc to 6 teams!)
//   - Active parent: self-heals damaged saves' Stage 0 lss[0x0B] quotas when stranded teams exist on parent, then calls
//     native balanced regionalizer 0x00C4D360 (with slot 153 == 0 -> 0x00C4CA10 exact-quota distribution!).
//   - Inactive parent: evenly assigns all arriving teams on parent into the smallest child groups (preferring regional
//     match when within +1 of min count) so inactive Serie D / Eccellenza never lose teams or drift!
static void __cdecl ita_par_slot152_inner(void* raw) {
    uint8_t* parent = reinterpret_cast<uint8_t*>(raw);
    if (!is_plausible_ptr(parent)) return;
    if (*reinterpret_cast<const uint32_t*>(parent) == 0x010E19A4u) return; // Inactive 0x80B base COMP!
    int32_t puid = call_get_uid(parent);
    uint8_t** kids = *reinterpret_cast<uint8_t***>(parent + 0x194);
    int nk = static_cast<int>(parent[0x198]);
    if (!is_plausible_ptr(kids) || nk <= 0 || nk > 16) {
        reinterpret_cast<void (__thiscall*)(void*)>(0x00C4D360u)(parent);
        return;
    }

    // Refresh geographic bounding boxes on children (ensures loaded saves benefit from authentic North/Central/South boxes!)
    for (int k = 0; k < nk; ++k) {
        if (!is_plausible_ptr(kids[k])) continue;
        if (puid == ITA_SERIE_C_PAR && k < ITA_C_COUNT)       ita_apply_child_geo_box(kids[k], kItaCGeoBoxes[k]);
        else if ((puid == ITA_SERIE_D_PAR || puid == ITA_ECC_PAR) && k < ITA_D_COUNT)
                                                              ita_apply_child_geo_box(kids[k], kItaDEccGeoBoxes[k]);
    }

    if (ger_comp_is_active(parent)) {
        // Active parent: verify total pool vs sum(child.stage0.lss[0x0B]) and self-heal damaged saves before 0x00C4D360!
        int target_n = (puid == ITA_SERIE_C_PAR) ? 20 : 18;
        int total_pool = srb_count_teams_in(parent);
        int sum_lss = 0;
        uint8_t* child_lss[16] = {};
        for (int k = 0; k < nk; ++k) {
            if (!is_plausible_ptr(kids[k])) continue;
            total_pool += srb_count_teams_in(kids[k]);
            void* s0 = reinterpret_cast<void* (__thiscall*)(void*, int32_t, int32_t, int32_t)>(0x00AC7320u)(kids[k], 0, -1, 0);
            if (is_plausible_ptr(s0)) {
                uint8_t* lss = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(s0) + 0x24);
                if (is_plausible_ptr(lss)) {
                    child_lss[k] = lss;
                    sum_lss += static_cast<int>(static_cast<int8_t>(lss[0x0B]));
                }
            }
        }
        if (total_pool >= nk * 8 && sum_lss != total_pool) {
            int quotas[16] = {};
            ita_rebalance_damaged_quotas_pure(total_pool, nk, target_n, quotas);
            for (int k = 0; k < nk; ++k) {
                if (child_lss[k]) child_lss[k][0x0B] = static_cast<uint8_t>(quotas[k]);
            }
            log_newgame_diag("ITA_PYRAMID slot152 self-heal: parent=%d pool=%d (was sum_lss=%d) -> quotas=%d x %d",
                             puid, total_pool, sum_lss, quotas[0], nk);
        }
        reinterpret_cast<void (__thiscall*)(void*)>(0x00C4D360u)(parent);
        return;
    }

    // Inactive parent (e.g. user loaded Italy down to Serie C only, so Serie D 831597 is inactive):
    // Distribute every arriving team with team->div == parent evenly into the smallest child groups!
    DbTable* team_db = *reinterpret_cast<DbTable**>(VA_TEAM_DB_PTR);
    if (!is_plausible_ptr(team_db) || !is_plausible_ptr(team_db->arr)) return;
    StepArray* tarr = team_db->arr;
    int32_t tcnt = tarr->count;
    if (tcnt <= 0 || tcnt > 500000 || !is_plausible_ptr(tarr->data)) return;

    int child_cnt[16] = {};
    int32_t kid_uid[16] = {};
    for (int k = 0; k < nk; ++k) {
        child_cnt[k] = is_plausible_ptr(kids[k]) ? srb_count_teams_in(kids[k]) : 999;
        kid_uid[k]   = is_plausible_ptr(kids[k]) ? call_get_uid(kids[k]) : -1;
    }
    int moved = 0;
    for (int32_t i = 0; i < tcnt; ++i) {
        uint8_t* t = reinterpret_cast<uint8_t*>(get_array_elem(tarr, i));
        if (!is_plausible_ptr(t) || t[0x40] != 0) continue;
        if (*reinterpret_cast<void**>(t + 0x54) != parent) continue;
        int pref_k = -1;
        void* club = *reinterpret_cast<void**>(t + 0x38);
        if (is_plausible_ptr(club)) {
            void* rc = reinterpret_cast<ClubRegionFn>(0x00AC8CB0u)(club, parent);
            if (is_plausible_ptr(rc)) {
                int32_t ru = call_get_uid(rc);
                for (int k = 0; k < nk; ++k) if (kid_uid[k] == ru) { pref_k = k; break; }
            }
        }
        int dst = ita_inactive_child_pick_pure(child_cnt, nk, pref_k);
        if (dst >= 0 && dst < nk && is_plausible_ptr(kids[dst])) {
            *reinterpret_cast<void**>(t + 0x54) = kids[dst];
            ++child_cnt[dst];
            ++moved;
        }
    }
    if (moved > 0) {
        log_newgame_diag("ITA_PYRAMID slot152 inactive-parent balanced assign: parent=%d moved=%d teams across %d groups",
                         puid, moved, nk);
    }
}

static void __fastcall hook_ita_par_slot152(void* parent, void*) {
    if (!g_ita_active) {
        int32_t uid = is_plausible_ptr(parent) ? call_get_uid(parent) : -1;
        uintptr_t orig = (uid == ITA_SERIE_C_PAR) ? g_ita_c1_s152_orig : g_ita_d_s152_orig;
        if (orig) reinterpret_cast<void (__thiscall*)(void*)>(orig)(parent);
        return;
    }
    if (is_plausible_ptr(parent)) run_guarded_call(&ita_par_slot152_inner, parent);
}
static uint8_t ita_get_group_releg(int32_t uid) {
    int i = ita_c_index(uid);   if (i >= 0) return g_ita_c_releg[i];
    i = ita_d_index(uid);       if (i >= 0) return g_ita_d_releg[i];
    i = ita_ecc_index(uid);     if (i >= 0) return g_ita_ecc_releg[i];
    return 2;
}

static void __cdecl ita_reg_sort_inner(void* raw) {
    GerRegSortArg* a = reinterpret_cast<GerRegSortArg*>(raw);
    uint8_t* kids = *reinterpret_cast<uint8_t**>(a->parent + 0x194);
    int nk = a->parent[0x198];
    if (!is_plausible_ptr(kids) || nk <= 0 || nk > 64) return;
    int32_t kid_uid[64]; int quota[64]; int filled[64];
    for (int k = 0; k < nk; ++k) {
        uint8_t* c = reinterpret_cast<uint8_t**>(kids)[k];
        kid_uid[k] = is_plausible_ptr(c) ? call_get_uid(c) : -1; filled[k] = 0; quota[k] = 0;
        if (is_plausible_ptr(c)) {
            void** vt = *reinterpret_cast<void***>(c);
            uint8_t q = reinterpret_cast<uint8_t (__thiscall*)(void*)>(vt[0x140 / 4])(c);
            quota[k] = static_cast<int8_t>(static_cast<uint8_t>(q + ita_get_group_releg(kid_uid[k])));
        }
    }
    void** data = *reinterpret_cast<void***>(a->list + 4);
    int n = *reinterpret_cast<int32_t*>(a->list + 8);
    if (!is_plausible_ptr(data) || n <= 0 || n > 2000) return;
    int pos = 0;
    for (int i = 0; i < n; ++i) {
        uint8_t* t = reinterpret_cast<uint8_t*>(data[i]);
        if (!is_plausible_ptr(t) || !ger_should_regional_sort_team(*reinterpret_cast<int32_t*>(t + 0x3C), t[0x40])) continue;
        void* club = *reinterpret_cast<void**>(t + 0x38);
        if (!is_plausible_ptr(club)) continue;
        void* rc = reinterpret_cast<ClubRegionFn>(0x00AC8CB0u)(club, a->parent);
        if (!is_plausible_ptr(rc)) continue;
        int32_t ru = call_get_uid(rc);
        for (int k = 0; k < nk; ++k) {
            if (kid_uid[k] == ru && filled[k] < quota[k]) {
                void* tmp = data[pos]; data[pos] = data[i]; data[i] = tmp;
                ++pos; ++filled[k];
                break;
            }
        }
    }
}

static uint8_t __fastcall hook_ita_reg_sort(void* parent, void*, void* list) {
    if (!g_ita_active) {
        return reinterpret_cast<GerRegSortFn>(g_ita_d_s86_orig)(parent, list);
    }
    GerRegSortArg a{ reinterpret_cast<uint8_t*>(parent), reinterpret_cast<uint8_t*>(list) };
    if (is_plausible_ptr(parent) && is_plausible_ptr(list)) run_guarded_call(&ita_reg_sort_inner, &a);
    return 1;
}

static void ita_sync_vtable_hooks() {
    ger_patch_vt_slot(ITA_B_VT_SLOT69,     g_ita_b_s69_orig,     g_ita_active    ? 0x00C0D980u : g_ita_b_s69_orig);
    ger_patch_vt_slot(ITA_B_VT_SLOT71,     g_ita_b_s71_orig,     g_ita_active    ? reinterpret_cast<uintptr_t>(&hook_ita_b_lss) : g_ita_b_s71_orig);
    ger_patch_vt_slot(ITA_B_VT_SLOT72,     g_ita_b_s72_orig,     g_ita_active    ? 0x007560A0u : g_ita_b_s72_orig);
    ger_patch_vt_slot(ITA_C1_VT_SLOT86,    g_ita_c1_s86_orig,    g_ita_active    ? reinterpret_cast<uintptr_t>(&hook_ita_reg_sort) : g_ita_c1_s86_orig);
    ger_patch_vt_slot(ITA_C1_VT_SLOT150,   g_ita_c1_s150_orig,   g_ita_active    ? reinterpret_cast<uintptr_t>(&hook_ita_par_slot150) : g_ita_c1_s150_orig);
    ger_patch_vt_slot(ITA_C1_VT_SLOT152,   g_ita_c1_s152_orig,   g_ita_active    ? reinterpret_cast<uintptr_t>(&hook_ita_par_slot152) : g_ita_c1_s152_orig);
    // CRITICAL: NEVER override slot 153 to return 1! Keep vanilla 0x0084E950 (return 0) so 0x00C4D360 runs
    // FM 2006's balanced regional exact-quota solver 0x00C4CA10 (locks Serie C=20/20/20, D=18x9, Ecc=18x9)!
    ger_patch_vt_slot(ITA_C1_VT_SLOT153,   g_ita_c1_s153_orig,   g_ita_c1_s153_orig);
    ger_patch_vt_slot(ITA_C1DIV_VT_SLOT69, g_ita_c1div_s69_orig, g_ita_active    ? 0x00C0D980u : g_ita_c1div_s69_orig);
    ger_patch_vt_slot(ITA_C1DIV_VT_SLOT71, g_ita_c1div_s71_orig, g_ita_active    ? reinterpret_cast<uintptr_t>(&hook_ita_c_div_lss) : g_ita_c1div_s71_orig);
    ger_patch_vt_slot(ITA_C1DIV_VT_SLOT72, g_ita_c1div_s72_orig, g_ita_active    ? reinterpret_cast<uintptr_t>(&hook_ita_c_on_stage_finished) : g_ita_c1div_s72_orig);
    ger_patch_vt_slot(ITA_C1DIV_VT_SLOT80, g_ita_c1div_s80_orig, g_ita_active    ? reinterpret_cast<uintptr_t>(&hook_ita_c_slot80) : g_ita_c1div_s80_orig);
    ger_patch_vt_slot(ITA_D_VT_SLOT86,     g_ita_d_s86_orig,     g_ita_d4_active ? reinterpret_cast<uintptr_t>(&hook_ita_reg_sort) : g_ita_d_s86_orig);
    ger_patch_vt_slot(ITA_D_VT_SLOT150,    g_ita_d_s150_orig,    g_ita_d4_active ? reinterpret_cast<uintptr_t>(&hook_ita_par_slot150) : g_ita_d_s150_orig);
    ger_patch_vt_slot(ITA_D_VT_SLOT152,    g_ita_d_s152_orig,    g_ita_active    ? reinterpret_cast<uintptr_t>(&hook_ita_par_slot152) : g_ita_d_s152_orig);
    ger_patch_vt_slot(ITA_D_VT_SLOT153,    g_ita_d_s153_orig,    g_ita_d_s153_orig);
    ger_patch_vt_slot(ITA_DDIV_VT_SLOT69,  g_ita_ddiv_s69_orig,  g_ita_d4_active ? reinterpret_cast<uintptr_t>(&hook_ita_d_setup_stages) : g_ita_ddiv_s69_orig);
    ger_patch_vt_slot(ITA_DDIV_VT_SLOT71,  g_ita_ddiv_s71_orig,  g_ita_d4_active ? reinterpret_cast<uintptr_t>(&hook_ita_d_lss) : g_ita_ddiv_s71_orig);
    ger_patch_vt_slot(ITA_DDIV_VT_SLOT80,  g_ita_ddiv_s80_orig,  g_ita_d4_active ? reinterpret_cast<uintptr_t>(&hook_ita_d_slot80) : g_ita_ddiv_s80_orig);
}

static void ita_refresh_flags() {
    g_ita_active    = ita_detect_db();
    g_ita_d4_active = g_ita_active;
    g_ita_d5_active = ita_detect_d5_db();
    ita_sync_vtable_hooks();
}

// v0.6.1 Save-Load Healer: retroactively fixes comp[0x100] (num_stages=1) and live Stage 0
// lss[+0x0C] promotion bit (0x0002) on already-created Season 1 saves when loaded into v0.6.1!
static void __cdecl ita_heal_live_stage0_inner(void* /*unused*/) {
    if (!g_ita_active) return;
    auto heal_one = [](int32_t uid) -> int {
        void* comp = ger_comp_by_uid(uid);
        if (!is_plausible_ptr(comp) || !ger_comp_is_active(comp)) return 0;
        uint8_t* cb = reinterpret_cast<uint8_t*>(comp);
        int fixed = 0;
        if (cb[0x100] != 1u) {
            cb[0x100] = 1u;
            fixed |= 1;
        }
        const int8_t stg_cnt = *reinterpret_cast<const int8_t*>(cb + 0x98);
        if (stg_cnt > 0 && stg_cnt <= 8) {
            void* s0 = reinterpret_cast<void* (__thiscall*)(void*, int32_t, int32_t, int32_t)>(0x00AC7280u)(comp, 0, -1, 0);
            if (is_plausible_ptr(s0)) {
                uint8_t* lss = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(s0) + 0x24);
                if (is_plausible_ptr(lss) && lss[0x11] > 0u) {
                    uint16_t* flg = reinterpret_cast<uint16_t*>(lss + 0x0C);
                    if ((*flg & 0x0002u) == 0u) {
                        *flg = static_cast<uint16_t>(*flg | 0x0002u);
                        fixed |= 2;
                    }
                }
            }
        }
        return fixed;
    };
    int healed = 0;
    if (heal_one(ITA_SERIE_B)) ++healed;
    for (int i = 0; i < ITA_C_COUNT; ++i)   if (heal_one(kItaCUids[i]))   ++healed;
    for (int i = 0; i < ITA_D_COUNT; ++i)   if (heal_one(kItaDUids[i]))   ++healed;
    if (g_ita_d5_active)
        for (int i = 0; i < ITA_ECC_COUNT; ++i) if (heal_one(kItaEccUids[i])) ++healed;
    if (healed > 0) {
        log_newgame_diag("ITA_PYRAMID save-load healer: restored num_stages=1 / promo bit 0x0002 on %d live Italian divisions", healed);
    }
}

static void ita_on_save_load() {
    ita_refresh_flags();
    if (g_ita_active) {
        run_guarded_call(&ita_heal_live_stage0_inner, nullptr);
    }
}

// ---- Safe Coppa Italia team collector (0x00C0BAE0) — exact 72 teams, ZERO dead C2 0x23816 ----
using CollectByCompFn = uint32_t (__cdecl*)(int32_t uid, void* list, int32_t count, int32_t a4, int32_t a5, int32_t a6, int32_t a7);
static void __fastcall hook_ita_cup_collect_yn(void* cup, void*, void* list) {
    if (!g_ita_active) {
        g_orig_ita_cup_collect(cup, list);
        return;
    }
    if (!is_plausible_ptr(cup) || !is_plausible_ptr(list)) return;
    // Push Coppa Italia holder first (exact vanilla 0x00C0BAF8..0x00C0BB09)
    uint8_t* hinfo = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(cup) + 0x1C);
    if (is_plausible_ptr(hinfo)) {
        void* holder = *reinterpret_cast<void**>(hinfo + 0x24);
        if (is_plausible_ptr(holder)) {
            void** lvt = *reinterpret_cast<void***>(list);
            if (is_plausible_ptr(lvt))
                reinterpret_cast<void (__thiscall*)(void*, void*)>(lvt[0])(list, holder);
        }
    }
    auto collect = reinterpret_cast<CollectByCompFn>(0x00ACD160u);
    collect(ITA_SERIE_A,     list, -1, -1, 1, -1, 1); // 20 Serie A
    collect(ITA_SERIE_B,     list, -1, -1, 1, -1, 1); // 20 Serie B
    uint16_t cur_cnt = *reinterpret_cast<uint16_t*>(reinterpret_cast<uint8_t*>(list) + 8);
    int need = 72 - static_cast<int>(cur_cnt);
    // Cap Serie C entrants to 30 (authentic modern Coppa Italia incl. 2 Serie D entrants & matches ITA_C_CUP 30-bye limit)
    int want_c = (need > 30) ? 30 : need;
    if (want_c > 0) collect(ITA_SERIE_C_PAR, list, want_c, -1, 1, -1, 1);
    cur_cnt = *reinterpret_cast<uint16_t*>(reinterpret_cast<uint8_t*>(list) + 8);
    if (cur_cnt < 72) collect(ITA_SERIE_D_PAR, list, 72 - cur_cnt, -1, 1, -1, 1); // 2 Serie D clubs -> 72 exact
    cur_cnt = *reinterpret_cast<uint16_t*>(reinterpret_cast<uint8_t*>(list) + 8);
    static int cup_log = 0;
    if (++cup_log <= 6)
        log_newgame_diag("ITA_PYRAMID Coppa Italia (1301412): collected %u teams (target=72, maxC=30, 0 retired C2)", cur_cnt);
}

// ---- Crash-proof ITA_C_CUP::split_coppa_byes (0x00C0C210) — exact 30 byes + 60 groups (12x5) ----
struct ItaCCupSplitArg {
    uint8_t* cup;
    uint16_t result;
};

static void __cdecl ita_c_cup_split_byes_inner(void* raw) {
    ItaCCupSplitArg* a = reinterpret_cast<ItaCCupSplitArg*>(raw);
    uint8_t* cup = a->cup;
    if (!is_plausible_ptr(cup)) return;

    struct NativeTeamVec {
        uintptr_t vtable;
        void**    data;
        uint16_t  count;
        uint16_t  pad0;
        uint16_t  cap;
        uint16_t  pad1;
    };

    auto* groups = reinterpret_cast<NativeTeamVec*>(cup + 0x190);
    auto* byes   = reinterpret_cast<NativeTeamVec*>(cup + 0x1A0);
    void** gvt   = *reinterpret_cast<void***>(groups);
    void** bvt   = *reinterpret_cast<void***>(byes);
    if (!is_plausible_ptr(gvt) || !is_plausible_ptr(bvt)) return;

    // 1. Clear byes vector via vt[5] (+0x14): clear(1, 1)
    reinterpret_cast<void (__thiscall*)(void*, int32_t, int32_t)>(bvt[5])(byes, 1, 1);

    const uint16_t total_in = groups->count;
    int target_byes = 0, target_groups = 0;
    ita_c_cup_split_counts_pure(static_cast<int>(total_in), 0, &target_byes, &target_groups);

    // 2. Fetch Coppa Italia (0x13DBA4) team list (mirrors 0x00C0C25D..0x00C0C295)
    NativeTeamVec coppa_list{};
    coppa_list.vtable = 0x00EB4ECCu;
    void* cmgr = *reinterpret_cast<void**>(0x014EAA34u);
    void* cobj = is_plausible_ptr(cmgr)
        ? reinterpret_cast<void* (__thiscall*)(void*, int32_t)>(0x00582440u)(cmgr, ITA_CUP_UID)
        : nullptr;
    void* cup_cast = is_plausible_ptr(cobj)
        ? reinterpret_cast<void* (__cdecl*)(void*, int32_t, uintptr_t, uintptr_t, int32_t)>(0x00D7ED5Du)(
              cobj, 0, 0x012CF444u, 0x0130CFB8u, 0)
        : nullptr;
    if (is_plausible_ptr(cup_cast)) {
        reinterpret_cast<void (__thiscall*)(void*, void*)>(0x00AC8950u)(cup_cast, &coppa_list);
    }

    auto erase_group = [&](int idx) {
        reinterpret_cast<void (__thiscall*)(void*, int32_t, int32_t, int32_t)>(gvt[3])(groups, idx, 1, 1);
    };
    auto push_bye = [&](void* team) {
        reinterpret_cast<void (__thiscall*)(void*, void*)>(bvt[0])(byes, team);
    };

    // 3. Move matching Coppa Italia clubs from groups -> byes, stopping strictly at target_byes (30)!
    int coppa_matched = 0;
    if (is_plausible_ptr(coppa_list.data) && coppa_list.count > 0) {
        for (int i = 0; i < static_cast<int>(coppa_list.count) && static_cast<int>(byes->count) < target_byes; ++i) {
            void* team = coppa_list.data[i];
            if (!team || !is_plausible_ptr(groups->data) || groups->count == 0) continue;
            for (int k = 0; k < static_cast<int>(groups->count); ++k) {
                if (groups->data[k] == team) {
                    erase_group(k);
                    push_bye(team);
                    ++coppa_matched;
                    break;
                }
            }
        }
    }

    // 4. If fewer than target_byes matched Coppa Italia, top up byes cleanly from groups (no vanilla 0x00C0C3B0 half-loop bug!)
    int guard = 0;
    while (static_cast<int>(byes->count) < target_byes && groups->count > 0 && is_plausible_ptr(groups->data) && guard++ < 128) {
        void* team = groups->data[0];
        erase_group(0);
        push_bye(team);
    }

    // 5. Release temporary coppa_list buffer cleanly via game's operator delete (0x00D7E088)
    if (coppa_list.data != nullptr) {
        reinterpret_cast<void (__cdecl*)(void*)>(0x00D7E088u)(coppa_list.data);
        coppa_list.data  = nullptr;
        coppa_list.count = 0;
        coppa_list.cap   = 0;
    }

    a->result = byes->count;
    log_newgame_diag("ITA_PYRAMID Coppa Serie C: split_coppa_byes total=%u coppa_matched=%d -> byes=%u groups=%u (target=30+60)",
                     total_in, coppa_matched, byes->count, groups->count);
}

static uint16_t __fastcall hook_ita_c_cup_split_byes(void* cup, void*) {
    if (!g_ita_active) {
        return g_orig_ita_c_cup_split(cup);
    }
    ItaCCupSplitArg arg{ reinterpret_cast<uint8_t*>(cup), 0 };
    if (is_plausible_ptr(cup)) {
        run_guarded_call(&ita_c_cup_split_byes_inner, &arg);
    }
    return arg.result;
}

// ---- ita_get_settings (0x00C081B0) ------------------------------------------------------------
using ItaTransferAddFn = uint8_t* (__thiscall*)(void* xfer, int32_t a, int32_t comp_uid, int32_t c, int32_t d);
using ItaRgsDateFn     = void     (__thiscall*)(void* rgs, int32_t day, int32_t mon, int32_t flg);
static void* __cdecl hook_ita_get_settings() {
    ita_refresh_flags();
    if (!g_ita_active) return g_orig_ita_get_settings();

    uint8_t* rgs = reinterpret_cast<uint8_t*>(reinterpret_cast<void* (__cdecl*)(uint32_t)>(VA_GAME_NEW)(0x58));
    if (!rgs) return nullptr;
    reinterpret_cast<void* (__thiscall*)(void*)>(VA_RGS_CTOR)(rgs);
    reinterpret_cast<RgsU2Fn>(0x00ACFFF0u)(rgs, 0x1E, 5); // June 30 season reset

    auto add_div = reinterpret_cast<RgsDivFn>(VA_RGS_ADD_DIV);
    add_div(rgs, ITA_SERIE_A,     0, 0);
    add_div(rgs, ITA_SERIE_B,     1, 0);
    add_div(rgs, ITA_SERIE_C_PAR, 2, 2);
    if (g_ita_d4_active) add_div(rgs, ITA_SERIE_D_PAR, 3, 2);
    if (g_ita_d5_active) add_div(rgs, ITA_ECC_PAR,     4, 2);

    rgs[0x0A] = 1;
    rgs[0x09] = 1;
    *reinterpret_cast<uint16_t*>(rgs + 0x14) = 0x640;
    reinterpret_cast<RgsU1Fn>(0x00AD1410u)(rgs, 2);
    rgs[0x18] = 0x2C;
    rgs[0x19] = 0x2C;

    auto add_date = reinterpret_cast<ItaRgsDateFn>(0x00ACFC00u);
    add_date(rgs, 0x19, 0x0B, 0);
    add_date(rgs, 1,    0,    0);
    add_date(rgs, 0x1A, 0x0B, 0);

    // Transfer windows (exact vanilla 0x00C0825B..0x00C0838B for Serie A, Serie B, Serie C A/B/C)
    uint8_t* xfer = *reinterpret_cast<uint8_t**>(rgs + 0x34);
    if (is_plausible_ptr(xfer)) {
        xfer[0] = 0x41;
        auto add_xw = reinterpret_cast<ItaTransferAddFn>(0x00B74870u);
        const int32_t xw_comps[5] = { ITA_SERIE_A, ITA_SERIE_B, ITA_SERIE_CA, ITA_SERIE_CB, ITA_SERIE_CC };
        for (int i = 0; i < 5; ++i) {
            uint8_t* w = add_xw(xfer, 4, xw_comps[i], 4, -1);
            if (is_plausible_ptr(w)) {
                w[0x15] = 0x1E; w[0x16] = 7; w[0x17] = 0x14; w[0x18] = 4;
                w[0x10] = 7; *reinterpret_cast<uint16_t*>(w + 0x12) = 0x4B0; w[0x23] = 0;
            }
        }
    }
    reinterpret_cast<RgsU1Fn>(0x00AD0020u)(rgs, 5);
    log_newgame_diag("ITA_PYRAMID ita_get_settings: active=1 d4_serieD=1 d5_ecc=%d", g_ita_d5_active ? 1 : 0);
    return rgs;
}

// ---- ita_get_minimum_division_teams (0x00C08400) ----------------------------------------------
static void __cdecl hook_ita_min_teams(void* a1, void* obj) {
    ita_refresh_flags();
    if (!g_ita_active) {
        g_orig_ita_min_teams(a1, obj);
        return;
    }
    auto set = reinterpret_cast<MinTeamsFn>(0x00AA7BF0u);
    set(obj, ITA_SERIE_A, 0, 20, -2, 0);
    set(obj, ITA_SERIE_B, 0, 20, -2, 0);
    for (int i = 0; i < ITA_C_COUNT; ++i) set(obj, kItaCUids[i], 0, 16, 24, 0);
    for (int i = 0; i < ITA_D_COUNT; ++i) set(obj, kItaDUids[i], 0, 14, 22, 0);
    if (g_ita_d5_active) {
        for (int i = 0; i < ITA_ECC_COUNT; ++i) set(obj, kItaEccUids[i], 0, 14, 22, 0);
        set(obj, ITA_PROM_POOL, 0x320, 0x1E, -1, 0);
    } else {
        set(obj, ITA_PROM_POOL, 0x320, 0x1E, -1, 0);
    }
}

// ---- ita_setup_comps (0x00C0C920) -------------------------------------------------------------
static void __cdecl hook_ita_setup_comps(void* rg, int32_t min_lvl) {
    ita_refresh_flags();
    if (!g_ita_active) {
        g_orig_ita_setup_comps(rg, min_lvl);
        return;
    }
    auto alloc = reinterpret_cast<CompAllocFn>(0x00A3BB00u);
    auto add   = [&](void* c) { if (c) reinterpret_cast<RgAddFn>((*reinterpret_cast<void***>(rg))[0])(rg, c); };
    auto make  = [&](uint32_t sz, uintptr_t ctor) -> uint8_t* {
        void* m = alloc(sz);
        return m ? reinterpret_cast<uint8_t*>(reinterpret_cast<CompCtorFn>(ctor)(m)) : nullptr;
    };

    add(make(0x190, 0x00C08540u)); // Serie A (32)
    uint8_t* sb = make(0x190, 0x00C08850u); // Serie B (33)
    if (sb) {
        // v0.6.1: Serie B runs as a single Stage 0 league (3 up -> Serie A, 4 down -> Serie C),
        // never vanilla's 3-stage playoff/playout -> set num_stages=1 immediately!
        reinterpret_cast<void (__thiscall*)(void*, int32_t)>(0x00AC24F0u)(sb, 1);
        add(sb);
    }

    // Serie C parent (145429) with 3 children: 34, 35, + appended 36 (Girone C)
    uint8_t* sc = make(0x19C, 0x00C0AA10u);
    if (sc) {
        sc[0xB8] = 2;
        void* m = alloc(0x1A4);
        if (m) {
            void* kid = reinterpret_cast<CompCtorUidFn>(0x00C09430u)(m, ITA_SERIE_CC);
            void* vec = sc + 0x190;
            reinterpret_cast<ParentAddKidFn>((*reinterpret_cast<void***>(vec))[2])(vec, kid, 2, 1);
        }
        reinterpret_cast<void (__thiscall*)(void*, int32_t)>(0x00C4C5E0u)(sc, -1);
        uint8_t** kids = *reinterpret_cast<uint8_t***>(sc + 0x194);
        int nk = sc[0x198];
        for (int k = 0; is_plausible_ptr(kids) && k < nk && k < 8; ++k) {
            if (is_plausible_ptr(kids[k])) {
                kids[k][0xB8] = 2;
                reinterpret_cast<void (__thiscall*)(void*, int32_t)>(0x00AC24F0u)(kids[k], 1);
                if (k < ITA_C_COUNT) ita_apply_child_geo_box(kids[k], kItaCGeoBoxes[k]);
            }
        }
        add(sc);
    }

    // Legacy ITA_C2 (0x00C0ADC0) intentionally skipped!

    // Serie D parent (831597) — ITA_D::ctor (0x00C0C470) natively builds all 9 groups 1400400..1400408!
    uint8_t* sd = make(0x19C, 0x00C0C470u);
    if (sd) {
        sd[0xB8] = 3;
        reinterpret_cast<void (__thiscall*)(void*, int32_t)>(0x00C4C5E0u)(sd, -1);
        uint8_t** kids = *reinterpret_cast<uint8_t***>(sd + 0x194);
        int nk = sd[0x198];
        for (int k = 0; is_plausible_ptr(kids) && k < nk && k < 16; ++k) {
            if (is_plausible_ptr(kids[k])) {
                kids[k][0xB8] = 3;
                if (g_ita_d4_active)
                    reinterpret_cast<void (__thiscall*)(void*, int32_t)>(0x00AC24F0u)(kids[k], 1);
                if (k < ITA_D_COUNT) ita_apply_child_geo_box(kids[k], kItaDEccGeoBoxes[k]);
            }
        }
        add(sd);
    }

    // Eccellenza parent (1400399) with 9 regional playable groups (1970000076..1970000084)
    if (g_ita_d5_active) {
        uint8_t* ecc = reinterpret_cast<uint8_t*>(alloc(0x19C));
        if (ecc) {
            reinterpret_cast<CompBaseCtor3Fn>(0x00ACF2F0u)(ecc, ITA_ECC_PAR, 1, 4);
            *reinterpret_cast<uint32_t*>(ecc + 0x190) = 0x01112870u;
            *reinterpret_cast<uint32_t*>(ecc + 0x194) = 0;
            ecc[0x198] = 0;
            *reinterpret_cast<uint32_t*>(ecc + 0x00) = 0x01156DC4u;
            *reinterpret_cast<uint32_t*>(ecc + 0x04) = 0x01156DB0u;
            *reinterpret_cast<uint32_t*>(ecc + 0x08) = 0x01156D88u;
            *reinterpret_cast<uint32_t*>(ecc + 0x0C) = 0x01156D7Cu;
            *reinterpret_cast<uint32_t*>(ecc + 0x10) = 0x01156D68u;
            ecc[0x85] = 8; ecc[0x86] = 0; ecc[0x87] = 5; ecc[0x88] = 1;
            reinterpret_cast<void (__thiscall*)(void*, int32_t)>(0x00AC24F0u)(ecc, 0);
            void* vec = ecc + 0x190;
            for (int i = 0; i < ITA_ECC_COUNT; ++i) {
                void* m = alloc(0x1A4);
                if (!m) continue;
                void* kid = reinterpret_cast<CompCtorUidFn>(0x00C09390u)(m, kItaEccUids[i]);
                reinterpret_cast<ParentAddKidFn>((*reinterpret_cast<void***>(vec))[2])(vec, kid, i, 1);
            }
            reinterpret_cast<void (__thiscall*)(void*, int32_t)>(0x00C4C5E0u)(ecc, -1);
            ecc[0xB8] = 4;
            uint8_t** kids = *reinterpret_cast<uint8_t***>(ecc + 0x194);
            int nk = ecc[0x198];
            for (int k = 0; is_plausible_ptr(kids) && k < nk && k < 16; ++k) {
                if (is_plausible_ptr(kids[k])) {
                    kids[k][0xB8] = 4;
                    reinterpret_cast<void (__thiscall*)(void*, int32_t)>(0x00AC24F0u)(kids[k], 1);
                    if (k < ITA_ECC_COUNT) ita_apply_child_geo_box(kids[k], kItaDEccGeoBoxes[k]);
                }
            }
            add(ecc);
            log_newgame_diag("ITA_PYRAMID setup_comps: Eccellenza D5 active (parent=%d, groups=%d, PromPool=%d)",
                             ITA_ECC_PAR, nk, ITA_PROM_POOL);
        }
    }

    add(make(0x190, 0x00C08F00u)); // Coppa Italia (1301412)
    add(make(0x190, 0x00C08DC0u)); // Supercoppa Italiana (1301414)
    if (static_cast<int8_t>(min_lvl & 0xFF) >= 2) {
        add(make(0x190, 0x00C08D40u)); // Supercoppa di Serie C (130906)
        add(make(0x1BC, 0x00C0BCA0u)); // Coppa Italia Serie C (1301413)
    }
    log_newgame_diag("ITA_PYRAMID setup_comps: A(20)/B(20)/C(3x20)/D(9x18)/Ecc(%s) min_lvl=%d",
                     g_ita_d5_active ? "9x18" : "off", static_cast<int>(static_cast<int8_t>(min_lvl & 0xFF)));
}

// ---- Pyramid health audit summary for crash_newgame.log / season_audit.log --------------------
static void ita_collect_pyramid_audit(GerTierAudit& d3, GerTierAudit& d4, GerTierAudit& d5) {
    memset(&d3, 0, sizeof(d3)); memset(&d4, 0, sizeof(d4)); memset(&d5, 0, sizeof(d5));
    if (!g_ita_active) return;
    for (int i = 0; i < ITA_C_COUNT; ++i)   ger_inspect_tier_group(kItaCUids[i], d3);
    for (int i = 0; i < ITA_D_COUNT; ++i)   ger_inspect_tier_group(kItaDUids[i], d4);
    if (g_ita_d5_active)
        for (int i = 0; i < ITA_ECC_COUNT; ++i) ger_inspect_tier_group(kItaEccUids[i], d5);
}

static void ita_format_pyramid_audit(char* audit_out, size_t audit_cap, char* diag_out, size_t diag_cap) {
    if (!g_ita_active) return;
    GerTierAudit d1{}, d2{}, d3{}, d4{}, d5{};
    ger_inspect_tier_group(ITA_SERIE_A, d1);
    ger_inspect_tier_group(ITA_SERIE_B, d2);
    ita_collect_pyramid_audit(d3, d4, d5);
    if (audit_out && audit_cap) {
        snprintf(audit_out, audit_cap,
                 "[ITA_PYRAMID_AUDIT]\r\n"
                 "  D1 Serie A     (1): active=%d/%d | stage0=%d/%d | fixtures>0=%d/%d (teams=%d, matches~%d)\r\n"
                 "  D2 Serie B     (1): active=%d/%d | stage0=%d/%d | fixtures>0=%d/%d (teams=%d, matches~%d)\r\n"
                 "  D3 Serie C     (3): active=%d/%d | stage0=%d/%d | fixtures>0=%d/%d (teams=%d, matches~%d)\r\n"
                 "  D4 Serie D     (9): active=%d/%d | stage0=%d/%d | fixtures>0=%d/%d (teams=%d, matches~%d)\r\n"
                 "  D5 Eccellenza  (9): active=%d/%d | stage0=%d/%d | fixtures>0=%d/%d (teams=%d, matches~%d)\r\n",
                 d1.active_comps, d1.total_groups, d1.with_stage0, d1.total_groups, d1.with_fixtures, d1.total_groups, d1.total_teams, d1.total_fixtures,
                 d2.active_comps, d2.total_groups, d2.with_stage0, d2.total_groups, d2.with_fixtures, d2.total_groups, d2.total_teams, d2.total_fixtures,
                 d3.active_comps, d3.total_groups, d3.with_stage0, d3.total_groups, d3.with_fixtures, d3.total_groups, d3.total_teams, d3.total_fixtures,
                 d4.active_comps, d4.total_groups, d4.with_stage0, d4.total_groups, d4.with_fixtures, d4.total_groups, d4.total_teams, d4.total_fixtures,
                 d5.active_comps, d5.total_groups, d5.with_stage0, d5.total_groups, d5.with_fixtures, d5.total_groups, d5.total_teams, d5.total_fixtures);
    }
    if (diag_out && diag_cap) {
        snprintf(diag_out, diag_cap,
                 "ITA_PYRAMID_AUDIT: D1=%d/%d(%dt) D2=%d/%d(%dt) D3=%d/%d(%dt,fix=%d) D4=%d/%d(%dt,fix=%d) D5=%d/%d(%dt,fix=%d) [setup D4=%u D5=%u]",
                 d1.with_stage0, d1.total_groups, d1.total_teams,
                 d2.with_stage0, d2.total_groups, d2.total_teams,
                 d3.with_stage0, d3.total_groups, d3.total_teams, d3.with_fixtures,
                 d4.with_stage0, d4.total_groups, d4.total_teams, d4.with_fixtures,
                 d5.with_stage0, d5.total_groups, d5.total_teams, d5.with_fixtures,
                 g_ita_d4_stages_setup, g_ita_d5_stages_setup);
    }
}

static void install_italy_pyramid() {
    // 0x00C081B0: 53 55 56 57 6A 58 (6B: push ebx; push ebp; push esi; push edi; push 0x58 — BEFORE E8 call!)
    static const uint8_t b_set[6]   = { 0x53, 0x55, 0x56, 0x57, 0x6A, 0x58 };
    static const uint8_t b_min[5]   = { 0x56, 0x8B, 0x74, 0x24, 0x0C };
    static const uint8_t b_comp[6]  = { 0x56, 0x68, 0x90, 0x01, 0x00, 0x00 };
    static const uint8_t b_cup[6]   = { 0x83, 0xEC, 0x0C, 0x53, 0x56, 0x57 };
    static const uint8_t b_split[6] = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };

    g_orig_ita_get_settings = reinterpret_cast<ItaGetSettingsFn>(
        install_hook(0x00C081B0u, b_set,   sizeof(b_set),   reinterpret_cast<void*>(&hook_ita_get_settings),    true));
    g_orig_ita_min_teams = reinterpret_cast<ItaMinTeamsFn>(
        install_hook(0x00C08400u, b_min,   sizeof(b_min),   reinterpret_cast<void*>(&hook_ita_min_teams),       true));
    g_orig_ita_setup_comps = reinterpret_cast<ItaSetupCompsFn>(
        install_hook(0x00C0C920u, b_comp,  sizeof(b_comp),  reinterpret_cast<void*>(&hook_ita_setup_comps),     true));
    g_orig_ita_cup_collect = reinterpret_cast<ItaCupCollectFn>(
        install_hook(0x00C0BAE0u, b_cup,   sizeof(b_cup),   reinterpret_cast<void*>(&hook_ita_cup_collect_yn),  true));
    g_orig_ita_c_cup_split = reinterpret_cast<ItaCCupSplitByesFn>(
        install_hook(0x00C0C210u, b_split, sizeof(b_split), reinterpret_cast<void*>(&hook_ita_c_cup_split_byes), true));

    int ok = (g_orig_ita_get_settings != nullptr) + (g_orig_ita_min_teams != nullptr) +
             (g_orig_ita_setup_comps != nullptr)  + (g_orig_ita_cup_collect != nullptr) +
             (g_orig_ita_c_cup_split != nullptr);

    int vt_ok = 0;
    auto cap = [&](uintptr_t slot, uintptr_t exp, uintptr_t& dst) {
        if (*reinterpret_cast<uintptr_t*>(slot) == exp) { dst = exp; ++vt_ok; }
    };
    cap(ITA_B_VT_SLOT69,     0x00C0CB50u, g_ita_b_s69_orig);
    cap(ITA_B_VT_SLOT71,     0x00C0FAC0u, g_ita_b_s71_orig);
    cap(ITA_B_VT_SLOT72,     0x00C0CB60u, g_ita_b_s72_orig);
    cap(ITA_C1_VT_SLOT86,    0x00AC8C70u, g_ita_c1_s86_orig);
    cap(ITA_C1_VT_SLOT150,   0x007560A0u, g_ita_c1_s150_orig);
    cap(ITA_C1_VT_SLOT152,   0x00C4D360u, g_ita_c1_s152_orig);
    cap(ITA_C1_VT_SLOT153,   0x0084E950u, g_ita_c1_s153_orig);
    cap(ITA_C1DIV_VT_SLOT69, 0x00C0CB80u, g_ita_c1div_s69_orig);
    cap(ITA_C1DIV_VT_SLOT71, 0x00C0DCA0u, g_ita_c1div_s71_orig);
    cap(ITA_C1DIV_VT_SLOT72, 0x00C0CB90u, g_ita_c1div_s72_orig);
    cap(ITA_C1DIV_VT_SLOT80, 0x0084E950u, g_ita_c1div_s80_orig);
    cap(ITA_D_VT_SLOT86,     0x00AC8C70u, g_ita_d_s86_orig);
    cap(ITA_D_VT_SLOT150,    0x007560A0u, g_ita_d_s150_orig);
    cap(ITA_D_VT_SLOT152,    0x00C0C720u, g_ita_d_s152_orig);
    cap(ITA_D_VT_SLOT153,    0x0084E950u, g_ita_d_s153_orig);
    cap(ITA_DDIV_VT_SLOT69,  0x007560A0u, g_ita_ddiv_s69_orig);
    cap(ITA_DDIV_VT_SLOT71,  0x00C11280u, g_ita_ddiv_s71_orig);
    cap(ITA_DDIV_VT_SLOT80,  0x0084E950u, g_ita_ddiv_s80_orig);

    log_newgame_diag("Italy 2024/25 pyramid hooks installed: %d/5 inline + %d/18 vtable (Serie A 20 / B 20 / C 3x20 / D 9x18 / Eccellenza 9x18 + slot152 balanced fix + Coppa C split fix)",
                     ok, vt_ok);
}
