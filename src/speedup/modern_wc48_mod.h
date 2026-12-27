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
static constexpr uintptr_t VA_WC48_CONCACAF_STAGE0   = 0x00C40FF0u; // 7B: 6A FF 68 13 B4 DF 00
static constexpr uintptr_t VA_WC48_CONCACAF_SLOT71   = 0x00C43FE0u; // 7B: 6A FF 68 A1 B6 DF 00
static constexpr uintptr_t VA_WC48_CS_SET_DRAW_YMD   = 0x00B3B550u; // (hhmm, day, mon0, yr, spread) ret 0x14
static constexpr uintptr_t VA_WC48_CS_SET_PRIZE      = 0x00B3BA80u; // (win, draw, lose) ret 0xC
static constexpr uintptr_t VA_WC48_CS_ADD_PAIRING    = 0x00B40B80u; // (match_idx, home_prev, away_prev) ret 0xC
static constexpr uintptr_t VA_WC48_CSS_ADD_ADVANCE   = 0x00B45500u; // (rid, is_loser, cond*) ret 0xC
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

// 2026 baseline table (Sun Jul 19 Final, Sat Jul 18 3rd Place, Fri Jun 26 MD3 end -> Mon Jun 29 R32 = 3d gap!)
static const Wc48KoRoundSpec kWc48KoRounds[6] = {
    { 0x06u,           0x00u,           0u, 32u, 16u, 32u, 29u, 5u, 1900u }, // R32 (Mon Jun 29, +3d after GS end!)
    { MF_STAGE_ID_R16, 0x06u,           0u, 16u,  8u,  0u,  4u, 6u, 1900u }, // R16 (Sat Jul 4, +5d)
    { 0x11u,           MF_STAGE_ID_R16, 0u,  8u,  4u,  0u,  9u, 6u, 1900u }, // QF  (Thu Jul 9, +5d)
    { 0x12u,           0x11u,           0u,  4u,  2u,  0u, 14u, 6u, 2000u }, // SF  (Tue Jul 14, +5d)
    { 0x13u,           0x12u,           1u,  2u,  1u,  0u, 18u, 6u, 1800u }, // 3rd Place (Sat Jul 18, +4d)
    { 0x14u,           0x12u,           0u,  2u,  1u,  0u, 19u, 6u, 2000u }, // Final (Sun Jul 19, +5d after SF!)
};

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

// 2026 baseline Group Stage matchdays (Thu Jun 11 .. Fri Jun 26, exact 5d rest per group!)
static const uint8_t kWc48GsMdDays[12][3] = {
    { 11, 16, 21 }, { 11, 16, 21 }, { 12, 17, 22 }, { 12, 17, 22 },
    { 13, 18, 23 }, { 13, 18, 23 }, { 14, 19, 24 }, { 14, 19, 24 },
    { 15, 20, 25 }, { 15, 20, 25 }, { 16, 21, 26 }, { 16, 21, 26 },
};

struct Wc48CycleCalendar {
    uint16_t        year;
    uint8_t         gs_day[12][3];
    uint8_t         gs_mon0[12][3];
    Wc48KoRoundSpec ko[6];
    int             gs_md3_end_dnum;
    int             r32_dnum;
    int             gap_md3_to_r32;
    int             third_dow_sun0; // MUST be 6 (Saturday)
    int             final_dow_sun0; // MUST be 0 (Sunday)
};

// Pure dynamic Gregorian WC-48 calendar generator for ANY tournament year (2026, 2030, 2034, 2038+):
//   * Final          = unique Sunday in July 16..22 (F)
//   * 3rd Place      = Saturday (F - 1)
//   * Semi-Finals    = Tuesday  (F - 5)  [+4d to 3rd Place, +5d to Final]
//   * Quarter-Finals = Thursday (F - 10) [+5d to SF]
//   * Round of 16    = Saturday (F - 15) [+5d to QF]
//   * Round of 32    = Monday   (F - 20) [+5d to R16]
//   * GS MD3 end     = Friday   (F - 23) [+3d rest gap before R32!]
//   * 12 Groups MD1/2/3 spread cleanly across [F-38 .. F-23] with exact 5-day gaps per group!
static inline void wc48_build_cycle_calendar_pure(uint16_t yr, Wc48CycleCalendar* out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->year = yr;
    uint8_t fin_jul = mf_wc48_final_jul_day(yr);
    int f_num = 30 + static_cast<int>(fin_jul); // e.g., 2026->49(Jul 19), 2030->51(Jul 21), 2034->46(Jul 16)

    static const int kKoOffsets[6] = { -20, -15, -10, -5, -1, 0 };
    for (int r = 0; r < 6; ++r) {
        out->ko[r] = kWc48KoRounds[r];
        wc48_day_num_to_date(f_num + kKoOffsets[r], out->ko[r].month0, out->ko[r].day);
    }

    int gs_end = f_num - 23; // Friday, exact 3 days before Monday R32!
    for (int g = 0; g < 12; ++g) {
        int pair = g / 2; // 0..5 -> groups A/B finish at gs_end-5, K/L finish at gs_end
        int md3 = gs_end - (5 - pair);
        int md2 = md3 - 5;
        int md1 = md2 - 5;
        wc48_day_num_to_date(md1, out->gs_mon0[g][0], out->gs_day[g][0]);
        wc48_day_num_to_date(md2, out->gs_mon0[g][1], out->gs_day[g][1]);
        wc48_day_num_to_date(md3, out->gs_mon0[g][2], out->gs_day[g][2]);
    }

    out->gs_md3_end_dnum = gs_end;
    out->r32_dnum        = f_num - 20;
    out->gap_md3_to_r32  = out->r32_dnum - out->gs_md3_end_dnum; // exact 3 days!
    out->third_dow_sun0  = mf_gregorian_dow_sun0(static_cast<int>(yr), static_cast<int>(out->ko[4].month0) + 1, static_cast<int>(out->ko[4].day));
    out->final_dow_sun0  = mf_gregorian_dow_sun0(static_cast<int>(yr), static_cast<int>(out->ko[5].month0) + 1, static_cast<int>(out->ko[5].day));
}

static inline bool wc48_verify_cycle_calendar_pure(uint16_t yr, Wc48CycleCalendar* out_cal = nullptr) {
    Wc48CycleCalendar cal{};
    wc48_build_cycle_calendar_pure(yr, &cal);
    if (out_cal) *out_cal = cal;
    if (cal.gap_md3_to_r32 < 2 || cal.gap_md3_to_r32 > 4) return false;
    if (cal.third_dow_sun0 != 6) return false; // 3rd Place MUST be Saturday!
    if (cal.final_dow_sun0 != 0) return false; // Final MUST be Sunday!
    for (int g = 0; g < 12; ++g) {
        int d1 = wc48_date_to_day_num(cal.gs_mon0[g][0], cal.gs_day[g][0]);
        int d2 = wc48_date_to_day_num(cal.gs_mon0[g][1], cal.gs_day[g][1]);
        int d3 = wc48_date_to_day_num(cal.gs_mon0[g][2], cal.gs_day[g][2]);
        if (d2 - d1 < 4 || d3 - d2 < 4 || d3 > cal.gs_md3_end_dnum) return false;
    }
    int prev = cal.gs_md3_end_dnum;
    for (int r = 0; r < 6; ++r) {
        int cur = wc48_date_to_day_num(cal.ko[r].month0, cal.ko[r].day);
        if (cur <= prev) return false;
        if (r == 0 && (cur - prev) < 2) return false;
        if (r >= 1 && r <= 4 && (cur - prev) < 4) return false;
        prev = cur;
    }
    int sf_d = wc48_date_to_day_num(cal.ko[3].month0, cal.ko[3].day);
    int p3_d = wc48_date_to_day_num(cal.ko[4].month0, cal.ko[4].day);
    int fn_d = wc48_date_to_day_num(cal.ko[5].month0, cal.ko[5].day);
    return (sf_d + 4 <= p3_d && p3_d + 1 == fn_d && sf_d + 5 <= fn_d);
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
    int prev = wc48_date_to_day_num(5u, 26u); // Group Stage ends Fri Jun 26 (2026 baseline)
    int min_gap = 999;
    for (int r = 0; r < 6; ++r) {
        int cur = wc48_date_to_day_num(kWc48KoRounds[r].month0, kWc48KoRounds[r].day);
        if (cur <= prev) return false;
        int gap = cur - prev;
        if (r == 0 && gap < 2) return false;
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
    int32_t           r3_eliminated_uids[8];
    Wc48AfcPickedSlot direct[12];
    Wc48AfcPickedSlot ipo[2];
};

static inline void wc48_select_afc_qualifiers_pure(
    const Wc48AfcStageEntry* r3_rows, int n_r3,
    const Wc48AfcStageEntry* r2_rows, int n_r2,
    const Wc48AfcStageEntry* fifa_pool, int n_fifa,
    int want_direct, int want_ipo,
    Wc48AfcQualResult* out) {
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
        return false;
    };
    auto is_uid_picked = [&](int32_t uid) -> bool {
        if (uid == 0) return false;
        for (int i = 0; i < out->direct_count; ++i) if (out->direct[i].team_uid == uid) return true;
        for (int i = 0; i < out->ipo_count; ++i)    if (out->ipo[i].team_uid == uid) return true;
        return false;
    };
    auto push_slot = [&](const Wc48AfcStageEntry& e, const char* src) -> bool {
        if (e.team_uid == 0 || is_uid_elim(e.team_uid) || is_uid_picked(e.team_uid)) return false;
        Wc48AfcPickedSlot sl{};
        sl.team       = e.team;
        sl.team_uid   = e.team_uid;
        sl.nat_uid    = e.nat_uid;
        sl.fifa_score = e.fifa_score;
        strncpy(sl.source, src, sizeof(sl.source) - 1);
        if (out->direct_count < want_direct) {
            out->direct[out->direct_count++] = sl;
            return true;
        }
        if (out->ipo_count < want_ipo) {
            out->ipo[out->ipo_count++] = sl;
            return true;
        }
        return false;
    };

    for (int i = 0; i < n_r3; ++i) {
        if (r3_rows[i].rank_in_group >= 3 && r3_rows[i].team_uid != 0 &&
            !is_uid_elim(r3_rows[i].team_uid) && out->r3_eliminated_count < 8) {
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

    for (int rk = 0; rk <= 2; ++rk) {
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
            const char* rlbl = (rk == 0) ? "1st" : ((rk == 1) ? "2nd" : "3rd_PO");
            snprintf(src, sizeof(src), "R3_G%c_%s(%dpts/%+d)",
                     'A' + (tier[i].group_idx % 26), rlbl, tier[i].pts, tier[i].gd);
            push_slot(tier[i], src);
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
            push_slot(r2_sorted[i], src);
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
            push_slot(fb[i], src);
        }
    }
}

static void wc48_collect_live_afc_tables(const MultiHostCycle& cyc,
                                         Wc48AfcStageEntry out_r3[16], int* out_n_r3,
                                         Wc48AfcStageEntry out_r2[64], int* out_n_r2) {
    if (out_n_r3) *out_n_r3 = 0;
    if (out_n_r2) *out_n_r2 = 0;
    void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
    if (!is_plausible_ptr(comp_mgr)) return;
    using FindCompFn = void* (__thiscall*)(void*, int32_t);
    void* qcomp = reinterpret_cast<FindCompFn>(0x00582440u)(comp_mgr, MF_UID_WC_QUAL_ASI);
    if (!is_plausible_ptr(qcomp)) return;

    int8_t stg_cnt = reinterpret_cast<const int8_t*>(qcomp)[0x98];
    if (stg_cnt <= 0 || stg_cnt > 16) return;

    int n_r3 = 0, n_r2 = 0;
    for (int s = static_cast<int>(stg_cnt) - 1; s >= 0; --s) {
        void* stg = mf_comp_get_stage_safe(qcomp, static_cast<uint8_t>(s));
        if (!is_plausible_ptr(stg)) continue;
        if (*reinterpret_cast<const uintptr_t*>(stg) != VA_WC48_GROUP_STAGE_VT) continue;
        int8_t ng = static_cast<int8_t>(reinterpret_cast<const uint8_t*>(stg)[0x30]);
        if (ng <= 0 || ng > 16) continue;

        int played_sum = 0;
        for (int g = 0; g < ng; ++g) {
            RankedGroupTeam probe{};
            if (mf_read_group_row(stg, g, 0, &probe)) played_sum += probe.played;
        }
        if (played_sum <= 0) continue;

        if (ng == 2 && n_r3 == 0) {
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
        } else if (ng >= 4 && n_r2 == 0) {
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
    if (out_n_r3) *out_n_r3 = n_r3;
    if (out_n_r2) *out_n_r2 = n_r2;
}

// Read ACTUAL finished WC Qualifier standings from live 100100..100105 competitions BEFORE any FIFA fallback!
// NOTE: CAF (MF_CONT_CAF) is kept 100% untouched. AFC (MF_CONT_AFC) uses dedicated wc48_select_afc_qualifiers_pure!
static int wc48_collect_live_wcq_standings(int32_t cont_uid, const MultiHostCycle& cyc,
                                           void** already, int n_already,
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
            // Only trust standings if matches have actually been played!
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
            // Collect tier-by-tier (1st across all groups, then 2nd, then 3rd) sorted by PPG -> GD -> GF -> FIFA!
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
            void** cvt = *reinterpret_cast<void***>(stg);
            if (!is_plausible_ptr(cvt)) continue;
            using CntFn = int16_t (__thiscall*)(void*);
            using RowFn = void*   (__thiscall*)(void*, int32_t);
            int16_t n = reinterpret_cast<CntFn>(cvt[0xA0 / 4])(stg);
            if (n <= 0 || n > 64) continue;
            for (uint8_t want_st = 0u; want_st <= 1u && got < max_out; ++want_st) {
                for (int16_t i = 0; i < n && got < max_out; ++i) {
                    uint8_t* rec = reinterpret_cast<uint8_t*>(reinterpret_cast<RowFn>(cvt[0xA4 / 4])(stg, i));
                    if (!is_plausible_ptr(rec) || rec[6] != want_st) continue;
                    void* tm = *reinterpret_cast<void* const*>(rec);
                    int fsc = wc48_read_team_fifa_score_live(nullptr, tm);
                    try_push(tm, (want_st == 0u) ? 180000 : 120000, fsc);
                }
            }
        }
    }
    return got;
}

// Helper: collect best non-selected FIFA full-member teams of a specific confederation (1..6) by REAL FIFA Ranking + rep!
static int wc48_collect_confed_candidates(int32_t cont_uid, void** already, int n_already,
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
    if (yr < 2026u) return;

    uint8_t* wb = reinterpret_cast<uint8_t*>(wc);
    MultiHostCycle cyc = mh_resolve_cycle(MF_UID_WORLD_CUP, yr);
    Wc48QuotaPlan q = wc48_compute_quotas(cyc);

    void*   sel[48]     = {};
    uint8_t is_host[48] = {};
    int     n_sel       = 0;
    int     c_got[7]    = {}; // index 1..6 = CAF, AFC, UEFA, CONCACAF, OFC, CONMEBOL

    auto try_add = [&](void* tm, bool host_flg) -> bool {
        if (!is_plausible_ptr(tm) || n_sel >= 48) return false;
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
    int n_afc_r3 = 0, n_afc_r2 = 0;
    wc48_collect_live_afc_tables(cyc, afc_r3, &n_afc_r3, afc_r2, &n_afc_r2);

    // 1. Add ALL auto-qualified hosts first (USA/MEX/CAN 2026, ESP/POR/MAR 2030, KSA 2034, ...)
    for (int i = 0; i < cyc.auto_qual_count; ++i) {
        void* nat = mf_find_nation_by_uid(cyc.host_uids[i]);
        void* tm  = mf_get_senior_team_of_nation(nat);
        try_add(tm, true);
    }

    // 2. Pull all live qualified teams from [wc + 0x118] (earned directly in the 6 WC_* qualifiers!)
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

    for (int cu = 1; cu <= 6; ++cu) {
        if (cu == MF_CONT_AFC) {
            RankedGroupTeam afc_cands[64]{};
            int n_ac = wc48_collect_confed_candidates(MF_CONT_AFC, sel, n_sel, afc_cands, 64);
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
            int need_dir_afc = (want_dir[MF_CONT_AFC] > c_got[MF_CONT_AFC]) ? (want_dir[MF_CONT_AFC] - c_got[MF_CONT_AFC]) : 0;
            wc48_select_afc_qualifiers_pure(afc_r3, n_afc_r3, afc_r2, n_afc_r2,
                                            fifa_pool, n_fp, need_dir_afc, want_ipo[MF_CONT_AFC], &afc_res);
            for (int i = 0; i < afc_res.direct_count && n_sel < 46; ++i) {
                if (try_add(afc_res.direct[i].team, false)) {
                    if (strncmp(afc_res.direct[i].source, "FIFA", 4) == 0) ++src_fifa;
                    else ++src_wcqt;
                }
            }
            for (int i = 0; i < afc_res.ipo_count && n_ipo < 6; ++i) {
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
                    log_newgame_diag("WC48_AFC_IPO: yr=%u nat_uid=%d team_uid=%d score=%d source=%s (r3_4th_excluded=%d)",
                                     static_cast<unsigned>(yr), afc_res.ipo[0].nat_uid,
                                     afc_res.ipo[0].team_uid, afc_res.ipo[0].fifa_score,
                                     afc_res.ipo[0].source, afc_res.r3_eliminated_count);
                }
            }
            continue;
        }

        // Pass 3a: actual live qualifier standings from 100100..100105 (CAF & other confeds untouched!)
        RankedGroupTeam wcq_cands[64]{};
        int n_wcq = wc48_collect_live_wcq_standings(cu, cyc, sel, n_sel, wcq_cands, 64);
        int wi = 0;
        while (c_got[cu] < want_dir[cu] && wi < n_wcq && n_sel < 46) {
            if (try_add(wcq_cands[wi++].team, false)) ++src_wcqt;
        }
        int ipo_got_cu = 0;
        while (ipo_got_cu < want_ipo[cu] && wi < n_wcq && n_ipo < 6) {
            ipo6[n_ipo++] = wcq_cands[wi++];
            ++ipo_got_cu;
        }

        // Pass 3b: real FIFA Ranking (NATION+0x11E / TEAM+0x6C) fallback ONLY for any unfilled slots!
        if (c_got[cu] < want_dir[cu] || ipo_got_cu < want_ipo[cu]) {
            RankedGroupTeam cands[64]{};
            int nc = wc48_collect_confed_candidates(cu, sel, n_sel, cands, 64);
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

    // 4. Resolve 6-team -> 2-winner FIFA Intercontinental Play-off!
    int src_ipo = 0;
    if (n_ipo == 6) {
        RankedGroupTeam ipo_win[2]{};
        wc48_resolve_intercontinental_po(ipo6, static_cast<uint32_t>(yr * 7919u), ipo_win);
        if (try_add(ipo_win[0].team, false)) ++src_ipo;
        if (try_add(ipo_win[1].team, false)) ++src_ipo;
    }

    // Top up to exact 48 if needed before confederation-balanced pot draw
    if (n_sel < 48) {
        RankedGroupTeam extra[64]{};
        int ne = wc48_collect_confed_candidates(MF_CONT_UEFA, sel, n_sel, extra, 64);
        for (int i = 0; i < ne && n_sel < 48; ++i) {
            if (try_add(extra[i].team, false)) ++src_fifa;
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
    if (mf_wc48_active() && is_plausible_ptr(wc)) {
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
    if (mf_comp_year(c->wc) < 2026u) return;
    reinterpret_cast<void (__thiscall*)(void*)>(VA_MF_COMP_POST_STAGE1_C)(c->wc);
    c->handled = true;
}

static void __fastcall hook_wc48_stage1_placeholder(void* wc, void* /*edx*/) {
    if (mf_wc48_active() && is_plausible_ptr(wc)) {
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
    if (mf_wc48_active() && is_plausible_ptr(wc) && is_plausible_ptr(stage)) {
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
    if (yr < 2026u) return;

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
            // Exact per-cycle Gregorian date (`yr`, arg5=0u) -> guaranteed Sat 3rd Place & Sun Final!
            reinterpret_cast<CsSetDateFn>(VA_CS_SET_ROUND_DATE)(cb, kr.hhmm, kr.day, kr.month0, yr, 0u, 0u);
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
    if (mf_wc48_active() && is_plausible_ptr(wc)) {
        Wc48Slot71Ctx ctx{ wc, stg_idx, p_cnt, nullptr };
        if (run_guarded_call(&wc48_slot71_inner, &ctx) && ctx.out_settings) {
            return ctx.out_settings;
        }
    }
    return g_orig_wc48_slot71 ? g_orig_wc48_slot71(wc, stg_idx, p_cnt) : nullptr;
}

// --- E. WC_WORLD_CUP::slot[108] (0x00C3EE60): adds Round of 32 (0x06) to board expectations ---
static uint8_t __fastcall hook_wc48_slot108(void* wc, void* /*edx*/,
                                            uint8_t idx, void* out_rec, uint8_t* out_tot) {
    if (!mf_wc48_active()) {
        return g_orig_wc48_slot108 ? g_orig_wc48_slot108(wc, idx, out_rec, out_tot) : 0u;
    }
    if (out_tot) *out_tot = 9u;
    if (!out_rec) return 1u;
    uint8_t* r = reinterpret_cast<uint8_t*>(out_rec);
    struct Meta { uint16_t cnt; uint32_t stage_id; uint8_t a8; uint8_t a9; };
    static const Meta kMeta[9] = {
        {  1u, 0x14u, 0u, 0u },   // Winner
        {  1u, 0x14u, 1u, 0u },   // Finalist
        {  1u, 0x12u, 1u, 0u },   // Semi-Final (3rd)
        {  1u, 0x12u, 1u, 0u },   // Semi-Final (4th)
        {  4u, 0x11u, 1u, 0u },   // Quarter-Final
        {  8u, static_cast<uint32_t>(MF_STAGE_ID_R16), 1u, 0u }, // Round of 16
        { 16u, 0x06u, 1u, 0u },   // Round of 32 (NEW for WC-48!)
        { 12u, 0x49u, 0x0Cu, 0u },// Group Stage (12 groups)
        { 12u, 0x49u, 0x0Cu, 0u },// Group Stage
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
    if (mf_wc48_active() && stg_idx == 0u && is_plausible_ptr(res) && is_plausible_ptr(comp)) {
        uint8_t* wb = reinterpret_cast<uint8_t*>(comp);
        void* parent = *reinterpret_cast<void* const*>(wb + 0xD4);
        uint16_t pyr = is_plausible_ptr(parent) ? mf_comp_year(parent) : (mf_comp_year(comp) + 2u);
        MultiHostCycle cyc = mh_resolve_cycle(MF_UID_WORLD_CUP, pyr);
        Wc48QuotaPlan q = wc48_compute_quotas(cyc);
        // Single 10-team league settings: [lss + 0x11] = direct qualifiers (6 - auto_conmebol)
        uint8_t* lss = reinterpret_cast<uint8_t*>(res);
        if (lss[0x0B] >= 7u && lss[0x0B] <= 10u) {
            lss[0x11] = static_cast<uint8_t>(q.direct_conmebol);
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
    if (mf_multihost_active() && is_plausible_ptr(comp)) {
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
    if (mf_multihost_active() && stg_idx == 0u && is_plausible_ptr(comp)) {
        Wc48CcSlot71Ctx ctx{ comp, stg_idx, p_cnt, nullptr };
        if (run_guarded_call(&wc48_concacaf_slot71_inner, &ctx) && ctx.out_settings) {
            return ctx.out_settings;
        }
    }
    void* res = g_orig_wc48_cc_slot71 ? g_orig_wc48_cc_slot71(comp, stg_idx, p_cnt) : nullptr;
    // Also update Stage 2 (Hexagonal 6-team final group) direct spots for WC-48 so 3 hosts don't yield 3-3=0!
    if (mf_wc48_active() && stg_idx == 2u && is_plausible_ptr(res) && is_plausible_ptr(comp)) {
        uint8_t* wb = reinterpret_cast<uint8_t*>(comp);
        void* parent = *reinterpret_cast<void* const*>(wb + 0xD4);
        uint16_t pyr = is_plausible_ptr(parent) ? mf_comp_year(parent) : (mf_comp_year(comp) + 2u);
        MultiHostCycle cyc = mh_resolve_cycle(MF_UID_WORLD_CUP, pyr);
        Wc48QuotaPlan q = wc48_compute_quotas(cyc);
        uint8_t* lss = reinterpret_cast<uint8_t*>(res);
        if (lss[0x0B] == 6u) {
            int dir = q.direct_concacaf;
            if (dir < 1) dir = 1;
            if (dir > 5) dir = 5;
            int po = q.ipo_entrants_nam;
            if (dir + po > 6) po = 6 - dir;
            lss[0x11] = static_cast<uint8_t>(dir);
            lss[0x12] = static_cast<uint8_t>(po);
        }
    }
    return res;
}

// =============================================================================
// 4. Phase 2 Installation
// =============================================================================
static void install_modern_wc48_hooks() {
    mf_load_ini_config();
    if (!mf_wc48_active()) {
        log_newgame_diag("ModernFormats Phase 2 (WC-48): disabled via [ModernFormats] wc48=0 / FM2006_NO_WC48=1");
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

    // Hook WC_CONCACAF::stage0 (0x00C40FF0) and WC_CONCACAF::slot71 (0x00C43FE0) for multi-host safe Stage 0/2
    static const uint8_t exp_cc_s0[7]  = { 0x6A, 0xFF, 0x68, 0x13, 0xB4, 0xDF, 0x00 };
    static const uint8_t exp_cc_s71[7] = { 0x6A, 0xFF, 0x68, 0xA1, 0xB6, 0xDF, 0x00 };
    g_orig_wc48_cc_stage0 = reinterpret_cast<Wc48ConcacafStg0Fn>(
        install_hook(VA_WC48_CONCACAF_STAGE0, exp_cc_s0, sizeof(exp_cc_s0),
                     reinterpret_cast<void*>(&hook_wc48_concacaf_stage0), true));
    g_orig_wc48_cc_slot71 = reinterpret_cast<Wc48ConcacafSlot71Fn>(
        install_hook(VA_WC48_CONCACAF_SLOT71, exp_cc_s71, sizeof(exp_cc_s71),
                     reinterpret_cast<void*>(&hook_wc48_concacaf_slot71), true));

    // Patch WC_WORLD_CUP vtable slot[72] (0x0115F85C + 0x120, orig 0x007560A0 stub)
    bool vt72_ok = false;
    uint32_t cur_s72 = *reinterpret_cast<const uint32_t*>(VA_WC48_VT_SLOT72);
    if (cur_s72 == 0x007560A0u) {
        g_orig_wc48_slot72 = reinterpret_cast<Wc48Slot72Fn>(cur_s72);
        uint32_t nv = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&hook_wc48_slot72_on_stage_done));
        patch_code_bytes(VA_WC48_VT_SLOT72, reinterpret_cast<const uint8_t*>(&nv), 4);
        vt72_ok = true;
    }

    log_newgame_diag("ModernFormats Phase 2 (WC-48): installed (pick=%d stg1=%d s71=%d s72_vt=%d s108=%d sa=%d cc_s0=%d cc_s71=%d)",
                     g_orig_wc48_pick ? 1 : 0, g_orig_wc48_stg1_ph ? 1 : 0,
                     g_orig_wc48_slot71 ? 1 : 0, vt72_ok ? 1 : 0,
                     g_orig_wc48_slot108 ? 1 : 0, g_orig_wc48_sa_s71 ? 1 : 0,
                     g_orig_wc48_cc_stage0 ? 1 : 0, g_orig_wc48_cc_slot71 ? 1 : 0);
}
