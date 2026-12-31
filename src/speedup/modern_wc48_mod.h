// =============================================================================
// Phase 2 (Module 26): FIFA World Cup 48 (12 Groups x 4 + 8 Best 3rd -> R32)
//                      + Multi-Host 2026 (USA/MEX/CAN), 2030 (ESP/POR/MAR), 2034+
// =============================================================================
// Transforms WC_WORLD_CUP (UID 1301385) cleanly at runtime using FM 2006's
// native GROUP_STAGE (12 groups x 4 = 48 teams, 72 matches) + CUP_STAGE
// (32-team 5-round knockout: R32 -> R16 -> QF -> SF -> 3rd Place / Final = 32
// matches -> exact 104-match tournament in 39 days, Jun 11 .. Jul 19!).
//
// Features:
//   * Reuses Phase 1 MultiHostManager & BestThirdRanker cleanly.
//   * Exact FIFA 48-team confederation quota allocation (UEFA 16, CAF 9+1,
//     AFC 8+1, CONMEBOL 6+1, CONCACAF 6+2, OFC 1+1 + 6->2 Intercontinental PO
//     = exact 48 teams on every cycle, deducting auto-hosts from their own
//     confederation: WC 2026 = -3 CONCACAF, WC 2030 = -2 UEFA / -1 CAF!).
//   * Exact Hall-guaranteed 0-rematch Round of 32 bracket solver verified across
//     ALL C(12, 8) = 495 third-placed group combinations!
//   * Controlled by [ModernFormats] wc48=1 / env FM2006_NO_WC48=1.
// =============================================================================
#pragma once

#include "modern_formats_common.h"

// Verified WC_WORLD_CUP & confederation qualifier addresses
static constexpr uintptr_t VA_WC48_VTBL              = 0x0115F85Cu;
static constexpr uintptr_t VA_WC48_VT_SLOT72         = VA_WC48_VTBL + 72u * 4u; // orig 0x007560A0 (stub)
static constexpr uintptr_t VA_WC48_PICK_TEAMS        = 0x00C42E20u; // 6B: 55 8B EC 83 E4 F8
static constexpr uintptr_t VA_WC48_STG1_PLACEHOLDER  = 0x00C42660u; // 7B: 6A FF 68 93 B4 DF 00
static constexpr uintptr_t VA_WC48_SLOT71            = 0x00C45460u; // 8B: 6A FF 64 A1 00 00 00 00
static constexpr uintptr_t VA_WC48_SLOT108           = 0x00C3EE60u; // 6B: 8B 44 24 0C 33 D2
static constexpr uintptr_t VA_WC48_SA_SLOT71         = 0x00C45080u; // WC_SOUTH_AMERICA::slot71
static constexpr uintptr_t VA_WC48_OFC_SLOT71        = 0x00C44D20u; // WC_OCEANIA::slot71 (8B: 6A FF 64 A1 00 00 00 00)
static constexpr uintptr_t VA_WC48_ASIA_SLOT71       = 0x00C43640u; // WC_ASIA::slot71 (7B: 6A FF 68 20 B6 DF 00)
static constexpr uintptr_t VA_WC48_ASIA_STG2_NGRP    = 0x00C43A8Au; // 4B: C6 46 08 02 (mov byte ptr [esi+8], 2)
static constexpr uintptr_t VA_WC48_ASIA_INTERCONF    = 0x00C429E0u; // WC_ASIA::start_interconf_po (7B: 6A FF 68 C3 B4 DF 00)
static constexpr uintptr_t VA_WC48_SAM_IPO_VS_NAM    = 0x00C42120u; // WC_SOUTH_AMERICA::setup_ipo_vs_concacaf (7B: 6A FF 68 5B B3 DF 00)
static constexpr uintptr_t VA_WC48_OFC_IPO_VS_SAM    = 0x00C41DE0u; // WC_OCEANIA::setup_ipo_vs_sam (7B: 6A FF 68 C3 B4 DF 00)
static constexpr uintptr_t VA_WC48_COMP_GET_CUP      = 0x00AC73D0u; // void* __thiscall(comp, u8 stg, u8 prev) ret 0x8
static constexpr uintptr_t VA_WC48_CAF_SLOT71        = 0x00C45B50u; // WC_AFRICA::slot71 (8B: 6A FF 64 A1 00 00 00 00)
static constexpr uintptr_t VA_WC48_EUR_S2_CNT_A      = 0x00C44B63u; // 2B: B0 06 (mov al, 6)
static constexpr uintptr_t VA_WC48_EUR_S2_CNT_B      = 0x00C44B6Cu; // 4B: 8D 44 00 06 (lea eax, [eax+eax+6])
static constexpr uintptr_t VA_WC48_CONCACAF_STAGE0   = 0x00C40FF0u; // 7B: 6A FF 68 13 B4 DF 00
static constexpr uintptr_t VA_WC48_CONCACAF_SLOT71   = 0x00C43FE0u; // 7B: 6A FF 68 A1 B6 DF 00
static constexpr uintptr_t VA_WC48_CONCACAF_GET_PO   = 0x00C41810u; // 7B: 6A FF 68 30 B4 DF 00 (WC_CONCACAF::get_po_team)
static constexpr uintptr_t VA_WC48_CS_SET_DRAW_YMD   = 0x00B3B550u; // (hhmm, day, mon0, yr, spread) ret 0x14
static constexpr uintptr_t VA_WC48_CS_SET_PRIZE      = 0x00B3BA80u; // (win, draw, lose) ret 0xC
static constexpr uintptr_t VA_WC48_CS_ADD_PAIRING    = 0x00B40B80u; // (match_idx, home_prev, away_prev) ret 0xC
static constexpr uintptr_t VA_WC48_CSS_ADD_ADVANCE   = 0x00B45500u; // (rid, is_loser, cond*) ret 0xC
static constexpr uintptr_t VA_WC48_CSS_ADD_QUAL_DEST = 0x00B45640u; // (rid, is_loser, comp_uid, a3, a4) ret 0x14
static constexpr uintptr_t VA_WC48_LSS_ADD_QUAL_DEST = 0x00B10110u; // (slot, comp_uid, a2, a3) ret 0x10
static constexpr uintptr_t VA_WC48_COMP_GET_LEAGUE   = 0x00AC7320u; // void* __thiscall(comp, u8 stg, i32 sub, u8 prev) ret 0xC
static constexpr uintptr_t VA_WC48_LS_COLLECT_QUAL   = 0x00B18D50u; // void __thiscall(ls, cond*, vec*, i32 lim) ret 0xC
static constexpr uintptr_t VA_WC48_TEAM_REP_CMP      = 0x00A1D0A0u; // __cdecl int(const void*, const void*)
static constexpr uintptr_t VA_WC48_CRT_QSORT         = 0x00D7E7C0u; // __cdecl void(void*, size_t, size_t, cmp)

// Verified WC Qualifier Competition UIDs in FM 2006 DB (audited directly from lang_db.dat & server_db.dat!)
static constexpr int32_t MF_UID_WC_QUAL_OFC          = 100100; // FIFA World Cup Qualification - OFC
static constexpr int32_t MF_UID_WC_QUAL_NAM          = 100101; // FIFA World Cup Qualification - CONCACAF
static constexpr int32_t MF_UID_WC_QUAL_ASI          = 100102; // FIFA World Cup Qualification - AFC
static constexpr int32_t MF_UID_WC_QUAL_SAM          = 100103; // FIFA World Cup Qualification - CONMEBOL
static constexpr int32_t MF_UID_WC_QUAL_AFR          = 100104; // FIFA World Cup Qualification - CAF
static constexpr int32_t MF_UID_WC_QUAL_EUR          = 100105; // FIFA World Cup Qualification - UEFA
static constexpr uintptr_t VA_WC48_GROUP_STAGE_VT    = 0x011228C4u; // GROUP_STAGE primary vtable
static constexpr uintptr_t VA_WC48_LEAGUE_STAGE_VT   = 0x01117F84u; // LEAGUE_STAGE primary vtable
static constexpr uintptr_t VA_WC48_CUP_STAGE_VT      = 0x01111D84u; // CUP_STAGE primary vtable

// =============================================================================
// 1. Pure FIFA World Cup 48 Confederation Quotas & Intercontinental 6->2 PO
// =============================================================================
struct Wc48QuotaPlan {
    int auto_hosts;
    int direct_uefa;      // Base 16 - auto_uefa
    int direct_caf;       // Base  9 - auto_caf
    int direct_afc;       // Base  8 - auto_afc
    int direct_conmebol;  // Base  6 - auto_conmebol
    int direct_concacaf;  // Base  6 - auto_concacaf
    int direct_ofc;       // Base  1 - auto_ofc
    int ipo_entrants_caf; // 1
    int ipo_entrants_afc; // 1
    int ipo_entrants_sam; // 1
    int ipo_entrants_nam; // 2 (or 1 if CONCACAF hosts <= 0 + host bonus)
    int ipo_entrants_ofc; // 1
    int ipo_winners;      // 2
    int total_finals;     // ALWAYS 48!
};

static inline Wc48QuotaPlan wc48_compute_quotas(const MultiHostCycle& cyc) {
    Wc48QuotaPlan q{};
    q.auto_hosts = cyc.auto_qual_count;

    int h_uefa = mh_count_auto_hosts_in_cont(cyc, MF_CONT_UEFA);
    int h_caf  = mh_count_auto_hosts_in_cont(cyc, MF_CONT_CAF);
    int h_afc  = mh_count_auto_hosts_in_cont(cyc, MF_CONT_AFC);
    int h_sam  = mh_count_auto_hosts_in_cont(cyc, MF_CONT_CONMEBOL);
    int h_nam  = mh_count_auto_hosts_in_cont(cyc, MF_CONT_CONCACAF);
    int h_ofc  = mh_count_auto_hosts_in_cont(cyc, MF_CONT_OFC);

    q.direct_uefa     = (16 - h_uefa > 0) ? (16 - h_uefa) : 0;
    q.direct_caf      = ( 9 - h_caf  > 0) ? ( 9 - h_caf)  : 0;
    q.direct_afc      = ( 8 - h_afc  > 0) ? ( 8 - h_afc)  : 0;
    q.direct_conmebol = ( 6 - h_sam  > 0) ? ( 6 - h_sam)  : 0;
    q.direct_concacaf = ( 6 - h_nam  > 0) ? ( 6 - h_nam)  : 0;
    q.direct_ofc      = ( 1 - h_ofc  > 0) ? ( 1 - h_ofc)  : 0;

    q.ipo_entrants_caf = 1;
    q.ipo_entrants_afc = 1;
    q.ipo_entrants_sam = 1;
    q.ipo_entrants_nam = 2;
    q.ipo_entrants_ofc = 1;
    q.ipo_winners      = 2;

    q.total_finals = q.auto_hosts + q.direct_uefa + q.direct_caf + q.direct_afc +
                     q.direct_conmebol + q.direct_concacaf + q.direct_ofc + q.ipo_winners;
    // Safety rebalance if an exotic custom host bid exceeds a confed's base slot (e.g. 2 OFC hosts)
    while (q.total_finals > 48 && q.direct_uefa > 12) { q.direct_uefa--; q.total_finals--; }
    while (q.total_finals < 48) { q.direct_uefa++; q.total_finals++; }
    return q;
}

// =============================================================================
// 1b. Pure Confederation Qualifier Planners (v0.5.12 — Exact WC-48 Parity)
//     Used by BOTH live slot71 hooks AND multi-cycle offline/x86 harnesses!
// =============================================================================
struct Wc48UefaQualPlan {
    int n_groups;       // 9 (hosts != 1) or 8 (hosts == 1)
    int auto_hosts;     // UEFA auto-qualified WC hosts
    int target_quals;   // 16 - auto_hosts
    int direct_winners; // == n_groups (all group winners go direct)
    int direct_ru;      // Best runners-up qualifying directly (Stage 1 lss[0x11])
    int po_teams;       // Runners-up entering Stage 2 playoff (Stage 1 lss[0x12] & Stage 2 css->n_teams)
    int po_winners;     // po_teams / 2 (ONLY actual playoff winners advance; ALL losers eliminated!)
    bool valid;
};

static inline Wc48UefaQualPlan wc48_plan_uefa_qual(int n_groups, int auto_uefa) {
    Wc48UefaQualPlan p{};
    p.n_groups       = (n_groups == 8) ? 8 : 9;
    p.auto_hosts     = (auto_uefa < 0) ? 0 : ((auto_uefa > 4) ? 4 : auto_uefa);
    p.target_quals   = 16 - p.auto_hosts;
    p.direct_winners = p.n_groups;
    int rem          = p.target_quals - p.direct_winners;
    if (rem <= 0) {
        p.direct_ru  = 0;
        p.po_teams   = 0;
        p.po_winners = 0;
        p.valid      = (p.direct_winners == p.target_quals);
        return p;
    }
    // Maximize realistic playoff ties (up to 3 ties = 6 teams) while fitting strictly within n_groups runners-up:
    //   direct_ru + po_teams <= n_groups  AND  direct_ru + po_teams/2 == rem
    //   => po_teams/2 <= n_groups - rem  => po_teams <= 2 * (n_groups - rem)
    int max_po_pairs = p.n_groups - rem;
    if (max_po_pairs < 0) max_po_pairs = 0;
    if (max_po_pairs > 3) max_po_pairs = 3;
    if (max_po_pairs > rem) max_po_pairs = rem;
    p.po_winners = max_po_pairs;
    p.po_teams   = max_po_pairs * 2;
    p.direct_ru  = rem - p.po_winners;
    p.valid      = (p.direct_ru >= 0 &&
                    (p.direct_ru + p.po_teams) <= p.n_groups &&
                    (p.direct_winners + p.direct_ru + p.po_winners) == p.target_quals);
    return p;
}

struct Wc48CafQualPlan {
    int n_groups;       // 5 (hosts=0), 4 (hosts=1 or 3), 6 (hosts=2)
    int direct_caf;     // 9 - auto_caf
    int direct_per_grp; // lss[0x11] per group (1 or 2)
    int best_ru_direct; // GS_SETTINGS::add_best_placed count for direct Q status (0..4)
    int total_marked_q; // n_groups * direct_per_grp + best_ru_direct == direct_caf!
    bool valid;
};

static inline Wc48CafQualPlan wc48_plan_caf_qual(int n_groups, int direct_caf) {
    Wc48CafQualPlan p{};
    p.n_groups   = (n_groups > 0 && n_groups <= 8) ? n_groups : 5;
    p.direct_caf = (direct_caf > 0 && direct_caf <= 12) ? direct_caf : 9;
    p.direct_per_grp = p.direct_caf / p.n_groups;
    if (p.direct_per_grp < 1) p.direct_per_grp = 1;
    if (p.direct_per_grp > 2) p.direct_per_grp = 2;
    p.best_ru_direct = p.direct_caf - (p.n_groups * p.direct_per_grp);
    if (p.best_ru_direct < 0) p.best_ru_direct = 0;
    if (p.best_ru_direct > p.n_groups) p.best_ru_direct = p.n_groups;
    p.total_marked_q = p.n_groups * p.direct_per_grp + p.best_ru_direct;
    p.valid          = (p.total_marked_q == p.direct_caf);
    return p;
}

struct Wc48AfcStage2Plan {
    int n_groups;        // 4 (upgraded WC-48 4x4 = 16 teams)
    int direct_afc;      // 8 (hosts=0) or 7 (hosts=1)
    int direct_per_grp;  // lss[0x11]: 2 (when direct_afc=8) or 1 (when direct_afc=7)
    int best_ru_direct;  // add_best_placed direct count: 0 (when direct_afc=8) or 3 (when direct_afc=7)
    int best_po_count;   // add_best_placed playoff count: ALWAYS 2 (feeds Stage 3 2-team AFC Playoff -> 1 IPO!)
    int best_po_rank_arg;// 1 (3rd place when lss[0x11]=2) or 2 (3rd place when lss[0x11]=1)
    bool valid;
};

static inline Wc48AfcStage2Plan wc48_plan_afc_stage2(int direct_afc) {
    Wc48AfcStage2Plan p{};
    p.n_groups   = 4;
    p.direct_afc = (direct_afc > 0 && direct_afc <= 8) ? direct_afc : 8;
    if (p.direct_afc >= 8) {
        p.direct_per_grp   = 2;
        p.best_ru_direct   = 0;
        p.best_po_count    = 2;
        p.best_po_rank_arg = 1; // next rank after top-2 = 3rd place
    } else {
        p.direct_per_grp   = 1;
        p.best_ru_direct   = p.direct_afc - 4; // 3 best runners-up when direct_afc == 7 (2034 KSA host)
        if (p.best_ru_direct < 0) p.best_ru_direct = 0;
        if (p.best_ru_direct > 4) p.best_ru_direct = 4;
        p.best_po_count    = 2;
        p.best_po_rank_arg = 2; // 2 best 3rd-place teams -> Stage 3 AFC PO -> winner to IPO, loser eliminated!
    }
    p.valid = ((p.n_groups * p.direct_per_grp + p.best_ru_direct) == p.direct_afc && p.best_po_count == 2);
    return p;
}

// Pure 48-team pot seeding & confederation-balanced 12x4 FIFA World Cup group draw:
//   * 4 Pots of 12 (all auto-hosts in Pot 1, rest sorted by live FIFA Ranking / TEAM rep descending!)
//   * Each group (A..L) gets 1 team from Pot 1, 1 from Pot 2, 1 from Pot 3, 1 from Pot 4
//   * Enforces FIFA confederation separation: max 2 UEFA per group, max 1 CAF/AFC/CONMEBOL/CONCACAF/OFC per group!
//   * Outputs row-major 48-team array [G0_0..G0_3, G1_0..G1_3, ..., G11_0..G11_3] matching vanilla WC_WORLD_CUP!
struct Wc48FinalistEntry {
    void*   team;
    int32_t team_uid;
    int32_t nat_uid;
    int32_t cont_uid;   // 1..6 (MF_CONT_CAF..MF_CONT_CONMEBOL)
    int     fifa_score; // Higher = stronger (FIFA pts*10 + team_rep)
    bool    is_host;
};

static inline bool wc48_pot_assign_dfs(int idx, const int32_t pot_cont[12], const int order[12],
                                       uint8_t grp_used[12], int grp_cont_cnt[12][7],
                                       int uefa_rem_later_pots, int uefa_rem_this_pot,
                                       int out_grp_for_item[12], int& steps_left,
                                       bool enforce_min_uefa) {
    if (idx == 12) return true;
    if (--steps_left <= 0) return false;

    if (enforce_min_uefa) {
        int zero_uefa_groups = 0;
        for (int g = 0; g < 12; ++g) {
            if (grp_cont_cnt[g][MF_CONT_UEFA] == 0) ++zero_uefa_groups;
        }
        if (zero_uefa_groups > uefa_rem_this_pot + uefa_rem_later_pots) return false;
    }

    int item = order[idx];
    int32_t cu = pot_cont[item];
    int cap = (cu == MF_CONT_UEFA) ? 2 : 1;
    int next_uefa_this = uefa_rem_this_pot - ((cu == MF_CONT_UEFA) ? 1 : 0);

    int cand_g[12];
    int n_cand = 0;
    int start_g = (item * 5 + idx * 3) % 12;
    if (cu == MF_CONT_UEFA && enforce_min_uefa) {
        for (int pass = 0; pass < 2; ++pass) {
            for (int k = 0; k < 12; ++k) {
                int g = (start_g + k) % 12;
                if (grp_used[g]) continue;
                int cur_u = grp_cont_cnt[g][MF_CONT_UEFA];
                if (cur_u >= 2) continue;
                if ((pass == 0 && cur_u == 0) || (pass == 1 && cur_u == 1)) {
                    cand_g[n_cand++] = g;
                }
            }
        }
    } else {
        for (int k = 0; k < 12; ++k) {
            int g = (start_g + k) % 12;
            if (grp_used[g]) continue;
            if (cu >= 1 && cu <= 6 && grp_cont_cnt[g][cu] >= cap) continue;
            cand_g[n_cand++] = g;
        }
    }

    for (int ci = 0; ci < n_cand; ++ci) {
        int g = cand_g[ci];
        grp_used[g] = 1u;
        if (cu >= 1 && cu <= 6) grp_cont_cnt[g][cu]++;
        out_grp_for_item[item] = g;
        if (wc48_pot_assign_dfs(idx + 1, pot_cont, order, grp_used, grp_cont_cnt,
                                uefa_rem_later_pots, next_uefa_this,
                                out_grp_for_item, steps_left, enforce_min_uefa)) {
            return true;
        }
        if (cu >= 1 && cu <= 6) grp_cont_cnt[g][cu]--;
        grp_used[g] = 0u;
    }
    return false;
}

static inline void wc48_audit_draw_12x4_pure(const Wc48FinalistEntry drawn48[48],
                                             int* out_confed_viol,
                                             int* out_uefa_bad_groups,
                                             int* out_host_collisions,
                                             int* out_dupes) {
    int total_uefa = 0;
    for (int i = 0; i < 48; ++i) {
        if (drawn48[i].cont_uid == MF_CONT_UEFA) ++total_uefa;
    }
    int confed_viol = 0, uefa_bad = 0, host_col = 0, dupes = 0;
    for (int i = 0; i < 48; ++i) {
        for (int j = i + 1; j < 48; ++j) {
            if (drawn48[i].team_uid != 0 && drawn48[i].team_uid == drawn48[j].team_uid) ++dupes;
        }
    }
    for (int g = 0; g < 12; ++g) {
        int gc[7] = {};
        int hosts_in_g = 0;
        for (int k = 0; k < 4; ++k) {
            const auto& e = drawn48[g * 4 + k];
            if (e.cont_uid >= 1 && e.cont_uid <= 6) gc[e.cont_uid]++;
            if (e.is_host) ++hosts_in_g;
        }
        if (hosts_in_g > 1) host_col += (hosts_in_g - 1);
        for (int cu = 1; cu <= 6; ++cu) {
            int cap = (cu == MF_CONT_UEFA) ? 2 : 1;
            if (gc[cu] > cap) confed_viol += (gc[cu] - cap);
        }
        if (total_uefa >= 12 && (gc[MF_CONT_UEFA] < 1 || gc[MF_CONT_UEFA] > 2)) {
            ++uefa_bad;
        }
    }
    if (out_confed_viol)     *out_confed_viol     = confed_viol;
    if (out_uefa_bad_groups) *out_uefa_bad_groups = uefa_bad;
    if (out_host_collisions) *out_host_collisions = host_col;
    if (out_dupes)           *out_dupes           = dupes;
}

static inline int wc48_draw_groups_12x4_pure(const Wc48FinalistEntry in48[48],
                                             uint32_t seed,
                                             Wc48FinalistEntry out_row_major[48],
                                             uint8_t out_pots_sorted[48] = nullptr) {
    // 1. Sort all 48 finalists: Hosts first (into Pot 1), then strictly descending by fifa_score!
    Wc48FinalistEntry sorted[48];
    memcpy(sorted, in48, sizeof(sorted));
    for (int i = 1; i < 48; ++i) {
        Wc48FinalistEntry key = sorted[i];
        int j = i - 1;
        while (j >= 0) {
            bool key_better = false;
            if (key.is_host != sorted[j].is_host) key_better = key.is_host;
            else if (key.fifa_score != sorted[j].fifa_score) key_better = (key.fifa_score > sorted[j].fifa_score);
            else key_better = (key.team_uid < sorted[j].team_uid);
            if (!key_better) break;
            sorted[j + 1] = sorted[j];
            --j;
        }
        sorted[j + 1] = key;
    }

    if (out_pots_sorted) {
        for (int i = 0; i < 48; ++i) out_pots_sorted[i] = static_cast<uint8_t>((i / 12) + 1);
    }

    int total_uefa = 0;
    int pot_uefa[4] = {};
    for (int i = 0; i < 48; ++i) {
        if (sorted[i].cont_uid == MF_CONT_UEFA) {
            ++total_uefa;
            pot_uefa[i / 12]++;
        }
    }
    const bool enforce_min_uefa = (total_uefa >= 12);

    // 2. Assign Pot 1..4 into 12 groups respecting ALL FIFA confederation rules:
    //    - Hosts in Pot 1 strictly in distinct groups (A, B, C...)
    //    - Max 1 per group for AFC, CAF, CONCACAF, CONMEBOL, OFC
    //    - Min 1 and Max 2 UEFA per group (when total_uefa >= 12 -> 4x2 + 8x1 = 16!)
    uint32_t rng = seed ? seed : 0x20264801u;
    auto next_rng = [&]() -> uint32_t {
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        return rng;
    };

    Wc48FinalistEntry best_groups[12][4]{};
    int best_viol = 999;

    auto count_viol_fn = [&](const int gc[12][7]) -> int {
        int v = 0;
        for (int g = 0; g < 12; ++g) {
            for (int cu = 1; cu <= 6; ++cu) {
                int cap = (cu == MF_CONT_UEFA) ? 2 : 1;
                if (gc[g][cu] > cap) v += (gc[g][cu] - cap);
            }
            if (enforce_min_uefa && gc[g][MF_CONT_UEFA] == 0) {
                v += 1;
            }
        }
        return v;
    };

    for (int attempt = 0; attempt < 240 && best_viol > 0; ++attempt) {
        Wc48FinalistEntry grp[12][4]{};
        int grp_cont[12][7] = {};

        int p1_perm[12];
        for (int i = 0; i < 12; ++i) p1_perm[i] = i;
        int n_hosts = 0;
        while (n_hosts < 12 && sorted[n_hosts].is_host) ++n_hosts;
        for (int i = 11; i > n_hosts; --i) {
            int j = n_hosts + static_cast<int>(next_rng() % static_cast<uint32_t>(i - n_hosts + 1));
            int t = p1_perm[i]; p1_perm[i] = p1_perm[j]; p1_perm[j] = t;
        }
        for (int g = 0; g < 12; ++g) {
            const auto& e = sorted[p1_perm[g]];
            grp[g][0] = e;
            if (e.cont_uid >= 1 && e.cont_uid <= 6) grp_cont[g][e.cont_uid]++;
        }

        for (int p = 1; p < 4; ++p) {
            int32_t pcont[12];
            int order[12];
            int uefa_later = 0;
            for (int q = p + 1; q < 4; ++q) uefa_later += pot_uefa[q];
            for (int i = 0; i < 12; ++i) {
                pcont[i] = sorted[p * 12 + i].cont_uid;
                order[i] = i;
            }
            for (int i = 11; i > 0; --i) {
                int j = static_cast<int>(next_rng() % static_cast<uint32_t>(i + 1));
                int t = order[i]; order[i] = order[j]; order[j] = t;
            }
            for (int a = 0; a < 11; ++a) {
                for (int b = a + 1; b < 12; ++b) {
                    bool ua = (pcont[order[a]] == MF_CONT_UEFA);
                    bool ub = (pcont[order[b]] == MF_CONT_UEFA);
                    if (ua && !ub) { int t = order[a]; order[a] = order[b]; order[b] = t; }
                }
            }

            uint8_t used_g[12] = {};
            int assign_g[12] = {};
            int steps = 24000;
            if (!wc48_pot_assign_dfs(0, pcont, order, used_g, grp_cont,
                                     uefa_later, pot_uefa[p], assign_g, steps, enforce_min_uefa)) {
                memset(used_g, 0, sizeof(used_g));
                for (int k = 0; k < 12; ++k) {
                    int it = order[k];
                    int32_t cu = pcont[it];
                    int cap = (cu == MF_CONT_UEFA) ? 2 : 1;
                    int bg = -1, bpen = 9999;
                    for (int g = 0; g < 12; ++g) {
                        if (used_g[g]) continue;
                        int pen = (cu >= 1 && cu <= 6 && grp_cont[g][cu] >= cap) ? (100 * (grp_cont[g][cu] - cap + 1)) : 0;
                        if (cu == MF_CONT_UEFA && enforce_min_uefa && grp_cont[g][MF_CONT_UEFA] > 0) pen += 10;
                        if (pen < bpen) { bpen = pen; bg = g; }
                    }
                    if (bg < 0) bg = 0;
                    used_g[bg] = 1u;
                    assign_g[it] = bg;
                    if (cu >= 1 && cu <= 6) grp_cont[bg][cu]++;
                }
            }
            for (int i = 0; i < 12; ++i) {
                grp[assign_g[i]][p] = sorted[p * 12 + i];
            }
        }

        int viol = count_viol_fn(grp_cont);
        if (viol > 0) {
            bool improved = true;
            for (int iter = 0; iter < 96 && viol > 0 && improved; ++iter) {
                improved = false;
                for (int p = 0; p < 4 && viol > 0; ++p) {
                    int g_start = (p == 0) ? n_hosts : 0;
                    for (int g1 = g_start; g1 < 12 && viol > 0; ++g1) {
                        int32_t c1 = grp[g1][p].cont_uid;
                        for (int g2 = g1 + 1; g2 < 12 && viol > 0; ++g2) {
                            int32_t c2 = grp[g2][p].cont_uid;
                            if (c1 == c2) continue;
                            if (c1 >= 1 && c1 <= 6) grp_cont[g1][c1]--;
                            if (c2 >= 1 && c2 <= 6) grp_cont[g2][c2]--;
                            if (c2 >= 1 && c2 <= 6) grp_cont[g1][c2]++;
                            if (c1 >= 1 && c1 <= 6) grp_cont[g2][c1]++;
                            int nv = count_viol_fn(grp_cont);
                            if (nv < viol) {
                                Wc48FinalistEntry tmp = grp[g1][p];
                                grp[g1][p] = grp[g2][p];
                                grp[g2][p] = tmp;
                                viol = nv;
                                improved = true;
                                break;
                            } else {
                                if (c1 >= 1 && c1 <= 6) grp_cont[g2][c1]--;
                                if (c2 >= 1 && c2 <= 6) grp_cont[g1][c2]--;
                                if (c2 >= 1 && c2 <= 6) grp_cont[g2][c2]++;
                                if (c1 >= 1 && c1 <= 6) grp_cont[g1][c1]++;
                            }
                        }
                    }
                }
            }
        }

        if (viol < best_viol) {
            best_viol = viol;
            memcpy(best_groups, grp, sizeof(grp));
            if (viol == 0) break;
        }
    }

    for (int g = 0; g < 12; ++g) {
        for (int p = 0; p < 4; ++p) {
            out_row_major[g * 4 + p] = best_groups[g][p];
        }
    }
    return best_viol;
}

// Pure WC-48 schedule metadata (shared by runtime slot71, season_audit & unit tests!)
// v0.4.1.5 Fix (Task [3]): Dynamic per-cycle Gregorian calendar anchored on Sunday Final
// (July 16..22), Saturday 3rd Place Playoff, >= 3-day gap between Group Stage MD3 end and R32,
// and exact 5-day spacing between group matchdays & KO rounds across ALL cycles (2026, 2030, 2034, 2038+)!
struct Wc48KoRoundSpec {
    uint8_t  rid;
    uint8_t  prev_rid;
    uint8_t  from_losers;
    uint16_t n_teams;
    uint16_t n_matches;
    uint16_t new_teams;
    uint8_t  day;
    uint8_t  month0; // 5=Jun, 6=Jul
    uint16_t hhmm;
};

// 2026 baseline table (Sun Jul 19 Final, Sat Jul 18 3rd Place, Wed Jun 24 MD3 end -> Sat Jun 27..Wed Jul 1 R32 across 5 matchdays!)
static const Wc48KoRoundSpec kWc48KoRounds[6] = {
    { 0x06u,           0x00u,           0u, 32u, 16u, 32u, 27u, 5u, 1500u }, // R32 (Sat Jun 27 .. Wed Jul 1: 5 matchdays, 3+3+4+3+3, +3d after GS end!)
    { MF_STAGE_ID_R16, 0x06u,           0u, 16u,  8u,  0u,  4u, 6u, 1500u }, // R16 (Sat Jul 4 .. Mon Jul 6: 3 matchdays, 3+3+2, +3..7d rest!)
    { 0x11u,           MF_STAGE_ID_R16, 0u,  8u,  4u,  0u,  9u, 6u, 1700u }, // QF  (Thu Jul 9 .. Fri Jul 10: 2 matchdays, 2+2, +3..5d rest!)
    { 0x12u,           0x11u,           0u,  4u,  2u,  0u, 14u, 6u, 2000u }, // SF  (Tue Jul 14 .. Wed Jul 15: 2 matchdays, 1+1, +4..5d rest!)
    { 0x13u,           0x12u,           1u,  2u,  1u,  0u, 18u, 6u, 1800u }, // 3rd Place (Sat Jul 18, +3..4d)
    { 0x14u,           0x12u,           0u,  2u,  1u,  0u, 19u, 6u, 2000u }, // Final (Sun Jul 19, +4..5d after SF!)
};

// Native FM 2006 per-match slot descriptor (packed into CS_BUILDER + 0x58 vector, read by CUP_STAGE::create_fixture @ 0x00B44DB1):
//   byte[0] = venue_type (6..15 host neutral stadiums)
//   byte[1] = signed int8 day_offset from round base date (0..4)
//   word[2] = kickoff hhmm (e.g. 1500, 1700, 1900, 2100)
struct Wc48KoMatchSlot {
    uint8_t  venue_type;
    int8_t   day_offset;
    uint16_t hhmm;
};

static inline uint32_t wc48_pack_match_slot_pure(const Wc48KoMatchSlot& s) {
    return static_cast<uint32_t>(s.venue_type) |
           (static_cast<uint32_t>(static_cast<uint8_t>(s.day_offset)) << 8) |
           (static_cast<uint32_t>(s.hhmm) << 16);
}

// Pure multi-day KO match slot generator (v0.6.1):
//   * R32 (r=0, 16 matches): spread across 5 matchdays [day_offset 0,1,2,3,4] -> 3+3+4+3+3 matches/day!
//   * R16 (r=1,  8 matches): spread across 2 matchdays [day_offset 0,1]       -> 4+4 matches/day!
//   * QF  (r=2,  4 matches): spread across 2 matchdays [day_offset 0,1]       -> 2+2 matches/day!
//   * SF  (r=3,  2 matches): spread across 2 matchdays [day_offset 0,1]       -> 1+1 match/day!
//   * 3rd / Final (r=4,5):   single matchday [day_offset 0].
static inline int wc48_get_ko_round_match_slots_pure(int round_idx, Wc48KoMatchSlot out_slots[16]) {
    if (!out_slots || round_idx < 0 || round_idx >= 6) return 0;
    if (round_idx == 0) {
        // 16 R32 matches across 5 consecutive days: Day0(3), Day1(3), Day2(4), Day3(3), Day4(3)
        static const int8_t   kR32Days[16]  = { 0,0,0, 1,1,1, 2,2,2,2, 3,3,3, 4,4,4 };
        static const uint16_t kR32Times[16] = {
            1500, 1800, 2100,
            1500, 1800, 2100,
            1400, 1700, 1930, 2130,
            1500, 1800, 2100,
            1500, 1800, 2100
        };
        for (int m = 0; m < 16; ++m) {
            out_slots[m].venue_type = static_cast<uint8_t>(6u + (m % 10));
            out_slots[m].day_offset = kR32Days[m];
            out_slots[m].hhmm       = kR32Times[m];
        }
        return 16;
    }
    if (round_idx == 1) {
        // 8 R16 matches across 3 consecutive days: Day0(3), Day1(3), Day2(2) — max 3 matches/day, >=3d rest before QF!
        static const int8_t   kR16Days[8]  = { 0,0,0, 1,1,1, 2,2 };
        static const uint16_t kR16Times[8] = { 1500, 1800, 2100, 1500, 1800, 2100, 1700, 2030 };
        for (int m = 0; m < 8; ++m) {
            out_slots[m].venue_type = static_cast<uint8_t>(6u + (m % 8));
            out_slots[m].day_offset = kR16Days[m];
            out_slots[m].hhmm       = kR16Times[m];
        }
        return 8;
    }
    if (round_idx == 2) {
        static const int8_t   kQfDays[4]  = { 0,0, 1,1 };
        static const uint16_t kQfTimes[4] = { 1700, 2030, 1700, 2030 };
        for (int m = 0; m < 4; ++m) {
            out_slots[m].venue_type = static_cast<uint8_t>(6u + m);
            out_slots[m].day_offset = kQfDays[m];
            out_slots[m].hhmm       = kQfTimes[m];
        }
        return 4;
    }
    if (round_idx == 3) {
        static const int8_t   kSfDays[2]  = { 0, 1 };
        static const uint16_t kSfTimes[2] = { 2000, 2000 };
        for (int m = 0; m < 2; ++m) {
            out_slots[m].venue_type = static_cast<uint8_t>(6u + m);
            out_slots[m].day_offset = kSfDays[m];
            out_slots[m].hhmm       = kSfTimes[m];
        }
        return 2;
    }
    out_slots[0].venue_type = (round_idx == 5) ? 6u : 7u;
    out_slots[0].day_offset = 0;
    out_slots[0].hhmm       = kWc48KoRounds[round_idx].hhmm;
    return 1;
}

static inline int wc48_date_to_day_num(uint8_t month0, uint8_t day) {
    // month0: 5=June (30 days), 6=July (31 days)
    return (month0 == 5u) ? static_cast<int>(day) : (30 + static_cast<int>(day));
}

static inline void wc48_day_num_to_date(int dnum, uint8_t& out_mon0, uint8_t& out_day) {
    if (dnum <= 30) {
        out_mon0 = 5u; // June
        out_day  = static_cast<uint8_t>(dnum < 1 ? 1 : dnum);
    } else {
        out_mon0 = 6u; // July
        int jd = dnum - 30;
        out_day = static_cast<uint8_t>(jd > 31 ? 31 : jd);
    }
}

// 2026 baseline Group Stage matchdays (Sun Jun 7 .. Wed Jun 24: 2 groups/day = 4 matches/day across 6 waves, exact 6d rest per group!)
static const uint8_t kWc48GsMdDays[12][3] = {
    {  7, 13, 19 }, {  7, 13, 19 },
    {  8, 14, 20 }, {  8, 14, 20 },
    {  9, 15, 21 }, {  9, 15, 21 },
    { 10, 16, 22 }, { 10, 16, 22 },
    { 11, 17, 23 }, { 11, 17, 23 },
    { 12, 18, 24 }, { 12, 18, 24 },
};

struct Wc48CycleCalendar {
    uint16_t        year;
    uint8_t         gs_day[12][3];
    uint8_t         gs_mon0[12][3];
    Wc48KoRoundSpec ko[6];
    int             gs_md3_start_dnum;
    int             gs_md3_end_dnum;
    int             r32_dnum;
    int             r32_end_dnum;
    int             r32_distinct_days;
    int             gap_md3_to_r32;
    int             third_dow_sun0; // MUST be 6 (Saturday)
    int             final_dow_sun0; // MUST be 0 (Sunday)
};

// Pure dynamic Gregorian WC-48 calendar generator for ANY tournament year (2026, 2030, 2034, 2038+):
//   * Final          = unique Sunday in July 16..22 (F)
//   * 3rd Place      = Saturday (F - 1)
//   * Semi-Finals    = Tue..Wed (F - 5 .. F - 4, 2 matchdays: 1+1)  [+3..5d before 3rd/Final]
//   * Quarter-Finals = Thu..Fri (F - 10 .. F - 9, 2 matchdays: 2+2) [+5d before SF]
//   * Round of 16    = Sun..Mon (F - 14 .. F - 13, 2 matchdays: 4+4)[+4d before QF]
//   * Round of 32    = Sat..Wed (F - 22 .. F - 18, 5 matchdays: 3+3+4+3+3=16) [+4..8d before R16]
//   * GS MD3 end     = Wed      (F - 25, Groups A..L MD3 on F-28..F-25) [+3d exact rest gap to R32 start!]
//   * 12 Groups MD1/2/3 spread cleanly across [F-38 .. F-25] with exact 5-day rest per group!
static inline void wc48_build_cycle_calendar_pure(uint16_t yr, Wc48CycleCalendar* out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->year = yr;
    uint8_t fin_jul = mf_wc48_final_jul_day(yr);
    int f_num = 30 + static_cast<int>(fin_jul); // e.g., 2026->49(Jul 19), 2030->51(Jul 21), 2034->46(Jul 16)

    static const int kKoOffsets[6] = { -22, -15, -10, -5, -1, 0 };
    for (int r = 0; r < 6; ++r) {
        out->ko[r] = kWc48KoRounds[r];
        wc48_day_num_to_date(f_num + kKoOffsets[r], out->ko[r].month0, out->ko[r].day);
    }

    int gs_end = f_num - 25; // Wednesday, exact 3 days before Saturday R32 kickoff!
    for (int g = 0; g < 12; ++g) {
        int wave = g / 2; // 0..5 (2 groups/day = 4 matches/day, 0 days > 4 matches, exact 6d rest per group!)
        int md3 = gs_end - (5 - wave);
        int md2 = md3 - 6;
        int md1 = md2 - 6;
        wc48_day_num_to_date(md1, out->gs_mon0[g][0], out->gs_day[g][0]);
        wc48_day_num_to_date(md2, out->gs_mon0[g][1], out->gs_day[g][1]);
        wc48_day_num_to_date(md3, out->gs_mon0[g][2], out->gs_day[g][2]);
    }

    Wc48KoMatchSlot r32_slots[16]{};
    int n_r32 = wc48_get_ko_round_match_slots_pure(0, r32_slots);
    int max_off = 0;
    uint32_t day_mask = 0u;
    for (int m = 0; m < n_r32; ++m) {
        if (r32_slots[m].day_offset > max_off) max_off = r32_slots[m].day_offset;
        if (r32_slots[m].day_offset >= 0 && r32_slots[m].day_offset < 16)
            day_mask |= (1u << r32_slots[m].day_offset);
    }
    int distinct = 0;
    for (int b = 0; b < 16; ++b) if (day_mask & (1u << b)) ++distinct;

    out->gs_md3_start_dnum = gs_end - 5;
    out->gs_md3_end_dnum   = gs_end;
    out->r32_dnum          = f_num - 22;
    out->r32_end_dnum      = out->r32_dnum + max_off;
    out->r32_distinct_days = distinct; // exact 5 matchdays!
    out->gap_md3_to_r32    = out->r32_dnum - out->gs_md3_end_dnum; // exact 3 days!
    out->third_dow_sun0    = mf_gregorian_dow_sun0(static_cast<int>(yr), static_cast<int>(out->ko[4].month0) + 1, static_cast<int>(out->ko[4].day));
    out->final_dow_sun0    = mf_gregorian_dow_sun0(static_cast<int>(yr), static_cast<int>(out->ko[5].month0) + 1, static_cast<int>(out->ko[5].day));
}

static inline bool wc48_verify_cycle_calendar_pure(uint16_t yr, Wc48CycleCalendar* out_cal = nullptr) {
    Wc48CycleCalendar cal{};
    wc48_build_cycle_calendar_pure(yr, &cal);
    if (out_cal) *out_cal = cal;
    if (cal.gap_md3_to_r32 < 3 || cal.gap_md3_to_r32 > 4) return false;
    if (cal.r32_distinct_days < 4 || cal.r32_distinct_days > 6) return false;
    if (cal.third_dow_sun0 != 6) return false; // 3rd Place MUST be Saturday!
    if (cal.final_dow_sun0 != 0) return false; // Final MUST be Sunday!
    for (int g = 0; g < 12; ++g) {
        int d1 = wc48_date_to_day_num(cal.gs_mon0[g][0], cal.gs_day[g][0]);
        int d2 = wc48_date_to_day_num(cal.gs_mon0[g][1], cal.gs_day[g][1]);
        int d3 = wc48_date_to_day_num(cal.gs_mon0[g][2], cal.gs_day[g][2]);
        if (d2 - d1 < 4 || d3 - d2 < 4 || d3 > cal.gs_md3_end_dnum) return false;
    }
    // Verify EVERY KO round starts strictly after previous round ends with >= 3d rest!
    int prev_end = cal.gs_md3_end_dnum;
    for (int r = 0; r < 6; ++r) {
        Wc48KoMatchSlot slots[16]{};
        int ns = wc48_get_ko_round_match_slots_pure(r, slots);
        if (ns != static_cast<int>(cal.ko[r].n_matches)) return false;
        int base_d = wc48_date_to_day_num(cal.ko[r].month0, cal.ko[r].day);
        int max_d  = base_d;
        for (int m = 0; m < ns; ++m) {
            int md = base_d + slots[m].day_offset;
            if (md > max_d) max_d = md;
        }
        if (r != 5) {
            if (base_d <= prev_end) return false;
            int min_rest = (r == 0) ? 3 : ((r == 4) ? 3 : 3);
            if ((base_d - prev_end) < min_rest) return false;
            prev_end = max_d;
        }
    }
    int sf_start = wc48_date_to_day_num(cal.ko[3].month0, cal.ko[3].day);
    int sf_end   = sf_start + 1; // 2nd SF is +1d
    int p3_d     = wc48_date_to_day_num(cal.ko[4].month0, cal.ko[4].day);
    int fn_d     = wc48_date_to_day_num(cal.ko[5].month0, cal.ko[5].day);
    return (sf_end + 3 <= p3_d && p3_d + 1 == fn_d && sf_end + 4 <= fn_d);
}

static inline bool wc48_verify_gs_dates_pure(int* out_min_gap = nullptr) {
    int min_g = 999;
    for (int g = 0; g < 12; ++g) {
        int d12 = static_cast<int>(kWc48GsMdDays[g][1]) - static_cast<int>(kWc48GsMdDays[g][0]);
        int d23 = static_cast<int>(kWc48GsMdDays[g][2]) - static_cast<int>(kWc48GsMdDays[g][1]);
        if (d12 < min_g) min_g = d12;
        if (d23 < min_g) min_g = d23;
        if (d12 < 4 || d23 < 4) return false;
    }
    if (out_min_gap) *out_min_gap = min_g;
    return true;
}

static inline bool wc48_verify_ko_chronology_pure(int* out_min_gap = nullptr) {
    int prev = wc48_date_to_day_num(5u, 24u); // Group Stage ends Wed Jun 24 (2026 baseline)
    int min_gap = 999;
    for (int r = 0; r < 6; ++r) {
        int cur = wc48_date_to_day_num(kWc48KoRounds[r].month0, kWc48KoRounds[r].day);
        if (cur <= prev) return false;
        int gap = cur - prev;
        if (r == 0 && gap < 3) return false;
        // 3rd Place (Jul 18) vs Final (Jul 19) are 1d apart (different teams!), all same-team gaps >= 4d!
        if (r != 5 && r != 0 && gap < min_gap) min_gap = gap;
        prev = cur;
    }
    int sf_day  = wc48_date_to_day_num(kWc48KoRounds[3].month0, kWc48KoRounds[3].day);
    int p3_day  = wc48_date_to_day_num(kWc48KoRounds[4].month0, kWc48KoRounds[4].day);
    int fin_day = wc48_date_to_day_num(kWc48KoRounds[5].month0, kWc48KoRounds[5].day);
    if (!(sf_day + 3 <= p3_day && p3_day < fin_day && sf_day + 4 <= fin_day)) return false;
    if (out_min_gap) *out_min_gap = min_gap;
    return true;
}

// Pure 48-team pot seeding: 4 pots of 12 teams, ALL auto-hosts guaranteed in Pot 1!
static inline void wc48_assign_pots_48(const uint8_t is_host[48], uint8_t out_pots[48]) {
    int pot_cnt[4] = { 0, 0, 0, 0 };
    for (int i = 0; i < 48; ++i) out_pots[i] = 0u;
    for (int i = 0; i < 48; ++i) {
        if (is_host[i] && pot_cnt[0] < 12) {
            out_pots[i] = 1u;
            pot_cnt[0]++;
        }
    }
    int cur = 0;
    for (int i = 0; i < 48; ++i) {
        if (out_pots[i] != 0u) continue;
        while (cur < 3 && pot_cnt[cur] >= 12) ++cur;
        out_pots[i] = static_cast<uint8_t>(cur + 1);
        pot_cnt[cur]++;
    }
}

// Pure 6-team -> 2-winner FIFA Intercontinental Play-off resolver:
//   Top 2 by reputation get direct bye to Path A / Path B Finals.
//   Remaining 4 play Semi-Finals (seed #3 vs #6, seed #4 vs #5), winners meet #1 & #2.
//   Uses deterministic cycle seed + strength weighting so upsets are possible but realistic!
static inline void wc48_resolve_intercontinental_po(const RankedGroupTeam entrants[6],
                                                    uint32_t seed,
                                                    RankedGroupTeam out_winners[2]) {
    RankedGroupTeam sorted[6];
    memcpy(sorted, entrants, sizeof(sorted));
    mf_sort_ranked_teams(sorted, 6, false);

    auto play_tie = [](const RankedGroupTeam& a, const RankedGroupTeam& b, uint32_t s) -> RankedGroupTeam {
        uint32_t h = s ^ static_cast<uint32_t>(a.team_uid * 2654435761u) ^ static_cast<uint32_t>(b.team_uid * 2246822519u);
        h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13;
        int ra = (a.rep > 100) ? a.rep : 3000;
        int rb = (b.rep > 100) ? b.rep : 3000;
        int diff = ra - rb; // [-4000..+4000]
        int prob_a = 50 + (diff / 75);
        if (prob_a < 15) prob_a = 15;
        if (prob_a > 85) prob_a = 85;
        return ((h % 100u) < static_cast<uint32_t>(prob_a)) ? a : b;
    };

    // Path A: SF(#3 vs #6) -> Final vs #1
    RankedGroupTeam sf_a = play_tie(sorted[2], sorted[5], seed ^ 0xA1B2C3D4u);
    out_winners[0] = play_tie(sorted[0], sf_a, seed ^ 0x13579BDFu);
    // Path B: SF(#4 vs #5) -> Final vs #2
    RankedGroupTeam sf_b = play_tie(sorted[3], sorted[4], seed ^ 0x2468ACE0u);
    out_winners[1] = play_tie(sorted[1], sf_b, seed ^ 0xFEDCBA98u);
}

// =============================================================================
// 2. Exact FIFA World Cup 48 Round of 32 Bracket Solver (ALL 495/495 Combos!)
// =============================================================================
// 8 Group Winners facing a 3rd-placed team: {A, B, D, E, G, I, K, L}
// 4 Group Winners facing a Runner-up:       1C vs 2F, 1F vs 2C, 1H vs 2J, 1J vs 2H
// 4 Runner-up vs Runner-up ties:            2A vs 2B, 2D vs 2G, 2E vs 2I, 2K vs 2L
// Exact bipartite matching guarantees 0 same-group rematches across ALL C(12,8)=495 subsets!
struct Wc48BracketSlot {
    int group_idx;     // 0..11 (A..L)
    int rank_in_group; // 0=1st, 1=2nd, 2=3rd
};

static inline bool wc48_match_thirds_rec(int wi, const int win8[8], const int best8[8],
                                         uint8_t used_mask, int out_match[8]) {
    if (wi == 8) return true;
    for (int j = 0; j < 8; ++j) {
        if (used_mask & static_cast<uint8_t>(1u << j)) continue;
        if (best8[j] == win8[wi]) continue; // STRICT: never pair group winner with own group's 3rd!
        out_match[wi] = best8[j];
        if (wc48_match_thirds_rec(wi + 1, win8, best8,
                                  static_cast<uint8_t>(used_mask | (1u << j)), out_match)) {
            return true;
        }
    }
    return false;
}

static inline bool wc48_build_r32_bracket(const int best8_groups[8], Wc48BracketSlot out32[32]) {
    // Validate 8 distinct groups in 0..11
    uint16_t seen = 0u;
    int sorted8[8];
    for (int i = 0; i < 8; ++i) {
        if (best8_groups[i] < 0 || best8_groups[i] >= 12) return false;
        uint16_t bit = static_cast<uint16_t>(1u << best8_groups[i]);
        if (seen & bit) return false;
        seen |= bit;
        sorted8[i] = best8_groups[i];
    }
    // Sort ascending for canonical deterministic matching
    for (int i = 1; i < 8; ++i) {
        int k = sorted8[i], j = i - 1;
        while (j >= 0 && sorted8[j] > k) { sorted8[j + 1] = sorted8[j]; --j; }
        sorted8[j + 1] = k;
    }

    // FIFA WC-48 8 Group Winners that meet a 3rd-placed team: A(0),B(1),D(3),E(4),G(6),I(8),K(10),L(11)
    static const int kWin8[8] = { 0, 1, 3, 4, 6, 8, 10, 11 };
    int third_for[8] = {};
    if (!wc48_match_thirds_rec(0, kWin8, sorted8, 0u, third_for)) return false;

    // 16 R32 ties arranged into balanced R16 -> QF -> SF halves (ZERO same-group ties!):
    // Left Half (QF1 & QF2):
    out32[0]  = {  0, 0 }; out32[1]  = { third_for[0], 2 }; // M73: 1A vs 3rd
    out32[2]  = {  2, 0 }; out32[3]  = {  5, 1 };           // M74: 1C vs 2F
    out32[4]  = {  4, 0 }; out32[5]  = { third_for[3], 2 }; // M75: 1E vs 3rd
    out32[6]  = {  3, 1 }; out32[7]  = {  6, 1 };           // M76: 2D vs 2G
    out32[8]  = {  8, 0 }; out32[9]  = { third_for[5], 2 }; // M77: 1I vs 3rd
    out32[10] = {  7, 0 }; out32[11] = {  9, 1 };           // M78: 1H vs 2J
    out32[12] = { 10, 0 }; out32[13] = { third_for[6], 2 }; // M79: 1K vs 3rd
    out32[14] = {  0, 1 }; out32[15] = {  1, 1 };           // M80: 2A vs 2B
    // Right Half (QF3 & QF4):
    out32[16] = {  1, 0 }; out32[17] = { third_for[1], 2 }; // M81: 1B vs 3rd
    out32[18] = {  5, 0 }; out32[19] = {  2, 1 };           // M82: 1F vs 2C
    out32[20] = {  3, 0 }; out32[21] = { third_for[2], 2 }; // M83: 1D vs 3rd
    out32[22] = {  4, 1 }; out32[23] = {  8, 1 };           // M84: 2E vs 2I
    out32[24] = {  6, 0 }; out32[25] = { third_for[4], 2 }; // M85: 1G vs 3rd
    out32[26] = {  9, 0 }; out32[27] = {  7, 1 };           // M86: 1J vs 2H
    out32[28] = { 11, 0 }; out32[29] = { third_for[7], 2 }; // M87: 1L vs 3rd
    out32[30] = { 10, 1 }; out32[31] = { 11, 1 };           // M88: 2K vs 2L
    return true;
}

// =============================================================================
// 3. Runtime Hooks for WC_WORLD_CUP (1301385) & Confederation Quota Sync
// =============================================================================
using Wc48PickFn    = void    (__thiscall*)(void* wc);
using Wc48Stg1PhFn  = void    (__thiscall*)(void* wc);
using Wc48Slot71Fn  = void*   (__thiscall*)(void* wc, uint8_t stg_idx, uint16_t* p_cnt);
using Wc48Slot72Fn  = void    (__thiscall*)(void* wc, void* stage);
using Wc48Slot108Fn = uint8_t (__thiscall*)(void* wc, uint8_t idx, void* out_rec, uint8_t* out_tot);

static Wc48PickFn    g_orig_wc48_pick    = nullptr;
static Wc48Stg1PhFn  g_orig_wc48_stg1_ph = nullptr;
static Wc48Slot71Fn  g_orig_wc48_slot71  = nullptr;
static Wc48Slot72Fn  g_orig_wc48_slot72  = nullptr;
static Wc48Slot108Fn g_orig_wc48_slot108 = nullptr;
static Wc48Slot71Fn  g_orig_wc48_sa_s71  = nullptr;

// Binary-verified FIFA ranking + reputation composite score for any (NATION*, TEAM*) pair:
//   * NATION + 0x11E: int16_t FIFA World Ranking points (synced to 2024/25 by Module 31!)
//   * TEAM   + 0x6C:  int16_t team reputation (0..10000)
//   * NATION + 0xFC:  int16_t nation reputation (0..10000)
//   (Fixes v0.2.0-beta.2 bug that read garbage from +0x54, letting Afghanistan/Bangladesh/Mauritius qualify!)
static inline int wc48_read_team_fifa_score_pure(int16_t fifa_pts, int16_t team_rep, int16_t nat_rep) {
    int rep = (team_rep > 0 && team_rep <= 10000) ? static_cast<int>(team_rep)
            : ((nat_rep > 0 && nat_rep <= 10000) ? static_cast<int>(nat_rep) : 1000);
    if (fifa_pts > 0 && fifa_pts <= 2500) {
        return static_cast<int>(fifa_pts) * 10 + rep / 2;
    }
    return rep;
}

static inline int wc48_read_team_fifa_score_live(const void* nat_opt, const void* tm) {
    if (!is_plausible_ptr(tm)) return 0;
    const uint8_t* tb = reinterpret_cast<const uint8_t*>(tm);
    int16_t trep = *reinterpret_cast<const int16_t*>(tb + 0x6C);
    const uint8_t* nb = is_plausible_ptr(nat_opt) ? reinterpret_cast<const uint8_t*>(nat_opt) : nullptr;
    if (!nb) {
        using GetNatFn = void* (__thiscall*)(void*);
        nb = reinterpret_cast<const uint8_t*>(reinterpret_cast<GetNatFn>(VA_TEAM_GET_NATION)(const_cast<void*>(tm)));
    }
    int16_t fifa = is_plausible_ptr(nb) ? *reinterpret_cast<const int16_t*>(nb + 0x11E) : 0;
    int16_t nrep = is_plausible_ptr(nb) ? *reinterpret_cast<const int16_t*>(nb + 0xFC)  : 0;
    return wc48_read_team_fifa_score_pure(fifa, trep, nrep);
}

static inline int32_t wc48_qual_uid_for_confed(int32_t cont_uid) {
    switch (cont_uid) {
        case MF_CONT_OFC:      return MF_UID_WC_QUAL_OFC;
        case MF_CONT_CONCACAF: return MF_UID_WC_QUAL_NAM;
        case MF_CONT_AFC:      return MF_UID_WC_QUAL_ASI;
        case MF_CONT_CONMEBOL: return MF_UID_WC_QUAL_SAM;
        case MF_CONT_CAF:      return MF_UID_WC_QUAL_AFR;
        case MF_CONT_UEFA:     return MF_UID_WC_QUAL_EUR;
        default:               return 0;
    }
}

// Helper: get continent UID of a TEAM* cleanly
static int32_t wc48_team_cont_uid(void* tm) {
    if (!is_plausible_ptr(tm)) return 0;
    using GetNatFn = void* (__thiscall*)(void*);
    uint8_t* nat = reinterpret_cast<uint8_t*>(reinterpret_cast<GetNatFn>(VA_TEAM_GET_NATION)(tm));
    if (!is_plausible_ptr(nat)) return 0;
    void* cont = *reinterpret_cast<void* const*>(nat + 0xC8);
    return is_plausible_ptr(cont) ? safe_get_uid(cont) : 0;
}

// =============================================================================
// 3A. Pure AFC (Asia) WC-48 Qualifier Selector (v0.4.1.8 — NEVER auto-advances R3 4th place!)
//     CAF (Africa) is strictly untouched — this applies ONLY to AFC (MF_CONT_AFC / UID 100102).
// =============================================================================
struct Wc48AfcStageEntry {
    void*   team;
    int32_t team_uid;
    int32_t nat_uid;
    int     group_idx;
    int     rank_in_group; // 0=1st, 1=2nd, 2=3rd, 3=4th (ELIMINATED in R3!)
    int     played;
    int     pts;
    int     gd;
    int     gf;
    int     fifa_score;
};

struct Wc48AfcPickedSlot {
    void*   team;
    int32_t team_uid;
    int32_t nat_uid;
    int     fifa_score;
    char    source[48];
};

struct Wc48AfcQualResult {
    int               direct_count;
    int               ipo_count;
    int               r3_eliminated_count;
    int32_t           r3_eliminated_uids[16];
    int               po_eliminated_count;
    int32_t           po_eliminated_uids[8];
    Wc48AfcPickedSlot direct[12];
    Wc48AfcPickedSlot ipo[2];
};

static inline void wc48_select_afc_qualifiers_pure(
    const Wc48AfcStageEntry* r3_rows, int n_r3,
    const Wc48AfcStageEntry* r2_rows, int n_r2,
    const Wc48AfcStageEntry* fifa_pool, int n_fifa,
    int want_direct, int want_ipo,
    Wc48AfcQualResult* out,
    const int32_t* po_winner_uids = nullptr, int n_po_winners = 0,
    const int32_t* po_loser_uids  = nullptr, int n_po_losers  = 0) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    if (want_direct < 0) want_direct = 0;
    if (want_direct > 12) want_direct = 12;
    if (want_ipo < 0) want_ipo = 0;
    if (want_ipo > 2) want_ipo = 2;

    auto is_uid_elim = [&](int32_t uid) -> bool {
        if (uid == 0) return false;
        for (int i = 0; i < out->r3_eliminated_count; ++i) {
            if (out->r3_eliminated_uids[i] == uid) return true;
        }
        for (int i = 0; i < out->po_eliminated_count; ++i) {
            if (out->po_eliminated_uids[i] == uid) return true;
        }
        return false;
    };
    auto is_uid_po_winner = [&](int32_t uid) -> bool {
        if (uid == 0 || !po_winner_uids || n_po_winners <= 0) return false;
        for (int i = 0; i < n_po_winners; ++i) {
            if (po_winner_uids[i] == uid) return true;
        }
        return false;
    };
    auto is_uid_picked = [&](int32_t uid) -> bool {
        if (uid == 0) return false;
        for (int i = 0; i < out->direct_count; ++i) if (out->direct[i].team_uid == uid) return true;
        for (int i = 0; i < out->ipo_count; ++i)    if (out->ipo[i].team_uid == uid) return true;
        return false;
    };
    auto push_slot = [&](const Wc48AfcStageEntry& e, const char* src,
                         bool allow_direct = true, bool allow_ipo = true) -> bool {
        if (e.team_uid == 0 || is_uid_elim(e.team_uid) || is_uid_picked(e.team_uid)) return false;
        Wc48AfcPickedSlot sl{};
        sl.team       = e.team;
        sl.team_uid   = e.team_uid;
        sl.nat_uid    = e.nat_uid;
        sl.fifa_score = e.fifa_score;
        strncpy(sl.source, src, sizeof(sl.source) - 1);
        if (allow_direct && out->direct_count < want_direct) {
            out->direct[out->direct_count++] = sl;
            return true;
        }
        if (allow_ipo && out->ipo_count < want_ipo) {
            out->ipo[out->ipo_count++] = sl;
            return true;
        }
        return false;
    };

    // 1. STRICTLY BLACKLIST ALL PLAYOFF LOSERS FIRST (AFC Stage 3 internal PO losers + Stage 4 IPO losers)!
    //    A team that LOST an AFC playoff or intercontinental playoff can NEVER qualify via R3, R2, OR FIFA fallback!
    if (po_loser_uids && n_po_losers > 0) {
        for (int i = 0; i < n_po_losers; ++i) {
            int32_t uid = po_loser_uids[i];
            if (uid != 0 && !is_uid_elim(uid) && out->po_eliminated_count < 8) {
                out->po_eliminated_uids[out->po_eliminated_count++] = uid;
            }
        }
    }

    // 2. Blacklist all R3 4th-place teams (eliminated from R3 groups)
    for (int i = 0; i < n_r3; ++i) {
        if (r3_rows[i].rank_in_group >= 3 && r3_rows[i].team_uid != 0 &&
            !is_uid_elim(r3_rows[i].team_uid) && out->r3_eliminated_count < 16) {
            out->r3_eliminated_uids[out->r3_eliminated_count++] = r3_rows[i].team_uid;
        }
    }

    auto cmp_better = [](const Wc48AfcStageEntry& a, const Wc48AfcStageEntry& b) -> bool {
        if (a.pts != b.pts) return a.pts > b.pts;
        if (a.gd != b.gd)   return a.gd > b.gd;
        if (a.gf != b.gf)   return a.gf > b.gf;
        if (a.fifa_score != b.fifa_score) return a.fifa_score > b.fifa_score;
        return a.team_uid < b.team_uid;
    };

    const bool has_po_results = (n_po_winners > 0 || n_po_losers > 0);
    // 3. Direct R3 group qualifiers: 1st (rk=0), then 2nd (rk=1).
    //    When live Stage 3 playoff winners exist (e.g. 2034 4x4 with 7 direct spots),
    //    an unplaced 4th-best runner-up MUST NOT steal out->ipo[] from the actual Stage 3 PO winner!
    for (int rk = 0; rk <= 1; ++rk) {
        Wc48AfcStageEntry tier[16]{};
        int nt = 0;
        for (int i = 0; i < n_r3 && nt < 16; ++i) {
            if (r3_rows[i].rank_in_group == rk) tier[nt++] = r3_rows[i];
        }
        for (int a = 0; a < nt; ++a)
            for (int b = a + 1; b < nt; ++b)
                if (cmp_better(tier[b], tier[a])) { Wc48AfcStageEntry t = tier[a]; tier[a] = tier[b]; tier[b] = t; }
        for (int i = 0; i < nt; ++i) {
            char src[48];
            const char* rlbl = (rk == 0) ? "1st" : "2nd";
            snprintf(src, sizeof(src), "R3_G%c_%s(%dpts/%+d)",
                     'A' + (tier[i].group_idx % 26), rlbl, tier[i].pts, tier[i].gd);
            push_slot(tier[i], src, true, (n_po_winners == 0));
        }
    }

    // 4. R3 Playoff Winners / 3rd-place teams:
    //    - When AFC playoff results exist (Stage 3/4 played): ONLY the actual playoff WINNER(S) advance
    //      (on upgraded 4x4 R3, direct[] is full so the Stage 3 PO winner enters ipo[] cleanly!).
    //      Any playoff LOSER is ALREADY blacklisted in po_eliminated_uids[] and can NEVER slip through!
    //    - When no playoff results were supplied (legacy 2x4 synthetic fallback): ranked 3rd-place teams.
    {
        Wc48AfcStageEntry tier[16]{};
        int nt = 0;
        for (int i = 0; i < n_r3 && nt < 16; ++i) {
            if (has_po_results) {
                if (!is_uid_po_winner(r3_rows[i].team_uid)) continue;
            } else {
                if (r3_rows[i].rank_in_group != 2) continue;
            }
            tier[nt++] = r3_rows[i];
        }
        for (int a = 0; a < nt; ++a)
            for (int b = a + 1; b < nt; ++b)
                if (cmp_better(tier[b], tier[a])) { Wc48AfcStageEntry t = tier[a]; tier[a] = tier[b]; tier[b] = t; }
        for (int i = 0; i < nt; ++i) {
            char src[48];
            snprintf(src, sizeof(src), "R3_G%c_%s(%dpts/%+d)",
                     'A' + (tier[i].group_idx % 26),
                     has_po_results ? "3rd_PO_WIN" : "3rd_PO",
                     tier[i].pts, tier[i].gd);
            push_slot(tier[i], src, true, true);
        }
    }

    if ((out->direct_count < want_direct || out->ipo_count < want_ipo) && n_r2 > 0) {
        Wc48AfcStageEntry r2_sorted[64]{};
        int nr2 = (n_r2 < 64) ? n_r2 : 64;
        for (int i = 0; i < nr2; ++i) r2_sorted[i] = r2_rows[i];
        for (int a = 0; a < nr2; ++a)
            for (int b = a + 1; b < nr2; ++b)
                if (cmp_better(r2_sorted[b], r2_sorted[a])) { Wc48AfcStageEntry t = r2_sorted[a]; r2_sorted[a] = r2_sorted[b]; r2_sorted[b] = t; }
        for (int i = 0; i < nr2 && (out->direct_count < want_direct || out->ipo_count < want_ipo); ++i) {
            char src[48];
            snprintf(src, sizeof(src), "R2_table(%dpts/%+d)", r2_sorted[i].pts, r2_sorted[i].gd);
            push_slot(r2_sorted[i], src, true, true);
        }
    }

    if ((out->direct_count < want_direct || out->ipo_count < want_ipo) && n_fifa > 0) {
        Wc48AfcStageEntry fb[64]{};
        int nf = (n_fifa < 64) ? n_fifa : 64;
        for (int i = 0; i < nf; ++i) fb[i] = fifa_pool[i];
        for (int a = 0; a < nf; ++a)
            for (int b = a + 1; b < nf; ++b)
                if (fb[b].fifa_score > fb[a].fifa_score) { Wc48AfcStageEntry t = fb[a]; fb[a] = fb[b]; fb[b] = t; }
        for (int i = 0; i < nf && (out->direct_count < want_direct || out->ipo_count < want_ipo); ++i) {
            char src[48];
            snprintf(src, sizeof(src), "FIFA_fallback(score=%d)", fb[i].fifa_score);
            push_slot(fb[i], src, true, true);
        }
    }
}

// =============================================================================
// v0.6.2: Universal CUP_STAGE Finishing-Position Classifier (Binary-Verified!)
//   FM 2006 0x00B3BAD0 (set_round_finishing_pos) uses DIFFERENT pos pairs per
//   qualifier competition:
//     * WC_OCEANIA Stage 0/1:       winner=0, runner_up=1, earlier=2..N
//     * WC_SOUTH_AMERICA Stage 1:   winner=1, loser=2  (IPO #1!)
//     * WC_ASIA Stage 3 (AFC PO):   winner=1, loser=2
//     * WC_ASIA Stage 4 (IPO #2):   winner=1, loser=2  (AFC vs OFC!)
//     * WC_EUROPE Stage 2 (PO):     winner=2, loser=3
//     * WC_AFRICA Stage 2:          winner=0, loser=5
//   Hardcoding rec[6]==0 / rec[6]==1 previously misclassified IPO #1 & IPO #2
//   winners (rec[6]==1) as LOSERS and dropped them from WC-48!
//   Classifying by (min_pos, second_pos, max_pos) handles ALL 6 qualifiers!
// =============================================================================
struct Wc48CupStageRow {
    void*   team;
    uint8_t finish_pos; // rec[6] (0xFF = unresolved/unset)
};

struct Wc48CupStageOutcome {
    void*   winners[32];    // finish_pos == min_pos
    int     n_winners;
    void*   runners_up[32]; // finish_pos == second_pos (e.g. OFC Stage 0 2nd -> IPO #2!)
    int     n_runners_up;
    void*   losers[32];     // ALL finish_pos > min_pos
    int     n_losers;
    void*   deep_losers[32];// finish_pos > second_pos (eliminated before final in multi-round cup)
    int     n_deep_losers;
    uint8_t min_pos;
    uint8_t second_pos;
    uint8_t max_pos;
    bool    resolved;
};

static inline bool wc48_classify_cup_stage_outcomes_pure(const Wc48CupStageRow* rows, int n_rows,
                                                         Wc48CupStageOutcome* out) {
    if (!out) return false;
    memset(out, 0, sizeof(*out));
    if (!rows || n_rows <= 1) return false;

    uint8_t min_p = 0xFFu;
    uint8_t max_p = 0u;
    int n_valid = 0;
    for (int i = 0; i < n_rows; ++i) {
        if (!rows[i].team || rows[i].finish_pos == 0xFFu) continue;
        if (rows[i].finish_pos < min_p) min_p = rows[i].finish_pos;
        if (rows[i].finish_pos > max_p) max_p = rows[i].finish_pos;
        ++n_valid;
    }
    // Must have at least 2 valid entries AND distinct winning vs losing finishing positions!
    if (n_valid < 2 || min_p >= max_p) return false;

    uint8_t sec_p = max_p;
    for (int i = 0; i < n_rows; ++i) {
        if (!rows[i].team || rows[i].finish_pos == 0xFFu) continue;
        if (rows[i].finish_pos > min_p && rows[i].finish_pos < sec_p) {
            sec_p = rows[i].finish_pos;
        }
    }

    auto push_uniq = [](void* arr[32], int& cnt, void* tm) {
        if (!tm || cnt >= 32) return;
        for (int k = 0; k < cnt; ++k) if (arr[k] == tm) return;
        arr[cnt++] = tm;
    };

    for (int i = 0; i < n_rows; ++i) {
        void* tm = rows[i].team;
        uint8_t fp = rows[i].finish_pos;
        if (!tm || fp == 0xFFu) continue;
        if (fp == min_p) {
            push_uniq(out->winners, out->n_winners, tm);
        } else {
            push_uniq(out->losers, out->n_losers, tm);
            if (fp == sec_p) {
                push_uniq(out->runners_up, out->n_runners_up, tm);
            } else if (fp > sec_p) {
                push_uniq(out->deep_losers, out->n_deep_losers, tm);
            }
        }
    }
    out->min_pos    = min_p;
    out->second_pos = sec_p;
    out->max_pos    = max_p;
    out->resolved   = (out->n_winners > 0 && out->n_losers > 0);
    return out->resolved;
}

// Pure unit-testable 48-team reconciliation engine (mirrors Steps 1..4 of wc48_pick_teams_inner):
// Guarantees exact 48/48 finalists across 2026/2030/2034, ZERO playoff losers leaked, ZERO IPO winners dropped!
struct Wc48ReconcileTeam {
    int32_t team_uid;
    int32_t nat_uid;
    int32_t cont_uid;
    int     score;
};

struct Wc48ReconcileResult {
    int32_t selected_uids[48];
    int     total_selected;
    int     hosts_selected;
    int     direct_selected;
    int     ipo_selected;
    int     po_losers_leaked;
    int     dropped_ipo_winners;
    int     duplicates;
    int     cont_counts[7];
};

static inline void wc48_reconcile_48_finalists_pure(
    const MultiHostCycle& cyc,
    const Wc48ReconcileTeam* hosts, int n_hosts,
    const Wc48ReconcileTeam* ofc_direct,
    const Wc48ReconcileTeam* live_direct, int n_live_direct,
    const Wc48ReconcileTeam* confed_pools[7], const int confed_pool_cnt[7],
    const Wc48ReconcileTeam* live_ipo_winners, int n_live_ipo_winners,
    const int32_t* po_loser_uids, int n_po_losers,
    const Wc48ReconcileTeam* fallback_ipo6, int n_fallback_ipo6,
    Wc48ReconcileResult* out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    Wc48QuotaPlan q = wc48_compute_quotas(cyc);

    int32_t sel_u[48] = {};
    int n_sel = 0;
    int c_got[7] = {};

    auto is_live_ipo = [&](int32_t uid) -> bool {
        for (int i = 0; i < n_live_ipo_winners; ++i)
            if (live_ipo_winners[i].team_uid == uid) return true;
        return false;
    };
    auto is_po_los = [&](int32_t uid) -> bool {
        if (is_live_ipo(uid)) return false; // Pitch-won IPO winner overrides any earlier-round runner-up status!
        for (int i = 0; i < n_po_losers; ++i)
            if (po_loser_uids[i] == uid) return true;
        return false;
    };
    auto try_add = [&](const Wc48ReconcileTeam& t, bool is_host, bool check_po) -> bool {
        if (t.team_uid == 0 || n_sel >= 48) return false;
        if (check_po && !is_host && is_po_los(t.team_uid)) return false;
        for (int i = 0; i < n_sel; ++i) if (sel_u[i] == t.team_uid) return false;
        sel_u[n_sel++] = t.team_uid;
        if (t.cont_uid >= 1 && t.cont_uid <= 6) {
            out->cont_counts[t.cont_uid]++;
            if (!is_host) c_got[t.cont_uid]++;
        }
        return true;
    };

    // 1. Auto-qualified hosts
    for (int i = 0; i < n_hosts && i < cyc.auto_qual_count; ++i) {
        if (try_add(hosts[i], true, false)) out->hosts_selected++;
    }
    // 1b. OFC direct champion
    if (q.direct_ofc > 0 && ofc_direct && ofc_direct->team_uid != 0 &&
        !mh_is_auto_host_uid(cyc, ofc_direct->nat_uid)) {
        if (try_add(*ofc_direct, false, false)) out->direct_selected++;
    }
    // 2. Live direct qualifiers (reserving live IPO winners for Step 4!)
    const int want_dir[7] = { 0, q.direct_caf, q.direct_afc, q.direct_uefa, q.direct_concacaf, q.direct_ofc, q.direct_conmebol };
    for (int i = 0; i < n_live_direct && n_sel < 46; ++i) {
        const auto& t = live_direct[i];
        if (mh_is_auto_host_uid(cyc, t.nat_uid)) continue;
        if (is_po_los(t.team_uid) || is_live_ipo(t.team_uid)) continue;
        if (t.cont_uid >= 1 && t.cont_uid <= 6 && c_got[t.cont_uid] < want_dir[t.cont_uid]) {
            if (try_add(t, false, true)) out->direct_selected++;
        }
    }
    // 3. Reconcile exact FIFA-48 direct quotas per confederation (excluding po_losers AND live IPO winners!)
    for (int cu = 1; cu <= 6; ++cu) {
        const Wc48ReconcileTeam* pool = confed_pools ? confed_pools[cu] : nullptr;
        int np = confed_pool_cnt ? confed_pool_cnt[cu] : 0;
        for (int i = 0; i < np && c_got[cu] < want_dir[cu] && n_sel < 46; ++i) {
            if (mh_is_auto_host_uid(cyc, pool[i].nat_uid)) continue;
            if (is_po_los(pool[i].team_uid) || is_live_ipo(pool[i].team_uid)) continue;
            if (try_add(pool[i], false, true)) out->direct_selected++;
        }
    }
    // 4. Fill the 2 Intercontinental Playoff spots (46 -> 48): LIVE IPO #1 & #2 winners FIRST, UNCONDITIONALLY!
    for (int i = 0; i < n_live_ipo_winners && out->ipo_selected < 2 && n_sel < 48; ++i) {
        if (try_add(live_ipo_winners[i], false, false)) out->ipo_selected++;
    }
    for (int i = 0; i < n_fallback_ipo6 && out->ipo_selected < 2 && n_sel < 48; ++i) {
        if (is_po_los(fallback_ipo6[i].team_uid)) continue;
        if (try_add(fallback_ipo6[i], false, true)) out->ipo_selected++;
    }
    // Audit final 48
    out->total_selected = n_sel;
    for (int i = 0; i < n_sel; ++i) {
        out->selected_uids[i] = sel_u[i];
        if (is_po_los(sel_u[i])) out->po_losers_leaked++;
        for (int j = i + 1; j < n_sel; ++j) if (sel_u[i] == sel_u[j]) out->duplicates++;
    }
    for (int i = 0; i < n_live_ipo_winners; ++i) {
        bool found = false;
        for (int j = 0; j < n_sel; ++j) if (sel_u[j] == live_ipo_winners[i].team_uid) { found = true; break; }
        if (!found) out->dropped_ipo_winners++;
    }
}

// Safe stage lookup by exact stage_id ([stage + 0x08]), independent of attachment array index!
static inline void* wc48_find_stage_by_id_safe(void* comp, uint8_t want_stage_id) {
    if (!is_plausible_ptr(comp)) return nullptr;
    int8_t stg_cnt = reinterpret_cast<const int8_t*>(comp)[0x98];
    if (stg_cnt <= 0 || stg_cnt > 16) return nullptr;
    for (int s = 0; s < static_cast<int>(stg_cnt); ++s) {
        void* stg = mf_comp_get_stage_safe(comp, static_cast<uint8_t>(s));
        if (!is_plausible_ptr(stg)) continue;
        if (reinterpret_cast<const uint8_t*>(stg)[0x08] == want_stage_id) return stg;
    }
    return nullptr;
}

// Helper: extract exact winners, runners-up & losers from a finished CUP_STAGE across ALL pos schemes!
static int wc48_read_cup_stage_outcomes(void* cup_stg,
                                        void* out_winners[32], int* out_nw,
                                        void* out_losers[32],  int* out_nl,
                                        void* out_runners_up[32] = nullptr, int* out_nru = nullptr,
                                        void* out_deep_losers[32] = nullptr, int* out_ndl = nullptr) {
    if (out_nw)  *out_nw  = 0;
    if (out_nl)  *out_nl  = 0;
    if (out_nru) *out_nru = 0;
    if (out_ndl) *out_ndl = 0;
    if (!is_plausible_ptr(cup_stg)) return 0;
    if (*reinterpret_cast<const uintptr_t*>(cup_stg) != VA_WC48_CUP_STAGE_VT) return 0;
    void** cvt = *reinterpret_cast<void***>(cup_stg);
    if (!is_plausible_ptr(cvt)) return 0;

    // Verify CUP_STAGE is actually finished (byte +0x09 != 0 OR slot[2] 0x00B3FC10 returns 2)
    // so mid-cup unplayed finals can never be misclassified as resolved winners!
    if (reinterpret_cast<const uint8_t*>(cup_stg)[0x09] == 0u) {
        using IsFinFn = uint8_t (__thiscall*)(void*, uint8_t);
        auto fn_fin = reinterpret_cast<IsFinFn>(cvt[2]);
        if (is_plausible_ptr(reinterpret_cast<void*>(fn_fin))) {
            if (fn_fin(cup_stg, 0u) != 2u) return 0;
        }
    }

    using CntFn = int16_t (__thiscall*)(void*);
    using RowFn = void*   (__thiscall*)(void*, int32_t);
    int16_t n = reinterpret_cast<CntFn>(cvt[0xA0 / 4])(cup_stg);
    if (n <= 1 || n > 64) return 0;

    Wc48CupStageRow rows[64]{};
    int nr = 0;
    for (int16_t i = 0; i < n && nr < 64; ++i) {
        uint8_t* rec = reinterpret_cast<uint8_t*>(reinterpret_cast<RowFn>(cvt[0xA4 / 4])(cup_stg, i));
        if (!is_plausible_ptr(rec)) continue;
        void* tm = *reinterpret_cast<void* const*>(rec);
        if (!is_plausible_ptr(tm)) continue;
        rows[nr++] = { tm, rec[6] };
    }

    Wc48CupStageOutcome oc{};
    if (!wc48_classify_cup_stage_outcomes_pure(rows, nr, &oc)) return 0;

    if (out_winners)     for (int i = 0; i < oc.n_winners;     ++i) out_winners[i]     = oc.winners[i];
    if (out_losers)      for (int i = 0; i < oc.n_losers;      ++i) out_losers[i]      = oc.losers[i];
    if (out_runners_up)  for (int i = 0; i < oc.n_runners_up;  ++i) out_runners_up[i]  = oc.runners_up[i];
    if (out_deep_losers) for (int i = 0; i < oc.n_deep_losers; ++i) out_deep_losers[i] = oc.deep_losers[i];
    if (out_nw)  *out_nw  = oc.n_winners;
    if (out_nl)  *out_nl  = oc.n_losers;
    if (out_nru) *out_nru = oc.n_runners_up;
    if (out_ndl) *out_ndl = oc.n_deep_losers;
    return oc.n_winners + oc.n_losers;
}

static void wc48_collect_live_afc_tables(const MultiHostCycle& cyc,
                                         Wc48AfcStageEntry out_r3[16], int* out_n_r3,
                                         Wc48AfcStageEntry out_r2[64], int* out_n_r2,
                                         int32_t out_po_win_uids[8], int* out_n_po_win,
                                         int32_t out_po_los_uids[8], int* out_n_po_los) {
    if (out_n_r3)     *out_n_r3     = 0;
    if (out_n_r2)     *out_n_r2     = 0;
    if (out_n_po_win) *out_n_po_win = 0;
    if (out_n_po_los) *out_n_po_los = 0;
    void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
    if (!is_plausible_ptr(comp_mgr)) return;
    using FindCompFn = void* (__thiscall*)(void*, int32_t);
    void* qcomp = reinterpret_cast<FindCompFn>(0x00582440u)(comp_mgr, MF_UID_WC_QUAL_ASI);
    if (!is_plausible_ptr(qcomp)) return;

    int8_t stg_cnt = reinterpret_cast<const int8_t*>(qcomp)[0x98];
    if (stg_cnt <= 0 || stg_cnt > 16) return;

    int n_r3 = 0, n_r2 = 0, n_pw = 0, n_pl = 0;
    for (int s = static_cast<int>(stg_cnt) - 1; s >= 0; --s) {
        void* stg = mf_comp_get_stage_safe(qcomp, static_cast<uint8_t>(s));
        if (!is_plausible_ptr(stg)) continue;
        uintptr_t svt = *reinterpret_cast<const uintptr_t*>(stg);
        uint8_t stg_id = reinterpret_cast<const uint8_t*>(stg)[0x08];

        // Scan Stage 3 (AFC 3rd-place playoff) & Stage 4 (Intercontinental playoff) CUP_STAGE outcomes by stage_id!
        if (svt == VA_WC48_CUP_STAGE_VT && stg_id >= 3u) {
            void* cw[32]{}; void* cl[32]{};
            int nw = 0, nl = 0;
            if (wc48_read_cup_stage_outcomes(stg, cw, &nw, cl, &nl) > 0) {
                for (int i = 0; i < nl && n_pl < 8; ++i) {
                    if (wc48_team_cont_uid(cl[i]) != MF_CONT_AFC) continue;
                    int32_t uid = safe_get_uid(cl[i]);
                    bool dup = false;
                    for (int k = 0; k < n_pl; ++k) if (out_po_los_uids[k] == uid) dup = true;
                    if (!dup && uid != 0) out_po_los_uids[n_pl++] = uid;
                }
                if (stg_id == 3u) {
                    for (int i = 0; i < nw && n_pw < 8; ++i) {
                        if (wc48_team_cont_uid(cw[i]) != MF_CONT_AFC) continue;
                        int32_t uid = safe_get_uid(cw[i]);
                        bool dup = false;
                        for (int k = 0; k < n_pw; ++k) if (out_po_win_uids[k] == uid) dup = true;
                        if (!dup && uid != 0) out_po_win_uids[n_pw++] = uid;
                    }
                }
            }
            continue;
        }

        if (svt != VA_WC48_GROUP_STAGE_VT) continue;
        int8_t ng = static_cast<int8_t>(reinterpret_cast<const uint8_t*>(stg)[0x30]);
        if (ng <= 0 || ng > 16) continue;

        int played_sum = 0;
        for (int g = 0; g < ng; ++g) {
            RankedGroupTeam probe{};
            if (mf_read_group_row(stg, g, 0, &probe)) played_sum += probe.played;
        }
        if (played_sum <= 0) continue;

        // Stage 2 (R3): either upgraded 4x4 (ng==4, stg_id==2) OR legacy 2x4 (ng==2)!
        if ((stg_id == 2u || ng == 2 || ng == 4) && n_r3 == 0 && ng <= 4) {
            for (int g = 0; g < ng; ++g) {
                for (int rk = 0; rk < 4 && n_r3 < 16; ++rk) {
                    RankedGroupTeam rt{};
                    if (!mf_read_group_row(stg, g, rk, &rt) || !is_plausible_ptr(rt.team)) continue;
                    int32_t nuid = mf_get_team_nation_uid(rt.team);
                    if (mh_is_auto_host_uid(cyc, nuid)) continue;
                    Wc48AfcStageEntry& e = out_r3[n_r3++];
                    e.team          = rt.team;
                    e.team_uid      = rt.team_uid;
                    e.nat_uid       = nuid;
                    e.group_idx     = g;
                    e.rank_in_group = rk;
                    e.played        = rt.played;
                    e.pts           = rt.pts;
                    e.gd            = rt.gf - rt.ga;
                    e.gf            = rt.gf;
                    e.fifa_score    = wc48_read_team_fifa_score_live(nullptr, rt.team);
                }
            }
        } else if (ng >= 6 && n_r2 == 0) {
            for (int g = 0; g < ng; ++g) {
                for (int rk = 0; rk < 6 && n_r2 < 64; ++rk) {
                    RankedGroupTeam rt{};
                    if (!mf_read_group_row(stg, g, rk, &rt) || !is_plausible_ptr(rt.team)) continue;
                    int32_t nuid = mf_get_team_nation_uid(rt.team);
                    if (mh_is_auto_host_uid(cyc, nuid)) continue;
                    Wc48AfcStageEntry& e = out_r2[n_r2++];
                    e.team          = rt.team;
                    e.team_uid      = rt.team_uid;
                    e.nat_uid       = nuid;
                    e.group_idx     = g;
                    e.rank_in_group = rk;
                    e.played        = rt.played;
                    e.pts           = rt.pts;
                    e.gd            = rt.gf - rt.ga;
                    e.gf            = rt.gf;
                    e.fifa_score    = wc48_read_team_fifa_score_live(nullptr, rt.team);
                }
            }
        }
    }
    if (out_n_r3)     *out_n_r3     = n_r3;
    if (out_n_r2)     *out_n_r2     = n_r2;
    if (out_n_po_win) *out_n_po_win = n_pw;
    if (out_n_po_los) *out_n_po_los = n_pl;
}

// Collect ALL live Intercontinental Playoff winners (WC_SA Stage 1 & WC_ASIA Stage 4 / OFC linked Stage 4)
// AND ALL eliminated playoff losers across EVERY WC qualifier (UEFA Stage 2, AFC Stage 3/4,
// CONMEBOL Stage 1, CAF Stage 2, OFC Stage 0 deep losers) using exact stage_id lookup & universal pos classifier!
static void wc48_collect_live_playoff_audit(void* out_live_ipo_win[4], int* out_n_ipo_win,
                                            void* out_po_losers[64],   int* out_n_po_losers,
                                            void** out_ofc_direct,     void** out_ofc_runner_up) {
    if (out_n_ipo_win)     *out_n_ipo_win     = 0;
    if (out_n_po_losers)   *out_n_po_losers   = 0;
    if (out_ofc_direct)    *out_ofc_direct    = nullptr;
    if (out_ofc_runner_up) *out_ofc_runner_up = nullptr;
    void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
    if (!is_plausible_ptr(comp_mgr)) return;
    using FindCompFn = void* (__thiscall*)(void*, int32_t);
    auto find_comp = reinterpret_cast<FindCompFn>(0x00582440u);

    int nw_ipo = 0, nl_tot = 0;
    auto push_loser = [&](void* tm) {
        if (!is_plausible_ptr(tm) || nl_tot >= 64) return;
        for (int k = 0; k < nl_tot; ++k) if (out_po_losers[k] == tm) return;
        out_po_losers[nl_tot++] = tm;
    };
    auto push_ipo_win = [&](void* tm) {
        if (!is_plausible_ptr(tm) || nw_ipo >= 4) return;
        for (int k = 0; k < nw_ipo; ++k) if (out_live_ipo_win[k] == tm) return;
        out_live_ipo_win[nw_ipo++] = tm;
    };

    // 1. OFC (100100) Stage 0 Final: Winner = Direct Berth (e.g. New Zealand), Runner-Up (second_pos) = OFC 2nd -> IPO #2!
    //    Earlier OFC Stage 0 round losers (deep_losers) are eliminated; OFC 2nd is NOT blacklisted unless they lose IPO #2!
    if (void* ofc = find_comp(comp_mgr, MF_UID_WC_QUAL_OFC); is_plausible_ptr(ofc)) {
        void* cw[32]{}; void* cl[32]{}; void* cru[32]{}; void* cdl[32]{};
        int nw = 0, nl = 0, nru = 0, ndl = 0;
        if (wc48_read_cup_stage_outcomes(wc48_find_stage_by_id_safe(ofc, 0u), cw, &nw, cl, &nl, cru, &nru, cdl, &ndl) > 0) {
            if (nw >= 1 && out_ofc_direct)     *out_ofc_direct    = cw[0];
            if (nru >= 1 && out_ofc_runner_up) *out_ofc_runner_up = cru[0];
            for (int i = 0; i < ndl; ++i) push_loser(cdl[i]);
        }
        // If legacy Stage 1 (OFC vs CONMEBOL) somehow ran, treat its winner as IPO & loser as eliminated
        if (wc48_read_cup_stage_outcomes(wc48_find_stage_by_id_safe(ofc, 1u), cw, &nw, cl, &nl) > 0) {
            for (int i = 0; i < nw; ++i) push_ipo_win(cw[i]);
            for (int i = 0; i < nl; ++i) push_loser(cl[i]);
        }
        // Fallback: WC_ASIA::start_interconf_po (0x00C42B80) also links Stage 4 onto WC_OCEANIA!
        if (wc48_read_cup_stage_outcomes(wc48_find_stage_by_id_safe(ofc, 4u), cw, &nw, cl, &nl) > 0) {
            for (int i = 0; i < nw; ++i) push_ipo_win(cw[i]);
            for (int i = 0; i < nl; ++i) push_loser(cl[i]);
        }
    }

    // 2. UEFA (100105) Stage 2 (Runners-Up Playoff, pos=2 win / pos=3 lose): ALL losers strictly blacklisted!
    if (void* eur = find_comp(comp_mgr, MF_UID_WC_QUAL_EUR); is_plausible_ptr(eur)) {
        void* cw[32]{}; void* cl[32]{}; int nw = 0, nl = 0;
        if (wc48_read_cup_stage_outcomes(wc48_find_stage_by_id_safe(eur, 2u), cw, &nw, cl, &nl) > 0) {
            for (int i = 0; i < nl; ++i) push_loser(cl[i]);
        }
    }

    // 3. AFC (100102) Stage 3 (AFC 3rd-place PO, pos=1 win / pos=2 lose) & Stage 4 (IPO #2 vs OFC 2nd, pos=1 win / pos=2 lose):
    if (void* asi = find_comp(comp_mgr, MF_UID_WC_QUAL_ASI); is_plausible_ptr(asi)) {
        void* cw[32]{}; void* cl[32]{}; int nw = 0, nl = 0;
        if (wc48_read_cup_stage_outcomes(wc48_find_stage_by_id_safe(asi, 3u), cw, &nw, cl, &nl) > 0) {
            for (int i = 0; i < nl; ++i) push_loser(cl[i]); // AFC Stage 3 playoff loser -> PERMANENTLY ELIMINATED!
        }
        if (wc48_read_cup_stage_outcomes(wc48_find_stage_by_id_safe(asi, 4u), cw, &nw, cl, &nl) > 0) {
            for (int i = 0; i < nw; ++i) push_ipo_win(cw[i]); // Live IPO #2 Winner (AFC or OFC 2nd!) -> WC-48!
            for (int i = 0; i < nl; ++i) push_loser(cl[i]);   // Live IPO #2 Loser -> PERMANENTLY ELIMINATED!
        }
    }

    // 4. CONMEBOL (100103) Stage 1 (Live IPO #1: CONMEBOL 7th vs CONCACAF Playoff, pos=1 win / pos=2 lose):
    if (void* sam = find_comp(comp_mgr, MF_UID_WC_QUAL_SAM); is_plausible_ptr(sam)) {
        void* cw[32]{}; void* cl[32]{}; int nw = 0, nl = 0;
        if (wc48_read_cup_stage_outcomes(wc48_find_stage_by_id_safe(sam, 1u), cw, &nw, cl, &nl) > 0) {
            for (int i = 0; i < nw; ++i) push_ipo_win(cw[i]); // Live IPO #1 Winner -> WC-48!
            for (int i = 0; i < nl; ++i) push_loser(cl[i]);   // Live IPO #1 Loser -> PERMANENTLY ELIMINATED!
        }
    }

    // 5. CAF (100104) Stage 2 (if hosts==2/3 playoff ran, pos=0 win / pos=5 lose): losers strictly blacklisted!
    if (void* afr = find_comp(comp_mgr, MF_UID_WC_QUAL_AFR); is_plausible_ptr(afr)) {
        void* cw[32]{}; void* cl[32]{}; int nw = 0, nl = 0;
        if (wc48_read_cup_stage_outcomes(wc48_find_stage_by_id_safe(afr, 2u), cw, &nw, cl, &nl) > 0) {
            for (int i = 0; i < nl; ++i) push_loser(cl[i]);
        }
    }

    // Consistency guarantee: a team that WON a live Intercontinental Playoff Final can NEVER remain in po_losers!
    int w_out = 0;
    for (int i = 0; i < nl_tot; ++i) {
        bool is_win = false;
        for (int j = 0; j < nw_ipo; ++j) if (out_live_ipo_win[j] == out_po_losers[i]) { is_win = true; break; }
        if (!is_win) out_po_losers[w_out++] = out_po_losers[i];
    }
    nl_tot = w_out;

    if (out_n_ipo_win)   *out_n_ipo_win   = nw_ipo;
    if (out_n_po_losers) *out_n_po_losers = nl_tot;
}

// Read ACTUAL finished WC Qualifier standings from live 100100..100105 competitions BEFORE any FIFA fallback!
// v0.5.12 FIX:
//   * NEVER collects eliminated CUP_STAGE losers (removed buggy want_st == 1u loop that admitted UEFA PO losers!)
//   * Strictly enforces blocked_teams[] (playoff losers from ANY confederation are skipped across ALL stages!)
static int wc48_collect_live_wcq_standings(int32_t cont_uid, const MultiHostCycle& cyc,
                                           void** already, int n_already,
                                           void* const* blocked, int n_blocked,
                                           RankedGroupTeam* out_arr, int max_out) {
    int32_t q_uid = wc48_qual_uid_for_confed(cont_uid);
    if (q_uid <= 0 || max_out <= 0) return 0;
    void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
    if (!is_plausible_ptr(comp_mgr)) return 0;
    using FindCompFn = void* (__thiscall*)(void*, int32_t);
    void* qcomp = reinterpret_cast<FindCompFn>(0x00582440u)(comp_mgr, q_uid);
    if (!is_plausible_ptr(qcomp)) return 0;

    int8_t stg_cnt = reinterpret_cast<const int8_t*>(qcomp)[0x98];
    if (stg_cnt <= 0 || stg_cnt > 16) return 0;

    int got = 0;
    auto has_tm = [&](void* tm) -> bool {
        for (int k = 0; k < n_already; ++k) if (already[k] == tm) return true;
        for (int k = 0; k < n_blocked; ++k) if (blocked[k] == tm) return true;
        for (int k = 0; k < got; ++k) if (out_arr[k].team == tm) return true;
        return false;
    };
    auto try_push = [&](void* tm, int sort_pts, int rep) {
        if (got >= max_out || !is_plausible_ptr(tm) || has_tm(tm)) return;
        if (wc48_team_cont_uid(tm) != cont_uid) return;
        if (mh_is_auto_host_uid(cyc, mf_get_team_nation_uid(tm))) return;
        RankedGroupTeam rt{};
        rt.team     = tm;
        rt.team_uid = safe_get_uid(tm);
        rt.pts      = sort_pts;
        rt.rep      = rep;
        out_arr[got++] = rt;
    };

    // Scan from highest attached stage (final round / playoff / hexagonal) down to Stage 0!
    for (int s = static_cast<int>(stg_cnt) - 1; s >= 0 && got < max_out; --s) {
        void* stg = mf_comp_get_stage_safe(qcomp, static_cast<uint8_t>(s));
        if (!is_plausible_ptr(stg)) continue;
        uintptr_t svt = *reinterpret_cast<const uintptr_t*>(stg);

        if (svt == VA_WC48_LEAGUE_STAGE_VT) {
            uint8_t* lss = *reinterpret_cast<uint8_t* const*>(reinterpret_cast<const uint8_t*>(stg) + 0x24);
            if (is_plausible_ptr(lss) && (lss[0x0D] & 1u)) {
                reinterpret_cast<void (__thiscall*)(void*)>(VA_LEAGUE_STG_SORT)(stg);
            }
            uint8_t nr = reinterpret_cast<const uint8_t*>(stg)[0x20];
            uint8_t* rows = *reinterpret_cast<uint8_t* const*>(reinterpret_cast<const uint8_t*>(stg) + 0x1C);
            if (nr == 0u || nr > 64u || !is_plausible_ptr(rows)) continue;
            int total_pl = 0;
            for (uint8_t r = 0; r < nr; ++r) total_pl += static_cast<int>(rows[r * 0x4C + 0x14]);
            if (total_pl <= 0) continue;
            for (uint8_t r = 0; r < nr && got < max_out; ++r) {
                void* tm = *reinterpret_cast<void* const*>(rows + r * 0x4C);
                int fsc = wc48_read_team_fifa_score_live(nullptr, tm);
                try_push(tm, 200000 - static_cast<int>(r) * 2000, fsc);
            }
        } else if (svt == VA_WC48_GROUP_STAGE_VT) {
            int8_t ng = static_cast<int8_t>(reinterpret_cast<const uint8_t*>(stg)[0x30]);
            if (ng <= 0 || ng > 16) continue;
            for (int rk = 0; rk < 4 && got < max_out; ++rk) {
                RankedGroupTeam tier_buf[16]{};
                int nt = 0;
                int played_sum = 0;
                for (int g = 0; g < ng && nt < 16; ++g) {
                    if (mf_read_group_row(stg, g, rk, &tier_buf[nt])) {
                        played_sum += tier_buf[nt].played;
                        tier_buf[nt].rep = wc48_read_team_fifa_score_live(nullptr, tier_buf[nt].team);
                        ++nt;
                    }
                }
                if (played_sum <= 0 || nt == 0) continue;
                mf_sort_ranked_teams(tier_buf, nt, true);
                for (int i = 0; i < nt && got < max_out; ++i) {
                    try_push(tier_buf[i].team, 150000 - rk * 20000 - i * 500, tier_buf[i].rep);
                }
            }
        } else if (svt == VA_WC48_CUP_STAGE_VT) {
            // ONLY collect WINNERS (rec[6] == 0u) from CUP_STAGE! NEVER collect eliminated losers (rec[6] == 1u)!
            void* cw[32]{}; void* cl[32]{};
            int nw = 0, nl = 0;
            if (wc48_read_cup_stage_outcomes(stg, cw, &nw, cl, &nl) > 0) {
                for (int i = 0; i < nw && got < max_out; ++i) {
                    int fsc = wc48_read_team_fifa_score_live(nullptr, cw[i]);
                    try_push(cw[i], 180000, fsc);
                }
            }
        }
    }
    return got;
}

// Helper: collect best non-selected FIFA full-member teams of a specific confederation (1..6) by REAL FIFA Ranking + rep!
// Strictly honors blocked[] (playoff losers can NEVER re-enter via FIFA fallback!).
static int wc48_collect_confed_candidates(int32_t cont_uid, void** already, int n_already,
                                          void* const* blocked, int n_blocked,
                                          RankedGroupTeam* out_arr, int max_out) {
    DbTable* nat_db = *reinterpret_cast<DbTable**>(VA_NATION_DB_TABLE);
    if (!is_plausible_ptr(nat_db)) return 0;
    uint8_t* ndb = reinterpret_cast<uint8_t*>(nat_db);
    void* vec = *reinterpret_cast<void* const*>(ndb + 0x04);
    if (!is_plausible_ptr(vec)) return 0;
    int32_t cnt = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(vec) + 0x08);
    if (cnt <= 0 || cnt > 512) return 0;
    void** vvt = *reinterpret_cast<void***>(vec);
    if (!is_plausible_ptr(vvt)) return 0;
    using VecGetFn = void* (__thiscall*)(void*, int32_t);
    auto vget = reinterpret_cast<VecGetFn>(vvt[10]);

    int got = 0;
    for (int32_t i = 0; i < cnt && got < max_out; ++i) {
        uint8_t* nat = reinterpret_cast<uint8_t*>(vget(vec, i));
        if (!is_plausible_ptr(nat)) continue;
        if (nat[0xE8] == 0u) continue; // FIFA full members only!
        void* cont = *reinterpret_cast<void* const*>(nat + 0xC8);
        if (!is_plausible_ptr(cont) || safe_get_uid(cont) != cont_uid) continue;
        void* tm = mf_get_senior_team_of_nation(nat);
        if (!tm) continue;
        bool dup = false;
        for (int k = 0; k < n_already; ++k) if (already[k] == tm) { dup = true; break; }
        for (int k = 0; k < n_blocked && !dup; ++k) if (blocked[k] == tm) { dup = true; break; }
        if (dup) continue;

        RankedGroupTeam rt{};
        rt.team     = tm;
        rt.team_uid = safe_get_uid(tm);
        int fscore  = wc48_read_team_fifa_score_live(nat, tm);
        rt.rep      = fscore;
        rt.pts      = fscore;
        out_arr[got++] = rt;
    }
    mf_sort_ranked_teams(out_arr, got, false);
    return got;
}

// Audit telemetry snapshot for season_audit.log
struct Wc48AuditSnapshot {
    uint16_t year;
    int      total_teams;
    int      from_hosts;
    int      from_live_q;
    int      from_wcq_table;
    int      from_fifa_fb;
    int      from_ipo;
    int      confed_viol;
    int      uefa_bad_groups;
    int      c_cnt[7];
    int32_t  nat_uids[48];
    int      afc_qual_cnt;
    int32_t  afc_qual_nat_uids[12];
    char     afc_qual_sources[12][48];
    int      afc_r3_elim_cnt;
    int32_t  afc_r3_elim_uids[8];
};
static Wc48AuditSnapshot g_wc48_last_audit = {};

// Pure cycle-year resolver for all 6 WC confederation qualifiers (100100..100105):
//   * Uses parent WORLD_CUP->year directly whenever valid (>= 1998), preserving exact WC 2002..2022 vs 2026+!
//   * Fallback maps any qualifier year cleanly to its next WC year (4k+2 >= qual_yr):
//       2019/2020/2021/2022 -> 2022 (classic 32-team); 2023/2024/2025/2026 -> 2026 (WC-48)!
static inline uint16_t wc48_resolve_cycle_year_pure(uint16_t parent_yr, uint16_t qual_yr) {
    if (parent_yr >= 1998u && parent_yr <= 2200u) return parent_yr;
    if (qual_yr >= 1998u && qual_yr <= 2200u) {
        return static_cast<uint16_t>(((qual_yr + 1u) / 4u) * 4u + 2u);
    }
    return 2026u;
}

static inline uint16_t wc48_resolve_parent_wc_year(void* qcomp) {
    if (!is_plausible_ptr(qcomp)) return 0u;
    uint8_t* wb = reinterpret_cast<uint8_t*>(qcomp);
    void* parent = *reinterpret_cast<void* const*>(wb + 0xD4);
    uint16_t py = (is_plausible_ptr(parent) && safe_get_uid(parent) == MF_UID_WORLD_CUP)
        ? mf_comp_year(parent) : 0u;
    return wc48_resolve_cycle_year_pure(py, mf_comp_year(qcomp));
}

// --- A. WC_WORLD_CUP::pick_teams (0x00C42E20): build 48-team 12x4 GROUP_STAGE ---
struct Wc48PickCtx {
    void* wc;
    bool  handled;
};

static void __cdecl wc48_pick_teams_inner(void* raw) {
    auto* c = reinterpret_cast<Wc48PickCtx*>(raw);
    c->handled = false;
    void* wc = c->wc;
    if (!is_plausible_ptr(wc) || safe_get_uid(wc) != MF_UID_WORLD_CUP) return;
    uint16_t yr = mf_comp_year(wc);
    if (!mf_wc48_active_for_cycle(yr) || yr < 2026u) return;

    uint8_t* wb = reinterpret_cast<uint8_t*>(wc);
    MultiHostCycle cyc = mh_resolve_cycle(MF_UID_WORLD_CUP, yr);
    Wc48QuotaPlan q = wc48_compute_quotas(cyc);

    void*   sel[48]     = {};
    uint8_t is_host[48] = {};
    int     n_sel       = 0;
    int     c_got[7]    = {}; // index 1..6 = CAF, AFC, UEFA, CONCACAF, OFC, CONMEBOL

    // v0.5.12: Collect global playoff audit FIRST (live IPO winners, strict playoff-loser blacklist, OFC 1st & 2nd!)
    void* live_ipo_win[4]   = {};
    int   n_live_ipo_win    = 0;
    void* global_po_los[64] = {};
    int   n_global_po_los   = 0;
    void* ofc_direct_tm     = nullptr;
    void* ofc_runner_up_tm  = nullptr;
    wc48_collect_live_playoff_audit(live_ipo_win, &n_live_ipo_win,
                                    global_po_los, &n_global_po_los,
                                    &ofc_direct_tm, &ofc_runner_up_tm);

    auto is_po_loser = [&](void* tm) -> bool {
        if (!is_plausible_ptr(tm)) return false;
        for (int k = 0; k < n_global_po_los; ++k) if (global_po_los[k] == tm) return true;
        return false;
    };
    auto is_live_ipo_winner = [&](void* tm) -> bool {
        if (!is_plausible_ptr(tm)) return false;
        for (int k = 0; k < n_live_ipo_win; ++k) if (live_ipo_win[k] == tm) return true;
        return false;
    };

    auto try_add = [&](void* tm, bool host_flg, bool allow_po_check = true) -> bool {
        if (!is_plausible_ptr(tm) || n_sel >= 48) return false;
        if (allow_po_check && !host_flg && is_po_loser(tm)) return false;
        for (int k = 0; k < n_sel; ++k) if (sel[k] == tm) return false;
        sel[n_sel]     = tm;
        is_host[n_sel] = host_flg ? 1u : 0u;
        ++n_sel;
        int32_t cu = wc48_team_cont_uid(tm);
        if (cu >= 1 && cu <= 6 && !host_flg) c_got[cu]++;
        return true;
    };

    Wc48AfcStageEntry afc_r3[16]{};
    Wc48AfcStageEntry afc_r2[64]{};
    int32_t afc_po_win_uids[8]{};
    int32_t afc_po_los_uids[8]{};
    int n_afc_r3 = 0, n_afc_r2 = 0, n_afc_pw = 0, n_afc_pl = 0;
    wc48_collect_live_afc_tables(cyc, afc_r3, &n_afc_r3, afc_r2, &n_afc_r2,
                                 afc_po_win_uids, &n_afc_pw, afc_po_los_uids, &n_afc_pl);

    // 1. Add ALL auto-qualified hosts first (USA/MEX/CAN 2026, ESP/POR/MAR 2030, KSA 2034, ...)
    for (int i = 0; i < cyc.auto_qual_count; ++i) {
        void* nat = mf_find_nation_by_uid(cyc.host_uids[i]);
        void* tm  = mf_get_senior_team_of_nation(nat);
        try_add(tm, true, false);
    }

    // 1b. OFC (100100) Champion gets 1 GUARANTEED DIRECT BERTH (never blocked or sent to IPO!)
    if (q.direct_ofc > 0 && is_plausible_ptr(ofc_direct_tm) &&
        !mh_is_auto_host_uid(cyc, mf_get_team_nation_uid(ofc_direct_tm))) {
        try_add(ofc_direct_tm, false, false);
    }

    // 2. Pull all live direct qualified teams from [wc + 0x118] (earned directly in the 6 WC_* qualifiers!)
    //    Reserve live IPO winners for Step 4 so they NEVER consume a confederation's direct quota,
    //    and strictly reject any team in global_po_los[]!
    int16_t qcnt = *reinterpret_cast<const int16_t*>(wb + 0x120);
    if (qcnt > 0 && qcnt <= 256) {
        void* qvec = wb + 0x118;
        void** qvt = *reinterpret_cast<void***>(qvec);
        if (is_plausible_ptr(qvt)) {
            using VecGetFn = void* (__thiscall*)(void*, int);
            auto qget = reinterpret_cast<VecGetFn>(qvt[10]);
            for (int i = 0; i < qcnt && n_sel < 46; ++i) {
                uint8_t* ent = reinterpret_cast<uint8_t*>(qget(qvec, i));
                if (!is_plausible_ptr(ent)) continue;
                void* tm = *reinterpret_cast<void**>(ent);
                if (!is_plausible_ptr(tm)) continue;
                if (mh_is_auto_host_uid(cyc, mf_get_team_nation_uid(tm))) continue;
                if (is_po_loser(tm)) continue;
                if (is_live_ipo_winner(tm)) continue; // Reserved for Step 4 IPO slot!
                int32_t cu = wc48_team_cont_uid(tm);
                if (cu == MF_CONT_AFC && (n_afc_r3 > 0 || n_afc_r2 > 0)) continue;
                int cap = (cu == MF_CONT_UEFA) ? q.direct_uefa :
                          (cu == MF_CONT_CAF)  ? q.direct_caf  :
                          (cu == MF_CONT_AFC)  ? q.direct_afc  :
                          (cu == MF_CONT_CONMEBOL) ? q.direct_conmebol :
                          (cu == MF_CONT_CONCACAF) ? q.direct_concacaf :
                          (cu == MF_CONT_OFC)  ? q.direct_ofc  : 0;
                if (cu >= 1 && cu <= 6 && c_got[cu] < cap) {
                    try_add(tm, false);
                }
            }
        }
    }

    // 3. Reconcile exact FIFA-48 direct quotas per confederation & collect the 6 Intercontinental PO entrants:
    const int want_dir[7] = { 0, q.direct_caf, q.direct_afc, q.direct_uefa, q.direct_concacaf, q.direct_ofc, q.direct_conmebol };
    const int want_ipo[7] = { 0, q.ipo_entrants_caf, q.ipo_entrants_afc, 0, q.ipo_entrants_nam, q.ipo_entrants_ofc, q.ipo_entrants_sam };
    RankedGroupTeam ipo6[6]{};
    int n_ipo = 0;
    int src_hosts = cyc.auto_qual_count;
    int src_liveq = n_sel - src_hosts;
    int src_wcqt  = 0;
    int src_fifa  = 0;
    Wc48AfcQualResult afc_res{};

    // Build combined blocked list for fallback/table scans (all playoff losers + reserved live IPO winners)
    void* scan_blocked[72] = {};
    int   n_scan_blocked   = 0;
    for (int k = 0; k < n_global_po_los && n_scan_blocked < 68; ++k) scan_blocked[n_scan_blocked++] = global_po_los[k];
    for (int k = 0; k < n_live_ipo_win  && n_scan_blocked < 72; ++k) scan_blocked[n_scan_blocked++] = live_ipo_win[k];

    for (int cu = 1; cu <= 6; ++cu) {
        if (cu == MF_CONT_AFC) {
            RankedGroupTeam afc_cands[64]{};
            int n_ac = wc48_collect_confed_candidates(MF_CONT_AFC, sel, n_sel, scan_blocked, n_scan_blocked, afc_cands, 64);
            Wc48AfcStageEntry fifa_pool[64]{};
            int n_fp = 0;
            for (int i = 0; i < n_ac && n_fp < 64; ++i) {
                int32_t nuid = mf_get_team_nation_uid(afc_cands[i].team);
                if (mh_is_auto_host_uid(cyc, nuid)) continue;
                fifa_pool[n_fp].team       = afc_cands[i].team;
                fifa_pool[n_fp].team_uid   = afc_cands[i].team_uid;
                fifa_pool[n_fp].nat_uid    = nuid;
                fifa_pool[n_fp].fifa_score = afc_cands[i].rep;
                ++n_fp;
            }
            // v0.6.2: Filter out live IPO winners (reserved for Step 4!) & playoff losers BEFORE AFC direct selection!
            Wc48AfcStageEntry afc_r3_flt[16]{};
            int n_r3_flt = 0;
            for (int i = 0; i < n_afc_r3 && n_r3_flt < 16; ++i) {
                if (is_live_ipo_winner(afc_r3[i].team) || is_po_loser(afc_r3[i].team)) continue;
                afc_r3_flt[n_r3_flt++] = afc_r3[i];
            }
            Wc48AfcStageEntry afc_r2_flt[64]{};
            int n_r2_flt = 0;
            for (int i = 0; i < n_afc_r2 && n_r2_flt < 64; ++i) {
                if (is_live_ipo_winner(afc_r2[i].team) || is_po_loser(afc_r2[i].team)) continue;
                afc_r2_flt[n_r2_flt++] = afc_r2[i];
            }
            int need_dir_afc = (want_dir[MF_CONT_AFC] > c_got[MF_CONT_AFC]) ? (want_dir[MF_CONT_AFC] - c_got[MF_CONT_AFC]) : 0;
            wc48_select_afc_qualifiers_pure(afc_r3_flt, n_r3_flt, afc_r2_flt, n_r2_flt,
                                            fifa_pool, n_fp, need_dir_afc, want_ipo[MF_CONT_AFC], &afc_res,
                                            afc_po_win_uids, n_afc_pw, afc_po_los_uids, n_afc_pl);
            for (int i = 0; i < afc_res.direct_count && n_sel < 46; ++i) {
                if (try_add(afc_res.direct[i].team, false)) {
                    if (strncmp(afc_res.direct[i].source, "FIFA", 4) == 0) ++src_fifa;
                    else ++src_wcqt;
                }
            }
            for (int i = 0; i < afc_res.ipo_count && n_ipo < 6; ++i) {
                if (is_po_loser(afc_res.ipo[i].team) || is_live_ipo_winner(afc_res.ipo[i].team)) continue;
                RankedGroupTeam rt{};
                rt.team     = afc_res.ipo[i].team;
                rt.team_uid = afc_res.ipo[i].team_uid;
                rt.rep      = afc_res.ipo[i].fifa_score;
                rt.pts      = afc_res.ipo[i].fifa_score;
                ipo6[n_ipo++] = rt;
            }
            if (g_mf_cfg.log_events) {
                for (int i = 0; i < afc_res.direct_count; ++i) {
                    log_newgame_diag("WC48_AFC_QUAL[%d/%d]: yr=%u nat_uid=%d team_uid=%d score=%d source=%s",
                                     i + 1, afc_res.direct_count, static_cast<unsigned>(yr),
                                     afc_res.direct[i].nat_uid, afc_res.direct[i].team_uid,
                                     afc_res.direct[i].fifa_score, afc_res.direct[i].source);
                }
                if (afc_res.ipo_count > 0) {
                    log_newgame_diag("WC48_AFC_IPO: yr=%u nat_uid=%d team_uid=%d score=%d source=%s (r3_4th_excl=%d po_los_excl=%d)",
                                     static_cast<unsigned>(yr), afc_res.ipo[0].nat_uid,
                                     afc_res.ipo[0].team_uid, afc_res.ipo[0].fifa_score,
                                     afc_res.ipo[0].source, afc_res.r3_eliminated_count, afc_res.po_eliminated_count);
                }
            }
            continue;
        }

        // Pass 3a: actual live qualifier standings from 100100..100105 (playoff losers strictly excluded!)
        RankedGroupTeam wcq_cands[64]{};
        int n_wcq = wc48_collect_live_wcq_standings(cu, cyc, sel, n_sel, scan_blocked, n_scan_blocked, wcq_cands, 64);
        int wi = 0;
        while (c_got[cu] < want_dir[cu] && wi < n_wcq && n_sel < 46) {
            if (try_add(wcq_cands[wi++].team, false)) ++src_wcqt;
        }
        int ipo_got_cu = 0;
        // For OFC IPO slot, prioritize the exact OFC Stage 0 Runner-Up (2nd place) if not already eliminated/picked!
        if (cu == MF_CONT_OFC && want_ipo[cu] > 0 && is_plausible_ptr(ofc_runner_up_tm) &&
            !is_po_loser(ofc_runner_up_tm) && !is_live_ipo_winner(ofc_runner_up_tm) && n_ipo < 6) {
            RankedGroupTeam rt{};
            rt.team     = ofc_runner_up_tm;
            rt.team_uid = safe_get_uid(ofc_runner_up_tm);
            rt.rep      = wc48_read_team_fifa_score_live(nullptr, ofc_runner_up_tm);
            rt.pts      = rt.rep;
            ipo6[n_ipo++] = rt;
            ++ipo_got_cu;
        }
        while (ipo_got_cu < want_ipo[cu] && wi < n_wcq && n_ipo < 6) {
            ipo6[n_ipo++] = wcq_cands[wi++];
            ++ipo_got_cu;
        }

        // Pass 3b: real FIFA Ranking (NATION+0x11E / TEAM+0x6C) fallback ONLY for any unfilled slots!
        //          Playoff losers remain STRICTLY EXCLUDED (can NEVER sneak back in via FIFA fallback!).
        if (c_got[cu] < want_dir[cu] || ipo_got_cu < want_ipo[cu]) {
            RankedGroupTeam cands[64]{};
            int nc = wc48_collect_confed_candidates(cu, sel, n_sel, scan_blocked, n_scan_blocked, cands, 64);
            int ci = 0;
            while (c_got[cu] < want_dir[cu] && ci < nc && n_sel < 46) {
                if (try_add(cands[ci++].team, false)) ++src_fifa;
            }
            while (ipo_got_cu < want_ipo[cu] && ci < nc && n_ipo < 6) {
                bool dup_ipo = false;
                for (int k = 0; k < n_ipo; ++k) if (ipo6[k].team == cands[ci].team) { dup_ipo = true; break; }
                if (!dup_ipo) { ipo6[n_ipo++] = cands[ci]; ++ipo_got_cu; }
                ++ci;
            }
        }
    }

    // 4. Fill the 2 Intercontinental Play-off spots (46 + 2 = 48):
    //    FIRST honor ALL live pitch-won Intercontinental Playoff winners (WC_SA Stage 1 & WC_ASIA Stage 4),
    //    unconditionally (allow_po_check=false — a pitch-won IPO winner NEVER gets dropped!).
    //    Then ONLY resolve any remaining IPO spot(s) if fewer than 2 live playoffs ran!
    int src_ipo = 0;
    for (int i = 0; i < n_live_ipo_win && src_ipo < 2 && n_sel < 48; ++i) {
        if (try_add(live_ipo_win[i], false, false)) ++src_ipo;
    }
    if (src_ipo < 2 && n_ipo >= 2) {
        // Pad ipo6 to 6 entries if fewer than 6 non-eliminated IPO candidates remain
        RankedGroupTeam ipo_win[2]{};
        if (n_ipo == 6) {
            wc48_resolve_intercontinental_po(ipo6, static_cast<uint32_t>(yr * 7919u), ipo_win);
        } else {
            mf_sort_ranked_teams(ipo6, n_ipo, false);
            ipo_win[0] = ipo6[0];
            ipo_win[1] = ipo6[1];
        }
        if (src_ipo < 2 && n_sel < 48 && try_add(ipo_win[0].team, false, true)) ++src_ipo;
        if (src_ipo < 2 && n_sel < 48 && try_add(ipo_win[1].team, false, true)) ++src_ipo;
    }

    // Top up to exact 48 if needed before confederation-balanced pot draw (playoff losers STILL excluded!)
    if (n_sel < 48) {
        RankedGroupTeam extra[64]{};
        int ne = wc48_collect_confed_candidates(MF_CONT_UEFA, sel, n_sel, global_po_los, n_global_po_los, extra, 64);
        for (int i = 0; i < ne && n_sel < 48; ++i) {
            if (try_add(extra[i].team, false, true)) ++src_fifa;
        }
    }

    // 5. Pot Seeding (4x12 by real FIFA score, hosts in Pot 1) + Confederation-Balanced 12x4 Group Draw!
    Wc48FinalistEntry entries[48]{};
    Wc48FinalistEntry drawn48[48]{};
    for (int i = 0; i < n_sel && i < 48; ++i) {
        entries[i].team       = sel[i];
        entries[i].team_uid   = safe_get_uid(sel[i]);
        entries[i].nat_uid    = mf_get_team_nation_uid(sel[i]);
        entries[i].cont_uid   = wc48_team_cont_uid(sel[i]);
        entries[i].fifa_score = wc48_read_team_fifa_score_live(nullptr, sel[i]);
        entries[i].is_host    = (is_host[i] != 0u);
    }
    int confed_viol = 0;
    if (n_sel == 48) {
        confed_viol = wc48_draw_groups_12x4_pure(entries, static_cast<uint32_t>(yr * 2654435761u), drawn48);
    } else {
        memcpy(drawn48, entries, sizeof(drawn48));
    }

    // Build native FmTeamVec in EXACT row-major group order [G0_0..G0_3, ..., G11_0..G11_3] (pots == nullptr!)
    FmTeamVec tvec;
    fm_team_vec_init(&tvec);
    for (int i = 0; i < n_sel && i < 48; ++i) fm_team_vec_push(&tvec, drawn48[i].team);
    if (tvec.count < 48u) {
        using FillFn = void (__thiscall*)(void*, void*, int16_t, int32_t);
        reinterpret_cast<FillFn>(0x00ACDEF0u)(wc, &tvec, 48, 0);
    }

    // Record compact audit snapshot for season_audit.log
    memset(&g_wc48_last_audit, 0, sizeof(g_wc48_last_audit));
    g_wc48_last_audit.year           = yr;
    g_wc48_last_audit.total_teams    = static_cast<int>(tvec.count);
    g_wc48_last_audit.from_hosts     = src_hosts;
    g_wc48_last_audit.from_live_q    = src_liveq;
    g_wc48_last_audit.from_wcq_table = src_wcqt;
    g_wc48_last_audit.from_fifa_fb   = src_fifa;
    g_wc48_last_audit.from_ipo       = src_ipo;
    g_wc48_last_audit.confed_viol    = confed_viol;
    {
        int cv_a = 0, ub_a = 0, hc_a = 0, dp_a = 0;
        wc48_audit_draw_12x4_pure(drawn48, &cv_a, &ub_a, &hc_a, &dp_a);
        g_wc48_last_audit.uefa_bad_groups = ub_a;
    }
    g_wc48_last_audit.afc_qual_cnt    = afc_res.direct_count;
    for (int i = 0; i < afc_res.direct_count && i < 12; ++i) {
        g_wc48_last_audit.afc_qual_nat_uids[i] = afc_res.direct[i].nat_uid;
        strncpy(g_wc48_last_audit.afc_qual_sources[i], afc_res.direct[i].source, 47);
    }
    g_wc48_last_audit.afc_r3_elim_cnt = afc_res.r3_eliminated_count;
    for (int i = 0; i < afc_res.r3_eliminated_count && i < 8; ++i) {
        g_wc48_last_audit.afc_r3_elim_uids[i] = afc_res.r3_eliminated_uids[i];
    }
    for (int i = 0; i < 48 && i < static_cast<int>(tvec.count); ++i) {
        void* tm = tvec.data ? tvec.data[i] : nullptr;
        g_wc48_last_audit.nat_uids[i] = mf_get_team_nation_uid(tm);
        int32_t cu = wc48_team_cont_uid(tm);
        if (cu >= 1 && cu <= 6) g_wc48_last_audit.c_cnt[cu]++;
    }

    using GameNewFn = void*   (__cdecl*)(uint32_t);
    using GsCtorFn  = void*   (__thiscall*)(void*, uint8_t, void*, const uint8_t*);
    using AttachFn  = uint8_t (__thiscall*)(void*, void*, uint8_t);

    void* gs_mem = reinterpret_cast<GameNewFn>(VA_GAME_NEW)(0x34u);
    // Pass pots == nullptr so GROUP_STAGE preserves our exact confederation-balanced 12x4 groups (matches vanilla 0x00C4324B!)
    void* gs = gs_mem ? reinterpret_cast<GsCtorFn>(VA_MF_GS_CTOR)(gs_mem, 0u, &tvec, nullptr) : nullptr;
    if (gs) {
        reinterpret_cast<AttachFn>(VA_COMP_ATTACH_STAGE)(wc, gs, 1u);
        c->handled = true;
        if (g_mf_cfg.log_events) {
            log_newgame_diag("WC48_STAGE0: yr=%u teams=%u hosts=%d live_q=%d wcq_tbl=%d fifa_fb=%d ipo=%d confed_viol=%d (UEFA=%d CAF=%d AFC=%d SAM=%d NAM=%d OFC=%d) -> 12x4 GROUP_STAGE attached!",
                             static_cast<unsigned>(yr), static_cast<unsigned>(tvec.count),
                             src_hosts, src_liveq, src_wcqt, src_fifa, src_ipo, confed_viol,
                             g_wc48_last_audit.c_cnt[MF_CONT_UEFA], g_wc48_last_audit.c_cnt[MF_CONT_CAF],
                             g_wc48_last_audit.c_cnt[MF_CONT_AFC], g_wc48_last_audit.c_cnt[MF_CONT_CONMEBOL],
                             g_wc48_last_audit.c_cnt[MF_CONT_CONCACAF], g_wc48_last_audit.c_cnt[MF_CONT_OFC]);
        }
    }
    fm_team_vec_destroy(&tvec);
}

static void __fastcall hook_wc48_pick_teams(void* wc, void* /*edx*/) {
    if (is_plausible_ptr(wc) && mf_wc48_active_for_cycle(mf_comp_year(wc))) {
        Wc48PickCtx ctx{ wc, false };
        if (run_guarded_call(&wc48_pick_teams_inner, &ctx) && ctx.handled) {
            return;
        }
    }
    if (g_orig_wc48_pick) g_orig_wc48_pick(wc);
}

// --- B. WC_WORLD_CUP::stage1_placeholder (0x00C42660): defer Stage 1 until 12 groups finish ---
struct Wc48Stg1DeferCtx {
    void* wc;
    bool  handled;
};

static void __cdecl wc48_defer_stage1_inner(void* raw) {
    auto* c = reinterpret_cast<Wc48Stg1DeferCtx*>(raw);
    c->handled = false;
    if (!is_plausible_ptr(c->wc) || safe_get_uid(c->wc) != MF_UID_WORLD_CUP) return;
    uint16_t yr = mf_comp_year(c->wc);
    if (!mf_wc48_active_for_cycle(yr) || yr < 2026u) return;
    reinterpret_cast<void (__thiscall*)(void*)>(VA_MF_COMP_POST_STAGE1_C)(c->wc);
    c->handled = true;
}

static void __fastcall hook_wc48_stage1_placeholder(void* wc, void* /*edx*/) {
    if (is_plausible_ptr(wc) && mf_wc48_active_for_cycle(mf_comp_year(wc))) {
        Wc48Stg1DeferCtx ctx{ wc, false };
        if (run_guarded_call(&wc48_defer_stage1_inner, &ctx) && ctx.handled) {
            return;
        }
    }
    if (g_orig_wc48_stg1_ph) g_orig_wc48_stg1_ph(wc);
}

// --- C. WC_WORLD_CUP::slot[72] (on_stage_done): build 32-team R32 CUP_STAGE after 12 groups finish! ---
struct Wc48StageDoneCtx {
    void* wc;
    void* stage;
    bool  handled;
};

static void __cdecl wc48_on_stage_done_inner(void* raw) {
    auto* c = reinterpret_cast<Wc48StageDoneCtx*>(raw);
    c->handled = false;
    if (!is_plausible_ptr(c->wc) || !is_plausible_ptr(c->stage)) return;
    if (safe_get_uid(c->wc) != MF_UID_WORLD_CUP) return;
    uint8_t stg_idx = reinterpret_cast<const uint8_t*>(c->stage)[0x08];
    if (stg_idx == 1u) {
        // Stage 1 (WC-48 Final KO) done -> immediately record Champion, Runner-Up & 3rd Place into COMP_HISTORY!
        mf_record_cup_stage_winner_once(c->wc, c->stage);
        c->handled = true;
        return;
    }
    if (stg_idx != 0u) return;

    uint8_t ng = reinterpret_cast<const uint8_t*>(c->stage)[0x30];
    if (ng != 12u) return; // Safety: old 8-group save untouched!

    RankedGroupTeam winners[12]{}, runners[12]{}, thirds[12]{};
    for (int g = 0; g < 12; ++g) {
        if (!mf_read_group_row(c->stage, g, 0, &winners[g])) return;
        if (!mf_read_group_row(c->stage, g, 1, &runners[g])) return;
        if (!mf_read_group_row(c->stage, g, 2, &thirds[g]))  return;
    }

    RankedGroupTeam thirds_sorted[12];
    memcpy(thirds_sorted, thirds, sizeof(thirds));
    mf_sort_ranked_teams(thirds_sorted, 12, false);

    int best8_grps[8];
    for (int i = 0; i < 8; ++i) best8_grps[i] = thirds_sorted[i].group_idx;

    Wc48BracketSlot slots32[32]{};
    if (!wc48_build_r32_bracket(best8_grps, slots32)) return;

    FmTeamVec ko_vec;
    fm_team_vec_init(&ko_vec);
    for (int i = 0; i < 32; ++i) {
        int g = slots32[i].group_idx;
        int r = slots32[i].rank_in_group;
        void* tm = (r == 0) ? winners[g].team : ((r == 1) ? runners[g].team : thirds[g].team);
        fm_team_vec_push(&ko_vec, tm);
    }

    using GameNewFn = void*   (__cdecl*)(uint32_t);
    using CupCtorFn = void*   (__thiscall*)(void*, uint8_t, void*, void*, uint8_t);
    using AttachFn  = uint8_t (__thiscall*)(void*, void*, uint8_t);
    void* cs_mem = reinterpret_cast<GameNewFn>(VA_GAME_NEW)(0x30u);
    void* cs = cs_mem ? reinterpret_cast<CupCtorFn>(VA_CUP_STAGE_CTOR)(cs_mem, 1u, &ko_vec, nullptr, 0u) : nullptr;
    if (cs) {
        reinterpret_cast<AttachFn>(VA_COMP_ATTACH_STAGE)(c->wc, cs, 1u);
        c->handled = true;
        if (g_mf_cfg.log_events) {
            log_newgame_diag("WC48_STAGE1: yr=%u best8_3rd={%c,%c,%c,%c,%c,%c,%c,%c} -> 32-team R32 CUP_STAGE attached!",
                             static_cast<unsigned>(mf_comp_year(c->wc)),
                             'A' + best8_grps[0], 'A' + best8_grps[1], 'A' + best8_grps[2], 'A' + best8_grps[3],
                             'A' + best8_grps[4], 'A' + best8_grps[5], 'A' + best8_grps[6], 'A' + best8_grps[7]);
        }
    }
    fm_team_vec_destroy(&ko_vec);
}

static void __fastcall hook_wc48_slot72_on_stage_done(void* wc, void* /*edx*/, void* stage) {
    if (is_plausible_ptr(wc) && is_plausible_ptr(stage) && mf_wc48_active_for_cycle(mf_comp_year(wc))) {
        Wc48StageDoneCtx ctx{ wc, stage, false };
        if (run_guarded_call(&wc48_on_stage_done_inner, &ctx) && ctx.handled) {
            return;
        }
    }
    if (g_orig_wc48_slot72) g_orig_wc48_slot72(wc, stage);
}

// --- D. WC_WORLD_CUP::slot[71] (0x00C45460): 12-group GROUP_STAGE + 32-team 6-round CUP_STAGE ---
struct Wc48Slot71Ctx {
    void*     wc;
    uint8_t   stg_idx;
    uint16_t* p_cnt;
    void*     out_settings;
};

static void __cdecl wc48_slot71_inner(void* raw) {
    auto* c = reinterpret_cast<Wc48Slot71Ctx*>(raw);
    c->out_settings = nullptr;
    void* wc = c->wc;
    if (!is_plausible_ptr(wc) || safe_get_uid(wc) != MF_UID_WORLD_CUP) return;
    uint16_t yr = mf_comp_year(wc);
    if (!mf_wc48_active_for_cycle(yr) || yr < 2026u) return;

    Wc48CycleCalendar cal{};
    wc48_build_cycle_calendar_pure(yr, &cal);

    using GameNewFn       = void* (__cdecl*)(uint32_t);
    using GsSettingsCtor  = void* (__thiscall*)(void*);
    using SetStageNameFn  = void  (__thiscall*)(void*, uint8_t);
    using GsBestPlacedFn  = void  (__thiscall*)(void*, uint8_t, int32_t, uint8_t, int32_t, uint8_t);
    using GsAddGroupFn    = void  (__thiscall*)(void*, int32_t, void*);
    using LssCtorFn       = void* (__thiscall*)(void*);
    using LsBuilderCtor   = void  (__thiscall*)(void*, uint16_t, void*, void*);
    using LsBuilderDtor   = void  (__thiscall*)(void*);
    using LsSetDiscFn     = void  (__thiscall*)(void*, const uint8_t*, const uint8_t*, const uint8_t*);
    using LsSetDrawFn     = void  (__thiscall*)(void*, uint8_t, uint16_t, uint8_t);
    using LsAddDateFn     = void  (__thiscall*)(void*, uint8_t, uint8_t, uint16_t, uint16_t, uint8_t, uint8_t);
    using LsAddCondFn     = void  (__thiscall*)(void*, uint8_t, const void*);
    using CssCtorFn       = void* (__thiscall*)(void*);
    using CsBuilderCtor   = void  (__thiscall*)(void*, uint16_t, void*, void*);
    using CsSetRoundFn    = void  (__thiscall*)(void*, uint8_t);
    using CsSetDrawFn     = void  (__thiscall*)(void*, void*);
    using CsSetDateFn     = void  (__thiscall*)(void*, uint16_t, uint8_t, uint8_t, uint16_t, uint8_t, uint8_t);
    using CsLinkPrevFn    = void  (__thiscall*)(void*, uint16_t, uint8_t, uint8_t);
    using CsSetETFn       = void  (__thiscall*)(void*, uint8_t, uint8_t, int32_t, int32_t);
    using CsCommitFn      = void  (__thiscall*)(void*);
    using CsDtorFn        = void  (__thiscall*)(void*);

    auto gnew = reinterpret_cast<GameNewFn>(VA_GAME_NEW);

    if (c->stg_idx == 0u) {
        // Stage 0: 12 groups (A..L) x 4 teams + 8 best 3rd-placed teams (Jun 11 .. Jun 27)
        void* gss_mem = gnew(0x24u);
        if (!gss_mem) return;
        uint8_t* gss = reinterpret_cast<uint8_t*>(reinterpret_cast<GsSettingsCtor>(VA_MF_GS_SETTINGS_CTOR)(gss_mem));
        gss[0x08] = 12u; // 12 groups A..L!
        gss[0x09] = 0u;
        reinterpret_cast<SetStageNameFn>(VA_MF_GS_SET_STAGE_NAME)(gss, 0x49u);
        // v0.4.1.8 CRITICAL BINARY FIX (disasm 0x00B5BAA2 vs 0x00C45510):
        //   Bit 0x0200 forces GROUP_STAGE::draw to overwrite pots by rep/100 and re-draw randomly
        //   ignoring confederations! Setting 0x0000u (matching vanilla WC_WORLD_CUP::slot71 @ 0x00C45510)
        //   enters 0x00B5BBB5 and copies our exact 12x4 confederation-separated row-major draw verbatim!
        *reinterpret_cast<uint16_t*>(gss + 0x0A) = 0x0000u;
        reinterpret_cast<GsBestPlacedFn>(VA_MF_GS_ADD_BEST_PLACED)(gss, 8u, -1, 0u, -1, 1u); // Top 8 best 3rd!

        static const uint8_t kDiscA[4] = { 0, 0, 6, 7 };
        static const uint8_t kDiscB[4] = { 5, 5, 6, 7 };
        static const uint8_t kDiscC[4] = { 0, 0, 6, 7 };

        for (int g = 0; g < 12; ++g) {
            void* lss_mem = gnew(0xA8u);
            if (!lss_mem) break;
            uint8_t* lss = reinterpret_cast<uint8_t*>(reinterpret_cast<LssCtorFn>(VA_LSS_CTOR)(lss_mem));
            uint8_t builder[0x60] = {};
            // v0.4.1.5 Fix: pass exact tournament year `yr` (NOT 2000u!) so 0x00AF5280(yr) - 0x00AF5280(yr) == 0 -> ZERO weekday/leap-year shift!
            reinterpret_cast<LsBuilderCtor>(VA_LS_CTOR)(builder, yr, wc, lss);

            *reinterpret_cast<uint32_t*>(lss + 0x04) = 0u;
            *reinterpret_cast<uint16_t*>(lss + 0x08) = 0u;
            lss[0x0A] = 1u;
            lss[0x0B] = 4u;
            *reinterpret_cast<uint16_t*>(lss + 0x0C) = 4u;
            lss[0x11] = 2u; // Top 2 direct
            lss[0x12] = 0u;
            lss[0x13] = 0u;
            lss[0x14] = 0u;
            lss[0x15] = 3u;
            lss[0x18] = 1u;
            lss[0x2C] = 9u;
            lss[0x2D] = 8u;
            lss[0x2E] = 0u;

            // FIFA tiebreakers: Points -> GD -> GF
            void* tb_arr = lss + 0x1C;
            void** tb_vt = *reinterpret_cast<void***>(tb_arr);
            auto tb_push = reinterpret_cast<void (__thiscall*)(void*, uint8_t)>(tb_vt[0]);
            tb_push(tb_arr, 0u);
            tb_push(tb_arr, 1u);
            tb_push(tb_arr, 3u);

            reinterpret_cast<LsSetDiscFn>(VA_MF_LS_SET_RULE_ARR)(lss, kDiscA, kDiscB, kDiscC);
            uint32_t qcond[4] = { 0x01117604u, 0x011175F8u, 0x06u /* R32 */, 0xFFFFFFFFu };
            reinterpret_cast<LsAddCondFn>(VA_MF_LS_ADD_RULE_COND)(lss, 5u, qcond);

            // v0.4.1.5 Fix: exact per-cycle Gregorian dates (`yr`, arg5=0u) + host-nation neutral venues (6..15)!
            reinterpret_cast<LsSetDrawFn>(VA_MF_LS_SET_DRAW_RULE)(builder, 0u, 1900u, 8u);
            for (int md = 0; md < 3; ++md) {
                uint16_t hhmm = (g & 1) ? 2000u : 1700u;
                uint8_t venue_type = static_cast<uint8_t>(6u + ((g * 3 + md) % 10));
                reinterpret_cast<LsAddDateFn>(VA_MF_LS_ADD_MATCH_DATE)(
                    builder, cal.gs_day[g][md], cal.gs_mon0[g][md], yr, hhmm,
                    0u /* exact date, NO weekday snap! */, venue_type);
            }
            reinterpret_cast<GsAddGroupFn>(VA_MF_GS_ADD_GROUP)(gss, g, lss);
            reinterpret_cast<LsBuilderDtor>(VA_LS_DTOR_OFF8)(builder + 8);
        }
        c->out_settings = gss;
        return;
    }

    if (c->stg_idx == 1u) {
        // Stage 1: 32-team Knockout CUP_STAGE (R32 -> R16 -> QF -> SF -> 3rd Place -> Final, Jun 28..Jul 19!)
        if (c->p_cnt && *c->p_cnt == 0xFFFFu) *c->p_cnt = 32u;
        void* css_mem = gnew(0x48u);
        if (!css_mem) return;
        uint8_t* css = reinterpret_cast<uint8_t*>(reinterpret_cast<CssCtorFn>(VA_CSS_CTOR)(css_mem));
        *reinterpret_cast<uint32_t*>(css + 0x04) = 0u;
        *reinterpret_cast<uint16_t*>(css + 0x08) = 32u;

        uint8_t cb[0x98] = {};
        // v0.4.1.5 Fix: pass exact `yr` (NOT 2000u!) -> exact Saturday 3rd Place & Sunday Final for 2026/2030/2034+!
        reinterpret_cast<CsBuilderCtor>(VA_CS_CTOR)(cb, yr, wc, css);

        // Exact binary-verified CUP_ROUND_SETTINGS offsets (0x00B49B85: cb[0x32] IS venue_type! Default=1=Home!)
        *reinterpret_cast<uint16_t*>(cb + 0x20) = 4u;
        *reinterpret_cast<uint16_t*>(cb + 0x22) = 6u;
        cb[0x25] = 9u;
        *reinterpret_cast<uint16_t*>(cb + 0x2E) = 0u;
        *reinterpret_cast<uint16_t*>(cb + 0x30) = 0u;
        cb[0x32] = 6u; // v0.4.1.5 CRITICAL: host-nation neutral venue for ALL KO rounds (R32..Final)!
        cb[0x33] = 0u;
        cb[0x34] = 1u;
        cb[0x3E] = 8u;
        cb[0x4D] = 0xFFu;
        cb[0x4E] = 0xFEu;

        for (int r = 0; r < 6; ++r) {
            const auto& kr = cal.ko[r];
            reinterpret_cast<CsSetRoundFn>(VA_CS_SET_ROUND)(cb, kr.rid);
            if (r == 0) {
                reinterpret_cast<CsSetDrawFn>(VA_MF_CS_SET_DRAW_DATE)(cb, reinterpret_cast<void*>(0x014EAB34u));
            } else {
                // arg3 = 0u days after prev round for draw (SF losers route to 3rd Place via cb[0x4E]=4u!)
                reinterpret_cast<CsLinkPrevFn>(VA_CS_LINK_PREV_ROUND)(cb, 2100u, kr.prev_rid, 0u);
            }
            // Exact per-cycle Gregorian base date (`yr`, arg5=0u) -> guaranteed Sat 3rd Place & Sun Final!
            reinterpret_cast<CsSetDateFn>(VA_CS_SET_ROUND_DATE)(cb, kr.hhmm, kr.day, kr.month0, yr, 0u, 0u);
            // v0.6.1: Populate native FM 2006 per-match slot vector [cb + 0x58] (read by CUP_STAGE::create_fixture @ 0x00B44DB1
            // and copied by CS_BUILDER::commit_round @ 0x00B45C1C!) so R32 spreads cleanly across 5 matchdays (3+3+4+3+3),
            // R16 across 2 days (4+4), QF across 2 days (2+2), and SF across 2 days (1+1) with staggered kickoffs & host venues!
            if (r <= 3) {
                Wc48KoMatchSlot mslots[16]{};
                int n_ms = wc48_get_ko_round_match_slots_pure(r, mslots);
                void* slot_vec = cb + 0x58;
                void** sv_vt = *reinterpret_cast<void***>(slot_vec);
                if (is_plausible_ptr(sv_vt)) {
                    using PushSlotFn = void (__thiscall*)(void*, uint32_t);
                    auto push_slot = reinterpret_cast<PushSlotFn>(sv_vt[0]);
                    for (int m = 0; m < n_ms; ++m) {
                        push_slot(slot_vec, wc48_pack_match_slot_pure(mslots[m]));
                    }
                }
            }
            *reinterpret_cast<uint16_t*>(cb + 0x26) = kr.n_teams;
            *reinterpret_cast<uint16_t*>(cb + 0x28) = kr.n_matches;
            *reinterpret_cast<uint16_t*>(cb + 0x2A) = kr.new_teams;
            bool is_final = (kr.rid == 0x14u);
            bool is_3rd   = (kr.rid == 0x13u);
            bool is_sf    = (kr.rid == 0x12u);
            cb[0x32] = is_final ? 6u : (is_3rd ? 7u : static_cast<uint8_t>(6u + r));
            cb[0x34] = 1u;
            // SF winners -> Final (round 5), SF losers -> 3rd Place (round 4)!
            cb[0x4D] = is_sf ? 5u : ((is_final || is_3rd) ? 0xFEu : 0xFFu);
            cb[0x4E] = is_sf ? 4u : 0xFEu;
            // v0.4.1.4 Fix: Exact vanilla WC_WORLD_CUP::slot71 (0x00C45A2B..0x00C45AF9) finishing positions!
            // 0x00B3BAD0 = set_round_finishing_pos(is_loser, finish_pos, next_pos_a, next_pos_b):
            //   - Final (0x14): winner -> 0 (Champion!), loser -> 1 (Runner-Up!)
            //   - 3rd Place (0x13): winner -> 2 (3rd Place!), loser -> 3 (4th Place!) — NEVER status 0!
            //   - SF (0x12): winner -> (0, 1, 0), loser -> (2, 3, 2)
            //   - R32/R16/QF: winner -> (0, 3, 0), loser -> (4, -1, -1)
            if (is_final) {
                reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 0u, 0u, -1, -1);
                reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 1u, 1u, -1, -1);
            } else if (is_3rd) {
                reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 0u, 2u, -1, -1);
                reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 1u, 3u, -1, -1);
            } else if (is_sf) {
                reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 0u, 0u, 1, 0);
                reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 1u, 2u, 3, 2);
            } else {
                reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 0u, 0u, 3, 0);
                reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 1u, 4u, -1, -1);
            }
            reinterpret_cast<CsCommitFn>(VA_CS_COMMIT_ROUND)(cb);
        }

        // Register official knockout outcomes matching vanilla WC_WORLD_CUP (0x00C45A90):
        // ONLY Final (0x14) registers Champion outcome (0u); 3rd Place (0x13) NEVER registers outcome 0u!
        using CssFlagsFn   = void (__thiscall*)(void*, uint8_t, uint8_t);
        using CssOutcomeFn = void (__thiscall*)(void*, uint8_t, uint8_t, int32_t, int32_t);
        reinterpret_cast<CssFlagsFn>(VA_CSS_SET_FLAGS)(css, 0u, 0u);
        for (int r = 0; r < 6; ++r) {
            if (kWc48KoRounds[r].rid == 0x12u) continue; // SF losers advance to 3rd Place Playoff (0x13), not eliminated!
            reinterpret_cast<CssOutcomeFn>(VA_CSS_ADD_OUTCOME)(css, kWc48KoRounds[r].rid, 1u, -1, -1);
        }
        reinterpret_cast<CssOutcomeFn>(VA_CSS_ADD_OUTCOME)(css, 0x14u, 0u, -1, -1); // World Cup Champion (Final ONLY!)

        reinterpret_cast<CsDtorFn>(VA_CS_DTOR)(cb);
        c->out_settings = css;
    }
}

static void* __fastcall hook_wc48_slot71(void* wc, void* /*edx*/, uint8_t stg_idx, uint16_t* p_cnt) {
    if (is_plausible_ptr(wc) && mf_wc48_active_for_cycle(mf_comp_year(wc))) {
        Wc48Slot71Ctx ctx{ wc, stg_idx, p_cnt, nullptr };
        if (run_guarded_call(&wc48_slot71_inner, &ctx) && ctx.out_settings) {
            return ctx.out_settings;
        }
    }
    return g_orig_wc48_slot71 ? g_orig_wc48_slot71(wc, stg_idx, p_cnt) : nullptr;
}

// Pure WC-48 board-expectation slot sum helper (MUST equal exact 48 entrants for 0x00ACD81F!)
static inline uint32_t wc48_slot108_total_teams_pure() {
    static const uint16_t kCnts[9] = { 1u, 1u, 1u, 1u, 4u, 8u, 16u, 4u, 12u };
    uint32_t sum = 0u;
    for (int i = 0; i < 9; ++i) sum += kCnts[i];
    return sum;
}

// --- E. WC_WORLD_CUP::slot[108] (0x00C3EE60): adds Round of 32 (0x06) to board expectations ---
static uint8_t __fastcall hook_wc48_slot108(void* wc, void* /*edx*/,
                                            uint8_t idx, void* out_rec, uint8_t* out_tot) {
    if (!is_plausible_ptr(wc) || !mf_wc48_active_for_cycle(mf_comp_year(wc))) {
        return g_orig_wc48_slot108 ? g_orig_wc48_slot108(wc, idx, out_rec, out_tot) : 0u;
    }
    if (out_tot) *out_tot = 9u;
    if (!out_rec) return 1u;
    uint8_t* r = reinterpret_cast<uint8_t*>(out_rec);
    struct Meta { uint16_t cnt; uint32_t stage_id; uint8_t a8; uint8_t a9; };
    static const Meta kMeta[9] = {
        {  1u, 0x14u, 0u, 0u },   // Winner (1)
        {  1u, 0x14u, 1u, 0u },   // Finalist (1)
        {  1u, 0x12u, 1u, 0u },   // Semi-Final 3rd (1)
        {  1u, 0x12u, 1u, 0u },   // Semi-Final 4th (1)
        {  4u, 0x11u, 1u, 0u },   // Quarter-Final (4)
        {  8u, static_cast<uint32_t>(MF_STAGE_ID_R16), 1u, 0u }, // Round of 16 (8)
        { 16u, 0x06u, 1u, 0u },   // Round of 32 (16)
        {  4u, 0x49u, 0x0Cu, 0u },// Group Stage: 4 eliminated 3rd-placed teams (exact sum = 48!)
        { 12u, 0x49u, 0x0Cu, 0u },// Group Stage: 12 4th-placed teams (1+1+1+1+4+8+16+4+12 = 48!)
    };
    if (idx >= 9u) return 0u;
    *reinterpret_cast<uint16_t*>(r + 0x00) = kMeta[idx].cnt;
    *reinterpret_cast<uint32_t*>(r + 0x04) = kMeta[idx].stage_id;
    r[0x08] = kMeta[idx].a8;
    r[0x09] = kMeta[idx].a9;
    return 1u;
}

// --- F. WC_SOUTH_AMERICA::slot71 (0x00C45080): upgrade CONMEBOL direct spots 4 -> 6 - auto_conmebol! ---
static void* __fastcall hook_wc48_sa_slot71(void* comp, void* /*edx*/, uint8_t stg_idx, uint16_t* p_cnt) {
    void* res = g_orig_wc48_sa_s71 ? g_orig_wc48_sa_s71(comp, stg_idx, p_cnt) : nullptr;
    if (stg_idx == 0u && is_plausible_ptr(res) && is_plausible_ptr(comp)) {
        uint16_t pyr = wc48_resolve_parent_wc_year(comp);
        if (mf_wc48_active_for_cycle(pyr)) {
            MultiHostCycle cyc = mh_resolve_cycle(MF_UID_WORLD_CUP, pyr);
            Wc48QuotaPlan q = wc48_compute_quotas(cyc);
            // Single 10-team league settings: [lss + 0x11] = direct qualifiers (6 - auto_conmebol),
            // [lss + 0x12] = 1 (7th place -> live WC_SA Stage 1 Intercontinental Playoff vs CONCACAF!)
            uint8_t* lss = reinterpret_cast<uint8_t*>(res);
            if (lss[0x0B] >= 7u && lss[0x0B] <= 10u) {
                lss[0x11] = static_cast<uint8_t>(q.direct_conmebol);
                lss[0x12] = (static_cast<int>(lss[0x11]) + 1 <= static_cast<int>(lss[0x0B])) ? 1u : 0u;
            }
        }
    }
    return res;
}

// --- G. WC_CONCACAF Stage 0 & Stage 2 Dynamic Multi-Host Fix (prevents day=339 create_fixture_tree popup!) ---
// Vanilla FM 2006 hardcoded 34 teams in CONCACAF Stage 0 (10 prelim ties + 14 byes -> 12 winners).
// With WC 2026 Multi-Host (USA+MEX+CAN = 3 auto-hosts excluded), CONCACAF has 32 active entrants.
// Dynamically sizing Round 0 = (N-24) ties and Round 1 = (48-N) byes produces 0 NULLs, 0 fixture-tree
// warnings, and exact 12 winners into Stage 1 (3x4 groups) for ANY N in [24..34]!
struct Wc48ConcacafPlan {
    int  total_teams; // N in [24..34]
    int  r0_teams;    // 2 * (N - 24)
    int  r0_matches;  // N - 24 (0..10)
    int  r0_new;      // == r0_teams
    int  r1_teams;    // 24
    int  r1_matches;  // 12 (always yields 12 winners for Stage 1!)
    int  r1_new;      // 48 - N (14..24)
    bool valid;
};

static inline Wc48ConcacafPlan wc48_concacaf_stage0_plan(int n_teams) {
    Wc48ConcacafPlan p{};
    if (n_teams < 24 || n_teams > 34) {
        p.valid = false;
        return p;
    }
    p.total_teams = n_teams;
    p.r0_matches  = n_teams - 24;
    p.r0_teams    = p.r0_matches * 2;
    p.r0_new      = p.r0_teams;
    p.r1_teams    = 24;
    p.r1_matches  = 12;
    p.r1_new      = 48 - n_teams;
    p.valid       = (p.r0_matches >= 0 && p.r0_matches <= 12 &&
                     (p.r0_new + p.r1_new) == n_teams &&
                     (p.r0_matches + p.r1_new) == 24);
    return p;
}

using Wc48ConcacafStg0Fn   = void  (__thiscall*)(void* comp);
using Wc48ConcacafSlot71Fn = void* (__thiscall*)(void* comp, uint8_t stg_idx, uint16_t* p_cnt);

static Wc48ConcacafStg0Fn   g_orig_wc48_cc_stage0 = nullptr;
static Wc48ConcacafSlot71Fn g_orig_wc48_cc_slot71 = nullptr;

// Collects all eligible FIFA CONCACAF senior national teams (excluding WC auto-hosts),
// sorted descending by reputation via native 0x00A1D0A0. Returns count in [0..34].
static int wc48_collect_concacaf_teams(void* comp, void* out_teams[64]) {
    if (!is_plausible_ptr(comp)) return 0;
    DbTable* nat_db = *reinterpret_cast<DbTable**>(VA_NATION_DB_TABLE);
    if (!is_plausible_ptr(nat_db) || !is_plausible_ptr(nat_db->arr)) return 0;

    int32_t total = nat_db->arr->count;
    if (total <= 0 || total > 1024) return 0;

    uint8_t* cb = reinterpret_cast<uint8_t*>(comp);
    void* parent = *reinterpret_cast<void* const*>(cb + 0xD4);
    bool check_parent_hosts = false;
    if (is_plausible_ptr(parent)) {
        void** pvt = *reinterpret_cast<void***>(parent);
        if (is_plausible_ptr(pvt)) {
            using CheckActiveFn = uint8_t (__thiscall*)(void*, uint8_t);
            auto fn54 = reinterpret_cast<CheckActiveFn>(pvt[0x54 / 4]);
            if (is_plausible_ptr(reinterpret_cast<void*>(fn54))) {
                check_parent_hosts = (fn54(parent, 1u) != 0u);
            }
        }
    }

    uint8_t nam_hosts = cb[0x190];
    int32_t fast_cnt = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(nat_db) + 0x18);
    void* fast_arr = reinterpret_cast<uint8_t*>(nat_db) + 0x10;
    void** fast_vt = is_plausible_ptr(*reinterpret_cast<void**>(fast_arr))
                         ? *reinterpret_cast<void***>(fast_arr)
                         : nullptr;
    void** arr_vt = nat_db->arr->vtable;
    if (!is_plausible_ptr(arr_vt)) return 0;
    using GetIdxFn = void* (__thiscall*)(void*, int32_t);
    auto arr_at  = reinterpret_cast<GetIdxFn>(arr_vt[10]);
    auto fast_at = fast_vt ? reinterpret_cast<GetIdxFn>(fast_vt[10]) : nullptr;
    using HostsHasFn = uint8_t (__thiscall*)(void*, void*);
    auto hosts_has = reinterpret_cast<HostsHasFn>(VA_MF_HOSTS_CONTAINS);

    int cnt = 0;
    void* pr_team = nullptr;
    for (int32_t i = 0; i < total && cnt < 64; ++i) {
        void* nat = (i < fast_cnt && fast_at) ? fast_at(fast_arr, i) : arr_at(nat_db->arr, i);
        if (!is_plausible_ptr(nat)) continue;
        uint8_t* nb = reinterpret_cast<uint8_t*>(nat);
        void* cont = *reinterpret_cast<void* const*>(nb + 0xC8);
        if (!is_plausible_ptr(cont) || safe_get_uid(cont) != MF_CONT_CONCACAF) continue;
        if (nb[0xE8] == 0u) continue; // FIFA full members only (matches 0x00C41121)
        void* tm = mf_get_senior_team_of_nation(nat);
        if (!is_plausible_ptr(tm)) continue;
        if (check_parent_hosts && hosts_has(parent, tm) != 0u) continue;
        if (nam_hosts == 0u && safe_get_uid(nat) == 383) {
            pr_team = tm; // vanilla skips Puerto Rico (383) when 0 CONCACAF hosts -> 34 teams
            continue;
        }
        out_teams[cnt++] = tm;
    }
    // If we somehow have < 34 teams and skipped Puerto Rico, include it to avoid shrinking unnecessarily
    if (cnt < 34 && pr_team) {
        out_teams[cnt++] = pr_team;
    }
    if (cnt >= 2) {
        using QsortFn = void (__cdecl*)(void*, size_t, size_t, const void*);
        reinterpret_cast<QsortFn>(VA_WC48_CRT_QSORT)(
            out_teams, static_cast<size_t>(cnt), sizeof(void*),
            reinterpret_cast<const void*>(VA_WC48_TEAM_REP_CMP));
    }
    if (cnt > 34) cnt = 34;
    return cnt;
}

struct Wc48CcStage0Ctx {
    void* comp;
    bool  handled;
};

static void __cdecl wc48_concacaf_stage0_inner(void* raw) {
    auto* c = reinterpret_cast<Wc48CcStage0Ctx*>(raw);
    c->handled = false;
    void* comp = c->comp;
    if (!is_plausible_ptr(comp)) return;

    void* all[64] = {};
    int n = wc48_collect_concacaf_teams(comp, all);
    if (n == 34) return; // exact vanilla 34-team cycle -> let native 0x00C40FF0 run untouched!
    Wc48ConcacafPlan plan = wc48_concacaf_stage0_plan(n);
    if (!plan.valid) return;

    FmTeamVec ordered;
    fm_team_vec_init(&ordered);

    // First push Round 0 ties: seeded vs unseeded pairs among bottom 2*(N-24) teams
    for (int i = 0; i < plan.r0_matches; ++i) {
        fm_team_vec_push(&ordered, all[plan.r1_new + i]);
        fm_team_vec_push(&ordered, all[plan.r1_new + plan.r0_matches + i]);
    }
    // Next push Round 1 direct-bye teams: top (48 - N) teams (balanced: top-half vs bottom-half for direct ties)
    // Matches 0..r0_matches-1 take 1 bye team each (ranks 0..r0_matches-1);
    // Remaining (12 - r0_matches) matches take 2 bye teams each (paired seeded vs unseeded).
    int direct_pairs = 12 - plan.r0_matches;
    for (int i = 0; i < plan.r0_matches; ++i) {
        fm_team_vec_push(&ordered, all[i]);
    }
    for (int i = 0; i < direct_pairs; ++i) {
        fm_team_vec_push(&ordered, all[plan.r0_matches + i]);
        fm_team_vec_push(&ordered, all[plan.r1_new - 1 - i]);
    }

    if (ordered.count != static_cast<uint16_t>(n)) {
        fm_team_vec_destroy(&ordered);
        return;
    }

    using Post1AFn  = void    (__thiscall*)(void*, void*, int32_t, int32_t, int32_t);
    using GameNewFn = void*   (__cdecl*)(uint32_t);
    using CupCtorFn = void*   (__thiscall*)(void*, uint8_t, void*, void*, uint8_t);
    using AttachFn  = uint8_t (__thiscall*)(void*, void*, uint8_t);

    reinterpret_cast<Post1AFn>(VA_MF_COMP_POST_STAGE1_A)(comp, &ordered, -1, -1, -1);
    void* cs_mem = reinterpret_cast<GameNewFn>(VA_GAME_NEW)(0x30u);
    void* cs = cs_mem ? reinterpret_cast<CupCtorFn>(VA_CUP_STAGE_CTOR)(cs_mem, 0u, &ordered, nullptr, 0u) : nullptr;
    if (cs) {
        reinterpret_cast<AttachFn>(VA_COMP_ATTACH_STAGE)(comp, cs, 1u);
        c->handled = true;
        if (g_mf_cfg.log_events) {
            log_newgame_diag("WC48_CONCACAF_STAGE0: yr=%u n=%d r0=%dt/%dm r1_new=%d (0 NULLs, multi-host safe)",
                             static_cast<unsigned>(mf_comp_year(comp)), n,
                             plan.r0_teams, plan.r0_matches, plan.r1_new);
        }
    }
    fm_team_vec_destroy(&ordered);
}

static void __fastcall hook_wc48_concacaf_stage0(void* comp, void* /*edx*/) {
    if (is_plausible_ptr(comp) &&
        mf_multihost_active_for_comp_year(MF_UID_WORLD_CUP, wc48_resolve_parent_wc_year(comp))) {
        Wc48CcStage0Ctx ctx{ comp, false };
        if (run_guarded_call(&wc48_concacaf_stage0_inner, &ctx) && ctx.handled) return;
    }
    if (g_orig_wc48_cc_stage0) g_orig_wc48_cc_stage0(comp);
}

struct Wc48CcSlot71Ctx {
    void*     comp;
    uint8_t   stg_idx;
    uint16_t* p_cnt;
    void*     out_settings;
};

static void __cdecl wc48_concacaf_slot71_inner(void* raw) {
    auto* c = reinterpret_cast<Wc48CcSlot71Ctx*>(raw);
    c->out_settings = nullptr;
    void* comp = c->comp;
    if (!is_plausible_ptr(comp) || c->stg_idx != 0u) return;

    int n = 0;
    if (c->p_cnt && *c->p_cnt >= 24u && *c->p_cnt <= 34u) {
        n = static_cast<int>(*c->p_cnt);
    } else {
        void* tmp[64] = {};
        n = wc48_collect_concacaf_teams(comp, tmp);
    }
    if (n == 34) return; // exact vanilla 34-team cycle -> use native 0x00C43FE0!
    Wc48ConcacafPlan plan = wc48_concacaf_stage0_plan(n);
    if (!plan.valid) return;

    using GameNewFn      = void* (__cdecl*)(uint32_t);
    using CssCtorFn      = void* (__thiscall*)(void*);
    using SetStageNameFn = void  (__thiscall*)(void*, uint8_t);
    using CsBuilderCtor  = void  (__thiscall*)(void*, uint16_t, void*, void*);
    using CsSetPrizeFn   = void  (__thiscall*)(void*, int32_t, int32_t, int32_t);
    using CsSetRoundFn   = void  (__thiscall*)(void*, uint8_t);
    using CsSetDrawYmdFn = void  (__thiscall*)(void*, uint16_t, uint8_t, uint8_t, uint16_t, uint8_t);
    using CsSetDateFn    = void  (__thiscall*)(void*, uint16_t, uint8_t, uint8_t, uint16_t, uint8_t, uint8_t);
    using CsSetETFn      = void  (__thiscall*)(void*, uint8_t, uint8_t, int32_t, int32_t);
    using CsAddPairFn    = void  (__thiscall*)(void*, uint16_t, int16_t, int16_t);
    using CsCommitFn     = void  (__thiscall*)(void*);
    using CssAdvanceFn   = void  (__thiscall*)(void*, uint8_t, uint8_t, const void*);
    using CsDtorFn       = void  (__thiscall*)(void*);

    void* css_mem = reinterpret_cast<GameNewFn>(VA_GAME_NEW)(0x48u);
    if (!css_mem) return;
    uint8_t* css = reinterpret_cast<uint8_t*>(reinterpret_cast<CssCtorFn>(VA_CSS_CTOR)(css_mem));
    reinterpret_cast<SetStageNameFn>(VA_MF_GS_SET_STAGE_NAME)(css, 0x9Cu);
    *reinterpret_cast<uint16_t*>(css + 0x08) = static_cast<uint16_t>(n);

    uint8_t cb[0x98] = {};
    reinterpret_cast<CsBuilderCtor>(VA_CS_CTOR)(cb, 2000u, comp, css);

    // Exact binary-verified base fields from WC_CONCACAF::slot71 (0x00C4407A..0x00C440C2)
    cb[0x3E] = 0u;
    *reinterpret_cast<uint16_t*>(cb + 0x20) = 4u;
    *reinterpret_cast<uint16_t*>(cb + 0x22) = 0u;
    cb[0x25] = 9u;
    *reinterpret_cast<uint16_t*>(cb + 0x2E) = 0x0Fu;
    *reinterpret_cast<uint16_t*>(cb + 0x30) = 0u;
    cb[0x33] = 0u;
    cb[0x34] = 2u; // 2 legs
    cb[0x4D] = 0xFFu;
    cb[0x4E] = 0xFEu;
    reinterpret_cast<CsSetPrizeFn>(VA_WC48_CS_SET_PRIZE)(cb, 0, 0, 0);
    cb[0x64] = 1u;

    if (plan.r0_matches > 0) {
        // Round 0 (rid=6): Preliminary Round (2 * r0_matches teams, Dec 1 yr-1 draw, Feb 16 + 42d)
        reinterpret_cast<CsSetRoundFn>(VA_CS_SET_ROUND)(cb, 6u);
        reinterpret_cast<CsSetDrawYmdFn>(VA_WC48_CS_SET_DRAW_YMD)(cb, 0x4B0u, 1u, 11u, 1999u, 6u);
        reinterpret_cast<CsSetDateFn>(VA_CS_SET_ROUND_DATE)(cb, 0x78Au, 16u, 1u, 2000u, 4u, 0u);
        *reinterpret_cast<uint16_t*>(cb + 0x26) = static_cast<uint16_t>(plan.r0_teams);
        *reinterpret_cast<uint16_t*>(cb + 0x28) = static_cast<uint16_t>(plan.r0_matches);
        *reinterpret_cast<uint16_t*>(cb + 0x2A) = static_cast<uint16_t>(plan.r0_new);
        *reinterpret_cast<uint16_t*>(cb + 0x36) = 0x2Au;
        *reinterpret_cast<uint16_t*>(cb + 0x38) = 0x78Au;
        reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 0u, 0u, 8, 0);
        reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 1u, 8u, -1, -1);
        reinterpret_cast<CsCommitFn>(VA_CS_COMMIT_ROUND)(cb);
    }

    // Round 1 (rid=7): First Round (24 teams, 12 matches, r1_new = 48 - N new teams -> 12 winners!)
    reinterpret_cast<CsSetRoundFn>(VA_CS_SET_ROUND)(cb, 7u);
    if (plan.r0_matches == 0) {
        reinterpret_cast<CsSetDrawYmdFn>(VA_WC48_CS_SET_DRAW_YMD)(cb, 0x4B0u, 1u, 11u, 1999u, 6u);
    }
    reinterpret_cast<CsSetDateFn>(VA_CS_SET_ROUND_DATE)(cb, 0x5DCu, 10u, 5u, 2000u, 7u, 0u);
    *reinterpret_cast<uint16_t*>(cb + 0x26) = static_cast<uint16_t>(plan.r1_teams);
    *reinterpret_cast<uint16_t*>(cb + 0x28) = static_cast<uint16_t>(plan.r1_matches);
    *reinterpret_cast<uint16_t*>(cb + 0x2A) = static_cast<uint16_t>(plan.r1_new);
    *reinterpret_cast<uint16_t*>(cb + 0x36) = 7u;
    *reinterpret_cast<uint16_t*>(cb + 0x38) = 0x5DCu;
    reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 0u, 0u, 7, 0);
    reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 1u, 8u, -1, -1);

    if (plan.r0_matches > 0) {
        auto add_pair = reinterpret_cast<CsAddPairFn>(VA_WC48_CS_ADD_PAIRING);
        for (int m = 0; m < 12; ++m) {
            int16_t prev_m = (m < plan.r0_matches) ? static_cast<int16_t>(m) : static_cast<int16_t>(-1);
            add_pair(cb, static_cast<uint16_t>(m), prev_m, static_cast<int16_t>(-1));
        }
    }
    reinterpret_cast<CsCommitFn>(VA_CS_COMMIT_ROUND)(cb);

    uint32_t adv_cond[4] = { 0x01117604u, 0x011175F8u, 0x9Du, 0xFFFFFFFFu };
    reinterpret_cast<CssAdvanceFn>(VA_WC48_CSS_ADD_ADVANCE)(css, 7u, 0u, adv_cond);
    reinterpret_cast<CsDtorFn>(VA_CS_DTOR)(cb);

    c->out_settings = css;
}

static void* __fastcall hook_wc48_concacaf_slot71(void* comp, void* /*edx*/, uint8_t stg_idx, uint16_t* p_cnt) {
    uint16_t pyr = is_plausible_ptr(comp) ? wc48_resolve_parent_wc_year(comp) : 0u;
    if (stg_idx == 0u && is_plausible_ptr(comp) &&
        mf_multihost_active_for_comp_year(MF_UID_WORLD_CUP, pyr)) {
        Wc48CcSlot71Ctx ctx{ comp, stg_idx, p_cnt, nullptr };
        if (run_guarded_call(&wc48_concacaf_slot71_inner, &ctx) && ctx.out_settings) {
            return ctx.out_settings;
        }
    }
    void* res = g_orig_wc48_cc_slot71 ? g_orig_wc48_cc_slot71(comp, stg_idx, p_cnt) : nullptr;
    // Also update Stage 2 (Hexagonal 6-team final group) direct spots for WC-48 so 3 hosts don't yield 3-3=0!
    // v0.5.12 Bug 4 Fix: ALWAYS set lss[0x12] = 1 (exact 1 Hexagonal playoff spot -> matches WC_SA Stage 1
    // CONMEBOL 7th vs CONCACAF Playoff 1-to-1 with ZERO dangling flag and ZERO NULL return from 0x00C41810!)
    if (stg_idx == 2u && is_plausible_ptr(res) && is_plausible_ptr(comp) && mf_wc48_active_for_cycle(pyr)) {
        MultiHostCycle cyc = mh_resolve_cycle(MF_UID_WORLD_CUP, pyr);
        Wc48QuotaPlan q = wc48_compute_quotas(cyc);
        uint8_t* lss = reinterpret_cast<uint8_t*>(res);
        if (lss[0x0B] == 6u) {
            int dir = q.direct_concacaf;
            if (dir < 1) dir = 1;
            if (dir > 5) dir = 5;
            lss[0x11] = static_cast<uint8_t>(dir);
            lss[0x12] = 1u; // Exact 1 live intercontinental playoff berth (vs CONMEBOL 7th!)
        }
    }
    return res;
}

// =============================================================================
// 3h. v0.5.12 Live Confederation Qualifier Hooks (OFC, AFC, UEFA, CONMEBOL/CONCACAF, CAF)
//     + v0.8.0 Priority #0 WC IPO NULL Stage 0 Crash Guards (0x00C42120 / 0x00C41DE0 / 0x00C429E0)
// =============================================================================
using Wc48AsiaInterconfFn = void  (__thiscall*)(void* comp);
using Wc48ConcGetPoFn     = void* (__thiscall*)(void* comp);
using Wc48IpoVoidFn       = void  (__thiscall*)(void* comp);

static Wc48Slot71Fn        g_orig_wc48_ofc_slot71    = nullptr;
static Wc48Slot71Fn        g_orig_wc48_asia_slot71   = nullptr;
static Wc48AsiaInterconfFn g_orig_wc48_asia_interconf= nullptr;
static Wc48IpoVoidFn       g_orig_wc48_sam_ipo       = nullptr;
static Wc48IpoVoidFn       g_orig_wc48_ofc_ipo       = nullptr;
static Wc48Slot71Fn        g_orig_wc48_caf_slot71    = nullptr;
static Wc48ConcGetPoFn     g_orig_wc48_cc_get_po     = nullptr;

static std::atomic<uint32_t> g_wc48_sam_ipo_null_skips{ 0u };
static std::atomic<uint32_t> g_wc48_ofc_ipo_null_skips{ 0u };
static std::atomic<uint32_t> g_wc48_asi_ipo_null_skips{ 0u };

// Pure unit-testable pre-check for WC intercontinental playoff Stage 0 readiness
static inline bool wc48_ipo_stage_ready_pure(bool self_valid, bool stage_exists,
                                             bool stage1_already_exists,
                                             bool peer_comp_valid, bool peer_stage_exists) {
    if (!self_valid || stage1_already_exists || !stage_exists) return false;
    if (!peer_comp_valid || !peer_stage_exists) return false;
    return true;
}

// Guard WC_SOUTH_AMERICA::setup_ipo_vs_concacaf (0x00C42120):
// Stock fm.exe calls COMP::get_league_stage(self, 0, -1, 0) at 0x00C4216A and immediately dereferences
// [eax] at 0x00C4216F with NO NULL check! During 2026/27 pre-start fast-forward (when CONCACAF Stage 2
// finishes before CONMEBOL Stage 0 exists), this crashes with 0xC0000005 reading 0x00000000!
struct Wc48IpoGuardCtx { void* comp; bool safe_to_run; };
static void __cdecl wc48_sam_ipo_precheck_inner(void* raw) {
    auto* c = reinterpret_cast<Wc48IpoGuardCtx*>(raw);
    c->safe_to_run = false;
    if (!is_plausible_ptr(c->comp)) return;
    using GetCupFn    = void* (__thiscall*)(void*, uint8_t, uint8_t);
    using GetLeagueFn = void* (__thiscall*)(void*, uint8_t, int32_t, uint8_t);
    void* st1 = reinterpret_cast<GetCupFn>(VA_WC48_COMP_GET_CUP)(c->comp, 1u, 0u);
    if (is_plausible_ptr(st1)) return; // Stage 1 IPO already created -> safe early exit
    void* st0 = reinterpret_cast<GetLeagueFn>(VA_WC48_COMP_GET_LEAGUE)(c->comp, 0u, -1, 0u);
    if (!is_plausible_ptr(st0)) return; // Stage 0 not yet created -> PREVENT NULL DEREF @ 0x00C4216F!
    c->safe_to_run = true;
}

static void __fastcall hook_wc48_sam_ipo_vs_nam(void* comp, void* /*edx*/) {
    Wc48IpoGuardCtx ctx{ comp, false };
    if (!run_guarded_call(&wc48_sam_ipo_precheck_inner, &ctx) || !ctx.safe_to_run) {
        uint32_t n = g_wc48_sam_ipo_null_skips.fetch_add(1u, std::memory_order_relaxed) + 1u;
        if (n <= 5u) {
            log_newgame_diag("WC48_SAM_IPO_GUARD: skipped 0x00C42120 cleanly (CONMEBOL Stage 0 NULL / Stage 1 exists; count=%u, prevented 0x00C4216F crash)",
                             static_cast<unsigned>(n));
        }
        return;
    }
    if (g_orig_wc48_sam_ipo) g_orig_wc48_sam_ipo(comp);
}

// Guard WC_OCEANIA::setup_ipo_vs_sam (0x00C41DE0):
// Prevents unchecked NULL dereference at 0x00C41E8E (OFC Stage 0 cup_stage) and 0x00C41EB0/0x00C41F0D (CONMEBOL NULL / Stage 0)!
static void __cdecl wc48_ofc_ipo_precheck_inner(void* raw) {
    auto* c = reinterpret_cast<Wc48IpoGuardCtx*>(raw);
    c->safe_to_run = false;
    if (!is_plausible_ptr(c->comp)) return;
    using GetCupFn    = void* (__thiscall*)(void*, uint8_t, uint8_t);
    using GetLeagueFn = void* (__thiscall*)(void*, uint8_t, int32_t, uint8_t);
    using FindCompFn  = void* (__thiscall*)(void*, int32_t);
    void* ofc_st0 = reinterpret_cast<GetCupFn>(VA_WC48_COMP_GET_CUP)(c->comp, 0u, 0u);
    if (!is_plausible_ptr(ofc_st0)) return;
    void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
    if (!is_plausible_ptr(comp_mgr)) return;
    void* sam = reinterpret_cast<FindCompFn>(0x00582440u)(comp_mgr, MF_UID_WC_QUAL_SAM);
    if (!is_plausible_ptr(sam)) return;
    void* sam_st0 = reinterpret_cast<GetLeagueFn>(VA_WC48_COMP_GET_LEAGUE)(sam, 0u, -1, 0u);
    if (!is_plausible_ptr(sam_st0)) return;
    c->safe_to_run = true;
}

static void __fastcall hook_wc48_ofc_ipo_vs_sam(void* comp, void* /*edx*/) {
    Wc48IpoGuardCtx ctx{ comp, false };
    if (!run_guarded_call(&wc48_ofc_ipo_precheck_inner, &ctx) || !ctx.safe_to_run) {
        uint32_t n = g_wc48_ofc_ipo_null_skips.fetch_add(1u, std::memory_order_relaxed) + 1u;
        if (n <= 5u) {
            log_newgame_diag("WC48_OFC_IPO_GUARD: skipped 0x00C41DE0 cleanly (OFC/CONMEBOL Stage 0 NULL; count=%u)",
                             static_cast<unsigned>(n));
        }
        return;
    }
    if (g_orig_wc48_ofc_ipo) g_orig_wc48_ofc_ipo(comp);
}

// --- Bug 1 Fix: WC_OCEANIA::slot71 (0x00C44D20) ---
// OFC Stage 0 Final WINNER (e.g. New Zealand) -> DIRECT TO WORLD_CUP (1301385)!
// OFC Stage 0 Final LOSER  (2nd place)        -> cond 0x15 (Intercontinental Playoff vs AFC PO Winner)!
static void* __fastcall hook_wc48_ofc_slot71(void* comp, void* /*edx*/, uint8_t stg_idx, uint16_t* p_cnt) {
    void* res = g_orig_wc48_ofc_slot71 ? g_orig_wc48_ofc_slot71(comp, stg_idx, p_cnt) : nullptr;
    if (stg_idx == 0u && is_plausible_ptr(res) && is_plausible_ptr(comp) &&
        mf_wc48_active_for_cycle(wc48_resolve_parent_wc_year(comp))) {
        uint8_t* css = reinterpret_cast<uint8_t*>(res);
        // Flip the single vanilla outcome [css+0x18] (rid=0x14, is_loser=0 -> cond 0x15) to is_loser=1 (OFC 2nd -> IPO!)
        uint8_t ocnt = css[0x20];
        uint8_t** odata = *reinterpret_cast<uint8_t***>(css + 0x1C);
        if (ocnt >= 1u && ocnt <= 8u && is_plausible_ptr(odata) && is_plausible_ptr(odata[0])) {
            if (odata[0][0x08] == 0u && odata[0][0x09] == 0u) {
                odata[0][0x09] = 1u; // OFC 2nd place -> Intercontinental Playoff (cond 0x15)!
            }
        }
        // Register OFC Stage 0 Final WINNER (is_loser=0) DIRECTLY to WORLD_CUP (1301385)!
        using CssQualDestFn = void (__thiscall*)(void*, uint8_t, uint8_t, int32_t, int32_t, int32_t);
        reinterpret_cast<CssQualDestFn>(VA_WC48_CSS_ADD_QUAL_DEST)(css, 0x14u, 0u, MF_UID_WORLD_CUP, 1, 2);
        if (g_mf_cfg.log_events) {
            log_newgame_diag("WC48_OFC_SLOT71: yr=%u -> OFC 1st=DIRECT WORLD_CUP, OFC 2nd=IPO (0 OFC-winner-vs-AFC!)",
                             static_cast<unsigned>(wc48_resolve_parent_wc_year(comp)));
        }
    }
    return res;
}

// Guard WC_ASIA::start_interconf_po (0x00C429E0):
//   1) Ensure OFC Stage 0's outcome targets OFC 2nd (loser) ONLY for WC-48 cycles (>= 2026)!
//   2) Prevent unchecked NULL deref at 0x00C42B30 -> 0x00B3E6E0(NULL) when year > 2006 and OFC Stage 0 is NULL!
struct Wc48OfcGuardCtx { void* asi; bool safe_to_run; };
static void __cdecl wc48_ensure_ofc_stg0_ipo_is_loser_inner(void* raw) {
    auto* c = reinterpret_cast<Wc48OfcGuardCtx*>(raw);
    c->safe_to_run = true;
    if (!is_plausible_ptr(c->asi)) { c->safe_to_run = false; return; }
    uint16_t yr = *reinterpret_cast<const uint16_t*>(reinterpret_cast<const uint8_t*>(c->asi) + 0x9C);
    void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
    if (!is_plausible_ptr(comp_mgr)) { if (yr > 2006u) c->safe_to_run = false; return; }
    using FindCompFn = void* (__thiscall*)(void*, int32_t);
    using GetCupFn   = void* (__thiscall*)(void*, uint8_t, uint8_t);
    void* ofc = reinterpret_cast<FindCompFn>(0x00582440u)(comp_mgr, MF_UID_WC_QUAL_OFC);
    if (!is_plausible_ptr(ofc)) { if (yr > 2006u) c->safe_to_run = false; return; }
    void* s0_cup = reinterpret_cast<GetCupFn>(VA_WC48_COMP_GET_CUP)(ofc, 0u, 0u);
    if (yr > 2006u && !is_plausible_ptr(s0_cup)) {
        c->safe_to_run = false;
        return;
    }
    if (!mf_wc48_active_for_cycle(wc48_resolve_parent_wc_year(c->asi))) return;
    void* s0 = mf_comp_get_stage_safe(ofc, 0u);
    if (!is_plausible_ptr(s0) || *reinterpret_cast<const uintptr_t*>(s0) != VA_WC48_CUP_STAGE_VT) return;
    // CUP_STAGE + 0x24 -> CUP_STAGE_SETTINGS* (patch legacy saves before 0x00B3E6E0 queries cond 0x15!)
    uint8_t* css = *reinterpret_cast<uint8_t* const*>(reinterpret_cast<const uint8_t*>(s0) + 0x24);
    if (!is_plausible_ptr(css)) return;
    uint8_t ocnt = css[0x20];
    uint8_t** odata = *reinterpret_cast<uint8_t***>(css + 0x1C);
    if (ocnt >= 1u && ocnt <= 8u && is_plausible_ptr(odata) && is_plausible_ptr(odata[0])) {
        if (odata[0][0x08] == 0u && odata[0][0x09] == 0u) {
            odata[0][0x09] = 1u; // Retroactively fix legacy save so OFC 2nd (NOT OFC 1st!) enters Stage 4!
        }
    }
}

static void __fastcall hook_wc48_asia_interconf(void* comp, void* /*edx*/) {
    if (is_plausible_ptr(comp)) {
        Wc48OfcGuardCtx ctx{ comp, true };
        if (!run_guarded_call(&wc48_ensure_ofc_stg0_ipo_is_loser_inner, &ctx) || !ctx.safe_to_run) {
            uint32_t n = g_wc48_asi_ipo_null_skips.fetch_add(1u, std::memory_order_relaxed) + 1u;
            if (n <= 5u) {
                log_newgame_diag("WC48_ASIA_IPO_GUARD: skipped 0x00C429E0 cleanly (OFC Stage 0 NULL; count=%u)",
                                 static_cast<unsigned>(n));
            }
            return;
        }
    }
    if (g_orig_wc48_asia_interconf) g_orig_wc48_asia_interconf(comp);
}

// --- Bug 2 Fix: WC_ASIA::slot71 (0x00C43640) ---
//   * Stage 1 (8x4): Top 2 per group (lss[0x11]=2) -> 16 teams advance to Stage 2!
//   * Stage 2 (4x4 = 16 teams, same 6 native dates!): 8 direct (or 7 when 1 AFC host) + 2 best 3rd -> Stage 3 AFC PO!
//   * Stage 3 (2-team AFC PO): ALWAYS Winner -> Stage 4 IPO (vs OFC 2nd), Loser -> ELIMINATED!
static void* __fastcall hook_wc48_asia_slot71(void* comp, void* /*edx*/, uint8_t stg_idx, uint16_t* p_cnt) {
    if (!is_plausible_ptr(comp) || !mf_wc48_active_for_cycle(wc48_resolve_parent_wc_year(comp))) {
        return g_orig_wc48_asia_slot71 ? g_orig_wc48_asia_slot71(comp, stg_idx, p_cnt) : nullptr;
    }

    // Stage 2: upgrade 2 groups -> 4 groups ONLY when not loading a legacy 8-team Stage 2!
    bool patched_ngrp = false;
    bool legacy_8team_s2 = (stg_idx == 2u && p_cnt && *p_cnt > 0u && *p_cnt <= 8u);
    if (stg_idx == 2u && !legacy_8team_s2) {
        static const uint8_t exp_ng[4] = { 0xC6, 0x46, 0x08, 0x02 };
        static const uint8_t rep_ng[4] = { 0xC6, 0x46, 0x08, 0x04 };
        if (verify_bytes(VA_WC48_ASIA_STG2_NGRP, exp_ng, sizeof(exp_ng))) {
            patch_code_bytes(VA_WC48_ASIA_STG2_NGRP, rep_ng, sizeof(rep_ng));
            patched_ngrp = true;
        }
    }

    // Stage 3: force Winner -> Stage 4 IPO and Loser -> ELIMINATED even when auto_afc == 1 (2034 KSA)!
    uint8_t saved_afc_hosts = 0u;
    bool spoofed_s3_hosts = false;
    if (stg_idx == 3u) {
        uint8_t* cb = reinterpret_cast<uint8_t*>(comp);
        if (cb[0x190] == 1u) {
            saved_afc_hosts = cb[0x190];
            cb[0x190] = 0u;
            spoofed_s3_hosts = true;
        }
    }

    void* res = g_orig_wc48_asia_slot71 ? g_orig_wc48_asia_slot71(comp, stg_idx, p_cnt) : nullptr;

    if (spoofed_s3_hosts) {
        reinterpret_cast<uint8_t*>(comp)[0x190] = saved_afc_hosts;
    }
    if (patched_ngrp) {
        static const uint8_t orig_ng[4] = { 0xC6, 0x46, 0x08, 0x02 };
        patch_code_bytes(VA_WC48_ASIA_STG2_NGRP, orig_ng, sizeof(orig_ng));
    }

    if (!is_plausible_ptr(res)) return res;

    if (stg_idx == 1u) {
        // Stage 1 (8x4): lss[0x11] = 2 -> 16 teams advance to Stage 2 (4x4)!
        uint8_t* gss = reinterpret_cast<uint8_t*>(res);
        uint8_t ng = gss[0x14];
        uint8_t** grps = *reinterpret_cast<uint8_t***>(gss + 0x10);
        if (ng == 8u && is_plausible_ptr(grps)) {
            for (uint8_t g = 0; g < ng; ++g) {
                if (is_plausible_ptr(grps[g]) && grps[g][0x0B] == 4u) {
                    grps[g][0x11] = 2u;
                }
            }
        }
    } else if (stg_idx == 2u && patched_ngrp) {
        // Stage 2 (4x4 = 16 teams): configure exact WC-48 direct spots + 2 best 3rd -> Stage 3 AFC Playoff!
        uint16_t pyr = wc48_resolve_parent_wc_year(comp);
        MultiHostCycle cyc = mh_resolve_cycle(MF_UID_WORLD_CUP, pyr);
        Wc48QuotaPlan q = wc48_compute_quotas(cyc);
        Wc48AfcStage2Plan ap = wc48_plan_afc_stage2(q.direct_afc);

        uint8_t* gss = reinterpret_cast<uint8_t*>(res);
        uint8_t ng = gss[0x14];
        uint8_t** grps = *reinterpret_cast<uint8_t***>(gss + 0x10);
        if (ng == 4u && is_plausible_ptr(grps)) {
            for (uint8_t g = 0; g < ng; ++g) {
                if (is_plausible_ptr(grps[g]) && grps[g][0x0B] == 4u) {
                    grps[g][0x11] = static_cast<uint8_t>(ap.direct_per_grp);
                    grps[g][0x12] = 0u; // Cross-group best-placed picks exact 2 teams for Stage 3!
                }
            }
            using AddBestFn = void (__thiscall*)(void*, uint8_t, int8_t, uint8_t, int8_t, uint8_t);
            auto add_best = reinterpret_cast<AddBestFn>(VA_MF_GS_ADD_BEST_PLACED);
            if (ap.best_ru_direct > 0) {
                add_best(gss, static_cast<uint8_t>(ap.best_ru_direct), -1, 0u /*direct*/, -1, 1u);
            }
            add_best(gss, static_cast<uint8_t>(ap.best_po_count), -1, 1u /*playoff*/, -1,
                     static_cast<uint8_t>(ap.best_po_rank_arg));
            if (g_mf_cfg.log_events) {
                log_newgame_diag("WC48_AFC_SLOT71_S2: yr=%u -> 4x4 groups, direct_per_grp=%d best_ru=%d best_po=%d (total_dir=%d)",
                                 static_cast<unsigned>(pyr), ap.direct_per_grp, ap.best_ru_direct,
                                 ap.best_po_count, q.direct_afc);
            }
        }
    }
    return res;
}

// --- Bug 3 Fix: WC_EUROPE::slot71 callbacks (invoked cleanly from hook_wc_eur_slot71 in fm2006_speedup.cpp) ---
static bool g_wc48_eur_s2_patched = false;

static void mf_wc48_pre_wc_eur_slot71(void* comp, uint8_t stg_idx) {
    g_wc48_eur_s2_patched = false;
    if (stg_idx != 2u || !is_plausible_ptr(comp)) return;
    uint16_t pyr = wc48_resolve_parent_wc_year(comp);
    if (!mf_wc48_active_for_cycle(pyr)) return;
    MultiHostCycle cyc = mh_resolve_cycle(MF_UID_WORLD_CUP, pyr);
    int h_uefa = mh_count_auto_hosts_in_cont(cyc, MF_CONT_UEFA);
    uint8_t comp_hosts = reinterpret_cast<const uint8_t*>(comp)[0x190];
    int ng = (comp_hosts == 1u) ? 8 : 9;
    Wc48UefaQualPlan up = wc48_plan_uefa_qual(ng, h_uefa);
    if (!up.valid || up.po_teams < 2 || up.po_teams > 8) return;

    static const uint8_t exp_a[2] = { 0xB0, 0x06 };
    static const uint8_t exp_b[4] = { 0x8D, 0x44, 0x00, 0x06 };
    if (verify_bytes(VA_WC48_EUR_S2_CNT_A, exp_a, sizeof(exp_a)) &&
        verify_bytes(VA_WC48_EUR_S2_CNT_B, exp_b, sizeof(exp_b))) {
        uint8_t rep_a[2] = { 0xB0, static_cast<uint8_t>(up.po_teams) };
        uint8_t rep_b[4] = { 0xB0, static_cast<uint8_t>(up.po_teams), 0x90, 0x90 };
        patch_code_bytes(VA_WC48_EUR_S2_CNT_A, rep_a, sizeof(rep_a));
        patch_code_bytes(VA_WC48_EUR_S2_CNT_B, rep_b, sizeof(rep_b));
        g_wc48_eur_s2_patched = true;
    }
}

static void mf_wc48_post_wc_eur_slot71(void* comp, uint8_t stg_idx, void* res) {
    if (g_wc48_eur_s2_patched) {
        static const uint8_t orig_a[2] = { 0xB0, 0x06 };
        static const uint8_t orig_b[4] = { 0x8D, 0x44, 0x00, 0x06 };
        patch_code_bytes(VA_WC48_EUR_S2_CNT_A, orig_a, sizeof(orig_a));
        patch_code_bytes(VA_WC48_EUR_S2_CNT_B, orig_b, sizeof(orig_b));
        g_wc48_eur_s2_patched = false;
    }
    if (stg_idx != 1u || !is_plausible_ptr(comp) || !is_plausible_ptr(res)) return;

    uint16_t pyr = wc48_resolve_parent_wc_year(comp);
    if (!mf_wc48_active_for_cycle(pyr)) return;
    MultiHostCycle cyc = mh_resolve_cycle(MF_UID_WORLD_CUP, pyr);
    int h_uefa = mh_count_auto_hosts_in_cont(cyc, MF_CONT_UEFA);
    uint8_t* lss = reinterpret_cast<uint8_t*>(res);
    int ng = static_cast<int>(lss[0x0B]); // 9 runners-up (hosts != 1) or 8 runners-up (hosts == 1)
    if (ng != 8 && ng != 9) return;

    Wc48UefaQualPlan up = wc48_plan_uefa_qual(ng, h_uefa);
    if (up.valid) {
        lss[0x11] = static_cast<uint8_t>(up.direct_ru);
        lss[0x12] = static_cast<uint8_t>(up.po_teams);
        if (g_mf_cfg.log_events) {
            log_newgame_diag("WC48_UEFA_SLOT71_S1: yr=%u hosts=%d ng=%d -> direct_ru=%d po_teams=%d (po_win=%d -> exact %d UEFA quals!)",
                             static_cast<unsigned>(pyr), h_uefa, ng, up.direct_ru, up.po_teams,
                             up.po_winners, up.target_quals);
        }
    }
}

// --- Bug 4 Fix: WC_CONCACAF::get_po_team (0x00C41810) ---
// Vanilla 0x00C41810 returned NULL whenever CONCACAF Stage 2 had count != 1, aborting WC_SA Stage 1
// and leaving CONMEBOL 7th (e.g. Paraguay) with a dangling "Playoff" badge!
// Return vec[0] cleanly whenever count >= 1 so CONMEBOL 7th ALWAYS gets its live 2-legged IPO!
struct Wc48ConcPoCtx { void* comp; void* out_team; };
static void __cdecl wc48_concacaf_get_po_inner(void* raw) {
    auto* c = reinterpret_cast<Wc48ConcPoCtx*>(raw);
    c->out_team = nullptr;
    if (!is_plausible_ptr(c->comp)) return;
    using GetLeagueFn = void* (__thiscall*)(void*, uint8_t, int32_t, uint8_t);
    void* ls = reinterpret_cast<GetLeagueFn>(VA_WC48_COMP_GET_LEAGUE)(c->comp, 2u, -1, 0u);
    if (!is_plausible_ptr(ls)) return;
    void** lvt = *reinterpret_cast<void***>(ls);
    if (!is_plausible_ptr(lvt)) return;
    using IsDoneFn = uint8_t (__thiscall*)(void*, uint8_t);
    if (reinterpret_cast<IsDoneFn>(lvt[2])(ls, 0u) == 0u) return;

    FmTeamVec vec;
    fm_team_vec_init(&vec);
    uint32_t cond[4] = { 0x01117604u, 0x011175F8u, 0x15u, 0xFFFFFFFFu };
    using CollectFn = void (__thiscall*)(void*, const void*, void*, int32_t);
    reinterpret_cast<CollectFn>(VA_WC48_LS_COLLECT_QUAL)(ls, cond, &vec, -1);
    if (vec.count >= 1u && is_plausible_ptr(vec.data) && is_plausible_ptr(vec.data[0])) {
        c->out_team = vec.data[0];
    }
    fm_team_vec_destroy(&vec);
}

static void* __fastcall hook_wc48_concacaf_get_po(void* comp, void* /*edx*/) {
    if (is_plausible_ptr(comp) && mf_wc48_active_for_cycle(wc48_resolve_parent_wc_year(comp))) {
        Wc48ConcPoCtx ctx{ comp, nullptr };
        if (run_guarded_call(&wc48_concacaf_get_po_inner, &ctx) && ctx.out_team) {
            return ctx.out_team;
        }
    }
    return g_orig_wc48_cc_get_po ? g_orig_wc48_cc_get_po(comp) : nullptr;
}

// --- Bug 5 Fix: WC_AFRICA::slot71 (0x00C45B50) ---
// Mark ALL qualifying African runners-up as Qualified (Q) natively in CAF group tables!
//   * hosts=0 (2026, 2034): 5 groups -> 5 winners + 4 best runners-up via VA_MF_GS_ADD_BEST_PLACED(4, direct)!
//   * hosts=1 (2030 MAR):   4 groups -> Top 2 per group (lss[0x11]=2 -> 8 direct + 1 host = 9)!
//   * hosts=2/3:            lss[0x11]=1 + VA_MF_GS_ADD_BEST_PLACED(1/2, direct) + WORLD_CUP qual dest!
static void* __fastcall hook_wc48_caf_slot71(void* comp, void* /*edx*/, uint8_t stg_idx, uint16_t* p_cnt) {
    void* res = g_orig_wc48_caf_slot71 ? g_orig_wc48_caf_slot71(comp, stg_idx, p_cnt) : nullptr;
    if (stg_idx == 1u && is_plausible_ptr(res) && is_plausible_ptr(comp)) {
        uint16_t pyr = wc48_resolve_parent_wc_year(comp);
        if (!mf_wc48_active_for_cycle(pyr)) return res;
        MultiHostCycle cyc = mh_resolve_cycle(MF_UID_WORLD_CUP, pyr);
        Wc48QuotaPlan q = wc48_compute_quotas(cyc);

        uint8_t* gss = reinterpret_cast<uint8_t*>(res);
        uint8_t ng = gss[0x14];
        uint8_t** grps = *reinterpret_cast<uint8_t***>(gss + 0x10);
        if (ng >= 4u && ng <= 6u && is_plausible_ptr(grps)) {
            Wc48CafQualPlan cp = wc48_plan_caf_qual(static_cast<int>(ng), q.direct_caf);
            uint8_t comp_hosts = reinterpret_cast<const uint8_t*>(comp)[0x190];
            using LssQualDestFn = void (__thiscall*)(void*, uint8_t, int32_t, int32_t, int32_t);
            for (uint8_t g = 0; g < ng; ++g) {
                if (!is_plausible_ptr(grps[g])) continue;
                grps[g][0x11] = static_cast<uint8_t>(cp.direct_per_grp);
                grps[g][0x12] = 0u;
                // When hosts==2 or 3, vanilla CAF didn't attach WORLD_CUP qual dest to Stage 1 groups — add it!
                if (comp_hosts == 2u || comp_hosts == 3u) {
                    reinterpret_cast<LssQualDestFn>(VA_WC48_LSS_ADD_QUAL_DEST)(
                        grps[g], 5u, MF_UID_WORLD_CUP, 1, 2);
                }
            }
            if (cp.best_ru_direct > 0) {
                using AddBestFn = void (__thiscall*)(void*, uint8_t, int8_t, uint8_t, int8_t, uint8_t);
                reinterpret_cast<AddBestFn>(VA_MF_GS_ADD_BEST_PLACED)(
                    gss, static_cast<uint8_t>(cp.best_ru_direct), -1, 0u /*direct Q!*/, -1, 1u);
            }
            if (g_mf_cfg.log_events) {
                log_newgame_diag("WC48_CAF_SLOT71_S1: yr=%u ng=%u direct_caf=%d -> per_grp=%d best_ru_Q=%d (100%% runners-up marked Q!)",
                                 static_cast<unsigned>(pyr), static_cast<unsigned>(ng), q.direct_caf,
                                 cp.direct_per_grp, cp.best_ru_direct);
            }
        }
    }
    return res;
}

// =============================================================================
// 3z. WC 2030 Post-World-Cup-Year Qualifier Floor & Early-Qualification Guard
// =============================================================================
// Root cause in 2026/27 (start_year % 4 == 2, immediately after WC 2026):
//   COMP::init_new_game_dates (0x00AC2C50) sets comp->year = start_year - 2 = 2024
//   for 4-year competitions without COMP_HISTORY (all 6 WC Qualifiers 100100..100105).
//   For UEFA (100105), CONCACAF (100101), and OFC (100100) whose base_year % 4 == 0,
//   year=2024 already satisfies (year - base_year) % 4 == 0, so FM 2006 simulates a
//   phantom 2024-2025 qualifying campaign during New Game setup and pushes 14 UEFA +
//   5 CONCACAF + 1 OFC teams into WC 2030 on 12 July 2026!
// Fix:
//   1. Pre-floor comp->year (+0x9C) to start_year (2026) before 0x00AC2C50 runs so
//      all 6 WC qualifiers advance cleanly to the real 2030 WC cycle (2027/2028).
//   2. Belt-and-suspenders guard on COMP::add_qualified_team (0x00AC4D20): for any
//      future World Cup (wc_yr >= 2030) while cur_yr <= wc_yr - 4, allow ONLY
//      official auto-qualified hosts (e.g. Spain, Portugal, Morocco for WC 2030).
static constexpr uintptr_t VA_WC48_COMP_INIT_NG_DATES = 0x00AC2C50u;

using Wc48CompInitNgDatesFn = void (__thiscall*)(void* comp, uint32_t a1, uint32_t a2, uint32_t a3);
using Wc48CompAddQualTeamFn = void (__thiscall*)(void* comp, void* team, uint8_t seed, uint8_t flag, uint8_t force_dup);

static Wc48CompInitNgDatesFn g_orig_wc48_comp_init_ng_dates = nullptr;
static Wc48CompAddQualTeamFn g_orig_wc48_comp_add_qual_team = nullptr;
static std::atomic<uint32_t> g_wc48_init_floor_hits{ 0u };
static std::atomic<uint32_t> g_wc48_early_qual_blocked{ 0u };

static inline bool wc48_should_floor_qual_init_year_pure(uint16_t start_yr,
                                                         int32_t  comp_uid,
                                                         uint8_t  period,
                                                         uint16_t base_yr) {
    if ((start_yr % 4u) != 2u) return false; // Only post-World-Cup start years (2026, 2030, ...)
    if (comp_uid < MF_UID_WC_QUAL_OFC || comp_uid > MF_UID_WC_QUAL_EUR) return false;
    if (period != 4u) return false;
    // Never overshoot if a qualifier's real cycle already starts in start_yr (base_yr % 4 == 2)
    if ((base_yr % 4u) == (start_yr % 4u)) return false;
    return true;
}

static inline bool wc48_should_allow_qual_team_pure(uint16_t wc_yr,
                                                    uint16_t cur_yr,
                                                    int32_t  team_nat_uid) {
    if (wc_yr < 2030u || cur_yr == 0u) return true;
    if (cur_yr > static_cast<uint16_t>(wc_yr - 4u)) return true; // Real qualifying window (2027..2030 for WC 2030)
    MultiHostCycle cyc = mh_resolve_cycle(MF_UID_WORLD_CUP, wc_yr);
    return mh_is_auto_host_uid(cyc, team_nat_uid);
}

static void __fastcall hook_wc48_comp_init_ng_dates(void* comp, void* /*edx*/,
                                                    uint32_t a1, uint32_t a2, uint32_t a3) {
    bool floored = false;
    int32_t uid = 0;
    uint16_t sy = 0u;
    if (mf_wc48_active() && era_is_modern_formats() && is_plausible_ptr(comp)) {
        uid = safe_get_uid(comp);
        if (uid >= MF_UID_WC_QUAL_OFC && uid <= MF_UID_WC_QUAL_EUR) {
            uint8_t* cb = reinterpret_cast<uint8_t*>(comp);
            uint8_t  per     = cb[0xA9];
            uint16_t base_yr = *reinterpret_cast<const uint16_t*>(cb + 0xAA);
            sy = era_start_year();
            if (wc48_should_floor_qual_init_year_pure(sy, uid, per, base_yr)) {
                uint16_t* p_yr = reinterpret_cast<uint16_t*>(cb + 0x9C);
                if (*p_yr < sy) {
                    *p_yr = sy;
                    floored = true;
                    g_wc48_init_floor_hits.fetch_add(1u, std::memory_order_relaxed);
                }
            }
        }
    }
    if (g_orig_wc48_comp_init_ng_dates) {
        g_orig_wc48_comp_init_ng_dates(comp, a1, a2, a3);
    }
    if (floored && g_mf_cfg.log_events) {
        uint16_t post_yr = mf_comp_year(comp);
        log_newgame_diag("WC48_INIT_NG_DATES_FLOOR: comp=%d start_yr=%u -> post_yr=%u (skipped phantom pre-start WCQ)",
                         uid, static_cast<unsigned>(sy), static_cast<unsigned>(post_yr));
    }
}

static void __fastcall hook_wc48_comp_add_qual_team(void* comp, void* /*edx*/,
                                                    void* team, uint8_t seed, uint8_t flag, uint8_t force_dup) {
    if (mf_wc48_active() && era_is_modern_formats() && is_plausible_ptr(comp) && is_plausible_ptr(team)) {
        if (safe_get_uid(comp) == MF_UID_WORLD_CUP) {
            uint16_t wc_yr  = mf_comp_year(comp);
            uint16_t cur_yr = *reinterpret_cast<const uint16_t*>(0x014EAB3Au);
            int32_t  nuid   = mf_get_team_nation_uid(team);
            if (!wc48_should_allow_qual_team_pure(wc_yr, cur_yr, nuid)) {
                uint32_t blk = g_wc48_early_qual_blocked.fetch_add(1u, std::memory_order_relaxed) + 1u;
                if (g_mf_cfg.log_events && blk <= 24u) {
                    log_newgame_diag("WC48_EARLY_QUAL_BLOCKED: wc_yr=%u cur_yr=%u nat_uid=%d (non-host rejected before cycle window)",
                                     static_cast<unsigned>(wc_yr), static_cast<unsigned>(cur_yr), nuid);
                }
                return;
            }
        }
    }
    if (g_orig_wc48_comp_add_qual_team) {
        g_orig_wc48_comp_add_qual_team(comp, team, seed, flag, force_dup);
    }
}

// =============================================================================
// 4. Phase 2 Installation
// =============================================================================
static void install_modern_wc48_hooks() {
    mf_load_ini_config();

    // Always install stock SI FM 2006 WC IPO NULL-stage crash guards (0x00C42120 / 0x00C41DE0)
    // regardless of wc48 setting — prevents 0xC0000005 @ 0x00C4216F during multi-era New Game setup!
    static const uint8_t exp_sam_ipo[7] = { 0x6A, 0xFF, 0x68, 0x5B, 0xB3, 0xDF, 0x00 };
    static const uint8_t exp_ofc_ipo[7] = { 0x6A, 0xFF, 0x68, 0xC3, 0xB4, 0xDF, 0x00 };
    g_orig_wc48_sam_ipo = reinterpret_cast<Wc48IpoVoidFn>(
        install_hook(VA_WC48_SAM_IPO_VS_NAM, exp_sam_ipo, sizeof(exp_sam_ipo),
                     reinterpret_cast<void*>(&hook_wc48_sam_ipo_vs_nam), true));
    g_orig_wc48_ofc_ipo = reinterpret_cast<Wc48IpoVoidFn>(
        install_hook(VA_WC48_OFC_IPO_VS_SAM, exp_ofc_ipo, sizeof(exp_ofc_ipo),
                     reinterpret_cast<void*>(&hook_wc48_ofc_ipo_vs_sam), true));

    if (!g_mf_cfg.enabled || !g_mf_cfg.wc48 ||
        (!era_is_modern_formats() && !era_dynamic_format_evolution_enabled())) {
        log_newgame_diag("ModernFormats Phase 2 (WC-48): disabled via [ModernFormats] wc48=0 / FM2006_NO_WC48=1 (ipo_guards sam=%d ofc=%d)",
                         g_orig_wc48_sam_ipo ? 1 : 0, g_orig_wc48_ofc_ipo ? 1 : 0);
        return;
    }

    static const uint8_t exp_pick[6]  = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
    static const uint8_t exp_stg1[7]  = { 0x6A, 0xFF, 0x68, 0x93, 0xB4, 0xDF, 0x00 };
    static const uint8_t exp_s71[8]   = { 0x6A, 0xFF, 0x64, 0xA1, 0x00, 0x00, 0x00, 0x00 };
    static const uint8_t exp_s108[6]  = { 0x8B, 0x44, 0x24, 0x0C, 0x33, 0xD2 };

    g_orig_wc48_pick = reinterpret_cast<Wc48PickFn>(
        install_hook(VA_WC48_PICK_TEAMS, exp_pick, sizeof(exp_pick),
                     reinterpret_cast<void*>(&hook_wc48_pick_teams), true));
    g_orig_wc48_stg1_ph = reinterpret_cast<Wc48Stg1PhFn>(
        install_hook(VA_WC48_STG1_PLACEHOLDER, exp_stg1, sizeof(exp_stg1),
                     reinterpret_cast<void*>(&hook_wc48_stage1_placeholder), true));
    g_orig_wc48_slot71 = reinterpret_cast<Wc48Slot71Fn>(
        install_hook(VA_WC48_SLOT71, exp_s71, sizeof(exp_s71),
                     reinterpret_cast<void*>(&hook_wc48_slot71), true));
    g_orig_wc48_slot108 = reinterpret_cast<Wc48Slot108Fn>(
        install_hook(VA_WC48_SLOT108, exp_s108, sizeof(exp_s108),
                     reinterpret_cast<void*>(&hook_wc48_slot108), true));

    // Also softly hook WC_SOUTH_AMERICA::slot71 if standard SEH prologue matches
    if (*reinterpret_cast<const uint8_t*>(VA_WC48_SA_SLOT71) == 0x6Au &&
        *reinterpret_cast<const uint8_t*>(VA_WC48_SA_SLOT71 + 1) == 0xFFu) {
        uint8_t exp_sa[7];
        memcpy(exp_sa, reinterpret_cast<const void*>(VA_WC48_SA_SLOT71), 7);
        size_t slen = (exp_sa[2] == 0x68u) ? 7u : ((exp_sa[2] == 0x64u) ? 8u : 0u);
        if (slen == 7u || slen == 8u) {
            uint8_t exp_sa8[8];
            memcpy(exp_sa8, reinterpret_cast<const void*>(VA_WC48_SA_SLOT71), slen);
            g_orig_wc48_sa_s71 = reinterpret_cast<Wc48Slot71Fn>(
                install_hook(VA_WC48_SA_SLOT71, exp_sa8, slen,
                             reinterpret_cast<void*>(&hook_wc48_sa_slot71), true));
        }
    }

    // Hook WC_CONCACAF::stage0 (0x00C40FF0), slot71 (0x00C43FE0), and get_po_team (0x00C41810)
    static const uint8_t exp_cc_s0[7]  = { 0x6A, 0xFF, 0x68, 0x13, 0xB4, 0xDF, 0x00 };
    static const uint8_t exp_cc_s71[7] = { 0x6A, 0xFF, 0x68, 0xA1, 0xB6, 0xDF, 0x00 };
    static const uint8_t exp_cc_po[7]  = { 0x6A, 0xFF, 0x68, 0x30, 0xB4, 0xDF, 0x00 };
    g_orig_wc48_cc_stage0 = reinterpret_cast<Wc48ConcacafStg0Fn>(
        install_hook(VA_WC48_CONCACAF_STAGE0, exp_cc_s0, sizeof(exp_cc_s0),
                     reinterpret_cast<void*>(&hook_wc48_concacaf_stage0), true));
    g_orig_wc48_cc_slot71 = reinterpret_cast<Wc48ConcacafSlot71Fn>(
        install_hook(VA_WC48_CONCACAF_SLOT71, exp_cc_s71, sizeof(exp_cc_s71),
                     reinterpret_cast<void*>(&hook_wc48_concacaf_slot71), true));
    g_orig_wc48_cc_get_po = reinterpret_cast<Wc48ConcGetPoFn>(
        install_hook(VA_WC48_CONCACAF_GET_PO, exp_cc_po, sizeof(exp_cc_po),
                     reinterpret_cast<void*>(&hook_wc48_concacaf_get_po), true));

    // v0.5.12: Hook WC_OCEANIA::slot71, WC_ASIA::slot71 + interconf, WC_AFRICA::slot71
    static const uint8_t exp_ofc_s71[8]  = { 0x6A, 0xFF, 0x64, 0xA1, 0x00, 0x00, 0x00, 0x00 };
    static const uint8_t exp_asi_s71[7]  = { 0x6A, 0xFF, 0x68, 0x20, 0xB6, 0xDF, 0x00 };
    static const uint8_t exp_asi_ipo[7]  = { 0x6A, 0xFF, 0x68, 0xC3, 0xB4, 0xDF, 0x00 };
    static const uint8_t exp_caf_s71[8]  = { 0x6A, 0xFF, 0x64, 0xA1, 0x00, 0x00, 0x00, 0x00 };
    g_orig_wc48_ofc_slot71 = reinterpret_cast<Wc48Slot71Fn>(
        install_hook(VA_WC48_OFC_SLOT71, exp_ofc_s71, sizeof(exp_ofc_s71),
                     reinterpret_cast<void*>(&hook_wc48_ofc_slot71), true));
    g_orig_wc48_asia_slot71 = reinterpret_cast<Wc48Slot71Fn>(
        install_hook(VA_WC48_ASIA_SLOT71, exp_asi_s71, sizeof(exp_asi_s71),
                     reinterpret_cast<void*>(&hook_wc48_asia_slot71), true));
    g_orig_wc48_asia_interconf = reinterpret_cast<Wc48AsiaInterconfFn>(
        install_hook(VA_WC48_ASIA_INTERCONF, exp_asi_ipo, sizeof(exp_asi_ipo),
                     reinterpret_cast<void*>(&hook_wc48_asia_interconf), true));
    g_orig_wc48_caf_slot71 = reinterpret_cast<Wc48Slot71Fn>(
        install_hook(VA_WC48_CAF_SLOT71, exp_caf_s71, sizeof(exp_caf_s71),
                     reinterpret_cast<void*>(&hook_wc48_caf_slot71), true));

    // v0.8.0: Hook COMP::init_new_game_dates (0x00AC2C50) & COMP::add_qualified_team (0x00AC4D20)
    // to prevent phantom 2024-25 WCQ campaigns from pushing non-host teams into WC 2030 on 2026/27 New Game!
    static const uint8_t exp_init_ng[7] = { 0x6A, 0xFF, 0x68, 0x49, 0x83, 0xDE, 0x00 };
    static const uint8_t exp_add_qt[8]  = { 0x53, 0x8B, 0x5C, 0x24, 0x08, 0x55, 0x56, 0x57 };
    g_orig_wc48_comp_init_ng_dates = reinterpret_cast<Wc48CompInitNgDatesFn>(
        install_hook(VA_WC48_COMP_INIT_NG_DATES, exp_init_ng, sizeof(exp_init_ng),
                     reinterpret_cast<void*>(&hook_wc48_comp_init_ng_dates), true));
    g_orig_wc48_comp_add_qual_team = reinterpret_cast<Wc48CompAddQualTeamFn>(
        install_hook(VA_COMP_ADD_QUAL_TEAM, exp_add_qt, sizeof(exp_add_qt),
                     reinterpret_cast<void*>(&hook_wc48_comp_add_qual_team), true));

    // Patch WC_WORLD_CUP vtable slot[72] (0x0115F85C + 0x120, orig 0x007560A0 stub)
    bool vt72_ok = false;
    uint32_t cur_s72 = *reinterpret_cast<const uint32_t*>(VA_WC48_VT_SLOT72);
    if (cur_s72 == 0x007560A0u) {
        g_orig_wc48_slot72 = reinterpret_cast<Wc48Slot72Fn>(cur_s72);
        uint32_t nv = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&hook_wc48_slot72_on_stage_done));
        patch_code_bytes(VA_WC48_VT_SLOT72, reinterpret_cast<const uint8_t*>(&nv), 4);
        vt72_ok = true;
    }

    log_newgame_diag("ModernFormats Phase 2 (WC-48 v0.8.0): installed (pick=%d stg1=%d s71=%d s72_vt=%d s108=%d sa=%d cc=%d/%d/%d ofc=%d asi=%d/%d caf=%d ipo_guard=%d/%d wc30_guard=%d/%d)",
                     g_orig_wc48_pick ? 1 : 0, g_orig_wc48_stg1_ph ? 1 : 0,
                     g_orig_wc48_slot71 ? 1 : 0, vt72_ok ? 1 : 0,
                     g_orig_wc48_slot108 ? 1 : 0, g_orig_wc48_sa_s71 ? 1 : 0,
                     g_orig_wc48_cc_stage0 ? 1 : 0, g_orig_wc48_cc_slot71 ? 1 : 0,
                     g_orig_wc48_cc_get_po ? 1 : 0, g_orig_wc48_ofc_slot71 ? 1 : 0,
                     g_orig_wc48_asia_slot71 ? 1 : 0, g_orig_wc48_asia_interconf ? 1 : 0,
                     g_orig_wc48_caf_slot71 ? 1 : 0, g_orig_wc48_sam_ipo ? 1 : 0,
                     g_orig_wc48_ofc_ipo ? 1 : 0, g_orig_wc48_comp_init_ng_dates ? 1 : 0,
                     g_orig_wc48_comp_add_qual_team ? 1 : 0);
}
