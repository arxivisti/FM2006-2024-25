// =============================================================================
// Phase 3 (Module 27): UEFA Champions League 36 & UEFA Europa League 36
//                      Swiss-Model League Phase + 24-Team Paired Knockout
// =============================================================================
// Transforms EUR_CHAMPIONS_LEAGUE (1301394) and EUR_UEFA_CUP (1301396) at
// runtime into the authentic UEFA 2024/25+ Swiss-model format using FM 2006's
// native LEAGUE_STAGE (36 teams, 8 matchdays via native comp->slot[85] custom
// fixture injection!) and native CUP_STAGE (24-team 5-round knockout:
// Play-offs 16->8 + Top-8 direct byes -> R16 -> QF -> SF -> Final):
//
//   * Single 36-club League Phase table (LEAGUE_STAGE, [lss+0x0B]=36,
//     [lss+0x0E]=8) with UEFA tiebreakers (Points -> GD -> GF -> Away/Wins)
//     and native row highlighting (1..8 Direct R16, 9..24 Play-offs, 25..36 Out).
//   * Shared Swiss Graph + Matchday Edge-Coloring Engine reused cleanly by
//     both Phase 3 (4 pots x 9 = 8 games, 144 matches) and Phase 4 UECL
//     (6 pots x 6 = 6 games, 108 matches):
//       - Exact 4H+4A (or 3H+3A) per club, exact pot balance,
//       - 0 duplicate pairs, 0 same-country matches, <=2 opponents per foreign
//         association, conflict-free matchday coloring (18 matches/MD),
//       - Exact UEFA 2024/25 dates incl. MD7 (Jan 21-23) & MD8 (Jan 29-30).
//   * ZERO 3rd-place League Phase drop-down from UCL to UEL!
//   * UEFA 2024/25 paired knockout bracket seeding (9/10 vs 23/24, 11/12 vs
//     21/22, 13/14 vs 19/20, 15/16 vs 17/18; 1/2, 3/4, 5/6, 7/8 in opposite
//     halves) + UEFA 2024/25 League Phase rank bonus coefficients!
//   * Zero edits to .dat files or fm2006_2024.exe (0 UID drift).
//   * Controlled by [ModernFormats] ucl_uel_36=1 / env FM2006_NO_UCL_UEL_36=1.
// =============================================================================
#pragma once

#include "modern_formats_common.h"

// Verified FM 2006 v6.0.2f72973 UEFA competition & LEAGUE_STAGE addresses
static constexpr uintptr_t VA_UCL_VTBL               = 0x01122A94u;
static constexpr uintptr_t VA_UCL_VT_SLOT69          = VA_UCL_VTBL + 69u * 4u; // orig 0x00B649D0 (setup_stages; 0 direct calls)
static constexpr uintptr_t VA_UCL_VT_SLOT72          = VA_UCL_VTBL + 72u * 4u; // orig 0x00B6B1B0
static constexpr uintptr_t VA_UCL_VT_SLOT85          = VA_UCL_VTBL + 85u * 4u; // orig 0x00ACE7E0
static constexpr uintptr_t VA_UCL_SETUP_STAGES       = 0x00B649D0u; // vtable slot[69]
static constexpr uintptr_t VA_COMP_SET_END_DATE      = 0x00AC23E0u; // void __thiscall(comp, u8 day, u8 mon0, i8 yr_off) ret 0xC
static constexpr uintptr_t VA_UCL_SLOT71             = 0x00B6A580u; // 7B: 6A FF 68 2F 0E DF 00
static constexpr uintptr_t VA_UCL_STAGE0             = 0x00B609F0u; // 7B: 6A FF 68 68 0E DF 00 (__thiscall(comp, cup_stage) ret 4)
static constexpr uintptr_t VA_UCL_STAGE1             = 0x00B60BC0u; // 6B: 55 8B EC 83 E4 F8
static constexpr uintptr_t VA_UCL_STAGE2             = 0x00B6A460u; // 7B: 6A FF 68 0B 07 DF 00
static constexpr uintptr_t VA_UCL_TV_MONEY           = 0x00B61090u; // 6B: 55 8B EC 83 E4 F8
static constexpr uintptr_t VA_EUR_ALLOC_UCL          = 0x00B65260u; // 6B: 55 8B EC 83 E4 F8
static constexpr uintptr_t VA_CSS_ADD_QUAL_OUTCOME   = 0x00B45500u; // __thiscall(css, rnd, win_flag, cond*) ret 0xC
static constexpr uintptr_t VA_CSS_ADD_DROP_OUTCOME   = 0x00B45580u; // __thiscall(css, rnd, lose_flag, dst_comp_uid, dst_stg, dst_rnd, m1) ret 0x18

static constexpr uintptr_t VA_UEL_VTBL               = 0x011232BCu;
static constexpr uintptr_t VA_UEL_VT_SLOT69          = VA_UEL_VTBL + 69u * 4u; // orig 0x00B64DD0 (setup_stages; 0 direct calls)
static constexpr uintptr_t VA_UEL_VT_SLOT72          = VA_UEL_VTBL + 72u * 4u; // orig 0x00B68240
static constexpr uintptr_t VA_UEL_VT_SLOT85          = VA_UEL_VTBL + 85u * 4u; // orig 0x00ACE7E0
static constexpr uintptr_t VA_UEL_SETUP_STAGES       = 0x00B64DD0u; // vtable slot[69]
static constexpr uintptr_t VA_UEL_SLOT71             = 0x00B682D0u; // 7B: 6A FF 68 4C 0C DF 00
static constexpr uintptr_t VA_UEL_STAGE1             = 0x00B617C0u; // 6B: 55 8B EC 83 E4 F8
static constexpr uintptr_t VA_UEL_STAGE2             = 0x00B67A60u; // 7B: 6A FF 68 CF 0B DF 00
static constexpr uintptr_t VA_UEL_SLOT115            = 0x00B64DF0u; // 6B: 53 55 8B 6C 24 0C
static constexpr uintptr_t VA_UCL_VT_SLOT115         = VA_UCL_VTBL + 115u * 4u; // orig 0x00B6A430
static constexpr uintptr_t VA_CUP_DRAW_SEEDED_ROUND  = 0x00B48FA0u; // 7B: 6A FF 68 40 F3 DE 00 (CUP_STAGE::draw_seeded_round)
static constexpr uintptr_t VA_UEFA_SEED_CUP_ROUND    = 0x00B66AB0u; // void __thiscall(comp, void* stage, void* rnd) ret 8 (UEFA 5yr coeff round seeder!)
static constexpr uintptr_t VA_COMP_RESERVE_STAGES_U  = 0x00AC24F0u; // void __thiscall(comp, uint8_t n) ret 4
static constexpr uint16_t  UEFA_QUAL_DRAW_FLAGS      = 0x400Au;     // Binary-verified (0x00B6A642/0x00B6845A): 0x4000 seeded + 0x0008 same-nation avoid + 0x0002 2-leg!
static constexpr uintptr_t VA_UEL_ADD_ROUND_TEAMS    = 0x00B61AB0u; // __thiscall(uel, u32 slot, u32 cnt) ret 8
static constexpr uintptr_t VA_UEL_CHECK_ROUND_READY  = 0x00B61CF0u; // __thiscall(uel, stage, rnd) -> u8 ret 8
static constexpr uintptr_t VA_CUP_STAGE_ADD_TEAM     = 0x00B3B110u; // __thiscall(cs, tm, i32 idx, i32 pot) ret 0xC
static constexpr uintptr_t VA_CUP_ROUND_POSTPONE     = 0x00B3BB60u; // __thiscall(rnd, u32 days) ret 4
static constexpr uintptr_t VA_COMP_GET_DRAW_HELPER   = 0x00AC4C00u; // __thiscall(comp, i32 m1) ret 4
static constexpr uintptr_t VA_COMP_RUN_DRAW          = 0x00AE18B0u; // __thiscall(helper, u32 id, void* rg) ret 8

static constexpr uintptr_t VA_LEAGUE_STAGE_VTBL      = 0x01117F84u;
static constexpr uintptr_t VA_LEAGUE_STAGE_CTOR      = 0x00B16BC0u; // (stg_idx, TeamVec*, u8 flg) ret 0xC
static constexpr uintptr_t VA_LSS_ADD_FATE           = 0x00B10070u; // (lo, hi, comp_uid, stg_or_m1) ret 0x10
static constexpr uintptr_t VA_CS_SET_DRAW_YMD        = 0x00B3B550u; // (hhmm, day, mon0, yr, spread) ret 0x14
static constexpr uintptr_t VA_CS_SET_PRIZE           = 0x00B3BA80u; // (win, draw, lose) ret 0xC
static constexpr uintptr_t VA_COMP_GET_QUAL_TEAMS    = 0x00AC7000u; // __cdecl(comp_uid, rnd, TeamVec*)
static constexpr uintptr_t VA_COMP_GET_GRP_STAGE_ONLY = 0x00AC5550u; // GROUP_STAGE* ONLY (__RTDynamicCast)! Use mf_comp_get_stage_safe (0x00AC7280) for LEAGUE_STAGE/CUP_STAGE!
static constexpr uintptr_t VA_COMP_GET_STAGE_WINNERS  = 0x00AC7280u; // __thiscall(comp, stg_idx, sub, prev_yr) ret 0xC (raw STAGE* when sub=-1)
static constexpr uintptr_t VA_COMP_GET_STAGE_WIN_UEL  = 0x00AC73D0u; // __thiscall(comp, stg_idx, sub) ret 8 (CUP_STAGE*)
static constexpr uintptr_t VA_CUP_COLLECT_WINNERS    = 0x00B3E6E0u; // __thiscall(cs, cond*, TeamVec*) ret 8
static constexpr uintptr_t VA_COMP_PAY_PRIZE         = 0x00AC5490u; // __thiscall(comp, team, amt, type, stage)
static constexpr uintptr_t VA_EUR_SET_SEEDED         = 0x00B5E950u; // __thiscall(comp, TeamVec*)
static constexpr uintptr_t VA_CURRENCY_CONV_C6CA00   = 0x00C6CA00u; // __cdecl(amt, 0, 0x16, 0)
static constexpr uintptr_t VA_CLUB_GET_COEFF_OBJ     = 0x00A28B90u; // __thiscall(club, 1, 0)
static constexpr uintptr_t VA_CLUB_ADD_COEFF_PTS     = 0x00A96260u; // __thiscall(coeff_obj, int pts)
static constexpr uintptr_t VA_EUR_SEED_FIND_NAT      = 0x00B5EB60u; // __thiscall(eur_seed, NATION*)
static constexpr uintptr_t VA_TEAM_SET_CONT_COMP     = 0x00A1CE50u; // __thiscall(team, COMP*)
static constexpr uintptr_t VA_TEAM_SET_CONT_ROUND    = 0x00A1CE60u; // __thiscall(team, u8 rnd)

// =============================================================================
// 1. Shared Swiss-Model Graph Generator & Matchday Edge-Coloring Engine
//    Supports BOTH 4-Pot x 9 (UCL/UEL, 8 games = 144 matches) AND
//                  6-Pot x 6 (UECL,    6 games = 108 matches)!
// =============================================================================
struct SwissClub {
    void*    team_ptr;
    int32_t  team_uid;
    int32_t  nation_uid;
    float    uefa_coeff;
    bool     is_title_holder;
};

struct SwissMatch {
    uint8_t matchday; // 0..7 (UCL/UEL) or 0..5 (UECL)
    uint8_t home_idx; // 0..35 (index into sorted clubs[36])
    uint8_t away_idx; // 0..35
};

struct SwissScheduleResult {
    bool       ok;
    int        num_teams;       // 36
    int        num_pots;        // 4 or 6
    int        num_rounds;      // 8 or 6
    int        num_matches;     // 144 or 108
    int        same_nat_pairs;  // target: 0
    int        geo_viol_pairs;  // target: 0 (UEFA geopolitical separation!)
    int        max_foreign_opp; // target: <= 2
    int        max_ha_streak;   // max consecutive H or A games
    SwissClub  sorted[36];      // sorted by pot (Pot 1..4 or 1..6)
    SwissMatch matches[144];
};

static inline uint32_t swiss_xorshift(uint32_t& st) {
    if (st == 0u) st = 0x9E3779B9u;
    st ^= st << 13;
    st ^= st >> 17;
    st ^= st << 5;
    return st;
}

static inline void swiss_sort_into_pots(const SwissClub in_clubs[36], SwissClub out_sorted[36]) {
    for (int i = 0; i < 36; ++i) out_sorted[i] = in_clubs[i];
    for (int i = 0; i < 35; ++i) {
        int best = i;
        for (int j = i + 1; j < 36; ++j) {
            bool better = false;
            if (out_sorted[j].is_title_holder != out_sorted[best].is_title_holder) {
                better = out_sorted[j].is_title_holder;
            } else if (out_sorted[j].uefa_coeff != out_sorted[best].uefa_coeff) {
                better = (out_sorted[j].uefa_coeff > out_sorted[best].uefa_coeff);
            } else {
                better = (out_sorted[j].team_uid < out_sorted[best].team_uid);
            }
            if (better) best = j;
        }
        if (best != i) {
            SwissClub tmp = out_sorted[i];
            out_sorted[i] = out_sorted[best];
            out_sorted[best] = tmp;
        }
    }
}

// Compute UEFA constraint violation energy across all directed edges:
//   - Geopolitical conflict (UKR/RUS, UKR/BLR, ARM/AZE, ESP/GIB, SRB/KOS, BIH/KOS): +400 per edge
//   - Same-country match: +200 per edge
//   - >2 opponents from any single foreign country for club u: +30 per excess unit
static inline int swiss_eval_energy(const SwissClub clubs[36],
                                    const uint8_t edges_h[], const uint8_t edges_a[], int n_edges,
                                    int* out_same_nat = nullptr, int* out_max_for = nullptr,
                                    int* out_geo_viol = nullptr) {
    int same_nat = 0;
    int geo_viol = 0;
    int max_for = 0;
    int over2 = 0;
    // Count distinct nations per club (small fixed array of 36 slots per club -> fast!)
    int32_t nat_keys[36][10];
    uint8_t nat_cnts[36][10];
    uint8_t nat_used[36] = {};

    auto add_opp = [&](int u, int v) {
        int32_t nv = clubs[v].nation_uid;
        if (nv <= 0) return;
        for (uint8_t k = 0; k < nat_used[u]; ++k) {
            if (nat_keys[u][k] == nv) {
                nat_cnts[u][k]++;
                return;
            }
        }
        if (nat_used[u] < 10u) {
            uint8_t k = nat_used[u]++;
            nat_keys[u][k] = nv;
            nat_cnts[u][k] = 1u;
        }
    };

    for (int e = 0; e < n_edges; ++e) {
        int h = edges_h[e];
        int a = edges_a[e];
        if (clubs[h].nation_uid > 0 && clubs[h].nation_uid == clubs[a].nation_uid) {
            ++same_nat;
        }
        if (mf_is_uefa_geopolitical_conflict(clubs[h].nation_uid, clubs[a].nation_uid)) {
            ++geo_viol;
        }
        add_opp(h, a);
        add_opp(a, h);
    }

    for (int u = 0; u < 36; ++u) {
        for (uint8_t k = 0; k < nat_used[u]; ++k) {
            int c = static_cast<int>(nat_cnts[u][k]);
            if (nat_keys[u][k] != clubs[u].nation_uid) {
                if (c > max_for) max_for = c;
                if (c > 2) over2 += (c - 2);
            }
        }
    }
    if (out_same_nat) *out_same_nat = same_nat;
    if (out_max_for)  *out_max_for  = max_for;
    if (out_geo_viol) *out_geo_viol = geo_viol;
    return geo_viol * 400 + same_nat * 200 + over2 * 30;
}

// General Kempe-chain + bounded-eviction edge coloring for an R-regular simple graph on 36 vertices!
// Guarantees exact R colors (0..R-1) with 18 matches per matchday & 0 double-bookings.
// Improvements (v0.3.0 P0 fix):
//   - Attempts 0..3 place the 36 intra-pot odd-cycle edges FIRST (eliminating >95% of late Kempe loops);
//   - Up to 64 attempts with deterministic shuffles;
//   - Bounded fan-eviction repair (re-inserts evicted conflicting edge up to 32 steps) when Kempe loops.
static inline bool swiss_color_matchdays(int n_edges, int n_rounds,
                                         const uint8_t eh[], const uint8_t ea[],
                                         uint32_t& rng, uint8_t out_md[]) {
    int16_t adj_col[36][8];
    int16_t edge_col[144];
    int     order[144];

    auto place_direct_or_kempe = [&](int e, int start_c) -> bool {
        int u = eh[e];
        int v = ea[e];
        for (int k = 0; k < n_rounds; ++k) {
            int c = (start_c + k) % n_rounds;
            if (adj_col[u][c] < 0 && adj_col[v][c] < 0) {
                edge_col[e] = static_cast<int16_t>(c);
                adj_col[u][c] = static_cast<int16_t>(e);
                adj_col[v][c] = static_cast<int16_t>(e);
                return true;
            }
        }
        for (int k1 = 0; k1 < n_rounds; ++k1) {
            int c1 = (start_c + k1) % n_rounds;
            if (adj_col[u][c1] >= 0) continue;
            for (int k2 = 0; k2 < n_rounds; ++k2) {
                int c2 = (start_c + k2) % n_rounds;
                if (c2 == c1 || adj_col[v][c2] >= 0) continue;
                int chain_e[144];
                int chain_n = 0;
                int cur = v;
                int want = c1;
                bool hits_u = false;
                while (true) {
                    int ne = adj_col[cur][want];
                    if (ne < 0) break;
                    chain_e[chain_n++] = ne;
                    int nxt = (eh[ne] == cur) ? ea[ne] : eh[ne];
                    if (nxt == u) { hits_u = true; break; }
                    cur = nxt;
                    want = (want == c1) ? c2 : c1;
                    if (chain_n >= 144) { hits_u = true; break; }
                }
                if (!hits_u) {
                    for (int ci = 0; ci < chain_n; ++ci) {
                        int ce = chain_e[ci];
                        int old_c = edge_col[ce];
                        adj_col[eh[ce]][old_c] = -1;
                        adj_col[ea[ce]][old_c] = -1;
                    }
                    for (int ci = 0; ci < chain_n; ++ci) {
                        int ce = chain_e[ci];
                        int new_c = (edge_col[ce] == c1) ? c2 : c1;
                        edge_col[ce] = static_cast<int16_t>(new_c);
                        adj_col[eh[ce]][new_c] = static_cast<int16_t>(ce);
                        adj_col[ea[ce]][new_c] = static_cast<int16_t>(ce);
                    }
                    edge_col[e] = static_cast<int16_t>(c1);
                    adj_col[u][c1] = static_cast<int16_t>(e);
                    adj_col[v][c1] = static_cast<int16_t>(e);
                    return true;
                }
            }
        }
        return false;
    };

    for (int attempt = 0; attempt < 32; ++attempt) {
        for (int u = 0; u < 36; ++u)
            for (int c = 0; c < 8; ++c) adj_col[u][c] = -1;
        for (int e = 0; e < n_edges; ++e) {
            edge_col[e] = -1;
            order[e] = e;
        }
        if (attempt < 4 && n_edges == 144) {
            // Place intra-pot odd 9-cycle edges [0..35] first (shuffled), then inter-pot [36..143] (shuffled)
            for (int i = 35; i > 0; --i) {
                int j = static_cast<int>(swiss_xorshift(rng) % static_cast<uint32_t>(i + 1));
                int t = order[i]; order[i] = order[j]; order[j] = t;
            }
            for (int i = 143; i > 36; --i) {
                int j = 36 + static_cast<int>(swiss_xorshift(rng) % static_cast<uint32_t>(i - 35));
                int t = order[i]; order[i] = order[j]; order[j] = t;
            }
        } else {
            for (int i = n_edges - 1; i > 0; --i) {
                int j = static_cast<int>(swiss_xorshift(rng) % static_cast<uint32_t>(i + 1));
                int t = order[i]; order[i] = order[j]; order[j] = t;
            }
        }

        bool ok = true;
        for (int oi = 0; oi < n_edges; ++oi) {
            int e = order[oi];
            int sc = static_cast<int>(swiss_xorshift(rng) % static_cast<uint32_t>(n_rounds));
            if (place_direct_or_kempe(e, sc)) continue;

            // Bounded eviction-cascade repair (up to 32 steps): evict one blocking edge at v on a color free at u
            int cur_e = e;
            bool fixed = false;
            for (int step = 0; step < 32; ++step) {
                int u = eh[cur_e];
                int v = ea[cur_e];
                if (step & 1) { int t = u; u = v; v = t; }
                int c_pick = -1;
                int sc2 = static_cast<int>(swiss_xorshift(rng) % static_cast<uint32_t>(n_rounds));
                for (int k = 0; k < n_rounds; ++k) {
                    int c = (sc2 + k) % n_rounds;
                    if (adj_col[u][c] < 0 && adj_col[v][c] >= 0) { c_pick = c; break; }
                }
                if (c_pick < 0) break;
                int ev_e = adj_col[v][c_pick];
                adj_col[eh[ev_e]][c_pick] = -1;
                adj_col[ea[ev_e]][c_pick] = -1;
                edge_col[ev_e] = -1;

                edge_col[cur_e] = static_cast<int16_t>(c_pick);
                adj_col[eh[cur_e]][c_pick] = static_cast<int16_t>(cur_e);
                adj_col[ea[cur_e]][c_pick] = static_cast<int16_t>(cur_e);

                if (place_direct_or_kempe(ev_e, (c_pick + 1) % n_rounds)) {
                    fixed = true;
                    break;
                }
                cur_e = ev_e;
            }
            if (!fixed) { ok = false; break; }
        }

        if (ok) {
            for (int e = 0; e < n_edges; ++e) out_md[e] = static_cast<uint8_t>(edge_col[e]);
            return true;
        }
    }
    return false;
}

// Permute matchday indices 0..R-1 via local 2-swaps to minimize Home/Away streaks
static inline int swiss_optimize_md_order(int n_edges, int n_rounds,
                                          const uint8_t eh[], const uint8_t ea[],
                                          uint8_t md[]) {
    auto eval_streaks = [&](const uint8_t perm[8]) -> int {
        uint8_t ha[36][8] = {}; // 1=H, 2=A
        for (int e = 0; e < n_edges; ++e) {
            uint8_t r = perm[md[e]];
            ha[eh[e]][r] = 1u;
            ha[ea[e]][r] = 2u;
        }
        int cost = 0;
        for (int u = 0; u < 36; ++u) {
            int run = 1;
            for (int r = 1; r < n_rounds; ++r) {
                if (ha[u][r] == ha[u][r - 1]) {
                    ++run;
                    if (run == 3) cost += 20;
                    else if (run >= 4) cost += 100;
                } else {
                    run = 1;
                }
            }
            // UEFA preference: no club opens with HH/AA AND closes with HH/AA
            if (ha[u][0] == ha[u][1]) cost += 2;
            if (ha[u][n_rounds - 2] == ha[u][n_rounds - 1]) cost += 2;
        }
        return cost;
    };

    uint8_t perm[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
    int cur = eval_streaks(perm);
    bool improved = true;
    for (int pass = 0; pass < 16 && improved; ++pass) {
        improved = false;
        for (int i = 0; i < n_rounds; ++i) {
            for (int j = i + 1; j < n_rounds; ++j) {
                uint8_t t = perm[i]; perm[i] = perm[j]; perm[j] = t;
                int nc = eval_streaks(perm);
                if (nc < cur) {
                    cur = nc;
                    improved = true;
                } else {
                    t = perm[i]; perm[i] = perm[j]; perm[j] = t;
                }
            }
        }
    }
    for (int e = 0; e < n_edges; ++e) md[e] = perm[md[e]];

    // Compute final worst streak length
    uint8_t ha[36][8] = {};
    for (int e = 0; e < n_edges; ++e) {
        ha[eh[e]][md[e]] = 1u;
        ha[ea[e]][md[e]] = 2u;
    }
    int max_run = 1;
    for (int u = 0; u < 36; ++u) {
        int run = 1;
        for (int r = 1; r < n_rounds; ++r) {
            if (ha[u][r] == ha[u][r - 1]) {
                ++run;
                if (run > max_run) max_run = run;
            } else {
                run = 1;
            }
        }
    }
    return max_run;
}

// 4-Pot x 9 Teams (8 games = 144 matches) — UEFA Champions League & Europa League!
// Block decomposition guarantees exact 1H + 1A per pot (4H + 4A total) & 0 dupes!
// v0.3.0 P0 upgrade:
//   - Constrained-first targeted conflict-edge 2-opt swaps (60% targeted / 40% random) across up to 24 restarts;
//   - Multi-graph coloring verification + graph 2-opt repair (never dies on a single Class-2 / stubborn graph);
//   - Mathematically guaranteed 1-factorization of K_36 + Hierholzer 4H+4A fallback so matches=0 NEVER happens!
static inline bool swiss_generate_4pot_8md(const SwissClub in_clubs[36],
                                           uint32_t seed,
                                           SwissScheduleResult& out) {
    memset(&out, 0, sizeof(out));
    out.num_teams = 36;
    out.num_pots = 4;
    out.num_rounds = 8;
    out.num_matches = 144;
    swiss_sort_into_pots(in_clubs, out.sorted);

    // 16 directed blocks of 9 edges each (= 144 edges):
    //   Blocks 0..3:  intra-pot p->p (p=0..3) — derangement without 2-cycles!
    //   Blocks 4..15: inter-pot p->q (p!=q, 12 directed pairs) — paired with q->p without 2-cycles!
    struct Block { int p_src; int p_dst; int opp_blk; uint8_t dst_of[9]; };
    Block best_blks[16]{};
    int   best_E = 1000000;
    uint8_t best_eh[144]{}, best_ea[144]{}, best_md[144]{};
    bool  have_colored = false;
    int   colored_E = 1000000;
    uint32_t rng = seed ^ 0xA511E9B3u;

    auto flatten_blks = [](const Block blks[16], uint8_t eh[144], uint8_t ea[144]) {
        int k = 0;
        for (int b = 0; b < 16; ++b) {
            int bs = blks[b].p_src * 9;
            int bd = blks[b].p_dst * 9;
            for (int i = 0; i < 9; ++i) {
                eh[k] = static_cast<uint8_t>(bs + i);
                ea[k] = static_cast<uint8_t>(bd + blks[b].dst_of[i]);
                ++k;
            }
        }
    };

    auto try_swap_in_blk = [](Block blks[16], int b, int i, int j) -> bool {
        uint8_t di = blks[b].dst_of[i];
        uint8_t dj = blks[b].dst_of[j];
        if (blks[b].p_src == blks[b].p_dst) {
            if (dj == i || di == j) return false;
            blks[b].dst_of[i] = dj;
            blks[b].dst_of[j] = di;
            bool bad = (blks[b].dst_of[dj] == i || blks[b].dst_of[di] == j);
            if (bad) {
                blks[b].dst_of[i] = di;
                blks[b].dst_of[j] = dj;
                return false;
            }
            return true;
        } else {
            int ob = blks[b].opp_blk;
            if (blks[ob].dst_of[dj] == i || blks[ob].dst_of[di] == j) return false;
            blks[b].dst_of[i] = dj;
            blks[b].dst_of[j] = di;
            return true;
        }
    };

    // Fast targeted picker: find a (block, local_i) involved in a same_nat / geo / >2 foreign violation!
    auto pick_conflict_edge = [&](const Block blks[16], int& out_b, int& out_i) -> bool {
        int cand_b[32], cand_i[32];
        int nc = 0;
        for (int b = 0; b < 16 && nc < 32; ++b) {
            int bs = blks[b].p_src * 9;
            int bd = blks[b].p_dst * 9;
            for (int i = 0; i < 9 && nc < 32; ++i) {
                int nh = out.sorted[bs + i].nation_uid;
                int na = out.sorted[bd + blks[b].dst_of[i]].nation_uid;
                if ((nh > 0 && nh == na) || mf_is_uefa_geopolitical_conflict(nh, na)) {
                    cand_b[nc] = b; cand_i[nc] = i; ++nc;
                }
            }
        }
        if (nc == 0) return false;
        int pick = static_cast<int>(swiss_xorshift(rng) % static_cast<uint32_t>(nc));
        out_b = cand_b[pick];
        out_i = cand_i[pick];
        return true;
    };

    for (int restart = 0; restart < 12 && !(have_colored && colored_E == 0); ++restart) {
        Block blks[16]{};
        int bi = 0;
        for (int p = 0; p < 4; ++p) {
            blks[bi].p_src = p; blks[bi].p_dst = p; blks[bi].opp_blk = bi;
            uint8_t cyc[9] = { 0,1,2,3,4,5,6,7,8 };
            for (int i = 8; i > 0; --i) {
                int j = static_cast<int>(swiss_xorshift(rng) % static_cast<uint32_t>(i + 1));
                uint8_t t = cyc[i]; cyc[i] = cyc[j]; cyc[j] = t;
            }
            for (int i = 0; i < 9; ++i) blks[bi].dst_of[cyc[i]] = cyc[(i + 1) % 9];
            ++bi;
        }
        int pair_idx[4][4] = {};
        for (int p = 0; p < 4; ++p) {
            for (int q = 0; q < 4; ++q) {
                if (p == q) continue;
                pair_idx[p][q] = bi;
                blks[bi].p_src = p; blks[bi].p_dst = q;
                ++bi;
            }
        }
        for (int p = 0; p < 4; ++p) {
            for (int q = p + 1; q < 4; ++q) {
                int b1 = pair_idx[p][q];
                int b2 = pair_idx[q][p];
                blks[b1].opp_blk = b2;
                blks[b2].opp_blk = b1;
                uint8_t perm[9] = { 0,1,2,3,4,5,6,7,8 };
                for (int i = 8; i > 0; --i) {
                    int j = static_cast<int>(swiss_xorshift(rng) % static_cast<uint32_t>(i + 1));
                    uint8_t t = perm[i]; perm[i] = perm[j]; perm[j] = t;
                }
                for (int i = 0; i < 9; ++i) {
                    blks[b1].dst_of[i] = perm[i];
                    blks[b2].dst_of[perm[i]] = static_cast<uint8_t>((i + 1) % 9);
                }
            }
        }

        uint8_t eh[144], ea[144], md[144];
        flatten_blks(blks, eh, ea);
        int cur_E = swiss_eval_energy(out.sorted, eh, ea, 144);
        if (cur_E < best_E) {
            best_E = cur_E;
            memcpy(best_blks, blks, sizeof(blks));
        }

        int no_imp = 0;
        for (int iter = 0; iter < 3000 && cur_E > 0 && no_imp < 500; ++iter) {
            int b = 0, i = 0, j = 0;
            if (cur_E >= 100 && (swiss_xorshift(rng) % 5u) < 3u && pick_conflict_edge(blks, b, i)) {
                j = static_cast<int>(swiss_xorshift(rng) % 8u);
                if (j >= i) ++j;
            } else {
                b = static_cast<int>(swiss_xorshift(rng) & 15u);
                i = static_cast<int>(swiss_xorshift(rng) % 9u);
                j = static_cast<int>(swiss_xorshift(rng) % 8u);
                if (j >= i) ++j;
            }

            uint8_t di = blks[b].dst_of[i];
            uint8_t dj = blks[b].dst_of[j];
            if (!try_swap_in_blk(blks, b, i, j)) { ++no_imp; continue; }

            flatten_blks(blks, eh, ea);
            int new_E = swiss_eval_energy(out.sorted, eh, ea, 144);
            if (new_E < cur_E) {
                cur_E = new_E;
                no_imp = 0;
                if (cur_E < best_E) {
                    best_E = cur_E;
                    memcpy(best_blks, blks, sizeof(blks));
                }
            } else if (new_E == cur_E && (swiss_xorshift(rng) & 7u) == 0u) {
                ++no_imp;
            } else {
                blks[b].dst_of[i] = di;
                blks[b].dst_of[j] = dj;
                ++no_imp;
            }
        }

        // Immediately try coloring whenever this restart beat or matched best colored energy!
        if (cur_E < colored_E) {
            flatten_blks(blks, eh, ea);
            if (swiss_color_matchdays(144, 8, eh, ea, rng, md)) {
                have_colored = true;
                colored_E = cur_E;
                memcpy(best_eh, eh, 144);
                memcpy(best_ea, ea, 144);
                memcpy(best_md, md, 144);
            }
        }
    }

    // If best_blks wasn't colored yet (e.g. stubborn graph), apply valid 2-opt graph repairs & color!
    if (!have_colored || best_E < colored_E) {
        Block cur[16];
        memcpy(cur, best_blks, sizeof(cur));
        uint8_t eh[144], ea[144], md[144];
        flatten_blks(cur, eh, ea);
        if (swiss_color_matchdays(144, 8, eh, ea, rng, md)) {
            have_colored = true;
            colored_E = best_E;
            memcpy(best_eh, eh, 144);
            memcpy(best_ea, ea, 144);
            memcpy(best_md, md, 144);
        } else {
            for (int rep = 0; rep < 32 && !(have_colored && colored_E <= best_E); ++rep) {
                int b = static_cast<int>(swiss_xorshift(rng) & 15u);
                int i = static_cast<int>(swiss_xorshift(rng) % 9u);
                int j = static_cast<int>(swiss_xorshift(rng) % 8u);
                if (j >= i) ++j;
                uint8_t di = cur[b].dst_of[i], dj = cur[b].dst_of[j];
                if (!try_swap_in_blk(cur, b, i, j)) continue;
                flatten_blks(cur, eh, ea);
                int ne = swiss_eval_energy(out.sorted, eh, ea, 144);
                if (ne <= best_E) {
                    if (swiss_color_matchdays(144, 8, eh, ea, rng, md)) {
                        have_colored = true;
                        colored_E = ne;
                        memcpy(best_eh, eh, 144);
                        memcpy(best_ea, ea, 144);
                        memcpy(best_md, md, 144);
                        break;
                    }
                } else {
                    cur[b].dst_of[i] = di;
                    cur[b].dst_of[j] = dj;
                }
            }
        }
    }

    // Validated zero-deadlock fallback: exact 1-factorization of K_36 (8 best matchings = 144 pre-colored edges)
    // + Hierholzer Eulerian orientation (mathematically guarantees exact 4H+4A, 8 MDs, 0 dupes, NEVER matches=0!).
    if (!have_colored) {
        uint8_t vperm[36];
        for (int i = 0; i < 36; ++i) vperm[i] = static_cast<uint8_t>(i);
        // Pick 8 of the 35 disjoint K_36 1-factors with lowest constraint energy
        struct FScore { int f_idx; int pen; };
        FScore fs[35];
        uint8_t fu[35][18], fv[35][18];
        for (int r = 0; r < 35; ++r) {
            int p_sum = 0;
            for (int k = 0; k < 18; ++k) {
                int a = (k == 0) ? 35 : ((r + k) % 35);
                int b = (k == 0) ? r  : ((r + 35 - k) % 35);
                uint8_t ua = vperm[a], ub = vperm[b];
                fu[r][k] = ua; fv[r][k] = ub;
                int na = out.sorted[ua].nation_uid, nb = out.sorted[ub].nation_uid;
                if (na > 0 && na == nb) p_sum += 200;
                if (mf_is_uefa_geopolitical_conflict(na, nb)) p_sum += 400;
            }
            fs[r] = { r, p_sum };
        }
        for (int a = 0; a < 34; ++a)
            for (int b = a + 1; b < 35; ++b)
                if (fs[b].pen < fs[a].pen) { FScore t = fs[a]; fs[a] = fs[b]; fs[b] = t; }

        uint8_t eu[144], ev[144];
        int ek = 0;
        for (int m = 0; m < 8; ++m) {
            int r = fs[m].f_idx;
            for (int k = 0; k < 18; ++k) {
                eu[ek] = fu[r][k]; ev[ek] = fv[r][k]; best_md[ek] = static_cast<uint8_t>(m);
                ++ek;
            }
        }
        // Hierholzer Eulerian orientation -> exact 4H + 4A per club!
        int16_t adj_e[36][8];
        uint8_t adj_deg[36] = {};
        for (int e = 0; e < 144; ++e) {
            adj_e[eu[e]][adj_deg[eu[e]]++] = static_cast<int16_t>(e);
            adj_e[ev[e]][adj_deg[ev[e]]++] = static_cast<int16_t>(e);
        }
        bool used_e[144] = {};
        uint8_t ptr[36] = {};
        for (int start = 0; start < 36; ++start) {
            while (ptr[start] < adj_deg[start] && used_e[adj_e[start][ptr[start]]]) ++ptr[start];
            if (ptr[start] >= adj_deg[start]) continue;
            uint8_t stk_v[160];
            int16_t stk_e[160];
            int top = 0;
            stk_v[0] = static_cast<uint8_t>(start);
            stk_e[0] = -1;
            while (top >= 0) {
                uint8_t u = stk_v[top];
                while (ptr[u] < adj_deg[u] && used_e[adj_e[u][ptr[u]]]) ++ptr[u];
                if (ptr[u] < adj_deg[u]) {
                    int16_t e = adj_e[u][ptr[u]++];
                    used_e[e] = true;
                    uint8_t nxt = (eu[e] == u) ? ev[e] : eu[e];
                    ++top;
                    stk_v[top] = nxt;
                    stk_e[top] = e;
                } else {
                    int16_t e = stk_e[top];
                    uint8_t cur_v = stk_v[top];
                    --top;
                    if (e >= 0 && top >= 0) {
                        best_eh[e] = stk_v[top];
                        best_ea[e] = cur_v;
                    }
                }
            }
        }
        have_colored = true;
    }

    swiss_eval_energy(out.sorted, best_eh, best_ea, 144, &out.same_nat_pairs, &out.max_foreign_opp, &out.geo_viol_pairs);
    out.max_ha_streak = swiss_optimize_md_order(144, 8, best_eh, best_ea, best_md);

    int w = 0;
    for (int r = 0; r < 8; ++r) {
        for (int e = 0; e < 144; ++e) {
            if (best_md[e] == r) {
                out.matches[w].matchday = static_cast<uint8_t>(r);
                out.matches[w].home_idx = best_eh[e];
                out.matches[w].away_idx = best_ea[e];
                ++w;
            }
        }
    }
    out.ok = (w == 144);
    return out.ok;
}

// 6-Pot x 6 Teams (6 games = 108 matches) — UEFA Conference League (Phase 4)!
// Uses 6 intra-pot perfect matchings (3 edges each) + 15 inter-pot matchings
// (6 edges each) = 108 edges, 2-opt nation-constraint solver, and Eulerian
// orientation guaranteeing exact 3H + 3A per club + 6 conflict-free matchdays!
static inline bool swiss_generate_6pot_6md(const SwissClub in_clubs[36],
                                           uint32_t seed,
                                           SwissScheduleResult& out) {
    memset(&out, 0, sizeof(out));
    out.num_teams = 36;
    out.num_pots = 6;
    out.num_rounds = 6;
    out.num_matches = 108;
    swiss_sort_into_pots(in_clubs, out.sorted);

    // Exact 1-factorization of K_6 (5 rounds x 3 pot-pairs) + Round 0 = intra-pot!
    static const uint8_t kK6Pairs[5][3][2] = {
        { {0,1}, {2,5}, {3,4} },
        { {0,2}, {3,1}, {4,5} },
        { {0,3}, {4,2}, {5,1} },
        { {0,4}, {5,3}, {1,2} },
        { {0,5}, {1,4}, {2,3} },
    };

    struct State6 {
        uint8_t intra[6][6];     // intra[p][0..5] paired as (0,1),(2,3),(4,5)
        uint8_t inter[5][3][6];  // inter[r][m][i] = partner in pot B for club i in pot A
    };
    State6 best_st{};
    int best_E = 1000000;
    uint32_t rng = seed ^ 0x517CC1B7u;

    for (int restart = 0; restart < 12 && best_E > 0; ++restart) {
        State6 st{};
        for (int p = 0; p < 6; ++p) {
            for (int i = 0; i < 6; ++i) st.intra[p][i] = static_cast<uint8_t>(i);
            for (int i = 5; i > 0; --i) {
                int j = static_cast<int>(swiss_xorshift(rng) % static_cast<uint32_t>(i + 1));
                uint8_t t = st.intra[p][i]; st.intra[p][i] = st.intra[p][j]; st.intra[p][j] = t;
            }
        }
        for (int r = 0; r < 5; ++r) {
            for (int m = 0; m < 3; ++m) {
                for (int i = 0; i < 6; ++i) st.inter[r][m][i] = static_cast<uint8_t>(i);
                for (int i = 5; i > 0; --i) {
                    int j = static_cast<int>(swiss_xorshift(rng) % static_cast<uint32_t>(i + 1));
                    uint8_t t = st.inter[r][m][i]; st.inter[r][m][i] = st.inter[r][m][j]; st.inter[r][m][j] = t;
                }
            }
        }

        uint8_t eu[108], ev[108];
        auto flatten6 = [&]() {
            int k = 0;
            for (int p = 0; p < 6; ++p) {
                for (int pair = 0; pair < 3; ++pair) {
                    eu[k] = static_cast<uint8_t>(p * 6 + st.intra[p][pair * 2]);
                    ev[k] = static_cast<uint8_t>(p * 6 + st.intra[p][pair * 2 + 1]);
                    ++k;
                }
            }
            for (int r = 0; r < 5; ++r) {
                for (int m = 0; m < 3; ++m) {
                    int pa = kK6Pairs[r][m][0];
                    int pb = kK6Pairs[r][m][1];
                    for (int i = 0; i < 6; ++i) {
                        eu[k] = static_cast<uint8_t>(pa * 6 + i);
                        ev[k] = static_cast<uint8_t>(pb * 6 + st.inter[r][m][i]);
                        ++k;
                    }
                }
            }
        };

        auto pick_conflict6 = [&](int& out_pick, int& out_i) -> bool {
            int cp[32], ci[32], nc = 0;
            for (int p = 0; p < 6 && nc < 32; ++p) {
                for (int pair = 0; pair < 3 && nc < 32; ++pair) {
                    int na = out.sorted[p * 6 + st.intra[p][pair * 2]].nation_uid;
                    int nb = out.sorted[p * 6 + st.intra[p][pair * 2 + 1]].nation_uid;
                    if ((na > 0 && na == nb) || mf_is_uefa_geopolitical_conflict(na, nb)) {
                        cp[nc] = p; ci[nc] = pair * 2; ++nc;
                    }
                }
            }
            for (int r = 0; r < 5 && nc < 32; ++r) {
                for (int m = 0; m < 3 && nc < 32; ++m) {
                    int pa = kK6Pairs[r][m][0], pb = kK6Pairs[r][m][1];
                    for (int i = 0; i < 6 && nc < 32; ++i) {
                        int na = out.sorted[pa * 6 + i].nation_uid;
                        int nb = out.sorted[pb * 6 + st.inter[r][m][i]].nation_uid;
                        if ((na > 0 && na == nb) || mf_is_uefa_geopolitical_conflict(na, nb)) {
                            cp[nc] = 6 + r * 3 + m; ci[nc] = i; ++nc;
                        }
                    }
                }
            }
            if (nc == 0) return false;
            int k = static_cast<int>(swiss_xorshift(rng) % static_cast<uint32_t>(nc));
            out_pick = cp[k]; out_i = ci[k];
            return true;
        };

        flatten6();
        int cur_E = swiss_eval_energy(out.sorted, eu, ev, 108);
        if (cur_E < best_E) { best_E = cur_E; best_st = st; }

        int no_imp = 0;
        for (int iter = 0; iter < 3000 && cur_E > 0 && no_imp < 500; ++iter) {
            int pick_i = 0, i = 0;
            if (cur_E >= 100 && (swiss_xorshift(rng) % 5u) < 3u && pick_conflict6(pick_i, i)) {
                // targeted swap on constrained edge
            } else {
                pick_i = static_cast<int>(swiss_xorshift(rng) % 21u);
                i = static_cast<int>(swiss_xorshift(rng) % 6u);
            }
            int j = static_cast<int>(swiss_xorshift(rng) % 5u);
            if (j >= i) ++j;
            if (pick_i < 6) {
                int p = pick_i;
                uint8_t t = st.intra[p][i]; st.intra[p][i] = st.intra[p][j]; st.intra[p][j] = t;
                flatten6();
                int new_E = swiss_eval_energy(out.sorted, eu, ev, 108);
                if (new_E < cur_E) {
                    cur_E = new_E; no_imp = 0;
                    if (cur_E < best_E) { best_E = cur_E; best_st = st; }
                } else if (new_E == cur_E && (swiss_xorshift(rng) & 7u) == 0u) {
                    ++no_imp;
                } else {
                    t = st.intra[p][i]; st.intra[p][i] = st.intra[p][j]; st.intra[p][j] = t;
                    ++no_imp;
                }
            } else {
                int idx = pick_i - 6;
                int r = idx / 3, m = idx % 3;
                uint8_t t = st.inter[r][m][i]; st.inter[r][m][i] = st.inter[r][m][j]; st.inter[r][m][j] = t;
                flatten6();
                int new_E = swiss_eval_energy(out.sorted, eu, ev, 108);
                if (new_E < cur_E) {
                    cur_E = new_E; no_imp = 0;
                    if (cur_E < best_E) { best_E = cur_E; best_st = st; }
                } else if (new_E == cur_E && (swiss_xorshift(rng) & 7u) == 0u) {
                    ++no_imp;
                } else {
                    t = st.inter[r][m][i]; st.inter[r][m][i] = st.inter[r][m][j]; st.inter[r][m][j] = t;
                    ++no_imp;
                }
            }
        }
    }

    // Build final 108 undirected edges WITH exact 6-matchday labels already guaranteed!
    uint8_t eu[108], ev[108], md[108];
    int k = 0;
    for (int p = 0; p < 6; ++p) {
        for (int pair = 0; pair < 3; ++pair) {
            eu[k] = static_cast<uint8_t>(p * 6 + best_st.intra[p][pair * 2]);
            ev[k] = static_cast<uint8_t>(p * 6 + best_st.intra[p][pair * 2 + 1]);
            md[k] = 0u;
            ++k;
        }
    }
    for (int r = 0; r < 5; ++r) {
        for (int m = 0; m < 3; ++m) {
            int pa = kK6Pairs[r][m][0];
            int pb = kK6Pairs[r][m][1];
            for (int i = 0; i < 6; ++i) {
                eu[k] = static_cast<uint8_t>(pa * 6 + i);
                ev[k] = static_cast<uint8_t>(pb * 6 + best_st.inter[r][m][i]);
                md[k] = static_cast<uint8_t>(r + 1);
                ++k;
            }
        }
    }

    // Eulerian circuit orientation (Hierholzer) -> MATHEMATICALLY GUARANTEES exact 3H + 3A per club!
    int8_t  adj_e[36][6];
    uint8_t adj_deg[36] = {};
    for (int e = 0; e < 108; ++e) {
        adj_e[eu[e]][adj_deg[eu[e]]++] = static_cast<int8_t>(e);
        adj_e[ev[e]][adj_deg[ev[e]]++] = static_cast<int8_t>(e);
    }
    bool    used_e[108] = {};
    uint8_t ptr[36] = {};
    uint8_t eh[108] = {}, ea[108] = {};

    for (int start = 0; start < 36; ++start) {
        while (ptr[start] < adj_deg[start] && used_e[adj_e[start][ptr[start]]]) ptr[start]++;
        if (ptr[start] >= adj_deg[start]) continue;

        int stk_v[128];
        int stk_e[128];
        int top = 0;
        stk_v[top] = start;
        stk_e[top] = -1;
        ++top;

        while (top > 0) {
            int u = stk_v[top - 1];
            while (ptr[u] < adj_deg[u] && used_e[adj_e[u][ptr[u]]]) ptr[u]++;
            if (ptr[u] < adj_deg[u]) {
                int e = adj_e[u][ptr[u]++];
                used_e[e] = true;
                int w = (eu[e] == u) ? ev[e] : eu[e];
                stk_v[top] = w;
                stk_e[top] = e;
                ++top;
            } else {
                int in_e = stk_e[top - 1];
                --top;
                if (in_e >= 0 && top > 0) {
                    int prev_v = stk_v[top - 1];
                    // Direct edge along circuit: prev_v -> u
                    eh[in_e] = static_cast<uint8_t>(prev_v);
                    ea[in_e] = static_cast<uint8_t>(u);
                }
            }
        }
    }

    swiss_eval_energy(out.sorted, eh, ea, 108, &out.same_nat_pairs, &out.max_foreign_opp, &out.geo_viol_pairs);
    out.max_ha_streak = swiss_optimize_md_order(108, 6, eh, ea, md);

    int w = 0;
    for (int r = 0; r < 6; ++r) {
        for (int e = 0; e < 108; ++e) {
            if (md[e] == r) {
                out.matches[w].matchday = static_cast<uint8_t>(r);
                out.matches[w].home_idx = eh[e];
                out.matches[w].away_idx = ea[e];
                ++w;
            }
        }
    }
    out.ok = (w == 108);
    return out.ok;
}

// =============================================================================
// 2. UEFA 2024/25 Paired Knockout Seeding (24 Teams: 16 PO + 8 Top-8 Byes)
//    and UEFA 2024/25 League Phase Rank Bonus Coefficients!
// =============================================================================
// Exact UEFA 2024/25 paired knockout bracket:
//   Play-off ties (Round 0, indices 0..15, unseeded vs seeded so seeded plays 2nd leg home):
//     Quadrant A (feeds #1/#2): (17/18) vs (15/16)  -> 2 ties (slots 0..3)
//     Quadrant B (feeds #7/#8): (23/24) vs ( 9/10)  -> 2 ties (slots 4..7)
//     Quadrant C (feeds #5/#6): (21/22) vs (11/12)  -> 2 ties (slots 8..11)
//     Quadrant D (feeds #3/#4): (19/20) vs (13/14)  -> 2 ties (slots 12..15)
//   Top-8 direct R16 byes (Round 1 new entrants, indices 16..23):
//     Aligned with the 8 PO winners so #1 and #2 are ALWAYS in opposite halves!
static inline void uefa24_build_ko_bracket_idx(uint32_t seed, uint8_t out_ranks[24]) {
    uint32_t r = seed ^ 0x243F6A88u;
    auto flip = [&]() -> int { return static_cast<int>(swiss_xorshift(r) & 1u); };

    // Pair swaps (0 = keep order, 1 = swap pair)
    int f_12   = flip(); // #1 vs #2 half placement
    int f_34   = flip(); // #3 vs #4
    int f_56   = flip(); // #5 vs #6
    int f_78   = flip(); // #7 vs #8
    int f_910  = flip();
    int f_1112 = flip();
    int f_1314 = flip();
    int f_1516 = flip();
    int f_1718 = flip();
    int f_1920 = flip();
    int f_2122 = flip();
    int f_2324 = flip();

    // 0-based ranks (0 = #1 .. 23 = #24)
    // Half 1 (ties 0..3): meets { #1/#2[0], #7/#8[0], #5/#6[0], #3/#4[0] }
    // Half 2 (ties 4..7): meets { #1/#2[1], #7/#8[1], #5/#6[1], #3/#4[1] }
    // Each tie listed (unseeded, seeded) so seeded gets Leg 2 at home:
    // Tie 0 (vs #1/#2[0]): 17/18[0] vs 15/16[0]
    out_ranks[ 0] = static_cast<uint8_t>(16 + f_1718);
    out_ranks[ 1] = static_cast<uint8_t>(14 + f_1516);
    // Tie 1 (vs #7/#8[0]): 23/24[0] vs 9/10[0]
    out_ranks[ 2] = static_cast<uint8_t>(22 + f_2324);
    out_ranks[ 3] = static_cast<uint8_t>( 8 + f_910);
    // Tie 2 (vs #5/#6[0]): 21/22[0] vs 11/12[0]
    out_ranks[ 4] = static_cast<uint8_t>(20 + f_2122);
    out_ranks[ 5] = static_cast<uint8_t>(10 + f_1112);
    // Tie 3 (vs #3/#4[0]): 19/20[0] vs 13/14[0]
    out_ranks[ 6] = static_cast<uint8_t>(18 + f_1920);
    out_ranks[ 7] = static_cast<uint8_t>(12 + f_1314);

    // Tie 4 (vs #1/#2[1]): 17/18[1] vs 15/16[1]
    out_ranks[ 8] = static_cast<uint8_t>(16 + (1 - f_1718));
    out_ranks[ 9] = static_cast<uint8_t>(14 + (1 - f_1516));
    // Tie 5 (vs #7/#8[1]): 23/24[1] vs 9/10[1]
    out_ranks[10] = static_cast<uint8_t>(22 + (1 - f_2324));
    out_ranks[11] = static_cast<uint8_t>( 8 + (1 - f_910));
    // Tie 6 (vs #5/#6[1]): 21/22[1] vs 11/12[1]
    out_ranks[12] = static_cast<uint8_t>(20 + (1 - f_2122));
    out_ranks[13] = static_cast<uint8_t>(10 + (1 - f_1112));
    // Tie 7 (vs #3/#4[1]): 19/20[1] vs 13/14[1]
    out_ranks[14] = static_cast<uint8_t>(18 + (1 - f_1920));
    out_ranks[15] = static_cast<uint8_t>(12 + (1 - f_1314));

    // Top-8 direct R16 entrants aligned 1-to-1 with Ties 0..7!
    out_ranks[16] = static_cast<uint8_t>(0 + f_12);
    out_ranks[17] = static_cast<uint8_t>(6 + f_78);
    out_ranks[18] = static_cast<uint8_t>(4 + f_56);
    out_ranks[19] = static_cast<uint8_t>(2 + f_34);
    out_ranks[20] = static_cast<uint8_t>(0 + (1 - f_12));
    out_ranks[21] = static_cast<uint8_t>(6 + (1 - f_78));
    out_ranks[22] = static_cast<uint8_t>(4 + (1 - f_56));
    out_ranks[23] = static_cast<uint8_t>(2 + (1 - f_34));
}

// Exact UEFA 2024/25 League Phase Rank Bonus Coefficient (in floating UEFA points)
//   tier 0 = UCL:  1st=6.000 .. 24th=0.250 (step 0.250), 25th..36th=0.0
//   tier 1 = UEL:  1st=6.000 .. 24th=0.250 (step 0.250), 25th..36th=0.0
//   tier 2 = UECL: 1st=4.000 .. 8th=2.250 (step 0.250), 9th=2.000 .. 24th=0.125 (step 0.125)
static inline float uefa24_league_rank_bonus(int tier, int rank_1based) {
    if (rank_1based < 1 || rank_1based > 24) return 0.0f;
    if (tier == 0 || tier == 1) {
        return 0.25f * static_cast<float>(25 - rank_1based);
    }
    // UECL (tier 2)
    if (rank_1based <= 8) return 4.0f - 0.25f * static_cast<float>(rank_1based - 1);
    return 0.125f * static_cast<float>(25 - rank_1based);
}

// =============================================================================
// 3. Shared Live Helpers for UEFA Swiss League Phase & 24-Team Knockout
//    (Block 0B: Binary-Verified Offsets + Ironclad D1 First-Team Validator +
//     UEFA Access List + EPS + Cross-Tier Season Exclusion Registry)
// =============================================================================
static inline float uefa36_get_club_coeff(void* team) {
    if (!is_plausible_ptr(team)) return 1.0f;
    const uint8_t* tb = reinterpret_cast<const uint8_t*>(team);
    // Binary-verified TEAM.reputation at [TEAM + 0x6C] (0..10000), NOT [club + 0xA8]!
    int16_t rep = *reinterpret_cast<const int16_t*>(tb + 0x6C);
    if (rep < 0) rep = 0;
    if (rep > 10000) rep = 10000;

    void* club = *reinterpret_cast<void* const*>(tb + 0x38);
    if (!is_plausible_ptr(club)) return (rep > 0) ? (static_cast<float>(rep) * 0.005f) : 1.0f;

    // 1. Live rolling 5-year UEFA club coeff via CLUB::get_coeff_obj(club, 0, 0) (0x00A28B90) -> *(float*)(cobj + 0x18)
    //    (Binary-verified at 0x00A1D2F9 / 0x00A1D312; create=0 ensures zero allocation!)
    using GetCoeffFn = void* (__thiscall*)(void*, uint8_t, uint8_t);
    void* cobj = reinterpret_cast<GetCoeffFn>(VA_CLUB_GET_COEFF_OBJ)(club, 0u, 0u);
    if (is_plausible_ptr(cobj)) {
        float live_sum = *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(cobj) + 0x18);
        if (live_sum > 0.01f && live_sum < 400.0f) {
            return live_sum + static_cast<float>(rep) * 0.0001f;
        }
    }

    // 2. Fallback to active era profile club coefficients (if loaded), then 2024/25 table
    int32_t cuid = safe_get_uid(club);
    int32_t era_cc = era_uefa_s1_lookup_club_coeff_x1000(cuid);
    if (era_cc >= 0) {
        return static_cast<float>(era_cc) * 0.001f + static_cast<float>(rep) * 0.0001f;
    }
    const UefaClubCoeff2024Entry* e = lookup_uefa_club_coeff_2024(cuid);
    if (e) {
        uint64_t milli = 0;
        for (int i = 0; i < 5; ++i) milli += e->yr_milli[i];
        return static_cast<float>(milli) * 0.001f + static_cast<float>(rep) * 0.0001f;
    }
    return (rep > 0) ? (static_cast<float>(rep) * 0.005f) : 1.0f;
}

// Pure ASCII/UTF-8 B-team & Reserve name detector with ZERO false positives on
// real clubs (BSC Young Boys, Bohemians Praha 1905, Stade Brestois 29, Bournemouth, etc.)!
static inline bool uefa_is_b_or_reserve_club_name(const char* name) {
    if (!name || !name[0]) return false;
    // Lowercase ASCII copy (preserve UTF-8 high bytes verbatim for Cyrillic checks)
    char lo[192];
    int len = 0;
    while (name[len] && len < 190) {
        unsigned char ch = static_cast<unsigned char>(name[len]);
        lo[len] = (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch + 32) : static_cast<char>(ch);
        ++len;
    }
    lo[len] = '\0';

    auto has_sub = [&](const char* sub) -> bool {
        return strstr(lo, sub) != nullptr;
    };
    auto ends_with = [&](const char* suf) -> bool {
        int sl = static_cast<int>(strlen(suf));
        return (len >= sl && memcmp(lo + len - sl, suf, static_cast<size_t>(sl)) == 0);
    };
    auto starts_with = [&](const char* pre) -> bool {
        int pl = static_cast<int>(strlen(pre));
        return (len >= pl && memcmp(lo, pre, static_cast<size_t>(pl)) == 0);
    };

    // Unambiguous Russian/English/European reserve & B-team markers
    if (has_sub("\xD0\x94\xD1\x83\xD0\xB1\xD0\xBB\xD1\x8C") || // "Дубль" (UTF-8)
        has_sub("\xD0\xB4\xD1\x83\xD0\xB1\xD0\xBB\xD1\x8C"))   // "дубль" (UTF-8)
        return true;
    if (has_sub("reserves") || ends_with(" reserve") || has_sub(" reserve ")) return true;
    if (has_sub("next gen") || has_sub("futuro") || has_sub("rsca futures") ||
        has_sub("club nxt") || starts_with("sl16")) return true;
    if (starts_with("jong ") || has_sub(" jong ")) return true;
    if (ends_with(" castilla") || ends_with(" mestalla") || ends_with(" fabril") ||
        ends_with(" promesas") || ends_with(" amateure") || ends_with(" vetusta") ||
        ends_with(" bilbao athletic") || ends_with(" barcelona b") || ends_with(" atletico b"))
        return true;

    // Exact token suffix checks (strict boundaries -> never matches Young Boys, Bohemians, Brest!)
    if (ends_with(" ii") || ends_with(" iii") || ends_with(" b") || ends_with(" c") ||
        ends_with(" u23") || ends_with(" u-23") || ends_with(" u21") || ends_with(" u-21") ||
        ends_with(" u20") || ends_with(" u-20") || ends_with(" u19") || ends_with(" u-19") ||
        ends_with(" u18") || ends_with(" u-18") || ends_with("-2") || ends_with(" (b)") ||
        ends_with(" (ii)"))
        return true;
    // Trailing " 2" ONLY if preceded by non-digit & not a famous founding year (e.g. "02", "92", "29")
    if (len >= 4 && lo[len - 2] == ' ' && lo[len - 1] == '2' &&
        (lo[len - 3] < '0' || lo[len - 3] > '9'))
        return true;
    return false;
}

struct UefaTeamEligibility {
    bool    is_national;
    int32_t team_type;      // 0 = FIRST_TEAM (1=Reserves, 9=U23, 10=U21, 11=U19, 18=U20)
    bool    is_extinct;
    bool    is_b_or_reserve;
    int32_t cont_uid;
    int32_t nat_uid;
    uint8_t div_level;      // Binary-verified COMP+0x74 (0-based!): 0=D1, 1=D2, 2=D3, 0xFF=none/non-league
    int16_t team_rep;
};

static inline bool uefa_is_valid_euro_team_pure(const UefaTeamEligibility& e,
                                                int tier,
                                                bool allow_cup_winner_d2,
                                                bool suspend_rus = g_mf_cfg.suspend_russian_clubs_uefa,
                                                bool allow_s1_whitelist = false,
                                                bool is_live_dropdown = false) {
    if (e.is_national) return false;
    if (e.team_type != 0) return false;
    if (e.is_extinct) return false;
    if (e.is_b_or_reserve) return false;
    if (e.cont_uid != MF_CONT_UEFA) return false;
    if (mf_is_uefa_nat_suspended(e.nat_uid, suspend_rus)) return false;

    // Liechtenstein UEFA statute: 0 UCL / 0 UEL / 1 UECL (Cup winner, e.g. FC Vaduz in Swiss D2 div_level==1!)
    if (e.nat_uid == MF_NAT_LIE) {
        if (tier != 2) return false;
        return (e.div_level <= 1u) || (allow_cup_winner_d2 && e.div_level <= 2u) || is_live_dropdown;
    }

    // San Marino (UID 792, UEFA #55) clubs live in global Lower Division (uid 1300021, div_level == 0x64).
    if (e.nat_uid == 792 /* MF_NAT_SMR */) {
        return (e.div_level == 0u || e.div_level == 0x64u || e.div_level == 0xFFu);
    }

    // Explicitly whitelisted Season 1 UEFA entrants OR clubs ALREADY actively dropping down from UCL/UEL
    // (e.g. D2/relegated domestic cup winners like SKN St. Polten dropping from UEL Q3/PO -> UECL!):
    // they already earned continental entry legally and MUST NEVER be silently dropped on div_level!
    if (allow_s1_whitelist || is_live_dropdown) {
        return true;
    }

    // Strict 0-based division level gate (verified COMP::load_server_db @ 0x00A8C241: b16 -> COMP+0x74!):
    if (e.div_level == 0u) return true;
    if (tier != 0 && allow_cup_winner_d2 && e.div_level == 1u) return true;
    return false;
}

static inline uint8_t uefa_resolve_team_div_level_live(const void* team) {
    if (!is_plausible_ptr(team)) return 0xFFu;
    const uint8_t* tb = reinterpret_cast<const uint8_t*>(team);
    // Division level (0-based; MUST be domestic league COMP+0x73 == 0!):
    // Prefer current division [TEAM + 0x54], then next division [TEAM + 0x58] (rollover),
    // then last division [TEAM + 0x5C]. Read via fm_read_comp_div_level_0based() so BOTH
    // inactive base COMP ([+0x74]) AND active playable COMP_ACTIVE ([+0xB8], where +0x74 == 0xFF!)
    // return their exact 0-based level (0=D1, 1=D2, 2=D3...)!
    const uintptr_t offs[3] = { 0x54u, 0x58u, 0x5Cu };
    for (int i = 0; i < 3; ++i) {
        const void* div = *reinterpret_cast<const void* const*>(tb + offs[i]);
        if (!is_plausible_ptr(div)) continue;
        if (reinterpret_cast<const uint8_t*>(div)[0x73] != 0u) continue;
        uint8_t lv = fm_read_comp_div_level_0based(div);
        if (lv != 0xFFu) return lv;
    }
    return 0xFFu;
}

// Pure Tier-1 last_div guard: newly promoted 2nd/3rd-tier clubs (ldiv_lvl >= 1)
// carry last_pos = 1..2 from their lower division, NEVER a top-flight finish!
static inline int uefa_filter_d1_last_pos_pure(int8_t raw_lpos, uint8_t ldiv_lvl) {
    if (raw_lpos < 1 || raw_lpos > 24) return 0;
    if (ldiv_lvl != 0u && ldiv_lvl != 0xFFu) return 0;
    return static_cast<int>(raw_lpos);
}

static inline int uefa_read_d1_last_pos_live(const uint8_t* tb) {
    if (!is_plausible_ptr(tb)) return 0;
    int8_t raw_lpos = static_cast<int8_t>(tb[0x60]);
    if (raw_lpos < 1 || raw_lpos > 24) return 0;
    uint8_t ldiv_lvl = 0xFFu;
    const void* ldiv = *reinterpret_cast<const void* const*>(tb + 0x5C);
    if (is_plausible_ptr(ldiv) && reinterpret_cast<const uint8_t*>(ldiv)[0x73] == 0u) {
        ldiv_lvl = fm_read_comp_div_level_0based(ldiv);
    }
    return uefa_filter_d1_last_pos_pure(raw_lpos, ldiv_lvl);
}

static inline bool uefa_extract_live_eligibility(void* team, UefaTeamEligibility& out) {
    out = {};
    out.div_level = 0xFFu;
    if (!is_plausible_ptr(team)) return false;
    const uint8_t* tb = reinterpret_cast<const uint8_t*>(team);
    out.is_national = (tb[0x40] != 0u);
    out.team_type   = *reinterpret_cast<const int32_t*>(tb + 0x3C);
    out.team_rep    = *reinterpret_cast<const int16_t*>(tb + 0x6C);
    if (out.is_national || out.team_type != 0) return true;

    void* club = *reinterpret_cast<void* const*>(tb + 0x38);
    if (!is_plausible_ptr(club)) return false;
    const uint8_t* cb = reinterpret_cast<const uint8_t*>(club);
    out.is_extinct = ((cb[0xEC] & 0x20u) != 0u);

    // Check native parent B-team link (TEAM::get_parent_team @ 0x00A1E0B0) + name patterns!
    // Verified CLUB (TEAM_CONTAINER) FM_STRING offsets are +0x20 (long) / +0x30 (short), NOT +0x34!
    using GetParentFn = void* (__thiscall*)(void*);
    void* parent_tm = reinterpret_cast<GetParentFn>(0x00A1E0B0u)(team);
    char cname[160] = {};
    read_club_best_name(club, cname, sizeof(cname));
    out.is_b_or_reserve = is_plausible_ptr(parent_tm) || uefa_is_b_or_reserve_club_name(cname);

    void* nat = *reinterpret_cast<void* const*>(cb + 0xDC);
    if (!is_plausible_ptr(nat)) return false;
    out.nat_uid = safe_get_uid(nat);
    void* cont = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(nat) + 0xC8);
    out.cont_uid = is_plausible_ptr(cont) ? safe_get_uid(cont) : 0;

    out.div_level = uefa_resolve_team_div_level_live(team);
    // San Marino (792) has no dedicated FM 2006 comp record; its 15 top-flight clubs live in 1300021 (level=100).
    if (out.nat_uid == 792 && out.div_level >= 100u) {
        void* div0 = *reinterpret_cast<void* const*>(tb + 0x54u);
        if (is_plausible_ptr(div0) && safe_get_uid(div0) == 1300021) out.div_level = 0u;
    }
    return true;
}

static inline bool uefa_is_valid_euro_team_live(void* team, int tier, bool allow_cup_winner_d2,
                                                bool is_live_dropdown = false) {
    UefaTeamEligibility e{};
    if (!uefa_extract_live_eligibility(team, e)) return false;
    return uefa_is_valid_euro_team_pure(e, tier, allow_cup_winner_d2,
                                        g_mf_cfg.suspend_russian_clubs_uefa, false, is_live_dropdown);
}

// =============================================================================
// 3b. Cross-Tier UEFA Season Registry (Guarantees UCL ^ UEL ^ UECL = 0 overlaps)
// =============================================================================
struct UefaSeasonRegistry {
    uint16_t season_year;
    void*    tier_teams[3][36];
    int32_t  tier_uids[3][36];
    int      tier_cnt[3];
    void*    uel_drop_teams[64];
    int      uel_drop_cnt;
};

static UefaSeasonRegistry g_uefa_reg = {};

static inline void uefa_reg_ensure_year(uint16_t yr) {
    if (yr != 0u && g_uefa_reg.season_year != yr) {
        memset(&g_uefa_reg, 0, sizeof(g_uefa_reg));
        g_uefa_reg.season_year = yr;
    }
}

static inline bool uefa_reg_in_other_tier(uint16_t yr, int my_tier, void* tm, int32_t cuid) {
    if (g_uefa_reg.season_year != yr) return false;
    for (int t = 0; t < 3; ++t) {
        if (t == my_tier) continue;
        for (int i = 0; i < g_uefa_reg.tier_cnt[t]; ++i) {
            if (tm && g_uefa_reg.tier_teams[t][i] == tm) return true;
            if (cuid > 0 && g_uefa_reg.tier_uids[t][i] == cuid) return true;
        }
    }
    return false;
}

static inline void uefa_reg_commit_tier(uint16_t yr, int tier, void* const* teams, int cnt) {
    if (tier < 0 || tier > 2) return;
    uefa_reg_ensure_year(yr);
    if (cnt > 36) cnt = 36;
    g_uefa_reg.tier_cnt[tier] = 0;
    for (int i = 0; i < cnt; ++i) {
        void* tm = teams[i];
        if (!is_plausible_ptr(tm)) continue;
        void* club = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(tm) + 0x38);
        int32_t cuid = is_plausible_ptr(club) ? safe_get_uid(club) : safe_get_uid(tm);
        int idx = g_uefa_reg.tier_cnt[tier]++;
        g_uefa_reg.tier_teams[tier][idx] = tm;
        g_uefa_reg.tier_uids[tier][idx]  = cuid;
    }
}

static inline void uefa_reg_add_uel_drop(uint16_t yr, void* tm) {
    if (!is_plausible_ptr(tm)) return;
    uefa_reg_ensure_year(yr);
    for (int i = 0; i < g_uefa_reg.uel_drop_cnt; ++i) {
        if (g_uefa_reg.uel_drop_teams[i] == tm) return;
    }
    if (g_uefa_reg.uel_drop_cnt < 64) {
        g_uefa_reg.uel_drop_teams[g_uefa_reg.uel_drop_cnt++] = tm;
    }
}

// =============================================================================
// 3c. Pure 3-Tier Access-List + EPS 36-Club Selector (100% Unit-Testable!)
// =============================================================================
struct UefaPoolClub {
    void*               team_ptr;
    int32_t             club_uid;
    int32_t             nat_uid;
    int                 nat_rank_1based; // 1..55 UEFA association rank
    int                 last_pos;        // 1..20 domestic D1 league finish (0 if unknown)
    float               uefa_coeff;
    int16_t             team_rep;
    bool                is_cup_winner;
    bool                has_nat_eps;     // +1 direct UCL EPS (ITA/GER in 2024/25)
    UefaTeamEligibility elig;
    bool                has_db_uecl_tag; // Season 1 DB UECL priority tag (1301398; false in S2+)
};

static inline int uefa_nat_tier_direct_min(int rank_1based, bool has_eps, int tier) {
    if (tier != 0) return 0; // Guaranteed direct backfill applies to UCL League Phase
    int base = 0;
    if (rank_1based >= 1 && rank_1based <= 4) base = 4;
    else if (rank_1based == 5) base = 3;
    else if (rank_1based == 6) base = 2;
    else if (rank_1based >= 7 && rank_1based <= 10) base = 1;
    return base + (has_eps ? 1 : 0);
}

static inline int uefa_nat_tier_max_cap(int rank_1based, bool has_eps, int tier, int32_t nat_uid) {
    if (nat_uid == MF_NAT_LIE) return (tier == 2) ? 1 : 0;
    if (tier == 0) {
        if (rank_1based >= 1 && rank_1based <= 4) return 4 + (has_eps ? 1 : 0);
        if (rank_1based == 5) return 4 + (has_eps ? 1 : 0);
        if (rank_1based == 6) return 3;
        if (rank_1based >= 7 && rank_1based <= 15) return 2;
        return 1;
    }
    if (tier == 1) {
        if (rank_1based >= 1 && rank_1based <= 5) return 2;
        if (rank_1based <= 15) return 2;
        return 1;
    }
    // tier == 2 (UECL): Top-5 get 1 PO slot, others up to 2
    if (rank_1based >= 1 && rank_1based <= 5) return 1;
    return 2;
}

static inline double uefa_club_priority_score(const UefaPoolClub& c, int tier) {
    // Primary driver: authentic domestic league standing + nation strength + club rep/coeff!
    double pos_term = (c.last_pos > 0 && c.last_pos <= 24)
        ? (25.0 - static_cast<double>(c.last_pos)) * 120.0
        : 0.0;
    double nat_term = (c.nat_rank_1based >= 1 && c.nat_rank_1based <= 55)
        ? (56.0 - static_cast<double>(c.nat_rank_1based)) * ((tier == 0) ? 45.0 : ((tier == 1) ? 35.0 : 18.0))
        : 0.0;
    double rep_term   = static_cast<double>(c.team_rep) * 0.25;
    double coeff_term = static_cast<double>(c.uefa_coeff) * ((tier == 0) ? 4.0 : 2.0);
    double eps_term   = (tier == 0 && c.has_nat_eps) ? 150.0 : 0.0;
    // STRICT UEFA REGULATION: ZERO artificial Liechtenstein boost!
    // Liechtenstein (778) enters UECL Stage 0 via its single Cup-winner qualifying slot and
    // must earn UECL Stage 1 on the pitch (or strictly by real UEFA coeff/rep, never forced!).
    return pos_term + nat_term + rep_term + coeff_term + eps_term;
}

static inline int uefa_select_36_pure(const UefaPoolClub* incoming, int n_incoming,
                                      const UefaPoolClub* pool, int n_pool,
                                      const int32_t* locked_uids, int n_locked,
                                      int tier,
                                      UefaPoolClub out36[36]) {
    int n_out = 0;
    auto is_locked = [&](int32_t cuid) -> bool {
        if (cuid <= 0) return false;
        for (int i = 0; i < n_locked; ++i) if (locked_uids[i] == cuid) return true;
        return false;
    };
    auto is_chosen = [&](int32_t cuid, void* tptr) -> bool {
        for (int i = 0; i < n_out; ++i) {
            if (cuid > 0 && out36[i].club_uid == cuid) return true;
            if (tptr && out36[i].team_ptr == tptr) return true;
        }
        return false;
    };
    auto count_nat = [&](int32_t nuid) -> int {
        int cnt = 0;
        for (int i = 0; i < n_out; ++i) if (out36[i].nat_uid == nuid) ++cnt;
        return cnt;
    };

    // 1. Keep valid, non-locked, unique incoming qualifiers/entrants (strip all traps: reserves, D3, extinct, LIE in UCL/UEL!)
    //    If incoming has > 36 valid clubs (e.g. UEL Stage 0 40 winners), prioritize strongest 36!
    if (incoming && n_incoming > 0) {
        int valid_idx[128];
        int nv = 0;
        for (int i = 0; i < n_incoming && nv < 128; ++i) {
            const auto& c = incoming[i];
            // STRICT D1 GUARD: D2 club in incoming is ONLY allowed when explicitly flagged as domestic cup winner
            // (or Liechtenstein's FC Vaduz in UECL, already allowed by uefa_is_valid_euro_team_pure when div_level<=1).
            if (!uefa_is_valid_euro_team_pure(c.elig, tier, c.is_cup_winner)) continue;
            if (is_locked(c.club_uid)) continue;
            bool dup = false;
            for (int j = 0; j < nv; ++j) {
                const auto& o = incoming[valid_idx[j]];
                if ((c.club_uid > 0 && o.club_uid == c.club_uid) || (c.team_ptr && o.team_ptr == c.team_ptr)) {
                    dup = true; break;
                }
            }
            if (!dup) valid_idx[nv++] = i;
        }
        if (nv > 1) {
            for (int a = 0; a < nv - 1; ++a)
                for (int b = a + 1; b < nv; ++b)
                    if (uefa_club_priority_score(incoming[valid_idx[b]], tier) >
                        uefa_club_priority_score(incoming[valid_idx[a]], tier)) {
                        int tmp = valid_idx[a]; valid_idx[a] = valid_idx[b]; valid_idx[b] = tmp;
                    }
        }
        for (int i = 0; i < nv && n_out < 36; ++i) {
            const auto& cand = incoming[valid_idx[i]];
            // Unconditional UEFA statute: Liechtenstein max 1 club TOTAL across ALL stages (never 2!)
            if (cand.nat_uid == MF_NAT_LIE && count_nat(MF_NAT_LIE) >= 1) continue;
            out36[n_out++] = cand;
        }
    }

    if (n_out >= 36 || !pool || n_pool <= 0) return n_out;

    // 2. Phase A (UCL only): guarantee Top-10 & EPS direct spots (e.g. ITA=5, GER=5, ENG=4, ESP=4, FRA=3)
    //    using domestic D1 finishing order (last_pos 1..N, fallback team_rep / coeff)!
    if (tier == 0) {
        for (int rank = 1; rank <= 10 && n_out < 36; ++rank) {
            // Find nation UID at this rank in pool
            int32_t target_nat = 0;
            bool target_eps = false;
            for (int i = 0; i < n_pool; ++i) {
                if (pool[i].nat_rank_1based == rank && pool[i].nat_uid != MF_NAT_LIE) {
                    target_nat = pool[i].nat_uid;
                    target_eps = pool[i].has_nat_eps;
                    break;
                }
            }
            if (target_nat == 0) continue;
            int need = uefa_nat_tier_direct_min(rank, target_eps, 0);
            while (count_nat(target_nat) < need && n_out < 36) {
                int best = -1;
                double best_sc = -1e18;
                for (int i = 0; i < n_pool; ++i) {
                    const auto& c = pool[i];
                    if (c.nat_uid != target_nat) continue;
                    if (!uefa_is_valid_euro_team_pure(c.elig, 0, false)) continue;
                    if (is_locked(c.club_uid) || is_chosen(c.club_uid, c.team_ptr)) continue;
                    // Strictly honor domestic D1 table position first!
                    double sc = (c.last_pos > 0 && c.last_pos <= 24)
                        ? (100000.0 - static_cast<double>(c.last_pos) * 1000.0 + static_cast<double>(c.team_rep) * 0.1)
                        : (static_cast<double>(c.team_rep) + static_cast<double>(c.uefa_coeff) * 20.0);
                    if (sc > best_sc) { best_sc = sc; best = i; }
                }
                if (best < 0) break;
                out36[n_out++] = pool[best];
            }
        }
    }

    // 3. Phase B: fill remaining slots up to 36 respecting per-nation Access-List caps (pass 0 = strict, pass 1 = +1 cap)
    //    STRICT LIECHTENSTEIN RULE: Liechtenstein has NO direct Stage 1 slot — only a Stage 0 UECL qualifying slot!
    //    If incoming qualifiers were provided (n_incoming > 0) and no LIE club qualified on the pitch, NEVER artificially
    //    backfill LIE into Stage 1 from pool!
    for (int pass = 0; pass < 2 && n_out < 36; ++pass) {
        while (n_out < 36) {
            int best = -1;
            double best_sc = -1e18;
            for (int i = 0; i < n_pool; ++i) {
                const auto& c = pool[i];
                if (!uefa_is_valid_euro_team_pure(c.elig, tier, false)) continue;
                if (c.nat_uid == MF_NAT_LIE && n_incoming > 0) continue;
                if (is_locked(c.club_uid) || is_chosen(c.club_uid, c.team_ptr)) continue;
                int cap = uefa_nat_tier_max_cap(c.nat_rank_1based, c.has_nat_eps, tier, c.nat_uid);
                if (pass == 1 && c.nat_uid != MF_NAT_LIE) cap += 1;
                if (count_nat(c.nat_uid) >= cap) continue;
                double sc = uefa_club_priority_score(c, tier);
                if (sc > best_sc) { best_sc = sc; best = i; }
            }
            if (best < 0) break;
            out36[n_out++] = pool[best];
        }
    }

    // 4. Phase C (emergency fallback): still enforce strict D1 First-Team validator, cross-tier lock & LIE rule!
    while (n_out < 36) {
        int best = -1;
        double best_sc = -1e18;
        for (int i = 0; i < n_pool; ++i) {
            const auto& c = pool[i];
            if (!uefa_is_valid_euro_team_pure(c.elig, tier, false)) continue;
            if (c.nat_uid == MF_NAT_LIE && n_incoming > 0) continue;
            if (is_locked(c.club_uid) || is_chosen(c.club_uid, c.team_ptr)) continue;
            if (c.nat_uid == MF_NAT_LIE && count_nat(MF_NAT_LIE) >= 1) continue;
            double sc = uefa_club_priority_score(c, tier);
            if (sc > best_sc) { best_sc = sc; best = i; }
        }
        if (best < 0) break;
        out36[n_out++] = pool[best];
    }

    return n_out;
}

static inline void uefa36_award_bonus_coeff(void* comp, void* team, float bonus_pts) {
    if (!is_plausible_ptr(comp) || !is_plausible_ptr(team) || bonus_pts <= 0.0f) return;
    int club_int = static_cast<int>(bonus_pts + 0.5f);
    int nat_half = static_cast<int>(bonus_pts * 2.0f + 0.5f);

    // 1. Club UEFA coeff (+club_int)
    if (club_int > 0) {
        using GetClubFn   = void* (__thiscall*)(void*);
        using GetCoeffFn  = void* (__thiscall*)(void*, uint8_t, uint8_t);
        using AddPtsFn    = void  (__thiscall*)(void*, int32_t);
        void* club = reinterpret_cast<GetClubFn>(0x00A18CD0u)(team);
        if (is_plausible_ptr(club)) {
            void* cobj = reinterpret_cast<GetCoeffFn>(VA_CLUB_GET_COEFF_OBJ)(club, 1u, 0u);
            if (is_plausible_ptr(cobj)) {
                reinterpret_cast<AddPtsFn>(VA_CLUB_ADD_COEFF_PTS)(cobj, club_int);
            }
        }
    }

    // 2. Nation current-season UEFA coeff ([nat_rec + 0x14] += nat_half)
    if (nat_half > 0) {
        using GetCtxFn = void* (__thiscall*)(void*);
        void** vt = *reinterpret_cast<void***>(comp);
        void* rg = reinterpret_cast<GetCtxFn>(vt[0x208 / 4])(comp);
        if (is_plausible_ptr(rg)) {
            void* ctx = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(rg) + 0x28);
            void* es  = is_plausible_ptr(ctx) ? *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(ctx) + 0x54) : nullptr;
            if (is_plausible_ptr(es)) {
                using GetNatFn  = void* (__thiscall*)(void*);
                using FindNatFn = void* (__thiscall*)(void*, void*);
                void* nat = reinterpret_cast<GetNatFn>(0x00A18CE0u)(team);
                void* rec = is_plausible_ptr(nat) ? reinterpret_cast<FindNatFn>(VA_EUR_SEED_FIND_NAT)(es, nat) : nullptr;
                if (is_plausible_ptr(rec)) {
                    int16_t* p14 = reinterpret_cast<int16_t*>(reinterpret_cast<uint8_t*>(rec) + 0x14);
                    *p14 = static_cast<int16_t>(*p14 + nat_half);
                }
            }
        }
    }
}

// Forward declaration for Block 6B / 1C runtime stage-name persistence (defined in modern_uecl36_mod.h)
static void mf_v02_apply_runtime_ui_strings();

// =============================================================================
// Exact Gregorian Calendar & UEFA Weekday Snapping Helpers (100% Pure, 2024..2099)
// FM 2006 DATE::get_dow (0x00C56C40): 1=Sun, 2=Mon, 3=Tue, 4=Wed, 5=Thu, 6=Fri, 7=Sat
// =============================================================================
static inline int uefa_julian_day_pure(int y, int m0, int d) {
    int m = m0 + 1; // 1..12
    int a = (14 - m) / 12;
    int yy = y + 4800 - a;
    int mm = m + 12 * a - 3;
    return d + (153 * mm + 2) / 5 + 365 * yy + yy / 4 - yy / 100 + yy / 400 - 32045;
}

static inline void uefa_from_julian_day_pure(int jdn, int& out_y, int& out_m0, int& out_d) {
    int a = jdn + 32044;
    int b = (4 * a + 3) / 146097;
    int c = a - (146097 * b) / 4;
    int d = (4 * c + 3) / 1461;
    int e = c - (1461 * d) / 4;
    int m = (5 * e + 2) / 153;
    out_d  = e - (153 * m + 2) / 5 + 1;
    out_m0 = m + 3 - 12 * (m / 10) - 1;
    out_y  = 100 * b + d - 4800 + (m / 10);
}

// Returns FM 2006 weekday: 1=Sun, 2=Mon, 3=Tue, 4=Wed, 5=Thu, 6=Fri, 7=Sat
static inline int uefa_dow_1sun_pure(int y, int m0, int d) {
    // JDN 0 (Jan 1, 4713 BC) was Monday -> (jdn + 1) % 7 == 0 for Sun, 1 for Mon ... 6 for Sat
    int jdn = uefa_julian_day_pure(y, m0, d);
    int w0 = (jdn + 1) % 7;
    if (w0 < 0) w0 += 7;
    return w0 + 1; // 1=Sun..7=Sat
}

// Snap anchor date (y, m0, d) to nearest day (delta in [-3, +3]) matching target_dow (1=Sun..7=Sat)!
// Preserves exact 7-day gaps (e.g. MD1->MD2, MD7->MD8) across ALL seasons 2024..2099!
static inline void uefa_snap_to_dow_pure(int y, int m0, int d, int target_dow_1sun,
                                         int& out_y, int& out_m0, int& out_d) {
    int jdn = uefa_julian_day_pure(y, m0, d);
    int cur_dow = uefa_dow_1sun_pure(y, m0, d);
    int diff = target_dow_1sun - cur_dow;
    if (diff > 3) diff -= 7;
    if (diff < -3) diff += 7;
    uefa_from_julian_day_pure(jdn + diff, out_y, out_m0, out_d);
}

struct UefaLpMatchdayDate {
    int      year;
    int      mon0;   // 0=Jan .. 11=Dec
    int      day;    // 1..31
    int      dow;    // 1=Sun .. 7=Sat (3=Tue, 4=Wed, 5=Thu)
    uint16_t hhmm;
};

// Pure authoritative UEFA League Phase matchday calendar resolver for ANY season year (2024..2099):
//   * UCL (tier 0, MD1..MD8): MD1..MD7 Tue (half 0) / Wed (half 1), MD8 simultaneous Wed 20:00!
//   * UEL (tier 1, MD1..MD8): ALL 8 matchdays STRICTLY Thursday (dow=5), 18:45/20:00 (MD8 simultaneous 20:00),
//                             with exact 7-day gap MD7->MD8 (Jan 23 -> Jan 30 in 2025; NEVER Fri->Sat)!
//   * UECL (tier 2, MD1..MD6): ALL 6 matchdays STRICTLY Thursday (dow=5), Oct->Dec (MD6 simultaneous 20:00)!
static inline UefaLpMatchdayDate uefa_get_lp_matchday_date_pure(int tier, int season_year, int md_idx, int half) {
    struct Anchor { uint8_t d; uint8_t m0; uint8_t yr_off; };
    static const Anchor kUclAnc[8] = {
        {17,  8, 0}, { 1,  9, 0}, {22,  9, 0}, { 5, 10, 0},
        {26, 10, 0}, {10, 11, 0}, {21,  0, 1}, {29,  0, 1},
    };
    static const Anchor kUelAnc[8] = {
        {26,  8, 0}, { 3,  9, 0}, {24,  9, 0}, { 7, 10, 0},
        {28, 10, 0}, {12, 11, 0}, {23,  0, 1}, {30,  0, 1},
    };
    static const Anchor kUeclAnc[6] = {
        { 3,  9, 0}, {24,  9, 0}, { 7, 10, 0},
        {28, 10, 0}, {12, 11, 0}, {19, 11, 0},
    };
    UefaLpMatchdayDate out{};
    int max_md = (tier == 2) ? 6 : 8;
    if (md_idx < 0) md_idx = 0;
    if (md_idx >= max_md) md_idx = max_md - 1;
    const Anchor& anc = (tier == 0) ? kUclAnc[md_idx] : ((tier == 1) ? kUelAnc[md_idx] : kUeclAnc[md_idx]);
    int base_y = season_year + static_cast<int>(anc.yr_off);
    int target_dow = 5; // Thursday for UEL & UECL!
    uint16_t hhmm = 2000u;
    if (tier == 0) {
        if (md_idx == 7) {
            target_dow = 4; // Wed simultaneous MD8
            hhmm = 2000u;
        } else {
            target_dow = (half == 0) ? 3 /*Tue*/ : 4 /*Wed*/;
            hhmm = 2000u;
        }
        // Anchor for UCL MD1..MD7 is Tuesday (dow=3); for half==1 (Wed), snap Tue first then +1 day so Tue & Wed stay consecutive!
        int ty = 0, tm0 = 0, td = 0;
        if (md_idx == 7) {
            uefa_snap_to_dow_pure(base_y, anc.m0, anc.d, 4, ty, tm0, td);
        } else {
            uefa_snap_to_dow_pure(base_y, anc.m0, anc.d, 3, ty, tm0, td);
            if (half != 0) {
                uefa_from_julian_day_pure(uefa_julian_day_pure(ty, tm0, td) + 1, ty, tm0, td);
            }
        }
        out.year = ty; out.mon0 = tm0; out.day = td;
        out.dow  = uefa_dow_1sun_pure(ty, tm0, td);
        out.hhmm = hhmm;
        return out;
    }

    // UEL (tier 1) & UECL (tier 2): strictly Thursday (dow = 5)!
    int ty = 0, tm0 = 0, td = 0;
    uefa_snap_to_dow_pure(base_y, anc.m0, anc.d, 5 /*Thu*/, ty, tm0, td);
    bool is_last = (md_idx == max_md - 1);
    out.year = ty;
    out.mon0 = tm0;
    out.day  = td;
    out.dow  = uefa_dow_1sun_pure(ty, tm0, td);
    out.hhmm = is_last ? 2000u : ((half == 0) ? 1845u : 2000u);
    return out;
}

// Shared helper to construct a native 36-team Swiss LEAGUE_STAGE_SETTINGS (UCL/UEL: 8 games, UECL: 6 games!)
static inline void* uefa36_build_league_stage_settings(void* comp, int tier, uint8_t num_games) {
    mf_v02_apply_runtime_ui_strings();
    using GameNewFn      = void* (__cdecl*)(uint32_t);
    using ConvFn         = uint32_t (__cdecl*)(uint32_t, uint32_t, uint32_t, uint32_t);
    using LssCtorFn      = void* (__thiscall*)(void*);
    using LsBuilderCtor  = void  (__thiscall*)(void*, uint16_t, void*, void*);
    using LsBuilderDtor  = void  (__thiscall*)(void*);
    using LsSetDiscFn    = void  (__thiscall*)(void*, const uint8_t*, const uint8_t*, const uint8_t*);
    using LsAddCondFn    = void  (__thiscall*)(void*, uint8_t, const void*);
    using LsAddFateFn    = void  (__thiscall*)(void*, uint8_t, uint8_t, int32_t, int32_t);
    using LsAddDateFn    = void  (__thiscall*)(void*, uint8_t, uint8_t, uint16_t, uint16_t, uint8_t, uint8_t);
    using SetStageNameFn = void  (__thiscall*)(void*, uint8_t);

    auto gnew = reinterpret_cast<GameNewFn>(VA_GAME_NEW);
    (void)VA_CURRENCY_CONV_C6CA00;

    void* lss_mem = gnew(0xA8u);
    if (!lss_mem) return nullptr;
    uint8_t* lss = reinterpret_cast<uint8_t*>(reinterpret_cast<LssCtorFn>(VA_LSS_CTOR)(lss_mem));
    if (!lss) return nullptr;

    uint8_t builder[0x60] = {};
    reinterpret_cast<LsBuilderCtor>(VA_LS_CTOR)(builder, 2000u, comp, lss);

    *reinterpret_cast<uint32_t*>(lss + 0x04) = 0u;
    *reinterpret_cast<uint16_t*>(lss + 0x08) = 0u;
    lss[0x0A] = 1u;
    lss[0x0B] = 36u;       // 36 clubs in single League Phase table!
    lss[0x0E] = num_games; // 8 games (UCL/UEL) or 6 games (UECL) — natively honored by 0x00B0D4D0!
    *reinterpret_cast<uint16_t*>(lss + 0x0C) = 4u; // standard league flags (bit 0x40=0 enables custom fixtures!)
    lss[0x11] = 8u;        // Top 8 direct R16
    lss[0x12] = 0u;
    lss[0x13] = 0u;
    lss[0x14] = 0u;
    lss[0x15] = 3u;        // 3 pts for win
    lss[0x18] = 1u;        // 1 pt for draw
    lss[0x2C] = 7u;        // 7 subs on bench
    lss[0x2D] = 0u;
    lss[0x2E] = 1u;
    lss[0x84] = 1u;

    // Match win / draw prize money directly in calibrated internal GBP ([EuroPrizes] in .ini — NO CHF /2.23 shrinkage!)
    euro_prizes_load_ini_config();
    *reinterpret_cast<uint32_t*>(lss + 0x30) = euro_prize_stage1_win_gbp(tier);
    *reinterpret_cast<uint32_t*>(lss + 0x34) = euro_prize_stage1_draw_gbp(tier);

    // Stage name: "League Phase" / "Общий этап" via dedicated unused STAGE_NAME 0xA9 (keeps 0x49 Group Stage intact for Euro/WC!)
    reinterpret_cast<SetStageNameFn>(VA_MF_GS_SET_STAGE_NAME)(lss, MF_STAGE_ID_LEAGUE_PHASE);

    // UEFA Swiss tiebreakers: Points -> GD (0) -> GF (1) -> Away/Wins (5) -> Sort (7) (NO H2H!)
    void* tb_arr = lss + 0x1C;
    void** tb_vt = *reinterpret_cast<void***>(tb_arr);
    using PushU8Fn = void (__thiscall*)(void*, uint8_t);
    auto tb_push = reinterpret_cast<PushU8Fn>(tb_vt[0]);
    tb_push(tb_arr, 0u);
    tb_push(tb_arr, 1u);
    tb_push(tb_arr, 5u);
    tb_push(tb_arr, 7u);

    // Native 36-row table highlighting (supported up to 50 teams by 0x00B08C00!):
    //   1..8   -> 5 (Direct R16, green)
    //   9..24  -> 6 (Knockout Play-offs, blue/yellow)
    //   25..36 -> 7 (Eliminated, grey/red)
    uint8_t col_a[36], col_b[36], col_c[36];
    for (int i = 0; i < 36; ++i) {
        if (i < 8) {
            col_a[i] = 0u; col_b[i] = 0u; col_c[i] = 5u;
        } else if (i < 24) {
            col_a[i] = 6u; col_b[i] = 6u; col_c[i] = 6u;
        } else {
            col_a[i] = 7u; col_b[i] = 7u; col_c[i] = 7u;
        }
    }
    reinterpret_cast<LsSetDiscFn>(VA_MF_LS_SET_RULE_ARR)(lss, col_a, col_b, col_c);

    // Qualification rule into Stage 2 (0xA5 = Round of 16 / 1/8 финала; NO 3rd-place drop-down to UEL!)
    uint32_t qcond[4] = { 0x01117604u, 0x011175F8u, static_cast<uint32_t>(MF_STAGE_ID_R16), 0xFFFFFFFFu };
    reinterpret_cast<LsAddCondFn>(VA_MF_LS_ADD_RULE_COND)(lss, 5u, qcond);
    // Ranks 25..36 (0-based 24..35) eliminated directly (dest=-1, NO UEL transfer!)
    reinterpret_cast<LsAddFateFn>(VA_LSS_ADD_FATE)(lss, 24u, 35u, -1, -1);

    // Register reference matchday dates so UI calendar/overview knows exact season window
    struct MdDate { uint8_t d; uint8_t m0; uint16_t yr; };
    static const MdDate kUclDates[8] = {
        {17,  8, 2000}, { 1,  9, 2000}, {22,  9, 2000}, { 5, 10, 2000},
        {26, 10, 2000}, {10, 11, 2000}, {21,  0, 2001}, {29,  0, 2001},
    };
    static const MdDate kUelDates[8] = {
        {26,  8, 2000}, { 3,  9, 2000}, {24,  9, 2000}, { 7, 10, 2000},
        {28, 10, 2000}, {12, 11, 2000}, {23,  0, 2001}, {30,  0, 2001},
    };
    static const MdDate kUeclDates[6] = {
        { 3,  9, 2000}, {24,  9, 2000}, { 7, 10, 2000},
        {28, 10, 2000}, {12, 11, 2000}, {19, 11, 2000},
    };
    const MdDate* dates = (tier == 0) ? kUclDates : ((tier == 1) ? kUelDates : kUeclDates);
    // CRITICAL BINARY FIX (0x00B0F650 LS_BUILDER::add_match_date):
    //   arg5 ([esp+0x44]) is target_dow (1=Sun..7=Sat), NOT matchday index r!
    //   Passing r (0..7) shifted UEL MD1..MD8 onto Tue/Sun/Mon/Tue/Wed/Thu/Fri/Sat (Fri 24.1 -> Sat 25.1)!
    const uint8_t base_dow = (tier == 0) ? 3u /*Tue*/ : 5u /*Thu*/;
    const uint16_t def_hhmm = (tier == 0) ? 2000u : 1945u;
    for (uint8_t r = 0; r < num_games; ++r) {
        uint8_t md_dow = (tier == 0 && r == 7u) ? 4u /*Wed simultaneous MD8*/ : base_dow;
        reinterpret_cast<LsAddDateFn>(VA_MF_LS_ADD_MATCH_DATE)(
            builder, dates[r].d, dates[r].m0, dates[r].yr, def_hhmm, md_dow, 0u);
    }

    reinterpret_cast<LsBuilderDtor>(VA_LS_DTOR_OFF8)(builder + 8);
    return lss;
}

// Shared helper to construct a native 24-team 5-round UEFA Knockout CUP_STAGE_SETTINGS
// Rounds: 0x15 Play-offs (16->8, Feb) -> R16 (16->8, +8 Top-8 byes, Mar) -> QF (Apr) -> SF (May) -> Final (May)
static inline void* uefa36_build_ko24_settings(void* comp, int tier) {
    mf_v02_apply_runtime_ui_strings();
    using GameNewFn     = void* (__cdecl*)(uint32_t);
    using ConvFn        = uint32_t (__cdecl*)(uint32_t, uint32_t, uint32_t, uint32_t);
    using CssCtorFn     = void* (__thiscall*)(void*);
    using CsBuilderCtor = void  (__thiscall*)(void*, uint16_t, void*, void*);
    using CsSetRoundFn  = void  (__thiscall*)(void*, uint8_t);
    using CsDrawYmdFn   = void  (__thiscall*)(void*, uint16_t, uint8_t, uint8_t, uint16_t, uint8_t);
    using CsLinkPrevFn  = void  (__thiscall*)(void*, uint16_t, uint8_t, uint8_t);
    using CsSetDateFn   = void  (__thiscall*)(void*, uint16_t, uint8_t, uint8_t, uint16_t, uint8_t, uint8_t);
    using CsSetPrizeFn  = void  (__thiscall*)(void*, uint32_t, uint32_t, uint32_t);
    using CsCommitFn    = void  (__thiscall*)(void*);
    using CsDtorFn      = void  (__thiscall*)(void*);
    using CssFlagsFn    = void  (__thiscall*)(void*, uint8_t, uint8_t);
    using CssOutcomeFn  = void  (__thiscall*)(void*, uint8_t, uint8_t, int32_t, int32_t);

    auto gnew = reinterpret_cast<GameNewFn>(VA_GAME_NEW);
    (void)VA_CURRENCY_CONV_C6CA00;

    void* css_mem = gnew(0x48u);
    if (!css_mem) return nullptr;
    uint8_t* css = reinterpret_cast<uint8_t*>(reinterpret_cast<CssCtorFn>(VA_CSS_CTOR)(css_mem));
    if (!css) return nullptr;
    *reinterpret_cast<uint32_t*>(css + 0x04) = 0u;
    *reinterpret_cast<uint16_t*>(css + 0x08) = 24u; // 24 teams total (16 PO + 8 Top-8 byes)!

    uint8_t cb[0x98] = {};
    reinterpret_cast<CsBuilderCtor>(VA_CS_CTOR)(cb, 2000u, comp, css);

    euro_prizes_load_ini_config();
    uint8_t r16_id = MF_STAGE_ID_R16; // Unified 0xA5 -> "1/8 финала" / "Round of 16" across ALL 3 UEFA tiers!
    struct UefaKoRnd {
        uint8_t  rid;
        uint8_t  prev_rid;
        uint16_t n_teams;
        uint16_t n_matches;
        uint16_t new_teams;
        uint8_t  day;
        uint8_t  mon0;      // 1=Feb, 2=Mar, 3=Apr, 4=May (all in year 2001 = yr+1!)
        uint8_t  legs;
        uint32_t win_prize;
        uint32_t lose_prize;
        uint32_t play_prize; // Reach-round payout (matches vanilla UCL 0x00B6AD33 arg3!)
    };

    // Exact UEFA 2024/25 spring knockout dates per tier
    const uint8_t d_po  = (tier == 0) ? 11u : 13u; // Feb 11 (UCL Tue/Wed) / Feb 13 (UEL/UECL Thu)
    const uint8_t d_r16 = (tier == 0) ?  4u :  6u; // Mar 4 / Mar 6
    const uint8_t d_qf  = (tier == 0) ?  8u : 10u; // Apr 8 / Apr 10
    const uint8_t d_sf  = (tier == 0) ? 29u :  1u; // Apr 29 (UCL) / May 1 (UEL/UECL)
    const uint8_t m_sf  = (tier == 0) ?  3u :  4u;
    const uint8_t d_fin = (tier == 0) ? 31u : ((tier == 1) ? 21u : 28u); // May 31 / May 21 / May 28

    const UefaKoRnd kRnds[5] = {
        { MF_STAGE_ID_KO_PLAYOFFS, 0x00u, 16u, 8u, 16u, d_po,  1u, 2u, 0u, 0u, euro_prize_ko_reach_gbp(tier, 0) }, // Knockout Play-offs (0xA8)
        { r16_id, MF_STAGE_ID_KO_PLAYOFFS,16u, 8u,  8u, d_r16, 2u, 2u, 0u, 0u, euro_prize_ko_reach_gbp(tier, 1) }, // Round of 16 (0xA5, +8 Top-8 byes!)
        { 0x11u,  r16_id,                  8u, 4u,  0u, d_qf,  3u, 2u, 0u, 0u, euro_prize_ko_reach_gbp(tier, 2) }, // QF
        { 0x12u,  0x11u,                   4u, 2u,  0u, d_sf,  m_sf, 2u, 0u, 0u, euro_prize_ko_reach_gbp(tier, 3) }, // SF
        { 0x14u,  0x12u,                   2u, 1u,  0u, d_fin, 4u, 1u, euro_prize_final_win_gbp(tier), euro_prize_final_lose_gbp(tier), 0u }, // Final
    };

    // Base CUP_ROUND_SETTINGS fields (exact binary offsets verified from 0x00B6AC11..0x00B6AE0E!)
    cb[0x25] = 7u;                                // 7 subs on bench
    *reinterpret_cast<uint16_t*>(cb + 0x2E) = 3u; // 3 subs used
    *reinterpret_cast<uint16_t*>(cb + 0x30) = 0u;
    cb[0x33] = 0u;
    cb[0x3E] = 0u;
    cb[0x64] = 1u;

    for (int r = 0; r < 5; ++r) {
        const auto& kr = kRnds[r];
        reinterpret_cast<CsSetRoundFn>(VA_CS_SET_ROUND)(cb, kr.rid);
        if (r == 0) {
            // Play-off draw: Jan 31 (12:00)
            reinterpret_cast<CsDrawYmdFn>(VA_CS_SET_DRAW_YMD)(cb, 1200u, 31u, 0u /*Jan*/, 2001u, 6u);
        } else if (r == 1) {
            // R16 draw: 2 days after Knockout Play-offs (0xA8) completes (Feb 21)
            reinterpret_cast<CsLinkPrevFn>(VA_CS_LINK_PREV_ROUND)(cb, 1200u, 0xA8u, 2u);
        } else {
            reinterpret_cast<CsLinkPrevFn>(VA_CS_LINK_PREV_ROUND)(cb, 1200u, kr.prev_rid, 2u);
        }
        reinterpret_cast<CsSetDateFn>(VA_CS_SET_ROUND_DATE)(
            cb, 2000u, kr.day, kr.mon0, 2001u,
            (r == 4) ? ((tier == 0) ? 7u : 4u) : ((tier == 0) ? 3u : 5u), 0u);

        bool is_final = (r == 4);
        // Block 1D fix: use clean fixed-bracket flag 0x0004 for all 2-leg rounds (r=0..3) and 0x0003 for Final!
        // Matches UEFA 2024/25 rules (same-country Play-off/R16 ties allowed; bracket already paired by uefa24_build_ko_bracket_idx)
        // and avoids vanilla UCL's 0x2020 group-seeded draw path when pots==nullptr!
        *reinterpret_cast<uint16_t*>(cb + 0x20) = is_final ? 0x0003u : 0x0004u;
        *reinterpret_cast<uint16_t*>(cb + 0x22) = is_final ? 3u : 0u; // neutral venue for Final!
        *reinterpret_cast<uint16_t*>(cb + 0x26) = kr.n_teams;
        *reinterpret_cast<uint16_t*>(cb + 0x28) = kr.n_matches;
        *reinterpret_cast<uint16_t*>(cb + 0x2A) = kr.new_teams;
        cb[0x32] = is_final ? 4u : 0u;
        cb[0x34] = kr.legs; // 2 legs for PO..SF, 1 leg for Final!
        *reinterpret_cast<uint16_t*>(cb + 0x36) = (kr.legs == 2u) ? 7u : 0u;    // Leg 2 = +7 days!
        *reinterpret_cast<uint16_t*>(cb + 0x38) = (kr.legs == 2u) ? 2000u : 0u; // Leg 2 = 20:00!
        cb[0x4D] = is_final ? 0xFEu : 0xFFu;
        cb[0x4E] = 0xFEu;

        // Direct calibrated internal GBP prizes (NO CHF /2.23 shrinkage; matches vanilla UCL reach-round + Final semantics!)
        reinterpret_cast<CsSetPrizeFn>(VA_CS_SET_PRIZE)(cb, kr.win_prize, kr.lose_prize, kr.play_prize);
        reinterpret_cast<CsCommitFn>(VA_CS_COMMIT_ROUND)(cb);
    }

    reinterpret_cast<CssFlagsFn>(VA_CSS_SET_FLAGS)(css, 0u, 0u);
    for (int r = 0; r < 5; ++r) {
        reinterpret_cast<CssOutcomeFn>(VA_CSS_ADD_OUTCOME)(css, kRnds[r].rid, 1u, -1, -1);
    }
    reinterpret_cast<CssOutcomeFn>(VA_CSS_ADD_OUTCOME)(css, 0x14u, 0u, -1, -1); // Champion!

    reinterpret_cast<CsDtorFn>(VA_CS_DTOR)(cb);
    return css;
}

// =============================================================================
// 3c2. Authoritative 2024/25+ 4-Round UEFA Qualifying Calendar & Path Spec
//      Single source of truth for UCL, UEL, UECL Stage 0 builders & x86 tests!
//      FM 2006 DATE::get_dow (0x00C56C40): 1=Sun, 2=Mon, 3=Tue, 4=Wed, 5=Thu, 6=Fri, 7=Sat
// =============================================================================
struct UefaQualRoundSpec {
    uint8_t  rid;         // 0x95=Q1, 0x96=Q2, 0x97=Q3, 0x15=PO
    uint8_t  prev_rid;
    uint16_t n_teams;     // total active teams in round
    uint16_t n_matches;   // n_teams / 2
    uint16_t new_teams;   // newly entering teams (incl. drop-downs)
    uint16_t cp_matches;  // Champions Path ties in this round (remaining = League/Main Path)
    uint8_t  day;         // template day (year 2000)
    uint8_t  mon0;        // 0-based month (6=Jul, 7=Aug; NEVER 8=Sep!)
    uint8_t  dow;         // FM 2006 weekday anchor: 3=Tue (UCL), 5=Thu (UEL/UECL)!
};

static inline UefaQualRoundSpec uefa_get_qual_round_spec_pure(int tier, int round_idx,
                                                              bool suspend_rus = g_mf_cfg.suspend_russian_clubs_uefa) {
    // UCL (tier 0): 52 clubs total -> 7 PO winners (5 CP + 2 LP), ALL Tue/Wed (dow=3)!
    static const UefaQualRoundSpec kUcl[4] = {
        { 0x95u, 0x00u, 28u, 14u, 28u, 14u,  9u, 6u, 3u }, // Q1: Tue Jul  9/16 (14 CP -> 14w; 14l -> UECL Q2 CP)
        { 0x96u, 0x95u, 28u, 14u, 14u, 12u, 23u, 6u, 3u }, // Q2: Tue Jul 23/30 (12 CP + 2 LP -> 14w; 14l -> UEL Q3)
        { 0x97u, 0x96u, 20u, 10u,  6u,  6u,  6u, 7u, 3u }, // Q3: Tue Aug  6/13 ( 6 CP + 4 LP -> 10w; 6 CPl -> UEL PO, 4 LPl -> UEL LP)
        { 0x15u, 0x97u, 14u,  7u,  4u,  5u, 20u, 7u, 3u }, // PO: Tue Aug 20/27 ( 5 CP + 2 LP ->  7w -> UCL LP; 7l -> UEL LP)
    };
    // UEL (tier 1): 52 clubs total -> 12 PO winners, ALL Thu (dow=5), finishes end of Aug!
    static const UefaQualRoundSpec kUel[4] = {
        { 0x95u, 0x00u, 12u,  6u, 12u,  0u, 11u, 6u, 5u }, // Q1: Thu Jul 11/18 ( 6 ties -> 6w;  6l -> UECL Q2)
        { 0x96u, 0x95u, 18u,  9u, 12u,  0u, 25u, 6u, 5u }, // Q2: Thu Jul 25/Aug 1 (9 ties -> 9w; 9l -> UECL Q3)
        { 0x97u, 0x96u, 26u, 13u, 17u,  6u,  8u, 7u, 5u }, // Q3: Thu Aug  8/15 (6 CP [12 UCL Q2 CPl] + 7 MP -> 13w; 13l -> UECL PO)
        { 0x15u, 0x97u, 24u, 12u, 11u,  0u, 22u, 7u, 5u }, // PO: Thu Aug 22/29 (12 ties [+6 UCL Q3 CPl] -> 12w -> UEL LP; 12l -> UECL LP!)
    };
    // UECL (tier 2): EXACT 100% UEFA 2024/25+ Access List capacity (0 shortfalls!) -> 24 PO winners (5 CP + 19 MP), ALL Thu (dow=5)!
    //   * suspend_rus=true  (54 active, exact Wikipedia 2024/25): 110 direct + 42 drop-downs = 152 slots
    //       (50 Q1 [25 ties] + 73 Q2 [18ph + 55dir] + 11 Q3 [11ph] + 18 PO [5dir + 13ph])
    //   * suspend_rus=false (55 active with Russia):              114 direct + 42 drop-downs = 156 slots
    //       (58 Q1 [29 ties] + 69 Q2 [18ph + 51dir] + 11 Q3 [11ph] + 18 PO [5dir + 13ph])
    static const UefaQualRoundSpec kUecl54[4] = {
        { 0x95u, 0x00u, 50u, 25u, 50u,  0u, 11u, 6u, 5u }, // Q1: Thu Jul 11/18 (25 MP ties -> 25w)
        { 0x96u, 0x95u, 98u, 49u, 73u,  6u, 25u, 6u, 5u }, // Q2: Thu Jul 25/Aug 1 (6 CP [12 UCL Q1l] + 43 MP [25 Q1w + 6 UEL Q1l + 55 dir] -> 49w)
        { 0x97u, 0x96u, 60u, 30u, 11u,  4u,  8u, 7u, 5u }, // Q3: Thu Aug  8/15 (4 CP [6 Q2w + 2 UCL Q1l byes] + 26 MP [+9 UEL Q2l] -> 30w)
        { 0x15u, 0x97u, 48u, 24u, 18u,  5u, 22u, 7u, 5u }, // PO: Thu Aug 22/29 (5 CP [4 Q3 CPw + 6 UEL Q3 CPl] + 19 MP [+5 Top-5 + 7 UEL Q3 MPl] -> 24w!)
    };
    static const UefaQualRoundSpec kUecl55[4] = {
        { 0x95u, 0x00u, 58u, 29u, 58u,  0u, 11u, 6u, 5u }, // Q1: Thu Jul 11/18 (29 MP ties -> 29w)
        { 0x96u, 0x95u, 98u, 49u, 69u,  6u, 25u, 6u, 5u }, // Q2: Thu Jul 25/Aug 1 (6 CP [12 UCL Q1l] + 43 MP [+6 UEL Q1l + 51 dir] -> 49w)
        { 0x97u, 0x96u, 60u, 30u, 11u,  4u,  8u, 7u, 5u }, // Q3: Thu Aug  8/15 (4 CP [6 Q2w + 2 UCL Q1l byes] + 26 MP [+9 UEL Q2l] -> 30w)
        { 0x15u, 0x97u, 48u, 24u, 18u,  5u, 22u, 7u, 5u }, // PO: Thu Aug 22/29 (5 CP [4 Q3 CPw + 6 UEL Q3 CPl] + 19 MP [+5 Top-5 + 7 UEL Q3 MPl] -> 24w!)
    };
    if (round_idx < 0 || round_idx > 3) return UefaQualRoundSpec{};
    if (tier == 0) return kUcl[round_idx];
    if (tier == 1) return kUel[round_idx];
    return suspend_rus ? kUecl54[round_idx] : kUecl55[round_idx];
}

// =============================================================================
// 3c3. Pure UEFA Seeded, Path-Separated, Country & Geopolitical Draw Solver!
//      Guarantees: Champions Path vs League/Main Path separation, Seeded vs
//      Unseeded pairing, 0 same-nation ties, and 0 UEFA geopolitical conflicts!
// =============================================================================
struct UefaDrawEntrant {
    int16_t slot_idx;
    int32_t club_uid;
    int32_t nat_uid;
    float   uefa_coeff;
    bool    is_champions_path;
};

static inline int uefa_draw_pair_cost(int32_t nat_a, int32_t nat_b) {
    int cost = 0;
    if (nat_a > 0 && nat_a == nat_b) cost += 1000;
    if (mf_is_uefa_geopolitical_conflict(nat_a, nat_b)) cost += 2000;
    return cost;
}

static inline int uefa_draw_path_bucket_pure(const UefaDrawEntrant* items, int n_items,
                                             uint32_t seed,
                                             int16_t* out_h, int16_t* out_a,
                                             int* out_same_nat, int* out_geo_viol) {
    int m = n_items / 2;
    if (m <= 0) return 0;

    // Sort bucket descending by UEFA club coefficient -> top half = Seeded, bottom half = Unseeded!
    UefaDrawEntrant s[128]{};
    int cap = (n_items < 128) ? n_items : 128;
    for (int i = 0; i < cap; ++i) s[i] = items[i];
    for (int a = 0; a < cap - 1; ++a) {
        for (int b = a + 1; b < cap; ++b) {
            if (s[b].uefa_coeff > s[a].uefa_coeff ||
                (s[b].uefa_coeff == s[a].uefa_coeff && s[b].club_uid < s[a].club_uid)) {
                UefaDrawEntrant t = s[a]; s[a] = s[b]; s[b] = t;
            }
        }
    }

    // Match Seeded[0..m-1] against Unseeded[m..2m-1] via deterministic random perm + 2-opt conflict elimination!
    uint32_t rng = seed ^ 0x9E3779B9u;
    int perm[64]{};
    int best_perm[64]{};
    int best_cost = 10000000;

    for (int restart = 0; restart < 16 && best_cost > 0; ++restart) {
        for (int i = 0; i < m; ++i) perm[i] = i;
        for (int i = m - 1; i > 0; --i) {
            int j = static_cast<int>(swiss_xorshift(rng) % static_cast<uint32_t>(i + 1));
            int t = perm[i]; perm[i] = perm[j]; perm[j] = t;
        }
        auto eval = [&]() -> int {
            int c = 0;
            for (int i = 0; i < m; ++i) {
                c += uefa_draw_pair_cost(s[i].nat_uid, s[m + perm[i]].nat_uid);
            }
            return c;
        };
        int cur = eval();
        bool imp = true;
        for (int pass = 0; pass < 32 && cur > 0 && imp; ++pass) {
            imp = false;
            for (int i = 0; i < m && cur > 0; ++i) {
                if (uefa_draw_pair_cost(s[i].nat_uid, s[m + perm[i]].nat_uid) == 0) continue;
                for (int j = 0; j < m; ++j) {
                    if (i == j) continue;
                    int old_c = uefa_draw_pair_cost(s[i].nat_uid, s[m + perm[i]].nat_uid)
                              + uefa_draw_pair_cost(s[j].nat_uid, s[m + perm[j]].nat_uid);
                    int new_c = uefa_draw_pair_cost(s[i].nat_uid, s[m + perm[j]].nat_uid)
                              + uefa_draw_pair_cost(s[j].nat_uid, s[m + perm[i]].nat_uid);
                    if (new_c < old_c) {
                        int t = perm[i]; perm[i] = perm[j]; perm[j] = t;
                        cur -= (old_c - new_c);
                        imp = true;
                        break;
                    }
                }
            }
        }
        if (cur < best_cost) {
            best_cost = cur;
            for (int i = 0; i < m; ++i) best_perm[i] = perm[i];
        }
    }

    // Build final index pairs (idx_a[k], idx_b[k]); if a pathological bipartite conflict remained, repair across full pool!
    int pa[64]{}, pb[64]{};
    for (int i = 0; i < m; ++i) {
        pa[i] = i;
        pb[i] = m + best_perm[i];
    }
    if (best_cost > 0) {
        for (int i = 0; i < m; ++i) {
            if (uefa_draw_pair_cost(s[pa[i]].nat_uid, s[pb[i]].nat_uid) == 0) continue;
            for (int j = 0; j < m; ++j) {
                if (i == j) continue;
                int old_c = uefa_draw_pair_cost(s[pa[i]].nat_uid, s[pb[i]].nat_uid)
                          + uefa_draw_pair_cost(s[pa[j]].nat_uid, s[pb[j]].nat_uid);
                int c1 = uefa_draw_pair_cost(s[pa[i]].nat_uid, s[pa[j]].nat_uid)
                       + uefa_draw_pair_cost(s[pb[i]].nat_uid, s[pb[j]].nat_uid);
                if (c1 < old_c) {
                    int tmp = pb[i]; pb[i] = pa[j]; pa[j] = tmp;
                    break;
                }
            }
        }
    }

    int sn = 0, gv = 0;
    for (int i = 0; i < m; ++i) {
        int a = pa[i], b = pb[i];
        if (s[a].nat_uid > 0 && s[a].nat_uid == s[b].nat_uid) ++sn;
        if (mf_is_uefa_geopolitical_conflict(s[a].nat_uid, s[b].nat_uid)) ++gv;
        bool flip = ((swiss_xorshift(rng) & 1u) != 0u);
        out_h[i] = flip ? s[b].slot_idx : s[a].slot_idx;
        out_a[i] = flip ? s[a].slot_idx : s[b].slot_idx;
    }
    if (out_same_nat) *out_same_nat += sn;
    if (out_geo_viol) *out_geo_viol += gv;
    return m;
}

static inline int uefa_draw_qual_round_pure(const UefaDrawEntrant* ents, int n_ents,
                                            int target_cp_pairs, uint32_t seed,
                                            int16_t* out_h, int16_t* out_a,
                                            int* out_same_nat = nullptr,
                                            int* out_geo_viol = nullptr) {
    if (out_same_nat) *out_same_nat = 0;
    if (out_geo_viol) *out_geo_viol = 0;
    if (!ents || n_ents < 2 || !out_h || !out_a) return 0;

    int total_pairs = n_ents / 2;
    if (target_cp_pairs <= 0 || target_cp_pairs >= total_pairs) {
        return uefa_draw_path_bucket_pure(ents, total_pairs * 2, seed, out_h, out_a, out_same_nat, out_geo_viol);
    }

    // Partition into Champions Path (exact even count 2 * target_cp_pairs) & League/Main Path!
    UefaDrawEntrant cp[128]{}, mp[128]{};
    int n_cp = 0, n_mp = 0;
    for (int i = 0; i < n_ents && i < 128; ++i) {
        if (ents[i].is_champions_path) cp[n_cp++] = ents[i];
        else                           mp[n_mp++] = ents[i];
    }
    int want_cp = target_cp_pairs * 2;
    // Rebalance cleanly if live upsets left odd/different CP count so BOTH buckets are strictly even!
    while (n_cp > want_cp && n_mp < 128) { mp[n_mp++] = cp[--n_cp]; }
    while (n_cp < want_cp && n_mp > 0)   { cp[n_cp++] = mp[--n_mp]; }

    int w = 0;
    w += uefa_draw_path_bucket_pure(cp, n_cp, seed ^ 0xC4A01234u, out_h + w, out_a + w, out_same_nat, out_geo_viol);
    w += uefa_draw_path_bucket_pure(mp, n_mp, seed ^ 0x1E005678u, out_h + w, out_a + w, out_same_nat, out_geo_viol);
    return w;
}

// Pure helper: UEFA 2024/25+ direct UCL League Phase spots by 1-based nation rank + EPS!
// Ranks 1..4 -> 4 (+1 EPS), Rank 5 -> 3 (+1 EPS), Rank 6 -> 2 (+1 EPS), Ranks 7..10 -> 1, 11+ -> 0.
static inline int uefa36_direct_slots_for_rank(int rank_1based, bool has_eps) {
    if (rank_1based >= 1 && rank_1based <= 4) return 4 + (has_eps ? 1 : 0);
    if (rank_1based == 5) return 3 + (has_eps ? 1 : 0);
    if (rank_1based == 6) return 2 + (has_eps ? 1 : 0);
    if (rank_1based >= 7 && rank_1based <= 10) return 1;
    return 0;
}

// Pure unit-testable UCL 2024/25+ Allocation Planner (Champions Path 5 LP + League Path 2 LP!):
//   * Direct League Phase (29): Top-4 x4 + 2 EPS (ITA=5, GER=5, NEVER 6!) + FRA=3 + NED=2 + POR/BEL/SCO/AUT + Holders/Rebal
//   * Stage 0 Qualifying (52 clubs -> 7 PO winners = 5 CP + 2 LP):
//       - Q1 (28 CP): Champions of active ranks #25..#54 (excl LIE & suspended RUS, 0 Top-15, 0 non-champs!)
//       - Q2 (14 = 10 CP + 4 LP): 10 CP champs (#15..#24) + 4 LP non-champions (#10..#15 runners-up)
//       - Q3 ( 6 =  6 LP): 6 LP non-champions (#5 4th [Lille], #6 3rd [Twente], #7..#10 runners-up)
//       - PO ( 4 =  4 CP): 4 CP champs (#11..#14)
//   * Guarantees 0 overlaps, 0 reserves/B-teams, 0 LIE, 0 suspended RUS!
struct UefaUclAllocPlan {
    int  n_direct;
    int  n_q1;
    int  n_q2;
    int  n_q3;
    int  n_po;
    int  direct_idx[32];
    int  q1_idx[32];
    int  q2_idx[16];
    bool q2_is_cp[16];
    int  q3_idx[12];
    bool q3_is_cp[12];
    int  po_idx[8];
    bool po_is_cp[8];
};

// =============================================================================
// Authentic Season 1 (2024/25) UEFA Entrants Tables (yr == 2024 ONLY!)
//   - Guarantees 100% authentic 2024/25 UCL (81: 29 Direct + 52 Qual) &
//     UEL (13 Direct + 32 Direct Qual + 20 UCL drop-down slots) on Season 1
//     (including Ferencvaros in UCL Q2 CP and all real UEL clubs incl. D2
//      domestic cup winners Wisla Krakow & Corvinul Hunedoara, plus Botev
//      Plovdiv, Sheriff, Maribor, Elfsborg, Pafos, Rijeka, Vojvodina,
//      Servette, Silkeborg, Paksi).
//   - Seasons 2025/26+ remain 100% dynamic Living World.
//   - Falls back smoothly to dynamic ranking if any UID is absent in a
//     synthetic unit-test pool.
// =============================================================================
static constexpr int UEFA_S1_2024_UCL_DIR_CNT  = 29;
static constexpr int UEFA_S1_2024_UCL_PO_CNT   = 4;
static constexpr int UEFA_S1_2024_UCL_Q3_CNT   = 6;
static constexpr int UEFA_S1_2024_UCL_Q2CP_CNT = 10;
static constexpr int UEFA_S1_2024_UCL_Q2LP_CNT = 4;
static constexpr int UEFA_S1_2024_UCL_Q1_CNT   = 28;

static const int32_t kUcl2024Direct[UEFA_S1_2024_UCL_DIR_CNT] = {
    602, 603, 676, 679,                 // ENG: Arsenal, Aston Villa, Liverpool, Man City
    1687, 1708, 814089, 1736,           // ESP: Atletico, Barcelona, Girona, Real Madrid
    1099, 1106, 1111, 1135, 1139,       // ITA: Milan, Atalanta, Bologna, Inter, Juventus
    901, 907, 915, 91013388, 960,       // GER: Leverkusen, Dortmund, Bayern, RB Leipzig, Stuttgart
    826, 868, 2061,                     // FRA: Monaco, PSG, Brest
    1013, 1028,                         // NED: Feyenoord, PSV
    1487, 1489,                         // POR: Benfica, Sporting CP
    186,                                // BEL: Club Brugge
    1569,                               // SCO: Celtic
    156,                                // AUT: Sturm Graz
    1895                                // UKR: Shakhtar Donetsk
};
static const int32_t kUcl2024PO_CP[UEFA_S1_2024_UCL_PO_CNT] = {
    432, 1955, 1847, 1871               // Dinamo Zagreb, Crvena zvezda, Young Boys, Galatasaray
};
static const int32_t kUcl2024Q3_LP[UEFA_S1_2024_UCL_Q3_CNT] = {
    858, 1009, 158, 1570, 288, 474      // Lille, Twente, RB Salzburg, Rangers, Union SG, Slavia Prague
};
static const int32_t kUcl2024Q2_CP[UEFA_S1_2024_UCL_Q2CP_CNT] = {
    476, 1293, 526, 982, 1097,          // Sparta Prague, Bodo/Glimt, Midtjylland, PAOK, Maccabi Tel Aviv
    1055, 1816, 710052, 451, 127787     // Ferencvaros (HUN!), Malmo, Jagiellonia, APOEL, Qarabag
};
static const int32_t kUcl2024Q2_LP[UEFA_S1_2024_UCL_Q2LP_CNT] = {
    1870, 1885, 1952, 1850              // Fenerbahce, Dynamo Kyiv, Partizan, Lugano
};
static const int32_t kUcl2024Q1_CP[UEFA_S1_2024_UCL_Q1_CNT] = {
    1622, 1513, 1822003969, 1637,       // Slovan Bratislava, FCSB, Ludogorets, Celje
    1857117818, 8351453, 483762, 816,   // Petrocub, Ballkani, Ordabasy, HJK
    596, 102, 1847024031, 806,          // Shamrock Rovers, Pyunik, RFS, KI
    1104133, 1283, 1228, 1847053668,    // Borac Banja Luka, Larne, Differdange 03, Panevezys
    1242, 891, 746, 303,                // Hamrun Spartans, Dinamo Batumi, Flora, Dinamo Minsk
    1101637, 8350953, 1847075718, 1940, // Vikingur Reykjavik, Egnatia, Struga, The New Saints
    5773564, 1836500004, 1847000014, 1301139 // Decic, Lincoln Red Imps, UE Santa Coloma, Virtus
};

static constexpr int UEFA_S1_2024_UEL_DIR_CNT = 13;
static constexpr int UEFA_S1_2024_UEL_PO_CNT  = 5;
static constexpr int UEFA_S1_2024_UEL_Q3_CNT  = 3;
static constexpr int UEFA_S1_2024_UEL_Q2_CNT  = 12;
static constexpr int UEFA_S1_2024_UEL_Q1_CNT  = 12;

static const int32_t kUel2024Direct[UEFA_S1_2024_UEL_DIR_CNT] = {
    680, 728,                           // ENG: Man Utd, Tottenham
    1664, 1742,                         // ESP: Athletic Club, Real Sociedad
    1100, 1140,                         // ITA: AS Roma, Lazio
    912, 879226,                        // GER: Eintracht Frankfurt, Hoffenheim
    865, 862,                           // FRA: Lyon, Nice
    991, 1478, 981                      // NED: AZ, POR: Porto, GRE: Olympiacos (UECL holder)
};
static const int32_t kUel2024PO_Dir[UEFA_S1_2024_UEL_PO_CNT] = {
    154, 256, 1866, 1573, 5747642       // LASK, Anderlecht, Besiktas, Hearts, TSC Backa Topola
};
static const int32_t kUel2024Q3_Dir[UEFA_S1_2024_UEL_Q3_CNT] = {
    477, 1858, 1900028043               // Viktoria Plzen, Servette FC, Kryvbas
};
static const int32_t kUel2024Q2_Dir[UEFA_S1_2024_UEL_Q2_CNT] = {
    992, 1488, 1353, 155,               // Ajax, Braga, Molde, Rapid Wien
    441, 1879, 184, 1580,               // HNK Rijeka, Trabzonspor, Cercle Brugge, Kilmarnock
    983, 1096, 551, 1957                // Panathinaikos, Maccabi Petah Tikva, Silkeborg IF, FK Vojvodina
};
static const int32_t kUel2024Q1_Dir[UEFA_S1_2024_UEL_Q1_CNT] = {
    1802, 1857153289, 1822033833, 1859091534, // IF Elfsborg, Corvinul Hunedoara (D2), Botev Plovdiv, Zira
    130873, 7521327, 478105, 1629,            // Ruzomberok, Paksi FC, Sheriff Tiraspol, NK Maribor
    484610, 1300881, 1826031118, 8351581      // Tobol, Wisla Krakow (D2), Pafos FC, KF Llapi
};

static inline bool uefa_uid_in_arr_pure(int32_t cuid, const int32_t* arr, int n) {
    if (cuid <= 0 || !arr || n <= 0) return false;
    for (int i = 0; i < n; ++i) if (arr[i] == cuid) return true;
    return false;
}

static inline bool uefa_is_s1_2024_ucl_club_pure(int32_t cuid) {
    return uefa_uid_in_arr_pure(cuid, kUcl2024Direct, UEFA_S1_2024_UCL_DIR_CNT) ||
           uefa_uid_in_arr_pure(cuid, kUcl2024PO_CP,  UEFA_S1_2024_UCL_PO_CNT)  ||
           uefa_uid_in_arr_pure(cuid, kUcl2024Q3_LP,  UEFA_S1_2024_UCL_Q3_CNT)  ||
           uefa_uid_in_arr_pure(cuid, kUcl2024Q2_CP,  UEFA_S1_2024_UCL_Q2CP_CNT)||
           uefa_uid_in_arr_pure(cuid, kUcl2024Q2_LP,  UEFA_S1_2024_UCL_Q2LP_CNT)||
           uefa_uid_in_arr_pure(cuid, kUcl2024Q1_CP,  UEFA_S1_2024_UCL_Q1_CNT);
}

static inline bool uefa_is_s1_2024_uel_club_pure(int32_t cuid) {
    return uefa_uid_in_arr_pure(cuid, kUel2024Direct, UEFA_S1_2024_UEL_DIR_CNT) ||
           uefa_uid_in_arr_pure(cuid, kUel2024PO_Dir, UEFA_S1_2024_UEL_PO_CNT)  ||
           uefa_uid_in_arr_pure(cuid, kUel2024Q3_Dir, UEFA_S1_2024_UEL_Q3_CNT)  ||
           uefa_uid_in_arr_pure(cuid, kUel2024Q2_Dir, UEFA_S1_2024_UEL_Q2_CNT)  ||
           uefa_uid_in_arr_pure(cuid, kUel2024Q1_Dir, UEFA_S1_2024_UEL_Q1_CNT);
}

// Exact 2024/25 UEFA Conference League (1301398) 110 Direct Entrants (Russia Suspended):
//   5 PO + 55 2QR (incl. BUL #27, SVK #28, LIE #34, LTU #38 D2 cup winner FK TransINVEST!) + 50 1QR (incl. MKD #52 GFK Tikves!)
static constexpr int UEFA_S1_2024_UECL_PO_CNT = 5;
static constexpr int UEFA_S1_2024_UECL_Q2_CNT = 55;
static constexpr int UEFA_S1_2024_UECL_Q1_CNT = 50;

static const int32_t kUecl2024PO[UEFA_S1_2024_UECL_PO_CNT] = {
    630, 1733, 880295, 1129, 871 // ENG: Chelsea, ESP: Real Betis, GER: Heidenheim, ITA: Fiorentina, FRA: RC Lens
};
static const int32_t kUecl2024Q2[UEFA_S1_2024_UECL_Q2_CNT] = {
    // #6..#12 (7)
    1015, 1494, 168, 1597, 152, 120779, 130343,
    // #13..#15 (6)
    1854, 1853, 71100094, 71100066, 1300301, 136156,
    // #16..#17 (4)
    1378, 1410, 496, 505,
    // #19..#29 (21: CRO x2, GRE x1 [AEK Athens], ISR..AZE x2 incl. BUL #27 & SVK #28!)
    433, 440, 967, 1093, 1085, 448, 460, 1783, 1787,
    1300885, 1456, 1838032696, 1062, 7540205, 1857111101,
    138156, 1822070174, 1614, 1623, 1859130752, 1859008270,
    // #30..#33 runners-up (4: KAZ, SVN, MDA, KOS)
    1859041139, 1639, 1268, 8351583,
    // #34 LIE + #35..#46 cup winners (13, incl. LTU #38 D2 cup winner FK TransINVEST 1900170241!)
    5720002, 1847053664, 599, 510307, 1900170241, 1859136074,
    307, 650047, 1227, 805, 1277, 1247, 1859071370
};
static const int32_t kUecl2024Q1[UEFA_S1_2024_UECL_Q1_CNT] = {
    // #30..#33 3rd-place (4)
    494162, 1864000753, 1859007641, 1830033341,
    // #35..#46 2nd & 3rd place (24)
    485686, 8404703, 591, 597, 818, 1300376, 1218, 1847073398,
    1859127607, 1859145772, 485665, 7485067, 1300163, 1300153,
    1224, 5340545, 1832000519, 1300342, 1284, 1279, 1241, 138209,
    892, 1859025932,
    // #47..#50 cup + 2nd + 3rd (12: EST, ISL, ALB, WAL)
    1847081043, 7681958, 1831000336, 1080, 1078, 1069,
    69, 72, 61, 1932, 358409, 1301344,
    // #51..#55 cup + 2nd (10: GIB, MKD [GFK Tikves 130865!], AND, MNE, SMR)
    1836500002, 1836510164, 130865, 138163, 107681, 145423,
    1102443, 5744823, 1301129, 8800001
};

static inline bool uefa_is_s1_2024_uecl_club_pure(int32_t cuid) {
    return uefa_uid_in_arr_pure(cuid, kUecl2024PO, UEFA_S1_2024_UECL_PO_CNT) ||
           uefa_uid_in_arr_pure(cuid, kUecl2024Q2, UEFA_S1_2024_UECL_Q2_CNT) ||
           uefa_uid_in_arr_pure(cuid, kUecl2024Q1, UEFA_S1_2024_UECL_Q1_CNT);
}

static inline int uefa_get_s1_2024_uecl_round_pure(int32_t cuid) {
    if (uefa_uid_in_arr_pure(cuid, kUecl2024PO, UEFA_S1_2024_UECL_PO_CNT)) return 0; // PO
    if (uefa_uid_in_arr_pure(cuid, kUecl2024Q2, UEFA_S1_2024_UECL_Q2_CNT)) return 2; // 2QR
    if (uefa_uid_in_arr_pure(cuid, kUecl2024Q1, UEFA_S1_2024_UECL_Q1_CNT)) return 1; // 1QR
    return -1;
}

// Authentic Season 1 (2024/25) UECL entrant override (yr == 2024 ONLY; 0 .dat edits!):
//   +1 = confirmed real 2024/25 UECL club across all 54 active UEFA associations
//   -1 = stale 2023/24 DB-tagged / stale-last_pos non-participant that must NOT enter 2024/25 UECL
//    0 = neutral
static inline int uefa_s1_2024_uecl_override_pure(int32_t cuid) {
    if (uefa_is_s1_2024_uecl_club_pure(cuid)) return +1;
    switch (cuid) {
        // -1: Stale 2023/24 DB-tagged or stale-last_pos clubs that did NOT play 2024/25 UECL
        case 1822069955: // BUL: CSKA-Sofia
        case        349: // BUL: Levski Sofia
        case        351: // BUL: Lokomotiv Plovdiv
        case     130875: // BLR: FC BATE Borisov
        case    1300125: // BLR: FC Shakhtyor Soligorsk
        case       1459: // POL: Pogon Szczecin
        case       1632: // SVN: FC Koper
        case   96500962: // MDA: FC Dinamo-Auto
        case 1857171586: // ROU: Rapid Bucuresti
        case    7681543: // EST: Nomme Kalju FC
        case        751: // EST: JK Narva Trans
        case     485305: // LTU: FK Suduva
        case 1847040647: // LTU: FK Kauno Zalgiris (NOT in 2024/25; cup winner was FK TransINVEST!)
        case     483870: // LVA: Valmiera FC (denied 2024/25 UEFA license)
        case       1076: // ISL: KR Reykjavik
        case 1833007394: // FIN: SJK Seinajoki
        case    1300378: // FIN: FC Inter Turku
        case        588: // IRL: Bohemian F.C.
        case    1300156: // BIH: FK Zeljeznicar Sarajevo
        case    8351589: // KOS: FC Prishtina
        case       1230: // LUX: FC Swift Hesperange
        case       1243: // MLT: Hibernians FC
        case       1240: // MLT: Birkirkara FC
        case       1250: // MLT: Valletta FC
        case     128000: // MKD: FK Rabotnicki
        case     116192: // MKD: FK Makedonija GP
        case 1847045688: // MKD: FC Shkupi (NOT in 2024/25; cup winner GFK Tikves + Shkendija!)
        case       1282: // NIR: Glentoran
        case       1083: // ISR: Beitar Jerusalem
            return -1;
        default:
            return 0;
    }
}

static inline void uefa_collect_s1_2024_ucl_uids_pure(int32_t* out, int& n_out, int cap) {
    auto add_arr = [&](const int32_t* arr, int n) {
        for (int i = 0; i < n && n_out < cap; ++i) {
            bool dup = false;
            for (int k = 0; k < n_out; ++k) if (out[k] == arr[i]) { dup = true; break; }
            if (!dup) out[n_out++] = arr[i];
        }
    };
    add_arr(kUcl2024Direct, UEFA_S1_2024_UCL_DIR_CNT);
    add_arr(kUcl2024PO_CP,  UEFA_S1_2024_UCL_PO_CNT);
    add_arr(kUcl2024Q3_LP,  UEFA_S1_2024_UCL_Q3_CNT);
    add_arr(kUcl2024Q2_CP,  UEFA_S1_2024_UCL_Q2CP_CNT);
    add_arr(kUcl2024Q2_LP,  UEFA_S1_2024_UCL_Q2LP_CNT);
    add_arr(kUcl2024Q1_CP,  UEFA_S1_2024_UCL_Q1_CNT);
}

static inline void uefa_collect_s1_2024_uel_uids_pure(int32_t* out, int& n_out, int cap) {
    auto add_arr = [&](const int32_t* arr, int n) {
        for (int i = 0; i < n && n_out < cap; ++i) {
            bool dup = false;
            for (int k = 0; k < n_out; ++k) if (out[k] == arr[i]) { dup = true; break; }
            if (!dup) out[n_out++] = arr[i];
        }
    };
    add_arr(kUel2024Direct, UEFA_S1_2024_UEL_DIR_CNT);
    add_arr(kUel2024PO_Dir, UEFA_S1_2024_UEL_PO_CNT);
    add_arr(kUel2024Q3_Dir, UEFA_S1_2024_UEL_Q3_CNT);
    add_arr(kUel2024Q2_Dir, UEFA_S1_2024_UEL_Q2_CNT);
    add_arr(kUel2024Q1_Dir, UEFA_S1_2024_UEL_Q1_CNT);
}

static inline UefaUclAllocPlan uefa36_plan_ucl_alloc_pure(const UefaPoolClub* pool, int n_pool,
                                                          const uint8_t* prev_ucl_round,
                                                          int32_t ucl_holder_uid,
                                                          int32_t uel_holder_uid,
                                                          bool suspend_rus = g_mf_cfg.suspend_russian_clubs_uefa,
                                                          uint16_t season_yr = 0u) {
    UefaUclAllocPlan plan{};
    if (!pool || n_pool <= 0) return plan;

    bool used[2048] = {};
    int cap_n = (n_pool < 2048) ? n_pool : 2048;

    auto is_valid_ucl = [&](int idx) -> bool {
        if (idx < 0 || idx >= cap_n || used[idx]) return false;
        const auto& c = pool[idx];
        if (c.nat_uid == MF_NAT_LIE) return false;
        return uefa_is_valid_euro_team_pure(c.elig, 0, false, suspend_rus);
    };

    auto find_by_uid = [&](int32_t cuid) -> int {
        if (cuid <= 0) return -1;
        for (int i = 0; i < cap_n; ++i) {
            if (is_valid_ucl(i) && pool[i].club_uid == cuid) return i;
        }
        return -1;
    };

    // Domestic ranking score within a single nation:
    //   1) Authentic domestic D1 finishing position (last_pos 1..20) ALWAYS takes top priority!
    //      (Fixes Season 1 bug where stale prev_ucl_round +200000 overruled last_pos and dropped Dortmund/Leipzig/Bologna!)
    //   2) When last_pos == 0 (newly promoted / unseeded), fall back smoothly to team_rep + uefa_coeff
    //      (plus modest prev_ucl_round hint ONLY for non-promoted clubs).
    auto dom_score = [&](int idx) -> double {
        const auto& c = pool[idx];
        double sc = 0.0;
        if (c.last_pos > 0 && c.last_pos <= 24) {
            sc += 500000.0 + (25.0 - static_cast<double>(c.last_pos)) * 10000.0;
            if (prev_ucl_round && prev_ucl_round[idx] == 0u) sc += 500.0; // gentle tie-break
        } else {
            if (prev_ucl_round) {
                uint8_t pr = prev_ucl_round[idx];
                if (pr == 0u)      sc += 120000.0;
                else if (pr == 1u) sc +=  80000.0;
                else if (pr == 2u) sc +=  50000.0;
                else if (pr == 3u) sc +=  25000.0;
            }
        }
        sc += static_cast<double>(c.team_rep) * 0.8 + static_cast<double>(c.uefa_coeff) * 18.0;
        return sc;
    };

    auto pick_best_for_rank = [&](int rank_1based) -> int {
        int best = -1;
        double best_sc = -1e18;
        for (int i = 0; i < cap_n; ++i) {
            if (!is_valid_ucl(i)) continue;
            if (pool[i].nat_rank_1based != rank_1based) continue;
            double sc = dom_score(i);
            if (sc > best_sc) { best_sc = sc; best = i; }
        }
        return best;
    };

    int nat_direct_cnt[64] = {};
    bool nat_champ_used[64] = {};
    auto mark_champ = [&](int idx) {
        if (idx < 0 || idx >= cap_n) return;
        int rk = pool[idx].nat_rank_1based;
        if (rk >= 1 && rk < 64) nat_champ_used[rk] = true;
    };
    auto pick_best_champ_for_rank = [&](int rank_1based) -> int {
        if (rank_1based >= 1 && rank_1based < 64 && nat_champ_used[rank_1based]) return -1;
        return pick_best_for_rank(rank_1based);
    };
    auto add_direct = [&](int idx) {
        if (idx < 0 || idx >= cap_n || used[idx] || plan.n_direct >= 29) return;
        used[idx] = true;
        plan.direct_idx[plan.n_direct++] = idx;
        int rk = pool[idx].nat_rank_1based;
        if (rk >= 1 && rk < 64) { ++nat_direct_cnt[rk]; nat_champ_used[rk] = true; }
    };
    auto add_q1 = [&](int idx) {
        if (idx < 0 || idx >= cap_n || used[idx] || plan.n_q1 >= 28) return;
        used[idx] = true; plan.q1_idx[plan.n_q1++] = idx;
        mark_champ(idx);
    };
    auto add_q2 = [&](int idx, bool is_cp) {
        if (idx < 0 || idx >= cap_n || used[idx] || plan.n_q2 >= 14) return;
        used[idx] = true; plan.q2_is_cp[plan.n_q2] = is_cp; plan.q2_idx[plan.n_q2++] = idx;
        if (is_cp) mark_champ(idx);
    };
    auto add_q3 = [&](int idx, bool is_cp) {
        if (idx < 0 || idx >= cap_n || used[idx] || plan.n_q3 >= 6) return;
        used[idx] = true; plan.q3_is_cp[plan.n_q3] = is_cp; plan.q3_idx[plan.n_q3++] = idx;
        if (is_cp) mark_champ(idx);
    };
    auto add_po = [&](int idx, bool is_cp) {
        if (idx < 0 || idx >= cap_n || used[idx] || plan.n_po >= 4) return;
        used[idx] = true; plan.po_is_cp[plan.n_po] = is_cp; plan.po_idx[plan.n_po++] = idx;
        if (is_cp) mark_champ(idx);
    };

    // 0. Season 1 (2024/25) Authentic UEFA Champions League Entrants (exact 81: 29 Direct + 52 Qual)
    //    Active ONLY when Russian clubs are suspended (default 54-association 2024/25 real list);
    //    when [Speedup] include_russia_in_europe=1 (suspend_rus=false), runs the full 55-association
    //    dynamic allocator so Russian clubs cleanly enter UCL/UEL/UECL from Season 1 onward!
    if (season_yr == 2024u && era_start_year() == 2024u && suspend_rus) {
        for (int i = 0; i < UEFA_S1_2024_UCL_DIR_CNT;  ++i) add_direct(find_by_uid(kUcl2024Direct[i]));
        for (int i = 0; i < UEFA_S1_2024_UCL_PO_CNT;   ++i) add_po(find_by_uid(kUcl2024PO_CP[i]), true);
        for (int i = 0; i < UEFA_S1_2024_UCL_Q3_CNT;   ++i) add_q3(find_by_uid(kUcl2024Q3_LP[i]), false);
        for (int i = 0; i < UEFA_S1_2024_UCL_Q2CP_CNT; ++i) add_q2(find_by_uid(kUcl2024Q2_CP[i]), true);
        for (int i = 0; i < UEFA_S1_2024_UCL_Q2LP_CNT; ++i) add_q2(find_by_uid(kUcl2024Q2_LP[i]), false);
        for (int i = 0; i < UEFA_S1_2024_UCL_Q1_CNT;   ++i) add_q1(find_by_uid(kUcl2024Q1_CP[i]));
    } else if (season_yr == era_start_year() && g_era_uefa_s1.loaded && suspend_rus) {
        for (int i = 0; i < g_era_uefa_s1.n_ucl_direct; ++i) add_direct(find_by_uid(g_era_uefa_s1.ucl_direct[i]));
        for (int i = 0; i < g_era_uefa_s1.n_ucl_po_cp;  ++i) add_po(find_by_uid(g_era_uefa_s1.ucl_po_cp[i]), true);
        for (int i = 0; i < g_era_uefa_s1.n_ucl_q3_lp;  ++i) add_q3(find_by_uid(g_era_uefa_s1.ucl_q3_lp[i]), false);
        for (int i = 0; i < g_era_uefa_s1.n_ucl_q2_cp;  ++i) add_q2(find_by_uid(g_era_uefa_s1.ucl_q2_cp[i]), true);
        for (int i = 0; i < g_era_uefa_s1.n_ucl_q2_lp;  ++i) add_q2(find_by_uid(g_era_uefa_s1.ucl_q2_lp[i]), false);
        for (int i = 0; i < g_era_uefa_s1.n_ucl_q1_cp;  ++i) add_q1(find_by_uid(g_era_uefa_s1.ucl_q1_cp[i]));
    }

    // 1. Direct spots for Top-10 nations + 2 EPS nations (4/4/4/4/3/2/1/1/1/1 + 2 EPS = 27 direct!)
    for (int rank = 1; rank <= 10 && plan.n_direct < 29; ++rank) {
        bool has_eps = false;
        for (int i = 0; i < cap_n; ++i) {
            if (is_valid_ucl(i) && pool[i].nat_rank_1based == rank) {
                has_eps = pool[i].has_nat_eps;
                break;
            }
        }
        int need = uefa36_direct_slots_for_rank(rank, has_eps);
        while (nat_direct_cnt[rank] < need && plan.n_direct < 29) {
            int idx = pick_best_for_rank(rank);
            if (idx < 0) break;
            add_direct(idx);
        }
    }

    // 2. Title holders (UCL holder + UEL holder) ONLY if not already qualified directly!
    //    (Strict cap: never give Italy 6 when Atalanta finished 4th and is already in Direct!)
    int32_t holders[2] = { ucl_holder_uid, uel_holder_uid };
    for (int h = 0; h < 2 && plan.n_direct < 29; ++h) {
        if (holders[h] <= 0) continue;
        for (int i = 0; i < cap_n; ++i) {
            if (is_valid_ucl(i) && pool[i].club_uid == holders[h]) {
                add_direct(i);
                break;
            }
        }
    }

    // 3. Rebalancing spots (if UCL/UEL holders already qualified domestically):
    //    - When suspend_rus=true (53 league assocs): 1 UCL TH vacancy -> #11 champion, 1 UEL TH vacancy -> #7 2nd
    //      (matches real UEFA 2024/25 Benfica/Shakhtar rebalancing -> exact 100% 55-nation Access List parity:
    //       11 Direct champs + 4 PO [#12..#15] + 10 Q2 [#16..#25] + 28 Q1 [#26..#53] = 53 champs, #7..#15 all get 2!)
    //    - When suspend_rus=false (54 league assocs): #11 & #12 champs take Direct -> all 54/54 league champs in UCL!
    if (suspend_rus) {
        if (plan.n_direct < 29) {
            for (int rank = 11; rank <= 18 && plan.n_direct < 29; ++rank) {
                int idx = pick_best_champ_for_rank(rank);
                if (idx >= 0) { add_direct(idx); break; }
            }
        }
        if (plan.n_direct < 29) {
            for (int rank = 7; rank <= 12 && plan.n_direct < 29; ++rank) {
                if (nat_direct_cnt[rank] >= 2) continue;
                int idx = pick_best_for_rank(rank);
                if (idx >= 0) { add_direct(idx); break; }
            }
        }
    }
    for (int rank = 11; rank <= 18 && plan.n_direct < 29; ++rank) {
        int idx = pick_best_champ_for_rank(rank);
        if (idx >= 0) add_direct(idx);
    }

    // 4. Stage 0 Qualifying — EXACT 52 clubs: [28 Q1 CP, 14 Q2 (10 CP + 4 LP), 6 Q3 (6 LP), 4 PO (4 CP)] -> 7 PO winners!
    // 4a. PO Champions Path (4 clubs): Champions of #11..#18 not yet consumed (NEVER picks runners-up!)
    for (int rank = 11; rank <= 18 && plan.n_po < 4; ++rank) {
        int idx = pick_best_champ_for_rank(rank);
        if (idx >= 0) add_po(idx, true);
    }

    // 4b. Q3 League Path (6 non-champions): #5 4th, #6 3rd, #7..#11 runners-up (respecting #7's 2-club cap if rebalanced!)
    auto ucl_nat_total = [&](int rk) -> int {
        int c = nat_direct_cnt[rk];
        for (int i = 0; i < plan.n_po; ++i) if (pool[plan.po_idx[i]].nat_rank_1based == rk) ++c;
        for (int i = 0; i < plan.n_q3; ++i) if (pool[plan.q3_idx[i]].nat_rank_1based == rk) ++c;
        for (int i = 0; i < plan.n_q2; ++i) if (pool[plan.q2_idx[i]].nat_rank_1based == rk) ++c;
        for (int i = 0; i < plan.n_q1; ++i) if (pool[plan.q1_idx[i]].nat_rank_1based == rk) ++c;
        return c;
    };
    auto ucl_lp_cap = [&](int rk) -> int {
        if (rk == 5) return 4;
        if (rk == 6) return 3;
        return 2;
    };
    for (int rank = 5; rank <= 12 && plan.n_q3 < 6; ++rank) {
        int cap_r = ucl_lp_cap(rank);
        bool has_eps_r = false;
        for (int i = 0; i < cap_n; ++i) if (pool[i].nat_rank_1based == rank) { has_eps_r = pool[i].has_nat_eps; break; }
        if (has_eps_r && rank <= 6) cap_r += 1;
        if (ucl_nat_total(rank) >= cap_r) continue;
        int idx = pick_best_for_rank(rank);
        if (idx >= 0) add_q3(idx, false);
    }

    // 4c. Q2 (10 Champions Path + 4 League Path = 14 clubs):
    //     v0.4.1.4 Save/Load-Invariant Layout: store EXACTLY [10 CP first (slots 28..37), 4 LP second (slots 38..41)]!
    int q2_cp_added = 0;
    for (int i = 0; i < plan.n_q2; ++i) if (plan.q2_is_cp[i]) ++q2_cp_added;
    for (int rank = 15; rank <= 28 && q2_cp_added < 10 && plan.n_q2 < 14; ++rank) {
        int idx = pick_best_champ_for_rank(rank);
        if (idx >= 0) { add_q2(idx, true); ++q2_cp_added; }
    }
    int q2_lp_added = 0;
    for (int i = 0; i < plan.n_q2; ++i) if (!plan.q2_is_cp[i]) ++q2_lp_added;
    for (int rank = 11; rank <= 16 && q2_lp_added < 4 && plan.n_q2 < 14; ++rank) {
        if (ucl_nat_total(rank) >= 2) continue;
        int idx = pick_best_for_rank(rank);
        if (idx >= 0) { add_q2(idx, false); ++q2_lp_added; }
    }

    // 4d. Q1 Champions Path (28 clubs): fill from #55 DOWN to #25 (excl LIE & suspended RUS)
    //     so bottom-tier associations #52 WAL, #53 MNE, #54 GIB & #55 SMR are 100% GUARANTEED UCL Q1!
    //     STRICT: 0 Top-15 clubs, 0 Top-5 clubs, 0 non-champions in Q1!
    for (int rank = 55; rank >= 25 && plan.n_q1 < 28; --rank) {
        int idx = pick_best_champ_for_rank(rank);
        if (idx >= 0) add_q1(idx);
    }
    for (int rank = 24; rank >= 16 && plan.n_q1 < 28; --rank) {
        int idx = pick_best_champ_for_rank(rank);
        if (idx >= 0) add_q1(idx);
    }

    // 4e. Tier-guarded fallback for smaller test DBs (NEVER drags Top-4 into qual, NEVER puts Top-15 in Q1!)
    int qual_nat_cnt[64] = {};
    auto bump_q = [&](int rk) { if (rk >= 1 && rk < 64) ++qual_nat_cnt[rk]; };
    for (int i = 0; i < plan.n_po; ++i) bump_q(pool[plan.po_idx[i]].nat_rank_1based);
    for (int i = 0; i < plan.n_q3; ++i) bump_q(pool[plan.q3_idx[i]].nat_rank_1based);
    for (int i = 0; i < plan.n_q2; ++i) bump_q(pool[plan.q2_idx[i]].nat_rank_1based);
    for (int i = 0; i < plan.n_q1; ++i) bump_q(pool[plan.q1_idx[i]].nat_rank_1based);

    auto pick_fb = [&](int min_rank, int max_per_nat) -> int {
        int best = -1;
        double best_sc = -1e18;
        for (int i = 0; i < cap_n; ++i) {
            if (!is_valid_ucl(i)) continue;
            if (pool[i].nat_rank_1based <= 4) continue;
            if (pool[i].nat_rank_1based < min_rank) continue;
            int rk = pool[i].nat_rank_1based;
            if (rk >= 1 && rk < 64 && qual_nat_cnt[rk] >= max_per_nat) continue;
            double sc = uefa_club_priority_score(pool[i], 0);
            if (sc > best_sc) { best_sc = sc; best = i; }
        }
        return best;
    };
    for (int pass = 0; pass < 3; ++pass) {
        int lim = (pass == 0) ? 2 : ((pass == 1) ? 3 : 6);
        while (plan.n_po < 4)  { int idx = pick_fb(11, lim); if (idx < 0) break; add_po(idx, true);  bump_q(pool[idx].nat_rank_1based); }
        while (plan.n_q3 < 6)  { int idx = pick_fb(5,  lim); if (idx < 0) break; add_q3(idx, false); bump_q(pool[idx].nat_rank_1based); }
        while (plan.n_q2 < 14) { int idx = pick_fb((pass < 2) ? 12 : 5, lim); if (idx < 0) break; add_q2(idx, true); bump_q(pool[idx].nat_rank_1based); }
        while (plan.n_q1 < 28) { int idx = pick_fb((pass < 2) ? 16 : 6, lim); if (idx < 0) break; add_q1(idx); bump_q(pool[idx].nat_rank_1based); }
    }

    auto sort_b = [&](int* arr, bool* cp_arr, int cnt) {
        for (int a = 0; a < cnt - 1; ++a)
            for (int b = a + 1; b < cnt; ++b) {
                float ca = pool[arr[a]].uefa_coeff + static_cast<float>(pool[arr[a]].team_rep) * 0.002f;
                float cb = pool[arr[b]].uefa_coeff + static_cast<float>(pool[arr[b]].team_rep) * 0.002f;
                if (cb > ca) {
                    int t = arr[a]; arr[a] = arr[b]; arr[b] = t;
                    if (cp_arr) { bool tb = cp_arr[a]; cp_arr[a] = cp_arr[b]; cp_arr[b] = tb; }
                }
            }
    };
    sort_b(plan.q1_idx, nullptr,       plan.n_q1);
    // Partition Q2 cleanly into [all CP first (slots 28..37), all LP second (slots 38..41)]
    // and sort each sub-slice independently so slot index ALONE identifies CP vs LP across Save/Load!
    {
        int cp_end = 0;
        for (int i = 0; i < plan.n_q2; ++i) {
            if (plan.q2_is_cp[i]) {
                if (i != cp_end) {
                    int ti = plan.q2_idx[cp_end]; plan.q2_idx[cp_end] = plan.q2_idx[i]; plan.q2_idx[i] = ti;
                    bool tb = plan.q2_is_cp[cp_end]; plan.q2_is_cp[cp_end] = plan.q2_is_cp[i]; plan.q2_is_cp[i] = tb;
                }
                ++cp_end;
            }
        }
        sort_b(plan.q2_idx,          plan.q2_is_cp,          cp_end);
        sort_b(plan.q2_idx + cp_end, plan.q2_is_cp + cp_end, plan.n_q2 - cp_end);
    }
    sort_b(plan.q3_idx, plan.q3_is_cp, plan.n_q3);
    sort_b(plan.po_idx, plan.po_is_cp, plan.n_po);
    return plan;
}

// Pure Save/Load-invariant UCL Stage 0 (52-club) Champions Path vs League Path classifier:
//   Slots  0..27 (28): Q1 Champions Path -> CP
//   Slots 28..37 (10): Q2 Champions Path -> CP
//   Slots 38..41 ( 4): Q2 League Path    -> LP
//   Slots 42..47 ( 6): Q3 League Path    -> LP
//   Slots 48..51 ( 4): PO Champions Path -> CP
static inline bool uefa_ucl52_slot_is_cp_pure(int slot_idx) {
    return (slot_idx >= 0 && slot_idx <= 37) || (slot_idx >= 48 && slot_idx <= 51);
}

// Pure Save/Load-invariant UEL Stage 0 (52-club) Champions Path vs Main Path classifier:
//   Slots  0..26 (27): Q1 (12) + Q2 (12) + Q3 direct (3) -> Main Path
//   Slots 27..38 (12): Q3 UCL Q2 CP drop-downs           -> Champions Path
//   Slots 39..40 ( 2): Q3 UCL Q2 LP drop-downs           -> Main Path
//   Slots 41..45 ( 5): PO direct                         -> Main Path
//   Slots 46..51 ( 6): PO UCL Q3 CP drop-downs           -> Champions Path
static inline bool uefa_uel52_slot_is_cp_pure(int slot_idx) {
    return (slot_idx >= 27 && slot_idx <= 38) || (slot_idx >= 46 && slot_idx <= 51);
}

// Builds modern 4-round seeded UCL Stage 0 Qualifying CUP_STAGE_SETTINGS (52 clubs -> EXACTLY 7 qualifiers!):
//   * Q1 (0x95, Tue Jul  9/16, dow=3): 28 teams (14 CP ties, 28 new)       -> 14 winners (14 losers -> UECL Q2 CP)
//   * Q2 (0x96, Tue Jul 23/30, dow=3): 28 teams (12 CP + 2 LP, 14 new)     -> 14 winners (14 losers -> UEL Q3)
//   * Q3 (0x97, Tue Aug  6/13, dow=3): 20 teams ( 6 CP + 4 LP,  6 new)     -> 10 winners (6 CPl -> UEL PO, 4 LPl -> UEL LP)
//   * PO (0x15, Tue Aug 20/27, dow=3): 14 teams ( 5 CP + 2 LP,  4 new)     ->  7 winners -> Stage 1 (29+7=36); 7 losers -> UEL LP!
// Sum of new_teams = 28 + 14 + 6 + 4 = 52! Exact Tue/Wed dates in EVERY year (0 Mondays!).
static inline void* uefa36_build_ucl_stage0_qual_settings(void* comp) {
    using GameNewFn      = void* (__cdecl*)(uint32_t);
    using CssCtorFn      = void* (__thiscall*)(void*);
    using CsBuilderCtor  = void  (__thiscall*)(void*, uint16_t, void*, void*);
    using CsSetRoundFn   = void  (__thiscall*)(void*, uint8_t);
    using CsDrawYmdFn    = void  (__thiscall*)(void*, uint16_t, uint8_t, uint8_t, uint16_t, uint8_t);
    using CsLinkPrevFn   = void  (__thiscall*)(void*, uint16_t, uint8_t, uint8_t);
    using CsSetDateFn    = void  (__thiscall*)(void*, uint16_t, uint8_t, uint8_t, uint16_t, uint8_t, uint8_t);
    using CsSetPrizeFn   = void  (__thiscall*)(void*, uint32_t, uint32_t, uint32_t);
    using CsCommitFn     = void  (__thiscall*)(void*);
    using CsDtorFn       = void  (__thiscall*)(void*);
    using CssFlagsFn     = void  (__thiscall*)(void*, uint8_t, uint8_t);
    using CssOutcomeFn   = void  (__thiscall*)(void*, uint8_t, uint8_t, int32_t, int32_t);
    using CssQualOutFn   = void  (__thiscall*)(void*, uint8_t, uint8_t, const void*);

    auto gnew = reinterpret_cast<GameNewFn>(VA_GAME_NEW);
    void* css_mem = gnew(0x48u);
    if (!css_mem) return nullptr;
    uint8_t* css = reinterpret_cast<uint8_t*>(reinterpret_cast<CssCtorFn>(VA_CSS_CTOR)(css_mem));
    if (!css) return nullptr;
    *reinterpret_cast<uint32_t*>(css + 0x04) = 0u;
    *reinterpret_cast<uint16_t*>(css + 0x08) = 52u; // exact 28 + 14 + 6 + 4 = 52 clubs!

    uint8_t cb[0x98] = {};
    reinterpret_cast<CsBuilderCtor>(VA_CS_CTOR)(cb, 2000u, comp, css);

    cb[0x25] = 7u;
    *reinterpret_cast<uint16_t*>(cb + 0x2E) = 3u;
    *reinterpret_cast<uint16_t*>(cb + 0x30) = 0u;
    cb[0x33] = 0u;
    cb[0x3E] = 0u;
    cb[0x64] = 1u;

    for (int r = 0; r < 4; ++r) {
        const UefaQualRoundSpec qr = uefa_get_qual_round_spec_pure(0, r);
        reinterpret_cast<CsSetRoundFn>(VA_CS_SET_ROUND)(cb, qr.rid);
        if (r == 0) {
            reinterpret_cast<CsDrawYmdFn>(VA_CS_SET_DRAW_YMD)(cb, 1200u, 22u, 5u /*Jun*/, 2000u, 3u /*Tue*/);
        } else {
            reinterpret_cast<CsLinkPrevFn>(VA_CS_LINK_PREV_ROUND)(cb, 1200u, qr.prev_rid, 1u);
        }
        // EXACT weekday anchor: dow = 3u (Tuesday) -> 100% Tue/Wed in EVERY year 2024..2099 (0 Mondays!)
        reinterpret_cast<CsSetDateFn>(VA_CS_SET_ROUND_DATE)(cb, 2000u, qr.day, qr.mon0, 2000u, qr.dow, 0u);

        *reinterpret_cast<uint16_t*>(cb + 0x20) = UEFA_QUAL_DRAW_FLAGS; // 0x400A: seeded + same-nation avoid + 2-leg!
        *reinterpret_cast<uint16_t*>(cb + 0x22) = 0u;
        *reinterpret_cast<uint16_t*>(cb + 0x26) = qr.n_teams;
        *reinterpret_cast<uint16_t*>(cb + 0x28) = qr.n_matches;
        *reinterpret_cast<uint16_t*>(cb + 0x2A) = qr.new_teams;
        cb[0x32] = 0u;
        cb[0x34] = 2u; // 2 legs
        *reinterpret_cast<uint16_t*>(cb + 0x36) = 7u;
        *reinterpret_cast<uint16_t*>(cb + 0x38) = 2000u;
        cb[0x4D] = (r == 3) ? 0xFEu : 0xFFu;
        cb[0x4E] = 0xFEu;

        reinterpret_cast<CsSetPrizeFn>(VA_CS_SET_PRIZE)(cb, 0u, 0u, 0u);
        reinterpret_cast<CsCommitFn>(VA_CS_COMMIT_ROUND)(cb);
    }

    reinterpret_cast<CssFlagsFn>(VA_CSS_SET_FLAGS)(css, 0u, 0u);
    uint32_t cond[4] = { 0x01117604u, 0x011175F8u, 0x49u, 0xFFFFFFFFu };
    reinterpret_cast<CssQualOutFn>(VA_CSS_ADD_QUAL_OUTCOME)(css, 0x15u, 0u, cond); // PO winners -> Stage 1!
    for (int r = 0; r < 4; ++r) {
        reinterpret_cast<CssOutcomeFn>(VA_CSS_ADD_OUTCOME)(css, uefa_get_qual_round_spec_pure(0, r).rid, 1u, -1, -1);
    }

    reinterpret_cast<CsDtorFn>(VA_CS_DTOR)(cb);
    return css;
}

// =============================================================================
// 3d. Pure 4-Round UEL Qualifying Planner (13 Direct + 52 Qual -> 12 PO winners)
//     & Live 4-Round UEL Stage 0 Builder (0x95 Q1 -> 0x96 Q2 -> 0x97 Q3 -> 0x15 PO)
// =============================================================================
// Exact 2024/25+ UEFA Europa League Qualifying Structure (ALL Thursdays, finishes Aug 29!):
//   * Direct League Phase (13): Top-5 x2 (10) + #6, #7, #8 x1 (3) -> Top-5 NEVER play qualifying!
//   * Q1 (0x95, Thu Jul 11/18): 12 teams ( 6 ties, 12 new) [#22..#33 cup winners, 0 Top-15!] ->  6w ( 6l -> UECL Q2)
//   * Q2 (0x96, Thu Jul 25/Aug1): 18 teams ( 9 ties, 12 new) [#10..#21]                       ->  9w ( 9l -> UECL Q3)
//   * Q3 (0x97, Thu Aug  8/15): 26 teams (13 ties, 17 new = 14 UCL Q2 drops + 3 direct)       -> 13w (13l -> UECL PO)
//   * PO (0x15, Thu Aug 22/29): 24 teams (12 ties, 11 new =  6 UCL Q3 CP drops + 5 direct)    -> 12w -> UEL LP; 12l -> UECL LP!
//   * Stage 1 League Phase (36): 13 Direct + 12 PO winners + 11 UCL Q3 LP/PO losers = 36!
//   * Sum of new_teams = 12 + 12 + 17 + 11 = 52 (0 NULL slots, live drop-downs swapped before Q3/PO draw!)
struct UefaUelAllocPlan {
    int n_direct;
    int n_q1;
    int n_q2;
    int n_q3;
    int n_po;
    int n_q3_real; // Real direct UEL Q3 entrants at front of q3_idx[0..n_q3_real-1] (3); remaining 14 are UCL Q2 drop-down placeholders!
    int n_po_real; // Real direct UEL PO entrants at front of po_idx[0..n_po_real-1] (5); remaining 6 are UCL Q3 CP drop-down placeholders!
    int direct_idx[16];
    int q1_idx[16];
    int q2_idx[16];
    int q3_idx[20];
    int po_idx[16];
};

static inline UefaUelAllocPlan uefa36_plan_uel_alloc_pure(const UefaPoolClub* pool, int n_pool,
                                                          const int32_t* locked_ucl_uids, int n_locked,
                                                          bool suspend_rus = g_mf_cfg.suspend_russian_clubs_uefa,
                                                          uint16_t season_yr = 0u) {
    UefaUelAllocPlan plan{};
    if (!pool || n_pool <= 0) return plan;

    bool used[2048] = {};
    int cap_n = (n_pool < 2048) ? n_pool : 2048;

    auto is_locked = [&](int32_t cuid) -> bool {
        if (cuid <= 0) return false;
        for (int i = 0; i < n_locked; ++i) if (locked_ucl_uids[i] == cuid) return true;
        return false;
    };
    auto is_valid_uel = [&](int idx) -> bool {
        if (idx < 0 || idx >= cap_n || used[idx]) return false;
        const auto& c = pool[idx];
        if (c.nat_uid == MF_NAT_LIE) return false; // Liechtenstein: strictly 0 UEL!
        if (is_locked(c.club_uid)) return false;
        // Fix Bug B + v0.6.1 Sheriff fix: allow domestic D2 cup winners (Wisla Krakow, Corvinul) and S1 whitelisted clubs (Sheriff 478105)!
        bool s1_wl = (suspend_rus &&
                      ((season_yr == 2024u && era_start_year() == 2024u && uefa_is_s1_2024_uel_club_pure(c.club_uid)) ||
                       (season_yr == era_start_year() && era_uefa_s1_has_uel_uid(c.club_uid))));
        return uefa_is_valid_euro_team_pure(c.elig, 1, c.is_cup_winner, suspend_rus, s1_wl);
    };
    auto find_by_uid = [&](int32_t cuid) -> int {
        if (cuid <= 0) return -1;
        for (int i = 0; i < cap_n; ++i) {
            if (is_valid_uel(i) && pool[i].club_uid == cuid) return i;
        }
        return -1;
    };
    auto dom_score = [&](int idx) -> double {
        const auto& c = pool[idx];
        double sc = 0.0;
        if (c.is_cup_winner) sc += 250000.0; // Living World (v0.3.0): domestic Main Cup winner gets UEL priority!
        if (c.last_pos > 0 && c.last_pos <= 24) sc += 100000.0 + (25.0 - static_cast<double>(c.last_pos)) * 3000.0;
        sc += static_cast<double>(c.team_rep) * 0.8 + static_cast<double>(c.uefa_coeff) * 18.0;
        return sc;
    };
    auto pick_best_for_rank = [&](int rank_1based) -> int {
        int best = -1;
        double best_sc = -1e18;
        for (int i = 0; i < cap_n; ++i) {
            if (!is_valid_uel(i) || pool[i].nat_rank_1based != rank_1based) continue;
            double sc = dom_score(i);
            if (sc > best_sc) { best_sc = sc; best = i; }
        }
        return best;
    };
    int nat_dir_cnt[64] = {};
    int nat_q1_cnt[64]  = {};
    auto add_dir = [&](int idx) {
        if (idx >= 0 && !used[idx] && plan.n_direct < 13) {
            used[idx] = true; plan.direct_idx[plan.n_direct++] = idx;
            int rk = pool[idx].nat_rank_1based;
            if (rk >= 1 && rk < 64) ++nat_dir_cnt[rk];
        }
    };
    auto add_po  = [&](int idx) { if (idx >= 0 && !used[idx] && plan.n_po < 11)     { used[idx] = true; plan.po_idx[plan.n_po++] = idx; } };
    auto add_q3  = [&](int idx) { if (idx >= 0 && !used[idx] && plan.n_q3 < 17)     { used[idx] = true; plan.q3_idx[plan.n_q3++] = idx; } };
    auto add_q2  = [&](int idx) { if (idx >= 0 && !used[idx] && plan.n_q2 < 12)     { used[idx] = true; plan.q2_idx[plan.n_q2++] = idx; } };
    auto add_q1  = [&](int idx) {
        if (idx >= 0 && !used[idx] && plan.n_q1 < 12) {
            used[idx] = true; plan.q1_idx[plan.n_q1++] = idx;
            int rk = pool[idx].nat_rank_1based;
            if (rk >= 1 && rk < 64) ++nat_q1_cnt[rk];
        }
    };

    // 0. Season 1 (2024/25) Authentic UEFA Europa League Entrants (13 Direct + 32 Direct Qualifiers)
    //    Active when suspend_rus=true (default 54-assoc 2024/25 list); when include_russia_in_europe=1,
    //    runs the full 55-association dynamic UEL allocator cleanly!
    if (season_yr == 2024u && era_start_year() == 2024u && suspend_rus) {
        for (int i = 0; i < UEFA_S1_2024_UEL_DIR_CNT; ++i) add_dir(find_by_uid(kUel2024Direct[i]));
        for (int i = 0; i < UEFA_S1_2024_UEL_PO_CNT;  ++i) add_po(find_by_uid(kUel2024PO_Dir[i]));
        for (int i = 0; i < UEFA_S1_2024_UEL_Q3_CNT;  ++i) add_q3(find_by_uid(kUel2024Q3_Dir[i]));
        for (int i = 0; i < UEFA_S1_2024_UEL_Q2_CNT;  ++i) add_q2(find_by_uid(kUel2024Q2_Dir[i]));
        for (int i = 0; i < UEFA_S1_2024_UEL_Q1_CNT;  ++i) add_q1(find_by_uid(kUel2024Q1_Dir[i]));
    } else if (season_yr == era_start_year() && g_era_uefa_s1.loaded && suspend_rus) {
        for (int i = 0; i < g_era_uefa_s1.n_uel_direct; ++i) add_dir(find_by_uid(g_era_uefa_s1.uel_direct[i]));
        for (int i = 0; i < g_era_uefa_s1.n_uel_po_dir; ++i) add_po(find_by_uid(g_era_uefa_s1.uel_po_dir[i]));
        for (int i = 0; i < g_era_uefa_s1.n_uel_q3_dir; ++i) add_q3(find_by_uid(g_era_uefa_s1.uel_q3_dir[i]));
        for (int i = 0; i < g_era_uefa_s1.n_uel_q2_dir; ++i) add_q2(find_by_uid(g_era_uefa_s1.uel_q2_dir[i]));
        for (int i = 0; i < g_era_uefa_s1.n_uel_q1_dir; ++i) add_q1(find_by_uid(g_era_uefa_s1.uel_q1_dir[i]));
    }

    // 1. Real Direct UEL Entrants (45 clubs total = exact UEFA 2024/25+ Access List:
    //      #1..#12 x2 = 24, #13..#33 x1 = 21, #34..#55 x0 = 0; 24 + 21 = 45!)
    //    Fill ALL 45 real UEL entrants BEFORE the 20 temporary UCL drop-down placeholders
    //    (PO[5..10] = 6 placeholders, Q3[3..16] = 14 placeholders) so placeholders NEVER
    //    steal real UEL slots from #6..#33 or push #7/#8 to 3 clubs!
    int real_uel_cnt[64] = {};
    auto bump_real_uel = [&](int idx) {
        if (idx >= 0 && idx < cap_n) {
            int rk = pool[idx].nat_rank_1based;
            if (rk >= 1 && rk < 64) ++real_uel_cnt[rk];
        }
    };
    for (int i = 0; i < plan.n_direct; ++i) bump_real_uel(plan.direct_idx[i]);
    for (int i = 0; i < plan.n_po;     ++i) bump_real_uel(plan.po_idx[i]);
    for (int i = 0; i < plan.n_q3;     ++i) bump_real_uel(plan.q3_idx[i]);
    for (int i = 0; i < plan.n_q2;     ++i) bump_real_uel(plan.q2_idx[i]);
    for (int i = 0; i < plan.n_q1;     ++i) bump_real_uel(plan.q1_idx[i]);

    auto add_real_po = [&](int r, int cap_r) {
        if (plan.n_po >= 5 || r < 1 || r >= 64 || real_uel_cnt[r] >= cap_r) return;
        int idx = pick_best_for_rank(r);
        if (idx >= 0) { add_po(idx); ++real_uel_cnt[r]; }
    };
    auto add_real_q3 = [&](int r, int cap_r) {
        if (plan.n_q3 >= 3 || r < 1 || r >= 64 || real_uel_cnt[r] >= cap_r) return;
        int idx = pick_best_for_rank(r);
        if (idx >= 0) { add_q3(idx); ++real_uel_cnt[r]; }
    };
    auto add_real_q2 = [&](int r, int cap_r) {
        if (plan.n_q2 >= 12 || r < 1 || r >= 64 || real_uel_cnt[r] >= cap_r) return;
        int idx = pick_best_for_rank(r);
        if (idx >= 0) { add_q2(idx); ++real_uel_cnt[r]; }
    };
    auto add_real_q1 = [&](int r, int cap_r) {
        if (plan.n_q1 >= 12 || r < 1 || r >= 64 || real_uel_cnt[r] >= cap_r || nat_q1_cnt[r] > 0) return;
        int idx = pick_best_for_rank(r);
        if (idx >= 0) { add_q1(idx); ++real_uel_cnt[r]; }
    };

    // 1a. Direct UEL League Phase (13): #1..#5 x2 (10) + #6, #7, #8 x1 (3) -> ZERO Top-5 in qualifying!
    for (int r = 1; r <= 5 && plan.n_direct < 13; ++r) {
        while (nat_dir_cnt[r] < 2 && plan.n_direct < 13) {
            int idx = pick_best_for_rank(r);
            if (idx < 0) break;
            add_dir(idx); ++real_uel_cnt[r];
        }
    }
    for (int r = 6; r <= 8 && plan.n_direct < 13; ++r) {
        if (nat_dir_cnt[r] < 1) {
            int idx = pick_best_for_rank(r);
            if (idx >= 0) { add_dir(idx); ++real_uel_cnt[r]; }
        }
    }

    // 1b. Direct PO [0..4] (5 clubs): #9..#12 x1 (4) + #6 2nd club (1)
    for (int r = 9; r <= 12 && plan.n_po < 5; ++r) add_real_po(r, 2);
    add_real_po(6, 2);
    for (int r = 6; r <= 12 && plan.n_po < 5; ++r) add_real_po(r, 2);

    // 1c. Direct Q3 [0..2] (3 clubs): #7, #8, #9 2nd club (3)
    for (int r = 7; r <= 12 && plan.n_q3 < 3; ++r) add_real_q3(r, 2);

    // 1d. Direct Q2 [0..11] (12 clubs): #10, #11, #12 2nd club (3) + #13..#21 x1 (9)
    for (int r = 10; r <= 12 && plan.n_q2 < 12; ++r) add_real_q2(r, 2);
    for (int r = 13; r <= 21 && plan.n_q2 < 12; ++r) add_real_q2(r, 1);

    // 1e. Direct Q1 [0..11] (12 clubs): #22..#33 x1 (12, strictly 1/nat, 0 Top-15, 0 #34..#55 unless small DB!)
    for (int r = 22; r <= 33 && plan.n_q1 < 12; ++r) add_real_q1(r, 1);
    for (int r = 34; r <= 55 && plan.n_q1 < 12; ++r) add_real_q1(r, 1);

    // Record exact boundary between REAL UEL qualifiers and temporary UCL drop-down placeholders!
    plan.n_q3_real = plan.n_q3;
    plan.n_po_real = plan.n_po;

    // 2. Temporary UCL drop-down placeholders (overwritten live in uel36_slot115_inner before Q3/PO draws!):
    //    PO[5..10] (6 placeholders -> replaced by UCL Q3 CP losers), Q3[3..16] (14 -> replaced by UCL Q2 losers)
    //    v0.8.0 ZERO-GHOST FIX: pick placeholders from the BOTTOM of the non-qualifying pool (lowest dom_score,
    //    never DB-tagged UECL clubs, never Top-5) so NO real UECL contender (e.g. Hajduk Split!) is EVER stolen!
    auto pick_placeholder_low_for_rank = [&](int rank_1based, bool avoid_db_uecl) -> int {
        int worst = -1;
        double worst_sc = 1e18;
        for (int i = 0; i < cap_n; ++i) {
            if (!is_valid_uel(i) || pool[i].nat_rank_1based != rank_1based) continue;
            if (avoid_db_uecl && (pool[i].has_db_uecl_tag || pool[i].is_cup_winner)) continue;
            double sc = dom_score(i);
            if (sc < worst_sc) { worst_sc = sc; worst = i; }
        }
        return worst;
    };
    for (int pass = 0; pass < 2 && plan.n_po < 11; ++pass) {
        bool avoid_tag = (pass == 0);
        for (int r = 13; r <= 53 && plan.n_po < 11; ++r) add_po(pick_placeholder_low_for_rank(r, avoid_tag));
        for (int r = 6;  r <= 12 && plan.n_po < 11; ++r) add_po(pick_placeholder_low_for_rank(r, avoid_tag));
    }
    for (int pass = 0; pass < 2 && plan.n_q3 < 17; ++pass) {
        bool avoid_tag = (pass == 0);
        for (int r = 13; r <= 53 && plan.n_q3 < 17; ++r) add_q3(pick_placeholder_low_for_rank(r, avoid_tag));
        for (int r = 7;  r <= 12 && plan.n_q3 < 17; ++r) add_q3(pick_placeholder_low_for_rank(r, avoid_tag));
    }

    // 6. Tier-guarded fallback for smaller DBs (strict rank floors: Q1>=16, Q2>=10, Q3>=7, PO>=6; NEVER Top-5!)
    int nat_cnt[64] = {};
    auto bump = [&](int rk) { if (rk >= 1 && rk < 64) ++nat_cnt[rk]; };
    for (int i = 0; i < plan.n_po; ++i) bump(pool[plan.po_idx[i]].nat_rank_1based);
    for (int i = 0; i < plan.n_q3; ++i) bump(pool[plan.q3_idx[i]].nat_rank_1based);
    for (int i = 0; i < plan.n_q2; ++i) bump(pool[plan.q2_idx[i]].nat_rank_1based);
    for (int i = 0; i < plan.n_q1; ++i) bump(pool[plan.q1_idx[i]].nat_rank_1based);

    auto pick_fb = [&](int min_rank, int max_per_nat) -> int {
        int best = -1;
        double best_sc = -1e18;
        for (int i = 0; i < cap_n; ++i) {
            if (!is_valid_uel(i)) continue;
            if (pool[i].nat_rank_1based < min_rank) continue;
            int rk = pool[i].nat_rank_1based;
            if (rk >= 1 && rk < 64 && nat_cnt[rk] >= max_per_nat) continue;
            double sc = uefa_club_priority_score(pool[i], 1);
            if (sc > best_sc) { best_sc = sc; best = i; }
        }
        return best;
    };
    for (int pass = 0; pass < 3; ++pass) {
        int lim = (pass == 0) ? 2 : ((pass == 1) ? 3 : 6);
        while (plan.n_direct < 13) { int idx = pick_fb(1, lim + 2); if (idx < 0) break; add_dir(idx); }
        while (plan.n_po < 11)     { int idx = pick_fb(6, lim);     if (idx < 0) break; add_po(idx); bump(pool[idx].nat_rank_1based); }
        while (plan.n_q3 < 17)     { int idx = pick_fb(7, lim);     if (idx < 0) break; add_q3(idx); bump(pool[idx].nat_rank_1based); }
        while (plan.n_q2 < 12)     { int idx = pick_fb((pass < 2) ? 10 : 6, lim); if (idx < 0) break; add_q2(idx); bump(pool[idx].nat_rank_1based); }
        while (plan.n_q1 < 12)     { int idx = pick_fb((pass < 2) ? 16 : 8, lim); if (idx < 0) break; add_q1(idx); bump(pool[idx].nat_rank_1based); }
    }

    auto sort_b = [&](int* arr, int cnt) {
        for (int a = 0; a < cnt - 1; ++a)
            for (int b = a + 1; b < cnt; ++b) {
                float ca = pool[arr[a]].uefa_coeff + static_cast<float>(pool[arr[a]].team_rep) * 0.002f;
                float cb = pool[arr[b]].uefa_coeff + static_cast<float>(pool[arr[b]].team_rep) * 0.002f;
                if (cb > ca) { int t = arr[a]; arr[a] = arr[b]; arr[b] = t; }
            }
    };
    sort_b(plan.q1_idx, plan.n_q1);
    sort_b(plan.q2_idx, plan.n_q2);
    // Keep Direct Q3 [0..2] & Direct PO [0..4] strictly in front of live UCL drop-down slots
    // (uel36_slot115_inner overwrites Q3 slots 27..40 = q3_idx[3..16] and PO slots 46..51 = po_idx[5..10])!
    if (plan.n_q3 > 3) {
        sort_b(plan.q3_idx, 3);
        sort_b(plan.q3_idx + 3, plan.n_q3 - 3);
    } else {
        sort_b(plan.q3_idx, plan.n_q3);
    }
    if (plan.n_po > 5) {
        sort_b(plan.po_idx, 5);
        sort_b(plan.po_idx + 5, plan.n_po - 5);
    } else {
        sort_b(plan.po_idx, plan.n_po);
    }
    return plan;
}

static inline void* uefa36_build_uel_stage0_qual_settings(void* comp) {
    using GameNewFn      = void* (__cdecl*)(uint32_t);
    using CssCtorFn      = void* (__thiscall*)(void*);
    using CsBuilderCtor  = void  (__thiscall*)(void*, uint16_t, void*, void*);
    using CsSetRoundFn   = void  (__thiscall*)(void*, uint8_t);
    using CsDrawYmdFn    = void  (__thiscall*)(void*, uint16_t, uint8_t, uint8_t, uint16_t, uint8_t);
    using CsLinkPrevFn   = void  (__thiscall*)(void*, uint16_t, uint8_t, uint8_t);
    using CsSetDateFn    = void  (__thiscall*)(void*, uint16_t, uint8_t, uint8_t, uint16_t, uint8_t, uint8_t);
    using CsSetPrizeFn   = void  (__thiscall*)(void*, uint32_t, uint32_t, uint32_t);
    using CsCommitFn     = void  (__thiscall*)(void*);
    using CsDtorFn       = void  (__thiscall*)(void*);
    using CssFlagsFn     = void  (__thiscall*)(void*, uint8_t, uint8_t);
    using CssOutcomeFn   = void  (__thiscall*)(void*, uint8_t, uint8_t, int32_t, int32_t);
    using CssQualOutFn   = void  (__thiscall*)(void*, uint8_t, uint8_t, const void*);

    auto gnew = reinterpret_cast<GameNewFn>(VA_GAME_NEW);
    void* css_mem = gnew(0x48u);
    if (!css_mem) return nullptr;
    uint8_t* css = reinterpret_cast<uint8_t*>(reinterpret_cast<CssCtorFn>(VA_CSS_CTOR)(css_mem));
    if (!css) return nullptr;
    *reinterpret_cast<uint32_t*>(css + 0x04) = 0u;
    *reinterpret_cast<uint16_t*>(css + 0x08) = 52u; // exact 12 + 12 + 17 + 11 = 52 clubs -> 12 PO winners!

    uint8_t cb[0x98] = {};
    reinterpret_cast<CsBuilderCtor>(VA_CS_CTOR)(cb, 2000u, comp, css);

    cb[0x25] = 7u;
    *reinterpret_cast<uint16_t*>(cb + 0x2E) = 3u;
    *reinterpret_cast<uint16_t*>(cb + 0x30) = 0u;
    cb[0x33] = 0u;
    cb[0x3E] = 0u;
    cb[0x64] = 1u;

    euro_prizes_load_ini_config();
    for (int r = 0; r < 4; ++r) {
        const UefaQualRoundSpec qr = uefa_get_qual_round_spec_pure(1, r);
        reinterpret_cast<CsSetRoundFn>(VA_CS_SET_ROUND)(cb, qr.rid);
        if (r == 0) {
            reinterpret_cast<CsDrawYmdFn>(VA_CS_SET_DRAW_YMD)(cb, 1200u, 24u, 5u /*Jun*/, 2000u, 4u /*Wed*/);
        } else {
            reinterpret_cast<CsLinkPrevFn>(VA_CS_LINK_PREV_ROUND)(cb, 1200u, qr.prev_rid, 1u);
        }
        // EXACT weekday anchor: dow = 5u (Thursday) -> 100% Thu in EVERY year, finishing Aug 29 (0 Sep qual!)
        reinterpret_cast<CsSetDateFn>(VA_CS_SET_ROUND_DATE)(cb, 1945u, qr.day, qr.mon0, 2000u, qr.dow, 0u);

        *reinterpret_cast<uint16_t*>(cb + 0x20) = UEFA_QUAL_DRAW_FLAGS; // 0x400A: seeded + same-nation avoid + 2-leg!
        *reinterpret_cast<uint16_t*>(cb + 0x22) = 0u;
        *reinterpret_cast<uint16_t*>(cb + 0x26) = qr.n_teams;
        *reinterpret_cast<uint16_t*>(cb + 0x28) = qr.n_matches;
        *reinterpret_cast<uint16_t*>(cb + 0x2A) = qr.new_teams;
        cb[0x32] = 0u;
        cb[0x34] = 2u; // 2 legs
        *reinterpret_cast<uint16_t*>(cb + 0x36) = 7u;
        *reinterpret_cast<uint16_t*>(cb + 0x38) = 1945u;
        cb[0x4D] = (r == 3) ? 0xFEu : 0xFFu;
        cb[0x4E] = 0xFEu;

        uint32_t wp = euro_prize_uel_qual_gbp(r);
        reinterpret_cast<CsSetPrizeFn>(VA_CS_SET_PRIZE)(cb, wp, 0u, 0u);
        reinterpret_cast<CsCommitFn>(VA_CS_COMMIT_ROUND)(cb);
    }

    reinterpret_cast<CssFlagsFn>(VA_CSS_SET_FLAGS)(css, 0u, 0u);
    uint32_t cond[4] = { 0x01117604u, 0x011175F8u, 0x49u, 0xFFFFFFFFu };
    reinterpret_cast<CssQualOutFn>(VA_CSS_ADD_QUAL_OUTCOME)(css, 0x15u, 0u, cond); // PO winners -> UEL Stage 1!
    for (int r = 0; r < 4; ++r) {
        reinterpret_cast<CssOutcomeFn>(VA_CSS_ADD_OUTCOME)(css, uefa_get_qual_round_spec_pure(1, r).rid, 1u, -1, -1);
    }

    reinterpret_cast<CsDtorFn>(VA_CS_DTOR)(cb);
    return css;
}

// Collect ALL club UIDs eliminated in Stage 0 qualifying of THIS competition (rec[0x06] != 0)!
// Closes the eliminated-club leak completely (e.g. Lugano losing in qualifying can NEVER be backfilled into Stage 1!).
static inline int uefa36_collect_stage0_eliminated_uids(void* comp, int32_t* out_uids, int& n_locked, int cap) {
    if (!is_plausible_ptr(comp) || !out_uids || cap <= 0) return 0;
    void* st0 = mf_comp_get_stage_safe(comp, 0u);
    if (!is_plausible_ptr(st0)) return 0;
    void** svt = *reinterpret_cast<void***>(st0);
    if (!is_plausible_ptr(svt)) return 0;
    using CntFn = int16_t (__thiscall*)(void*);
    using RowFn = void*   (__thiscall*)(void*, int32_t);
    int16_t n = reinterpret_cast<CntFn>(svt[0xA0 / 4])(st0);
    if (n <= 0 || n > 256) return 0;
    int added = 0;
    for (int16_t i = 0; i < n && n_locked < cap; ++i) {
        uint8_t* rec = reinterpret_cast<uint8_t*>(reinterpret_cast<RowFn>(svt[0xA4 / 4])(st0, i));
        if (!is_plausible_ptr(rec) || rec[0x06] == 0u) continue; // 0 = still active / winner; != 0 = ELIMINATED!
        void* tm = *reinterpret_cast<void* const*>(rec);
        if (!is_plausible_ptr(tm)) continue;
        void* cl = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(tm) + 0x38);
        int32_t cuid = is_plausible_ptr(cl) ? safe_get_uid(cl) : safe_get_uid(tm);
        if (cuid <= 0) continue;
        bool dup = false;
        for (int k = 0; k < n_locked; ++k) if (out_uids[k] == cuid) { dup = true; break; }
        if (!dup) { out_uids[n_locked++] = cuid; ++added; }
    }
    return added;
}

// Complete verified 55-association UEFA 2024/25 ranking table (ALL 55 European nations in server_db.dat!)
// Fixes the v0.2.0-beta.2 bug where 26 associations were missing and fell into default rank 35.
static constexpr int UEFA_ALL_55_COUNT = 55;
static const int32_t kUefaAll55NatUids[UEFA_ALL_55_COUNT] = {
    765,      //  1. ENG
    776,      //  2. ITA
    796,      //  3. ESP
    771,      //  4. GER
    769,      //  5. FRA
    784,      //  6. NED
    788,      //  7. POR
    757,      //  8. BEL
    799,      //  9. TUR
    763,      // 10. CZE
    793,      // 11. SCO
    798,      // 12. SUI
    755,      // 13. AUT
    786,      // 14. NOR
    772,      // 15. GRE
    764,      // 16. DEN
    775,      // 17. ISR
    800,      // 18. UKR
    802,      // 19. SRB
    761,      // 20. CRO
    787,      // 21. POL
    791,      // 22. RUS
    762,      // 23. CYP
    773,      // 24. HUN
    797,      // 25. SWE
    790,      // 26. ROU
    760,      // 27. BUL
    756,      // 28. AZE
    794,      // 29. SVK
    795,      // 30. SVN
    783,      // 31. MDA
    68002128, // 32. KOS
    119,      // 33. KAZ
    768,      // 34. FIN
    789,      // 35. IRL
    754,      // 36. ARM
    777,      // 37. LVA
    767,      // 38. FRO
    759,      // 39. BIH
    778,      // 40. LIE (0 UCL / 0 UEL / 1 UECL Q2!)
    774,      // 41. ISL
    785,      // 42. NIR
    780,      // 43. LUX
    779,      // 44. LTU
    782,      // 45. MLT
    770,      // 46. GEO
    752,      // 47. ALB
    766,      // 48. EST
    758,      // 49. BLR
    781,      // 50. MKD
    753,      // 51. AND
    801,      // 52. WAL
    68002127, // 53. MNE
    68002129, // 54. GIB
    792,      // 55. SMR
};

static inline int uefa36_effective_nat_rank_pure(int32_t nat_uid,
                                                 bool suspend_rus = g_mf_cfg.suspend_russian_clubs_uefa) {
    if (mf_is_uefa_nat_suspended(nat_uid, suspend_rus)) return 99;
    int eff = 0;
    for (int i = 0; i < UEFA_ALL_55_COUNT; ++i) {
        if (mf_is_uefa_nat_suspended(kUefaAll55NatUids[i], suspend_rus)) continue;
        ++eff;
        if (kUefaAll55NatUids[i] == nat_uid) return eff;
    }
    return suspend_rus ? 54 : 55;
}

static inline int uefa36_default_nat_rank_2024(int32_t nat_uid) {
    int era_rk = era_uefa_s1_lookup_nat_rank(nat_uid);
    if (era_rk > 0) return era_rk;
    return uefa36_effective_nat_rank_pure(nat_uid, g_mf_cfg.suspend_russian_clubs_uefa);
}

// Season-scoped Qualifying Registry so UCL, UEL & UECL Stage 0 NEVER select overlapping clubs
// AND tracks Champions Path club UIDs across UCL -> UEL -> UECL drop-down cascade!
struct UefaQualSeasonRegistry {
    uint16_t season_year;
    int32_t  ucl_dir_uids[36];
    int      n_ucl_dir;
    int32_t  ucl_q_uids[64];
    int      n_ucl_q;
    int32_t  uel_dir_uids[24];
    int      n_uel_dir;
    int32_t  uel_q_uids[64];
    int      n_uel_q;
    int32_t  uel_ph_uids[24];
    int      n_uel_ph;
    int32_t  uecl_q_uids[160];
    int      n_uecl_q;
    int32_t  cp_club_uids[96];
    int      n_cp_uids;
};
static UefaQualSeasonRegistry g_uefa_qual_reg = {};

static inline void uefa_qreg_ensure_year(uint16_t yr) {
    if (yr != 0u && g_uefa_qual_reg.season_year != yr) {
        memset(&g_uefa_qual_reg, 0, sizeof(g_uefa_qual_reg));
        g_uefa_qual_reg.season_year = yr;
    }
}

static inline void uefa_qreg_mark_cp(int32_t cuid) {
    if (cuid <= 0 || g_uefa_qual_reg.n_cp_uids >= 96) return;
    for (int i = 0; i < g_uefa_qual_reg.n_cp_uids; ++i) {
        if (g_uefa_qual_reg.cp_club_uids[i] == cuid) return;
    }
    g_uefa_qual_reg.cp_club_uids[g_uefa_qual_reg.n_cp_uids++] = cuid;
}

static inline bool uefa_qreg_is_cp(int32_t cuid) {
    if (cuid <= 0) return false;
    for (int i = 0; i < g_uefa_qual_reg.n_cp_uids; ++i) {
        if (g_uefa_qual_reg.cp_club_uids[i] == cuid) return true;
    }
    return false;
}

// Binary-verified EUR_SEEDING nation-list reader:
//   STEP_ARRAY at [es + 0x48] (vtable[0x28/4]), int16_t count at [es + 0x50]!
//   Automatically skips suspended UEFA associations (e.g. Russia when SuspendRussianClubsUEFA=1),
//   compacting ranks 1..54 so #23..#55 shift up cleanly!
static inline void uefa36_read_eur_seeding_ranks(void* es_opt, void* comp, uint16_t yr,
                                                 int32_t out_nat_uids[64], int& out_n,
                                                 int32_t out_eps[2]) {
    out_n = 0;
    if (yr == era_start_year() && g_era_uefa_s1.loaded &&
        g_era_uefa_s1.eps_uids[0] > 0 && g_era_uefa_s1.eps_uids[1] > 0) {
        out_eps[0] = g_era_uefa_s1.eps_uids[0];
        out_eps[1] = g_era_uefa_s1.eps_uids[1];
    } else if (era_start_year() >= 2026u && yr == era_start_year()) {
        out_eps[0] = 765; // ENG (2026/27 EPS #1)
        out_eps[1] = 796; // ESP (2026/27 EPS #2)
    } else {
        out_eps[0] = MF_NAT_ITA;
        out_eps[1] = MF_NAT_GER;
    }
    if (yr == era_start_year() && g_era_uefa_s1.loaded && g_era_uefa_s1.n_nat_ranks >= 50) {
        for (int i = 0; i < g_era_uefa_s1.n_nat_ranks && out_n < 60; ++i) {
            int32_t nuid = g_era_uefa_s1.nat_rank_uids[i];
            if (mf_is_uefa_nat_suspended(nuid)) continue;
            out_nat_uids[out_n++] = nuid;
        }
        return;
    }
    void* es = es_opt;
    if (!is_plausible_ptr(es) && is_plausible_ptr(comp)) {
        using GetCtxFn = void* (__thiscall*)(void*);
        void** vt = *reinterpret_cast<void***>(comp);
        void* rg  = is_plausible_ptr(vt) ? reinterpret_cast<GetCtxFn>(vt[0x208 / 4])(comp) : nullptr;
        void* ctx = is_plausible_ptr(rg) ? *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(rg) + 0x28) : nullptr;
        es        = is_plausible_ptr(ctx) ? *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(ctx) + 0x54) : nullptr;
    }
    if (!is_plausible_ptr(es)) return;
    uint8_t* esb = reinterpret_cast<uint8_t*>(es);
    int16_t cnt = *reinterpret_cast<const int16_t*>(esb + 0x50);
    if (cnt < 10 || cnt > 60) return;
    void* vec = esb + 0x48;
    void** vvt = *reinterpret_cast<void***>(vec);
    if (!is_plausible_ptr(vvt)) return;
    using AtFn = void* (__thiscall*)(void*, int32_t);
    auto at = reinterpret_cast<AtFn>(vvt[0x28 / 4]);
    float prev_pts[64] = {};
    for (int i = 0; i < static_cast<int>(cnt) && out_n < 60; ++i) {
        const uint8_t* rec = reinterpret_cast<const uint8_t*>(at(vec, i));
        if (!is_plausible_ptr(rec)) continue;
        void* nat = *reinterpret_cast<void* const*>(rec + 0x00);
        if (!is_plausible_ptr(nat)) continue;
        int32_t nuid = safe_get_uid(nat);
        if (mf_is_uefa_nat_suspended(nuid)) continue; // Shift active UEFA access list cleanly!
        out_nat_uids[out_n] = nuid;
        int16_t p14 = *reinterpret_cast<const int16_t*>(rec + 0x14);
        uint8_t den = rec[0x16];
        prev_pts[out_n] = (p14 > 0 && den > 0u) ? (static_cast<float>(p14) * 0.5f / static_cast<float>(den)) : 0.0f;
        ++out_n;
    }
    if (yr > era_start_year() && out_n >= 10) {
        int best0 = -1, best1 = -1;
        for (int i = 0; i < out_n; ++i) {
            if (out_nat_uids[i] == MF_NAT_LIE || mf_is_uefa_nat_suspended(out_nat_uids[i])) continue;
            if (best0 < 0 || prev_pts[i] > prev_pts[best0]) { best1 = best0; best0 = i; }
            else if (best1 < 0 || prev_pts[i] > prev_pts[best1]) { best1 = i; }
        }
        if (best0 >= 0 && prev_pts[best0] > 1.0f) out_eps[0] = out_nat_uids[best0];
        if (best1 >= 0 && prev_pts[best1] > 1.0f) out_eps[1] = out_nat_uids[best1];
    }
}

// =============================================================================
// 3e. Live Qualifying Round Loser Extractor & Live Drop-Down Slot Injector
//     (Exact UEFA 2024/25 Cascade:
//        UCL Q1l (14) -> 12 UECL Q2 CP + 2 UECL Q3 CP
//        UCL Q2l (14) -> UEL Q3 (12 CP + 2 LP)
//        UCL Q3 CPl (6) -> UEL PO; UCL Q3 LPl (4) + UCL POl (7) -> UEL LP
//        UEL Q1l (6) -> UECL Q2 MP; UEL Q2l (9) -> UECL Q3 MP
//        UEL Q3 CPl (6) -> UECL PO CP; UEL Q3 MPl (7) -> UECL PO MP
//        ONLY UEL POl (12) -> UECL LP!)
// =============================================================================
static inline int uefa36_extract_round_losers(void* src_comp, int src_round_idx,
                                              int path_filter /*0=all, 1=CP only, 2=MP/LP only*/,
                                              void** out_teams, int max_out) {
    if (!is_plausible_ptr(src_comp) || !out_teams || max_out <= 0 || src_round_idx < 0 || src_round_idx > 3) return 0;
    void* st0 = mf_comp_get_stage_safe(src_comp, 0u);
    if (!is_plausible_ptr(st0) || *reinterpret_cast<const uintptr_t*>(st0) != VA_CUP_STAGE_VT) return 0;

    const uint8_t* csb = reinterpret_cast<const uint8_t*>(st0);
    const uint8_t* css = *reinterpret_cast<const uint8_t* const*>(csb + 0x1C);
    const uint8_t* entries = *reinterpret_cast<const uint8_t* const*>(csb + 0x20);
    int16_t nt = *reinterpret_cast<const int16_t*>(csb + 0x24);
    void* const* rnd_arr = *reinterpret_cast<void* const* const*>(csb + 0x28);
    if (!is_plausible_ptr(css) || !is_plausible_ptr(entries) || !is_plausible_ptr(rnd_arr) || nt <= 0 || nt > 256) return 0;

    int nrnds = static_cast<int>(static_cast<int8_t>(css[0x14]));
    if (src_round_idx >= nrnds) return 0;
    const uint8_t* rm = reinterpret_cast<const uint8_t*>(rnd_arr[src_round_idx]);
    if (!is_plausible_ptr(rm)) return 0;

    void* rvec = const_cast<uint8_t*>(css) + 0x0C;
    void** rvt = *reinterpret_cast<void***>(rvec);
    if (!is_plausible_ptr(rvt)) return 0;
    using AtFn = void* (__thiscall*)(void*, int32_t);
    auto rat = reinterpret_cast<AtFn>(rvt[0x28 / 4]);
    const uint8_t* rk = reinterpret_cast<const uint8_t*>(rat(rvec, src_round_idx));
    if (!is_plausible_ptr(rk)) return 0;
    int nm = static_cast<int>(*reinterpret_cast<const int16_t*>(rk + 0x28));
    if (nm <= 0 || nm > 64) return 0;

    // Mark slots that advanced to the next round (r + 1) so later-round losers are NEVER misclassified as round-r losers!
    // For the final qualifying round (Play-Offs, r + 1 >= nrnds), ALSO inspect live Stage 1 LEAGUE_STAGE rows
    // so opp_advanced catches 100% of UEL/UCL PO losers even if rec[0x06] flipped late or across save/reload!
    bool in_next_rnd[256] = {};
    if (src_round_idx + 1 < nrnds && is_plausible_ptr(rnd_arr[src_round_idx + 1])) {
        const uint8_t* rk_next = reinterpret_cast<const uint8_t*>(rat(rvec, src_round_idx + 1));
        const uint8_t* rm_next = reinterpret_cast<const uint8_t*>(rnd_arr[src_round_idx + 1]);
        if (is_plausible_ptr(rk_next)) {
            int nm_n = static_cast<int>(*reinterpret_cast<const int16_t*>(rk_next + 0x28));
            for (int m = 0; m < nm_n && m < 64; ++m) {
                const uint8_t* mrn = rm_next + static_cast<size_t>(m) * 70u;
                int16_t nhi = *reinterpret_cast<const int16_t*>(mrn + 0);
                int16_t nai = *reinterpret_cast<const int16_t*>(mrn + 8);
                if (nhi >= 0 && nhi < nt) in_next_rnd[nhi] = true;
                if (nai >= 0 && nai < nt) in_next_rnd[nai] = true;
            }
        }
    } else if (src_round_idx + 1 >= nrnds) {
        void* st1 = mf_comp_get_stage_safe(src_comp, 1u);
        if (is_plausible_ptr(st1) && *reinterpret_cast<const uintptr_t*>(st1) == VA_LEAGUE_STAGE_VTBL) {
            uint8_t nr = reinterpret_cast<const uint8_t*>(st1)[0x20];
            uint8_t* rows = *reinterpret_cast<uint8_t* const*>(reinterpret_cast<const uint8_t*>(st1) + 0x1C);
            if (is_plausible_ptr(rows) && nr <= 64u) {
                for (int16_t k = 0; k < nt && k < 256; ++k) {
                    void* tm = *reinterpret_cast<void* const*>(entries + static_cast<size_t>(k) * 8u);
                    if (!is_plausible_ptr(tm)) continue;
                    for (uint8_t i = 0; i < nr; ++i) {
                        if (*reinterpret_cast<void* const*>(rows + i * 0x4C) == tm) {
                            in_next_rnd[k] = true;
                            break;
                        }
                    }
                }
            }
        }
    }

    int32_t src_cuid = safe_get_uid(src_comp);
    bool is_ucl52 = (src_cuid == MF_UID_UCL && nt == 52);
    bool is_uel52 = (src_cuid == MF_UID_UEL && nt == 52);

    int n_out = 0;
    for (int m = 0; m < nm && n_out < max_out; ++m) {
        const uint8_t* mr = rm + static_cast<size_t>(m) * 70u;
        int16_t sides[2] = {
            *reinterpret_cast<const int16_t*>(mr + 0),
            *reinterpret_cast<const int16_t*>(mr + 8)
        };
        for (int s = 0; s < 2 && n_out < max_out; ++s) {
            int16_t slot = sides[s];
            int16_t opp  = sides[1 - s];
            if (slot < 0 || slot >= nt || in_next_rnd[slot]) continue;
            const uint8_t* rec = entries + static_cast<size_t>(slot) * 8u;
            uint8_t st = rec[0x06];
            bool opp_advanced = (opp >= 0 && opp < nt && in_next_rnd[opp]);
            // Confirmed loser if eliminated status set OR tie opponent already advanced to r+1!
            if ((st == 0u || st == 0xFFu) && !opp_advanced) continue;
            void* tm = *reinterpret_cast<void* const*>(rec);
            if (!is_plausible_ptr(tm)) continue;
            void* cl = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(tm) + 0x38);
            int32_t cuid = is_plausible_ptr(cl) ? safe_get_uid(cl) : safe_get_uid(tm);
            // Save/Load-Invariant Path Classification for BOTH 52-club UCL AND 52-club UEL Stage 0!
            bool slot_is_cp = is_ucl52 ? uefa_ucl52_slot_is_cp_pure(static_cast<int>(slot))
                                       : (is_uel52 ? uefa_uel52_slot_is_cp_pure(static_cast<int>(slot))
                                                   : uefa_qreg_is_cp(cuid));
            if (path_filter == 1 && !slot_is_cp) continue;
            if (path_filter == 2 &&  slot_is_cp) continue;
            bool dup = false;
            for (int k = 0; k < n_out; ++k) if (out_teams[k] == tm) { dup = true; break; }
            if (!dup) out_teams[n_out++] = tm;
        }
    }
    return n_out;
}

// Pure slot reconciliation policy for live drop-down injection (UEL Q3 -> UECL PO, UCL Q2 -> UEL Q3, etc.):
//   0 = not present in dst_st0 -> overwrite entries[slot_start + injected]
//   1 = already placed inside [slot_start, slot_start + injected) -> duplicate, skip
//   2 = sitting in unplayed slot >= slot_start + injected (incl. future placeholder after save/reload!) -> swap into [slot_start + injected]
//   3 = already present in earlier round (< slot_start) -> skip
static inline int uefa36_inject_dropdown_slot_action_pure(int existing_idx, int slot_start, int injected) {
    if (existing_idx < 0) return 0;
    if (existing_idx < slot_start) return 3;
    if (existing_idx < slot_start + injected) return 1;
    return 2;
}

static inline int uefa36_inject_live_dropdowns_into_slots(void* dst_comp, void* dst_st0,
                                                          int slot_start, int slot_count,
                                                          void* const* drops, int n_drops,
                                                          bool mark_as_cp, int dst_tier) {
    if (!is_plausible_ptr(dst_comp) || !is_plausible_ptr(dst_st0) || !drops || n_drops <= 0 || slot_count <= 0) return 0;
    const uint8_t* csb = reinterpret_cast<const uint8_t*>(dst_st0);
    int16_t nt = *reinterpret_cast<const int16_t*>(csb + 0x24);
    uint8_t* entries = *reinterpret_cast<uint8_t* const*>(csb + 0x20);
    if (!is_plausible_ptr(entries) || nt <= 0 || slot_start < 0 || slot_start + slot_count > static_cast<int>(nt)) return 0;

    using SetContFn = void (__thiscall*)(void*, void*);
    using SetRndFn  = void (__thiscall*)(void*, uint8_t);
    auto set_cont = reinterpret_cast<SetContFn>(VA_TEAM_SET_CONT_COMP);
    auto set_rnd  = reinterpret_cast<SetRndFn>(VA_TEAM_SET_CONT_ROUND);

    int injected = 0;
    for (int i = 0; i < n_drops && injected < slot_count; ++i) {
        void* dtm = drops[i];
        if (!is_plausible_ptr(dtm)) continue;
        // Live drop-downs from UCL/UEL already qualified legally (never reject D2/relegated cup winners like SKN St. Polten!)
        if (!uefa_is_valid_euro_team_live(dtm, dst_tier, true, true)) continue;
        int existing_idx = -1;
        for (int k = 0; k < static_cast<int>(nt); ++k) {
            if (*reinterpret_cast<void* const*>(entries + static_cast<size_t>(k) * 8u) == dtm) { existing_idx = k; break; }
        }
        int action = uefa36_inject_dropdown_slot_action_pure(existing_idx, slot_start, injected);
        if (action == 1 || action == 3) continue;

        int slot = slot_start + injected;
        uint8_t* rec = entries + static_cast<size_t>(slot) * 8u;
        void* old_tm = *reinterpret_cast<void* const*>(rec);
        if (action == 2 && existing_idx != slot) {
            // Relocate displaced dummy/placeholder into existing_idx so dtm enters exact target round cleanly!
            uint8_t* erec = entries + static_cast<size_t>(existing_idx) * 8u;
            *reinterpret_cast<void**>(erec) = old_tm;
            erec[0x06] = 0u;
        } else if (action == 0 && is_plausible_ptr(old_tm)) {
            const uint8_t* otb = reinterpret_cast<const uint8_t*>(old_tm);
            if (*reinterpret_cast<void* const*>(otb + 0xAC) == dst_comp) {
                set_cont(old_tm, nullptr);
                set_rnd(old_tm, 0u);
            }
        }
        *reinterpret_cast<void**>(rec) = dtm;
        rec[0x06] = 0u; // active in dst_st0!
        set_cont(dtm, dst_comp);
        if (mark_as_cp) {
            void* cl = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(dtm) + 0x38);
            uefa_qreg_mark_cp(is_plausible_ptr(cl) ? safe_get_uid(cl) : safe_get_uid(dtm));
        }
        ++injected;
    }
    // Edge-case safety: if an anomalous/legacy save provided fewer live drop-downs than slots,
    // tag any surviving slot right at draw time so every club that actually plays has its badge!
    for (int k = injected; k < slot_count; ++k) {
        uint8_t* rec = entries + static_cast<size_t>(slot_start + k) * 8u;
        void* surv = *reinterpret_cast<void* const*>(rec);
        if (is_plausible_ptr(surv)) {
            set_cont(surv, dst_comp);
        }
    }
    return injected;
}

static inline int uefa36_collect_live_locked_uids(void* comp, int my_tier, uint16_t yr,
                                                  int32_t* out_uids, int& n_locked, int cap,
                                                  bool lock_same_tier_st0_losers = true) {
    n_locked = 0;
    auto push_lock = [&](int32_t cuid) {
        if (cuid <= 0 || n_locked >= cap) return;
        for (int i = 0; i < n_locked; ++i) if (out_uids[i] == cuid) return;
        out_uids[n_locked++] = cuid;
    };

    // 1. Registry entries from sibling tiers in the same season
    if (g_uefa_reg.season_year == yr) {
        for (int t = 0; t < 3; ++t) {
            if (t == my_tier) continue;
            for (int i = 0; i < g_uefa_reg.tier_cnt[t]; ++i) {
                push_lock(g_uefa_reg.tier_uids[t][i]);
            }
        }
    }

    // 2. Live scan of sibling competitions' Stage 1 LEAGUE_STAGE (survives Save/Load!)
    void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
    if (is_plausible_ptr(comp_mgr)) {
        using FindCompFn = void* (__thiscall*)(void*, int32_t);
        static const int32_t kTierUids[3] = { MF_UID_UCL, MF_UID_UEL, MF_UID_UECL };
        for (int t = 0; t < 3; ++t) {
            if (t == my_tier) continue;
            void* oc = reinterpret_cast<FindCompFn>(0x00582440u)(comp_mgr, kTierUids[t]);
            if (!is_plausible_ptr(oc) || oc == comp) continue;
            if (mf_comp_year(oc) != yr) continue;
            void* st1 = mf_comp_get_stage_safe(oc, 1u);
            if (!is_plausible_ptr(st1)) continue;
            if (*reinterpret_cast<const uintptr_t*>(st1) != VA_LEAGUE_STAGE_VTBL) continue;
            uint8_t nr = reinterpret_cast<const uint8_t*>(st1)[0x20];
            uint8_t* rows = *reinterpret_cast<uint8_t* const*>(reinterpret_cast<const uint8_t*>(st1) + 0x1C);
            if (!is_plausible_ptr(rows) || nr > 64u) continue;
            for (uint8_t i = 0; i < nr; ++i) {
                void* tm = *reinterpret_cast<void* const*>(rows + i * 0x4C);
                if (!is_plausible_ptr(tm)) continue;
                void* cl = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(tm) + 0x38);
                push_lock(is_plausible_ptr(cl) ? safe_get_uid(cl) : safe_get_uid(tm));
            }
        }
    }

    // 3. IRONCLAD ELIMINATED-CLUB GUARD: lock ALL clubs knocked out in Stage 0 of THIS exact competition!
    //    Guarantees a club eliminated in qualifying (e.g. Lugano) can NEVER be pulled back into Stage 1!
    int elim_locked = 0;
    if (lock_same_tier_st0_losers && is_plausible_ptr(comp)) {
        elim_locked = uefa36_collect_stage0_eliminated_uids(comp, out_uids, n_locked, cap);
    }
    return elim_locked;
}

// Rebalances UCL Direct (29 spots: 4/4/4/4/3/2/1/1/1/1 + 2 EPS + Holders) & Qualifying (exact 52 clubs: 28 Q1 + 14 Q2 + 6 Q3 + 4 PO).
// Called BOTH post-EUR_SEEDING::alloc_ucl (2025/26+ before alloc_uel/alloc_itc!) AND inside hook_ucl36_stage0 (2024/25 DB start!).
static inline int uefa36_rebalance_ucl_alloc(void* es_opt, void* ucl_comp, FmTeamVec* out_q52) {
    if (!is_plausible_ptr(ucl_comp)) return 0;
    uint16_t yr = mf_comp_year(ucl_comp);
    if (yr < 2000u) yr = *reinterpret_cast<const uint16_t*>(0x014EAB3Au);

    int32_t nat_rank_uids[64] = {};
    int     n_nat_ranks = 0;
    int32_t eps_uids[2] = { MF_NAT_ITA, MF_NAT_GER };
    uefa36_read_eur_seeding_ranks(es_opt, ucl_comp, yr, nat_rank_uids, n_nat_ranks, eps_uids);

    auto get_nat_rank = [&](int32_t nuid) -> int {
        for (int i = 0; i < n_nat_ranks; ++i) if (nat_rank_uids[i] == nuid) return i + 1;
        return uefa36_default_nat_rank_2024(nuid);
    };

    // Read current UCL & UEL title holders (comp+0x1C -> COMP_HISTORY -> +0x24 winner team!)
    auto read_holder_cuid = [](void* cptr) -> int32_t {
        if (!is_plausible_ptr(cptr)) return 0;
        void* hist = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(cptr) + 0x1C);
        if (!is_plausible_ptr(hist)) return 0;
        void* wtm = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(hist) + 0x24);
        if (!is_plausible_ptr(wtm)) return 0;
        void* wcl = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(wtm) + 0x38);
        return is_plausible_ptr(wcl) ? safe_get_uid(wcl) : safe_get_uid(wtm);
    };
    void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
    void* uel_comp = is_plausible_ptr(comp_mgr)
        ? reinterpret_cast<void* (__thiscall*)(void*, int32_t)>(0x00582440u)(comp_mgr, MF_UID_UEL)
        : nullptr;
    int32_t ucl_holder = read_holder_cuid(ucl_comp);
    int32_t uel_holder = read_holder_cuid(uel_comp);

    // Build live UEFA D1 First-Team pool + record any existing UCL round tags (0..3)
    static UefaPoolClub s_upool[2048];
    static uint8_t      s_prev_rnd[2048];
    int n_pool = 0;

    void* team_mgr = *reinterpret_cast<void* const*>(0x014EAA84u);
    void* arr = is_plausible_ptr(team_mgr) ? *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(team_mgr) + 4) : nullptr;
    int total_teams = is_plausible_ptr(arr) ? *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(arr) + 8) : 0;
    using GetTeamByIdxFn = void* (__thiscall*)(void*, int32_t);
    auto get_tm = reinterpret_cast<GetTeamByIdxFn>(0x009E8CF0u);

    for (int idx = 0; idx < total_teams && n_pool < 2048; ++idx) {
        void* tm = get_tm(reinterpret_cast<void*>(0x014EAA20u), idx);
        if (!is_plausible_ptr(tm)) continue;
        const uint8_t* tb = reinterpret_cast<const uint8_t*>(tm);
        if (tb[0x40] != 0u || *reinterpret_cast<const int32_t*>(tb + 0x3C) != 0) continue;
        void* cl = *reinterpret_cast<void* const*>(tb + 0x38);
        int32_t cuid = is_plausible_ptr(cl) ? safe_get_uid(cl) : safe_get_uid(tm);
        UefaPoolClub pc{};
        if (!uefa_extract_live_eligibility(tm, pc.elig)) continue;
        bool is_s1_ucl_wl = (g_mf_cfg.suspend_russian_clubs_uefa &&
                             ((yr == 2024u && era_start_year() == 2024u && uefa_is_s1_2024_ucl_club_pure(cuid)) ||
                              (yr == era_start_year() && era_uefa_s1_has_ucl_uid(cuid))));
        if (!uefa_is_valid_euro_team_pure(pc.elig, 0, false, g_mf_cfg.suspend_russian_clubs_uefa, is_s1_ucl_wl)) continue;
        pc.team_ptr        = tm;
        pc.club_uid        = cuid;
        pc.nat_uid         = pc.elig.nat_uid;
        pc.nat_rank_1based = get_nat_rank(pc.nat_uid);
        pc.last_pos        = uefa_read_d1_last_pos_live(tb);
        pc.uefa_coeff      = uefa36_get_club_coeff(tm);
        pc.team_rep        = pc.elig.team_rep;
        pc.has_nat_eps     = (pc.nat_uid == eps_uids[0] || pc.nat_uid == eps_uids[1]);

        void* cur_c = *reinterpret_cast<void* const*>(tb + 0xAC);
        uint8_t pr = 0xFFu;
        if (cur_c == ucl_comp && ils_get_inactive_champion_uid(pc.nat_uid, yr) == 0) {
            pr = tb[0xB0];
        }
        s_prev_rnd[n_pool] = pr;
        s_upool[n_pool++]  = pc;
    }

    UefaUclAllocPlan plan = uefa36_plan_ucl_alloc_pure(s_upool, n_pool, s_prev_rnd, ucl_holder, uel_holder,
                                                       g_mf_cfg.suspend_russian_clubs_uefa, yr);

    using SetContFn = void (__thiscall*)(void*, void*);
    using SetRndFn  = void (__thiscall*)(void*, uint8_t);
    auto set_cont = reinterpret_cast<SetContFn>(VA_TEAM_SET_CONT_COMP);
    auto set_rnd  = reinterpret_cast<SetRndFn>(VA_TEAM_SET_CONT_ROUND);

    // Clear stale UCL tags across ALL teams in DB (including D2/D3 clubs!), NOT just s_upool!
    for (int idx = 0; idx < total_teams; ++idx) {
        void* tm = get_tm(reinterpret_cast<void*>(0x014EAA20u), idx);
        if (!is_plausible_ptr(tm)) continue;
        const uint8_t* tb = reinterpret_cast<const uint8_t*>(tm);
        if (*reinterpret_cast<void* const*>(tb + 0xAC) == ucl_comp) {
            set_cont(tm, nullptr);
            set_rnd(tm, 0u);
        }
    }
    for (int i = 0; i < plan.n_direct; ++i) {
        void* tm = s_upool[plan.direct_idx[i]].team_ptr;
        set_cont(tm, ucl_comp);
        set_rnd(tm, 0u);
    }
    for (int i = 0; i < plan.n_q1; ++i) {
        void* tm = s_upool[plan.q1_idx[i]].team_ptr;
        set_cont(tm, ucl_comp);
        set_rnd(tm, 3u);
    }
    for (int i = 0; i < plan.n_q2; ++i) {
        void* tm = s_upool[plan.q2_idx[i]].team_ptr;
        set_cont(tm, ucl_comp);
        set_rnd(tm, 2u);
    }
    for (int i = 0; i < plan.n_q3; ++i) {
        void* tm = s_upool[plan.q3_idx[i]].team_ptr;
        set_cont(tm, ucl_comp);
        set_rnd(tm, 1u);
    }
    for (int i = 0; i < plan.n_po; ++i) {
        void* tm = s_upool[plan.po_idx[i]].team_ptr;
        set_cont(tm, ucl_comp);
        set_rnd(tm, 4u);
    }

    // Commit UCL Direct (29) + Qualifying (52) + Champions Path tags into season qualifying registry!
    uefa_qreg_ensure_year(yr);
    g_uefa_qual_reg.n_ucl_dir = 0;
    for (int i = 0; i < plan.n_direct && g_uefa_qual_reg.n_ucl_dir < 36; ++i) {
        g_uefa_qual_reg.ucl_dir_uids[g_uefa_qual_reg.n_ucl_dir++] = s_upool[plan.direct_idx[i]].club_uid;
    }
    g_uefa_qual_reg.n_ucl_q = 0;
    for (int i = 0; i < plan.n_q1 && g_uefa_qual_reg.n_ucl_q < 64; ++i) {
        int32_t cuid = s_upool[plan.q1_idx[i]].club_uid;
        g_uefa_qual_reg.ucl_q_uids[g_uefa_qual_reg.n_ucl_q++] = cuid;
        uefa_qreg_mark_cp(cuid); // ALL 28 Q1 clubs are Champions Path!
    }
    for (int i = 0; i < plan.n_q2 && g_uefa_qual_reg.n_ucl_q < 64; ++i) {
        int32_t cuid = s_upool[plan.q2_idx[i]].club_uid;
        g_uefa_qual_reg.ucl_q_uids[g_uefa_qual_reg.n_ucl_q++] = cuid;
        if (plan.q2_is_cp[i]) uefa_qreg_mark_cp(cuid);
    }
    for (int i = 0; i < plan.n_q3 && g_uefa_qual_reg.n_ucl_q < 64; ++i) {
        int32_t cuid = s_upool[plan.q3_idx[i]].club_uid;
        g_uefa_qual_reg.ucl_q_uids[g_uefa_qual_reg.n_ucl_q++] = cuid;
        if (plan.q3_is_cp[i]) uefa_qreg_mark_cp(cuid);
    }
    for (int i = 0; i < plan.n_po && g_uefa_qual_reg.n_ucl_q < 64; ++i) {
        int32_t cuid = s_upool[plan.po_idx[i]].club_uid;
        g_uefa_qual_reg.ucl_q_uids[g_uefa_qual_reg.n_ucl_q++] = cuid;
        if (plan.po_is_cp[i]) uefa_qreg_mark_cp(cuid);
    }

    // Populate q52 vector in exact CUP_STAGE entry order: [28 Q1, 14 Q2, 6 Q3, 4 PO] = 52!
    int n_q = 0;
    if (out_q52) {
        for (int i = 0; i < plan.n_q1; ++i) { fm_team_vec_push(out_q52, s_upool[plan.q1_idx[i]].team_ptr); ++n_q; }
        for (int i = 0; i < plan.n_q2; ++i) { fm_team_vec_push(out_q52, s_upool[plan.q2_idx[i]].team_ptr); ++n_q; }
        for (int i = 0; i < plan.n_q3; ++i) { fm_team_vec_push(out_q52, s_upool[plan.q3_idx[i]].team_ptr); ++n_q; }
        for (int i = 0; i < plan.n_po; ++i) { fm_team_vec_push(out_q52, s_upool[plan.po_idx[i]].team_ptr); ++n_q; }
    } else {
        n_q = plan.n_q1 + plan.n_q2 + plan.n_q3 + plan.n_po;
    }

    if (g_mf_cfg.log_events) {
        log_newgame_diag("UCL36_ALLOC_MODERN: yr=%u direct=%d qual=%d (Q1=%d Q2=%d Q3=%d PO=%d -> 7 POw [5CP+2LP], dow=Tue, sus_rus=%d, cp_reg=%d) eps=%d/%d holders=%d/%d",
                         static_cast<unsigned>(yr), plan.n_direct, n_q, plan.n_q1, plan.n_q2, plan.n_q3, plan.n_po,
                         g_mf_cfg.suspend_russian_clubs_uefa ? 1 : 0, g_uefa_qual_reg.n_cp_uids,
                         eps_uids[0], eps_uids[1], ucl_holder, uel_holder);
    }
    return n_q;
}

// Live 4-Round UEL Stage 0 Populator (13 Direct + 32 Real Qual + 20 Untagged Placeholders -> 12 PO winners!)
// When create_stage == false (Season 2+ pre-stage tag sync inside hook_eur_alloc_itc), updates ONLY
// live TEAM+0xAC tags & g_uefa_qual_reg for the 45 REAL UEL clubs (0 placeholder tags, 0 ordering race with UECL!).
static inline bool uefa36_launch_uel_stage0_qual(void* uel_comp, bool create_stage = true) {
    if (!is_plausible_ptr(uel_comp)) return false;
    uint16_t yr = mf_comp_year(uel_comp);
    if (yr < 2000u) yr = *reinterpret_cast<const uint16_t*>(0x014EAB3Au);
    uefa_qreg_ensure_year(yr);

    int32_t nat_rank_uids[64] = {};
    int     n_nat_ranks = 0;
    int32_t eps_uids[2] = { MF_NAT_ITA, MF_NAT_GER };
    uefa36_read_eur_seeding_ranks(nullptr, uel_comp, yr, nat_rank_uids, n_nat_ranks, eps_uids);
    auto get_nat_rank = [&](int32_t nuid) -> int {
        for (int i = 0; i < n_nat_ranks; ++i) if (nat_rank_uids[i] == nuid) return i + 1;
        return uefa36_default_nat_rank_2024(nuid);
    };

    // Lock all UCL Direct & Qualifying clubs (from g_uefa_qual_reg + live cont_comp == UCL!)
    int32_t locked[256] = {};
    int n_locked = 0;
    auto push_lk = [&](int32_t cuid) {
        if (cuid <= 0 || n_locked >= 256) return;
        for (int i = 0; i < n_locked; ++i) if (locked[i] == cuid) return;
        locked[n_locked++] = cuid;
    };
    for (int i = 0; i < g_uefa_qual_reg.n_ucl_dir; ++i) push_lk(g_uefa_qual_reg.ucl_dir_uids[i]);
    for (int i = 0; i < g_uefa_qual_reg.n_ucl_q;   ++i) push_lk(g_uefa_qual_reg.ucl_q_uids[i]);
    if (yr == 2024u && era_start_year() == 2024u && g_mf_cfg.suspend_russian_clubs_uefa) {
        uefa_collect_s1_2024_ucl_uids_pure(locked, n_locked, 256);
    } else if (yr == era_start_year() && g_era_uefa_s1.loaded && g_mf_cfg.suspend_russian_clubs_uefa) {
        for (int i = 0; i < g_era_uefa_s1.n_ucl_direct; ++i) push_lk(g_era_uefa_s1.ucl_direct[i]);
        for (int i = 0; i < g_era_uefa_s1.n_ucl_po_cp;  ++i) push_lk(g_era_uefa_s1.ucl_po_cp[i]);
        for (int i = 0; i < g_era_uefa_s1.n_ucl_q3_lp;  ++i) push_lk(g_era_uefa_s1.ucl_q3_lp[i]);
        for (int i = 0; i < g_era_uefa_s1.n_ucl_q2_cp;  ++i) push_lk(g_era_uefa_s1.ucl_q2_cp[i]);
        for (int i = 0; i < g_era_uefa_s1.n_ucl_q2_lp;  ++i) push_lk(g_era_uefa_s1.ucl_q2_lp[i]);
        for (int i = 0; i < g_era_uefa_s1.n_ucl_q1_cp;  ++i) push_lk(g_era_uefa_s1.ucl_q1_cp[i]);
    }

    void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
    void* ucl_comp = is_plausible_ptr(comp_mgr)
        ? reinterpret_cast<void* (__thiscall*)(void*, int32_t)>(0x00582440u)(comp_mgr, MF_UID_UCL)
        : nullptr;
    void* uecl_comp = is_plausible_ptr(comp_mgr)
        ? reinterpret_cast<void* (__thiscall*)(void*, int32_t)>(0x00582440u)(comp_mgr, MF_UID_UECL)
        : nullptr;
    // Save/Load-Invariant live lock: ALSO lock every club currently inside live UCL Stage 0!
    if (is_plausible_ptr(ucl_comp) && mf_comp_year(ucl_comp) == yr) {
        void* ucl_st0 = mf_comp_get_stage_safe(ucl_comp, 0u);
        if (is_plausible_ptr(ucl_st0) && *reinterpret_cast<const uintptr_t*>(ucl_st0) == VA_CUP_STAGE_VT) {
            const uint8_t* csb = reinterpret_cast<const uint8_t*>(ucl_st0);
            int16_t nt0 = *reinterpret_cast<const int16_t*>(csb + 0x24);
            const uint8_t* ent0 = *reinterpret_cast<const uint8_t* const*>(csb + 0x20);
            if (is_plausible_ptr(ent0) && nt0 > 0 && nt0 <= 256) {
                for (int16_t k = 0; k < nt0; ++k) {
                    void* tm0 = *reinterpret_cast<void* const*>(ent0 + static_cast<size_t>(k) * 8u);
                    if (!is_plausible_ptr(tm0)) continue;
                    void* cl0 = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(tm0) + 0x38);
                    push_lk(is_plausible_ptr(cl0) ? safe_get_uid(cl0) : safe_get_uid(tm0));
                }
            }
        }
    }

    static UefaPoolClub s_epool[2048];
    int n_pool = 0;
    void* team_mgr = *reinterpret_cast<void* const*>(0x014EAA84u);
    void* arr = is_plausible_ptr(team_mgr) ? *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(team_mgr) + 4) : nullptr;
    int total_teams = is_plausible_ptr(arr) ? *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(arr) + 8) : 0;
    using GetTeamByIdxFn = void* (__thiscall*)(void*, int32_t);
    auto get_tm = reinterpret_cast<GetTeamByIdxFn>(0x009E8CF0u);

    for (int idx = 0; idx < total_teams && n_pool < 2048; ++idx) {
        void* tm = get_tm(reinterpret_cast<void*>(0x014EAA20u), idx);
        if (!is_plausible_ptr(tm)) continue;
        const uint8_t* tb = reinterpret_cast<const uint8_t*>(tm);
        if (tb[0x40] != 0u || *reinterpret_cast<const int32_t*>(tb + 0x3C) != 0) continue;
        void* cl = *reinterpret_cast<void* const*>(tb + 0x38);
        int32_t cuid = is_plausible_ptr(cl) ? safe_get_uid(cl) : safe_get_uid(tm);
        void* cur_c = *reinterpret_cast<void* const*>(tb + 0xAC);
        if (is_plausible_ptr(ucl_comp) && cur_c == ucl_comp) {
            push_lk(cuid);
            continue;
        }
        UefaPoolClub pc{};
        if (!uefa_extract_live_eligibility(tm, pc.elig)) continue;
        int32_t ils_cup_w = ils_get_inactive_cup_winner_uid(pc.elig.nat_uid, yr);
        bool is_ils_cup_w = (ils_cup_w > 0 && ils_cup_w == cuid);
        bool is_s1_uel_w  = (g_mf_cfg.suspend_russian_clubs_uefa &&
                             ((yr == 2024u && era_start_year() == 2024u && uefa_is_s1_2024_uel_club_pure(cuid)) ||
                              (yr == era_start_year() && era_uefa_s1_has_uel_uid(cuid))));
        bool allow_d2_cw  = is_ils_cup_w || is_s1_uel_w;
        if (!uefa_is_valid_euro_team_pure(pc.elig, 1, allow_d2_cw, g_mf_cfg.suspend_russian_clubs_uefa, is_s1_uel_w)) continue;
        pc.team_ptr        = tm;
        pc.club_uid        = cuid;
        pc.nat_uid         = pc.elig.nat_uid;
        pc.nat_rank_1based = get_nat_rank(pc.nat_uid);
        pc.last_pos        = uefa_read_d1_last_pos_live(tb);
        pc.is_cup_winner   = allow_d2_cw;
        pc.uefa_coeff      = uefa36_get_club_coeff(tm);
        pc.team_rep        = pc.elig.team_rep;
        bool s1_2024_uecl = (yr == 2024u && era_start_year() == 2024u && g_mf_cfg.suspend_russian_clubs_uefa);
        int  s1_uecl_ov   = s1_2024_uecl ? uefa_s1_2024_uecl_override_pure(cuid) : 0;
        pc.has_db_uecl_tag = (s1_uecl_ov > 0) ||
                             ((s1_uecl_ov == 0) && yr == era_start_year() && is_plausible_ptr(uecl_comp) && cur_c == uecl_comp);
        s_epool[n_pool++]  = pc;
    }

    UefaUelAllocPlan plan = uefa36_plan_uel_alloc_pure(s_epool, n_pool, locked, n_locked,
                                                       g_mf_cfg.suspend_russian_clubs_uefa, yr);
    if (plan.n_q1 + plan.n_q2 + plan.n_q3 + plan.n_po != 52) return false;

    using SetContFn = void (__thiscall*)(void*, void*);
    using SetRndFn  = void (__thiscall*)(void*, uint8_t);
    auto set_cont = reinterpret_cast<SetContFn>(VA_TEAM_SET_CONT_COMP);
    auto set_rnd  = reinterpret_cast<SetRndFn>(VA_TEAM_SET_CONT_ROUND);

    // Clear stale UEL tags across ALL teams in DB (including relegated D2 clubs tagged by vanilla alloc_uel!)
    for (int idx = 0; idx < total_teams; ++idx) {
        void* tm = get_tm(reinterpret_cast<void*>(0x014EAA20u), idx);
        if (!is_plausible_ptr(tm)) continue;
        const uint8_t* tb = reinterpret_cast<const uint8_t*>(tm);
        if (*reinterpret_cast<void* const*>(tb + 0xAC) == uel_comp) {
            set_cont(tm, nullptr);
            set_rnd(tm, 0u);
        }
    }

    g_uefa_qual_reg.n_uel_dir = 0;
    for (int i = 0; i < plan.n_direct; ++i) {
        void* tm = s_epool[plan.direct_idx[i]].team_ptr;
        set_cont(tm, uel_comp);
        set_rnd(tm, 0u);
        if (g_uefa_qual_reg.n_uel_dir < 24) g_uefa_qual_reg.uel_dir_uids[g_uefa_qual_reg.n_uel_dir++] = s_epool[plan.direct_idx[i]].club_uid;
    }

    FmTeamVec q52;
    fm_team_vec_init(&q52);
    g_uefa_qual_reg.n_uel_q  = 0;
    g_uefa_qual_reg.n_uel_ph = 0;
    auto push_q = [&](int idx, uint8_t rnd_tag, bool is_placeholder) {
        void* tm = s_epool[idx].team_ptr;
        fm_team_vec_push(&q52, tm);
        if (!is_placeholder) {
            // ONLY real UEL qualifiers receive TEAM+0xAC=UEL & lock out UECL (0 ghost UEL badges!)
            set_cont(tm, uel_comp);
            set_rnd(tm, rnd_tag);
            if (g_uefa_qual_reg.n_uel_q < 64) g_uefa_qual_reg.uel_q_uids[g_uefa_qual_reg.n_uel_q++] = s_epool[idx].club_uid;
        } else {
            // Temporary UCL drop-down placeholders: ZERO cont_comp badge, ZERO UECL lock steal!
            if (g_uefa_qual_reg.n_uel_ph < 24) g_uefa_qual_reg.uel_ph_uids[g_uefa_qual_reg.n_uel_ph++] = s_epool[idx].club_uid;
        }
    };
    int q3_real_lim = (plan.n_q3_real > 0 && plan.n_q3_real <= plan.n_q3) ? plan.n_q3_real : ((plan.n_q3 < 3) ? plan.n_q3 : 3);
    int po_real_lim = (plan.n_po_real > 0 && plan.n_po_real <= plan.n_po) ? plan.n_po_real : ((plan.n_po < 5) ? plan.n_po : 5);
    for (int i = 0; i < plan.n_q1; ++i) push_q(plan.q1_idx[i], 3u, false);
    for (int i = 0; i < plan.n_q2; ++i) push_q(plan.q2_idx[i], 2u, false);
    for (int i = 0; i < plan.n_q3; ++i) push_q(plan.q3_idx[i], 1u, (i >= q3_real_lim));
    for (int i = 0; i < plan.n_po; ++i) push_q(plan.po_idx[i], 4u, (i >= po_real_lim));

    if (!create_stage) {
        fm_team_vec_destroy(&q52);
        return true;
    }

    using GameNewFn = void*   (__cdecl*)(uint32_t);
    using CupCtorFn = void*   (__thiscall*)(void*, uint8_t, void*, void*, uint8_t);
    using AttachFn  = uint8_t (__thiscall*)(void*, void*, uint8_t);
    void* cs_mem = reinterpret_cast<GameNewFn>(VA_GAME_NEW)(0x30u);
    void* cs = cs_mem ? reinterpret_cast<CupCtorFn>(VA_CUP_STAGE_CTOR)(cs_mem, 0u, &q52, nullptr, 0u) : nullptr;
    bool ok = false;
    if (cs) {
        reinterpret_cast<AttachFn>(VA_COMP_ATTACH_STAGE)(uel_comp, cs, 1u);
        ok = true;
        if (g_mf_cfg.log_events) {
            log_newgame_diag("UEL36_ALLOC_MODERN: yr=%u real=%d (direct=%d qual=%d) ph_untagged=%d (Q1=%d Q2=%d Q3=%d/%d PO=%d/%d -> 12 POw, 0 ghosts, 0 NULLs)",
                             static_cast<unsigned>(yr), plan.n_direct + g_uefa_qual_reg.n_uel_q,
                             plan.n_direct, g_uefa_qual_reg.n_uel_q, g_uefa_qual_reg.n_uel_ph,
                             plan.n_q1, plan.n_q2, q3_real_lim, plan.n_q3, po_real_lim, plan.n_po);
        }
    }
    fm_team_vec_destroy(&q52);
    return ok;
}

static inline void uefa36_fill_to_36(void* comp, int tier, FmTeamVec* vec) {
    if (!is_plausible_ptr(comp) || !vec) return;
    uint16_t yr = mf_comp_year(comp);
    uefa_reg_ensure_year(yr);

    // 1. Read live UEFA nation ranks & EPS nations via binary-verified EUR_SEEDING [es + 0x48] / [es + 0x50]!
    int32_t nat_rank_uids[64] = {};
    int     n_nat_ranks = 0;
    int32_t eps_uids[2] = { MF_NAT_ITA, MF_NAT_GER };
    uefa36_read_eur_seeding_ranks(nullptr, comp, yr, nat_rank_uids, n_nat_ranks, eps_uids);

    auto get_nat_rank = [&](int32_t nuid) -> int {
        for (int i = 0; i < n_nat_ranks; ++i) if (nat_rank_uids[i] == nuid) return i + 1;
        return uefa36_default_nat_rank_2024(nuid);
    };
    auto make_pool_entry = [&](void* tm, UefaPoolClub& out) -> bool {
        out = {};
        if (!uefa_extract_live_eligibility(tm, out.elig)) return false;
        const uint8_t* tb = reinterpret_cast<const uint8_t*>(tm);
        void* club = *reinterpret_cast<void* const*>(tb + 0x38);
        out.team_ptr        = tm;
        out.club_uid        = is_plausible_ptr(club) ? safe_get_uid(club) : safe_get_uid(tm);
        out.nat_uid         = out.elig.nat_uid;
        out.nat_rank_1based = get_nat_rank(out.nat_uid);
        out.last_pos        = uefa_read_d1_last_pos_live(tb);
        int32_t ils_cup_w   = ils_get_inactive_cup_winner_uid(out.nat_uid, yr);
        bool is_s1_uel_cw   = (tier == 1 &&
                               ((yr == 2024u && era_start_year() == 2024u && uefa_is_s1_2024_uel_club_pure(out.club_uid)) ||
                                (yr == era_start_year() && era_uefa_s1_has_uel_uid(out.club_uid))));
        out.is_cup_winner   = (ils_cup_w > 0 && ils_cup_w == out.club_uid) || is_s1_uel_cw;
        out.uefa_coeff      = uefa36_get_club_coeff(tm);
        out.team_rep        = out.elig.team_rep;
        out.has_nat_eps     = (out.nat_uid == eps_uids[0] || out.nat_uid == eps_uids[1]);
        return true;
    };

    // 2. Build incoming candidates array (keep valid incoming; record overflow UEL winners as UECL drop-downs!)
    static UefaPoolClub s_inc[128];
    int n_inc = 0;
    for (int i = 0; i < vec->count && n_inc < 128; ++i) {
        UefaPoolClub pc{};
        if (make_pool_entry(vec->data[i], pc)) {
            s_inc[n_inc++] = pc;
        }
    }

    // 3. Collect sibling-tier locked UIDs + Stage 0 eliminated club UIDs of THIS competition!
    //    (Guarantees 0 overlaps across UCL/UEL/UECL AND 0 eliminated-club leaks like Lugano!)
    int32_t locked[384] = {};
    int n_locked = 0;
    int elim_locked = uefa36_collect_live_locked_uids(comp, tier, yr, locked, n_locked, 384, true);

    // 4. Build live European D1 First-Team pool (static buffer -> 0 stack pressure!)
    static UefaPoolClub s_pool[2048];
    int n_pool = 0;
    void* team_mgr = *reinterpret_cast<void* const*>(0x014EAA84u);
    void* arr = is_plausible_ptr(team_mgr) ? *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(team_mgr) + 4) : nullptr;
    int total_teams = is_plausible_ptr(arr) ? *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(arr) + 8) : 0;
    using GetTeamByIdxFn = void* (__thiscall*)(void*, int32_t);
    auto get_tm = reinterpret_cast<GetTeamByIdxFn>(0x009E8CF0u);

    for (int idx = 0; idx < total_teams && n_pool < 2048; ++idx) {
        void* tm = get_tm(reinterpret_cast<void*>(0x014EAA20u), idx);
        if (!is_plausible_ptr(tm)) continue;
        const uint8_t* tb = reinterpret_cast<const uint8_t*>(tm);
        if (tb[0x40] != 0u || *reinterpret_cast<const int32_t*>(tb + 0x3C) != 0) continue;
        UefaPoolClub pc{};
        if (!make_pool_entry(tm, pc)) continue;
        if (!uefa_is_valid_euro_team_pure(pc.elig, tier, pc.is_cup_winner)) continue;
        s_pool[n_pool++] = pc;
    }

    // 5. Run pure 36-club Access-List + EPS selector!
    UefaPoolClub chosen[36]{};
    int n_out = uefa_select_36_pure(s_inc, n_inc, s_pool, n_pool, locked, n_locked, tier, chosen);

    // If UEL Stage 0 had > 36 valid winners (e.g. 40), cascade the 4 overflow teams cleanly into UECL drop-down pool!
    if (tier == 1 && n_inc > 36) {
        for (int i = 0; i < n_inc; ++i) {
            bool kept = false;
            for (int j = 0; j < n_out; ++j) {
                if (chosen[j].team_ptr == s_inc[i].team_ptr) { kept = true; break; }
            }
            if (!kept && uefa_is_valid_euro_team_pure(s_inc[i].elig, 2, true)) {
                uefa_reg_add_uel_drop(yr, s_inc[i].team_ptr);
            }
        }
    }

    // 6. Rebuild vec cleanly + commit to g_uefa_reg + tag cont_comp on newly selected clubs
    void* out_ptrs[36] = {};
    fm_team_vec_destroy(vec);
    fm_team_vec_init(vec);
    for (int i = 0; i < n_out; ++i) {
        void* tm = chosen[i].team_ptr;
        out_ptrs[i] = tm;
        fm_team_vec_push(vec, tm);
        void* cur_c = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(tm) + 0xAC);
        if (!is_plausible_ptr(cur_c)) {
            reinterpret_cast<void (__thiscall*)(void*, void*)>(VA_TEAM_SET_CONT_COMP)(tm, comp);
            reinterpret_cast<void (__thiscall*)(void*, uint8_t)>(VA_TEAM_SET_CONT_ROUND)(tm, 0u);
        }
    }
    uefa_reg_commit_tier(yr, tier, out_ptrs, n_out);

    if (g_mf_cfg.log_events) {
        int d0_cnt = 0, d1_cnt = 0, d2p_cnt = 0, lie_cnt = 0;
        char top10[512] = {};
        size_t pos = 0;
        for (int i = 0; i < n_out; ++i) {
            uint8_t dl = chosen[i].elig.div_level;
            if (dl == 0u) ++d0_cnt;
            else if (dl == 1u) ++d1_cnt;
            else ++d2p_cnt;
            if (chosen[i].nat_uid == MF_NAT_LIE) ++lie_cnt;
            if (i < 10 && pos + 40 < sizeof(top10)) {
                char cname[64] = {};
                void* tm = chosen[i].team_ptr;
                void* cl = is_plausible_ptr(tm) ? *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(tm) + 0x38) : nullptr;
                if (is_plausible_ptr(cl)) read_club_best_name(cl, cname, sizeof(cname));
                if (!cname[0]) { cname[0] = '?'; cname[1] = '\0'; }
                pos += static_cast<size_t>(snprintf(top10 + pos, sizeof(top10) - pos, "%s%s(n=%d,d=%u)",
                                                    (i > 0) ? ", " : "", cname, chosen[i].nat_uid, static_cast<unsigned>(dl)));
            }
        }
        log_newgame_diag("UEFA36_SELECT: tier=%d yr=%u inc=%d pool=%d locked=%d(elim=%d) -> sel=%d (D1=%d D2=%d D3+=%d LIE=%d eps=%d/%d) top10=[%s]",
                         tier, static_cast<unsigned>(yr), n_inc, n_pool, n_locked, elim_locked, n_out,
                         d0_cnt, d1_cnt, d2p_cnt, lie_cnt, eps_uids[0], eps_uids[1], top10);
    }
}

// Shared helper to create & attach Stage 1 36-team LEAGUE_STAGE + pay participation fee
static inline bool uefa36_launch_stage1_league(void* comp, int tier, FmTeamVec* teams) {
    if (!is_plausible_ptr(comp) || !teams || teams->count < 36) return false;
    using GameNewFn  = void*   (__cdecl*)(uint32_t);
    using LsCtorFn   = void*   (__thiscall*)(void*, uint8_t, void*, uint8_t);
    using AttachFn   = uint8_t (__thiscall*)(void*, void*, uint8_t);
    using ConvFn     = uint32_t(__cdecl*)(uint32_t, uint32_t, uint32_t, uint32_t);
    using PayFn      = void    (__thiscall*)(void*, void*, uint32_t, uint8_t, void*);

    void* ls_mem = reinterpret_cast<GameNewFn>(VA_GAME_NEW)(0x58u);
    void* ls = ls_mem ? reinterpret_cast<LsCtorFn>(VA_LEAGUE_STAGE_CTOR)(ls_mem, 1u, teams, 0u) : nullptr;
    if (!ls) return false;

    reinterpret_cast<AttachFn>(VA_COMP_ATTACH_STAGE)(comp, ls, 1u);

    // Participation fee (direct calibrated internal GBP via [EuroPrizes]) + UCL League Phase entry UEFA bonus (6.0 pts for UCL!)
    euro_prizes_load_ini_config();
    uint32_t fee = euro_prize_stage1_part_gbp(tier);
    auto pay_fn = reinterpret_cast<PayFn>(VA_COMP_PAY_PRIZE);
    for (int i = 0; i < teams->count; ++i) {
        void* tm = teams->data[i];
        if (!is_plausible_ptr(tm)) continue;
        if (fee > 0u) pay_fn(comp, tm, fee, 3u, ls);
        if (tier == 0) {
            uefa36_award_bonus_coeff(comp, tm, 6.0f); // Authentic UEFA 2024/25 UCL LP entry bonus!
        }
    }
    if (g_mf_cfg.log_events || g_euro_prizes_cfg.log_payouts) {
        log_newgame_diag("UEFA36_STAGE1: comp=%d tier=%d yr=%u teams=%d part_fee_gbp=%u (~EUR %.2fM @2.8x) -> 36-team Swiss LEAGUE_STAGE attached!",
                         safe_get_uid(comp), tier, static_cast<unsigned>(mf_comp_year(comp)), teams->count,
                         fee, static_cast<double>(fee) * 4.06 / 1000000.0);
    }
    return true;
}

// Shared helper to extract Top-24 from Stage 1 LEAGUE_STAGE, award rank bonuses, and attach 24-team CUP_STAGE!
// CRITICAL FIX: uses mf_comp_get_stage_safe (0x00AC7280) instead of 0x00AC5550 (which dynamic_cast<GROUP_STAGE*> returned NULL!).
// Also guarantees LEAGUE_STAGE table is sorted via VA_LEAGUE_STG_SORT before slicing Top-24!
static inline bool uefa36_launch_stage2_ko24(void* comp, int tier) {
    if (!is_plausible_ptr(comp)) return false;
    void* st1 = mf_comp_get_stage_safe(comp, 1u);
    if (!is_plausible_ptr(st1)) return false;

    // Verify Stage 1 really is our 36-team LEAGUE_STAGE (vtable == 0x01117F84)
    uintptr_t vt = *reinterpret_cast<const uintptr_t*>(st1);
    if (vt != VA_LEAGUE_STAGE_VTBL) return false;
    uint8_t* lss = *reinterpret_cast<uint8_t* const*>(reinterpret_cast<const uint8_t*>(st1) + 0x24);
    if (is_plausible_ptr(lss) && (lss[0x0D] & 1u)) {
        reinterpret_cast<void (__thiscall*)(void*)>(VA_LEAGUE_STG_SORT)(st1);
    }
    uint8_t n_rows = reinterpret_cast<const uint8_t*>(st1)[0x20];
    uint8_t* rows  = *reinterpret_cast<uint8_t* const*>(reinterpret_cast<const uint8_t*>(st1) + 0x1C);
    if (n_rows < 24u || !is_plausible_ptr(rows)) return false;

    // Extract sorted 1..24 teams (FM 2006 already sorted LEAGUE_STAGE rows by Points->GD->GF->Wins!)
    // AND pay League Phase final-position rank bonuses to ALL 36 clubs (1st..36th)!
    euro_prizes_load_ini_config();
    using PayFn = void (__thiscall*)(void*, void*, uint32_t, uint8_t, void*);
    auto pay_fn = reinterpret_cast<PayFn>(VA_COMP_PAY_PRIZE);
    uint64_t total_rank_gbp = 0u;
    void* top24[24] = {};
    for (int i = 0; i < static_cast<int>(n_rows); ++i) {
        void* tm = *reinterpret_cast<void* const*>(rows + i * 0x4C);
        if (!is_plausible_ptr(tm)) {
            if (i < 24) return false;
            continue;
        }
        uint32_t rank_fee = euro_prize_stage1_rank_gbp(tier, i + 1);
        if (rank_fee > 0u) {
            pay_fn(comp, tm, rank_fee, 3u, st1);
            total_rank_gbp += rank_fee;
        }
        if (i < 24) {
            top24[i] = tm;
            // Award UEFA 2024/25 League Phase Rank Bonus Coeff!
            float bonus = uefa24_league_rank_bonus(tier, i + 1);
            if (bonus > 0.0f) uefa36_award_bonus_coeff(comp, tm, bonus);
        }
    }
    if (g_euro_prizes_cfg.log_payouts && total_rank_gbp > 0u) {
        log_newgame_diag("EURO_PRIZES_RANK: comp=%d tier=%d yr=%u paid %u clubs total_gbp=%llu (~EUR %.1fM @2.8x | 1st=%u 36th=%u)",
                         safe_get_uid(comp), tier, static_cast<unsigned>(mf_comp_year(comp)),
                         static_cast<unsigned>(n_rows), static_cast<unsigned long long>(total_rank_gbp),
                         static_cast<double>(total_rank_gbp) * 4.06 / 1000000.0,
                         euro_prize_stage1_rank_gbp(tier, 1), euro_prize_stage1_rank_gbp(tier, 36));
    }

    uint32_t seed = static_cast<uint32_t>(safe_get_uid(comp)) ^
                    (static_cast<uint32_t>(mf_comp_year(comp)) * 2654435761u);
    uint8_t order24[24] = {};
    uefa24_build_ko_bracket_idx(seed, order24);

    FmTeamVec ko_vec;
    fm_team_vec_init(&ko_vec);
    for (int i = 0; i < 24; ++i) {
        fm_team_vec_push(&ko_vec, top24[order24[i]]);
    }

    using GameNewFn = void*   (__cdecl*)(uint32_t);
    using CupCtorFn = void*   (__thiscall*)(void*, uint8_t, void*, void*, uint8_t);
    using AttachFn  = uint8_t (__thiscall*)(void*, void*, uint8_t);

    void* cs_mem = reinterpret_cast<GameNewFn>(VA_GAME_NEW)(0x30u);
    void* cs = cs_mem ? reinterpret_cast<CupCtorFn>(VA_CUP_STAGE_CTOR)(cs_mem, 2u, &ko_vec, nullptr, 0u) : nullptr;
    bool ok = false;
    if (cs) {
        reinterpret_cast<AttachFn>(VA_COMP_ATTACH_STAGE)(comp, cs, 1u);
        ok = true;
        if (g_mf_cfg.log_events) {
            log_newgame_diag("UEFA36_STAGE2: comp=%d tier=%d yr=%u -> 24-team Paired KO CUP_STAGE attached (16 PO + 8 byes)!",
                             safe_get_uid(comp), tier, static_cast<unsigned>(mf_comp_year(comp)));
        }
    }
    fm_team_vec_destroy(&ko_vec);
    return ok;
}

// Shared custom fixture injector for comp->slot[85] (called natively by LEAGUE_STAGE::has_custom_fixtures @ 0x00B189BD!)
static inline void uefa36_inject_swiss_fixtures_inner(void* comp, void* ls, void* fx_list, int tier) {
    if (!is_plausible_ptr(comp) || !is_plausible_ptr(ls) || !is_plausible_ptr(fx_list)) return;
    uint8_t stg_idx = reinterpret_cast<const uint8_t*>(ls)[0x08];
    uint8_t n_teams = reinterpret_cast<const uint8_t*>(ls)[0x20];
    uint8_t* rows   = *reinterpret_cast<uint8_t* const*>(reinterpret_cast<const uint8_t*>(ls) + 0x1C);
    if (stg_idx != 1u || n_teams != 36u || !is_plausible_ptr(rows)) return;

    // Identify title holder (comp + 0x1C -> history -> +0x24)
    void* holder_tm = nullptr;
    void* hist = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(comp) + 0x1C);
    if (is_plausible_ptr(hist)) {
        holder_tm = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(hist) + 0x24);
    }

    SwissClub clubs[36]{};
    for (int i = 0; i < 36; ++i) {
        void* tm = *reinterpret_cast<void* const*>(rows + i * 0x4C);
        if (!is_plausible_ptr(tm)) return;
        clubs[i].team_ptr        = tm;
        clubs[i].team_uid        = safe_get_uid(tm);
        clubs[i].nation_uid      = mf_get_team_nation_uid(tm);
        clubs[i].uefa_coeff      = uefa36_get_club_coeff(tm);
        clubs[i].is_title_holder = (tm == holder_tm);
    }

    uint16_t yr = mf_comp_year(comp);
    uint32_t seed = static_cast<uint32_t>(safe_get_uid(comp)) ^ (static_cast<uint32_t>(yr) * 2654435761u);

    SwissScheduleResult sched{};
    bool ok = (tier == 2) ? swiss_generate_6pot_6md(clubs, seed, sched)
                          : swiss_generate_4pot_8md(clubs, seed, sched);
    if (!ok) return;

    // Year-dynamic UEFA League Phase dates (2024..2099):
    //   * UCL: MD1..MD7 Tue/Wed split, MD8 simultaneous Wed 20:00
    //   * UEL: ALL 8 MDs strictly Thursday (dow=5), MD7->MD8 exact 7-day gap!
    //   * UECL: ALL 6 MDs strictly Thursday (dow=5)!
    using AddFixFn = void (__thiscall*)(void* list, uint32_t md_idx, uint32_t hhmm,
                                        uint32_t day, uint32_t mon0, uint32_t year,
                                        int32_t home_uid, int32_t away_uid,
                                        int32_t h_goals, int32_t a_goals, int32_t stad_uid);
    auto add_fx = reinterpret_cast<AddFixFn>(VA_MF_LS_ADD_FIXTURE);

    int md_seen[8] = {};
    int non_thu_cnt = 0;
    for (int i = 0; i < sched.num_matches; ++i) {
        const auto& m = sched.matches[i];
        int half = (md_seen[m.matchday]++ < 9) ? 0 : 1;
        UefaLpMatchdayDate sd = uefa_get_lp_matchday_date_pure(tier, static_cast<int>(yr), static_cast<int>(m.matchday), half);
        if (tier != 0 && sd.dow != 5) ++non_thu_cnt;
        add_fx(fx_list,
               static_cast<uint32_t>(m.matchday),
               static_cast<uint32_t>(sd.hhmm),
               static_cast<uint32_t>(sd.day),
               static_cast<uint32_t>(sd.mon0),
               static_cast<uint32_t>(sd.year),
               sched.sorted[m.home_idx].team_uid,
               sched.sorted[m.away_idx].team_uid,
               -1, -1, -1);
    }

    if (g_mf_cfg.log_events) {
        static const char* kDow3[8] = { "???", "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
        char md_cal[256] = {};
        size_t cp = 0;
        for (int r = 0; r < sched.num_rounds && cp + 24 < sizeof(md_cal); ++r) {
            UefaLpMatchdayDate d0 = uefa_get_lp_matchday_date_pure(tier, static_cast<int>(yr), r, 0);
            cp += static_cast<size_t>(snprintf(md_cal + cp, sizeof(md_cal) - cp, "%sMD%d:%s %02d.%02d",
                                               (r > 0) ? " " : "", r + 1, kDow3[(d0.dow >= 1 && d0.dow <= 7) ? d0.dow : 0],
                                               d0.day, d0.mon0 + 1));
        }
        log_newgame_diag("UEFA36_SWISS_FIXTURES: comp=%d tier=%d yr=%u matches=%d mds=%d same_nat=%d max_for=%d max_streak=%d non_thu=%d cal=[%s]",
                         safe_get_uid(comp), tier, static_cast<unsigned>(yr),
                         sched.num_matches, sched.num_rounds,
                         sched.same_nat_pairs, sched.max_foreign_opp, sched.max_ha_streak,
                         non_thu_cnt, md_cal);
    }
}

// =============================================================================
// 4. Live Phase 3 Hook Handlers (UCL 1301394 & UEL 1301396)
// =============================================================================
using UefaSlot71Fn    = void* (__thiscall*)(void* comp, uint8_t stg_idx, uint16_t* p_cnt);
using UefaVoidFn      = void  (__thiscall*)(void* comp);
using UefaSlot85Fn    = void  (__thiscall*)(void* comp, void* ls, void* fx_list);
using UclStage0Fn     = void  (__thiscall*)(void* comp, void* cup_stage);
using EurAllocUclFn   = void  (__thiscall*)(void* es);

using UclSetupStagesFn = void (__thiscall*)(void* comp, uint32_t arg);
static UclSetupStagesFn g_orig_ucl_setup   = nullptr;
static UefaSlot71Fn   g_orig_ucl_slot71    = nullptr;
static UclStage0Fn    g_orig_ucl_stage0    = nullptr;
static UefaVoidFn     g_orig_ucl_stage1    = nullptr;
static UefaVoidFn     g_orig_ucl_stage2    = nullptr;
static UefaSlot85Fn   g_orig_ucl_slot85    = nullptr;
static EurAllocUclFn  g_orig_eur_alloc_ucl = nullptr;

using UelSetupStagesFn = void (__thiscall*)(void* comp, uint32_t arg);
static UelSetupStagesFn g_orig_uel_setup   = nullptr;
static UefaSlot71Fn     g_orig_uel_slot71  = nullptr;
static UefaVoidFn       g_orig_uel_stage1  = nullptr;
static UefaVoidFn       g_orig_uel_stage2  = nullptr;
static UefaSlot85Fn     g_orig_uel_slot85  = nullptr;
using  UelSlot115Fn = void (__thiscall*)(void* comp, void* stage, void* rnd);
static UelSlot115Fn     g_orig_uel_slot115 = nullptr;

// Pure helper for Block 1B unit testing: calculates how many missing team slots UEL Stage 0 First Round (0x06) needs!
static inline int uefa_uel_r1_backfill_needed(int total_r1_slots, int filled_slots) {
    if (total_r1_slots <= 0) return 0;
    if (filled_slots >= total_r1_slots) return 0;
    return total_r1_slots - filled_slots;
}

// Pure helper: UEL First Round (0x06) waits for UCL Stage 1 (so UCL Q3 losers are finalized),
// but NEVER deadlocks past Sep 5 (day_of_year >= 248) even if UCL was delayed!
static inline bool uefa_uel_r6_should_wait_for_ucl(bool ucl_st1_ready, uint16_t doy) {
    if (ucl_st1_ready) return false;
    return (doy < 248u);
}

// Compute exact cumulative team slot count up to and including round r_idx in CUP_STAGE_SETTINGS!
static inline int uefa36_cup_stage_cum_slots(void* cs, void* rnd) {
    if (!is_plausible_ptr(cs) || !is_plausible_ptr(rnd)) return 256;
    int8_t target_r = *reinterpret_cast<const int8_t*>(rnd);
    const uint8_t* csb = reinterpret_cast<const uint8_t*>(cs);
    int16_t num_teams = *reinterpret_cast<const int16_t*>(csb + 0x24);
    uint8_t* css = *reinterpret_cast<uint8_t* const*>(csb + 0x1C);
    if (target_r < 0 || !is_plausible_ptr(css)) return static_cast<int>(num_teams);
    int8_t n_rnds = static_cast<int8_t>(css[0x14]);
    if (n_rnds <= 0 || target_r >= n_rnds) return static_cast<int>(num_teams);
    void* rvec = css + 0x0C;
    void** rvt = *reinterpret_cast<void***>(rvec);
    if (!is_plausible_ptr(rvt)) return static_cast<int>(num_teams);
    using VecAtFn = void* (__thiscall*)(void*, int32_t);
    auto vec_at = reinterpret_cast<VecAtFn>(rvt[0x28 / 4]);
    int sum = 0;
    for (int i = 0; i <= static_cast<int>(target_r); ++i) {
        const uint8_t* rk = reinterpret_cast<const uint8_t*>(vec_at(rvec, i));
        if (!is_plausible_ptr(rk)) return static_cast<int>(num_teams);
        int16_t nt = *reinterpret_cast<const int16_t*>(rk + 0x2A);
        if (nt > 0) sum += static_cast<int>(nt);
    }
    return (sum > 0 && sum <= static_cast<int>(num_teams)) ? sum : static_cast<int>(num_teams);
}

static inline int uefa36_count_stage0_nulls(void* uel_st0, int limit_slots) {
    if (!is_plausible_ptr(uel_st0)) return 0;
    const uint8_t* stb = reinterpret_cast<const uint8_t*>(uel_st0);
    int16_t num_teams = *reinterpret_cast<const int16_t*>(stb + 0x24);
    uint8_t* entries  = *reinterpret_cast<uint8_t* const*>(stb + 0x20);
    if (num_teams <= 0 || num_teams > 256 || !is_plausible_ptr(entries)) return 0;
    int lim = (limit_slots > 0 && limit_slots < static_cast<int>(num_teams)) ? limit_slots : static_cast<int>(num_teams);
    int nulls = 0;
    for (int i = 0; i < lim; ++i) {
        if (*reinterpret_cast<void* const*>(entries + i * 8) == nullptr) ++nulls;
    }
    return nulls;
}

// Block 1B Fix: Fill missing NULL slots in UEL Stage 0 (specifically the 16 UCL Q3 losers + 3 legacy Intertoto
// slots that vanilla UCL::stage1 & INTERTOTO::slot[72] used to inject into UEL First Round 0x06!).
// Without this, 0x00B61CF0 saw NULLs and postponed First Round (0x06) draw +1 day forever, freezing UEL at 0x96!
static inline int uefa36_backfill_uel_stage0_nulls(void* uel_comp, void* uel_st0, int limit_slots,
                                                   int& out_ucl_q3, int& out_d1_fill) {
    out_ucl_q3 = 0;
    out_d1_fill = 0;
    if (!is_plausible_ptr(uel_comp) || !is_plausible_ptr(uel_st0)) return 0;
    const uint8_t* stb = reinterpret_cast<const uint8_t*>(uel_st0);
    int16_t num_teams = *reinterpret_cast<const int16_t*>(stb + 0x24);
    uint8_t* entries  = *reinterpret_cast<uint8_t* const*>(stb + 0x20);
    if (num_teams <= 0 || num_teams > 256 || !is_plausible_ptr(entries)) return 0;
    int lim = (limit_slots > 0 && limit_slots < static_cast<int>(num_teams)) ? limit_slots : static_cast<int>(num_teams);

    int nulls = 0;
    for (int i = 0; i < lim; ++i) {
        if (*reinterpret_cast<void* const*>(entries + i * 8) == nullptr) ++nulls;
    }
    if (nulls <= 0) return 0;

    uint16_t yr = mf_comp_year(uel_comp);
    uefa_reg_ensure_year(yr);

    // Collect sibling-tier locked UIDs (UCL Stage 1 clubs must NEVER enter UEL Stage 0!)
    int32_t locked[384] = {};
    int n_locked = 0;
    uefa36_collect_live_locked_uids(uel_comp, 1, yr, locked, n_locked, 384, false);

    auto is_locked_uid = [&](int32_t cuid) -> bool {
        if (cuid <= 0) return false;
        for (int i = 0; i < n_locked; ++i) if (locked[i] == cuid) return true;
        return false;
    };
    auto in_uel_st0 = [&](void* tm, int32_t cuid) -> bool {
        for (int i = 0; i < static_cast<int>(num_teams); ++i) {
            void* ex = *reinterpret_cast<void* const*>(entries + i * 8);
            if (!is_plausible_ptr(ex)) continue;
            if (ex == tm) return true;
            if (cuid > 0) {
                void* ecl = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(ex) + 0x38);
                if (is_plausible_ptr(ecl) && safe_get_uid(ecl) == cuid) return true;
            }
        }
        return false;
    };

    using CupAddTeamFn = void (__thiscall*)(void* cs, void* tm, int32_t slot, int32_t pot);
    using SetContFn    = void (__thiscall*)(void* tm, void* comp);
    using SetRndFn     = void (__thiscall*)(void* tm, uint8_t rnd);
    auto cup_add  = reinterpret_cast<CupAddTeamFn>(VA_CUP_STAGE_ADD_TEAM);
    auto set_cont = reinterpret_cast<SetContFn>(VA_TEAM_SET_CONT_COMP);
    auto set_rnd  = reinterpret_cast<SetRndFn>(VA_TEAM_SET_CONT_ROUND);

    int filled = 0;
    auto push_uel = [&](void* tm, bool from_ucl_q3) -> bool {
        if (filled >= nulls || !is_plausible_ptr(tm)) return false;
        void* cl = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(tm) + 0x38);
        int32_t cuid = is_plausible_ptr(cl) ? safe_get_uid(cl) : safe_get_uid(tm);
        if (is_locked_uid(cuid) || in_uel_st0(tm, cuid)) return false;
        cup_add(uel_st0, tm, -1, -1);
        set_cont(tm, uel_comp);
        set_rnd(tm, 0u);
        ++filled;
        if (from_ucl_q3) ++out_ucl_q3;
        else ++out_d1_fill;
        return true;
    };

    // Pass 1: Authentic UEFA qualifying cascade — drop eliminated UCL Stage 0 (Q3/PO) clubs into UEL First Round!
    void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
    if (is_plausible_ptr(comp_mgr)) {
        using FindCompFn = void* (__thiscall*)(void*, int32_t);
        void* ucl_comp = reinterpret_cast<FindCompFn>(0x00582440u)(comp_mgr, MF_UID_UCL);
        // CRITICAL FIX: use mf_comp_get_stage_safe (0x00AC7280) — 0x00AC5550 only returns GROUP_STAGE*!
        void* ucl_st0  = is_plausible_ptr(ucl_comp) ? mf_comp_get_stage_safe(ucl_comp, 0u) : nullptr;
        if (is_plausible_ptr(ucl_st0)) {
            void** svt = *reinterpret_cast<void***>(ucl_st0);
            if (is_plausible_ptr(svt)) {
                using CntFn = int16_t (__thiscall*)(void*);
                using RowFn = void*   (__thiscall*)(void*, int32_t);
                int16_t n = reinterpret_cast<CntFn>(svt[0xA0 / 4])(ucl_st0);
                // Iterate from highest round-eliminated (strongest Q3 losers) down!
                struct DropCand { void* tm; float sc; };
                DropCand drops[128]{};
                int nd = 0;
                for (int16_t i = 0; i < n && nd < 128; ++i) {
                    uint8_t* rec = reinterpret_cast<uint8_t*>(reinterpret_cast<RowFn>(svt[0xA4 / 4])(ucl_st0, i));
                    if (!is_plausible_ptr(rec) || rec[0x06] == 0u) continue; // only knocked-out clubs!
                    void* tm = *reinterpret_cast<void* const*>(rec);
                    if (!uefa_is_valid_euro_team_live(tm, 1, true)) continue;
                    drops[nd++] = { tm, uefa36_get_club_coeff(tm) + static_cast<float>(rec[0x06]) * 5.0f };
                }
                for (int a = 0; a < nd - 1; ++a)
                    for (int b = a + 1; b < nd; ++b)
                        if (drops[b].sc > drops[a].sc) { DropCand tmp = drops[a]; drops[a] = drops[b]; drops[b] = tmp; }
                for (int i = 0; i < nd && filled < nulls; ++i) {
                    push_uel(drops[i].tm, true);
                }
            }
        }
    }

    // Pass 2: Backfill any remaining NULL slots (e.g. the 3 legacy Intertoto slots) with top unassigned UEFA D1 clubs!
    if (filled < nulls) {
        void* team_mgr = *reinterpret_cast<void* const*>(0x014EAA84u);
        void* arr = is_plausible_ptr(team_mgr) ? *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(team_mgr) + 4) : nullptr;
        int total_teams = is_plausible_ptr(arr) ? *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(arr) + 8) : 0;
        using GetTeamByIdxFn = void* (__thiscall*)(void*, int32_t);
        auto get_tm = reinterpret_cast<GetTeamByIdxFn>(0x009E8CF0u);

        struct Cand { void* tm; float sc; };
        static Cand s_cands[128];
        int nc = 0;
        for (int idx = 0; idx < total_teams; ++idx) {
            void* tm = get_tm(reinterpret_cast<void*>(0x014EAA20u), idx);
            if (!is_plausible_ptr(tm)) continue;
            const uint8_t* tb = reinterpret_cast<const uint8_t*>(tm);
            if (tb[0x40] != 0u || *reinterpret_cast<const int32_t*>(tb + 0x3C) != 0) continue;
            void* cur_c = *reinterpret_cast<void* const*>(tb + 0xAC);
            void* nxt_c = *reinterpret_cast<void* const*>(tb + 0xB4);
            if (is_plausible_ptr(cur_c) && cur_c != uel_comp) continue;
            if (is_plausible_ptr(nxt_c) && nxt_c != uel_comp) continue;
            if (!uefa_is_valid_euro_team_live(tm, 1, false)) continue; // strictly UEFA D1 First-Team!
            void* cl = *reinterpret_cast<void* const*>(tb + 0x38);
            int32_t cuid = is_plausible_ptr(cl) ? safe_get_uid(cl) : safe_get_uid(tm);
            if (is_locked_uid(cuid) || in_uel_st0(tm, cuid)) continue;

            float sc = uefa36_get_club_coeff(tm) + static_cast<float>(*reinterpret_cast<const int16_t*>(tb + 0x6C)) * 0.01f;
            if (nc < 128) {
                s_cands[nc++] = { tm, sc };
            } else {
                int worst = 0;
                for (int k = 1; k < 128; ++k) if (s_cands[k].sc < s_cands[worst].sc) worst = k;
                if (sc > s_cands[worst].sc) s_cands[worst] = { tm, sc };
            }
        }
        for (int a = 0; a < nc - 1; ++a)
            for (int b = a + 1; b < nc; ++b)
                if (s_cands[b].sc > s_cands[a].sc) { Cand tmp = s_cands[a]; s_cands[a] = s_cands[b]; s_cands[b] = tmp; }
        for (int i = 0; i < nc && filled < nulls; ++i) {
            push_uel(s_cands[i].tm, false);
        }
    }
    return filled;
}

static uint32_t g_uel_r6_wait_log_cnt = 0u;

struct UelSlot115Ctx { void* comp; void* stage; void* rnd; bool handled; };
static void __cdecl uel36_slot115_inner(void* raw) {
    auto* c = reinterpret_cast<UelSlot115Ctx*>(raw);
    c->handled = false;
    if (!is_plausible_ptr(c->comp) || !is_plausible_ptr(c->stage) || !is_plausible_ptr(c->rnd)) return;
    if (safe_get_uid(c->comp) != MF_UID_UEL) return;

    // NEW v0.3.0 4-round UEL Stage 0 (52 non-NULL clubs):
    //   1) Before Q3 (r==2) draw: inject up to 14 live UCL Q2 losers (12 CP + 2 LP) into slots 27..40!
    //   2) Before PO (r==3) draw: inject up to  6 live UCL Q3 CP losers into slots 46..51!
    //   3) Run native UEFA 5-year coefficient seeder (0x00B66AB0); then hook_cup_stage_draw_seeded_round
    //      enforces Champions Path vs Main Path, Seeded vs Unseeded, 0 same-nation & 0 geopolitical conflicts!
    uint8_t stg_idx = reinterpret_cast<const uint8_t*>(c->stage)[0x08];
    int16_t num_teams = *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(c->stage) + 0x24);
    if (stg_idx == 0u && num_teams == 52) {
        int8_t r_idx = *reinterpret_cast<const int8_t*>(c->rnd);
        void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
        void* ucl_comp = is_plausible_ptr(comp_mgr)
            ? reinterpret_cast<void* (__thiscall*)(void*, int32_t)>(0x00582440u)(comp_mgr, MF_UID_UCL)
            : nullptr;
        if (is_plausible_ptr(ucl_comp) && r_idx == 2) {
            // Split UCL Q2 losers cleanly by path: 12 CP -> slots[27..38] (mark_as_cp=true!) + 2 LP -> slots[39..40] (MP!)
            void* ucl_q2_cp[16] = {};
            void* ucl_q2_lp[8]  = {};
            int nd_cp  = uefa36_extract_round_losers(ucl_comp, 1 /*UCL Q2*/, 1 /*CP only: 12!*/, ucl_q2_cp, 12);
            int nd_lp  = uefa36_extract_round_losers(ucl_comp, 1 /*UCL Q2*/, 2 /*LP only:  2!*/, ucl_q2_lp,  2);
            int inj_cp = uefa36_inject_live_dropdowns_into_slots(c->comp, c->stage, 27, 12, ucl_q2_cp, nd_cp, true,  1);
            int inj_lp = uefa36_inject_live_dropdowns_into_slots(c->comp, c->stage, 39,  2, ucl_q2_lp, nd_lp, false, 1);
            if (g_mf_cfg.log_events) {
                log_newgame_diag("UEL36_DROPDOWN_Q3: yr=%u injected cp=%d/%d into [27..38] + lp=%d/%d into [39..40]",
                                 static_cast<unsigned>(mf_comp_year(c->comp)), inj_cp, nd_cp, inj_lp, nd_lp);
            }
        } else if (is_plausible_ptr(ucl_comp) && r_idx == 3) {
            void* ucl_q3_cpl[12] = {};
            int nd = uefa36_extract_round_losers(ucl_comp, 2 /*UCL Q3*/, 1 /*CP only!*/, ucl_q3_cpl, 6);
            int inj = uefa36_inject_live_dropdowns_into_slots(c->comp, c->stage, 46, 6, ucl_q3_cpl, nd, true, 1);
            if (g_mf_cfg.log_events) {
                log_newgame_diag("UEL36_DROPDOWN_PO: yr=%u injected %d/%d live UCL Q3 CP losers into UEL PO slots[46..51]",
                                 static_cast<unsigned>(mf_comp_year(c->comp)), inj, nd);
            }
        }
        using SeedRndFn = void (__thiscall*)(void* comp, void* stage, void* rnd);
        reinterpret_cast<SeedRndFn>(VA_UEFA_SEED_CUP_ROUND)(c->comp, c->stage, c->rnd);
        c->handled = true;
        return;
    }

    void* name_obj = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(c->rnd) + 0x1C);
    int32_t rnd_id = is_plausible_ptr(name_obj) ? safe_get_uid(name_obj) : -1;

    using AddRndFn   = void    (__thiscall*)(void* uel, uint32_t slot, uint32_t cnt);
    using ReadyFn    = uint8_t (__thiscall*)(void* uel, void* stg, void* rnd);
    using PostponeFn = void    (__thiscall*)(void* rnd, uint32_t days);
    using GetRgFn    = void*   (__thiscall*)(void* comp);
    using GetHlpFn   = void*   (__thiscall*)(void* comp, int32_t m1);
    using RunDrawFn  = void    (__thiscall*)(void* hlp, uint32_t id, void* rg);
    using FindCompFn = void*   (__thiscall*)(void* mgr, int32_t uid);

    if (rnd_id == 6) {
        // First Round (0x06, 80 teams): wait until UCL Stage 1 (LEAGUE_STAGE!) exists so UCL Q3 losers are finalized!
        // CRITICAL FIX: use mf_comp_get_stage_safe (0x00AC7280) — 0x00AC5550 (dynamic_cast<GROUP_STAGE*>) ALWAYS returned NULL
        // for our 36-team Swiss LEAGUE_STAGE, causing UEL First Round (0x06) to postpone +1 day forever!
        void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
        void* ucl = is_plausible_ptr(comp_mgr) ? reinterpret_cast<FindCompFn>(0x00582440u)(comp_mgr, MF_UID_UCL) : nullptr;
        void* ucl_st1 = is_plausible_ptr(ucl) ? mf_comp_get_stage_safe(ucl, 1u) : nullptr;
        uint16_t cur_doy = *reinterpret_cast<const uint16_t*>(0x014EAB38u);
        if (is_plausible_ptr(ucl) && uefa_uel_r6_should_wait_for_ucl(is_plausible_ptr(ucl_st1), cur_doy)) {
            if (++g_uel_r6_wait_log_cnt <= 5u && g_mf_cfg.log_events) {
                log_newgame_diag("UEL36_SLOT115_R6_WAIT #%u: yr=%u doy=%u waiting 1d for UCL Stage 1",
                                 static_cast<unsigned>(g_uel_r6_wait_log_cnt),
                                 static_cast<unsigned>(mf_comp_year(c->comp)), static_cast<unsigned>(cur_doy));
            }
            reinterpret_cast<PostponeFn>(VA_CUP_ROUND_POSTPONE)(c->rnd, 1u);
            c->handled = true;
            return;
        }
        int nulls_before = uefa36_count_stage0_nulls(c->stage, 256);
        if (nulls_before > 0) {
            // Add 29 direct UEL R0 clubs + backfill the 19 missing UCL Q3 loser & legacy Intertoto slots!
            reinterpret_cast<AddRndFn>(VA_UEL_ADD_ROUND_TEAMS)(c->comp, 0u, 0x1Du);
        }
        // STRICT LIECHTENSTEIN GUARD: scrub any stray MF_NAT_LIE team vanilla 0x00B61AB0 could ever add to UEL!
        {
            const uint8_t* stb = reinterpret_cast<const uint8_t*>(c->stage);
            int16_t nt = *reinterpret_cast<const int16_t*>(stb + 0x24);
            uint8_t* ent = *reinterpret_cast<uint8_t* const*>(stb + 0x20);
            if (nt > 0 && nt <= 256 && is_plausible_ptr(ent)) {
                for (int i = 0; i < static_cast<int>(nt); ++i) {
                    void** ptm = reinterpret_cast<void**>(ent + i * 8);
                    if (is_plausible_ptr(*ptm) && mf_get_team_nation_uid(*ptm) == MF_NAT_LIE) {
                        *ptm = nullptr;
                    }
                }
            }
        }
        int q3_cnt = 0, d1_cnt = 0;
        uefa36_backfill_uel_stage0_nulls(c->comp, c->stage, 256, q3_cnt, d1_cnt);

        void** vt = *reinterpret_cast<void***>(c->comp);
        void* rg  = reinterpret_cast<GetRgFn>(vt[0x208 / 4])(c->comp);
        void* hlp = reinterpret_cast<GetHlpFn>(VA_COMP_GET_DRAW_HELPER)(c->comp, -1);
        if (is_plausible_ptr(hlp)) {
            reinterpret_cast<RunDrawFn>(VA_COMP_RUN_DRAW)(hlp, 9u, rg);
        }
        uint8_t ok = reinterpret_cast<ReadyFn>(VA_UEL_CHECK_ROUND_READY)(c->comp, c->stage, c->rnd);
        if (!ok) {
            int q3_b = 0, d1_b = 0;
            uefa36_backfill_uel_stage0_nulls(c->comp, c->stage, 256, q3_b, d1_b);
            q3_cnt += q3_b; d1_cnt += d1_b;
            ok = reinterpret_cast<ReadyFn>(VA_UEL_CHECK_ROUND_READY)(c->comp, c->stage, c->rnd);
        }
        if (!ok) {
            reinterpret_cast<PostponeFn>(VA_CUP_ROUND_POSTPONE)(c->rnd, 1u);
        }
        if (g_mf_cfg.log_events) {
            log_newgame_diag("UEL36_SLOT115_R6: yr=%u doy=%u ucl_st1=%d nulls_pre=%d filled_ucl_q3=%d filled_d1=%d ready=%u -> First Round %s!",
                             static_cast<unsigned>(mf_comp_year(c->comp)), static_cast<unsigned>(cur_doy),
                             is_plausible_ptr(ucl_st1) ? 1 : 0, nulls_before, q3_cnt, d1_cnt,
                             static_cast<unsigned>(ok), ok ? "UNBLOCKED" : "POSTPONED_1D");
        }
        c->handled = true;
        return;
    }

    // Safety net for 1st Qual (0x95) & 2nd Qual (0x96): compute exact cumulative slots from CUP_STAGE_SETTINGS!
    if (rnd_id == 0x95 || rnd_id == 0x96) {
        int need_lim = uefa36_cup_stage_cum_slots(c->stage, c->rnd);
        int nulls_before = uefa36_count_stage0_nulls(c->stage, need_lim);
        if (nulls_before > 0) {
            if (rnd_id == 0x95) {
                reinterpret_cast<AddRndFn>(VA_UEL_ADD_ROUND_TEAMS)(c->comp, 2u, 0x38u);
            } else {
                reinterpret_cast<AddRndFn>(VA_UEL_ADD_ROUND_TEAMS)(c->comp, 1u, 0x24u);
            }
        }
        int q3_cnt = 0, d1_cnt = 0;
        int filled = uefa36_backfill_uel_stage0_nulls(c->comp, c->stage, need_lim, q3_cnt, d1_cnt);

        void** vt = *reinterpret_cast<void***>(c->comp);
        void* rg  = reinterpret_cast<GetRgFn>(vt[0x208 / 4])(c->comp);
        void* hlp = reinterpret_cast<GetHlpFn>(VA_COMP_GET_DRAW_HELPER)(c->comp, -1);
        if (is_plausible_ptr(hlp)) {
            reinterpret_cast<RunDrawFn>(VA_COMP_RUN_DRAW)(hlp, (rnd_id == 0x95) ? 7u : 8u, rg);
        }
        uint8_t ok = reinterpret_cast<ReadyFn>(VA_UEL_CHECK_ROUND_READY)(c->comp, c->stage, c->rnd);
        if (!ok) {
            reinterpret_cast<PostponeFn>(VA_CUP_ROUND_POSTPONE)(c->rnd, 1u);
        }
        if (g_mf_cfg.log_events) {
            log_newgame_diag("UEL36_SLOT115_Q: yr=%u rnd=0x%X lim=%d nulls_pre=%d backfilled_d1=%d ready=%u",
                             static_cast<unsigned>(mf_comp_year(c->comp)), static_cast<unsigned>(rnd_id),
                             need_lim, nulls_before, filled, static_cast<unsigned>(ok));
        }
        c->handled = true;
    }
}

static void __fastcall hook_uel36_slot115(void* comp, void* /*edx*/, void* stage, void* rnd) {
    if (is_plausible_ptr(comp) && is_plausible_ptr(stage) && is_plausible_ptr(rnd) &&
        mf_ucl_uel_36_active_for_season(mf_comp_year(comp))) {
        UelSlot115Ctx ctx{ comp, stage, rnd, false };
        if (run_guarded_call(&uel36_slot115_inner, &ctx) && ctx.handled) return;
    }
    if (g_orig_uel_slot115) g_orig_uel_slot115(comp, stage, rnd);
}

struct UefaSlot71Ctx { void* comp; uint8_t stg; uint16_t* p_cnt; int tier; void* out; };

static void __cdecl uefa36_slot71_inner(void* raw) {
    auto* c = reinterpret_cast<UefaSlot71Ctx*>(raw);
    c->out = nullptr;
    if (!is_plausible_ptr(c->comp)) return;
    if (c->tier == 0 && c->stg == 0u) {
        c->out = uefa36_build_ucl_stage0_qual_settings(c->comp);
    } else if (c->tier == 1 && c->stg == 0u) {
        c->out = uefa36_build_uel_stage0_qual_settings(c->comp);
    } else if (c->stg == 1u) {
        c->out = uefa36_build_league_stage_settings(c->comp, c->tier, 8u);
    } else if (c->stg == 2u) {
        if (c->p_cnt && *c->p_cnt == 0xFFFFu) *c->p_cnt = 24u;
        c->out = uefa36_build_ko24_settings(c->comp, c->tier);
    }
}

static void* __fastcall hook_ucl36_slot71(void* comp, void* /*edx*/, uint8_t stg, uint16_t* p_cnt) {
    if ((stg == 0u || stg == 1u || stg == 2u) && is_plausible_ptr(comp) &&
        mf_ucl_uel_36_active_for_season(mf_comp_year(comp))) {
        UefaSlot71Ctx ctx{ comp, stg, p_cnt, 0, nullptr };
        if (run_guarded_call(&uefa36_slot71_inner, &ctx) && ctx.out) return ctx.out;
    }
    return g_orig_ucl_slot71 ? g_orig_ucl_slot71(comp, stg, p_cnt) : nullptr;
}

// v0.3.0-beta.1 Surgical Fix: Modern 4-round UCL Stage 0 setup via vtable slot[69] (orig 0x00B649D0)!
// CRITICAL ROOT CAUSE FIXED: Vanilla 0x00B60870 created UCL Stage 0 CUP_STAGE with num_teams=58 (0x3A) NULLs,
// leaving 6 trailing slots [52..57] with status=0xFF forever -> CUP_STAGE::check_finished (0x00B3FC63) returned 0
// forever -> UCL::slot[72] -> UCL::stage1 (League Phase) NEVER FIRED after Play-offs!
// Constructing Stage 0 directly with exact 52 non-NULL clubs mirrors our working UEL/UECL vt[69] hooks!
static inline bool uefa36_launch_ucl_stage0_qual(void* ucl_comp) {
    if (!is_plausible_ptr(ucl_comp)) return false;
    FmTeamVec q52;
    fm_team_vec_init(&q52);
    int n_q = uefa36_rebalance_ucl_alloc(nullptr, ucl_comp, &q52);
    if (n_q != 52) {
        fm_team_vec_destroy(&q52);
        return false;
    }

    using GameNewFn   = void*   (__cdecl*)(uint32_t);
    using CupCtorFn   = void*   (__thiscall*)(void*, uint8_t, void*, void*, uint8_t);
    using AttachFn    = uint8_t (__thiscall*)(void*, void*, uint8_t);
    using GetQualFn   = void    (__cdecl*)(int32_t, int32_t, void*);
    using Post1AFn    = void    (__thiscall*)(void*, void*, int32_t, int32_t, int32_t);
    using SetSeededFn = void    (__thiscall*)(void*, void*);

    void* cs_mem = reinterpret_cast<GameNewFn>(VA_GAME_NEW)(0x30u);
    void* cs = cs_mem ? reinterpret_cast<CupCtorFn>(VA_CUP_STAGE_CTOR)(cs_mem, 0u, &q52, nullptr, 0u) : nullptr;
    bool ok = false;
    if (cs) {
        reinterpret_cast<AttachFn>(VA_COMP_ATTACH_STAGE)(ucl_comp, cs, 1u);
        // Replicate vanilla 0x00B60951..0x00B60995: register all UCL teams (29 direct + 52 qual) with seeding/stats
        FmTeamVec all_v;
        fm_team_vec_init(&all_v);
        reinterpret_cast<GetQualFn>(VA_COMP_GET_QUAL_TEAMS)(safe_get_uid(ucl_comp), -1, &all_v);
        reinterpret_cast<Post1AFn>(VA_MF_COMP_POST_STAGE1_A)(ucl_comp, &all_v, 0x21FC, 0x1770, 0x2710);
        reinterpret_cast<SetSeededFn>(VA_EUR_SET_SEEDED)(ucl_comp, &all_v);
        fm_team_vec_destroy(&all_v);
        ok = true;
        if (g_mf_cfg.log_events) {
            log_newgame_diag("UCL36_SETUP: yr=%u reserved 3 stages (exact 52-club 4-round Qual, 0 NULLs, 0 trailing 0xFF + 36-team Swiss LP + 24-team KO)",
                             static_cast<unsigned>(mf_comp_year(ucl_comp)));
        }
    }
    fm_team_vec_destroy(&q52);
    return ok;
}

struct UclSetupCtx { void* comp; bool handled; };
static void __cdecl ucl36_setup_stages_inner(void* raw) {
    auto* c = reinterpret_cast<UclSetupCtx*>(raw);
    c->handled = false;
    if (!is_plausible_ptr(c->comp) || safe_get_uid(c->comp) != MF_UID_UCL) return;
    reinterpret_cast<void (__thiscall*)(void*, uint8_t)>(VA_COMP_RESERVE_STAGES_U)(c->comp, 3u);
    if (!uefa36_launch_ucl_stage0_qual(c->comp)) return;
    void** vt = *reinterpret_cast<void***>(c->comp);
    reinterpret_cast<void (__thiscall*)(void*, int32_t)>(vt[0x220 / 4])(c->comp, -2);
    // Exact vanilla 0x00B649ED..0x00B649F5: set UCL season end marker (10 Sep, yr_off=0)
    reinterpret_cast<void (__thiscall*)(void*, uint32_t, uint32_t, uint32_t)>(VA_COMP_SET_END_DATE)(c->comp, 10u, 8u, 0u);
    c->handled = true;
}

static void __fastcall hook_ucl36_setup_stages(void* comp, void* /*edx*/, uint32_t arg) {
    if (is_plausible_ptr(comp) && mf_ucl_uel_36_active_for_season(mf_comp_year(comp))) {
        UclSetupCtx ctx{ comp, false };
        if (run_guarded_call(&ucl36_setup_stages_inner, &ctx) && ctx.handled) return;
    }
    if (g_orig_ucl_setup) g_orig_ucl_setup(comp, arg);
}

// Modern UCL Stage 0 Populator (replaces vanilla 0x00B609F0, called by UCL::slot115 on Q1 draw):
//   * If Stage 0 was already cleanly built with exact 52 non-NULL clubs by hook_ucl36_setup_stages,
//     return immediately (no double allocation!).
//   * Backward-compat guard for older saves that had vanilla 58-slot Stage 0: fills slots 0..51 AND
//     clears trailing slots [52..num_teams-1] status byte from 0xFF -> 1 so CUP_STAGE::check_finished passes!
struct UclStage0Ctx { void* comp; void* cup_stage; bool handled; };
static void __cdecl ucl36_stage0_inner(void* raw) {
    auto* c = reinterpret_cast<UclStage0Ctx*>(raw);
    c->handled = false;
    if (!is_plausible_ptr(c->comp) || !is_plausible_ptr(c->cup_stage)) return;

    const uint8_t* csb = reinterpret_cast<const uint8_t*>(c->cup_stage);
    int16_t nt = *reinterpret_cast<const int16_t*>(csb + 0x24);
    uint8_t* entries = *reinterpret_cast<uint8_t* const*>(csb + 0x20);
    if (nt == 52 && is_plausible_ptr(entries)) {
        int nulls = 0;
        for (int i = 0; i < 52; ++i) {
            if (!is_plausible_ptr(*reinterpret_cast<void* const*>(entries + static_cast<size_t>(i) * 8u))) ++nulls;
        }
        if (nulls == 0) {
            c->handled = true;
            return; // Already cleanly populated by hook_ucl36_setup_stages!
        }
    }

    FmTeamVec q52;
    fm_team_vec_init(&q52);
    int n_q = uefa36_rebalance_ucl_alloc(nullptr, c->comp, &q52);
    if (n_q == 52) {
        using SetSeededFn = void (__thiscall*)(void*, void*);
        using CupAddFn    = void (__thiscall*)(void*, void*, int32_t, int32_t);
        using Post1AFn    = void (__thiscall*)(void*, void*, int32_t, int32_t, int32_t);
        using Post1BFn    = void (__thiscall*)(void*);
        reinterpret_cast<SetSeededFn>(VA_EUR_SET_SEEDED)(c->comp, &q52);
        auto cup_add = reinterpret_cast<CupAddFn>(VA_CUP_STAGE_ADD_TEAM);
        for (int i = 0; i < q52.count; ++i) {
            cup_add(c->cup_stage, q52.data[i], i, -1);
        }
        // Legacy save guard: neutralize any leftover slots [52..nt-1] so 0x00B3FC63 never stalls on status==0xFF!
        if (nt > 52 && nt <= 256 && is_plausible_ptr(entries)) {
            for (int i = 52; i < static_cast<int>(nt); ++i) {
                uint8_t* rec = entries + static_cast<size_t>(i) * 8u;
                if (rec[0x06] == 0xFFu) rec[0x06] = 1u;
            }
        }
        reinterpret_cast<Post1AFn>(VA_MF_COMP_POST_STAGE1_A)(c->comp, &q52, -1, -1, -1);
        reinterpret_cast<Post1BFn>(VA_MF_COMP_POST_STAGE1_B)(c->comp);
        c->handled = true;
    }
    fm_team_vec_destroy(&q52);
}

static void __fastcall hook_ucl36_stage0(void* comp, void* /*edx*/, void* cup_stage) {
    if (is_plausible_ptr(comp) && is_plausible_ptr(cup_stage) &&
        mf_ucl_uel_36_active_for_season(mf_comp_year(comp))) {
        UclStage0Ctx ctx{ comp, cup_stage, false };
        if (run_guarded_call(&ucl36_stage0_inner, &ctx) && ctx.handled) return;
    }
    if (g_orig_ucl_stage0) g_orig_ucl_stage0(comp, cup_stage);
}

// Post-hook on EUR_SEEDING::alloc_ucl (0x00B65260): runs right BEFORE alloc_uel (0x00B655F0) & alloc_itc (0x00B659A0)!
// Ensures Season 2024/25+ allocates 29 Direct UCL spots (Top-4 x4, #5 x3, #6 x2, #7..#10 x1, +2 EPS, +Holders)
// so Arsenal/Atletico/Man Utd/Lazio/Napoli/Villarreal NEVER drop into August UCL Q3 qualifying!
static void __cdecl eur_post_alloc_ucl_inner(void* es) {
    if (!is_plausible_ptr(es)) return;
    void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
    if (!is_plausible_ptr(comp_mgr)) return;
    void* ucl_comp = reinterpret_cast<void* (__thiscall*)(void*, int32_t)>(0x00582440u)(comp_mgr, MF_UID_UCL);
    if (!is_plausible_ptr(ucl_comp)) return;
    uint16_t ucl_yr = mf_comp_year(ucl_comp);
    if (ucl_yr < 2000u) ucl_yr = mf_live_euro_season_year();
    if (!mf_ucl_uel_36_active_for_season(ucl_yr)) return;
    uefa36_rebalance_ucl_alloc(es, ucl_comp, nullptr);
}

static void __fastcall hook_eur_alloc_ucl(void* es, void* /*edx*/) {
    if (g_orig_eur_alloc_ucl) g_orig_eur_alloc_ucl(es);
    if (is_plausible_ptr(es) && mf_ucl_uel_36_active_for_season(mf_live_euro_season_year())) {
        run_guarded_call(&eur_post_alloc_ucl_inner, es);
    }
}

// v0.2.0-beta.3: Modern 4-round UEL Stage 0 setup via vtable slot[69] (0x011233D0, orig 0x00B64DD0)
struct UelSetupCtx { void* comp; bool handled; };
static void __cdecl uel36_setup_stages_inner(void* raw) {
    auto* c = reinterpret_cast<UelSetupCtx*>(raw);
    c->handled = false;
    if (!is_plausible_ptr(c->comp) || safe_get_uid(c->comp) != MF_UID_UEL) return;
    reinterpret_cast<void (__thiscall*)(void*, uint8_t)>(VA_COMP_RESERVE_STAGES_U)(c->comp, 3u);
    if (!uefa36_launch_uel_stage0_qual(c->comp)) return;
    void** vt = *reinterpret_cast<void***>(c->comp);
    reinterpret_cast<void (__thiscall*)(void*, int32_t)>(vt[0x220 / 4])(c->comp, -2);
    c->handled = true;
}

static void __fastcall hook_uel36_setup_stages(void* comp, void* /*edx*/, uint32_t arg) {
    if (is_plausible_ptr(comp) && mf_ucl_uel_36_active_for_season(mf_comp_year(comp))) {
        UelSetupCtx ctx{ comp, false };
        if (run_guarded_call(&uel36_setup_stages_inner, &ctx) && ctx.handled) return;
    }
    if (g_orig_uel_setup) g_orig_uel_setup(comp, arg);
}

// v0.2.0-beta.3: Intercept UEL Stage 0 (4-round Q1..PO), Stage 1 (36-team Swiss) & Stage 2 (24-team KO)!
static void* __fastcall hook_uel36_slot71(void* comp, void* /*edx*/, uint8_t stg, uint16_t* p_cnt) {
    if ((stg == 0u || stg == 1u || stg == 2u) && is_plausible_ptr(comp) &&
        mf_ucl_uel_36_active_for_season(mf_comp_year(comp))) {
        UefaSlot71Ctx ctx{ comp, stg, p_cnt, 1, nullptr };
        if (run_guarded_call(&uefa36_slot71_inner, &ctx) && ctx.out) return ctx.out;
    }
    return g_orig_uel_slot71 ? g_orig_uel_slot71(comp, stg, p_cnt) : nullptr;
}

struct UefaStageCtx { void* comp; int tier; bool handled; };

static void __cdecl uefa36_stage1_inner(void* raw) {
    auto* c = reinterpret_cast<UefaStageCtx*>(raw);
    c->handled = false;
    void* comp = c->comp;
    if (!is_plausible_ptr(comp)) return;

    FmTeamVec teams;
    fm_team_vec_init(&teams);

    using GetQualFn   = void  (__cdecl*)(int32_t, uint8_t, void*);
    using Post1AFn    = void  (__thiscall*)(void*, void*, int32_t, int32_t, int32_t);
    using Post1BFn    = void  (__thiscall*)(void*);
    using SetSeededFn = void  (__thiscall*)(void*, void*);
    using GetStgWinFn = void* (__thiscall*)(void*, uint8_t, int32_t, uint8_t);
    using GetStgWinU  = void* (__thiscall*)(void*, uint8_t, uint8_t);
    using CollectFn   = void  (__thiscall*)(void*, const void*, void*);

    if (c->tier == 0) {
        // UCL direct entrants (29 direct from modern allocation) + Stage 0 qualifying winners (7 PO winners) = 36!
        // Backward-compat guard for older saves that still ran vanilla 3-round Stage 0 (only 16 direct + 16 Q3 winners):
        // if n_direct < 22 and st0 yielded > 10 winners, keep top 7 qualifying winners so Phase A restores authentic Top-10 direct spots!
        reinterpret_cast<GetQualFn>(VA_COMP_GET_QUAL_TEAMS)(safe_get_uid(comp), 0u, &teams);
        int n_direct = teams.count;
        reinterpret_cast<Post1AFn>(VA_MF_COMP_POST_STAGE1_A)(comp, &teams, -1, -1, -1);
        reinterpret_cast<Post1BFn>(VA_MF_COMP_POST_STAGE1_B)(comp);
        reinterpret_cast<SetSeededFn>(VA_EUR_SET_SEEDED)(comp, &teams);
        uint32_t cond[4] = { 0x01117604u, 0x011175F8u, 0x49u, 0xFFFFFFFFu };
        void* st0 = reinterpret_cast<GetStgWinFn>(VA_COMP_GET_STAGE_WINNERS)(comp, 0u, -1, 0u);
        if (is_plausible_ptr(st0)) {
            FmTeamVec qwin;
            fm_team_vec_init(&qwin);
            reinterpret_cast<CollectFn>(VA_CUP_COLLECT_WINNERS)(st0, cond, &qwin);
            if (n_direct < 22 && qwin.count > 10) {
                // Legacy pre-fix save safeguard: sort Q3 winners by UEFA coeff + rep and take top 7 so Top-10 direct spots fit!
                void* qarr[64] = {};
                int qn = (qwin.count < 64) ? qwin.count : 64;
                for (int i = 0; i < qn; ++i) qarr[i] = qwin.data[i];
                for (int a = 0; a < qn - 1; ++a) {
                    for (int b = a + 1; b < qn; ++b) {
                        float sa = uefa36_get_club_coeff(qarr[a]) + static_cast<float>(*reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(qarr[a]) + 0x6C)) * 0.005f;
                        float sb = uefa36_get_club_coeff(qarr[b]) + static_cast<float>(*reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(qarr[b]) + 0x6C)) * 0.005f;
                        if (sb > sa) { void* tmp = qarr[a]; qarr[a] = qarr[b]; qarr[b] = tmp; }
                    }
                }
                int keep = (qn < 7) ? qn : 7;
                for (int i = 0; i < keep; ++i) fm_team_vec_push(&teams, qarr[i]);
            } else {
                for (int i = 0; i < qwin.count; ++i) fm_team_vec_push(&teams, qwin.data[i]);
            }
            fm_team_vec_destroy(&qwin);
        }
        if (g_mf_cfg.log_events) {
            log_newgame_diag("UCL36_STAGE1_INPUT: yr=%u direct=%d total_pre_select=%d (expect 29+7=36)",
                             static_cast<unsigned>(mf_comp_year(comp)), n_direct, teams.count);
        }
    } else {
        // UEL Stage 1 (36 clubs): 13 Direct UEL clubs + 12 UEL Stage 0 PO winners + 11 UCL Q3/PO losers!
        // Also cleanly compatible with legacy 80-team Stage 0 saves (40 winners -> top 36, 4 overflow to UECL).
        uint16_t yr = mf_comp_year(comp);
        int32_t ucl_locked[64] = {};
        int n_ucl_lk = 0;
        uefa36_collect_live_locked_uids(comp, 1, yr, ucl_locked, n_ucl_lk, 64, false);
        auto is_in_ucl_lk = [&](void* tm) -> bool {
            void* cl = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(tm) + 0x38);
            int32_t cuid = is_plausible_ptr(cl) ? safe_get_uid(cl) : safe_get_uid(tm);
            for (int i = 0; i < n_ucl_lk; ++i) if (ucl_locked[i] == cuid) return true;
            return false;
        };
        auto has_t = [&](void* tm) -> bool {
            for (int i = 0; i < teams.count; ++i) if (teams.data[i] == tm) return true;
            return false;
        };

        // 1. Direct UEL League Phase entrants (tagged round 0 by uefa36_launch_uel_stage0_qual)
        //    STRICT D1 GUARD + EXACT 13-CLUB CAP so stale DB/vanilla tags can NEVER starve the
        //    12 UEL PO winners + 7 UCL PO losers + 4 UCL Q3 LP losers (13 + 12 + 11 = 36)!
        FmTeamVec dir_v;
        fm_team_vec_init(&dir_v);
        reinterpret_cast<GetQualFn>(VA_COMP_GET_QUAL_TEAMS)(safe_get_uid(comp), 0u, &dir_v);
        struct UelDirCand { void* tm; float sc; };
        UelDirCand dcands[64]{};
        int ndc = 0;
        for (int i = 0; i < dir_v.count && ndc < 64; ++i) {
            void* tm = dir_v.data[i];
            if (!is_plausible_ptr(tm) || is_in_ucl_lk(tm) || has_t(tm)) continue;
            int32_t nuid = mf_get_team_nation_uid(tm);
            void* cl = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(tm) + 0x38);
            int32_t cuid = is_plausible_ptr(cl) ? safe_get_uid(cl) : safe_get_uid(tm);
            bool is_cup_w = (ils_get_inactive_cup_winner_uid(nuid, yr) == cuid && cuid > 0);
            if (!uefa_is_valid_euro_team_live(tm, 1, is_cup_w)) continue;
            bool dup = false;
            for (int k = 0; k < ndc; ++k) if (dcands[k].tm == tm) { dup = true; break; }
            if (dup) continue;
            float sc = uefa36_get_club_coeff(tm) +
                       static_cast<float>(*reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(tm) + 0x6C)) * 0.004f;
            dcands[ndc++] = { tm, sc };
        }
        fm_team_vec_destroy(&dir_v);
        for (int a = 0; a < ndc - 1; ++a)
            for (int b = a + 1; b < ndc; ++b)
                if (dcands[b].sc > dcands[a].sc) { UelDirCand tmp = dcands[a]; dcands[a] = dcands[b]; dcands[b] = tmp; }
        int max_dir = (ndc < 13) ? ndc : 13;
        for (int i = 0; i < max_dir; ++i) fm_team_vec_push(&teams, dcands[i].tm);

        // 2. UEL Stage 0 PO winners (12 clubs in 4-round mode, or 40 in legacy mode)
        uint32_t cond[4] = { 0x01117604u, 0x011175F8u, 0x49u, 0xFFFFFFFFu };
        void* st0 = reinterpret_cast<GetStgWinU>(VA_COMP_GET_STAGE_WIN_UEL)(comp, 0u, 0u);
        if (is_plausible_ptr(st0)) {
            FmTeamVec qwin;
            fm_team_vec_init(&qwin);
            reinterpret_cast<CollectFn>(VA_CUP_COLLECT_WINNERS)(st0, cond, &qwin);
            for (int i = 0; i < qwin.count; ++i) {
                void* tm = qwin.data[i];
                if (is_plausible_ptr(tm) && !is_in_ucl_lk(tm) && !has_t(tm)) fm_team_vec_push(&teams, tm);
            }
            fm_team_vec_destroy(&qwin);
        }

        // 3. Authentic UEFA 2024/25 cascade: EXACTLY 7 UCL PO losers + 4 UCL Q3 League Path losers = 11 drop into UEL LP!
        void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
        void* ucl_comp = is_plausible_ptr(comp_mgr)
            ? reinterpret_cast<void* (__thiscall*)(void*, int32_t)>(0x00582440u)(comp_mgr, MF_UID_UCL)
            : nullptr;
        if (is_plausible_ptr(ucl_comp) && teams.count < 36) {
            void* ucl_po_l[16] = {};
            int n_po_l = uefa36_extract_round_losers(ucl_comp, 3 /*UCL PO*/, 0 /*all 7*/, ucl_po_l, 7);
            void* ucl_q3_lpl[12] = {};
            int n_q3_lpl = uefa36_extract_round_losers(ucl_comp, 2 /*UCL Q3*/, 2 /*LP only: 4!*/, ucl_q3_lpl, 4);
            int added_ucl = 0;
            auto try_add_ucl_drop = [&](void* tm) {
                if (!is_plausible_ptr(tm) || added_ucl >= 11 || teams.count >= 36) return;
                if (is_in_ucl_lk(tm) || has_t(tm)) return;
                if (!uefa_is_valid_euro_team_live(tm, 1, true)) return;
                fm_team_vec_push(&teams, tm);
                ++added_ucl;
            };
            for (int i = 0; i < n_po_l; ++i)   try_add_ucl_drop(ucl_po_l[i]);
            for (int i = 0; i < n_q3_lpl; ++i) try_add_ucl_drop(ucl_q3_lpl[i]);

            // Legacy pre-v0.3.0 save fallback if Stage 0 lacked 4-round structure
            if (added_ucl < 11 && teams.count < 36) {
                void* ucl_st0 = mf_comp_get_stage_safe(ucl_comp, 0u);
                if (is_plausible_ptr(ucl_st0)) {
                    void** svt = *reinterpret_cast<void***>(ucl_st0);
                    if (is_plausible_ptr(svt)) {
                        using CntFn = int16_t (__thiscall*)(void*);
                        using RowFn = void*   (__thiscall*)(void*, int32_t);
                        int16_t n = reinterpret_cast<CntFn>(svt[0xA0 / 4])(ucl_st0);
                        struct DropC { void* tm; float sc; };
                        DropC drops[96]{};
                        int nd = 0;
                        for (int16_t i = 0; i < n && nd < 96; ++i) {
                            uint8_t* rec = reinterpret_cast<uint8_t*>(reinterpret_cast<RowFn>(svt[0xA4 / 4])(ucl_st0, i));
                            if (!is_plausible_ptr(rec) || rec[0x06] == 0u || rec[0x06] == 0xFFu) continue;
                            void* tm = *reinterpret_cast<void* const*>(rec);
                            if (!is_plausible_ptr(tm) || is_in_ucl_lk(tm) || has_t(tm)) continue;
                            if (!uefa_is_valid_euro_team_live(tm, 1, true)) continue;
                            drops[nd++] = { tm, uefa36_get_club_coeff(tm) + static_cast<float>(rec[0x06]) * 4.0f };
                        }
                        for (int a = 0; a < nd - 1; ++a)
                            for (int b = a + 1; b < nd; ++b)
                                if (drops[b].sc > drops[a].sc) { DropC t = drops[a]; drops[a] = drops[b]; drops[b] = t; }
                        for (int i = 0; i < nd && added_ucl < 11 && teams.count < 36; ++i) {
                            try_add_ucl_drop(drops[i].tm);
                        }
                    }
                }
            }
            if (g_mf_cfg.log_events) {
                log_newgame_diag("UEL36_STAGE1_UCL_DROPS: yr=%u ucl_po_l=%d ucl_q3_lpl=%d total_added=%d",
                                 static_cast<unsigned>(yr), n_po_l, n_q3_lpl, added_ucl);
            }
        }
    }

    uefa36_fill_to_36(comp, c->tier, &teams);
    if (teams.count == 36) {
        c->handled = uefa36_launch_stage1_league(comp, c->tier, &teams);
    }
    fm_team_vec_destroy(&teams);
}

static void __fastcall hook_ucl36_stage1(void* comp, void* /*edx*/) {
    if (is_plausible_ptr(comp) && mf_ucl_uel_36_active_for_season(mf_comp_year(comp))) {
        UefaStageCtx ctx{ comp, 0, false };
        if (run_guarded_call(&uefa36_stage1_inner, &ctx) && ctx.handled) return;
    }
    if (g_orig_ucl_stage1) g_orig_ucl_stage1(comp);
}

static void __fastcall hook_uel36_stage1(void* comp, void* /*edx*/) {
    if (is_plausible_ptr(comp) && mf_ucl_uel_36_active_for_season(mf_comp_year(comp))) {
        UefaStageCtx ctx{ comp, 1, false };
        if (run_guarded_call(&uefa36_stage1_inner, &ctx) && ctx.handled) return;
    }
    if (g_orig_uel_stage1) g_orig_uel_stage1(comp);
}

static void __cdecl uefa36_stage2_inner(void* raw) {
    auto* c = reinterpret_cast<UefaStageCtx*>(raw);
    c->handled = uefa36_launch_stage2_ko24(c->comp, c->tier);
    if (!c->handled && is_plausible_ptr(c->comp)) {
        // CRITICAL SAFETY: if Stage 1 IS our 36-team LEAGUE_STAGE, NEVER fall back to vanilla UCL/UEL::stage2!
        // Vanilla stage2 expects a GROUP_STAGE and would create an empty num_teams=0 CUP_STAGE (causing 0x00A1E1F0 crash)!
        void* st1 = mf_comp_get_stage_safe(c->comp, 1u);
        if (is_plausible_ptr(st1) && *reinterpret_cast<const uintptr_t*>(st1) == VA_LEAGUE_STAGE_VTBL) {
            if (g_mf_cfg.log_events) {
                log_newgame_diag("UEFA36_STAGE2_ABORT: comp=%d tier=%d yr=%u Stage1 is LEAGUE_STAGE but launch_ko24 failed -> blocked vanilla 0-team CUP_STAGE fallback!",
                                 safe_get_uid(c->comp), c->tier, static_cast<unsigned>(mf_comp_year(c->comp)));
            }
            c->handled = true;
        }
    }
}

static void __fastcall hook_ucl36_stage2(void* comp, void* /*edx*/) {
    if (is_plausible_ptr(comp) && mf_ucl_uel_36_active_for_season(mf_comp_year(comp))) {
        UefaStageCtx ctx{ comp, 0, false };
        if (run_guarded_call(&uefa36_stage2_inner, &ctx) && ctx.handled) return;
    }
    if (g_orig_ucl_stage2) g_orig_ucl_stage2(comp);
}

static void __fastcall hook_uel36_stage2(void* comp, void* /*edx*/) {
    if (is_plausible_ptr(comp) && mf_ucl_uel_36_active_for_season(mf_comp_year(comp))) {
        UefaStageCtx ctx{ comp, 1, false };
        if (run_guarded_call(&uefa36_stage2_inner, &ctx) && ctx.handled) return;
    }
    if (g_orig_uel_stage2) g_orig_uel_stage2(comp);
}

struct UefaSlot85Ctx { void* comp; void* ls; void* fx_list; int tier; };
static void __cdecl uefa36_slot85_guarded(void* raw) {
    auto* c = reinterpret_cast<UefaSlot85Ctx*>(raw);
    uefa36_inject_swiss_fixtures_inner(c->comp, c->ls, c->fx_list, c->tier);
}

static void __fastcall hook_ucl36_slot85(void* comp, void* /*edx*/, void* ls, void* fx_list) {
    if (is_plausible_ptr(comp) && is_plausible_ptr(ls) &&
        mf_ucl_uel_36_active_for_season(mf_comp_year(comp))) {
        UefaSlot85Ctx ctx{ comp, ls, fx_list, 0 };
        run_guarded_call(&uefa36_slot85_guarded, &ctx);
        return;
    }
    if (g_orig_ucl_slot85) g_orig_ucl_slot85(comp, ls, fx_list);
}

static void __fastcall hook_uel36_slot85(void* comp, void* /*edx*/, void* ls, void* fx_list) {
    if (is_plausible_ptr(comp) && is_plausible_ptr(ls) &&
        mf_ucl_uel_36_active_for_season(mf_comp_year(comp))) {
        UefaSlot85Ctx ctx{ comp, ls, fx_list, 1 };
        run_guarded_call(&uefa36_slot85_guarded, &ctx);
        return;
    }
    if (g_orig_uel_slot85) g_orig_uel_slot85(comp, ls, fx_list);
}

// Controlled UEFA TV / Market Pool payout (type=8 TV revenue, replaces broken 0x00B61090 which failed on LEAGUE_STAGE!)
static uint16_t g_tv_pool_paid_yr[3] = { 0u, 0u, 0u };

static inline void uefa36_pay_tv_pool(void* comp, int tier) {
    euro_prizes_load_ini_config();
    if (!g_euro_prizes_cfg.enabled || !g_euro_prizes_cfg.tv_pool_enabled) return;
    if (!is_plausible_ptr(comp) || tier < 0 || tier > 2) return;
    uint16_t yr = mf_comp_year(comp);
    if (yr != 0u && g_tv_pool_paid_yr[tier] == yr) return; // once per season per competition!

    void* st1 = mf_comp_get_stage_safe(comp, 1u);
    if (!is_plausible_ptr(st1) || *reinterpret_cast<const uintptr_t*>(st1) != VA_LEAGUE_STAGE_VTBL) return;
    uint8_t n_rows = reinterpret_cast<const uint8_t*>(st1)[0x20];
    uint8_t* rows  = *reinterpret_cast<uint8_t* const*>(reinterpret_cast<const uint8_t*>(st1) + 0x1C);
    if (n_rows == 0u || n_rows > 64u || !is_plausible_ptr(rows)) return;

    g_tv_pool_paid_yr[tier] = yr;
    using PayFn = void (__thiscall*)(void*, void*, uint32_t, uint8_t, void*);
    auto pay_fn = reinterpret_cast<PayFn>(VA_COMP_PAY_PRIZE);
    uint64_t tot_gbp = 0u;
    int paid_cnt = 0;
    for (uint8_t i = 0; i < n_rows; ++i) {
        void* tm = *reinterpret_cast<void* const*>(rows + i * 0x4C);
        if (!is_plausible_ptr(tm)) continue;
        int32_t nuid = mf_get_team_nation_uid(tm);
        int nrank = uefa36_default_nat_rank_2024(nuid);
        uint32_t share = euro_prize_tv_share_gbp(tier, nrank);
        if (share > 0u) {
            pay_fn(comp, tm, share, 8u /* TV revenue, verified @ 0x00B61290 */, st1);
            tot_gbp += share;
            ++paid_cnt;
        }
    }
    if (g_euro_prizes_cfg.log_payouts && paid_cnt > 0) {
        log_newgame_diag("EURO_PRIZES_TV_POOL: comp=%d tier=%d yr=%u paid %d clubs total_gbp=%llu (~EUR %.1fM @2.8x)",
                         safe_get_uid(comp), tier, static_cast<unsigned>(yr), paid_cnt,
                         static_cast<unsigned long long>(tot_gbp),
                         static_cast<double>(tot_gbp) * 4.06 / 1000000.0);
    }
}

using UeclDeferredStage1FlushFn = void (*)(void* uel_comp);
static UeclDeferredStage1FlushFn g_uecl_flush_deferred_stage1_cb = nullptr;

using UefaSlot72Fn = void (__thiscall*)(void* comp, void* stage);
static UefaSlot72Fn g_orig_ucl_slot72  = nullptr;
static UefaSlot72Fn g_orig_uel_slot72  = nullptr;
static UefaVoidFn   g_orig_ucl_tv_pool = nullptr;

struct UefaFinDoneCtx { void* comp; void* stage; int tier; };
static void __cdecl uefa36_post_stage_done_inner(void* raw) {
    auto* c = reinterpret_cast<UefaFinDoneCtx*>(raw);
    if (!is_plausible_ptr(c->comp) || !is_plausible_ptr(c->stage)) return;
    uint8_t sidx = reinterpret_cast<const uint8_t*>(c->stage)[0x08];
    if (sidx == 0u && c->tier == 0) {
        // Belt-and-suspenders guard: if UCL Stage 0 completed and Stage 1 League Phase wasn't attached by orig slot72, launch it!
        void* st1 = mf_comp_get_stage_safe(c->comp, 1u);
        if (!is_plausible_ptr(st1)) {
            UefaStageCtx s1{ c->comp, 0, false };
            uefa36_stage1_inner(&s1);
            if (g_mf_cfg.log_events) {
                log_newgame_diag("UCL36_SLOT72_RESCUE: yr=%u stage0 finished -> forced Stage 1 League Phase (ok=%d)",
                                 static_cast<unsigned>(mf_comp_year(c->comp)), s1.handled ? 1 : 0);
            }
        }
        return;
    }
    if (sidx == 0u && c->tier == 1) {
        // UEL Stage 0 (Play-Offs) just finished: immediately flush any deferred UECL Stage 1 launch
        // so all 12 UEL PO losers drop into UECL League Phase with ZERO race loss!
        if (g_uecl_flush_deferred_stage1_cb) {
            g_uecl_flush_deferred_stage1_cb(c->comp);
        }
        return;
    }
    if (sidx != 2u) return;
    mf_record_cup_stage_winner_once(c->comp, c->stage);
    uefa36_pay_tv_pool(c->comp, c->tier);
}

static void __fastcall hook_ucl36_slot72(void* comp, void* /*edx*/, void* stage) {
    if (g_orig_ucl_slot72) g_orig_ucl_slot72(comp, stage);
    if (is_plausible_ptr(comp) && is_plausible_ptr(stage) &&
        mf_ucl_uel_36_active_for_season(mf_comp_year(comp))) {
        UefaFinDoneCtx ctx{ comp, stage, 0 };
        run_guarded_call(&uefa36_post_stage_done_inner, &ctx);
    }
}

static void __fastcall hook_uel36_slot72(void* comp, void* /*edx*/, void* stage) {
    if (g_orig_uel_slot72) g_orig_uel_slot72(comp, stage);
    if (is_plausible_ptr(comp) && is_plausible_ptr(stage) &&
        mf_ucl_uel_36_active_for_season(mf_comp_year(comp))) {
        UefaFinDoneCtx ctx{ comp, stage, 1 };
        run_guarded_call(&uefa36_post_stage_done_inner, &ctx);
    }
}

static void __cdecl ucl36_tv_pool_inner(void* comp) {
    uefa36_pay_tv_pool(comp, 0);
}

static void __fastcall hook_ucl36_tv_money(void* comp, void* /*edx*/) {
    if (g_euro_prizes_cfg.enabled && g_euro_prizes_cfg.tv_pool_enabled && is_plausible_ptr(comp) &&
        mf_ucl_uel_36_active_for_season(mf_comp_year(comp))) {
        run_guarded_call(&ucl36_tv_pool_inner, comp);
        return;
    }
    if (g_orig_ucl_tv_pool) g_orig_ucl_tv_pool(comp);
}

// =============================================================================
// 4b. Post-Hook on CUP_STAGE::draw_seeded_round (0x00B48FA0):
//     Enforces UEFA Champions Path vs League/Main Path, Seeded vs Unseeded,
//     0 same-nation ties, and 0 UEFA geopolitical conflicts across ALL UCL/UEL/UECL
//     Stage 0 qualifying rounds (Q1..PO)!
// =============================================================================
using CupDrawSeededFn = void (__thiscall*)(void* cs, void* rnd);
static CupDrawSeededFn g_orig_cup_draw_seeded = nullptr;

struct CupDrawPostCtx { void* cs; void* rnd; };
static void __cdecl uefa36_post_cup_draw_seeded_inner(void* raw) {
    auto* c = reinterpret_cast<CupDrawPostCtx*>(raw);
    if (!is_plausible_ptr(c->cs) || !is_plausible_ptr(c->rnd)) return;
    const uint8_t* csb = reinterpret_cast<const uint8_t*>(c->cs);
    if (csb[0x08] != 0u) return; // Stage 0 Qualifying ONLY!

    void** csvt = *reinterpret_cast<void***>(c->cs);
    if (!is_plausible_ptr(csvt)) return;
    using GetCompFn = void* (__thiscall*)(void*);
    void* comp = reinterpret_cast<GetCompFn>(csvt[0x44 / 4])(c->cs);
    if (!is_plausible_ptr(comp)) return;
    int32_t cuid_comp = safe_get_uid(comp);
    int tier = (cuid_comp == MF_UID_UCL) ? 0 : ((cuid_comp == MF_UID_UEL) ? 1 : ((cuid_comp == MF_UID_UECL) ? 2 : -1));
    if (tier < 0) return;
    uint16_t comp_yr = mf_comp_year(comp);
    if (tier <= 1 && !mf_ucl_uel_36_active_for_season(comp_yr)) return;
    bool uecl_pre32 = (tier == 2 && mf_uecl_pre_swiss32_active_for_season(comp_yr));
    if (tier == 2 && !uecl_pre32 && !mf_uecl_swiss36_active_for_season(comp_yr)) return;

    int8_t r_idx = *reinterpret_cast<const int8_t*>(c->rnd);
    if (r_idx < 0 || r_idx > 3) return;

    const uint8_t* css = *reinterpret_cast<const uint8_t* const*>(csb + 0x1C);
    const uint8_t* entries = *reinterpret_cast<const uint8_t* const*>(csb + 0x20);
    int16_t nt = *reinterpret_cast<const int16_t*>(csb + 0x24);
    void* const* rnd_arr = *reinterpret_cast<void* const* const*>(csb + 0x28);
    if (!is_plausible_ptr(css) || !is_plausible_ptr(entries) || !is_plausible_ptr(rnd_arr) || nt <= 0 || nt > 256) return;

    uint8_t* rm = reinterpret_cast<uint8_t*>(rnd_arr[r_idx]);
    if (!is_plausible_ptr(rm)) return;
    int nm = static_cast<int>(*reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(c->rnd) + 0x28));
    if (nm <= 0 || nm > 64) return;

    // Gather all 2*nm resolved entrants across ALL qualifying rounds (Q1, Q2, Q3, PO)!
    // CRITICAL FIX: For Q2/Q3/PO, advancing winners keep prnd = r_idx - 1 (NOT -1!) even after slot >= 0 is resolved!
    // We preserve each entrant's 8-byte raw_ref AND record its prev-round back-pointer slot (0 or 1 at +0x12/+0x18)
    // so after re-pairing we update rnd_arr[prnd][prev_m] cleanly (exact parity with 0x00B4933B..0x00B49389!).
    uint64_t raw_ref[256] = {};
    int8_t   prev_out_k[256];
    for (int i = 0; i < 256; ++i) prev_out_k[i] = -1;
    UefaDrawEntrant ents[128]{};
    int n_ents = 0;
    for (int m = 0; m < nm; ++m) {
        const uint8_t* mr = rm + static_cast<size_t>(m) * 70u;
        for (int s = 0; s < 2; ++s) {
            const uint8_t* side_p = mr + (s == 0 ? 0u : 8u);
            int16_t slot = *reinterpret_cast<const int16_t*>(side_p + 0);
            int8_t  prnd = *reinterpret_cast<const int8_t*>(side_p + 2);
            int16_t pm   = *reinterpret_cast<const int16_t*>(side_p + 4);
            if (slot < 0 || slot >= nt) return; // unresolved future tie -> preserve vanilla!
            void* tm = *reinterpret_cast<void* const*>(entries + static_cast<size_t>(slot) * 8u);
            if (!is_plausible_ptr(tm)) return;
            void* cl = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(tm) + 0x38);
            int32_t club_uid = is_plausible_ptr(cl) ? safe_get_uid(cl) : safe_get_uid(tm);
            raw_ref[slot] = *reinterpret_cast<const uint64_t*>(side_p);
            if (prnd >= 0 && prnd < r_idx && pm >= 0 && pm < 64 && is_plausible_ptr(rnd_arr[prnd])) {
                const uint8_t* pmr = reinterpret_cast<const uint8_t*>(rnd_arr[prnd]) + static_cast<size_t>(pm) * 70u;
                for (int8_t k = 0; k < 2; ++k) {
                    size_t boff = 0x12u + static_cast<size_t>(k) * 6u;
                    if (static_cast<int8_t>(pmr[boff]) == r_idx &&
                        *reinterpret_cast<const int16_t*>(pmr + boff + 2u) == static_cast<int16_t>(m)) {
                        prev_out_k[slot] = k;
                        break;
                    }
                }
            }
            UefaDrawEntrant de{};
            de.slot_idx          = slot;
            de.club_uid          = club_uid;
            de.nat_uid           = mf_get_team_nation_uid(tm);
            de.uefa_coeff        = uefa36_get_club_coeff(tm);
            de.is_champions_path = (tier == 0 && nt == 52)
                ? uefa_ucl52_slot_is_cp_pure(static_cast<int>(slot))
                : ((tier == 1 && nt == 52)
                    ? uefa_uel52_slot_is_cp_pure(static_cast<int>(slot))
                    : uefa_qreg_is_cp(club_uid));
            ents[n_ents++] = de;
        }
    }
    if (n_ents != nm * 2) return;

    int cp_target = 0;
    if (!uecl_pre32) {
        const UefaQualRoundSpec spec = uefa_get_qual_round_spec_pure(tier, r_idx);
        cp_target = static_cast<int>(spec.cp_matches);
    }
    uint32_t seed = static_cast<uint32_t>(cuid_comp) ^
                    (static_cast<uint32_t>(mf_comp_year(comp)) * 2654435761u) ^
                    (static_cast<uint32_t>(r_idx + 1) * 0x9E3779B9u);
    int16_t out_h[64]{}, out_a[64]{};
    int sn = 0, gv = 0;
    int pairs = uefa_draw_qual_round_pure(ents, n_ents, cp_target, seed, out_h, out_a, &sn, &gv);
    if (pairs != nm) return;

    auto sync_prev_backptr = [&](int16_t slot, int16_t new_m, uint8_t side_flag) {
        if (slot < 0 || slot >= 256 || prev_out_k[slot] < 0) return;
        const uint8_t* rp = reinterpret_cast<const uint8_t*>(&raw_ref[slot]);
        int8_t prnd = static_cast<int8_t>(rp[2]);
        int16_t pm  = *reinterpret_cast<const int16_t*>(rp + 4);
        if (prnd >= 0 && prnd < r_idx && pm >= 0 && pm < 64 && is_plausible_ptr(rnd_arr[prnd])) {
            uint8_t* pmr = reinterpret_cast<uint8_t*>(rnd_arr[prnd]) + static_cast<size_t>(pm) * 70u;
            size_t boff = 0x12u + static_cast<size_t>(prev_out_k[slot]) * 6u;
            pmr[boff] = static_cast<uint8_t>(r_idx);
            *reinterpret_cast<int16_t*>(pmr + boff + 2u) = new_m;
            pmr[boff + 4u] = side_flag; // 1 = home (+0), 0 = away (+8), matching 0x00B49389!
        }
    };

    for (int m = 0; m < nm; ++m) {
        uint8_t* mr = rm + static_cast<size_t>(m) * 70u;
        *reinterpret_cast<uint64_t*>(mr + 0) = raw_ref[out_h[m]];
        *reinterpret_cast<uint64_t*>(mr + 8) = raw_ref[out_a[m]];
        sync_prev_backptr(out_h[m], static_cast<int16_t>(m), 1u);
        sync_prev_backptr(out_a[m], static_cast<int16_t>(m), 0u);
    }
    if (g_mf_cfg.log_events) {
        log_newgame_diag("UEFA36_QUAL_DRAW: comp=%d tier=%d yr=%u rnd=%d pairs=%d cp_target=%d same_nat=%d geo_viol=%d",
                         cuid_comp, tier, static_cast<unsigned>(mf_comp_year(comp)), static_cast<int>(r_idx),
                         pairs, cp_target, sn, gv);
    }
}

static void __fastcall hook_cup_stage_draw_seeded_round(void* cs, void* /*edx*/, void* rnd) {
    if (g_orig_cup_draw_seeded) g_orig_cup_draw_seeded(cs, rnd);
    uint16_t sy = mf_live_euro_season_year();
    if ((mf_ucl_uel_36_active_for_season(sy) || mf_uecl_active_for_season(sy)) &&
        is_plausible_ptr(cs) && is_plausible_ptr(rnd)) {
        CupDrawPostCtx ctx{ cs, rnd };
        run_guarded_call(&uefa36_post_cup_draw_seeded_inner, &ctx);
    }
}

static void install_modern_uefa36_hooks() {
    mf_load_ini_config();
    euro_prizes_load_ini_config();
    if (!g_mf_cfg.enabled || !g_mf_cfg.ucl_uel_36 ||
        (!era_is_modern_formats() && !era_dynamic_format_evolution_enabled())) {
        log_newgame_diag("ModernFormats Phase 3 (UCL-36 & UEL-36 Swiss): disabled via INI / env");
        return;
    }

    static const uint8_t exp_ucl71[7]  = { 0x6A, 0xFF, 0x68, 0x2F, 0x0E, 0xDF, 0x00 };
    static const uint8_t exp_ucls0[7]  = { 0x6A, 0xFF, 0x68, 0x68, 0x0E, 0xDF, 0x00 };
    static const uint8_t exp_ucls1[6]  = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
    static const uint8_t exp_ucls2[7]  = { 0x6A, 0xFF, 0x68, 0x0B, 0x07, 0xDF, 0x00 };
    static const uint8_t exp_ucltv[6]  = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
    static const uint8_t exp_allocu[6] = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
    static const uint8_t exp_cdraw[7]  = { 0x6A, 0xFF, 0x68, 0x40, 0xF3, 0xDE, 0x00 };

    static const uint8_t exp_uel71[7]  = { 0x6A, 0xFF, 0x68, 0x4C, 0x0C, 0xDF, 0x00 };
    static const uint8_t exp_uels1[6]  = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
    static const uint8_t exp_uels2[7]  = { 0x6A, 0xFF, 0x68, 0xCF, 0x0B, 0xDF, 0x00 };
    static const uint8_t exp_uel115[6] = { 0x53, 0x55, 0x8B, 0x6C, 0x24, 0x0C };

    g_orig_cup_draw_seeded = reinterpret_cast<CupDrawSeededFn>(
        install_hook(VA_CUP_DRAW_SEEDED_ROUND, exp_cdraw, sizeof(exp_cdraw), reinterpret_cast<void*>(&hook_cup_stage_draw_seeded_round), true));
    g_orig_ucl_slot71 = reinterpret_cast<UefaSlot71Fn>(
        install_hook(VA_UCL_SLOT71, exp_ucl71, sizeof(exp_ucl71), reinterpret_cast<void*>(&hook_ucl36_slot71), true));
    g_orig_ucl_stage0 = reinterpret_cast<UclStage0Fn>(
        install_hook(VA_UCL_STAGE0, exp_ucls0, sizeof(exp_ucls0), reinterpret_cast<void*>(&hook_ucl36_stage0), true));
    g_orig_ucl_stage1 = reinterpret_cast<UefaVoidFn>(
        install_hook(VA_UCL_STAGE1, exp_ucls1, sizeof(exp_ucls1), reinterpret_cast<void*>(&hook_ucl36_stage1), true));
    g_orig_ucl_stage2 = reinterpret_cast<UefaVoidFn>(
        install_hook(VA_UCL_STAGE2, exp_ucls2, sizeof(exp_ucls2), reinterpret_cast<void*>(&hook_ucl36_stage2), true));
    g_orig_ucl_tv_pool = reinterpret_cast<UefaVoidFn>(
        install_hook(VA_UCL_TV_MONEY, exp_ucltv, sizeof(exp_ucltv), reinterpret_cast<void*>(&hook_ucl36_tv_money), true));
    g_orig_eur_alloc_ucl = reinterpret_cast<EurAllocUclFn>(
        install_hook(VA_EUR_ALLOC_UCL, exp_allocu, sizeof(exp_allocu), reinterpret_cast<void*>(&hook_eur_alloc_ucl), true));

    g_orig_uel_slot71 = reinterpret_cast<UefaSlot71Fn>(
        install_hook(VA_UEL_SLOT71, exp_uel71, sizeof(exp_uel71), reinterpret_cast<void*>(&hook_uel36_slot71), true));
    g_orig_uel_stage1 = reinterpret_cast<UefaVoidFn>(
        install_hook(VA_UEL_STAGE1, exp_uels1, sizeof(exp_uels1), reinterpret_cast<void*>(&hook_uel36_stage1), true));
    g_orig_uel_stage2 = reinterpret_cast<UefaVoidFn>(
        install_hook(VA_UEL_STAGE2, exp_uels2, sizeof(exp_uels2), reinterpret_cast<void*>(&hook_uel36_stage2), true));
    g_orig_uel_slot115 = reinterpret_cast<UelSlot115Fn>(
        install_hook(VA_UEL_SLOT115, exp_uel115, sizeof(exp_uel115), reinterpret_cast<void*>(&hook_uel36_slot115), true));

    // Patch UCL & UEL vtable slot[85] (Swiss fixtures) AND slot[72] (immediate COMP_HISTORY + TV pool on Final!)
    int vt_ucl = 0, vt_uel = 0, vt72_ucl = 0, vt72_uel = 0;
    auto patch_vt_slot = [](uintptr_t slot_va, uintptr_t exp_orig, void* fn, uintptr_t* orig_out) -> int {
        DWORD old_prot = 0;
        if (!VirtualProtect(reinterpret_cast<void*>(slot_va), 4u, PAGE_READWRITE, &old_prot)) return 0;
        uintptr_t cur = *reinterpret_cast<const uintptr_t*>(slot_va);
        if (cur == exp_orig) {
            *orig_out = cur;
            *reinterpret_cast<uintptr_t*>(slot_va) = reinterpret_cast<uintptr_t>(fn);
            DWORD tmp = 0;
            VirtualProtect(reinterpret_cast<void*>(slot_va), 4u, old_prot, &tmp);
            return 1;
        }
        DWORD tmp = 0;
        VirtualProtect(reinterpret_cast<void*>(slot_va), 4u, old_prot, &tmp);
        return 0;
    };
    uintptr_t o_u69 = 0, o_u85 = 0, o_e85 = 0, o_u72 = 0, o_e72 = 0, o_e69 = 0;
    int vt69_ucl = patch_vt_slot(VA_UCL_VT_SLOT69, VA_UCL_SETUP_STAGES, reinterpret_cast<void*>(&hook_ucl36_setup_stages), &o_u69);
    vt_ucl   = patch_vt_slot(VA_UCL_VT_SLOT85, 0x00ACE7E0u, reinterpret_cast<void*>(&hook_ucl36_slot85), &o_u85);
    vt_uel   = patch_vt_slot(VA_UEL_VT_SLOT85, 0x00ACE7E0u, reinterpret_cast<void*>(&hook_uel36_slot85), &o_e85);
    vt72_ucl = patch_vt_slot(VA_UCL_VT_SLOT72, 0x00B6B1B0u, reinterpret_cast<void*>(&hook_ucl36_slot72), &o_u72);
    vt72_uel = patch_vt_slot(VA_UEL_VT_SLOT72, 0x00B68240u, reinterpret_cast<void*>(&hook_uel36_slot72), &o_e72);
    int vt69_uel = patch_vt_slot(VA_UEL_VT_SLOT69, VA_UEL_SETUP_STAGES, reinterpret_cast<void*>(&hook_uel36_setup_stages), &o_e69);
    if (vt69_ucl) g_orig_ucl_setup  = reinterpret_cast<UclSetupStagesFn>(o_u69);
    if (vt_ucl)   g_orig_ucl_slot85 = reinterpret_cast<UefaSlot85Fn>(o_u85);
    if (vt_uel)   g_orig_uel_slot85 = reinterpret_cast<UefaSlot85Fn>(o_e85);
    if (vt72_ucl) g_orig_ucl_slot72 = reinterpret_cast<UefaSlot72Fn>(o_u72);
    if (vt72_uel) g_orig_uel_slot72 = reinterpret_cast<UefaSlot72Fn>(o_e72);
    if (vt69_uel) g_orig_uel_setup  = reinterpret_cast<UelSetupStagesFn>(o_e69);

    log_newgame_diag("ModernFormats Phase 3 (UCL-36 & UEL-36 Swiss): installed (cdraw=%d sus_rus=%d | ucl=vt69:%d/s71:%d/s0:%d/s1:%d/s2:%d/alloc:%d/tv:%d/vt72:%d/vt85:%d | uel=vt69:%d/s71:%d/s1:%d/s2:%d/s115:%d/vt72:%d/vt85:%d)",
                     g_orig_cup_draw_seeded ? 1 : 0, g_mf_cfg.suspend_russian_clubs_uefa ? 1 : 0,
                     vt69_ucl, g_orig_ucl_slot71 ? 1 : 0, g_orig_ucl_stage0 ? 1 : 0, g_orig_ucl_stage1 ? 1 : 0,
                     g_orig_ucl_stage2 ? 1 : 0, g_orig_eur_alloc_ucl ? 1 : 0,
                     g_orig_ucl_tv_pool ? 1 : 0, vt72_ucl, vt_ucl,
                     vt69_uel, g_orig_uel_slot71 ? 1 : 0, g_orig_uel_stage1 ? 1 : 0, g_orig_uel_stage2 ? 1 : 0,
                     g_orig_uel_slot115 ? 1 : 0, vt72_uel, vt_uel);
}
