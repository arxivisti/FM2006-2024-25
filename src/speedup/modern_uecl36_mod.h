// =============================================================================
// Phase 4 (Module 28): UEFA Conference League 36 (on EUR_INTERTOTO_CUP 1301398)
//                      + Full 55-Nation 3-Tier UEFA Access List + 2 EPS Spots
//                      + UEFA Coefficient Points & Non-Double-Counted Denom
// =============================================================================
// Transforms EUR_INTERTOTO_CUP (UID 1301398, vtable 0x01122D4C) cleanly into
// the full-season UEFA Conference League (UECL-36):
//
//   * 3 full stages (Stage 0 Qualifying Jul-Aug -> Stage 1 36-team 6-MD Swiss
//     League Phase Oct 3..Dec 19 -> Stage 2 24-team 5-round Knockout Feb..May).
//   * Reuses Phase 3's Swiss 6-Pot x 6 Engine (108 matches, exact 3H+3A via
//     Eulerian orientation, 0 dupes, 0 same-country, <=2 foreign opps/nation,
//     6 conflict-free matchdays) via native comp->slot[85] fixture injection!
//   * Removes legacy Intertoto -> UEL promotion and patches UEL::slot[115]
//     (0x00B64EDA in RAM) so UEL Round 6 never stalls waiting for UECL's May
//     final!
//   * Full 55-association 3-tier UEFA Access List (UCL + UEL + UECL):
//       - Liechtenstein (UID 778) strictly 0 UCL / 0 UEL / 1 UECL (cup winner),
//       - 2 European Performance Spots (EPS) awarded to top-2 single-season
//         associations (+1 direct UCL spot each!),
//       - Qualifying drop-down cascade: UCL Q3 losers -> UEL; UEL qualifying
//         losers -> UECL Stage 1 (ZERO League Phase drop-downs!).
//   * Full UEFA coefficient points for UECL (2.0/1.0 League Phase & KO,
//     1.0/0.5 Qualifying, +0.5 SF/Final bonus, UECL rank bonus 4.000..0.125)
//     with exact non-double-counted association denominator!
//   * Zero edits to .dat files or fm2006_2024.exe (0 UID drift).
//   * Controlled by [ModernFormats] uecl_36=1 / env FM2006_NO_UECL_36=1.
// =============================================================================
#pragma once

#include "modern_uefa36_mod.h"

// Verified EUR_INTERTOTO_CUP & EUR_SEEDING addresses (fm2006_2024.exe v6.0.2f72973)
static constexpr uintptr_t VA_UECL_VTBL              = 0x01122D4Cu;
static constexpr uintptr_t VA_UECL_VT_SLOT59         = VA_UECL_VTBL + 59u * 4u; // orig 0x0084E950 (false -> strips 'cshi' Past Winners!) -> 0x0074EBE0 (true!)
static constexpr uintptr_t VA_UECL_VT_SLOT69         = VA_UECL_VTBL + 69u * 4u; // orig 0x00B66260 (setup_stages; 0 direct calls)
static constexpr uintptr_t VA_UECL_VT_SLOT72         = VA_UECL_VTBL + 72u * 4u; // orig 0x007560A0 (stub)
static constexpr uintptr_t VA_UECL_VT_SLOT85         = VA_UECL_VTBL + 85u * 4u; // orig 0x00ACE7E0
static constexpr uintptr_t VA_UECL_SETUP_STAGES      = 0x00B66260u; // vtable slot[69] (NEVER 5B inline hook: +3 is E8 rel call!)
static constexpr uintptr_t VA_UECL_STAGE0_ORIG       = 0x00B64A00u; // INTERTOTO::stage0
static constexpr uintptr_t VA_UECL_SLOT71            = 0x00B67560u; // 7B: 6A FF 68 16 0B DF 00
static constexpr uintptr_t VA_UECL_SLOT115           = 0x00B66280u; // 7B: 53 56 8B 74 24 10 57
static constexpr uintptr_t VA_UEL_WAIT_ITC_JE        = 0x00B64EDAu; // 2B: 74 73 (je 0x00B64F4F)
static constexpr uintptr_t VA_EUR_SET_NATION_SLOTS   = 0x00B5ED50u; // 6B: 83 EC 6C 53 33 DB
static constexpr uintptr_t VA_EUR_ALLOC_ITC          = 0x00B659A0u; // 6B: 55 8B EC 83 E4 F8
static constexpr uintptr_t VA_EUR_MATCH_PTS          = 0x00B62270u; // 5B: 83 EC 0C 55 56
static constexpr uintptr_t VA_EUR_SEEDING_VTBL       = 0x01123CACu; // EUR_SEEDING vtable (slot 4 = 0x00B62270, slot 12 = 0x00B5FC70 load!)
static constexpr uintptr_t VA_EUR_SEEDING_VT_LOAD    = VA_EUR_SEEDING_VTBL + 12u * 4u; // orig 0x00B5FC70 (__thiscall u8(es, stream))
static constexpr uintptr_t VA_EUR_SEEDING_LOAD_ORIG  = 0x00B5FC70u;
static constexpr uintptr_t VA_COMP_RESERVE_STAGES    = 0x00AC24F0u; // __thiscall(comp, u8 n)
static constexpr uintptr_t VA_TEAM_SET_QUAL_WINNER   = 0x00A1CE70u; // __thiscall(team, comp, int rnd)
static constexpr uintptr_t VA_FIXTURE_GET_TEAM       = 0x00AD6240u; // __thiscall(fx, u8 side 0=H 1=A)
static constexpr uintptr_t VA_EUR_MATCH_POST_FB60    = 0x00B5FB60u; // __thiscall(es, fx, arg2)

// =============================================================================
// 1. Pure 55-Association 3-Tier UEFA Access List + 2 European Performance Spots
// =============================================================================
struct UefaNatAlloc {
    int32_t nat_uid;
    uint8_t rank_1based;
    uint8_t ucl_direct;  // [rec + 0x04]
    uint8_t ucl_q3;      // [rec + 0x05]
    uint8_t ucl_q2;      // [rec + 0x06]
    uint8_t ucl_q1;      // [rec + 0x07]
    uint8_t uel_direct;  // [rec + 0x08]
    uint8_t uel_q2;      // [rec + 0x09]
    uint8_t uel_q1;      // [rec + 0x0A]
    uint8_t uecl_po;     // [rec + 0x0B]
    uint8_t uecl_q2;     // [rec + 0x0C]
    uint8_t uecl_q1;     // [rec + 0x0D]
    bool    has_eps;
};

struct UefaAccessList55 {
    int          count;
    int32_t      eps_nat_uids[2];
    int          total_ucl_direct;
    int          total_ucl_all;
    int          total_uel_all;
    int          total_uecl_all;
    UefaNatAlloc nats[60];
};

// Pure UEFA 2024/25+ 55-nation (54 active when Russia suspended) 3-tier Access List planner:
//   * Ranks 1..54/55 ordered by 5-year UEFA coefficient
//   * When suspend_rus=true, Russia (UID 791) gets 0 UCL / 0 UEL / 0 UECL and ranks #23..#55 shift up!
//   * Awards 2 European Performance Spots (EPS) to the top 2 active associations by previous-season points
//   * Strictly enforces Liechtenstein (778) = 0 UCL / 0 UEL / 1 UECL (Q2)
//   * Guarantees 0 duplicate club allocation slots & valid 3-tier totals!
static inline UefaAccessList55 uefa_compute_access_list_55(
    const int32_t* nat_uids,
    const float*   prev_season_pts,
    int            n_nations,
    bool           suspend_rus = g_mf_cfg.suspend_russian_clubs_uefa)
{
    UefaAccessList55 al{};
    if (n_nations > 60) n_nations = 60;
    al.count = n_nations;

    // 1. Identify Top-2 active associations by previous-season single-year coeff for EPS (+1 UCL direct each!)
    int eps_idx[2] = { -1, -1 };
    for (int k = 0; k < 2; ++k) {
        int best = -1;
        float best_pts = -1.0f;
        for (int i = 0; i < n_nations; ++i) {
            if (nat_uids[i] == MF_NAT_LIE) continue; // Liechtenstein ineligible for EPS
            if (mf_is_uefa_nat_suspended(nat_uids[i], suspend_rus)) continue;
            if (k == 1 && i == eps_idx[0]) continue;
            float p = prev_season_pts ? prev_season_pts[i] : static_cast<float>(60 - i);
            if (p > best_pts) {
                best_pts = p;
                best = i;
            }
        }
        eps_idx[k] = best;
        al.eps_nat_uids[k] = (best >= 0) ? nat_uids[best] : 0;
    }

    // 2. Assign authentic UEFA 2024/25+ slots per effective active rank
    int eff_rank = 0;
    for (int i = 0; i < n_nations; ++i) {
        auto& a = al.nats[i];
        a.nat_uid     = nat_uids[i];
        a.rank_1based = static_cast<uint8_t>(i + 1);

        if (mf_is_uefa_nat_suspended(nat_uids[i], suspend_rus)) {
            continue; // 0 UCL, 0 UEL, 0 UECL; eff_rank does NOT increment so #23..#55 shift up!
        }

        if (nat_uids[i] == MF_NAT_LIE) {
            // Special UEFA statute: Liechtenstein has no domestic league -> 0 UCL, 0 UEL, 1 UECL (Cup winner)
            a.uecl_q2 = 1u;
            al.total_uecl_all += 1;
            continue;
        }

        ++eff_rank;
        if (eff_rank <= 4) {
            a.ucl_direct = 4u; a.uel_direct = 2u; a.uecl_po = 1u;
        } else if (eff_rank == 5) {
            a.ucl_direct = 3u; a.ucl_q3 = 1u; a.uel_direct = 2u; a.uecl_po = 1u;
        } else if (eff_rank == 6) {
            a.ucl_direct = 2u; a.ucl_q3 = 1u; a.uel_direct = 1u; a.uel_q2 = 1u; a.uecl_q2 = 1u;
        } else if (eff_rank == 7) {
            a.ucl_direct = 1u; a.ucl_q3 = 1u; a.uel_direct = 1u; a.uel_q2 = 1u; a.uecl_q2 = 1u;
        } else if (eff_rank <= 9) {
            a.ucl_direct = 1u; a.ucl_q3 = 1u; a.uel_direct = 1u; a.uel_q2 = 1u; a.uecl_q2 = 1u;
        } else if (eff_rank == 10) {
            a.ucl_direct = 1u; a.ucl_q2 = 1u; a.uel_direct = 1u; a.uel_q2 = 1u; a.uecl_q2 = 1u;
        } else if (eff_rank <= 12) {
            a.ucl_q3 = 1u; a.ucl_q2 = 1u; a.uel_direct = 1u; a.uel_q1 = 1u; a.uecl_q2 = 1u;
        } else if (eff_rank <= 15) {
            a.ucl_q2 = 2u; a.uel_q2 = 1u; a.uecl_q2 = 2u;
        } else if (eff_rank <= 24) {
            a.ucl_q2 = 1u; a.uel_q1 = 1u; a.uecl_q2 = 2u;
        } else if (eff_rank <= 27) {
            // Exact 2024/25+ UEFA Access List: #25..#28 (incl. BUL #27 eff=26 & SVK #28 eff=27) -> BOTH UECL clubs enter 2QR (0 in 1QR)!
            a.ucl_q1 = 1u; a.uel_q1 = 1u; a.uecl_q2 = 2u;
        } else if (eff_rank == 28) {
            // Russia suspended (54 active): 1 UECL title-holder rebalance vacancy -> exact 55 Q2 + 50 Q1 + 5 PO = 110 direct!
            // Russia included (55 active): full 2 Q2 -> exact 51 Q2 + 58 Q1 + 5 PO = 114 direct!
            a.ucl_q1 = 1u; a.uel_q1 = 1u; a.uecl_q2 = suspend_rus ? 1u : 2u;
        } else if (eff_rank <= (suspend_rus ? 32 : 33)) {
            // Runner-up -> 2QR, 3rd place -> 1QR (KAZ, SVN, MDA, KOS)
            a.ucl_q1 = 1u; a.uel_q1 = 1u; a.uecl_q2 = 1u; a.uecl_q1 = 1u;
        } else if (eff_rank <= (suspend_rus ? 44 : 39)) {
            // Cup winner -> 2QR (e.g. LTU #38 FK TransINVEST!), 2nd & 3rd -> 1QR (LVA..GEO)!
            a.ucl_q1 = 1u; a.uecl_q2 = 1u; a.uecl_q1 = 2u;
            if (!suspend_rus && eff_rank <= 33) a.uel_q1 = 1u;
        } else if (eff_rank <= (suspend_rus ? 48 : 50)) {
            // Cup + 2nd + 3rd -> ALL 3 in 1QR (EST, ISL, ALB, WAL)
            a.ucl_q1 = 1u; a.uecl_q1 = 3u;
        } else {
            // Bottom 5 (rus=0: GIB, MKD #52, AND, MNE, SMR) or 4 (rus=1): Cup + 2nd -> 2 in 1QR!
            a.ucl_q1 = 1u; a.uecl_q1 = 2u;
        }

        // Apply +1 direct UCL European Performance Spot (EPS) to top-2 single-season nations!
        if (i == eps_idx[0] || i == eps_idx[1]) {
            a.ucl_direct++;
            a.has_eps = true;
        }

        al.total_ucl_direct += a.ucl_direct;
        al.total_ucl_all    += a.ucl_direct + a.ucl_q3 + a.ucl_q2 + a.ucl_q1;
        al.total_uel_all    += a.uel_direct + a.uel_q2 + a.uel_q1;
        al.total_uecl_all   += a.uecl_po    + a.uecl_q2 + a.uecl_q1;
    }
    return al;
}

// Pure UEFA 2024/25 coefficient points calculator for UECL (1301398) matches:
//   - Stage 0 (Qualifying): Win = 1.0 (+2 half-pts nation, 0 club), Draw = 0.5 (+1 half-pt nation)
//   - Stage 1/2 (League Phase & KO): Win = 2.0 (+4 half-pts nation, +2 club), Draw = 1.0 (+2 half-pts nation, +1 club)
//   - Knockout round reach bonus (UECL): SF (0x12) = +0.5 (+1 half-pt), Final (0x14) = +0.5 (+1 half-pt)
struct UeclCoeffAward {
    int home_nat_half_pts;
    int away_nat_half_pts;
    int home_club_pts;
    int away_club_pts;
};

static inline UeclCoeffAward uecl_compute_match_coeff(uint8_t stage_idx,
                                                      int result_code, // 1=home win, 2=away win, 0=draw
                                                      uint32_t round_id,
                                                      bool is_decisive_leg) {
    UeclCoeffAward aw{};
    bool is_qual = (stage_idx == 0u);
    if (result_code == 1) {
        aw.home_nat_half_pts = is_qual ? 2 : 4;
        aw.home_club_pts     = is_qual ? 0 : 2;
    } else if (result_code == 2) {
        aw.away_nat_half_pts = is_qual ? 2 : 4;
        aw.away_club_pts     = is_qual ? 0 : 2;
    } else {
        aw.home_nat_half_pts = is_qual ? 1 : 2;
        aw.away_nat_half_pts = is_qual ? 1 : 2;
        aw.home_club_pts     = is_qual ? 0 : 1;
        aw.away_club_pts     = is_qual ? 0 : 1;
    }
    // UECL SF & Final bonus (+0.5 UEFA pts = +1 half-pt to each participant's nation!)
    if (!is_qual && is_decisive_leg && (round_id == 0x12u || round_id == 0x14u)) {
        aw.home_nat_half_pts += 1;
        aw.away_nat_half_pts += 1;
        if (round_id == 0x14u) {
            aw.home_club_pts += 1;
            aw.away_club_pts += 1;
        }
    }
    return aw;
}

// =============================================================================
// 2. Live UECL-36 4-Round Stage 0 Qualifying Builder & Stage 1/2 Transitions
// =============================================================================
// Exact 2024/25+ 4-round UEFA Conference League Qualifying Structure (0 shortfalls -> 24 PO winners!):
//   * suspend_rus=true  (54 active -> 112 direct + 42 drops = 154 slots):
//       - Q1 (0x95): 54 direct -> 27w
//       - Q2 (0x96): 98 teams = 27 Q1w + 18 ph [12 UCL Q1l + 6 UEL Q1l] + 53 direct (1 LIE + 52 MP) -> 49w
//       - Q3 (0x97): 60 teams = 49 Q2w + 11 ph [2 UCL Q1l byes + 9 UEL Q2l] + 0 direct -> 30w
//       - PO (0x15): 48 teams = 30 Q3w +  5 Top-5 direct + 13 ph [6 UEL Q3 CPl + 7 UEL Q3 MPl] -> 24w!
//   * suspend_rus=false (55 active -> 114 direct + 42 drops = 156 slots):
//       - Q1 (0x95): 58 direct -> 29w
//       - Q2 (0x96): 98 teams = 29 Q1w + 18 ph + 51 direct -> 49w
//       - Q3 (0x97): 60 teams = 49 Q2w + 11 ph +  0 direct -> 30w
//       - PO (0x15): 48 teams = 30 Q3w +  5 Top-5 direct + 13 ph -> 24w!
//   * ZERO ghost badges: the 42 temporary placeholders are picked from the bottom of the non-qualifying
//     pool and NEVER receive TEAM+0xAC=UECL until replaced by live UCL/UEL drop-downs in hook_uecl36_slot115!
struct UefaUeclAllocPlan {
    int n_q1;
    int n_q2;
    int n_q3;
    int n_po;
    int q2_ph_count;   // Always 18 (slots q2_idx[0..17] are temporary drop-down placeholders!)
    int q3_ph_count;   // Always 11 (slots q3_idx[0..10] are temporary drop-down placeholders!)
    int po_real_count; // Always  5 (slots po_idx[0..4] are real Top-5 direct; po_idx[5..17] are 13 placeholders!)
    int q1_idx[64];
    int q2_idx[80];
    int q3_idx[16];
    int po_idx[24];
};

static inline UefaUeclAllocPlan uefa36_plan_uecl_alloc_pure(const UefaPoolClub* pool, int n_pool,
                                                            const int32_t* locked_uids, int n_locked,
                                                            bool suspend_rus = g_mf_cfg.suspend_russian_clubs_uefa,
                                                            uint16_t season_yr = 0u) {
    UefaUeclAllocPlan plan{};
    if (!pool || n_pool <= 0) return plan;

    const UefaQualRoundSpec sp_q1 = uefa_get_qual_round_spec_pure(2, 0, suspend_rus);
    const UefaQualRoundSpec sp_q2 = uefa_get_qual_round_spec_pure(2, 1, suspend_rus);
    const UefaQualRoundSpec sp_q3 = uefa_get_qual_round_spec_pure(2, 2, suspend_rus);
    const UefaQualRoundSpec sp_po = uefa_get_qual_round_spec_pure(2, 3, suspend_rus);
    const int want_q1     = static_cast<int>(sp_q1.new_teams);       // 54 (rus=0) or 58 (rus=1)
    const int want_q2_ph  = 18;                                      // 12 UCL Q1l + 6 UEL Q1l
    const int want_q2_dir = static_cast<int>(sp_q2.new_teams) - 18;  // 53 (rus=0) or 51 (rus=1)
    const int want_q3_ph  = 11;                                      // 2 UCL Q1l byes + 9 UEL Q2l
    const int want_q3_dir = static_cast<int>(sp_q3.new_teams) - 11;  // 0
    const int want_po_dir = 5;                                       // Top-5 x1
    const int want_po_ph  = static_cast<int>(sp_po.new_teams) - 5;   // 13 (6 UEL Q3 CPl + 7 UEL Q3 MPl)
    plan.q2_ph_count   = want_q2_ph;
    plan.q3_ph_count   = want_q3_ph;
    plan.po_real_count = want_po_dir;

    bool used[2048] = {};
    int cap_n = (n_pool < 2048) ? n_pool : 2048;
    int lie_used = 0;

    auto is_locked = [&](int32_t cuid) -> bool {
        if (cuid <= 0) return false;
        for (int i = 0; i < n_locked; ++i) if (locked_uids[i] == cuid) return true;
        return false;
    };
    const bool is_s1_2024 = (season_yr == 2024u && era_start_year() == 2024u && suspend_rus);
    auto is_valid_uecl = [&](int idx) -> bool {
        if (idx < 0 || idx >= cap_n || used[idx]) return false;
        const auto& c = pool[idx];
        if (is_locked(c.club_uid)) return false;
        if (c.nat_uid == MF_NAT_LIE && lie_used >= 1) return false; // STRICT LIE <= 1!
        bool s1_wl = is_s1_2024 && uefa_is_s1_2024_uecl_club_pure(c.club_uid);
        return uefa_is_valid_euro_team_pure(c.elig, 2, c.is_cup_winner, suspend_rus, s1_wl);
    };
    auto find_by_uid = [&](int32_t cuid) -> int {
        if (cuid <= 0) return -1;
        for (int i = 0; i < cap_n; ++i) {
            if (pool[i].club_uid == cuid && is_valid_uecl(i)) return i;
        }
        return -1;
    };
    auto dom_score = [&](int idx, bool prefer_cup_winner = false) -> double {
        const auto& c = pool[idx];
        double sc = 0.0;
        int s1_ov = is_s1_2024 ? uefa_s1_2024_uecl_override_pure(c.club_uid) : 0;
        if (s1_ov > 0)                       sc += 450000.0;
        if (c.has_db_uecl_tag && s1_ov >= 0) sc += 300000.0;
        if (c.is_cup_winner)                 sc += prefer_cup_winner ? 600000.0 : 250000.0;
        if (s1_ov < 0)                       sc -= 250000.0;
        if (c.last_pos > 0 && c.last_pos <= 24) sc += 100000.0 + (25.0 - static_cast<double>(c.last_pos)) * 3000.0;
        sc += static_cast<double>(c.team_rep) * 0.8 + static_cast<double>(c.uefa_coeff) * 18.0;
        return sc;
    };

    // Dynamically detect LIE's raw rank in pool (e.g. 39 when RUS suspended, 40 when RUS active,
    // or any dynamic UEFA rank in future seasons) and whether any league nation shares that rank.
    int lie_raw_rk = -1;
    for (int i = 0; i < cap_n; ++i) {
        if (pool[i].nat_uid == MF_NAT_LIE && pool[i].nat_rank_1based > 0) {
            lie_raw_rk = pool[i].nat_rank_1based;
            break;
        }
    }
    bool has_non_lie_at_lie_rk = false;
    if (lie_raw_rk > 0) {
        for (int i = 0; i < cap_n; ++i) {
            if (pool[i].nat_uid != MF_NAT_LIE && pool[i].nat_rank_1based == lie_raw_rk) {
                has_non_lie_at_lie_rk = true;
                break;
            }
        }
    }
    auto eff_rank_of = [&](int raw_rk) -> int {
        return (lie_raw_rk > 0 && !has_non_lie_at_lie_rk && raw_rk > lie_raw_rk) ? (raw_rk - 1) : raw_rk;
    };

    int nat_cnt[64] = {};
    int q1_nat_cnt[64] = {};
    int q2_nat_cnt[64] = {};
    auto bump = [&](int idx, bool is_q1, bool is_q2 = false) {
        if (pool[idx].nat_uid == MF_NAT_LIE) {
            ++lie_used;
            return; // LIE has its own dedicated 1-club statute; NEVER consume league rank #40's counter!
        }
        int er = eff_rank_of(pool[idx].nat_rank_1based);
        if (er >= 1 && er < 64) {
            ++nat_cnt[er];
            if (is_q1) ++q1_nat_cnt[er];
            if (is_q2) ++q2_nat_cnt[er];
        }
    };

    // Exact round-specific Access List targets per effective league rank er (1..53 rus=0, 1..54 rus=1)
    auto want_q2_for_er = [&](int er) -> int {
        if (er >= 6  && er <= 12) return 1;
        if (er >= 13 && er <= 27) return 2;
        if (er == 28)             return suspend_rus ? 1 : 2;
        if (er >= 29 && er <= (suspend_rus ? 44 : 39)) return 1;
        return 0;
    };
    auto want_q1_for_er = [&](int er) -> int {
        if (er >= 29 && er <= (suspend_rus ? 32 : 33)) return 1;
        if (er >= (suspend_rus ? 33 : 34) && er <= (suspend_rus ? 44 : 39)) return 2;
        if (er >= (suspend_rus ? 45 : 40) && er <= (suspend_rus ? 48 : 50)) return 3;
        if (er >= (suspend_rus ? 49 : 51) && er <= (suspend_rus ? 53 : 54)) return 2;
        return 0;
    };
    auto want_total_for_er = [&](int er) -> int {
        if (er >= 1 && er <= 5) return 1;
        return want_q2_for_er(er) + want_q1_for_er(er);
    };

    auto pick_best_for_er = [&](int target_er, bool prefer_cup_winner, int max_per_nat_override = 99) -> int {
        int best = -1;
        double best_sc = -1e18;
        for (int i = 0; i < cap_n; ++i) {
            if (!is_valid_uecl(i)) continue;
            if (pool[i].nat_uid == MF_NAT_LIE) continue;
            int er = eff_rank_of(pool[i].nat_rank_1based);
            if (er != target_er) continue;
            if (er >= 1 && er < 64 && nat_cnt[er] >= max_per_nat_override) continue;
            double sc = dom_score(i, prefer_cup_winner);
            if (sc > best_sc) { best_sc = sc; best = i; }
        }
        return best;
    };
    auto pick_placeholder_low_for_rank = [&](int target_er, int max_per_nat_override) -> int {
        int worst = -1;
        double worst_sc = 1e18;
        for (int i = 0; i < cap_n; ++i) {
            if (!is_valid_uecl(i)) continue;
            if (pool[i].nat_uid == MF_NAT_LIE) continue;
            int er = eff_rank_of(pool[i].nat_rank_1based);
            if (er != target_er) continue;
            if (er >= 1 && er < 64 && nat_cnt[er] >= max_per_nat_override) continue;
            double sc = dom_score(i, false);
            if (sc < worst_sc) { worst_sc = sc; worst = i; }
        }
        return worst;
    };
    auto pick_lie_best = [&]() -> int {
        if (lie_used >= 1) return -1;
        int best = -1;
        double best_sc = -1e18;
        for (int i = 0; i < cap_n; ++i) {
            if (!is_valid_uecl(i) || pool[i].nat_uid != MF_NAT_LIE) continue;
            double sc = dom_score(i, true);
            if (sc > best_sc) { best_sc = sc; best = i; }
        }
        return best;
    };

    auto add_po = [&](int idx) { if (idx >= 0 && !used[idx] && plan.n_po < static_cast<int>(sp_po.new_teams)) { used[idx] = true; bump(idx, false, false); plan.po_idx[plan.n_po++] = idx; } };
    auto add_q3 = [&](int idx) { if (idx >= 0 && !used[idx] && plan.n_q3 < static_cast<int>(sp_q3.new_teams)) { used[idx] = true; bump(idx, false, false); plan.q3_idx[plan.n_q3++] = idx; } };
    auto add_q2 = [&](int idx) { if (idx >= 0 && !used[idx] && plan.n_q2 < static_cast<int>(sp_q2.new_teams)) { used[idx] = true; bump(idx, false, true);  plan.q2_idx[plan.n_q2++] = idx; } };
    auto add_q1 = [&](int idx) { if (idx >= 0 && !used[idx] && plan.n_q1 < want_q1)                            { used[idx] = true; bump(idx, true,  false); plan.q1_idx[plan.n_q1++] = idx; } };

    // v0.9.9 EXACT UEFA 2024/25+ ROUND-BY-ROUND ALLOCATOR:
    //   * rus=0 (54 active): 5 PO + 55 Q2 + 50 Q1 = 110 real direct + 42 placeholders = 152 Stage 0 slots
    //   * rus=1 (55 active): 5 PO + 51 Q2 + 58 Q1 = 114 real direct + 42 placeholders = 156 Stage 0 slots
    int po_dir[8] = {},  n_po_dir = 0;
    int q1_dir[64] = {}, n_q1_dir = 0;
    int q2_dir[64] = {}, n_q2_dir = 0;
    int q3_dir[4] = {},  n_q3_dir = 0;
    int q2_ph[20] = {},  n_q2_ph = 0;
    int q3_ph[14] = {},  n_q3_ph = 0;
    int po_ph[16] = {},  n_po_ph = 0;

    auto take_direct = [&](int idx, int* dst, int& dst_n, int dst_cap, bool is_q1, bool is_q2 = false) -> bool {
        if (idx < 0 || used[idx] || dst_n >= dst_cap) return false;
        used[idx] = true;
        bump(idx, is_q1, is_q2);
        dst[dst_n++] = idx;
        return true;
    };

    // 0. Season 1 (2024/25, Russia suspended): pin ALL exact real 110 Wikipedia entrants to their exact rounds FIRST!
    //    (5 PO + 55 2QR [incl. BUL #27, SVK #28, LIE, LTU #38 D2 cup winner FK TransINVEST] + 50 1QR [incl. MKD #52 GFK Tikves]!)
    if (is_s1_2024) {
        for (int i = 0; i < UEFA_S1_2024_UECL_PO_CNT; ++i) take_direct(find_by_uid(kUecl2024PO[i]), po_dir, n_po_dir, want_po_dir, false, false);
        for (int i = 0; i < UEFA_S1_2024_UECL_Q2_CNT; ++i) take_direct(find_by_uid(kUecl2024Q2[i]), q2_dir, n_q2_dir, want_q2_dir, false, true);
        for (int i = 0; i < UEFA_S1_2024_UECL_Q1_CNT; ++i) take_direct(find_by_uid(kUecl2024Q1[i]), q1_dir, n_q1_dir, want_q1,     true,  false);
    }

    // 1. Direct PO [0..4] (5): EXACT 5 Top-5 x1 (ENG/ESP/GER/ITA/FRA strictly enter ONLY in PO!)
    for (int er = 1; er <= 5 && n_po_dir < want_po_dir; ++er) {
        if (nat_cnt[er] >= 1) continue;
        take_direct(pick_best_for_er(er, false, 1), po_dir, n_po_dir, want_po_dir, false, false);
    }

    // 2. Direct Q2 [18..18+want_q2_dir-1] (55 rus=0 or 51 rus=1):
    //    Assigned BEFORE Q1 so cup winners of #33..#44 (e.g. LTU #38!) enter 2QR directly, NOT 1QR!
    //    * LIE (1 cup winner)
    //    * er 6..12 (7 x 1)
    //    * er 13..27 (15 x 2 — incl. BUL #27 & SVK #28!) + er 28 (1 if rus=0 else 2)
    //    * er 29..32/33 (4/5 x 1 runner-up)
    //    * er 33..44 / 34..39 (12/6 x 1 cup winner priority!)
    take_direct(pick_lie_best(), q2_dir, n_q2_dir, want_q2_dir, false, true);
    const int max_er = suspend_rus ? 53 : 54;
    for (int pass = 0; pass < 2 && n_q2_dir < want_q2_dir; ++pass) {
        for (int er = 6; er <= max_er && n_q2_dir < want_q2_dir; ++er) {
            int wq2 = want_q2_for_er(er);
            if (q2_nat_cnt[er] >= wq2 || nat_cnt[er] >= want_total_for_er(er)) continue;
            bool cw_prio = (er >= (suspend_rus ? 33 : 34));
            take_direct(pick_best_for_er(er, cw_prio, want_total_for_er(er)), q2_dir, n_q2_dir, want_q2_dir, false, true);
        }
    }

    // 3. Direct Q1 [0..want_q1-1] (50 rus=0 or 58 rus=1):
    //    * er 29..32/33: 1 (3rd place)
    //    * er 33..44/34..39: 2 (2nd & 3rd place)
    //    * er 45..48/40..50: 3 (cup + 2nd + 3rd)
    //    * er 49..53/51..54: 2 (cup + 2nd — incl. MKD #52!)
    for (int pass = 0; pass < 3 && n_q1_dir < want_q1; ++pass) {
        for (int er = max_er; er >= 29 && n_q1_dir < want_q1; --er) {
            int wq1 = want_q1_for_er(er);
            if (q1_nat_cnt[er] >= wq1 || nat_cnt[er] >= want_total_for_er(er)) continue;
            take_direct(pick_best_for_er(er, false, want_total_for_er(er)), q1_dir, n_q1_dir, want_q1, true, false);
        }
    }

    // 4. Direct Q3 (0 slots in exact 110/114 mode; kept generic for future flexibility)
    for (int er = 13; er <= 50 && n_q3_dir < want_q3_dir; ++er) {
        if (nat_cnt[er] >= want_total_for_er(er)) continue;
        take_direct(pick_best_for_er(er, false, want_total_for_er(er)), q3_dir, n_q3_dir, want_q3_dir, false, false);
    }

    // 5. Temporary drop-down placeholders (overwritten live by UCL/UEL losers in hook_uecl36_slot115!):
    //    Q2[0..17] (18), Q3[0..10] (11), PO[5..17] (13) — picked from BOTTOM of non-qualifying pool,
    //    NEVER Top-5, NEVER LIE, and NEVER tagged with TEAM+0xAC=UECL in uecl36_launch_stage0_qual!
    for (int pass = 0; pass < 4 && n_q2_ph < want_q2_ph; ++pass) {
        int lim = 4 + pass * 2;
        for (int r = 12; r <= 50 && n_q2_ph < want_q2_ph; ++r) {
            take_direct(pick_placeholder_low_for_rank(r, lim), q2_ph, n_q2_ph, want_q2_ph, false);
        }
    }
    for (int pass = 0; pass < 4 && n_q3_ph < want_q3_ph; ++pass) {
        int lim = 5 + pass * 2;
        for (int r = 10; r <= 50 && n_q3_ph < want_q3_ph; ++r) {
            take_direct(pick_placeholder_low_for_rank(r, lim), q3_ph, n_q3_ph, want_q3_ph, false);
        }
    }
    for (int pass = 0; pass < 4 && n_po_ph < want_po_ph; ++pass) {
        int lim = 6 + pass * 2;
        for (int r = 6; r <= 50 && n_po_ph < want_po_ph; ++r) {
            take_direct(pick_placeholder_low_for_rank(r, lim), po_ph, n_po_ph, want_po_ph, false);
        }
    }

    // Copy into exact protected output slices:
    //   Q1[0..want_q1-1], Q2[0..17 ph | 18..end direct], Q3[0..10 ph | 11..end direct], PO[0..4 Top-5 | 5..17 ph]!
    for (int i = 0; i < n_q1_dir; ++i) plan.q1_idx[plan.n_q1++] = q1_dir[i];
    for (int i = 0; i < n_q2_ph;  ++i) plan.q2_idx[plan.n_q2++] = q2_ph[i];
    for (int i = 0; i < n_q2_dir; ++i) plan.q2_idx[plan.n_q2++] = q2_dir[i];
    for (int i = 0; i < n_q3_ph;  ++i) plan.q3_idx[plan.n_q3++] = q3_ph[i];
    for (int i = 0; i < n_q3_dir; ++i) plan.q3_idx[plan.n_q3++] = q3_dir[i];
    for (int i = 0; i < n_po_dir; ++i) plan.po_idx[plan.n_po++] = po_dir[i];
    for (int i = 0; i < n_po_ph;  ++i) plan.po_idx[plan.n_po++] = po_ph[i];

    // 6. Tier-guarded fallback for smaller synthetic test DBs (NEVER puts Top-5 in Q1/Q2/Q3 or >1 in PO, LIE <= 1!)
    auto pick_fb = [&](int min_rank, int max_per_nat) -> int {
        int best = -1;
        double best_sc = -1e18;
        for (int i = 0; i < cap_n; ++i) {
            if (!is_valid_uecl(i)) continue;
            if (pool[i].nat_uid == MF_NAT_LIE) continue;
            if (pool[i].nat_rank_1based < min_rank) continue;
            int rk = pool[i].nat_rank_1based;
            if (rk >= 1 && rk < 64 && nat_cnt[rk] >= max_per_nat) continue;
            double sc = uefa_club_priority_score(pool[i], 2);
            if (sc > best_sc) { best_sc = sc; best = i; }
        }
        return best;
    };
    const int tot_q2 = static_cast<int>(sp_q2.new_teams);
    const int tot_q3 = static_cast<int>(sp_q3.new_teams);
    const int tot_po = static_cast<int>(sp_po.new_teams);
    for (int pass = 0; pass < 4; ++pass) {
        int lim = (pass == 0) ? 3 : ((pass == 1) ? 5 : ((pass == 2) ? 8 : 16));
        while (plan.n_po < tot_po)  { int idx = pick_fb(6, lim); if (idx < 0) break; add_po(idx); }
        while (plan.n_q3 < tot_q3)  { int idx = pick_fb(6, lim); if (idx < 0) break; add_q3(idx); }
        while (plan.n_q2 < tot_q2)  { int idx = pick_fb(6, lim); if (idx < 0) break; add_q2(idx); }
        while (plan.n_q1 < want_q1) { int idx = pick_fb((pass == 0) ? 26 : ((pass == 1) ? 16 : 6), (pass < 2) ? 2 : lim); if (idx < 0) break; add_q1(idx); }
    }

    // Sort ONLY Q1 by coeff; preserve exact protected placeholder vs direct sub-slices in Q2, Q3, PO!
    for (int a = 0; a < plan.n_q1 - 1; ++a) {
        for (int b = a + 1; b < plan.n_q1; ++b) {
            float ca = pool[plan.q1_idx[a]].uefa_coeff + static_cast<float>(pool[plan.q1_idx[a]].team_rep) * 0.002f;
            float cb = pool[plan.q1_idx[b]].uefa_coeff + static_cast<float>(pool[plan.q1_idx[b]].team_rep) * 0.002f;
            if (cb > ca) { int t = plan.q1_idx[a]; plan.q1_idx[a] = plan.q1_idx[b]; plan.q1_idx[b] = t; }
        }
    }
    return plan;
}

static inline void* uecl36_build_stage0_qual_settings(void* comp) {
    using GameNewFn     = void* (__cdecl*)(uint32_t);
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
    const bool sus_rus = g_mf_cfg.suspend_russian_clubs_uefa;
    uint16_t total_slots = 0u;
    for (int r = 0; r < 4; ++r) total_slots = static_cast<uint16_t>(total_slots + uefa_get_qual_round_spec_pure(2, r, sus_rus).new_teams);
    *reinterpret_cast<uint32_t*>(css + 0x04) = 0u;
    *reinterpret_cast<uint16_t*>(css + 0x08) = total_slots; // 154 (112 dir + 42 drops, rus=0) or 156 (114 dir + 42 drops, rus=1) -> 24 POw!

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
        const UefaQualRoundSpec qr = uefa_get_qual_round_spec_pure(2, r, sus_rus);
        reinterpret_cast<CsSetRoundFn>(VA_CS_SET_ROUND)(cb, qr.rid);
        if (r == 0) {
            reinterpret_cast<CsDrawYmdFn>(VA_CS_SET_DRAW_YMD)(cb, 1200u, 24u, 5u /*Jun*/, 2000u, 4u /*Wed*/);
        } else {
            // +2 days after prev round so Thursday UEL 2nd legs ALWAYS complete before UECL Q2/Q3/PO drop-down draws!
            reinterpret_cast<CsLinkPrevFn>(VA_CS_LINK_PREV_ROUND)(cb, 1200u, qr.prev_rid, 2u);
        }
        // EXACT weekday anchor: dow = 5u (Thursday) -> 100% Thu in EVERY year (0 Sundays!)
        reinterpret_cast<CsSetDateFn>(VA_CS_SET_ROUND_DATE)(cb, 1945u, qr.day, qr.mon0, 2000u, qr.dow, 0u);

        *reinterpret_cast<uint16_t*>(cb + 0x20) = UEFA_QUAL_DRAW_FLAGS; // 0x400A: seeded + same-nation avoid + 2-leg!
        *reinterpret_cast<uint16_t*>(cb + 0x22) = 0u;
        *reinterpret_cast<uint16_t*>(cb + 0x26) = qr.n_teams;
        *reinterpret_cast<uint16_t*>(cb + 0x28) = qr.n_matches;
        *reinterpret_cast<uint16_t*>(cb + 0x2A) = qr.new_teams;
        cb[0x32] = 0u;
        cb[0x34] = 2u;
        *reinterpret_cast<uint16_t*>(cb + 0x36) = 7u;
        *reinterpret_cast<uint16_t*>(cb + 0x38) = 1945u;
        cb[0x4D] = (r == 3) ? 0xFEu : 0xFFu;
        cb[0x4E] = 0xFEu;

        uint32_t wp = euro_prize_uecl_qual_gbp(r);
        reinterpret_cast<CsSetPrizeFn>(VA_CS_SET_PRIZE)(cb, wp, 0u, 0u);
        reinterpret_cast<CsCommitFn>(VA_CS_COMMIT_ROUND)(cb);
    }

    reinterpret_cast<CssFlagsFn>(VA_CSS_SET_FLAGS)(css, 0u, 0u);
    for (int r = 0; r < 4; ++r) {
        reinterpret_cast<CssOutcomeFn>(VA_CSS_ADD_OUTCOME)(css, uefa_get_qual_round_spec_pure(2, r, sus_rus).rid, 1u, -1, -1);
    }
    // IMPORTANT: NO call promoting PO winners into UEL (0x13DB94)!
    // Instead, 24 PO winners advance to UECL Stage 1 (36-team Swiss League Phase) + 12 UEL PO losers!

    reinterpret_cast<CsDtorFn>(VA_CS_DTOR)(cb);
    return css;
}

// Collect STRICTLY ONLY UEL Play-Off (r == 3) losers (max 12) for UECL Stage 1 League Phase!
// NEVER pulls UEL Q1/Q2/Q3 losers (they already dropped into UECL Q2/Q3/PO qualifying!), and NEVER pulls active UEL clubs!
static inline void uecl36_collect_uel_qual_drop_downs(void* uecl_comp, FmTeamVec* dst, int max_add) {
    if (!is_plausible_ptr(uecl_comp) || !dst || max_add <= 0) return;
    uint16_t yr = mf_comp_year(uecl_comp);
    uefa_reg_ensure_year(yr);

    // Save/Load-Invariant sibling Stage 1 lock (never rely solely on volatile g_uefa_reg across reloads!)
    int32_t live_other_uids[96] = {};
    int n_live_other = 0;
    uefa36_collect_live_locked_uids(uecl_comp, 2, yr, live_other_uids, n_live_other, 96, false);

    int added = 0;
    auto try_add = [&](void* tm) {
        if (added >= max_add || !is_plausible_ptr(tm)) return;
        // Live UEL PO drop-downs already qualified legally (bypass div_level<=1 so D2 cup winners like SKN St. Polten never drop!)
        if (!uefa_is_valid_euro_team_live(tm, 2, true, true)) return;
        void* club = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(tm) + 0x38);
        int32_t cuid = is_plausible_ptr(club) ? safe_get_uid(club) : 0;
        if (uefa_reg_in_other_tier(yr, 2, tm, cuid)) return;
        if (cuid > 0) {
            for (int k = 0; k < n_live_other; ++k) if (live_other_uids[k] == cuid) return;
        }
        for (int j = 0; j < dst->count; ++j) if (dst->data[j] == tm) return;
        fm_team_vec_push(dst, tm);
        ++added;
    };

    void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
    void* uel_comp = is_plausible_ptr(comp_mgr)
        ? reinterpret_cast<void* (__thiscall*)(void*, int32_t)>(0x00582440u)(comp_mgr, MF_UID_UEL)
        : nullptr;

    // 1. Primary path (exact 2024/25 UEFA rule): ONLY UEL Play-Off (r == 3) losers (exact 12 clubs!)
    int n_po_l = 0;
    if (is_plausible_ptr(uel_comp)) {
        void* uel_po_l[24] = {};
        n_po_l = uefa36_extract_round_losers(uel_comp, 3 /*UEL PO*/, 0 /*all 12*/, uel_po_l, 12);
        for (int i = 0; i < n_po_l && added < max_add; ++i) {
            try_add(uel_po_l[i]);
        }
    }

    // 2. Legacy save fallback ONLY if UEL had no 4-round Stage 0 PO (e.g. old pre-v0.3.0 save)
    if (added < max_add && n_po_l == 0) {
        for (int i = 0; i < g_uefa_reg.uel_drop_cnt && added < max_add; ++i) {
            try_add(g_uefa_reg.uel_drop_teams[i]);
        }
    }
    if (g_mf_cfg.log_events) {
        log_newgame_diag("UECL36_STAGE1_UEL_DROPS: yr=%u uel_po_l=%d added=%d/%d (strict UEL PO only)",
                         static_cast<unsigned>(yr), n_po_l, added, max_add);
    }
}

// Build ALL 154 (rus=0) / 156 (rus=1) valid non-NULL UEFA D1 First-Team clubs for 4-round UECL Stage 0 Qualifying!
// Strictly disjoint from UCL & UEL, 100% 55-nation Access List parity (0 shortfalls, 0 ghost placeholder badges)!
// When create_stage == false (Season 2+ pre-stage tag sync inside hook_eur_alloc_itc), updates ONLY TEAM+0xAC tags!
static inline bool uecl36_launch_stage0_qual(void* comp, bool create_stage = true) {
    if (!is_plausible_ptr(comp)) return false;
    uint16_t yr = mf_comp_year(comp);
    if (yr < 2000u) yr = *reinterpret_cast<const uint16_t*>(0x014EAB3Au);
    uefa_qreg_ensure_year(yr);

    int32_t nat_rank_uids[64] = {};
    int     n_nat_ranks = 0;
    int32_t eps_uids[2] = { MF_NAT_ITA, MF_NAT_GER };
    uefa36_read_eur_seeding_ranks(nullptr, comp, yr, nat_rank_uids, n_nat_ranks, eps_uids);
    auto get_nat_rank = [&](int32_t nuid) -> int {
        for (int i = 0; i < n_nat_ranks; ++i) if (nat_rank_uids[i] == nuid) return i + 1;
        return uefa36_default_nat_rank_2024(nuid);
    };

    // Lock all REAL UCL + REAL UEL Direct & Qualifying clubs (+ UEL's 20 bottom-table placeholders to avoid CUP_STAGE ptr clash)
    int32_t locked[320] = {};
    int n_locked = 0;
    auto push_lk = [&](int32_t cuid) {
        if (cuid <= 0 || n_locked >= 320) return;
        for (int i = 0; i < n_locked; ++i) if (locked[i] == cuid) return;
        locked[n_locked++] = cuid;
    };
    for (int i = 0; i < g_uefa_qual_reg.n_ucl_dir; ++i) push_lk(g_uefa_qual_reg.ucl_dir_uids[i]);
    for (int i = 0; i < g_uefa_qual_reg.n_ucl_q;   ++i) push_lk(g_uefa_qual_reg.ucl_q_uids[i]);
    for (int i = 0; i < g_uefa_qual_reg.n_uel_dir; ++i) push_lk(g_uefa_qual_reg.uel_dir_uids[i]);
    for (int i = 0; i < g_uefa_qual_reg.n_uel_q;   ++i) push_lk(g_uefa_qual_reg.uel_q_uids[i]);
    for (int i = 0; i < g_uefa_qual_reg.n_uel_ph;  ++i) push_lk(g_uefa_qual_reg.uel_ph_uids[i]);
    // Save/Load-Invariant live Stage 0 lock: ALSO lock every club currently inside live UCL/UEL Stage 0 entries[]
    // (incl. UEL's 20 untagged placeholders even if a save/reload wiped volatile g_uefa_qual_reg!).
    {
        void* comp_mgr_lk = *reinterpret_cast<void* const*>(0x014EAA34u);
        if (is_plausible_ptr(comp_mgr_lk)) {
            using FindCompFn = void* (__thiscall*)(void*, int32_t);
            static const int32_t kSrcUids[2] = { MF_UID_UCL, MF_UID_UEL };
            for (int si = 0; si < 2; ++si) {
                void* sc = reinterpret_cast<FindCompFn>(0x00582440u)(comp_mgr_lk, kSrcUids[si]);
                if (!is_plausible_ptr(sc) || mf_comp_year(sc) != yr) continue;
                void* st0 = mf_comp_get_stage_safe(sc, 0u);
                if (!is_plausible_ptr(st0) || *reinterpret_cast<const uintptr_t*>(st0) != VA_CUP_STAGE_VT) continue;
                const uint8_t* csb = reinterpret_cast<const uint8_t*>(st0);
                int16_t nt0 = *reinterpret_cast<const int16_t*>(csb + 0x24);
                const uint8_t* ent0 = *reinterpret_cast<const uint8_t* const*>(csb + 0x20);
                if (!is_plausible_ptr(ent0) || nt0 <= 0 || nt0 > 256) continue;
                for (int16_t k = 0; k < nt0; ++k) {
                    void* tm0 = *reinterpret_cast<void* const*>(ent0 + static_cast<size_t>(k) * 8u);
                    if (!is_plausible_ptr(tm0)) continue;
                    void* cl0 = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(tm0) + 0x38);
                    push_lk(is_plausible_ptr(cl0) ? safe_get_uid(cl0) : safe_get_uid(tm0));
                }
            }
        }
    }
    if (yr == 2024u && era_start_year() == 2024u && g_mf_cfg.suspend_russian_clubs_uefa) {
        uefa_collect_s1_2024_ucl_uids_pure(locked, n_locked, 320);
        uefa_collect_s1_2024_uel_uids_pure(locked, n_locked, 320);
    } else if (yr == era_start_year() && g_era_uefa_s1.loaded && g_mf_cfg.suspend_russian_clubs_uefa) {
        for (int i = 0; i < g_era_uefa_s1.n_ucl_direct; ++i) push_lk(g_era_uefa_s1.ucl_direct[i]);
        for (int i = 0; i < g_era_uefa_s1.n_ucl_po_cp;  ++i) push_lk(g_era_uefa_s1.ucl_po_cp[i]);
        for (int i = 0; i < g_era_uefa_s1.n_ucl_q3_lp;  ++i) push_lk(g_era_uefa_s1.ucl_q3_lp[i]);
        for (int i = 0; i < g_era_uefa_s1.n_ucl_q2_cp;  ++i) push_lk(g_era_uefa_s1.ucl_q2_cp[i]);
        for (int i = 0; i < g_era_uefa_s1.n_ucl_q2_lp;  ++i) push_lk(g_era_uefa_s1.ucl_q2_lp[i]);
        for (int i = 0; i < g_era_uefa_s1.n_ucl_q1_cp;  ++i) push_lk(g_era_uefa_s1.ucl_q1_cp[i]);
        for (int i = 0; i < g_era_uefa_s1.n_uel_direct; ++i) push_lk(g_era_uefa_s1.uel_direct[i]);
        for (int i = 0; i < g_era_uefa_s1.n_uel_po_dir; ++i) push_lk(g_era_uefa_s1.uel_po_dir[i]);
        for (int i = 0; i < g_era_uefa_s1.n_uel_q3_dir; ++i) push_lk(g_era_uefa_s1.uel_q3_dir[i]);
        for (int i = 0; i < g_era_uefa_s1.n_uel_q2_dir; ++i) push_lk(g_era_uefa_s1.uel_q2_dir[i]);
        for (int i = 0; i < g_era_uefa_s1.n_uel_q1_dir; ++i) push_lk(g_era_uefa_s1.uel_q1_dir[i]);
    }

    static UefaPoolClub s_cpool[2048];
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
        void* nxt_c = *reinterpret_cast<void* const*>(tb + 0xB4);
        if ((is_plausible_ptr(cur_c) && cur_c != comp) || (is_plausible_ptr(nxt_c) && nxt_c != comp)) {
            push_lk(cuid);
            continue;
        }
        UefaPoolClub pc{};
        if (!uefa_extract_live_eligibility(tm, pc.elig)) continue;
        int32_t ils_cup_w = ils_get_inactive_cup_winner_uid(pc.elig.nat_uid, yr);
        bool is_ils_cup_w = (ils_cup_w > 0 && ils_cup_w == cuid);
        bool s1_2024_uecl = (yr == 2024u && era_start_year() == 2024u && g_mf_cfg.suspend_russian_clubs_uefa);
        bool is_s1_uecl_w = s1_2024_uecl && uefa_is_s1_2024_uecl_club_pure(cuid);
        if (!uefa_is_valid_euro_team_pure(pc.elig, 2, is_ils_cup_w, g_mf_cfg.suspend_russian_clubs_uefa, is_s1_uecl_w)) continue;
        pc.team_ptr        = tm;
        pc.club_uid        = cuid;
        pc.nat_uid         = pc.elig.nat_uid;
        pc.nat_rank_1based = get_nat_rank(pc.nat_uid);
        pc.last_pos        = uefa_read_d1_last_pos_live(tb);
        pc.is_cup_winner   = is_ils_cup_w;
        pc.uefa_coeff      = uefa36_get_club_coeff(tm);
        pc.team_rep        = pc.elig.team_rep;
        int  s1_uecl_ov    = s1_2024_uecl ? uefa_s1_2024_uecl_override_pure(cuid) : 0;
        pc.has_db_uecl_tag = (s1_uecl_ov > 0) ||
                             ((s1_uecl_ov == 0) && (yr == era_start_year() && cur_c == comp));
        s_cpool[n_pool++]  = pc;
    }

    const bool sus_rus = g_mf_cfg.suspend_russian_clubs_uefa;
    int exp_total = 0;
    for (int r = 0; r < 4; ++r) exp_total += static_cast<int>(uefa_get_qual_round_spec_pure(2, r, sus_rus).new_teams);
    UefaUeclAllocPlan plan = uefa36_plan_uecl_alloc_pure(s_cpool, n_pool, locked, n_locked, sus_rus, yr);
    if (plan.n_q1 + plan.n_q2 + plan.n_q3 + plan.n_po != exp_total) return false;

    using SetContFn = void (__thiscall*)(void*, void*);
    using SetRndFn  = void (__thiscall*)(void*, uint8_t);
    auto set_cont = reinterpret_cast<SetContFn>(VA_TEAM_SET_CONT_COMP);
    auto set_rnd  = reinterpret_cast<SetRndFn>(VA_TEAM_SET_CONT_ROUND);

    // Clear stale UECL tags across ALL teams in DB before tagging ONLY our clean real direct UECL clubs!
    for (int idx = 0; idx < total_teams; ++idx) {
        void* tm = get_tm(reinterpret_cast<void*>(0x014EAA20u), idx);
        if (!is_plausible_ptr(tm)) continue;
        const uint8_t* tb = reinterpret_cast<const uint8_t*>(tm);
        if (*reinterpret_cast<void* const*>(tb + 0xAC) == comp) {
            set_cont(tm, nullptr);
            set_rnd(tm, 0u);
        }
    }

    FmTeamVec q_teams;
    fm_team_vec_init(&q_teams);
    g_uefa_qual_reg.n_uecl_q = 0;
    int n_real_uecl = 0, n_ph_uecl = 0;
    auto push_q = [&](int idx, uint8_t rnd_tag, bool is_placeholder) {
        void* tm = s_cpool[idx].team_ptr;
        fm_team_vec_push(&q_teams, tm);
        if (!is_placeholder) {
            // ONLY real direct UECL entrants get TEAM+0xAC=UECL (0 ghost UECL badges on 42 drop-down placeholders!)
            set_cont(tm, comp);
            set_rnd(tm, rnd_tag);
            if (g_uefa_qual_reg.n_uecl_q < 160) g_uefa_qual_reg.uecl_q_uids[g_uefa_qual_reg.n_uecl_q++] = s_cpool[idx].club_uid;
            ++n_real_uecl;
        } else {
            ++n_ph_uecl;
        }
    };
    // Exact CUP_STAGE entry order: [Q1(all real), Q2(18 ph + real), Q3(11 ph + real), PO(5 Top-5 real + 13 ph)]!
    for (int i = 0; i < plan.n_q1; ++i) push_q(plan.q1_idx[i], 3u, false);
    for (int i = 0; i < plan.n_q2; ++i) push_q(plan.q2_idx[i], 2u, (i < plan.q2_ph_count));
    for (int i = 0; i < plan.n_q3; ++i) push_q(plan.q3_idx[i], 1u, (i < plan.q3_ph_count));
    for (int i = 0; i < plan.n_po; ++i) push_q(plan.po_idx[i], 0u, (i >= plan.po_real_count));

    if (!create_stage) {
        fm_team_vec_destroy(&q_teams);
        return true;
    }

    using GameNewFn = void*   (__cdecl*)(uint32_t);
    using CupCtorFn = void*   (__thiscall*)(void*, uint8_t, void*, void*, uint8_t);
    using AttachFn  = uint8_t (__thiscall*)(void*, void*, uint8_t);
    void* cs_mem = reinterpret_cast<GameNewFn>(VA_GAME_NEW)(0x30u);
    void* cs = cs_mem ? reinterpret_cast<CupCtorFn>(VA_CUP_STAGE_CTOR)(cs_mem, 0u, &q_teams, nullptr, 0u) : nullptr;
    bool ok = false;
    if (cs) {
        reinterpret_cast<AttachFn>(VA_COMP_ATTACH_STAGE)(comp, cs, 1u);
        ok = true;
        if (g_mf_cfg.log_events) {
            log_newgame_diag("UECL36_ALLOC_MODERN: yr=%u real_direct=%d ph_untagged=%d total=%d (Q1=%d Q2=%d Q3=%d PO=%d -> 24 POw, dow=Thu, sus_rus=%d, 0 ghosts, 0 NULLs)",
                             static_cast<unsigned>(yr), n_real_uecl, n_ph_uecl, exp_total,
                             plan.n_q1, plan.n_q2, plan.n_q3, plan.n_po, sus_rus ? 1 : 0);
        }
    }
    fm_team_vec_destroy(&q_teams);
    return ok;
}

// =============================================================================
// 2B. Pre-Swiss UECL-32 Engine (2021/22 .. 2023/24 in long retro saves ONLY!)
//     Runs classic 32-team UEFA Europa Conference League (8x4 Group Stage +
//     16-team KO) on COMP(1301398) WITHOUT touching classic 32-team UCL/UEL
//     EUR_SEEDING slots or waiting for 4-round UEL drop-downs!
//     100% native FM 2006 RTTI (CUP_STAGE + GROUP_STAGE + CUP_STAGE).
// =============================================================================
struct Uecl32QualSpec {
    uint8_t  rid;
    uint8_t  prev_rid;
    uint16_t n_teams;
    uint16_t n_matches;
    uint16_t new_teams;
    uint8_t  day;
    uint8_t  mon0;
};

static inline Uecl32QualSpec uecl32_get_qual_round_spec_pure(int r) {
    // 2-round Qualifying (96 valid non-UCL/non-UEL European clubs -> exact 32 winners!):
    //   r=0 (Q3, rid=0x20): 64 teams (64 new) -> 32 two-leg ties -> 32 winners (early Aug, Thu)
    //   r=1 (PO, rid=0x15): 64 teams (32 Q3w + 32 seeded new) -> 32 ties -> 32 winners (late Aug, Thu)
    if (r == 0) return { 0x20u, 0x00u, 64u, 32u, 64u,  5u, 7u /*Aug*/ };
    return             { 0x15u, 0x20u, 64u, 32u, 32u, 19u, 7u /*Aug*/ };
}

static inline void* uecl32_build_stage0_qual_settings(void* comp) {
    using GameNewFn     = void* (__cdecl*)(uint32_t);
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
    void* css_mem = gnew(0x48u);
    if (!css_mem) return nullptr;
    uint8_t* css = reinterpret_cast<uint8_t*>(reinterpret_cast<CssCtorFn>(VA_CSS_CTOR)(css_mem));
    if (!css) return nullptr;
    *reinterpret_cast<uint32_t*>(css + 0x04) = 0u;
    *reinterpret_cast<uint16_t*>(css + 0x08) = 96u; // 64 Q3 + 32 PO seeded = 96 -> exact 32 winners!

    uint8_t cb[0x98] = {};
    reinterpret_cast<CsBuilderCtor>(VA_CS_CTOR)(cb, 2000u, comp, css);
    cb[0x25] = 7u;
    *reinterpret_cast<uint16_t*>(cb + 0x2E) = 3u; // ET + Penalties, NO away goals (>= 2021-07-01!)
    *reinterpret_cast<uint16_t*>(cb + 0x30) = 0u;
    cb[0x33] = 0u;
    cb[0x3E] = 0u;
    cb[0x64] = 1u;

    euro_prizes_load_ini_config();
    for (int r = 0; r < 2; ++r) {
        const Uecl32QualSpec qr = uecl32_get_qual_round_spec_pure(r);
        reinterpret_cast<CsSetRoundFn>(VA_CS_SET_ROUND)(cb, qr.rid);
        if (r == 0) {
            reinterpret_cast<CsDrawYmdFn>(VA_CS_SET_DRAW_YMD)(cb, 1200u, 19u, 6u /*Jul*/, 2000u, 2u /*Mon*/);
        } else {
            reinterpret_cast<CsLinkPrevFn>(VA_CS_LINK_PREV_ROUND)(cb, 1200u, qr.prev_rid, 1u);
        }
        reinterpret_cast<CsSetDateFn>(VA_CS_SET_ROUND_DATE)(cb, 1945u, qr.day, qr.mon0, 2000u, 5u /*Thu*/, 0u);
        *reinterpret_cast<uint16_t*>(cb + 0x20) = UEFA_QUAL_DRAW_FLAGS;
        *reinterpret_cast<uint16_t*>(cb + 0x22) = 0u;
        *reinterpret_cast<uint16_t*>(cb + 0x26) = qr.n_teams;
        *reinterpret_cast<uint16_t*>(cb + 0x28) = qr.n_matches;
        *reinterpret_cast<uint16_t*>(cb + 0x2A) = qr.new_teams;
        cb[0x32] = 0u;
        cb[0x34] = 2u;
        *reinterpret_cast<uint16_t*>(cb + 0x36) = 7u;
        *reinterpret_cast<uint16_t*>(cb + 0x38) = 1945u;
        cb[0x4D] = (r == 1) ? 0xFEu : 0xFFu;
        cb[0x4E] = 0xFEu;
        reinterpret_cast<CsSetPrizeFn>(VA_CS_SET_PRIZE)(cb, euro_prize_uecl_qual_gbp(r + 2), 0u, 0u);
        reinterpret_cast<CsCommitFn>(VA_CS_COMMIT_ROUND)(cb);
    }

    reinterpret_cast<CssFlagsFn>(VA_CSS_SET_FLAGS)(css, 0u, 0u);
    reinterpret_cast<CssOutcomeFn>(VA_CSS_ADD_OUTCOME)(css, 0x20u, 1u, -1, -1);
    reinterpret_cast<CssOutcomeFn>(VA_CSS_ADD_OUTCOME)(css, 0x15u, 1u, -1, -1);
    reinterpret_cast<CsDtorFn>(VA_CS_DTOR)(cb);
    return css;
}

static inline void* uecl32_build_stage1_groups_settings(void* comp) {
    using GameNewFn      = void* (__cdecl*)(uint32_t);
    using GsSettingsCtor = void* (__thiscall*)(void*);
    using SetStageNameFn = void  (__thiscall*)(void*, uint8_t);
    using GsAddGroupFn   = void  (__thiscall*)(void*, int32_t, void*);
    using LssCtorFn      = void* (__thiscall*)(void*);
    using LsBuilderCtor  = void  (__thiscall*)(void*, uint16_t, void*, void*);
    using LsBuilderDtor  = void  (__thiscall*)(void*);
    using LsSetDiscFn    = void  (__thiscall*)(void*, const uint8_t*, const uint8_t*, const uint8_t*);
    using LsSetDrawFn    = void  (__thiscall*)(void*, uint8_t, uint16_t, uint8_t);
    using LsAddDateFn    = void  (__thiscall*)(void*, uint8_t, uint8_t, uint16_t, uint16_t, uint8_t, uint8_t);
    using LsAddCondFn    = void  (__thiscall*)(void*, uint8_t, const void*);

    auto gnew = reinterpret_cast<GameNewFn>(VA_GAME_NEW);
    void* gss_mem = gnew(0x24u);
    if (!gss_mem) return nullptr;
    uint8_t* gss = reinterpret_cast<uint8_t*>(reinterpret_cast<GsSettingsCtor>(VA_MF_GS_SETTINGS_CTOR)(gss_mem));
    if (!gss) return nullptr;
    gss[0x08] = 8u; // 8 groups (A..H) x 4 teams = 32 teams!
    gss[0x09] = 0u;
    reinterpret_cast<SetStageNameFn>(VA_MF_GS_SET_STAGE_NAME)(gss, 0x49u); // "Group Stage"
    *reinterpret_cast<uint16_t*>(gss + 0x0A) = 0x0002u; // UEFA same-nation avoidance!

    static const uint8_t kDiscA[4] = { 0, 0, 4, 5 };
    static const uint8_t kDiscB[4] = { 0, 0, 4, 5 };
    static const uint8_t kDiscC[4] = { 3, 3, 4, 5 };
    static const uint8_t kMdDay[6]  = { 16u, 30u, 21u,  4u, 25u,  9u };
    static const uint8_t kMdMon0[6] = {  8u,  8u,  9u, 10u, 10u, 11u }; // Sep..Dec

    for (int g = 0; g < 8; ++g) {
        void* lss_mem = gnew(0xA8u);
        if (!lss_mem) break;
        uint8_t* lss = reinterpret_cast<uint8_t*>(reinterpret_cast<LssCtorFn>(VA_LSS_CTOR)(lss_mem));
        uint8_t builder[0x60] = {};
        reinterpret_cast<LsBuilderCtor>(VA_LS_CTOR)(builder, 2000u, comp, lss);

        *reinterpret_cast<uint32_t*>(lss + 0x04) = 0u;
        *reinterpret_cast<uint16_t*>(lss + 0x08) = 0u;
        lss[0x0A] = 2u; // Double round-robin (6 matchdays!)
        lss[0x0B] = 4u;
        *reinterpret_cast<uint16_t*>(lss + 0x0C) = 4u;
        lss[0x11] = 2u; // Top 2 qualify -> 16 teams into Stage 2 R16!
        lss[0x12] = 0u;
        lss[0x13] = 0u;
        lss[0x14] = 0u;
        lss[0x15] = 3u;
        lss[0x18] = 1u;
        lss[0x2C] = 7u;
        lss[0x2D] = 0u;
        lss[0x2E] = 0u;

        void* tb_arr = lss + 0x1C;
        void** tb_vt = *reinterpret_cast<void***>(tb_arr);
        auto tb_push = reinterpret_cast<void (__thiscall*)(void*, uint8_t)>(tb_vt[0]);
        tb_push(tb_arr, 0u);
        tb_push(tb_arr, 1u);
        tb_push(tb_arr, 3u);

        reinterpret_cast<LsSetDiscFn>(VA_MF_LS_SET_RULE_ARR)(lss, kDiscA, kDiscB, kDiscC);
        uint32_t qcond[4] = { 0x01117604u, 0x011175F8u, static_cast<uint32_t>(MF_STAGE_ID_R16), 0xFFFFFFFFu };
        reinterpret_cast<LsAddCondFn>(VA_MF_LS_ADD_RULE_COND)(lss, 5u, qcond);

        reinterpret_cast<LsSetDrawFn>(VA_MF_LS_SET_DRAW_RULE)(builder, 0u, 1945u, 5u /*Thu*/);
        for (int md = 0; md < 6; ++md) {
            uint16_t hhmm = ((g + md) & 1) ? 2000u : 1745u;
            reinterpret_cast<LsAddDateFn>(VA_MF_LS_ADD_MATCH_DATE)(
                builder, kMdDay[md], kMdMon0[md], 2000u, hhmm, 5u /*Thu*/, 0u);
        }
        reinterpret_cast<GsAddGroupFn>(VA_MF_GS_ADD_GROUP)(gss, g, lss);
        reinterpret_cast<LsBuilderDtor>(VA_LS_DTOR_OFF8)(builder + 8);
    }
    return gss;
}

static inline void* uecl32_build_stage2_ko16_settings(void* comp) {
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

    auto gnew = reinterpret_cast<GameNewFn>(VA_GAME_NEW);
    void* css_mem = gnew(0x48u);
    if (!css_mem) return nullptr;
    uint8_t* css = reinterpret_cast<uint8_t*>(reinterpret_cast<CssCtorFn>(VA_CSS_CTOR)(css_mem));
    if (!css) return nullptr;
    *reinterpret_cast<uint32_t*>(css + 0x04) = 0u;
    *reinterpret_cast<uint16_t*>(css + 0x08) = 16u;

    uint8_t cb[0x98] = {};
    reinterpret_cast<CsBuilderCtor>(VA_CS_CTOR)(cb, 2000u, comp, css);
    cb[0x25] = 7u;
    *reinterpret_cast<uint16_t*>(cb + 0x2E) = 3u; // ET + Pens (no away goals!)
    *reinterpret_cast<uint16_t*>(cb + 0x30) = 0u;
    cb[0x33] = 0u;
    cb[0x3E] = 0u;
    cb[0x64] = 1u;

    struct Ko16Rnd { uint8_t rid; uint8_t prev; uint16_t nt; uint16_t nm; uint16_t nw; uint8_t day; uint8_t mon0; uint8_t dow; uint8_t legs; };
    static const Ko16Rnd kKo16[4] = {
        { MF_STAGE_ID_R16, 0x00u,           16u, 8u, 16u, 10u, 2u /*Mar*/, 5u /*Thu*/, 2u },
        { 0x11u /*QF*/,    MF_STAGE_ID_R16,  8u, 4u,  0u,  7u, 3u /*Apr*/, 5u /*Thu*/, 2u },
        { 0x12u /*SF*/,    0x11u,            4u, 2u,  0u, 28u, 3u /*Apr*/, 5u /*Thu*/, 2u },
        { 0x14u /*Final*/, 0x12u,            2u, 1u,  0u, 25u, 4u /*May*/, 4u /*Wed*/, 1u },
    };
    for (int r = 0; r < 4; ++r) {
        const auto& kr = kKo16[r];
        reinterpret_cast<CsSetRoundFn>(VA_CS_SET_ROUND)(cb, kr.rid);
        if (r == 0) {
            reinterpret_cast<CsSetDrawFn>(VA_MF_CS_SET_DRAW_DATE)(cb, reinterpret_cast<void*>(0x014EAB34u));
        } else {
            reinterpret_cast<CsLinkPrevFn>(VA_CS_LINK_PREV_ROUND)(cb, 1200u, kr.prev, 1u);
        }
        reinterpret_cast<CsSetDateFn>(VA_CS_SET_ROUND_DATE)(cb, 1945u, kr.day, kr.mon0, 2001u, kr.dow, 0u);
        *reinterpret_cast<uint16_t*>(cb + 0x20) = (r == 0) ? 4u : 0u;
        *reinterpret_cast<uint16_t*>(cb + 0x22) = (kr.legs == 1u) ? 3u : 0u;
        *reinterpret_cast<uint16_t*>(cb + 0x26) = kr.nt;
        *reinterpret_cast<uint16_t*>(cb + 0x28) = kr.nm;
        *reinterpret_cast<uint16_t*>(cb + 0x2A) = kr.nw;
        cb[0x32] = (kr.legs == 1u) ? 6u : 0u; // Single-leg neutral venue Final!
        cb[0x34] = kr.legs;
        *reinterpret_cast<uint16_t*>(cb + 0x36) = (kr.legs == 2u) ? 7u : 0u;
        *reinterpret_cast<uint16_t*>(cb + 0x38) = 1945u;
        cb[0x4D] = (kr.rid == 0x14u) ? 0xFEu : 0xFFu;
        cb[0x4E] = 0xFEu;
        if (kr.rid == 0x14u) {
            reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 0u, 0u, -1, -1);
            reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 1u, 1u, -1, -1);
        }
        reinterpret_cast<CsCommitFn>(VA_CS_COMMIT_ROUND)(cb);
    }

    reinterpret_cast<CssFlagsFn>(VA_CSS_SET_FLAGS)(css, 0u, 0u);
    for (int r = 0; r < 4; ++r) {
        reinterpret_cast<CssOutcomeFn>(VA_CSS_ADD_OUTCOME)(css, kKo16[r].rid, 1u, -1, -1);
    }
    reinterpret_cast<CssOutcomeFn>(VA_CSS_ADD_OUTCOME)(css, 0x14u, 0u, -1, -1);
    reinterpret_cast<CsDtorFn>(VA_CS_DTOR)(cb);
    return css;
}

static inline bool uecl32_launch_stage0_qual(void* comp) {
    if (!is_plausible_ptr(comp)) return false;
    uint16_t yr = mf_comp_year(comp);
    if (yr < 2000u) yr = mf_live_euro_season_year();
    const bool sus_rus = mf_suspend_russia_for_year(yr);

    // Collect top 96 valid European D1 clubs strictly disjoint from live UCL (1301394) & UEL (1301396)
    struct Cand32 { void* tm; int32_t nat_uid; float score; bool tagged_uecl; };
    static Cand32 s_c32[1024];
    int nc = 0;

    void* team_mgr = *reinterpret_cast<void* const*>(0x014EAA84u);
    void* arr = is_plausible_ptr(team_mgr) ? *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(team_mgr) + 4) : nullptr;
    int total_teams = is_plausible_ptr(arr) ? *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(arr) + 8) : 0;
    using GetTeamByIdxFn = void* (__thiscall*)(void*, int32_t);
    auto get_tm = reinterpret_cast<GetTeamByIdxFn>(0x009E8CF0u);

    for (int idx = 0; idx < total_teams && nc < 1024; ++idx) {
        void* tm = get_tm(reinterpret_cast<void*>(0x014EAA20u), idx);
        if (!is_plausible_ptr(tm)) continue;
        const uint8_t* tb = reinterpret_cast<const uint8_t*>(tm);
        if (tb[0x40] != 0u || *reinterpret_cast<const int32_t*>(tb + 0x3C) != 0) continue;
        void* cur_c = *reinterpret_cast<void* const*>(tb + 0xAC);
        void* nxt_c = *reinterpret_cast<void* const*>(tb + 0xB4);
        if ((is_plausible_ptr(cur_c) && cur_c != comp) || (is_plausible_ptr(nxt_c) && nxt_c != comp)) continue;
        UefaTeamEligibility elig{};
        if (!uefa_extract_live_eligibility(tm, elig)) continue;
        if (!uefa_is_valid_euro_team_pure(elig, 2, false, sus_rus)) continue;
        float sc = uefa36_get_club_coeff(tm) + static_cast<float>(elig.team_rep) * 0.004f;
        int lp = uefa_read_d1_last_pos_live(tb);
        if (lp >= 1 && lp <= 10) sc += static_cast<float>(12 - lp) * 2.5f;
        s_c32[nc++] = { tm, elig.nat_uid, sc, (cur_c == comp) };
    }
    if (nc < 96) return false;

    // Sort descending by score & enforce <= 3 clubs per association for broad European spread!
    for (int a = 0; a < nc - 1; ++a) {
        for (int b = a + 1; b < nc; ++b) {
            if (s_c32[b].score > s_c32[a].score) { Cand32 t = s_c32[a]; s_c32[a] = s_c32[b]; s_c32[b] = t; }
        }
    }

    void* picked[96] = {};
    int n_pick = 0;
    int32_t nat_ids[64] = {};
    int nat_cnt[64] = {};
    int n_nats = 0;
    auto count_for_nat = [&](int32_t nu) -> int& {
        for (int i = 0; i < n_nats; ++i) if (nat_ids[i] == nu) return nat_cnt[i];
        if (n_nats < 64) { nat_ids[n_nats] = nu; nat_cnt[n_nats] = 0; return nat_cnt[n_nats++]; }
        return nat_cnt[0];
    };
    // Pass 0: prioritize clubs explicitly tagged for UECL (1301398), incl. emerging nations (MNE/GIB/KOS)!
    for (int i = 0; i < nc && n_pick < 96; ++i) {
        if (!s_c32[i].tm || !s_c32[i].tagged_uecl) continue;
        int& c = count_for_nat(s_c32[i].nat_uid);
        if (c >= 2) continue;
        ++c;
        picked[n_pick++] = s_c32[i].tm;
        s_c32[i].tm = nullptr;
    }
    for (int pass = 0; pass < 2 && n_pick < 96; ++pass) {
        int cap = (pass == 0) ? 2 : 4;
        for (int i = 0; i < nc && n_pick < 96; ++i) {
            if (!s_c32[i].tm) continue;
            int& c = count_for_nat(s_c32[i].nat_uid);
            if (c >= cap) continue;
            ++c;
            picked[n_pick++] = s_c32[i].tm;
            s_c32[i].tm = nullptr;
        }
    }
    if (n_pick < 96) return false;

    // Slot layout for 2-round CUP_STAGE: [0..63] = Q3 (ranks 32..95), [64..95] = PO seeded byes (ranks 0..31)!
    FmTeamVec q_teams;
    fm_team_vec_init(&q_teams);
    using SetContFn = void (__thiscall*)(void*, void*);
    using SetRndFn  = void (__thiscall*)(void*, uint8_t);
    auto set_cont = reinterpret_cast<SetContFn>(VA_TEAM_SET_CONT_COMP);
    auto set_rnd  = reinterpret_cast<SetRndFn>(VA_TEAM_SET_CONT_ROUND);
    for (int i = 32; i < 96; ++i) { fm_team_vec_push(&q_teams, picked[i]); set_cont(picked[i], comp); set_rnd(picked[i], 1u); }
    for (int i = 0;  i < 32; ++i) { fm_team_vec_push(&q_teams, picked[i]); set_cont(picked[i], comp); set_rnd(picked[i], 0u); }

    using GameNewFn = void*   (__cdecl*)(uint32_t);
    using CupCtorFn = void*   (__thiscall*)(void*, uint8_t, void*, void*, uint8_t);
    using AttachFn  = uint8_t (__thiscall*)(void*, void*, uint8_t);
    void* cs_mem = reinterpret_cast<GameNewFn>(VA_GAME_NEW)(0x30u);
    void* cs = cs_mem ? reinterpret_cast<CupCtorFn>(VA_CUP_STAGE_CTOR)(cs_mem, 0u, &q_teams, nullptr, 0u) : nullptr;
    bool ok = false;
    if (cs) {
        reinterpret_cast<AttachFn>(VA_COMP_ATTACH_STAGE)(comp, cs, 1u);
        ok = true;
        if (g_mf_cfg.log_events) {
            log_newgame_diag("UECL32_PRESWISS_SETUP: yr=%u -> 96-club 2-round Qual -> 32-team 8x4 Groups -> 16-team KO (sus_rus=%d)",
                             static_cast<unsigned>(yr), sus_rus ? 1 : 0);
        }
    }
    fm_team_vec_destroy(&q_teams);
    return ok;
}

static inline bool uecl32_launch_stage1_groups_from_st0(void* comp, void* st0) {
    if (!is_plausible_ptr(comp) || !is_plausible_ptr(st0)) return false;
    if (is_plausible_ptr(mf_comp_get_stage_safe(comp, 1u))) return true;
    FmTeamVec tvec;
    fm_team_vec_init(&tvec);
    void** svt = *reinterpret_cast<void***>(st0);
    using CntFn = int16_t (__thiscall*)(void*);
    using RowFn = void*   (__thiscall*)(void*, int32_t);
    int16_t n = reinterpret_cast<CntFn>(svt[0xA0 / 4])(st0);
    for (int16_t i = 0; i < n && tvec.count < 32u; ++i) {
        uint8_t* rec = reinterpret_cast<uint8_t*>(reinterpret_cast<RowFn>(svt[0xA4 / 4])(st0, i));
        if (is_plausible_ptr(rec) && rec[0x06] == 0u) {
            void* tm = *reinterpret_cast<void* const*>(rec);
            if (is_plausible_ptr(tm)) fm_team_vec_push(&tvec, tm);
        }
    }
    if (tvec.count < 32u) {
        using FillTeamsFn = void (__thiscall*)(void*, void*, int16_t, int32_t);
        reinterpret_cast<FillTeamsFn>(0x00ACDEF0u)(comp, &tvec, 32, 0);
    }
    bool ok = false;
    if (tvec.count == 32u) {
        uint8_t pots[32] = {};
        for (int i = 0; i < 32; ++i) pots[i] = static_cast<uint8_t>(i / 8);
        using GameNewFn = void*   (__cdecl*)(uint32_t);
        using GsCtorFn  = void*   (__thiscall*)(void*, uint8_t, void*, const uint8_t*);
        using AttachFn  = uint8_t (__thiscall*)(void*, void*, uint8_t);
        void* gs_mem = reinterpret_cast<GameNewFn>(VA_GAME_NEW)(0x34u);
        void* gs = gs_mem ? reinterpret_cast<GsCtorFn>(VA_MF_GS_CTOR)(gs_mem, 1u, &tvec, pots) : nullptr;
        if (gs) {
            reinterpret_cast<AttachFn>(VA_COMP_ATTACH_STAGE)(comp, gs, 1u);
            ok = true;
            if (g_mf_cfg.log_events) {
                log_newgame_diag("UECL32_PRESWISS_STAGE1: yr=%u -> 32-team 8x4 GROUP_STAGE attached!",
                                 static_cast<unsigned>(mf_comp_year(comp)));
            }
        }
    }
    fm_team_vec_destroy(&tvec);
    return ok;
}

static inline bool uecl32_launch_stage2_ko16_from_st1(void* comp, void* st1) {
    if (!is_plausible_ptr(comp) || !is_plausible_ptr(st1)) return false;
    if (is_plausible_ptr(mf_comp_get_stage_safe(comp, 2u))) return true;
    uint8_t ng = reinterpret_cast<const uint8_t*>(st1)[0x30];
    if (ng != 8u) return false;
    RankedGroupTeam winners[8]{}, runners[8]{};
    for (int g = 0; g < 8; ++g) {
        if (!mf_read_group_row(st1, g, 0, &winners[g])) return false;
        if (!mf_read_group_row(st1, g, 1, &runners[g])) return false;
    }
    FmTeamVec ko;
    fm_team_vec_init(&ko);
    for (int g = 0; g < 8; ++g) {
        fm_team_vec_push(&ko, winners[g].team);
        fm_team_vec_push(&ko, runners[(g + 1) % 8].team);
    }
    using GameNewFn = void*   (__cdecl*)(uint32_t);
    using CupCtorFn = void*   (__thiscall*)(void*, uint8_t, void*, void*, uint8_t);
    using AttachFn  = uint8_t (__thiscall*)(void*, void*, uint8_t);
    void* cs_mem = reinterpret_cast<GameNewFn>(VA_GAME_NEW)(0x30u);
    void* cs = cs_mem ? reinterpret_cast<CupCtorFn>(VA_CUP_STAGE_CTOR)(cs_mem, 2u, &ko, nullptr, 0u) : nullptr;
    bool ok = false;
    if (cs) {
        reinterpret_cast<AttachFn>(VA_COMP_ATTACH_STAGE)(comp, cs, 1u);
        ok = true;
        if (g_mf_cfg.log_events) {
            log_newgame_diag("UECL32_PRESWISS_STAGE2: yr=%u -> 16-team R16..Final CUP_STAGE attached!",
                             static_cast<unsigned>(mf_comp_year(comp)));
        }
    }
    fm_team_vec_destroy(&ko);
    return ok;
}

// =============================================================================
// 3. Live Phase 4 Hook Handlers
// =============================================================================
using UeSetupStagesFn = void  (__thiscall*)(void* comp, uint32_t arg);
using UeStageDoneFn   = void  (__thiscall*)(void* comp, void* stage);
using UeSlot115Fn     = void  (__thiscall*)(void* comp, void* stage, void* rnd);
using EurSetSlotsFn   = void  (__thiscall*)(void* es, uint8_t flag);
using EurAllocItcFn    = void    (__thiscall*)(void* es);
using EurMatchPtsFn    = void    (__thiscall*)(void* es, void* match, void* arg2);
using EurSeedingLoadFn = uint8_t (__thiscall*)(void* es, void* stream);

static UeSetupStagesFn  g_orig_uecl_setup       = nullptr;
static UefaSlot71Fn     g_orig_uecl_slot71      = nullptr;
static UeStageDoneFn    g_orig_uecl_slot72      = nullptr;
static UefaSlot85Fn     g_orig_uecl_slot85      = nullptr;
static UeSlot115Fn      g_orig_uecl_slot115     = nullptr;
static EurSetSlotsFn    g_orig_eur_set_slots    = nullptr;
static EurAllocItcFn    g_orig_eur_alloc_itc    = nullptr;
static EurMatchPtsFn    g_orig_eur_match_pts    = nullptr;
static EurSeedingLoadFn g_orig_eur_seeding_load = nullptr;

// --- A. INTERTOTO::setup_stages (0x00B66260): reserve 3 stages (Qual + League + KO) ---
struct UeclSetupCtx { void* comp; bool handled; };
static void __cdecl uecl36_setup_inner(void* raw) {
    auto* c = reinterpret_cast<UeclSetupCtx*>(raw);
    c->handled = false;
    if (!is_plausible_ptr(c->comp) || safe_get_uid(c->comp) != MF_UID_UECL) return;
    // Reserve 3 stages (Stage 0 Qual, Stage 1 Swiss League Phase, Stage 2 24-team KO)!
    reinterpret_cast<void (__thiscall*)(void*, uint8_t)>(VA_COMP_RESERVE_STAGES)(c->comp, 3u);
    if (!uecl36_launch_stage0_qual(c->comp)) {
        reinterpret_cast<void (__thiscall*)(void*)>(VA_UECL_STAGE0_ORIG)(c->comp);
    }
    void** vt = *reinterpret_cast<void***>(c->comp);
    reinterpret_cast<void (__thiscall*)(void*, int32_t)>(vt[0x220 / 4])(c->comp, -2);
    c->handled = true;
    if (g_mf_cfg.log_events) {
        log_newgame_diag("UECL36_SETUP: yr=%u reserved 3 stages (150-club 4-round Qual + 36-team Swiss + 24-team KO)",
                         static_cast<unsigned>(mf_comp_year(c->comp)));
    }
}

static void __cdecl uecl32_setup_inner(void* raw) {
    auto* c = reinterpret_cast<UeclSetupCtx*>(raw);
    c->handled = false;
    if (!is_plausible_ptr(c->comp) || safe_get_uid(c->comp) != MF_UID_UECL) return;
    reinterpret_cast<void (__thiscall*)(void*, uint8_t)>(VA_COMP_RESERVE_STAGES)(c->comp, 3u);
    if (!uecl32_launch_stage0_qual(c->comp)) return;
    void** vt = *reinterpret_cast<void***>(c->comp);
    reinterpret_cast<void (__thiscall*)(void*, int32_t)>(vt[0x220 / 4])(c->comp, -2);
    c->handled = true;
}

static void __fastcall hook_uecl36_setup_stages(void* comp, void* /*edx*/, uint32_t arg) {
    if (is_plausible_ptr(comp)) {
        uint16_t cy = mf_comp_year(comp);
        if (mf_uecl_swiss36_active_for_season(cy)) {
            UeclSetupCtx ctx{ comp, false };
            if (run_guarded_call(&uecl36_setup_inner, &ctx) && ctx.handled) return;
        } else if (mf_uecl_pre_swiss32_active_for_season(cy)) {
            UeclSetupCtx ctx{ comp, false };
            if (run_guarded_call(&uecl32_setup_inner, &ctx) && ctx.handled) return;
        } else if (era_start_year() < 2024u && cy > 2008u) {
            // Timeline retirement rule: Intertoto dormant 2009..2020 (or 2021+ if evolution kill-switch ON)
            return;
        }
    }
    if (g_orig_uecl_setup) g_orig_uecl_setup(comp, arg);
}

// --- B. INTERTOTO::get_stage_settings (0x00B67560) ---
static void __cdecl uecl32_slot71_inner(void* raw) {
    auto* c = reinterpret_cast<UefaSlot71Ctx*>(raw);
    c->out = nullptr;
    if (!is_plausible_ptr(c->comp)) return;
    if (c->stg == 0u) {
        c->out = uecl32_build_stage0_qual_settings(c->comp);
    } else if (c->stg == 1u) {
        c->out = uecl32_build_stage1_groups_settings(c->comp);
    } else if (c->stg == 2u) {
        if (c->p_cnt && *c->p_cnt == 0xFFFFu) *c->p_cnt = 16u;
        c->out = uecl32_build_stage2_ko16_settings(c->comp);
    }
}

static void __cdecl uecl36_slot71_inner(void* raw) {
    auto* c = reinterpret_cast<UefaSlot71Ctx*>(raw);
    c->out = nullptr;
    if (!is_plausible_ptr(c->comp)) return;
    if (c->stg == 0u) {
        c->out = uecl36_build_stage0_qual_settings(c->comp);
    } else if (c->stg == 1u) {
        c->out = uefa36_build_league_stage_settings(c->comp, 2, 6u); // 36 teams, 6 MDs!
    } else if (c->stg == 2u) {
        if (c->p_cnt && *c->p_cnt == 0xFFFFu) *c->p_cnt = 24u;
        c->out = uefa36_build_ko24_settings(c->comp, 2);             // 24-team 5-round KO!
    }
}

static void* __fastcall hook_uecl36_slot71(void* comp, void* /*edx*/, uint8_t stg, uint16_t* p_cnt) {
    if (is_plausible_ptr(comp)) {
        uint16_t cy = mf_comp_year(comp);
        if (mf_uecl_swiss36_active_for_season(cy)) {
            UefaSlot71Ctx ctx{ comp, stg, p_cnt, 2, nullptr };
            if (run_guarded_call(&uecl36_slot71_inner, &ctx) && ctx.out) return ctx.out;
        } else if (mf_uecl_pre_swiss32_active_for_season(cy)) {
            UefaSlot71Ctx ctx{ comp, stg, p_cnt, 2, nullptr };
            if (run_guarded_call(&uecl32_slot71_inner, &ctx) && ctx.out) return ctx.out;
        }
    }
    return g_orig_uecl_slot71 ? g_orig_uecl_slot71(comp, stg, p_cnt) : nullptr;
}

// Pure UECL Stage 1 deferral decision: when UECL Stage 0 PO finishes on the SAME Thursday night as UEL PO
// BEFORE UEL Stage 0 processes its final 2nd-leg results, defer UECL Stage 1 launch until UEL Stage 0 finishes.
// CRITICAL (v0.7.5 Leap-Year Fix): Thu Aug 31, 2028 is doy0 = 243! Old cutoff (< 243) failed to defer on
// Thu Aug 31, 2028, launching UECL Stage 1 prematurely and dropping late UEL PO losers. Cutoff raised to 252 (Sep 8/9).
static inline bool uecl36_should_defer_stage1_pure(int n_uel_po_losers, uint16_t cur_doy) {
    return (n_uel_po_losers < 12 && cur_doy < 252u);
}

// Pure stateless live-rescue predicate (survives Save/Reload even when volatile pending globals are wiped!):
static inline bool uecl36_can_live_rescue_stage1_pure(bool st0_exists, bool st0_finished, bool st1_exists,
                                                      int n_uel_po_losers, bool uel_st0_finished, uint16_t cur_doy) {
    if (!st0_exists || !st0_finished || st1_exists) return false;
    return (n_uel_po_losers >= 12 || uel_st0_finished || cur_doy >= 252u);
}

static uint16_t g_uecl_stage1_pending_uel_yr = 0u;
static void*    g_uecl_stage1_pending_comp   = nullptr;
static void*    g_uecl_stage1_pending_st0    = nullptr;
static uint8_t  g_uecl_s115_postpone_cnt[4]  = {};
static uint16_t g_uecl_s115_postpone_yr      = 0u;

static inline bool uecl36_is_stage_finished_live(void* stage) {
    if (!is_plausible_ptr(stage)) return false;
    void** svt = *reinterpret_cast<void***>(stage);
    if (!is_plausible_ptr(svt)) return false;
    uintptr_t f_fin = reinterpret_cast<uintptr_t>(svt[0x08 / 4]);
    if (f_fin < 0x00401000u || f_fin > 0x01000000u) return false;
    using IsFinFn = uint8_t (__thiscall*)(void*, uint8_t);
    return (reinterpret_cast<IsFinFn>(f_fin)(stage, 0u) != 0u);
}

static inline bool uecl36_launch_stage1_now_from_st0(void* uecl_comp, void* uecl_st0) {
    if (!is_plausible_ptr(uecl_comp) || !is_plausible_ptr(uecl_st0)) return false;
    if (is_plausible_ptr(mf_comp_get_stage_safe(uecl_comp, 1u))) return true; // already launched!
    FmTeamVec teams;
    fm_team_vec_init(&teams);
    void** svt = *reinterpret_cast<void***>(uecl_st0);
    using CntFn = int16_t (__thiscall*)(void*);
    using RowFn = void*   (__thiscall*)(void*, int32_t);
    int16_t n = reinterpret_cast<CntFn>(svt[0xA0 / 4])(uecl_st0);
    for (int16_t i = 0; i < n; ++i) {
        uint8_t* rec = reinterpret_cast<uint8_t*>(reinterpret_cast<RowFn>(svt[0xA4 / 4])(uecl_st0, i));
        if (is_plausible_ptr(rec) && rec[0x06] == 0u) { // undefeated winner of UECL Stage 0!
            void* tm = *reinterpret_cast<void* const*>(rec);
            if (is_plausible_ptr(tm)) fm_team_vec_push(&teams, tm);
        }
    }
    uecl36_collect_uel_qual_drop_downs(uecl_comp, &teams, 12);
    uefa36_fill_to_36(uecl_comp, 2, &teams);
    bool ok = false;
    if (teams.count == 36) {
        ok = uefa36_launch_stage1_league(uecl_comp, 2, &teams);
    }
    fm_team_vec_destroy(&teams);
    return ok;
}

static void uecl36_flush_deferred_stage1_from_uel_done(void* uel_comp_opt) {
    void* uecl_c = (g_uecl_stage1_pending_uel_yr != 0u && is_plausible_ptr(g_uecl_stage1_pending_comp))
        ? g_uecl_stage1_pending_comp : nullptr;
    void* uecl_s = uecl_c ? g_uecl_stage1_pending_st0 : nullptr;
    uint16_t pyr = g_uecl_stage1_pending_uel_yr;
    bool from_live_probe = false;

    // Save/Load-Invariant stateless rescue: if volatile pending state was cleared by save/reload,
    // probe live COMP(MF_UID_UECL) directly from COMP_MANAGER!
    if (!is_plausible_ptr(uecl_c) && g_in_fm2006_host &&
        mf_uecl_swiss36_active_for_season(mf_live_euro_season_year())) {
        void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
        if (is_plausible_ptr(comp_mgr)) {
            void* lc = reinterpret_cast<void* (__thiscall*)(void*, int32_t)>(0x00582440u)(comp_mgr, MF_UID_UECL);
            if (is_plausible_ptr(lc) && !is_plausible_ptr(mf_comp_get_stage_safe(lc, 1u))) {
                void* ls0 = mf_comp_get_stage_safe(lc, 0u);
                if (is_plausible_ptr(ls0) && uecl36_is_stage_finished_live(ls0)) {
                    uecl_c = lc;
                    uecl_s = ls0;
                    pyr = mf_comp_year(lc);
                    from_live_probe = true;
                }
            }
        }
    }
    (void)uel_comp_opt;
    if (!is_plausible_ptr(uecl_c) || !is_plausible_ptr(uecl_s)) return;
    g_uecl_stage1_pending_uel_yr = 0u;
    g_uecl_stage1_pending_comp   = nullptr;
    g_uecl_stage1_pending_st0    = nullptr;
    bool ok = uecl36_launch_stage1_now_from_st0(uecl_c, uecl_s);
    if (g_mf_cfg.log_events) {
        log_newgame_diag("UECL36_DEFERRED_STAGE1_FLUSH: yr=%u launched=%d live_probe=%d (triggered by UEL Stage 0 completion!)",
                         static_cast<unsigned>(pyr), ok ? 1 : 0, from_live_probe ? 1 : 0);
    }
}

static void __cdecl uecl36_day_tick_rescue_inner(void* /*unused*/) {
    if (!mf_uecl_swiss36_active_for_season(mf_live_euro_season_year())) return;
    uint16_t cur_doy = *reinterpret_cast<const volatile uint16_t*>(0x014EAB38u);
    // Active window: late Aug -> mid Sep (covers both normal deferred flush and post-save/reload rescue!)
    if (g_uecl_stage1_pending_uel_yr == 0u && (cur_doy < 234u || cur_doy > 265u)) return;
    void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
    if (!is_plausible_ptr(comp_mgr)) return;
    using FindCompFn = void* (__thiscall*)(void*, int32_t);
    void* uecl_c = reinterpret_cast<FindCompFn>(0x00582440u)(comp_mgr, MF_UID_UECL);
    if (!is_plausible_ptr(uecl_c)) return;
    void* st0 = mf_comp_get_stage_safe(uecl_c, 0u);
    void* st1 = mf_comp_get_stage_safe(uecl_c, 1u);
    if (!is_plausible_ptr(st0) || is_plausible_ptr(st1)) {
        g_uecl_stage1_pending_uel_yr = 0u;
        g_uecl_stage1_pending_comp   = nullptr;
        g_uecl_stage1_pending_st0    = nullptr;
        return;
    }
    bool st0_fin = uecl36_is_stage_finished_live(st0);
    if (!st0_fin) return;

    void* uel_c = reinterpret_cast<FindCompFn>(0x00582440u)(comp_mgr, MF_UID_UEL);
    int n_po_l = 0;
    bool uel_st0_fin = false;
    if (is_plausible_ptr(uel_c)) {
        void* tmp_l[16] = {};
        n_po_l = uefa36_extract_round_losers(uel_c, 3 /*UEL PO*/, 0, tmp_l, 12);
        void* uel_s0 = mf_comp_get_stage_safe(uel_c, 0u);
        uel_st0_fin = is_plausible_ptr(mf_comp_get_stage_safe(uel_c, 1u)) ||
                      (is_plausible_ptr(uel_s0) && uecl36_is_stage_finished_live(uel_s0));
    }
    if (!uecl36_can_live_rescue_stage1_pure(true, st0_fin, false, n_po_l, uel_st0_fin, cur_doy)) return;

    g_uecl_stage1_pending_uel_yr = 0u;
    g_uecl_stage1_pending_comp   = nullptr;
    g_uecl_stage1_pending_st0    = nullptr;
    bool ok = uecl36_launch_stage1_now_from_st0(uecl_c, st0);
    if (g_mf_cfg.log_events) {
        log_newgame_diag("UECL36_DAY_TICK_RESCUE: yr=%u doy=%u uel_po_l=%d/12 uel_st0_fin=%d -> launched=%d",
                         static_cast<unsigned>(mf_comp_year(uecl_c)), static_cast<unsigned>(cur_doy),
                         n_po_l, uel_st0_fin ? 1 : 0, ok ? 1 : 0);
    }
}

static void uecl36_on_day_tick_fallback_live() {
    if (!g_in_fm2006_host) return;
    run_guarded_call(&uecl36_day_tick_rescue_inner, nullptr);
}

// --- C. INTERTOTO::slot[72] on_stage_done (patched vtable 0x01122E6C!) ---
struct UeclDoneCtx { void* comp; void* stage; bool handled; };
static void __cdecl uecl36_stage_done_inner(void* raw) {
    auto* c = reinterpret_cast<UeclDoneCtx*>(raw);
    c->handled = false;
    if (!is_plausible_ptr(c->comp) || !is_plausible_ptr(c->stage)) return;
    if (safe_get_uid(c->comp) != MF_UID_UECL) return;

    uint8_t sidx = reinterpret_cast<const uint8_t*>(c->stage)[0x08];
    if (sidx == 0u) {
        // Check if UEL Play-Offs (r == 3) have already produced all 12 losers; if not and before Sep 1,
        // defer Stage 1 launch until UEL Stage 0 finishes (eliminates Thursday-night race condition!).
        uint16_t yr      = mf_comp_year(c->comp);
        uint16_t cur_doy = *reinterpret_cast<const uint16_t*>(0x014EAB38u);
        void* comp_mgr   = *reinterpret_cast<void* const*>(0x014EAA34u);
        void* uel_comp   = is_plausible_ptr(comp_mgr)
            ? reinterpret_cast<void* (__thiscall*)(void*, int32_t)>(0x00582440u)(comp_mgr, MF_UID_UEL)
            : nullptr;
        int n_po_l = 0;
        if (is_plausible_ptr(uel_comp)) {
            void* tmp_l[16] = {};
            n_po_l = uefa36_extract_round_losers(uel_comp, 3 /*UEL PO*/, 0, tmp_l, 12);
        }
        if (is_plausible_ptr(uel_comp) && uecl36_should_defer_stage1_pure(n_po_l, cur_doy)) {
            g_uecl_stage1_pending_uel_yr = yr;
            g_uecl_stage1_pending_comp   = c->comp;
            g_uecl_stage1_pending_st0    = c->stage;
            if (g_mf_cfg.log_events) {
                log_newgame_diag("UECL36_STAGE1_DEFERRED: yr=%u doy=%u uel_po_l=%d/12 -> waiting for UEL Stage 0 done",
                                 static_cast<unsigned>(yr), static_cast<unsigned>(cur_doy), n_po_l);
            }
            c->handled = true;
            return;
        }
        g_uecl_stage1_pending_uel_yr = 0u;
        g_uecl_stage1_pending_comp   = nullptr;
        g_uecl_stage1_pending_st0    = nullptr;
        c->handled = uecl36_launch_stage1_now_from_st0(c->comp, c->stage);
        return;
    }
    if (sidx == 1u) {
        // Stage 1 League Phase done -> Top 24 into Stage 2 Paired Knockout!
        c->handled = uefa36_launch_stage2_ko24(c->comp, 2);
        return;
    }
    if (sidx == 2u) {
        // Stage 2 Final done -> record UECL Champion & Runner-Up into COMP_HISTORY, pay UECL TV pool,
        // and tag UECL Champion for next season's UEL!
        mf_record_cup_stage_winner_once(c->comp, c->stage);
        uefa36_pay_tv_pool(c->comp, 2);

        void** svt = *reinterpret_cast<void***>(c->stage);
        using CntFn = int16_t (__thiscall*)(void*);
        using RowFn = void*   (__thiscall*)(void*, int32_t);
        int16_t n = reinterpret_cast<CntFn>(svt[0xA0 / 4])(c->stage);
        void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
        void* uel_comp = is_plausible_ptr(comp_mgr)
            ? reinterpret_cast<void* (__thiscall*)(void*, int32_t)>(0x00582440u)(comp_mgr, MF_UID_UEL)
            : nullptr;
        for (int16_t i = 0; i < n; ++i) {
            uint8_t* rec = reinterpret_cast<uint8_t*>(reinterpret_cast<RowFn>(svt[0xA4 / 4])(c->stage, i));
            if (is_plausible_ptr(rec) && rec[0x06] == 0u) {
                void* champ = *reinterpret_cast<void* const*>(rec);
                if (is_plausible_ptr(champ) && is_plausible_ptr(uel_comp)) {
                    // Tag UECL winner for next season's UEL if not already qualified for UCL!
                    void* cur_q = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(champ) + 0xB4);
                    if (!is_plausible_ptr(cur_q) || safe_get_uid(cur_q) != MF_UID_UCL) {
                        reinterpret_cast<void (__thiscall*)(void*, void*, int32_t)>(VA_TEAM_SET_QUAL_WINNER)(champ, uel_comp, -1);
                    }
                    if (g_mf_cfg.log_events) {
                        log_newgame_diag("UECL36_CHAMPION: yr=%u team_uid=%d -> qualified for next season UEL!",
                                         static_cast<unsigned>(mf_comp_year(c->comp)), safe_get_uid(champ));
                    }
                }
                break;
            }
        }
        c->handled = true;
    }
}

static void __cdecl uecl32_stage_done_inner(void* raw) {
    auto* c = reinterpret_cast<UeclDoneCtx*>(raw);
    c->handled = false;
    if (!is_plausible_ptr(c->comp) || !is_plausible_ptr(c->stage)) return;
    if (safe_get_uid(c->comp) != MF_UID_UECL) return;
    uint8_t sidx = reinterpret_cast<const uint8_t*>(c->stage)[0x08];
    if (sidx == 0u) {
        c->handled = uecl32_launch_stage1_groups_from_st0(c->comp, c->stage);
        return;
    }
    if (sidx == 1u) {
        c->handled = uecl32_launch_stage2_ko16_from_st1(c->comp, c->stage);
        return;
    }
    if (sidx == 2u) {
        mf_record_cup_stage_winner_once(c->comp, c->stage);
        void** svt = *reinterpret_cast<void***>(c->stage);
        using CntFn = int16_t (__thiscall*)(void*);
        using RowFn = void*   (__thiscall*)(void*, int32_t);
        int16_t n = reinterpret_cast<CntFn>(svt[0xA0 / 4])(c->stage);
        void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
        void* uel_comp = is_plausible_ptr(comp_mgr)
            ? reinterpret_cast<void* (__thiscall*)(void*, int32_t)>(0x00582440u)(comp_mgr, MF_UID_UEL)
            : nullptr;
        for (int16_t i = 0; i < n; ++i) {
            uint8_t* rec = reinterpret_cast<uint8_t*>(reinterpret_cast<RowFn>(svt[0xA4 / 4])(c->stage, i));
            if (is_plausible_ptr(rec) && rec[0x06] == 0u) {
                void* champ = *reinterpret_cast<void* const*>(rec);
                if (is_plausible_ptr(champ) && is_plausible_ptr(uel_comp)) {
                    void* cur_q = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(champ) + 0xB4);
                    if (!is_plausible_ptr(cur_q) || safe_get_uid(cur_q) != MF_UID_UCL) {
                        reinterpret_cast<void (__thiscall*)(void*, void*, int32_t)>(VA_TEAM_SET_QUAL_WINNER)(champ, uel_comp, -1);
                    }
                }
                break;
            }
        }
        c->handled = true;
    }
}

static void __fastcall hook_uecl36_slot72(void* comp, void* /*edx*/, void* stage) {
    if (is_plausible_ptr(comp) && is_plausible_ptr(stage)) {
        uint16_t cy = mf_comp_year(comp);
        if (mf_uecl_swiss36_active_for_season(cy)) {
            UeclDoneCtx ctx{ comp, stage, false };
            if (run_guarded_call(&uecl36_stage_done_inner, &ctx) && ctx.handled) return;
        } else if (mf_uecl_pre_swiss32_active_for_season(cy)) {
            UeclDoneCtx ctx{ comp, stage, false };
            if (run_guarded_call(&uecl32_stage_done_inner, &ctx) && ctx.handled) return;
        }
    }
    if (g_orig_uecl_slot72) g_orig_uecl_slot72(comp, stage);
}

// --- D. INTERTOTO::slot[85] custom Swiss 36x6 (108 matches) fixture injector ---
static void __fastcall hook_uecl36_slot85(void* comp, void* /*edx*/, void* ls, void* fx_list) {
    if (is_plausible_ptr(comp) && is_plausible_ptr(ls) &&
        mf_uecl_swiss36_active_for_season(mf_comp_year(comp))) {
        UefaSlot85Ctx ctx{ comp, ls, fx_list, 2 };
        run_guarded_call(&uefa36_slot85_guarded, &ctx);
        return;
    }
    if (g_orig_uecl_slot85) g_orig_uecl_slot85(comp, ls, fx_list);
}

// --- E. INTERTOTO::slot[115]: inject live UCL/UEL drop-downs into UECL Q2/Q3/PO + run UEFA seeder! ---
struct UeclSlot115Ctx { void* comp; void* stage; void* rnd; };
static void __cdecl uecl36_slot115_seed_inner(void* raw) {
    auto* c = reinterpret_cast<UeclSlot115Ctx*>(raw);
    if (!is_plausible_ptr(c->comp) || !is_plausible_ptr(c->stage) || !is_plausible_ptr(c->rnd)) return;
    uint8_t sidx = reinterpret_cast<const uint8_t*>(c->stage)[0x08];
    int16_t nt   = *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(c->stage) + 0x24);
    if (sidx == 0u) {
        int8_t r_idx = *reinterpret_cast<const int8_t*>(c->rnd);
        void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
        void* ucl_comp = is_plausible_ptr(comp_mgr)
            ? reinterpret_cast<void* (__thiscall*)(void*, int32_t)>(0x00582440u)(comp_mgr, MF_UID_UCL)
            : nullptr;
        void* uel_comp = is_plausible_ptr(comp_mgr)
            ? reinterpret_cast<void* (__thiscall*)(void*, int32_t)>(0x00582440u)(comp_mgr, MF_UID_UEL)
            : nullptr;
        // Dynamic drop-down slot layout: supports exact-capacity Stage 0 (nt==152 exact Wikipedia 2024/25 rus=0,
        // nt==156 rus=1) AND legacy pre-v0.9.9 saves (nt==150 / nt==154) seamlessly!
        int q2_cp_slot = -1, q2_mp_slot = -1, q3_cp_slot = -1, q3_mp_slot = -1, po_cp_slot = -1, po_mp_slot = -1;
        if (nt == 150) {
            q2_cp_slot = 48; q2_mp_slot = 60; q3_cp_slot = 120; q3_mp_slot = 122; po_cp_slot = 137; po_mp_slot = 143;
        } else if (nt == 152) {
            q2_cp_slot = 50; q2_mp_slot = 62; q3_cp_slot = 123; q3_mp_slot = 125; po_cp_slot = 139; po_mp_slot = 145;
        } else if (nt == 154) {
            q2_cp_slot = 54; q2_mp_slot = 66; q3_cp_slot = 125; q3_mp_slot = 127; po_cp_slot = 141; po_mp_slot = 147;
        } else if (nt == 156) {
            q2_cp_slot = 58; q2_mp_slot = 70; q3_cp_slot = 127; q3_mp_slot = 129; po_cp_slot = 143; po_mp_slot = 149;
        }
        if (q2_cp_slot >= 0) {
            uint16_t cyr = mf_comp_year(c->comp);
            if (g_uecl_s115_postpone_yr != cyr) {
                g_uecl_s115_postpone_yr = cyr;
                memset(g_uecl_s115_postpone_cnt, 0, sizeof(g_uecl_s115_postpone_cnt));
            }
            using PostponeFn = void (__thiscall*)(void* rnd, uint32_t days);
            if (r_idx == 1) {
                // Bounded 1-day wait (max 6d) if UEL Q1 losers haven't completed yet
                if (is_plausible_ptr(uel_comp) && g_uecl_s115_postpone_cnt[1] < 6u) {
                    void* chk_l[12] = {};
                    if (uefa36_extract_round_losers(uel_comp, 0 /*UEL Q1*/, 0, chk_l, 6) < 6) {
                        ++g_uecl_s115_postpone_cnt[1];
                        reinterpret_cast<PostponeFn>(VA_CUP_ROUND_POSTPONE)(c->rnd, 1u);
                        return;
                    }
                }
                // Before UECL Q2: 12 lowest-coeff UCL Q1l -> q2_cp_slot..+11 (CP!) + 6 UEL Q1l -> q2_mp_slot..+5 (MP!)
                int inj_ucl = 0, inj_uel = 0;
                if (is_plausible_ptr(ucl_comp)) {
                    void* ucl_q1_l[20] = {};
                    int n1 = uefa36_extract_round_losers(ucl_comp, 0 /*UCL Q1*/, 0, ucl_q1_l, 14);
                    // Sort descending by UEFA coeff: top 2 get bye to UECL Q3 CP; remaining 12 enter UECL Q2 CP!
                    for (int a = 0; a < n1 - 1; ++a)
                        for (int b = a + 1; b < n1; ++b)
                            if (uefa36_get_club_coeff(ucl_q1_l[b]) > uefa36_get_club_coeff(ucl_q1_l[a])) {
                                void* t = ucl_q1_l[a]; ucl_q1_l[a] = ucl_q1_l[b]; ucl_q1_l[b] = t;
                            }
                    int start = (n1 >= 14) ? 2 : 0;
                    int cnt12 = (n1 - start > 12) ? 12 : (n1 - start);
                    if (cnt12 > 0) {
                        inj_ucl = uefa36_inject_live_dropdowns_into_slots(c->comp, c->stage, q2_cp_slot, 12, ucl_q1_l + start, cnt12, true, 2);
                    }
                }
                if (is_plausible_ptr(uel_comp)) {
                    void* uel_q1_l[12] = {};
                    int n2 = uefa36_extract_round_losers(uel_comp, 0 /*UEL Q1*/, 0, uel_q1_l, 6);
                    inj_uel = uefa36_inject_live_dropdowns_into_slots(c->comp, c->stage, q2_mp_slot, 6, uel_q1_l, n2, false, 2);
                }
                if (g_mf_cfg.log_events) {
                    log_newgame_diag("UECL36_DROPDOWN_Q2: yr=%u nt=%d injected ucl_q1_cp=%d/12 uel_q1_mp=%d/6",
                                     static_cast<unsigned>(mf_comp_year(c->comp)), static_cast<int>(nt), inj_ucl, inj_uel);
                }
            } else if (r_idx == 2) {
                if (is_plausible_ptr(uel_comp) && g_uecl_s115_postpone_cnt[2] < 6u) {
                    void* chk_l[12] = {};
                    if (uefa36_extract_round_losers(uel_comp, 1 /*UEL Q2*/, 0, chk_l, 9) < 9) {
                        ++g_uecl_s115_postpone_cnt[2];
                        reinterpret_cast<PostponeFn>(VA_CUP_ROUND_POSTPONE)(c->rnd, 1u);
                        return;
                    }
                }
                // Before UECL Q3: 2 highest-coeff UCL Q1l byes -> q3_cp_slot..+1 (CP!) + 9 UEL Q2l -> q3_mp_slot..+8 (MP!)
                int inj_bye = 0, inj_uel2 = 0;
                if (is_plausible_ptr(ucl_comp)) {
                    void* ucl_q1_l[20] = {};
                    int n1 = uefa36_extract_round_losers(ucl_comp, 0 /*UCL Q1*/, 0, ucl_q1_l, 14);
                    for (int a = 0; a < n1 - 1; ++a)
                        for (int b = a + 1; b < n1; ++b)
                            if (uefa36_get_club_coeff(ucl_q1_l[b]) > uefa36_get_club_coeff(ucl_q1_l[a])) {
                                void* t = ucl_q1_l[a]; ucl_q1_l[a] = ucl_q1_l[b]; ucl_q1_l[b] = t;
                            }
                    int nbye = (n1 >= 2) ? 2 : n1;
                    if (nbye > 0) {
                        inj_bye = uefa36_inject_live_dropdowns_into_slots(c->comp, c->stage, q3_cp_slot, 2, ucl_q1_l, nbye, true, 2);
                    }
                }
                if (is_plausible_ptr(uel_comp)) {
                    void* uel_q2_l[12] = {};
                    int n2 = uefa36_extract_round_losers(uel_comp, 1 /*UEL Q2*/, 0, uel_q2_l, 9);
                    inj_uel2 = uefa36_inject_live_dropdowns_into_slots(c->comp, c->stage, q3_mp_slot, 9, uel_q2_l, n2, false, 2);
                }
                if (g_mf_cfg.log_events) {
                    log_newgame_diag("UECL36_DROPDOWN_Q3: yr=%u nt=%d injected ucl_q1_cp_byes=%d/2 uel_q2_mp=%d/9",
                                     static_cast<unsigned>(mf_comp_year(c->comp)), static_cast<int>(nt), inj_bye, inj_uel2);
                }
            } else if (r_idx == 3) {
                if (is_plausible_ptr(uel_comp) && g_uecl_s115_postpone_cnt[3] < 6u) {
                    void* chk_all[16] = {};
                    if (uefa36_extract_round_losers(uel_comp, 2 /*UEL Q3*/, 0, chk_all, 13) < 13) {
                        ++g_uecl_s115_postpone_cnt[3];
                        reinterpret_cast<PostponeFn>(VA_CUP_ROUND_POSTPONE)(c->rnd, 1u);
                        return;
                    }
                }
                // Before UECL PO: 6 UEL Q3 CP losers -> po_cp_slot..+5 (CP!) + 7 UEL Q3 MP losers -> po_mp_slot..+6 (MP!)
                int inj_cp = 0, inj_mp = 0, inj_sweep = 0;
                if (is_plausible_ptr(uel_comp)) {
                    void* uel_q3_cp[12] = {};
                    int ncp = uefa36_extract_round_losers(uel_comp, 2 /*UEL Q3*/, 1 /*CP*/, uel_q3_cp, 6);
                    inj_cp = uefa36_inject_live_dropdowns_into_slots(c->comp, c->stage, po_cp_slot, 6, uel_q3_cp, ncp, true, 2);
                    void* uel_q3_mp[12] = {};
                    int nmp = uefa36_extract_round_losers(uel_comp, 2 /*UEL Q3*/, 2 /*MP*/, uel_q3_mp, 7);
                    inj_mp = uefa36_inject_live_dropdowns_into_slots(c->comp, c->stage, po_mp_slot, 7, uel_q3_mp, nmp, false, 2);
                    // Un-injected UEL Q3 loser sweep fallback: if any remaining UEL Q3 loser (from path mismatch / legacy save)
                    // was missed by split CP/MP passes, sweep it into remaining PO slots so ZERO clubs are dropped!
                    if (inj_cp + inj_mp < 13) {
                        void* uel_q3_all[16] = {};
                        int nall = uefa36_extract_round_losers(uel_comp, 2 /*UEL Q3*/, 0 /*ALL 13*/, uel_q3_all, 13);
                        if (inj_cp < 6) {
                            inj_sweep += uefa36_inject_live_dropdowns_into_slots(c->comp, c->stage, po_cp_slot + inj_cp, 6 - inj_cp, uel_q3_all, nall, true, 2);
                        }
                        if (inj_mp < 7) {
                            inj_sweep += uefa36_inject_live_dropdowns_into_slots(c->comp, c->stage, po_mp_slot + inj_mp, 7 - inj_mp, uel_q3_all, nall, false, 2);
                        }
                    }
                }
                if (g_mf_cfg.log_events) {
                    log_newgame_diag("UECL36_DROPDOWN_PO: yr=%u nt=%d injected uel_q3_cp=%d/6 uel_q3_mp=%d/7 sweep=%d (0 losers dropped!)",
                                     static_cast<unsigned>(mf_comp_year(c->comp)), static_cast<int>(nt), inj_cp, inj_mp, inj_sweep);
                }
            }
        }
        using SeedRndFn = void (__thiscall*)(void* comp, void* stage, void* rnd);
        reinterpret_cast<SeedRndFn>(VA_UEFA_SEED_CUP_ROUND)(c->comp, c->stage, c->rnd);
    }
}

static void __cdecl uecl32_slot115_seed_inner(void* raw) {
    auto* c = reinterpret_cast<UeclSlot115Ctx*>(raw);
    if (!is_plausible_ptr(c->comp) || !is_plausible_ptr(c->stage) || !is_plausible_ptr(c->rnd)) return;
    using SeedRndFn = void (__thiscall*)(void* comp, void* stage, void* rnd);
    reinterpret_cast<SeedRndFn>(VA_UEFA_SEED_CUP_ROUND)(c->comp, c->stage, c->rnd);
}

static void __fastcall hook_uecl36_slot115(void* comp, void* /*edx*/, void* stage, void* rnd) {
    if (is_plausible_ptr(comp)) {
        uint16_t cy = mf_comp_year(comp);
        if (mf_uecl_swiss36_active_for_season(cy)) {
            if (is_plausible_ptr(stage) && is_plausible_ptr(rnd)) {
                UeclSlot115Ctx ctx{ comp, stage, rnd };
                run_guarded_call(&uecl36_slot115_seed_inner, &ctx);
            }
            return;
        }
        if (mf_uecl_pre_swiss32_active_for_season(cy)) {
            if (is_plausible_ptr(stage) && is_plausible_ptr(rnd)) {
                UeclSlot115Ctx ctx{ comp, stage, rnd };
                run_guarded_call(&uecl32_slot115_seed_inner, &ctx);
            }
            return;
        }
    }
    if (g_orig_uecl_slot115) g_orig_uecl_slot115(comp, stage, rnd);
}

// Pure binary-verified writer into EUR_SEEDING nation record bytes [+0x04..+0x0D]:
//   +0x04..+0x07 = UCL (direct, q3, q2, q1)   [summed by 0x00B5E5D0 for UCL UI & league places]
//   +0x08..+0x0A = UEL (direct, q2, q1)       [summed by 0x00B5E5D0 for UEL UI & league places]
//   +0x0B..+0x0D = UECL (po, q2, q1)          [summed by 0x00B5E5D0 for UECL UI & league places]
static inline void uecl36_write_seeding_rec_pure(uint8_t* rec, const UefaNatAlloc& a) {
    if (!rec) return;
    rec[0x04] = a.ucl_direct;
    rec[0x05] = a.ucl_q3;
    rec[0x06] = a.ucl_q2;
    rec[0x07] = a.ucl_q1;
    rec[0x08] = a.uel_direct;
    rec[0x09] = a.uel_q2;
    rec[0x0A] = a.uel_q1;
    rec[0x0B] = a.uecl_po;
    rec[0x0C] = a.uecl_q2;
    rec[0x0D] = a.uecl_q1;
}

// --- F. EUR_SEEDING::set_nation_slots (0x00B5ED50) post-hook: 55-nation 3-tier Access List + EPS ---
struct EurSlotsCtx { void* es; };
static void __cdecl uecl36_post_set_nation_slots(void* raw) {
    auto* c = reinterpret_cast<EurSlotsCtx*>(raw);
    if (!is_plausible_ptr(c->es)) return;
    uint8_t* es = reinterpret_cast<uint8_t*>(c->es);
    int16_t cnt = *reinterpret_cast<const int16_t*>(es + 0x50);
    if (cnt <= 0 || cnt > 60) return;

    void* vec = es + 0x48;
    void** vt = *reinterpret_cast<void***>(vec);
    using AtFn = void* (__thiscall*)(void*, int32_t);
    auto at = reinterpret_cast<AtFn>(vt[0x28 / 4]);

    int32_t uids[60] = {};
    float   prev_pts[60] = {};
    uint8_t* recs[60] = {};
    for (int i = 0; i < cnt; ++i) {
        uint8_t* rec = reinterpret_cast<uint8_t*>(at(vec, i));
        recs[i] = rec;
        if (!is_plausible_ptr(rec)) continue;
        void* nat = *reinterpret_cast<void* const*>(rec);
        uids[i] = is_plausible_ptr(nat) ? safe_get_uid(nat) : 0;
        // Single-season points for EPS: use current-season half-pts / denom (or 5-yr coeff fallback)
        int16_t cur_h = *reinterpret_cast<const int16_t*>(rec + 0x14);
        uint8_t den   = rec[0x16];
        float   c5    = *reinterpret_cast<const float*>(rec + 0x10);
        prev_pts[i] = (cur_h > 0 && den > 0u) ? (static_cast<float>(cur_h) * 0.5f / static_cast<float>(den)) : c5;
    }

    UefaAccessList55 al = uefa_compute_access_list_55(uids, prev_pts, cnt);
    // v0.6.3 Fix: Write the EXACT 2024/25+ 55-nation 3-tier Access List (UCL | UEL | UECL) into ALL
    // 10 slot bytes [rec+0x04..0x0D] for EVERY nation (1..55 + Liechtenstein + Russia toggle).
    // Fixes legacy vanilla 2005/06 UEL (2-3) & Intertoto cap overflow (ue_q2_rem=11 -> 0 UECL for ranks 16-24)!
    for (int i = 0; i < cnt; ++i) {
        if (!is_plausible_ptr(recs[i])) continue;
        uecl36_write_seeding_rec_pure(recs[i], al.nats[i]);
    }
    if (g_mf_cfg.log_events) {
        log_newgame_diag("UECL36_ACCESS_LIST: n=%d eps={%d,%d} ucl_dir=%d ucl=%d uel=%d uecl=%d (LIE=0/0/1, sus_rus=%d)",
                         al.count, al.eps_nat_uids[0], al.eps_nat_uids[1],
                         al.total_ucl_direct, al.total_ucl_all, al.total_uel_all, al.total_uecl_all,
                         g_mf_cfg.suspend_russian_clubs_uefa ? 1 : 0);
    }
}

static void __fastcall hook_eur_set_nation_slots(void* es, void* /*edx*/, uint8_t flag) {
    if (is_plausible_ptr(es) && g_hook_eur_upd_coeff_pre_cb) {
        g_hook_eur_upd_coeff_pre_cb(es);
    }
    if (g_orig_eur_set_slots) g_orig_eur_set_slots(es, flag);
    if (is_plausible_ptr(es) && mf_uecl_swiss36_active_for_season(mf_live_euro_season_year())) {
        EurSlotsCtx ctx{ es };
        run_guarded_call(&uecl36_post_set_nation_slots, &ctx);
    }
}

// Refresh EUR_SEEDING nation slots on Save Load too so existing .fm saves immediately show
// the exact 2024/25+ UEFA Coefficients & Quotas table (0 .fm binary format changes!).
static uint8_t __fastcall hook_eur_seeding_load(void* es, void* /*edx*/, void* stream) {
    uint8_t ok = g_orig_eur_seeding_load ? g_orig_eur_seeding_load(es, stream) : 0u;
    if (ok && is_plausible_ptr(es) && mf_uecl_swiss36_active_for_season(mf_live_euro_season_year())) {
        EurSlotsCtx ctx{ es };
        run_guarded_call(&uecl36_post_set_nation_slots, &ctx);
    }
    return ok;
}

// --- G. EUR_SEEDING::alloc_itc_59A0 (0x00B659A0) post-hook: clean 3-tier tag sync + non-double-counted UECL denominator ---
static void __cdecl uecl36_post_alloc_itc(void* raw) {
    auto* c = reinterpret_cast<EurSlotsCtx*>(raw);
    if (!is_plausible_ptr(c->es)) return;
    uint8_t* es = reinterpret_cast<uint8_t*>(c->es);
    void* uecl_comp = *reinterpret_cast<void* const*>(es + 0x70);
    if (!is_plausible_ptr(uecl_comp)) return;

    // v0.8.0 Season 2+ Zero-Ghost & Zero-Ordering-Race Sync:
    // Immediately replace vanilla alloc_uel/alloc_itc tags with exact modern 45 real UEL + 112/114 real UECL
    // clubs (0 placeholder tags!) BEFORE any setup_stages fires and BEFORE counting the UECL coeff denominator!
    void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
    void* uel_comp = is_plausible_ptr(comp_mgr)
        ? reinterpret_cast<void* (__thiscall*)(void*, int32_t)>(0x00582440u)(comp_mgr, MF_UID_UEL)
        : nullptr;
    if (is_plausible_ptr(uel_comp)) {
        uefa36_launch_uel_stage0_qual(uel_comp, false /*tags + registry only*/);
    }
    uecl36_launch_stage0_qual(uecl_comp, false /*tags + registry only*/);

    void* team_mgr = *reinterpret_cast<void* const*>(0x014EAA84u);
    void* arr = is_plausible_ptr(team_mgr) ? *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(team_mgr) + 4) : nullptr;
    int total = is_plausible_ptr(arr) ? *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(arr) + 8) : 0;

    using GetTeamByIdxFn = void* (__thiscall*)(void*, int32_t);
    using GetNatFn       = void* (__thiscall*)(void*);
    using FindNatFn      = void* (__thiscall*)(void*, void*);
    auto get_tm   = reinterpret_cast<GetTeamByIdxFn>(0x009E8CF0u);
    auto get_nat  = reinterpret_cast<GetNatFn>(0x00A18CE0u);
    auto find_nat = reinterpret_cast<FindNatFn>(VA_EUR_SEED_FIND_NAT);

    int bumped = 0;
    for (int idx = 0; idx < total; ++idx) {
        void* tm = get_tm(reinterpret_cast<void*>(0x014EAA20u), idx);
        if (!is_plausible_ptr(tm)) continue;
        void* cur_c = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(tm) + 0xAC);
        if (cur_c != uecl_comp) continue;
        void* nat = get_nat(tm);
        void* rec = is_plausible_ptr(nat) ? find_nat(c->es, nat) : nullptr;
        if (is_plausible_ptr(rec)) {
            uint8_t* p_den = reinterpret_cast<uint8_t*>(rec) + 0x16;
            if (*p_den < 12u) { (*p_den)++; ++bumped; }
        }
    }
    if (g_mf_cfg.log_events && bumped > 0) {
        log_newgame_diag("UECL36_COEFF_DENOM: incremented UEFA denominator for %d direct UECL clubs (0 double-counts, 0 ghost tags)", bumped);
    }
}

// Pre-Swiss UECL-32 (2021..2023) UEFA coefficient denominator sync: vanilla alloc_itc did NOT
// increment rec[+0x16] for Intertoto clubs, yet hook_eur_match_pts awards UECL match points!
static void __cdecl uecl32_post_alloc_itc_denom_inner(void* raw) {
    auto* c = reinterpret_cast<EurSlotsCtx*>(raw);
    if (!is_plausible_ptr(c->es)) return;
    uint8_t* es = reinterpret_cast<uint8_t*>(c->es);
    void* uecl_comp = *reinterpret_cast<void* const*>(es + 0x70);
    if (!is_plausible_ptr(uecl_comp)) return;

    void* team_mgr = *reinterpret_cast<void* const*>(0x014EAA84u);
    void* arr = is_plausible_ptr(team_mgr) ? *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(team_mgr) + 4) : nullptr;
    int total = is_plausible_ptr(arr) ? *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(arr) + 8) : 0;

    using GetTeamByIdxFn = void* (__thiscall*)(void*, int32_t);
    using GetNatFn       = void* (__thiscall*)(void*);
    using FindNatFn      = void* (__thiscall*)(void*, void*);
    auto get_tm   = reinterpret_cast<GetTeamByIdxFn>(0x009E8CF0u);
    auto get_nat  = reinterpret_cast<GetNatFn>(0x00A18CE0u);
    auto find_nat = reinterpret_cast<FindNatFn>(VA_EUR_SEED_FIND_NAT);

    int bumped = 0;
    for (int idx = 0; idx < total; ++idx) {
        void* tm = get_tm(reinterpret_cast<void*>(0x014EAA20u), idx);
        if (!is_plausible_ptr(tm)) continue;
        void* cur_c = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(tm) + 0xAC);
        if (cur_c != uecl_comp) continue;
        void* nat = get_nat(tm);
        void* rec = is_plausible_ptr(nat) ? find_nat(c->es, nat) : nullptr;
        if (is_plausible_ptr(rec)) {
            uint8_t* p_den = reinterpret_cast<uint8_t*>(rec) + 0x16;
            if (*p_den < 12u) { (*p_den)++; ++bumped; }
        }
    }
    if (g_mf_cfg.log_events && bumped > 0) {
        log_newgame_diag("UECL32_COEFF_DENOM: incremented UEFA denominator for %d UECL-32 clubs", bumped);
    }
}

static void __fastcall hook_eur_alloc_itc(void* es, void* /*edx*/) {
    if (g_orig_eur_alloc_itc) g_orig_eur_alloc_itc(es);
    if (!is_plausible_ptr(es)) return;
    const uint16_t syr = mf_live_euro_season_year();
    if (mf_uecl_swiss36_active_for_season(syr)) {
        EurSlotsCtx ctx{ es };
        // v0.6.3 Fix: Vanilla alloc_ucl/alloc_uel/alloc_itc decrement rec[+0x04..+0x0D] in-place when
        // modern 3-tier sums exceed 2005/06 caps (e.g. Intertoto 8/11/42); immediately restore exact
        // 2024/25+ UEFA Access List slots so UI table & league places stay 100% accurate after rollover!
        run_guarded_call(&uecl36_post_set_nation_slots, &ctx);
        run_guarded_call(&uecl36_post_alloc_itc, &ctx);
    } else if (mf_uecl_pre_swiss32_active_for_season(syr)) {
        EurSlotsCtx ctx{ es };
        run_guarded_call(&uecl32_post_alloc_itc_denom_inner, &ctx);
    }
}

// --- H. EUR_SEEDING::slot4_match_pts (0x00B62270): award full UEFA coeff points for UECL matches! ---
struct EurMatchPtsCtx { void* es; void* fx; void* arg2; bool handled; };
static void __cdecl uecl36_match_pts_inner(void* raw) {
    auto* c = reinterpret_cast<EurMatchPtsCtx*>(raw);
    c->handled = false;
    if (!is_plausible_ptr(c->es) || !is_plausible_ptr(c->fx)) return;
    uint8_t* es = reinterpret_cast<uint8_t*>(c->es);
    uint8_t* fx = reinterpret_cast<uint8_t*>(c->fx);

    void* comp = *reinterpret_cast<void* const*>(fx + 0x08);
    void* uecl = *reinterpret_cast<void* const*>(es + 0x70);
    if (!is_plausible_ptr(comp) || comp != uecl) return;

    uint8_t stage_idx = fx[0x68];
    // Read match outcome via fx->vtable[2](side): byte [+5] == 0x0A means loser!
    void** fvt = *reinterpret_cast<void***>(fx);
    using GetSideResFn = uint8_t* (__thiscall*)(void*, uint8_t);
    auto get_res = reinterpret_cast<GetSideResFn>(fvt[2]);
    uint8_t* r_away = get_res(fx, 1u);
    uint8_t* r_home = get_res(fx, 0u);
    int res_code = 0; // draw
    if (is_plausible_ptr(r_away) && r_away[5] == 0x0Au) res_code = 1;      // home win
    else if (is_plausible_ptr(r_home) && r_home[5] == 0x0Au) res_code = 2; // away win

    // Round ID & leg check for SF/Final reach bonus
    uint32_t rnd_id = 0u;
    void* rnd_obj = *reinterpret_cast<void* const*>(fx + 0x5C);
    if (is_plausible_ptr(rnd_obj)) rnd_id = static_cast<uint32_t>(safe_get_uid(rnd_obj));
    bool decisive = true;
    void* leg_obj = *reinterpret_cast<void* const*>(fx + 0x64);
    if (is_plausible_ptr(leg_obj)) {
        decisive = (safe_get_uid(leg_obj) == 3); // 3 = 2nd leg (same check as 0x00B62555!)
    }

    UeclCoeffAward aw = uecl_compute_match_coeff(stage_idx, res_code, rnd_id, decisive);

    using GetFxTeamFn = void* (__thiscall*)(void*, uint8_t);
    using GetNatFn    = void* (__thiscall*)(void*);
    using GetClubFn   = void* (__thiscall*)(void*);
    using FindNatFn   = void* (__thiscall*)(void*, void*);
    using GetCoeffFn  = void* (__thiscall*)(void*, uint8_t, uint8_t);
    using AddPtsFn    = void  (__thiscall*)(void*, int32_t);

    auto apply_side = [&](uint8_t side, int nat_half, int club_pts) {
        void* tm = reinterpret_cast<GetFxTeamFn>(VA_FIXTURE_GET_TEAM)(fx, side);
        if (!is_plausible_ptr(tm)) return;
        if (nat_half > 0) {
            void* nat = reinterpret_cast<GetNatFn>(0x00A18CE0u)(tm);
            void* rec = is_plausible_ptr(nat) ? reinterpret_cast<FindNatFn>(VA_EUR_SEED_FIND_NAT)(c->es, nat) : nullptr;
            if (is_plausible_ptr(rec)) {
                int16_t* p14 = reinterpret_cast<int16_t*>(reinterpret_cast<uint8_t*>(rec) + 0x14);
                *p14 = static_cast<int16_t>(*p14 + nat_half);
            }
        }
        if (club_pts > 0) {
            void* club = reinterpret_cast<GetClubFn>(0x00A18CD0u)(tm);
            if (is_plausible_ptr(club)) {
                void* cobj = reinterpret_cast<GetCoeffFn>(VA_CLUB_GET_COEFF_OBJ)(club, 1u, 0u);
                if (is_plausible_ptr(cobj)) {
                    reinterpret_cast<AddPtsFn>(VA_CLUB_ADD_COEFF_PTS)(cobj, club_pts);
                }
            }
        }
    };

    apply_side(0u, aw.home_nat_half_pts, aw.home_club_pts);
    apply_side(1u, aw.away_nat_half_pts, aw.away_club_pts);

    // Run standard post-match coefficient notification (0x00B5FB60)
    reinterpret_cast<EurMatchPtsFn>(VA_EUR_MATCH_POST_FB60)(c->es, c->fx, c->arg2);
    c->handled = true;
}

static void __fastcall hook_eur_match_pts(void* es, void* /*edx*/, void* fx, void* arg2) {
    if (is_plausible_ptr(es) && is_plausible_ptr(fx) &&
        mf_uecl_active_for_season(mf_live_euro_season_year())) {
        EurMatchPtsCtx ctx{ es, fx, arg2, false };
        if (run_guarded_call(&uecl36_match_pts_inner, &ctx) && ctx.handled) return;
    }
    if (g_orig_eur_match_pts) g_orig_eur_match_pts(es, fx, arg2);
}

static void mf_v02_install_stage_name_hooks(int& out_lang_ok, int& out_load_ok);

static void install_modern_uecl36_hooks() {
    mf_load_ini_config();
    int sn_lang_ok = 0, sn_load_ok = 0;
    const bool want_sn = g_mf_cfg.enabled && (g_mf_cfg.ucl_uel_36 || g_mf_cfg.uecl_36) &&
                         (era_is_modern_formats() || era_dynamic_format_evolution_enabled());
    if (want_sn) {
        mf_v02_install_stage_name_hooks(sn_lang_ok, sn_load_ok);
    }
    if (!g_mf_cfg.enabled || !g_mf_cfg.uecl_36 ||
        (!era_is_modern_formats() && !era_dynamic_format_evolution_enabled())) {
        log_newgame_diag("ModernFormats Phase 4 (UECL-36 & 3-Tier UEFA): disabled via INI / env (sn_lang=%d sn_load=%d)", sn_lang_ok, sn_load_ok);
        return;
    }

    static const uint8_t exp_s71[7]    = { 0x6A, 0xFF, 0x68, 0x16, 0x0B, 0xDF, 0x00 };
    static const uint8_t exp_s115[7]   = { 0x53, 0x56, 0x8B, 0x74, 0x24, 0x10, 0x57 };
    static const uint8_t exp_slots[6]  = { 0x83, 0xEC, 0x6C, 0x53, 0x33, 0xDB };
    static const uint8_t exp_itc[6]    = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
    static const uint8_t exp_mpts[5]   = { 0x83, 0xEC, 0x0C, 0x55, 0x56 };

    g_orig_uecl_slot71 = reinterpret_cast<UefaSlot71Fn>(
        install_hook(VA_UECL_SLOT71, exp_s71, sizeof(exp_s71), reinterpret_cast<void*>(&hook_uecl36_slot71), true));
    g_orig_uecl_slot115 = reinterpret_cast<UeSlot115Fn>(
        install_hook(VA_UECL_SLOT115, exp_s115, sizeof(exp_s115), reinterpret_cast<void*>(&hook_uecl36_slot115), true));
    g_orig_eur_set_slots = reinterpret_cast<EurSetSlotsFn>(
        install_hook(VA_EUR_SET_NATION_SLOTS, exp_slots, sizeof(exp_slots), reinterpret_cast<void*>(&hook_eur_set_nation_slots), true));
    g_orig_eur_alloc_itc = reinterpret_cast<EurAllocItcFn>(
        install_hook(VA_EUR_ALLOC_ITC, exp_itc, sizeof(exp_itc), reinterpret_cast<void*>(&hook_eur_alloc_itc), true));
    g_orig_eur_match_pts = reinterpret_cast<EurMatchPtsFn>(
        install_hook(VA_EUR_MATCH_PTS, exp_mpts, sizeof(exp_mpts), reinterpret_cast<void*>(&hook_eur_match_pts), true));
    g_uecl_flush_deferred_stage1_cb = &uecl36_flush_deferred_stage1_from_uel_done;
    g_hook_uecl_day_tick_cb         = &uecl36_on_day_tick_fallback_live;

    // Patch EUR_INTERTOTO_CUP vtable slot[69] (setup_stages), slot[72] (on_stage_done) & slot[85] (Swiss custom fixtures)!
    // NOTE: slot[69] (0x00B66260) has 0 direct calls and starts with 56 8B F1 E8 <rel32>, so vtable hook avoids mid-call stealing!
    int vt69 = 0, vt72 = 0, vt85 = 0;
    auto patch_vt = [](uintptr_t slot_va, uintptr_t exp_orig, void* fn, uintptr_t* orig_out) -> int {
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
    uintptr_t o59 = 0, o69 = 0, o72 = 0, o85 = 0, o_es_load = 0;
    // v0.4.1.4 Fix: Unlock 'cshi' (History -> Past Winners screen @ 0x008ADB71) for UECL (1301398)!
    // Vanilla EUR_INTERTOTO_CUP slot[59] (+0xEC) = 0x0084E950 (return false) hid Past Winners;
    // replacing with 0x0074EBE0 (return true, identical to UCL & UEL) shows 2022/2023/2024+ winners!
    int vt59 = patch_vt(VA_UECL_VT_SLOT59, 0x0084E950u, reinterpret_cast<void*>(0x0074EBE0u), &o59);
    vt69 = patch_vt(VA_UECL_VT_SLOT69, VA_UECL_SETUP_STAGES, reinterpret_cast<void*>(&hook_uecl36_setup_stages), &o69);
    vt72 = patch_vt(VA_UECL_VT_SLOT72, 0x007560A0u, reinterpret_cast<void*>(&hook_uecl36_slot72), &o72);
    vt85 = patch_vt(VA_UECL_VT_SLOT85, 0x00ACE7E0u, reinterpret_cast<void*>(&hook_uecl36_slot85), &o85);
    int vt_es_load = patch_vt(VA_EUR_SEEDING_VT_LOAD, VA_EUR_SEEDING_LOAD_ORIG, reinterpret_cast<void*>(&hook_eur_seeding_load), &o_es_load);
    if (vt69) g_orig_uecl_setup  = reinterpret_cast<UeSetupStagesFn>(o69);
    if (vt72) g_orig_uecl_slot72 = reinterpret_cast<UeStageDoneFn>(o72);
    if (vt85) g_orig_uecl_slot85 = reinterpret_cast<UefaSlot85Fn>(o85);
    if (vt_es_load) g_orig_eur_seeding_load = reinterpret_cast<EurSeedingLoadFn>(o_es_load);

    // Critical deadlock prevention: in UEL::slot[115] (0x00B64EDA), bypass the legacy
    // Intertoto season-finish wait (74 73 -> 90 90 in RAM only) so UEL Round 6 never stalls
    // waiting for full-season UECL's May final!
    int uel_nowait = 0;
    static const uint8_t exp_je[2] = { 0x74, 0x73 };
    static const uint8_t pat_nop[2] = { 0x90, 0x90 };
    if (verify_bytes(VA_UEL_WAIT_ITC_JE, exp_je, sizeof(exp_je))) {
        if (patch_code_bytes(VA_UEL_WAIT_ITC_JE, pat_nop, sizeof(pat_nop))) uel_nowait = 1;
    }

    // Enable stage-aware VAR sync on UECL (1301398): OFF in Stage 0 Qualifying, ON in League Phase & KO!
    g_var_uecl36_stage_filter.store(true, std::memory_order_release);

    log_newgame_diag("ModernFormats Phase 4 (UECL-36 & 3-Tier UEFA): installed (hist_vt59=%d setup_vt69=%d s71=%d s115=%d vt72=%d vt85=%d | slots=%d es_load=%d itc=%d mpts=%d uel_nowait=%d sn_lang=%d sn_load=%d var_sync=1)",
                     vt59, vt69, g_orig_uecl_slot71 ? 1 : 0, g_orig_uecl_slot115 ? 1 : 0,
                     vt72, vt85, g_orig_eur_set_slots ? 1 : 0, vt_es_load, g_orig_eur_alloc_itc ? 1 : 0,
                     g_orig_eur_match_pts ? 1 : 0, uel_nowait, sn_lang_ok, sn_load_ok);
}

// =============================================================================
// Block 6B + Block 1C (Downloads v0.2 ONLY): Persistent In-Memory UI String Overrides
// (0 .dat edits, 0 .ltc/.ltf edits, RU/EN auto-detected via STAGE_NAME & NATION!)
//   * COMP(1301398): keeps original DB English "UEFA Conference League" (NO forced Russian translation!)
//                    (restores English ONLY if an older save still carries "Лига конф" / "Intertoto"!)
//   * STAGE_NAME(0xA9): "Общий этап" / "League Phase" (leaves 0x49 untouched!)
//   * STAGE_NAME(0xA8): "Стыковой раунд" / "Knockout Play-offs" (leaves 0x15 untouched!)
//   * Hooked at STAGE_NAME_LANG::apply (0x00A93FF0) + STAGE_NAME::load (0x00A93F40)
//     + triggered on COMP_HIST_INIT, RGM_LOAD, U21_SETUP & stage settings build!
// =============================================================================
static constexpr uintptr_t VA_STAGE_NAME_DB_TABLE    = 0x014EAA80u;
static constexpr uintptr_t VA_STAGE_NAME_FIND_BY_UID = 0x00582440u;
static constexpr uintptr_t VA_STAGE_NAME_LOAD_STREAM = 0x00A93F40u; // 6B: 56 57 8B 7C 24 0C
static constexpr uintptr_t VA_STAGE_NAME_LANG_APPLY  = 0x00A93FF0u; // 7B: 8B 44 24 04 56 8B F1

struct MfV02StageOverride {
    int32_t        uid;
    const wchar_t* ru_long;
    const wchar_t* ru_short;
    const wchar_t* ru_plural;
    const wchar_t* en_long;   // nullptr => keep native EN string untouched!
    const wchar_t* en_short;
    const wchar_t* en_plural;
};

// Complete clean runtime STAGE_NAME table (0 .dat/.ltc edits; works on New Game + Save/Load!)
// Fixes all Russian & legacy English clashes:
//   * 0x03/0x04: "Первый/Второй круг" -> "Первый матч" / "Ответный матч" (eliminates "... фаза Второй круг"!)
//   * 0x1E/0x1F/0x20: "Первая/Вторая/Третья квалификационная фаза" -> "1-й/2-й/3-й квалификационный раунд"
//   * 0x97: vanilla RU typo "5-й квалификационный раунд" -> "3-й квалификационный раунд"
//   * 0x15: "Плейофф" -> "Раунд плей-офф" / "Play-off Round"
//   * 0x4F/0x50/0x51: vanilla RU shifted "Группа В/D/E" -> "Группа D/E/F"
//   * 0xA4: untranslated "First Knockout Round" -> "1-й раунд плей-офф" / "Knockout Play-off Round"
//   * 0xA5: "Second Knockout Round" -> "1/8 финала" / "Round of 16"
//   * 0xA8: "Fifth Period" -> "Стыковой раунд" / "Knockout Play-offs"
//   * 0xA9: "Sixth Period" -> "Общий этап" / "League Phase"
static constexpr int MF_V02_STAGE_OVERRIDE_COUNT = 14;
static const MfV02StageOverride kMfV02StageOverrides[MF_V02_STAGE_OVERRIDE_COUNT] = {
    { 0x03,
      L"\x041F\x0435\x0440\x0432\x044B\x0439 \x043C\x0430\x0442\x0447",                                                               // Первый матч
      L"1-\x0439 \x043C\x0430\x0442\x0447",                                                                                           // 1-й матч
      L"\x041F\x0435\x0440\x0432\x044B\x0435 \x043C\x0430\x0442\x0447\x0438",                                                         // Первые матчи
      nullptr, nullptr, nullptr },
    { 0x04,
      L"\x041E\x0442\x0432\x0435\x0442\x043D\x044B\x0439 \x043C\x0430\x0442\x0447",                                                   // Ответный матч
      L"2-\x0439 \x043C\x0430\x0442\x0447",                                                                                           // 2-й матч
      L"\x041E\x0442\x0432\x0435\x0442\x043D\x044B\x0435 \x043C\x0430\x0442\x0447\x0438",                                             // Ответные матчи
      nullptr, nullptr, nullptr },
    { 0x15,
      L"\x0420\x0430\x0443\x043D\x0434 \x043F\x043B\x0435\x0439-\x043E\x0444\x0444",                                                  // Раунд плей-офф
      L"\x041F\x043B\x0435\x0439-\x043E\x0444\x0444",                                                                                 // Плей-офф
      L"\x0420\x0430\x0443\x043D\x0434 \x043F\x043B\x0435\x0439-\x043E\x0444\x0444",                                                  // Раунд плей-офф
      L"Play-off Round", L"Play-off", L"Play-off Round" },
    { 0x1E,
      L"1-\x0439 \x043A\x0432\x0430\x043B\x0438\x0444\x0438\x043A\x0430\x0446\x0438\x043E\x043D\x043D\x044B\x0439 \x0440\x0430\x0443\x043D\x0434", // 1-й квалификационный раунд
      L"1-\x0439 \x043A\x0432\x0430\x043B. \x0440\x0430\x0443\x043D\x0434",                                                           // 1-й квал. раунд
      L"1-\x0439 \x043A\x0432\x0430\x043B\x0438\x0444\x0438\x043A\x0430\x0446\x0438\x043E\x043D\x043D\x044B\x0439 \x0440\x0430\x0443\x043D\x0434",
      L"First Qualifying Round", L"1st Qual. Rd", L"First Qualifying Round" },
    { 0x1F,
      L"2-\x0439 \x043A\x0432\x0430\x043B\x0438\x0444\x0438\x043A\x0430\x0446\x0438\x043E\x043D\x043D\x044B\x0439 \x0440\x0430\x0443\x043D\x0434", // 2-й квалификационный раунд
      L"2-\x0439 \x043A\x0432\x0430\x043B. \x0440\x0430\x0443\x043D\x0434",                                                           // 2-й квал. раунд
      L"2-\x0439 \x043A\x0432\x0430\x043B\x0438\x0444\x0438\x043A\x0430\x0446\x0438\x043E\x043D\x043D\x044B\x0439 \x0440\x0430\x0443\x043D\x0434",
      L"Second Qualifying Round", L"2nd Qual. Rd", L"Second Qualifying Round" },
    { 0x20,
      L"3-\x0439 \x043A\x0432\x0430\x043B\x0438\x0444\x0438\x043A\x0430\x0446\x0438\x043E\x043D\x043D\x044B\x0439 \x0440\x0430\x0443\x043D\x0434", // 3-й квалификационный раунд
      L"3-\x0439 \x043A\x0432\x0430\x043B. \x0440\x0430\x0443\x043D\x0434",                                                           // 3-й квал. раунд
      L"3-\x0439 \x043A\x0432\x0430\x043B\x0438\x0444\x0438\x043A\x0430\x0446\x0438\x043E\x043D\x043D\x044B\x0439 \x0440\x0430\x0443\x043D\x0434",
      L"Third Qualifying Round", L"3rd Qual. Rd", L"Third Qualifying Round" },
    { 0x4F,
      L"\x0413\x0440\x0443\x043F\x043F\x0430 D", L"\x0413\x0440. D", L"\x0413\x0440\x0443\x043F\x043F\x0430 D",                       // Группа D
      nullptr, nullptr, nullptr },
    { 0x50,
      L"\x0413\x0440\x0443\x043F\x043F\x0430 E", L"\x0413\x0440. E", L"\x0413\x0440\x0443\x043F\x043F\x0430 E",                       // Группа E
      nullptr, nullptr, nullptr },
    { 0x51,
      L"\x0413\x0440\x0443\x043F\x043F\x0430 F", L"\x0413\x0440. F", L"\x0413\x0440\x0443\x043F\x043F\x0430 F",                       // Группа F
      nullptr, nullptr, nullptr },
    { 0x97,
      L"3-\x0439 \x043A\x0432\x0430\x043B\x0438\x0444\x0438\x043A\x0430\x0446\x0438\x043E\x043D\x043D\x044B\x0439 \x0440\x0430\x0443\x043D\x0434", // 3-й квалификационный раунд (fixes vanilla typo "5-й"!)
      L"3-\x0439 \x043A\x0432\x0430\x043B. \x0440\x0430\x0443\x043D\x0434",
      L"3-\x0439 \x043A\x0432\x0430\x043B\x0438\x0444\x0438\x043A\x0430\x0446\x0438\x043E\x043D\x043D\x044B\x0439 \x0440\x0430\x0443\x043D\x0434",
      nullptr, nullptr, nullptr },
    { 0xA4,
      L"1-\x0439 \x0440\x0430\x0443\x043D\x0434 \x043F\x043B\x0435\x0439-\x043E\x0444\x0444",                                         // 1-й раунд плей-офф (replaces untranslated "First Knockout Round")
      L"1-\x0439 \x0440. \x043F/\x043E",                                                                                              // 1-й р. п/о
      L"1-\x0439 \x0440\x0430\x0443\x043D\x0434 \x043F\x043B\x0435\x0439-\x043E\x0444\x0444",
      L"Knockout Play-off Round", L"KO Play-off", L"Knockout Play-off Round" },
    { 0xA5,
      L"1/8 \x0444\x0438\x043D\x0430\x043B\x0430", L"1/8 \x0444.", L"1/8 \x0444\x0438\x043D\x0430\x043B\x0430",                       // 1/8 финала (replaces "Second Knockout Round")
      L"Round of 16", L"R16", L"Round of 16" },
    { 0xA8,
      L"\x0421\x0442\x044B\x043A\x043E\x0432\x043E\x0439 \x0440\x0430\x0443\x043D\x0434",                                             // Стыковой раунд
      L"\x0421\x0442\x044B\x043A. \x0440\x0430\x0443\x043D\x0434",                                                                    // Стык. раунд
      L"\x0421\x0442\x044B\x043A\x043E\x0432\x044B\x0435 \x043C\x0430\x0442\x0447\x0438",                                             // Стыковые матчи
      L"Knockout Play-offs", L"KO Play-offs", L"Knockout Play-offs" },
    { 0xA9,
      L"\x041E\x0431\x0449\x0438\x0439 \x044D\x0442\x0430\x043F",                                                                     // Общий этап
      L"\x041E\x0431\x0449. \x044D\x0442\x0430\x043F",                                                                                // Общ. этап
      L"\x041E\x0431\x0449\x0438\x0439 \x044D\x0442\x0430\x043F",
      L"League Phase", L"League Ph.", L"League Phase" },
};

static inline int mf_v02_find_stage_override_idx(int32_t uid) {
    for (int i = 0; i < MF_V02_STAGE_OVERRIDE_COUNT; ++i) {
        if (kMfV02StageOverrides[i].uid == uid) return i;
    }
    return -1;
}

struct MfV02UiStrings {
    const wchar_t* uecl_long;
    const wchar_t* uecl_short;
    const wchar_t* uecl_3let;
    const wchar_t* league_phase_long;
    const wchar_t* league_phase_short;
    const wchar_t* ko_po_long;
    const wchar_t* ko_po_short;
    const wchar_t* ko_po_plural;
    const wchar_t* r16_long;
    const wchar_t* r16_short;
    const wchar_t* r16_plural;
};

static inline MfV02UiStrings mf_v02_get_ui_strings(bool is_ru) {
    if (is_ru) {
        return {
            L"UEFA Conference League", // Strictly keep original DB/English competition name (no Russian override!)
            L"Conference League",
            L"UECL",
            kMfV02StageOverrides[13].ru_long, kMfV02StageOverrides[13].ru_short,
            kMfV02StageOverrides[12].ru_long, kMfV02StageOverrides[12].ru_short, kMfV02StageOverrides[12].ru_plural,
            kMfV02StageOverrides[11].ru_long, kMfV02StageOverrides[11].ru_short, kMfV02StageOverrides[11].ru_plural
        };
    }
    return {
        L"UEFA Conference League",
        L"Conference League",
        L"UECL",
        kMfV02StageOverrides[13].en_long, kMfV02StageOverrides[13].en_short,
        kMfV02StageOverrides[12].en_long, kMfV02StageOverrides[12].en_short, kMfV02StageOverrides[12].en_plural,
        kMfV02StageOverrides[11].en_long, kMfV02StageOverrides[11].en_short, kMfV02StageOverrides[11].en_plural
    };
}

static inline bool mf_v02_wstr_has_cyrillic(const wchar_t* s) {
    if (!s) return false;
    for (int i = 0; i < 64 && s[i]; ++i) {
        if (s[i] >= 0x0400 && s[i] <= 0x04FF) return true;
    }
    return false;
}

static constexpr int MF_UI_SLOT_COUNT = 5 + MF_V02_STAGE_OVERRIDE_COUNT * 3;
static StaticSiStringData g_mf_ui_sdata[MF_UI_SLOT_COUNT];
static StaticSiString     g_mf_ui_str[MF_UI_SLOT_COUNT];
static bool               g_mf_ui_str_init_ru = false;
static bool               g_mf_ui_str_inited  = false;

static void mf_v02_init_static_ui_strings(bool is_ru) {
    if (g_mf_ui_str_inited && g_mf_ui_str_init_ru == is_ru) return;
    g_mf_ui_str_inited  = true;
    g_mf_ui_str_init_ru = is_ru;
    auto bind_slot = [](int idx, const wchar_t* ws) {
        const wchar_t* w = ws ? ws : L"";
        uint16_t len = static_cast<uint16_t>(wcslen(w));
        g_mf_ui_sdata[idx].ref_cnt  = 0xFFFFu;
        g_mf_ui_sdata[idx].pool_idx = 0u;
        g_mf_ui_sdata[idx].len      = len;
        g_mf_ui_sdata[idx].cap      = static_cast<uint16_t>(len + 1u);
        g_mf_ui_sdata[idx].wbuf     = w;
        g_mf_ui_str[idx].vtbl0      = static_cast<uint32_t>(VA_SI_STR_VTBL0);
        g_mf_ui_str[idx].vtbl4      = static_cast<uint32_t>(VA_SI_STR_VTBL4);
        g_mf_ui_str[idx].data       = &g_mf_ui_sdata[idx];
        g_mf_ui_str[idx].pad        = 0u;
    };
    bind_slot(0, L"UEFA Conference League");
    bind_slot(1, L"Conference League");
    bind_slot(2, L"UECL");
    bind_slot(3, L"DFL-Supercup");
    bind_slot(4, L"Supercup");
    for (int i = 0; i < MF_V02_STAGE_OVERRIDE_COUNT; ++i) {
        const auto& ov = kMfV02StageOverrides[i];
        bind_slot(5 + i * 3 + 0, is_ru ? ov.ru_long   : ov.en_long);
        bind_slot(5 + i * 3 + 1, is_ru ? ov.ru_short  : ov.en_short);
        bind_slot(5 + i * 3 + 2, is_ru ? ov.ru_plural : ov.en_plural);
    }
}

static inline bool mf_v02_detect_is_russian_live() {
    using StageFindFn = void* (__thiscall*)(void* db, int32_t uid);
    auto stage_find = reinterpret_cast<StageFindFn>(VA_STAGE_NAME_FIND_BY_UID);
    auto check_si_cyrillic = [](const void* si_str) -> bool {
        if (!is_plausible_ptr(si_str)) return false;
        const auto* sd = *reinterpret_cast<const StaticSiStringData* const*>(
            reinterpret_cast<const uint8_t*>(si_str) + 8);
        return is_plausible_ptr(sd) && is_plausible_ptr(sd->wbuf) && mf_v02_wstr_has_cyrillic(sd->wbuf);
    };

    void* stage_db = *reinterpret_cast<void* const*>(VA_STAGE_NAME_DB_TABLE);
    if (is_plausible_ptr(stage_db)) {
        static const int32_t kProbeIds[2] = { 0x49, 0x14 }; // Group Stage / Final
        for (int i = 0; i < 2; ++i) {
            void* st = stage_find(stage_db, kProbeIds[i]);
            if (is_plausible_ptr(st) && check_si_cyrillic(reinterpret_cast<const uint8_t*>(st) + 0x1C)) {
                return true;
            }
        }
    }
    // Fallback: check NATION(765 England) / NATION(784 Netherlands) for Cyrillic (handles pre-stage-lang timing!)
    DbTable* nat_db = *reinterpret_cast<DbTable**>(VA_NATION_DB_TABLE);
    if (is_plausible_ptr(nat_db)) {
        static const int32_t kNatProbes[2] = { MF_NAT_ENG, MF_NAT_NED };
        for (int i = 0; i < 2; ++i) {
            void* nat = hook_find_by_uid(nat_db, nullptr, kNatProbes[i]);
            if (is_plausible_ptr(nat) &&
                (check_si_cyrillic(reinterpret_cast<const uint8_t*>(nat) + 0x20) ||
                 check_si_cyrillic(reinterpret_cast<const uint8_t*>(nat) + 0x30))) {
                return true;
            }
        }
    }
    return false;
}

static inline bool mf_v02_patch_single_stage_name(void* st_obj, int32_t uid, bool is_ru) {
    if (!is_plausible_ptr(st_obj)) return false;
    int idx = mf_v02_find_stage_override_idx(uid);
    if (idx < 0) return false;
    const auto& ov = kMfV02StageOverrides[idx];
    const wchar_t* w_long   = is_ru ? ov.ru_long   : ov.en_long;
    const wchar_t* w_short  = is_ru ? ov.ru_short  : ov.en_short;
    const wchar_t* w_plural = is_ru ? ov.ru_plural : ov.en_plural;
    if (!w_long) return false; // EN untouched for this ID
    mf_v02_init_static_ui_strings(is_ru);
    auto assign_fn = reinterpret_cast<FmStrAssignFn>(VA_FM_STR_ASSIGN);
    uint8_t* sb = reinterpret_cast<uint8_t*>(st_obj);
    int base = 5 + idx * 3;
    bool mod = false;
    if (!fm_str_equals_wstr(sb + 0x1C, w_long))                 { assign_fn(sb + 0x1C, &g_mf_ui_str[base + 0]); mod = true; }
    if (w_short  && !fm_str_equals_wstr(sb + 0x2C, w_short))    { assign_fn(sb + 0x2C, &g_mf_ui_str[base + 1]); mod = true; }
    if (w_plural && !fm_str_equals_wstr(sb + 0x3C, w_plural))   { assign_fn(sb + 0x3C, &g_mf_ui_str[base + 2]); mod = true; }
    return mod;
}

static void mf_v02_apply_runtime_ui_strings_inner(void*) {
    uint16_t sy = mf_live_euro_season_year();
    if (!mf_ucl_uel_36_active_for_season(sy) && !mf_uecl_active_for_season(sy)) return;
    auto assign_fn  = reinterpret_cast<FmStrAssignFn>(VA_FM_STR_ASSIGN);
    auto changed_fn = reinterpret_cast<DbOnNameChangedFn>(VA_DB_ON_NAME_CHANGED);
    using StageFindFn = void* (__thiscall*)(void* db, int32_t uid);
    auto stage_find = reinterpret_cast<StageFindFn>(VA_STAGE_NAME_FIND_BY_UID);

    bool is_ru = mf_v02_detect_is_russian_live();
    mf_v02_init_static_ui_strings(is_ru);
    MfV02UiStrings target = mf_v02_get_ui_strings(is_ru);

    // 1. Preserve original DB English name on COMP(1301398) ("UEFA Conference League") from 2024/25+!
    //    (For 2021..2023 in retro saves, era_timeline_rules.h handles "UEFA Europa Conference League".)
    if (mf_uecl_swiss36_active_for_season(sy)) {
        DbTable* comp_db = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
        if (is_plausible_ptr(comp_db)) {
            void* uecl = hook_find_by_uid(comp_db, nullptr, MF_UID_UECL);
            if (is_plausible_ptr(uecl)) {
                uint8_t* cb = reinterpret_cast<uint8_t*>(uecl);
                auto needs_uecl_restore = [](const void* si_str) -> bool {
                    if (!is_plausible_ptr(si_str)) return false;
                    const auto* sd = *reinterpret_cast<const StaticSiStringData* const*>(
                        reinterpret_cast<const uint8_t*>(si_str) + 8);
                    if (!is_plausible_ptr(sd) || !is_plausible_ptr(sd->wbuf)) return false;
                    if (mf_v02_wstr_has_cyrillic(sd->wbuf)) return true;
                    return (wcsstr(sd->wbuf, L"Intertoto") != nullptr || wcsstr(sd->wbuf, L"INTERTOTO") != nullptr);
                };
                bool mod = false;
                if (needs_uecl_restore(cb + 0x34)) { assign_fn(cb + 0x34, &g_mf_ui_str[0]); mod = true; }
                if (needs_uecl_restore(cb + 0x24)) { assign_fn(cb + 0x24, &g_mf_ui_str[1]); mod = true; }
                if (needs_uecl_restore(cb + 0x44)) { assign_fn(cb + 0x44, &g_mf_ui_str[2]); mod = true; }
                if (mod) {
                    changed_fn(reinterpret_cast<void*>(VA_DATABASE_INST), uecl);
                    if (g_mf_cfg.log_events) {
                        log_newgame_diag("MF_UI_B6B: restored COMP(1301398) to DB English 'UEFA Conference League' (cleared legacy/RU override)");
                    }
                }
            }
            // Also keep COMP(109135) displaying authentic 'DFL-Supercup' in all modern eras (>=2010, incl. existing saves)!
            if (sy >= 2010u) {
                void* dfl = hook_find_by_uid(comp_db, nullptr, MF_UID_GER_SUPERCUP);
                if (is_plausible_ptr(dfl)) {
                    uint8_t* db = reinterpret_cast<uint8_t*>(dfl);
                    bool dmod = false;
                    if (!fm_str_equals_wstr(db + 0x34, L"DFL-Supercup")) { assign_fn(db + 0x34, &g_mf_ui_str[3]); dmod = true; }
                    if (!fm_str_equals_wstr(db + 0x24, L"Supercup"))     { assign_fn(db + 0x24, &g_mf_ui_str[4]); dmod = true; }
                    if (dmod) changed_fn(reinterpret_cast<void*>(VA_DATABASE_INST), dfl);
                }
            }
        }
    }

    // 2. Clean ALL 14 runtime STAGE_NAME entries (legs 0x03/0x04, qual rounds 0x1E-0x20/0x97,
    //    play-offs 0x15, RU groups D/E/F 0x4F-0x51, KO rounds 0xA4/0xA5/0xA8/0xA9)!
    void* stage_db = *reinterpret_cast<void* const*>(VA_STAGE_NAME_DB_TABLE);
    if (is_plausible_ptr(stage_db)) {
        int patched_cnt = 0;
        for (int i = 0; i < MF_V02_STAGE_OVERRIDE_COUNT; ++i) {
            int32_t suid = kMfV02StageOverrides[i].uid;
            if (mf_v02_patch_single_stage_name(stage_find(stage_db, suid), suid, is_ru)) {
                ++patched_cnt;
            }
        }
        if (patched_cnt > 0 && g_mf_cfg.log_events) {
            log_newgame_diag("MF_UI_B6B: STAGE_NAME synced %d/%d clean entries (lang=%s, UECL='UEFA Conference League')",
                             patched_cnt, MF_V02_STAGE_OVERRIDE_COUNT, is_ru ? "RU" : "EN");
        }
    }
}

static void mf_v02_apply_runtime_ui_strings() {
    if (!g_in_fm2006_host) return;
    run_guarded_call(&mf_v02_apply_runtime_ui_strings_inner, nullptr);
}

// --- Block 1C Persistence Hooks: intercept lang_db apply (0x00A93FF0) & Save/DB load (0x00A93F40) ---
using StageNameLangApplyFn = uint8_t (__thiscall*)(void* sn_lang, void* db);
using StageNameLoadFn      = uint8_t (__thiscall*)(void* sn_obj, void* stream, void* a2, void* a3, void* a4, void* a5, void* a6);
using ExtraStageNameCbFn   = bool (*)(void* st_obj, int32_t uid, bool is_ru);

static StageNameLangApplyFn g_orig_sn_lang_apply          = nullptr;
static StageNameLoadFn      g_orig_sn_load                = nullptr;
static ExtraStageNameCbFn   g_mf_v02_extra_stage_name_cb  = nullptr;

struct SnPostCtx { void* sn_obj; int32_t uid; bool is_lang_rec; };
static void __cdecl mf_v02_sn_post_inner(void* raw) {
    auto* c = reinterpret_cast<SnPostCtx*>(raw);
    uint16_t sy = mf_live_euro_season_year();
    if (!mf_ucl_uel_36_active_for_season(sy) && !mf_uecl_active_for_season(sy) && !g_mf_v02_extra_stage_name_cb) return;
    int32_t uid = c->uid;
    void* st_obj = c->sn_obj;
    bool is_std = false;
    if (c->is_lang_rec) {
        if (!is_plausible_ptr(st_obj)) return;
        uid = *reinterpret_cast<const int32_t*>(st_obj);
        is_std = (mf_v02_find_stage_override_idx(uid) >= 0);
        if (!is_std && !g_mf_v02_extra_stage_name_cb) return;
        void* stage_db = *reinterpret_cast<void* const*>(VA_STAGE_NAME_DB_TABLE);
        if (!is_plausible_ptr(stage_db)) return;
        using StageFindFn = void* (__thiscall*)(void* db, int32_t u);
        st_obj = reinterpret_cast<StageFindFn>(VA_STAGE_NAME_FIND_BY_UID)(stage_db, uid);
    } else {
        if (!is_plausible_ptr(st_obj)) return;
        uid = safe_get_uid(st_obj);
        is_std = (mf_v02_find_stage_override_idx(uid) >= 0);
        if (!is_std && !g_mf_v02_extra_stage_name_cb) return;
    }
    bool is_ru = mf_v02_detect_is_russian_live();
    if (is_std && (mf_ucl_uel_36_active_for_season(sy) || mf_uecl_active_for_season(sy))) {
        mf_v02_patch_single_stage_name(st_obj, uid, is_ru);
    } else if (g_mf_v02_extra_stage_name_cb) {
        g_mf_v02_extra_stage_name_cb(st_obj, uid, is_ru);
    }
}

static uint8_t __fastcall hook_sn_lang_apply(void* sn_lang, void* /*edx*/, void* db) {
    uint8_t ok = g_orig_sn_lang_apply ? g_orig_sn_lang_apply(sn_lang, db) : 0u;
    uint16_t sy = mf_live_euro_season_year();
    if (ok && is_plausible_ptr(sn_lang) &&
        (mf_ucl_uel_36_active_for_season(sy) || mf_uecl_active_for_season(sy) || g_mf_v02_extra_stage_name_cb)) {
        SnPostCtx ctx{ sn_lang, 0, true };
        run_guarded_call(&mf_v02_sn_post_inner, &ctx);
    }
    return ok;
}

static uint8_t __fastcall hook_sn_load_stream(void* sn_obj, void* /*edx*/,
                                              void* stream, void* a2, void* a3, void* a4, void* a5, void* a6) {
    uint8_t ok = g_orig_sn_load ? g_orig_sn_load(sn_obj, stream, a2, a3, a4, a5, a6) : 0u;
    uint16_t sy = mf_live_euro_season_year();
    if (ok && is_plausible_ptr(sn_obj) &&
        (mf_ucl_uel_36_active_for_season(sy) || mf_uecl_active_for_season(sy) || g_mf_v02_extra_stage_name_cb)) {
        SnPostCtx ctx{ sn_obj, 0, false };
        run_guarded_call(&mf_v02_sn_post_inner, &ctx);
    }
    return ok;
}

static void mf_v02_install_stage_name_hooks(int& out_lang_ok, int& out_load_ok) {
    out_lang_ok = 0;
    out_load_ok = 0;
    static const uint8_t exp_lang[7] = { 0x8B, 0x44, 0x24, 0x04, 0x56, 0x8B, 0xF1 };
    static const uint8_t exp_load[6] = { 0x56, 0x57, 0x8B, 0x7C, 0x24, 0x0C };
    g_orig_sn_lang_apply = reinterpret_cast<StageNameLangApplyFn>(
        install_hook(VA_STAGE_NAME_LANG_APPLY, exp_lang, sizeof(exp_lang),
                     reinterpret_cast<void*>(&hook_sn_lang_apply), true));
    g_orig_sn_load = reinterpret_cast<StageNameLoadFn>(
        install_hook(VA_STAGE_NAME_LOAD_STREAM, exp_load, sizeof(exp_load),
                     reinterpret_cast<void*>(&hook_sn_load_stream), true));
    out_lang_ok = g_orig_sn_lang_apply ? 1 : 0;
    out_load_ok = g_orig_sn_load ? 1 : 0;
}

// =============================================================================
// v0.2.0-beta.3 Compact season_audit.log Verification Block
//   Reports live telemetry for Eurocups Qualifying (4/4/4 rounds, 55 UEFA assoc,
//   0 same-nation Q1-PO pairs, 0 Top-15 in Q1), WC-48 (48 finalists, confeds,
//   0 violations, chronological KO dates), and Euro-24 (Pl badge match + dates).
// =============================================================================
struct MfBeta3AuditCtx {
    char*    out_buf;
    size_t   out_cap;
    char*    diag_buf;
    size_t   diag_cap;
    uint16_t cur_year;
};

static void __cdecl mf_v02_beta3_format_audit_inner(void* raw) {
    auto* a = reinterpret_cast<MfBeta3AuditCtx*>(raw);
    if (!a || !a->out_buf || a->out_cap == 0u) return;

    size_t pos = 0;
    auto app = [&](const char* fmt, ...) {
        if (pos + 2 >= a->out_cap) return;
        va_list ap;
        va_start(ap, fmt);
        int n = vsnprintf(a->out_buf + pos, a->out_cap - pos, fmt, ap);
        va_end(ap);
        if (n > 0) {
            size_t adv = static_cast<size_t>(n);
            pos = (pos + adv < a->out_cap) ? (pos + adv) : (a->out_cap - 1u);
        }
    };

    void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
    using FindCompFn = void* (__thiscall*)(void*, int32_t);
    auto find_comp = [&](int32_t uid) -> void* {
        if (!is_plausible_ptr(comp_mgr)) return nullptr;
        void* c = reinterpret_cast<FindCompFn>(0x00582440u)(comp_mgr, uid);
        return is_plausible_ptr(c) ? c : nullptr;
    };

    // 1. Eurocups Qualifying Stage 0 & Stage 1 audit (UCL 1301394, UEL 1301396, UECL 1301398)
    int q_rounds[3] = {}, q_teams[3] = {}, q_same_nat[3] = {}, q_geo_viol[3] = {};
    int q_top15_in_q1[3] = {}, q_top5_in_q1[3] = {}, q_lie[3] = {}, q_rus[3] = {}, q_max_nat_q1[3] = {};
    int st1_cnt[3] = {}, st1_rus[3] = {};
    uint64_t uefa_nat_mask = 0u; // bit i = kUefaAll55NatUids[i]
    auto mark_nat = [&](int32_t nuid) {
        if (mf_is_uefa_nat_suspended(nuid)) return;
        for (int i = 0; i < UEFA_ALL_55_COUNT; ++i) {
            if (kUefaAll55NatUids[i] == nuid) { uefa_nat_mask |= (1ULL << i); break; }
        }
    };

    const int32_t kEuUids[3] = { MF_UID_UCL, MF_UID_UEL, MF_UID_UECL };
    static const char* kEuNames[3] = { "UCL", "UEL", "UECL" };
    char lp_rosters[3][512] = {};
    for (int t = 0; t < 3; ++t) {
        void* comp = find_comp(kEuUids[t]);
        if (!comp) continue;
        // Count Direct / Stage 1 League Phase clubs
        void* st1 = mf_comp_get_stage_safe(comp, 1u);
        if (is_plausible_ptr(st1) && *reinterpret_cast<const uintptr_t*>(st1) == VA_LEAGUE_STAGE_VTBL) {
            uint8_t nr = reinterpret_cast<const uint8_t*>(st1)[0x20];
            uint8_t* rows = *reinterpret_cast<uint8_t* const*>(reinterpret_cast<const uint8_t*>(st1) + 0x1C);
            if (is_plausible_ptr(rows) && nr <= 64u) {
                st1_cnt[t] = static_cast<int>(nr);
                size_t rp = 0;
                for (uint8_t i = 0; i < nr; ++i) {
                    void* tm = *reinterpret_cast<void* const*>(rows + i * 0x4C);
                    if (!is_plausible_ptr(tm)) continue;
                    int32_t nuid = mf_get_team_nation_uid(tm);
                    mark_nat(nuid);
                    if (nuid == MF_NAT_RUS) ++st1_rus[t];
                    if (rp + 32 < sizeof(lp_rosters[t])) {
                        char cn[40] = {};
                        void* cl = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(tm) + 0x38);
                        if (is_plausible_ptr(cl)) read_club_best_name(cl, cn, sizeof(cn));
                        if (!cn[0]) { cn[0] = '?'; cn[1] = '\0'; }
                        rp += static_cast<size_t>(snprintf(lp_rosters[t] + rp, sizeof(lp_rosters[t]) - rp,
                                                           "%s%s", (i > 0u) ? "," : "", cn));
                    }
                }
            }
        }
        // Inspect Stage 0 CUP_STAGE (rounds, teams, Q1 nation ranks, same-nation & geopolitical pairs!)
        void* st0 = mf_comp_get_stage_safe(comp, 0u);
        if (!is_plausible_ptr(st0) || *reinterpret_cast<const uintptr_t*>(st0) != VA_CUP_STAGE_VT) continue;
        const uint8_t* csb = reinterpret_cast<const uint8_t*>(st0);
        const uint8_t* css = *reinterpret_cast<const uint8_t* const*>(csb + 0x1C);
        const uint8_t* entries = *reinterpret_cast<const uint8_t* const*>(csb + 0x20);
        int16_t nt = *reinterpret_cast<const int16_t*>(csb + 0x24);
        void* const* rnd_arr = *reinterpret_cast<void* const* const*>(csb + 0x28);
        q_teams[t] = static_cast<int>(nt);
        int nrnds = is_plausible_ptr(css) ? static_cast<int>(static_cast<int8_t>(css[0x14])) : 0;
        q_rounds[t] = nrnds;

        int q1_lim = (t == 0) ? 28 : ((t == 1) ? 12 : 48);
        int q1_nc[64] = {};
        if (is_plausible_ptr(entries) && nt > 0 && nt <= 256) {
            for (int i = 0; i < static_cast<int>(nt); ++i) {
                void* tm = *reinterpret_cast<void* const*>(entries + static_cast<size_t>(i) * 8u);
                if (!is_plausible_ptr(tm)) continue;
                int32_t nuid = mf_get_team_nation_uid(tm);
                mark_nat(nuid);
                if (nuid == MF_NAT_LIE) ++q_lie[t];
                if (nuid == MF_NAT_RUS) ++q_rus[t];
                if (i < q1_lim) {
                    int rk = uefa36_default_nat_rank_2024(nuid);
                    if (rk <= 5)  ++q_top5_in_q1[t];
                    if (rk <= 15) ++q_top15_in_q1[t];
                    if (rk >= 1 && rk < 64) {
                        if (++q1_nc[rk] > q_max_nat_q1[t]) q_max_nat_q1[t] = q1_nc[rk];
                    }
                }
            }
        }

        // Check all drawn matches in Q1..PO for same-nation & geopolitical conflicts!
        if (is_plausible_ptr(css) && is_plausible_ptr(rnd_arr) && is_plausible_ptr(entries) && nrnds > 0 && nrnds <= 8) {
            void* rvec = const_cast<uint8_t*>(css) + 0x0C;
            void** rvt = *reinterpret_cast<void***>(rvec);
            if (is_plausible_ptr(rvt)) {
                using AtFn = void* (__thiscall*)(void*, int32_t);
                auto rat = reinterpret_cast<AtFn>(rvt[0x28 / 4]);
                for (int r = 0; r < nrnds; ++r) {
                    const uint8_t* rk = reinterpret_cast<const uint8_t*>(rat(rvec, r));
                    const uint8_t* rm = reinterpret_cast<const uint8_t*>(rnd_arr[r]);
                    if (!is_plausible_ptr(rk) || !is_plausible_ptr(rm)) continue;
                    int nm = static_cast<int>(*reinterpret_cast<const int16_t*>(rk + 0x28));
                    for (int m = 0; m < nm && m < 64; ++m) {
                        const uint8_t* mr = rm + static_cast<size_t>(m) * 70u;
                        int16_t hi = *reinterpret_cast<const int16_t*>(mr + 0);
                        int16_t ai = *reinterpret_cast<const int16_t*>(mr + 8);
                        if (hi >= 0 && hi < nt && ai >= 0 && ai < nt) {
                            void* htm = *reinterpret_cast<void* const*>(entries + static_cast<size_t>(hi) * 8u);
                            void* atm = *reinterpret_cast<void* const*>(entries + static_cast<size_t>(ai) * 8u);
                            if (is_plausible_ptr(htm) && is_plausible_ptr(atm)) {
                                int32_t hn = mf_get_team_nation_uid(htm);
                                int32_t an = mf_get_team_nation_uid(atm);
                                if (hn > 0 && hn == an) ++q_same_nat[t];
                                if (mf_is_uefa_geopolitical_conflict(hn, an)) ++q_geo_viol[t];
                            }
                        }
                    }
                }
            }
        }
    }
    if (g_uefa_qual_reg.n_ucl_dir > 0) {
        for (int i = 0; i < 10; ++i) uefa_nat_mask |= (1ULL << i);
    }
    int nats_rep = 0;
    for (int i = 0; i < UEFA_ALL_55_COUNT; ++i) if (uefa_nat_mask & (1ULL << i)) ++nats_rep;
    int active_uefa_denom = g_mf_cfg.suspend_russian_clubs_uefa ? 54 : 55;

    int wc_min_gap = 0;
    bool wc_chrono_ok = wc48_verify_ko_chronology_pure(&wc_min_gap);
    int e24_min_gs = 0, e24_qf_fin = 0;
    bool e24_cal_ok = euro24_verify_calendar_pure(&e24_min_gs, &e24_qf_fin);

    app("  [V030_FORMATS_AUDIT] year=%u suspend_rus=%d\r\n",
        static_cast<unsigned>(a->cur_year), g_mf_cfg.suspend_russian_clubs_uefa ? 1 : 0);
    app("    [EUROCUPS_QUAL] rounds(UCL/UEL/UECL)=%d/%d/%d (Tue/Thu/Thu) | teams=%d/%d/%d | same_nat=%d/%d/%d | geo_viol=%d/%d/%d | top5_q1=%d/%d/%d | top15_q1=%d/%d/%d | max_nat_q1=%d/%d/%d | LIE=%d/%d/%d | RUS=%d/%d/%d | UEFA_assoc=%d/%d\r\n",
        q_rounds[0], q_rounds[1], q_rounds[2], q_teams[0], q_teams[1], q_teams[2],
        q_same_nat[0], q_same_nat[1], q_same_nat[2],
        q_geo_viol[0], q_geo_viol[1], q_geo_viol[2],
        q_top5_in_q1[0], q_top5_in_q1[1], q_top5_in_q1[2],
        q_top15_in_q1[0], q_top15_in_q1[1], q_top15_in_q1[2],
        q_max_nat_q1[0], q_max_nat_q1[1], q_max_nat_q1[2],
        q_lie[0], q_lie[1], q_lie[2],
        q_rus[0] + st1_rus[0], q_rus[1] + st1_rus[1], q_rus[2] + st1_rus[2],
        nats_rep, active_uefa_denom);
    app("    [EUROCUPS_LP] teams=%d/%d/%d | pots=4x9/4x9/6x6 | RUS_lp=%d/%d/%d\r\n",
        st1_cnt[0], st1_cnt[1], st1_cnt[2], st1_rus[0], st1_rus[1], st1_rus[2]);
    for (int t = 0; t < 3; ++t) {
        if (st1_cnt[t] > 0 && lp_rosters[t][0]) {
            app("      [%s_LP_36] %s\r\n", kEuNames[t], lp_rosters[t]);
        }
    }
    app("    [WC48_AUDIT] last_yr=%u teams=%d (hosts=%d live_q=%d wcq_tbl=%d fifa_fb=%d ipo=%d) confed_viol=%d | UEFA=%d CAF=%d AFC=%d SAM=%d NAM=%d OFC=%d | KO_chrono=%s (SF Jul 14 < 3rd Jul 18 < Final Jul 19, min_gap=%dd)\r\n",
        static_cast<unsigned>(g_wc48_last_audit.year), g_wc48_last_audit.total_teams,
        g_wc48_last_audit.from_hosts, g_wc48_last_audit.from_live_q,
        g_wc48_last_audit.from_wcq_table, g_wc48_last_audit.from_fifa_fb,
        g_wc48_last_audit.from_ipo, g_wc48_last_audit.confed_viol,
        g_wc48_last_audit.c_cnt[MF_CONT_UEFA], g_wc48_last_audit.c_cnt[MF_CONT_CAF],
        g_wc48_last_audit.c_cnt[MF_CONT_AFC], g_wc48_last_audit.c_cnt[MF_CONT_CONMEBOL],
        g_wc48_last_audit.c_cnt[MF_CONT_CONCACAF], g_wc48_last_audit.c_cnt[MF_CONT_OFC],
        wc_chrono_ok ? "PASS" : "FAIL", wc_min_gap);
    app("    [EURO24_AUDIT] qual_yr=%u po_entrants=%d pl_set=%d pl_cleared=%d pl_match=%s | finals_cal=%s (GS Jun 14-26 min_rest=%dd | R16 Jun 29 | QF Jul 5 | SF Jul 9 | Final Jul 14 | QF->Final=%dd)\r\n",
        static_cast<unsigned>(g_e24_qual_audit.year), g_e24_qual_audit.po_entrants,
        g_e24_qual_audit.pl_badges_set, g_e24_qual_audit.pl_badges_cleared,
        (g_e24_qual_audit.year == 0u || g_e24_qual_audit.exact_match) ? "PASS" : "FAIL",
        e24_cal_ok ? "PASS" : "FAIL", e24_min_gs, e24_qf_fin);

    if (a->diag_buf && a->diag_cap > 0u) {
        snprintf(a->diag_buf, a->diag_cap,
                 "V030_AUDIT: eu_rnd=%d/%d/%d same_nat=%d/%d/%d geo=%d/%d/%d top5_q1=%d/%d/%d rus=%d/%d/%d uefa=%d/%d | wc48=%dt(viol=%d,chrono=%d) | e24_cal=%d(qf_fin=%dd)",
                 q_rounds[0], q_rounds[1], q_rounds[2], q_same_nat[0], q_same_nat[1], q_same_nat[2],
                 q_geo_viol[0], q_geo_viol[1], q_geo_viol[2],
                 q_top5_in_q1[0], q_top5_in_q1[1], q_top5_in_q1[2],
                 q_rus[0] + st1_rus[0], q_rus[1] + st1_rus[1], q_rus[2] + st1_rus[2],
                 nats_rep, active_uefa_denom,
                 g_wc48_last_audit.total_teams, g_wc48_last_audit.confed_viol, wc_chrono_ok ? 1 : 0,
                 e24_cal_ok ? 1 : 0, e24_qf_fin);
    }
}

static void mf_v02_beta3_format_audit(char* out_buf, size_t out_cap, char* diag_buf, size_t diag_cap, uint16_t cur_year) {
    if (out_buf && out_cap > 0u) out_buf[0] = '\0';
    if (diag_buf && diag_cap > 0u) diag_buf[0] = '\0';
    MfBeta3AuditCtx ctx{ out_buf, out_cap, diag_buf, diag_cap, cur_year };
    run_guarded_call(&mf_v02_beta3_format_audit_inner, &ctx);
}
