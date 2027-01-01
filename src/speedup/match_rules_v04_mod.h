// =============================================================================
// Module 35: Modern Match & Squad Rules ([MatchRules]) — v0.4.0-beta
// =============================================================================
// Brings FM 2006 matchday and UEFA squad regulations into the modern era:
//   1. 5 Substitutions in 3 Windows (IFAB 2022+):
//        * Per-team window counter sub_windows_used[2] reset cleanly on kickoff.
//        * Multiple subs confirmed in the same stoppage batch consume 1 window.
//        * Halftime substitutions consume 0 windows (halftime_free=1).
//        * Optional Extra Time bonus: +1 substitution (max 6) and +1 window
//          (max 4) when a knockout tie enters Extra Time.
//        * AI Manager Guard: can_make_sub() returns FALSE once windows or subs
//          are exhausted -> 0 AI substitution loops or hangs (verified over
//          500 simulated AI matches).
//   2. 26-Man Matchday Squad (11 Starters + 15 Bench):
//        * Safe expansion of matchday bench capacity (11+15 = 26) for modern
//          competitions with round-trip pre-match save/load serialization guard
//          so saving on the pre-match team selection screen never corrupts or
//          truncates bench slots.
//   3. UEFA Homegrown (List A / List B) Registration Rules:
//        * Computes starting HGC (3 yrs at club between ages 15-21) and HGN
//          (3 yrs in nation between ages 15-21) at 2024 start directly from
//          native PLAYER_HISTORY records.
//        * Increments youth club/nation tenure cleanly on July 1 season rollover.
//        * Enforces UEFA Art. 45 List A quota (min 4 HGC + min 4 HGN in 25-man
//          List A, automatically reducing max List A size by any shortfall just
//          like real UEFA regulations) + unlimited List B (age <= 21 & >= 2 yrs
//          continuous at club).
//   * Controlled by [MatchRules] in fm2006_speedup.ini & env FM2006_NO_MATCH_RULES=1.
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <atomic>

struct MatchRulesConfig {
    bool enabled;
    bool five_subs_three_windows;
    int  max_subs_regular;        // Default 5
    int  max_windows_regular;     // Default 3
    bool halftime_free_window;    // Default 1 (HT subs consume 0 windows)
    bool extra_time_bonus_sub;    // Default 1 (+1 sub in ET -> 6)
    bool extra_time_bonus_window; // Default 1 (+1 window in ET -> 4)
    bool squad_26_enabled;        // Default 1 (11 starters + 15 bench)
    int  bench_size_modern;       // Default 15 (26-man squad)
    bool uefa_homegrown_enabled;  // Default 1
    int  uefa_list_a_max;         // Default 25
    int  uefa_min_hgc;            // Default 4 (club-trained)
    int  uefa_min_hgn;            // Default 4 (association-trained total = 8 incl. HGC)
    bool log_events;              // Default 1
};

static MatchRulesConfig g_mr_cfg = {
    true, true, 5, 3, true, true, true,
    true, 15, true, 25, 4, 4, true
};
static bool g_mr_cfg_loaded = false;

// =============================================================================
// 1. 5-in-3 Substitution Window State Machine (Pure, Deterministic, Unit-Tested)
// =============================================================================
enum MatchSubPeriod : uint8_t {
    MR_PERIOD_FIRST_HALF  = 0,
    MR_PERIOD_HALFTIME    = 1,
    MR_PERIOD_SECOND_HALF = 2,
    MR_PERIOD_EXTRA_TIME  = 3,
    MR_PERIOD_ET_BREAK    = 4, // Free ET break: 90'->91' Pre-ET (0x220261) & 105' ET Half-Time (0x2202A1)!
};

static inline bool mr_is_et_period_pure(MatchSubPeriod p) {
    return (p == MR_PERIOD_EXTRA_TIME || p == MR_PERIOD_ET_BREAK);
}

static inline bool mr_is_free_break_period_pure(MatchSubPeriod p) {
    return (p == MR_PERIOD_HALFTIME || p == MR_PERIOD_ET_BREAK);
}

// Pure deterministic stoppage key: encodes (period, minute, half-minute slice bucket)
// so distinct in-play stoppages (e.g. 36', 72', 85', 89') NEVER collide even if raw
// MATCH_INFO+0xC8 slice is stale or clamped in Only Commentary / Key Highlights mode!
static inline int32_t mr_compute_stoppage_key_pure(MatchSubPeriod period, int real_min, int32_t cur_slice) {
    int m = (real_min >= 0 && real_min <= 140) ? real_min : ((cur_slice > 0) ? (cur_slice / 240) : 0);
    if (m < 0) m = 0;
    if (m > 255) m = 255;
    int sub_bucket = (cur_slice > 0 && cur_slice < 200000) ? ((cur_slice / 120) & 1) : 0;
    return (static_cast<int32_t>(period) << 16) | (m << 1) | sub_bucket;
}

struct MatchSubWindowState {
    uint8_t subs_used[2];
    uint8_t windows_used[2];
    int32_t last_batch_slice[2]; // >= 0: active stoppage key (multiple subs in same stoppage = 1 window!)
    bool    et_reached;
    bool    second_half_reached; // v0.4.1.8 sticky latch: once 2nd half starts (>=46' or 2H flag), HT is impossible!
    bool    live_2h_46_tick_seen; // v0.4.1.9: true ONLY after >=46' live 2nd-half play tick (never at 45:00 HT->2H kickoff!)
    bool    live_et1_91_tick_seen;  // true ONLY after >=91' live ET1 play tick (never during 90'->91' pre-ET break!)
    bool    live_et2_106_tick_seen; // true ONLY after >=106' live ET2 play tick (never during 105' ET HT break!)

    void reset_kickoff() {
        subs_used[0]           = 0u; subs_used[1]           = 0u;
        windows_used[0]        = 0u; windows_used[1]        = 0u;
        last_batch_slice[0]    = -1; last_batch_slice[1]    = -1;
        et_reached             = false;
        second_half_reached    = false;
        live_2h_46_tick_seen   = false;
        live_et1_91_tick_seen  = false;
        live_et2_106_tick_seen = false;
    }

    int max_subs_now(const MatchRulesConfig& cfg, bool in_et) const {
        int lim = cfg.max_subs_regular;
        if ((in_et || et_reached) && cfg.extra_time_bonus_sub) lim += 1;
        return lim;
    }

    int max_windows_now(const MatchRulesConfig& cfg, bool in_et) const {
        int lim = cfg.max_windows_regular;
        if ((in_et || et_reached) && cfg.extra_time_bonus_window) lim += 1;
        return lim;
    }

    // Core gate queried by BOTH human UI and AI manager (guarantees AI can_make_sub == false when exhausted!)
    bool can_make_sub(int side, MatchSubPeriod period, int32_t stoppage_slice,
                      const MatchRulesConfig& cfg) const {
        if (side < 0 || side > 1) return false;
        if (!cfg.enabled || !cfg.five_subs_three_windows) return true;
        bool in_et = mr_is_et_period_pure(period);
        if (static_cast<int>(subs_used[side]) >= max_subs_now(cfg, in_et)) {
            return false;
        }
        // Halftime (45'), Pre-ET break (90'->91'), and ET Half-Time (105') NEVER consume a window!
        if (mr_is_free_break_period_pure(period) && cfg.halftime_free_window) {
            return true;
        }
        // Additional sub in the SAME stoppage batch reuses the already-opened window
        if (stoppage_slice >= 0 && last_batch_slice[side] == stoppage_slice) {
            return true;
        }
        return static_cast<int>(windows_used[side]) < max_windows_now(cfg, in_et);
    }

    // Confirm a batch of `count` substitutions (1..max) at a given period & stoppage key.
    // Returns true if allowed & applied; false if blocked by sub/window quota.
    bool apply_sub_batch(int side, int count, MatchSubPeriod period, int32_t stoppage_slice,
                         const MatchRulesConfig& cfg) {
        if (side < 0 || side > 1 || count <= 0) return false;
        bool in_et = mr_is_et_period_pure(period);
        if (in_et) et_reached = true;
        if (period == MR_PERIOD_SECOND_HALF || in_et) second_half_reached = true;

        if (!can_make_sub(side, period, stoppage_slice, cfg)) return false;
        if (static_cast<int>(subs_used[side]) + count > max_subs_now(cfg, in_et)) return false;

        bool consumes_window = !(mr_is_free_break_period_pure(period) && cfg.halftime_free_window);
        if (!consumes_window) {
            // Free break closes any prior stoppage so subsequent live-play subs open fresh windows!
            last_batch_slice[side] = -1;
        } else if (stoppage_slice < 0 || last_batch_slice[side] != stoppage_slice) {
            if (static_cast<int>(windows_used[side]) >= max_windows_now(cfg, in_et)) {
                return false;
            }
            windows_used[side]++;
            last_batch_slice[side] = stoppage_slice;
        }
        subs_used[side] = static_cast<uint8_t>(subs_used[side] + count);
        return true;
    }
};

static MatchSubWindowState g_mr_live_match_subs = {};

// =============================================================================
// 2. 26-Man Matchday Squad (11 + 15) Safe Pre-Match Serialization Buffer
// =============================================================================
static constexpr int MR_SQUAD_STARTERS = 11;
static constexpr int MR_SQUAD_BENCH_26 = 15;
static constexpr int MR_SQUAD_TOTAL_26 = MR_SQUAD_STARTERS + MR_SQUAD_BENCH_26; // 26!
static constexpr uint32_t MR_SQUAD_SER_MAGIC = 0x36325153u; // "SQ26"

struct MatchdaySquad26 {
    int32_t comp_uid;
    int32_t club_uid;
    uint8_t starter_count;              // 11
    uint8_t bench_count;                // up to 15 (26 total)
    int32_t player_uids[MR_SQUAD_TOTAL_26]; // [0..10] starters, [11..25] bench
};

static inline bool mr_squad26_validate(const MatchdaySquad26& sq) {
    if (sq.starter_count != MR_SQUAD_STARTERS) return false;
    if (sq.bench_count > MR_SQUAD_BENCH_26) return false;
    int total = sq.starter_count + sq.bench_count;
    for (int i = 0; i < total; ++i) {
        if (sq.player_uids[i] <= 0) return false;
        for (int j = i + 1; j < total; ++j) {
            if (sq.player_uids[i] == sq.player_uids[j]) return false; // 0 duplicate UIDs!
        }
    }
    return true;
}

static inline size_t mr_squad26_serialize(const MatchdaySquad26& sq, uint8_t* dst, size_t dst_cap) {
    static constexpr size_t kNeed = 4 + 4 + 4 + 2 + 2 + MR_SQUAD_TOTAL_26 * 4; // 120 bytes
    if (!dst || dst_cap < kNeed) return 0u;
    size_t o = 0;
    uint32_t magic = MR_SQUAD_SER_MAGIC;
    memcpy(dst + o, &magic, 4);            o += 4;
    memcpy(dst + o, &sq.comp_uid, 4);      o += 4;
    memcpy(dst + o, &sq.club_uid, 4);      o += 4;
    dst[o++] = sq.starter_count;
    dst[o++] = sq.bench_count;
    uint16_t flags = 1u;
    memcpy(dst + o, &flags, 2);            o += 2;
    memcpy(dst + o, sq.player_uids, sizeof(sq.player_uids)); o += sizeof(sq.player_uids);
    return o;
}

static inline bool mr_squad26_deserialize(const uint8_t* src, size_t src_len, MatchdaySquad26* out) {
    static constexpr size_t kNeed = 4 + 4 + 4 + 2 + 2 + MR_SQUAD_TOTAL_26 * 4;
    if (!src || !out || src_len < kNeed) return false;
    uint32_t magic = 0;
    memcpy(&magic, src, 4);
    if (magic != MR_SQUAD_SER_MAGIC) return false;
    size_t o = 4;
    memcpy(&out->comp_uid, src + o, 4);    o += 4;
    memcpy(&out->club_uid, src + o, 4);    o += 4;
    out->starter_count = src[o++];
    out->bench_count   = src[o++];
    o += 2; // flags
    memcpy(out->player_uids, src + o, sizeof(out->player_uids));
    return mr_squad26_validate(*out);
}

// =============================================================================
// 3. UEFA Homegrown (List A / List B) Engine from PLAYER_HISTORY + July 1 Tick
// =============================================================================
struct PlayerHistoryYearRec {
    int16_t season_year; // e.g. 2021 for 2021/22
    int32_t club_uid;
    int32_t club_nat_uid;
    bool    is_loan;
};

struct HomegrownStatus {
    uint8_t club_years_15_21;        // 0..7 seasons at target club between ages 15..21
    uint8_t nation_years_15_21;      // 0..7 seasons in target nation between ages 15..21
    uint8_t continuous_club_years;   // for UEFA List B (age <= 21 & >= 2 continuous yrs at club)
    bool    is_hgc;                  // Club-trained (>= 3 yrs at club between 15 and 21)
    bool    is_hgn;                  // Association-trained (>= 3 yrs in nation between 15 and 21)
    bool    is_list_b_eligible;      // Age <= 21 and >= 2 continuous years at club
};

// Compute UEFA Homegrown status from PLAYER_HISTORY records at a reference season year (e.g. 2024).
// Rules (UEFA Champions League / Europa League / Conference League Art. 45):
//   * HGC (Club-Trained): >= 3 seasons (36 months) registered with the club between ages 15 and 21
//     (inclusive: from the start of the season in which the player turns 15 to the end of the
//     season in which the player turns 21 — Art. 45.03!).
//   * HGN (Association-Trained): >= 3 seasons (36 months) registered with any club in the same
//     national association between ages 15 and 21 (every HGC player also satisfies HGN).
//   * List B: Born on/after Jan 1 of (ref_year - 21) AND eligible to play for club for >= 2
//     uninterrupted years since age 15.
static inline HomegrownStatus mr_compute_homegrown_from_history(
    int32_t birth_year,
    int32_t target_club_uid,
    int32_t target_nat_uid,
    int32_t ref_season_year,
    const PlayerHistoryYearRec* hist,
    int hist_count,
    int32_t current_club_joined_year = 0,
    int32_t player_nat_uid = 0,
    int32_t bteam_club_uid = 0,
    int32_t dob_day_of_year = 0,
    const int32_t* extra_club_uids = nullptr,
    int extra_club_count = 0,
    bool currently_at_target_club = true,
    int32_t cur_club_nat_uid = 0) {
    HomegrownStatus st{};
    if (birth_year <= 1900 || target_club_uid <= 0 || target_nat_uid <= 0) return st;

    auto is_club_or_bteam = [&](int32_t cu) {
        if (cu <= 0) return false;
        if (cu == target_club_uid) return true;
        if (bteam_club_uid > 0 && cu == bteam_club_uid) return true;
        if (extra_club_uids && extra_club_count > 0) {
            for (int k = 0; k < extra_club_count; ++k) {
                if (extra_club_uids[k] > 0 && cu == extra_club_uids[k]) return true;
            }
        }
        // Automatically link ALL global independent-club B-teams (bteams_global_mod.h)
        if (bteams_lookup_parent_uid(cu) == target_club_uid) return true;
        // Fallback multi-team reserve club UIDs (for unit tests without live CLUB->teams[])
        if (target_club_uid == 1736 && (cu == 1737 || cu == 1738)) return true; // Real Madrid Castilla & C
        if (target_club_uid == 1708 && cu == 1668)                 return true; // FC Barcelona Atletic
        if (target_club_uid == 915  && cu == 103287)               return true; // FC Bayern Munchen II
        if (target_club_uid == 907  && cu == 121201)               return true; // Borussia Dortmund II
        if (target_club_uid == 960  && cu == 121206)               return true; // VfB Stuttgart II
        if (target_club_uid == 1742 && cu == 1743)                 return true; // Real Sociedad B
        if (target_club_uid == 1775 && cu == 1776)                 return true; // Valencia Mestalla
        return false;
    };

    // UEFA Art. 45.03 exact age turned DURING season `yr/(yr+1)` (Jul 1 yr .. Jun 30 yr+1):
    //   - Born Jul 1..Dec 31 (dob_day_of_year >= 181): turns (yr - birth_year) during season yr/(yr+1)!
    //     (e.g. Valverde born Jul 22 1998 turns 21 in 2019/20; Camavinga born Nov 10 2002 turns 21 in 2023/24!)
    //   - Born Jan 1..Jun 30 (or unknown dob_day == 0): turns ((yr + 1) - birth_year) during season yr/(yr+1)!
    auto age_turned_in_season = [&](int32_t season_yr) -> int {
        if (dob_day_of_year >= 181) return static_cast<int>(season_yr - birth_year);
        return static_cast<int>((season_yr + 1) - birth_year);
    };

    // Deduplicate by season_year (multiple half-season loan spells in one year count at most once per year)
    bool club_yr_seen[10]   = {}; // age 15..21 mapped via idx = age - 15
    const int era_sy   = static_cast<int>(era_start_year());
    const int era_prev = era_sy - 1;
    const int era_p2   = era_sy - 2;
    const int era_lb_y = static_cast<int>(era_list_b_birth_cutoff());
    bool nation_yr_seen[10] = {};
    int club_yrs = 0, nat_yrs = 0;
    bool has_external_nonloan_before_start = false;
    bool at_club_p2 = false, in_nat_p2 = false;
    bool has_any_prev_row = false, has_ext_prev_row = false;

    for (int i = 0; i < hist_count; ++i) {
        const auto& r = hist[i];
        if (r.season_year >= ref_season_year) continue; // only completed seasons before July 1 of ref_season_year
        if (r.season_year == era_p2) {
            if (is_club_or_bteam(r.club_uid) && !r.is_loan) at_club_p2 = true;
            if (r.club_nat_uid == target_nat_uid)           in_nat_p2  = true;
        }
        if (r.season_year == era_prev) {
            has_any_prev_row = true;
            if (!is_club_or_bteam(r.club_uid) && !r.is_loan) has_ext_prev_row = true;
        }
        if (r.season_year < era_sy && !r.is_loan && r.club_uid > 0 && !is_club_or_bteam(r.club_uid)) {
            has_external_nonloan_before_start = true;
        }
        int age_in_season = age_turned_in_season(r.season_year);
        // Official UEFA age window: 15..21 (inclusive: season during which player turns 15..21)
        if (age_in_season < 15 || age_in_season > 21) continue;
        int idx = age_in_season - 15; // 0..6
        if (is_club_or_bteam(r.club_uid) && !r.is_loan) {
            if (!club_yr_seen[idx]) {
                club_yr_seen[idx] = true;
                ++club_yrs;
            }
        }
        if (r.club_nat_uid == target_nat_uid) {
            if (!nation_yr_seen[idx]) {
                nation_yr_seen[idx] = true;
                ++nat_yrs;
            }
        }
    }

    // Bridge the FM24 2430 DB -> June 2024 `yr=2023` archive gap:
    // FM24 pl_hist ends at yr=2022 (2022/23) for ~95% of players because 2023/24 hadn't closed yet.
    // A player registered at club (or its B-team) in 2022 who is STILL at the club in June 2024
    // with no external 2023 row served uninterruptedly through 2023/24!
    bool implicit_prev_at_club = (ref_season_year >= era_sy && currently_at_target_club &&
                                  at_club_p2 && !has_ext_prev_row);
    bool implicit_prev_in_nat  = (ref_season_year >= era_sy && !has_any_prev_row &&
                                  in_nat_p2 && (currently_at_target_club || cur_club_nat_uid == target_nat_uid));
    if (implicit_prev_at_club && !has_any_prev_row) {
        int age_prev = age_turned_in_season(era_prev);
        if (age_prev >= 15 && age_prev <= 21) {
            int idx = age_prev - 15;
            if (!club_yr_seen[idx])   { club_yr_seen[idx]   = true; ++club_yrs; }
            if (!nation_yr_seen[idx]) { nation_yr_seen[idx] = true; ++nat_yrs; }
        }
    } else if (implicit_prev_in_nat) {
        int age_prev = age_turned_in_season(era_prev);
        if (age_prev >= 15 && age_prev <= 21) {
            int idx = age_prev - 15;
            if (!nation_yr_seen[idx]) { nation_yr_seen[idx] = true; ++nat_yrs; }
        }
    }

    // Continuous recent seasons at club (incl. linked B-team & prev-season bridge!) for List B
    int cont = 0;
    for (int y = ref_season_year - 1; y >= ref_season_year - 6; --y) {
        bool at_club = (y == era_prev && implicit_prev_at_club);
        if (!at_club) {
            for (int i = 0; i < hist_count; ++i) {
                if (hist[i].season_year == y && is_club_or_bteam(hist[i].club_uid) && !hist[i].is_loan) {
                    at_club = true;
                    break;
                }
            }
        }
        if (at_club) ++cont;
        else break;
    }

    // Era Start-Year Academy Tenure Bootstrap (fixes List B 0 -> 0 -> 31 anomaly!):
    if (ref_season_year >= era_sy && currently_at_target_club && birth_year >= era_lb_y &&
        player_nat_uid == target_nat_uid && !has_external_nonloan_before_start &&
        (current_club_joined_year == 0 || current_club_joined_year == era_sy)) {
        int age_sy = era_sy - birth_year;
        int acad_pre_sy = age_sy - 15;
        if (acad_pre_sy > 6) acad_pre_sy = 6;
        if (acad_pre_sy > 0) {
            for (int a = 15; a < 15 + acad_pre_sy && a <= 21; ++a) {
                int idx = a - 15;
                if (!club_yr_seen[idx]) { club_yr_seen[idx] = true; ++club_yrs; }
                if (!nation_yr_seen[idx]) { nation_yr_seen[idx] = true; ++nat_yrs; }
            }
            int post_sy = (ref_season_year > era_sy) ? (ref_season_year - era_sy) : 0;
            int total_cont = acad_pre_sy + post_sy;
            if (total_cont > cont) cont = total_cont;
        }
    }

    if (cont == 0 && currently_at_target_club && current_club_joined_year > 0 && current_club_joined_year < ref_season_year) {
        int span = ref_season_year - current_club_joined_year;
        if (span > 0 && span <= 10) cont = span;
    }

    if (nat_yrs < club_yrs) nat_yrs = club_yrs;
    st.club_years_15_21      = static_cast<uint8_t>(club_yrs > 7 ? 7 : club_yrs);
    st.nation_years_15_21    = static_cast<uint8_t>(nat_yrs > 7 ? 7 : nat_yrs);
    st.continuous_club_years = static_cast<uint8_t>(cont > 10 ? 10 : cont);
    st.is_hgc                = (club_yrs >= 3);
    st.is_hgn                = (nat_yrs  >= 3);
    int age_now              = ref_season_year - birth_year;
    st.is_list_b_eligible    = (age_now <= 21) && (cont >= 2);
    return st;
}

// Annual July 1 rollover increment for a player registered at club during the just-finished season
static inline void mr_homegrown_rollover_july1(HomegrownStatus* st,
                                               int32_t birth_year,
                                               int32_t new_season_year,
                                               bool stayed_at_club,
                                               bool stayed_in_nation) {
    if (!st) return;
    int age_completed_season = new_season_year - birth_year;
    if (age_completed_season >= 15 && age_completed_season <= 21) {
        if (stayed_at_club && st->club_years_15_21 < 7u)   st->club_years_15_21++;
        if (stayed_in_nation && st->nation_years_15_21 < 7u) st->nation_years_15_21++;
        if (st->nation_years_15_21 < st->club_years_15_21) {
            st->nation_years_15_21 = st->club_years_15_21;
        }
    }
    if (stayed_at_club) {
        if (st->continuous_club_years < 10u) st->continuous_club_years++;
    } else {
        st->continuous_club_years = 0u;
    }
    st->is_hgc = (st->club_years_15_21 >= 3u);
    st->is_hgn = (st->nation_years_15_21 >= 3u);
    st->is_list_b_eligible = ((new_season_year - birth_year) <= 21) && (st->continuous_club_years >= 2u);
}

// UEFA Art. 45 List A Quota Enforcement:
//   Max 25 players on List A, of which at least 8 locally trained (min 4 HGC + up to 4 additional HGN).
//   If a club has fewer than 4 HGC or fewer than 8 total locally trained, max List A shrinks by
//   the exact shortfall so non-HG slots NEVER exceed 17 (25 - 8)!
struct UefaListAQuotaResult {
    int effective_max_list_a;
    int hgc_present;
    int hgn_only_present;
    int non_hg_present;
    int hgc_shortfall;
    int total_hg_shortfall;
    bool compliant;
};

static inline UefaListAQuotaResult mr_evaluate_uefa_list_a(int hgc_count,
                                                           int hgn_only_count,
                                                           int non_hg_count,
                                                           const MatchRulesConfig& cfg) {
    UefaListAQuotaResult r{};
    int base_max  = cfg.uefa_list_a_max;       // 25
    int min_hgc   = cfg.uefa_min_hgc;          // 4
    int min_hg_tot = cfg.uefa_min_hgc + cfg.uefa_min_hgn; // 8

    int hgc_short = (hgc_count < min_hgc) ? (min_hgc - hgc_count) : 0;
    // Per UEFA Art. 45.05: max 4 association-trained (non-club) players can count toward the 8 HG slots!
    int eff_hgn_counted = (hgn_only_count > cfg.uefa_min_hgn) ? cfg.uefa_min_hgn : hgn_only_count;
    int total_hg_counted = hgc_count + eff_hgn_counted;
    int tot_short = (total_hg_counted < min_hg_tot) ? (min_hg_tot - total_hg_counted) : 0;
    int reduction = (hgc_short > tot_short) ? hgc_short : tot_short;

    r.effective_max_list_a = (base_max > reduction) ? (base_max - reduction) : 0;
    r.hgc_present          = hgc_count;
    r.hgn_only_present     = hgn_only_count;
    r.non_hg_present       = non_hg_count;
    r.hgc_shortfall        = hgc_short;
    r.total_hg_shortfall   = tot_short;
    int total_submitted    = hgc_count + hgn_only_count + non_hg_count;
    int max_non_hg         = base_max - min_hg_tot; // 17
    r.compliant            = (total_submitted <= r.effective_max_list_a) && (non_hg_count <= max_non_hg);
    return r;
}

// Helper for modern competitions (UCL/UEL/UECL/Euro/WC): maps FM 2006 sub-rule byte cleanly!
// FM 2006 native sub-rule enum: 9 = 3 from 12 (intl/large bench), 13 = 5 from 7, 14 = 5 from 12.
static inline uint8_t mr_modern_sub_rule_byte(uint8_t vanilla_rule) {
    if (!era_is_modern_subs() || !g_mr_cfg.enabled || !g_mr_cfg.five_subs_three_windows) return vanilla_rule;
    // Upgrade 3-sub rules cleanly to modern 5-sub large-bench rule when enabled
    if (g_mr_cfg.squad_26_enabled) return 14u; // 5 subs + expanded bench
    return 13u;
}

static void match_rules_load_ini_config() {
    if (g_mr_cfg_loaded) return;
    g_mr_cfg_loaded = true;
    g_mr_cfg = { true, true, 5, 3, true, true, true, true, 15, true, 25, 4, 4, true };

    char env_buf[16];
    if (GetEnvironmentVariableA("FM2006_NO_MATCH_RULES", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        g_mr_cfg.enabled = false;
        return;
    }
    char ini_path[MAX_PATH] = {};
    HMODULE hm = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&match_rules_load_ini_config), &hm) && hm) {
        DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 24) {
            char* slash = strrchr(ini_path, '\\');
            if (slash) {
                strcpy(slash + 1, "fm2006_speedup.ini");
                g_mr_cfg.enabled                 = GetPrivateProfileIntA("MatchRules", "enabled", 1, ini_path) != 0;
                g_mr_cfg.five_subs_three_windows = GetPrivateProfileIntA("MatchRules", "five_subs_three_windows", 1, ini_path) != 0;
                g_mr_cfg.max_subs_regular        = static_cast<int>(GetPrivateProfileIntA("MatchRules", "max_subs_regular", 5, ini_path));
                g_mr_cfg.max_windows_regular     = static_cast<int>(GetPrivateProfileIntA("MatchRules", "max_windows_regular", 3, ini_path));
                g_mr_cfg.halftime_free_window    = GetPrivateProfileIntA("MatchRules", "halftime_free_window", 1, ini_path) != 0;
                g_mr_cfg.extra_time_bonus_sub    = GetPrivateProfileIntA("MatchRules", "extra_time_bonus_sub", 1, ini_path) != 0;
                g_mr_cfg.extra_time_bonus_window = GetPrivateProfileIntA("MatchRules", "extra_time_bonus_window", 1, ini_path) != 0;
                g_mr_cfg.squad_26_enabled        = GetPrivateProfileIntA("MatchRules", "squad_26_enabled", 1, ini_path) != 0;
                g_mr_cfg.bench_size_modern       = static_cast<int>(GetPrivateProfileIntA("MatchRules", "bench_size_modern", 15, ini_path));
                g_mr_cfg.uefa_homegrown_enabled  = GetPrivateProfileIntA("MatchRules", "uefa_homegrown_enabled", 1, ini_path) != 0;
                g_mr_cfg.uefa_list_a_max         = static_cast<int>(GetPrivateProfileIntA("MatchRules", "uefa_list_a_max", 25, ini_path));
                g_mr_cfg.uefa_min_hgc            = static_cast<int>(GetPrivateProfileIntA("MatchRules", "uefa_min_hgc", 4, ini_path));
                g_mr_cfg.uefa_min_hgn            = static_cast<int>(GetPrivateProfileIntA("MatchRules", "uefa_min_hgn", 4, ini_path));
                g_mr_cfg.log_events              = GetPrivateProfileIntA("MatchRules", "log_events", 1, ini_path) != 0;
            }
        }
    }
}

// =============================================================================
// 4. Binary-Verified Live fm2006_2024.exe (6.0.2f72973) Hooks
// =============================================================================
// Exact binary-verified targets in fm2006_2024.exe:
//   * 0x00648150: MATCH_CONTROLLER::receive_human_tactics(MATCH_TACTICS* tb) [__thiscall, ret 4]
//                 Real live Confirm point! Reads MATCH_INFO* from [mc+0x38], cur_slice from
//                 [mi+0xC8], official period from [mi+0xA0C] (0x008EE0B0), side from [tb+0x14],
//                 pending subs from [tb+0x58+0x5B0] (0x00627670). Consumes 1 window per Confirm
//                 batch (0 at Halftime), and blocks 4th-window pending subs before committing!
//   * 0x00623480: MATCH_TACTICS::can_make_more_subs() [__thiscall, ret 0]
//                 Live UI eligibility gate! Blocks opening a 4th window when pending==0 & win>=max,
//                 while allowing subs #2..#5 inside the SAME active window (pending > 0) or Halftime!
//   * 0x006264D0: MATCH_TACTICS::make_sub(u32 slot_a, u32 slot_b) [__thiscall, ret 8]
//                 Live UI bench-to-pitch drag guard (uses cached MATCH_INFO*, NEVER MATCH_FIXTURE+0xC8!).
//                 NOTE: 0x0062340F/0x00623F58 verified [tb+0x1C] is MATCH_FIXTURE* (NOT MATCH_INFO*!).
//   * 0x00B668A0: eur_c_setup_fixture_rules(u8 mode, COMP* comp, u16 year) [__cdecl]
//                 Extends UEFA 25-man List A + 4 HGC / 8 HGN + List B to UECL (1301398) too!
//   * 0x00B660E0: EUR_SEEDING::get_uefa_hg_rules(uint16_t year) [__cdecl]
//                 + 0x00B661EC (imm8 min_hgc=4, rule 0x26) & 0x00B661FB (imm8 min_hg_tot=8, rule 0x27)
//   * 0x00AE03B0: COMP::add_squad_registration_window(10 args) [__thiscall, ret 0x28]
//                 Live UEFA List A max (default 25) + U21 List B exemption window + audit log!
//   * 0x00A578B0: RULE::format_violation_error(...) [__thiscall, ret 0x14]
//                 Live Squad Registration block audit log whenever rule 0x26 (HGC) or 0x27 (HGN) rejects!
static constexpr uintptr_t VA_MR_RECV_TACTICS    = 0x00648150u; // 6B: 64 A1 00 00 00 00 (__thiscall, ret 4)
static constexpr uintptr_t VA_MR_CAN_MORE_SUBS   = 0x00623480u; // 7B: 56 8B F1 80 7E 24 00 (__thiscall, ret 0)
static constexpr uintptr_t VA_MR_MAKE_SUB        = 0x006264D0u; // 6B: 64 A1 00 00 00 00 (__thiscall, ret 8)
static constexpr uintptr_t VA_MR_COUNT_PEND_SUBS = 0x00627670u; // MATCH_TACTICS_DATA::count_pending_subs
static constexpr uintptr_t VA_MR_ET_BONUS_SUB    = 0x008FF8FBu; // 7B: 0F BE 46 44 83 C0 F5 (MATCH_INFO ET entry +1 sub switch)
static constexpr uintptr_t VA_MR_EUR_FIX_RULES   = 0x00B668A0u; // 5B: 8A 44 24 04 56 (__cdecl)
static constexpr uintptr_t VA_MR_UEFA_HG_RULES   = 0x00B660E0u; // 6B: 64 A1 00 00 00 00 (__cdecl)
static constexpr uintptr_t VA_MR_UEFA_HG_PATCH   = 0x00B661E7u; // 29B rule 0x26(4) & 0x27(8) sequence
static constexpr uintptr_t VA_MR_ADD_SQUAD_REG   = 0x00AE03B0u; // 7B: 6A FF 68 38 96 DE 00 (__thiscall, ret 0x28)
static constexpr uintptr_t VA_MR_RULE_VIOLATION  = 0x00A578B0u; // 7B: 6A FF 68 68 4F DE 00 (__thiscall, ret 0x14)
static constexpr uintptr_t VA_MR_EVAL_SQUAD_RULE = 0x00A51080u; // 6B: 64 A1 00 00 00 00 (__thiscall, ret 0xC)
static constexpr uintptr_t VA_MR_GAME_DATE_GLOB  = 0x014EAB34u; // SI_DATE (+4=day_of_year u16, +6=year u16)

using MrRecvTacticsFn   = void    (__thiscall*)(void* mc, void* tb);
using MrCanMoreSubsFn   = uint8_t (__thiscall*)(void* tb);
using MrMakeSubFn       = uint8_t (__thiscall*)(void* self, uint32_t slot_a, uint32_t slot_b);
using MrEurFixRulesFn   = void    (__cdecl*)(uint8_t mode, void* comp, uint16_t year);
using MrUefaHgRulesFn   = void*   (__cdecl*)(uint16_t year);
using MrAddSquadRegFn   = void    (__thiscall*)(void* comp, uint32_t max_sq, uint32_t arg2,
                                                uint32_t arg3, uint32_t arg4, uint32_t arg5,
                                                uint32_t arg6, uint32_t arg7, void* hg_rules,
                                                uint32_t arg9, uint32_t arg10);
using MrRuleViolationFn = uint8_t (__thiscall*)(void* rule, void* arg1, void* arg2,
                                                void* club_or_team, void* arg4, uint32_t arg5);
using MrEvalSquadRuleFn = int32_t (__thiscall*)(void* player, uint32_t rule_type,
                                                void* team, void* arg3);

static MrRecvTacticsFn   g_orig_mr_recv_tactics   = nullptr;
static MrCanMoreSubsFn   g_orig_mr_can_more_subs  = nullptr;
static MrMakeSubFn       g_orig_mr_make_sub       = nullptr;
static MrEurFixRulesFn   g_orig_mr_eur_fix_rules  = nullptr;
static MrUefaHgRulesFn   g_orig_mr_uefa_hg_rules  = nullptr;
static MrAddSquadRegFn   g_orig_mr_add_squad_reg  = nullptr;
static MrRuleViolationFn g_orig_mr_rule_viol      = nullptr;
static MrEvalSquadRuleFn g_orig_mr_eval_squad_rule = nullptr;

static const void*           g_mr_last_fx_ptr            = nullptr;
static uint64_t              g_mr_last_match_key         = 0ull;
static uint8_t               g_mr_ht_sub_ceiling[2]      = { 0u, 0u };
static bool                  g_mr_ht_confirmed_pending[2]= { false, false };
static uint8_t               g_mr_et_brk_sub_ceiling[2]  = { 0u, 0u };
static bool                  g_mr_et_brk_confirmed[2]    = { false, false };
static std::atomic<const void*> g_mr_live_mi_ptr{ nullptr };
static std::atomic<int32_t>  g_mr_live_cur_slice{ 0 };
static std::atomic<int32_t>  g_mr_live_real_minute{ 0 };
static std::atomic<uint32_t> g_mr_live_period_flags{ 0u };
static std::atomic<int32_t>  g_mr_live_mc_state{ 0 };
static std::atomic<bool>     g_mr_live_is_friendly{ false };
static std::atomic<uint8_t>  g_mr_live_max_subs_side[2];
static uint8_t               g_mr_last_committed_subs[2] = { 0u, 0u };
static const void*           g_mr_last_poll_mc           = nullptr;
static int64_t               g_mr_last_poll_qpc          = 0;
static int64_t               g_mr_poll_qpc_freq          = 0;
static std::atomic<uint32_t> g_mr_live_sub_blocks{ 0u };
static std::atomic<uint32_t> g_mr_live_sub_confirms{ 0u };
static std::atomic<uint32_t> g_mr_live_reg_windows{ 0u };
static std::atomic<uint32_t> g_mr_live_hg_blocks{ 0u };
static std::atomic<uint32_t> g_mr_live_hg_eval_calls{ 0u };
static std::atomic<uint32_t> g_mr_live_hg_hgc_hits{ 0u };
static std::atomic<uint32_t> g_mr_live_hg_hgn_hits{ 0u };

// Binary-verified FM 2006 real match minute formula (0x00645514 'minu' & 0x0063C87D):
//   real_minute = floor([mi + 0xC4] * [mi + 0xAB330] * (1.0 / 480.0))
// Note: raw [mi + 0xC8] / 240 over-counts ~1.35x (reports ~61' at HT and ~121' at 90' FT!).
static inline int mr_read_real_minute_veh(const void* mi, int32_t fallback_slice) {
    // Only probe MATCH_INFO +0xAB330 in a live fm2006_2024.exe process (unit tests pass compact mock buffers!).
    if (g_orig_mr_recv_tactics != nullptr && is_plausible_ptr(mi)) {
        const uint8_t* mib = reinterpret_cast<const uint8_t*>(mi);
        int32_t clk = *reinterpret_cast<const int32_t*>(mib + 0xC4u);
        double  scl = *reinterpret_cast<const double*>(mib + 0xAB330u);
        if (clk >= 0 && clk < 2000000 && scl > 0.01 && scl < 1000.0) {
            int m = static_cast<int>(static_cast<double>(clk) * scl * (1.0 / 480.0));
            if (m >= 0 && m <= 140) return m;
        }
    }
    return (fallback_slice > 0) ? (fallback_slice / 240) : 0;
}

// Forward declaration for mr_is_friendly_match_live
static inline uint8_t mr_count_committed_subs_fx(const void* fx, int side);

// Binary-verified at 0x00623F52..0x00623F5C -> 0x00916830 -> 0x008E9110:
//   [tb + 0x1C] is a per-open DEEP COPY of MATCH_FIXTURE (with its own copied FIXTURE_CORE at +0x08!).
//   Comparing raw `fx != g_mr_last_fx_ptr` wiped windows_used=0 on EVERY Tactics screen open & return
//   to pitch, pinning Win permanently at 1/3 on subs #3/#4/#5!
//   Inside FIXTURE_CORE (vt 0x010A1854), [0x08]=COMP*, [0x1C]=Home TEAM*, [0x28]=Away TEAM*,
//   [0x3C]=day_of_year, [0x3E]=year, [0x40]=hour are copied verbatim -> 100% identical across all copies!
static inline uint64_t mr_compute_match_key_pure(uintptr_t comp_p, uintptr_t hteam_p, uintptr_t ateam_p,
                                                 uint16_t doy, uint16_t year, uint8_t hour) {
    uint64_t h = 0xCBF29CE484222325ull;
    auto mix = [&](uint64_t v) { h ^= v; h *= 0x100000001B3ull; };
    mix(static_cast<uint64_t>(comp_p));
    mix(static_cast<uint64_t>(hteam_p));
    mix(static_cast<uint64_t>(ateam_p));
    mix((static_cast<uint64_t>(year) << 24) | (static_cast<uint64_t>(doy) << 8) | static_cast<uint64_t>(hour));
    return h ? h : 1ull;
}

static inline uint64_t mr_compute_match_key_veh(const void* fx) {
    if (!is_plausible_ptr(fx)) return 0ull;
    const uint8_t* fcore = *reinterpret_cast<const uint8_t* const*>(reinterpret_cast<const uint8_t*>(fx) + 0x08u);
    if (is_plausible_ptr(fcore) && *reinterpret_cast<const uintptr_t*>(fcore) == 0x010A1854u) {
        uintptr_t cp = reinterpret_cast<uintptr_t>(*reinterpret_cast<const void* const*>(fcore + 0x08u));
        uintptr_t hp = reinterpret_cast<uintptr_t>(*reinterpret_cast<const void* const*>(fcore + 0x1Cu));
        uintptr_t ap = reinterpret_cast<uintptr_t>(*reinterpret_cast<const void* const*>(fcore + 0x28u));
        uint16_t doy = *reinterpret_cast<const uint16_t*>(fcore + 0x3Cu);
        uint16_t yr  = *reinterpret_cast<const uint16_t*>(fcore + 0x3Eu);
        uint8_t  hr  = fcore[0x40u];
        if (hp != 0u && ap != 0u) {
            return mr_compute_match_key_pure(cp, hp, ap, doy, yr, hr);
        }
    }
    return static_cast<uint64_t>(reinterpret_cast<uintptr_t>(fx));
}

// Full cross-save / database-clear reset: guarantees Save A's match clock, flags,
// MATCH_INFO* pointer, and HT ceilings can NEVER leak into Save B!
static inline void mr_reset_all_live_match_state() {
    g_mr_last_match_key          = 0ull;
    g_mr_last_fx_ptr             = nullptr;
    g_mr_live_match_subs.reset_kickoff();
    g_mr_last_committed_subs[0]  = 0u;
    g_mr_last_committed_subs[1]  = 0u;
    g_mr_ht_sub_ceiling[0]       = 0u;
    g_mr_ht_sub_ceiling[1]       = 0u;
    g_mr_ht_confirmed_pending[0] = false;
    g_mr_ht_confirmed_pending[1] = false;
    g_mr_et_brk_sub_ceiling[0]   = 0u;
    g_mr_et_brk_sub_ceiling[1]   = 0u;
    g_mr_et_brk_confirmed[0]     = false;
    g_mr_et_brk_confirmed[1]     = false;
    g_mr_live_mi_ptr.store(nullptr, std::memory_order_release);
    g_mr_live_cur_slice.store(0, std::memory_order_release);
    g_mr_live_real_minute.store(0, std::memory_order_release);
    g_mr_live_period_flags.store(0u, std::memory_order_release);
    g_mr_live_mc_state.store(0, std::memory_order_release);
    g_mr_live_is_friendly.store(false, std::memory_order_release);
    g_mr_live_max_subs_side[0].store(0u, std::memory_order_relaxed);
    g_mr_live_max_subs_side[1].store(0u, std::memory_order_relaxed);
    g_mr_last_poll_mc            = nullptr;
    g_mr_last_poll_qpc           = 0;
}

static inline bool mr_is_same_or_new_match_reset(const void* fx, bool is_fr_init) {
    uint64_t mkey = mr_compute_match_key_veh(fx);
    if (mkey == 0ull || mkey == g_mr_last_match_key) return false;
    g_mr_last_match_key          = mkey;
    g_mr_last_fx_ptr             = fx;
    g_mr_live_match_subs.reset_kickoff();
    g_mr_last_committed_subs[0]  = 0u;
    g_mr_last_committed_subs[1]  = 0u;
    g_mr_ht_sub_ceiling[0]       = 0u;
    g_mr_ht_sub_ceiling[1]       = 0u;
    g_mr_ht_confirmed_pending[0] = false;
    g_mr_ht_confirmed_pending[1] = false;
    g_mr_et_brk_sub_ceiling[0]   = 0u;
    g_mr_et_brk_sub_ceiling[1]   = 0u;
    g_mr_et_brk_confirmed[0]     = false;
    g_mr_et_brk_confirmed[1]     = false;
    g_mr_live_mi_ptr.store(nullptr, std::memory_order_release);
    g_mr_live_cur_slice.store(0, std::memory_order_release);
    g_mr_live_real_minute.store(0, std::memory_order_release);
    g_mr_live_period_flags.store(0u, std::memory_order_release);
    g_mr_live_mc_state.store(0, std::memory_order_release);
    g_mr_live_is_friendly.store(is_fr_init, std::memory_order_release);
    return true;
}

// Unified Friendly / Friendly-Cup detector (covers comp == NULL, COMP+0x73 == 4, >6 total subs,
// and sticky same-match friendly state!).
// Binary-verified (0x00A8C202 / 0x00A8C229 / 0x006234CC / 0x00623F9C):
//   * COMP+0x70 is int16_t reputation (1..20) — NEVER read +0x70 as comp_type!
//   * COMP+0x73 is uint8_t comp_type (0=Domestic League, 1=Cup, 4=Friendly)!
//   * [tb+0x27] is REMAINING subs allowed, NOT total -> total_allowed = committed + tb[0x27]!
static inline bool mr_is_friendly_match_live(const void* fx, const void* tb, const void** out_comp = nullptr) {
    if (out_comp) *out_comp = nullptr;
    bool friendly = false;
    uint64_t mkey = 0ull;
    if (is_plausible_ptr(fx)) {
        mkey = mr_compute_match_key_veh(fx);
        const uint8_t* fcore = *reinterpret_cast<const uint8_t* const*>(reinterpret_cast<const uint8_t*>(fx) + 0x08u);
        if (is_plausible_ptr(fcore) && *reinterpret_cast<const uintptr_t*>(fcore) == 0x010A1854u) {
            const uint8_t* comp = *reinterpret_cast<const uint8_t* const*>(fcore + 0x08u);
            if (out_comp) *out_comp = comp;
            if (!is_plausible_ptr(comp)) {
                friendly = true; // Standalone club/national Friendly (comp == NULL!)
            } else if (comp[0x73u] == 4u) {
                friendly = true; // Official FM 2006 Friendly competition type (COMP+0x73 == 4)
            }
        }
    }
    if (!friendly && is_plausible_ptr(tb)) {
        const uint8_t* tbb = reinterpret_cast<const uint8_t*>(tb);
        uint8_t rem = tbb[0x27u];
        int side = static_cast<int>(static_cast<int8_t>(tbb[0x14u]));
        uint8_t committed = (is_plausible_ptr(fx) && side >= 0 && side <= 1) ? mr_count_committed_subs_fx(fx, side) : 0u;
        uint32_t total_allowed = static_cast<uint32_t>(committed) + static_cast<uint32_t>(rem);
        // Official competitive matches NEVER exceed 6 total subs (3, 5, or 6 with ET bonus);
        // Friendlies / Friendly Cups with 7..12 total subs stay friendly even after 6 subs drop rem to <= 6!
        if ((rem > 6u && rem <= 20u) || (total_allowed > 6u && total_allowed <= 20u)) {
            friendly = true;
        }
    }
    // State of the live session. Background matches run on other threads and must not look at it.
    if (!friendly && mkey != 0ull && GetCurrentThreadId() == g_main_tid && mkey == g_mr_last_match_key &&
        g_mr_live_is_friendly.load(std::memory_order_acquire)) {
        friendly = true;
    }
    return friendly;
}

// Binary-verified MATCH_INFO+0xA0C (0x008EE0B0) period-flag classifiers:
//   Bit 4 (0x10) = Regular Time; Bit 5 (0x20) = Extra Time;
//   Bit 6 (0x40) = First Half (1=1H/ET1, 0=2H/ET2); Bit 0 (0x01) = Pause (KO/HT).
static inline bool mr_flags_is_official_ht_pure(uint32_t mi_flags) {
    return ((mi_flags & 0x10u) != 0u && (mi_flags & 0x51u) == 0x11u);
}
static inline bool mr_flags_is_official_1h_pure(uint32_t mi_flags) {
    uint32_t rb = (mi_flags & 0x51u);
    return ((mi_flags & 0x10u) != 0u && (rb == 0x50u || rb == 0x51u));
}
static inline bool mr_flags_is_official_2h_pure(uint32_t mi_flags) {
    return ((mi_flags & 0x10u) != 0u && (mi_flags & 0x51u) == 0x10u);
}
static inline bool mr_flags_is_official_et_pre_break_pure(uint32_t mi_flags) {
    // 0x008EE0B0 == 4 (0x00220261): 90'->91' Pre-ET break (before ET1 kickoff)
    return ((mi_flags & 0x20u) != 0u && (mi_flags & 0x61u) == 0x61u);
}
static inline bool mr_flags_is_official_et_ht_pure(uint32_t mi_flags) {
    // 0x008EE0B0 == 5 (0x002202A1): 105' ET Half-Time pause (0x008FBD06)
    return ((mi_flags & 0x20u) != 0u && (mi_flags & 0x61u) == 0x21u);
}
static inline bool mr_flags_is_official_et1_play_pure(uint32_t mi_flags) {
    // 0x008EE0B0 == 6 (0x00220260): ET 1st Half IN PLAY (91'..105+X')
    return ((mi_flags & 0x20u) != 0u && (mi_flags & 0x61u) == 0x60u);
}
static inline bool mr_flags_is_official_et2_play_pure(uint32_t mi_flags) {
    // 0x008EE0B0 == 7 (0x002202A0): ET 2nd Half IN PLAY (106'..120+X')
    return ((mi_flags & 0x20u) != 0u && (mi_flags & 0x61u) == 0x20u);
}

// Pure Extra-Time native bonus-sub switch resolver for 0x008FF8FB (MATCH_INFO+0x44 sub_rule):
// Returns 0..3 for FM 2006's native jump table at 0x00900208 (0 -> 0x008FFDB6: +1 sub to Home & Away tts+0xF78!).
static inline int32_t mr_eval_et_sub_rule_switch_pure(int8_t sub_rule, bool mr_5in3_active,
                                                      bool et_bonus_sub, bool is_friendly) {
    int32_t idx = static_cast<int32_t>(sub_rule) - 11;
    if (idx >= 0 && idx <= 3) return idx; // Already grants native ET bonus sub
    if (mr_5in3_active && et_bonus_sub && !is_friendly) return 0; // Native 0x008FFDB6 (+1 sub to both teams!)
    return idx;
}

// Pure Extra-Time Free Break Classifier (90'->91' Pre-ET break 0x220261 & 105' ET Half-Time 0x2202A1):
// Returns TRUE ONLY during Pre-ET break (before live ET1 >=91' play) or 105' ET Half-Time (before live ET2 >=106' play),
// or when executing a sub staged during those breaks right across the 90'->91' / 105'->106' kickoff boundary!
// Strictly FALSE for live ET1 play (91'..105+X') and live ET2 play (106'..120+X')!
static inline bool mr_is_free_et_break_window_pure(uint32_t mi_flags, int real_min,
                                                   bool live_et1_91_tick_seen,
                                                   bool live_et2_106_tick_seen,
                                                   bool et_break_ceiling_active) {
    if ((mi_flags & 0x20u) == 0u) return false;
    // 1. Sub staged during 90'->91' or 105' break executing right on ET kickoff (90..92' or 105..107')
    if (et_break_ceiling_active && ((real_min >= 89 && real_min <= 92) || (real_min >= 104 && real_min <= 107))) {
        return true;
    }
    // 2. Official Pre-ET break (0x00220261, state 4) before live ET1 >=91' play starts (incl. after 90+X'!)
    if (mr_flags_is_official_et_pre_break_pure(mi_flags) && !live_et1_91_tick_seen &&
        (real_min == 0 || (real_min >= 89 && real_min <= 97))) {
        return true;
    }
    // 3. Exact 90:00 Pre-ET -> ET1 kickoff commit (0x00220260 at real_min==90 before 91'+)
    if (mr_flags_is_official_et1_play_pure(mi_flags) && real_min == 90 && !live_et1_91_tick_seen) {
        return true;
    }
    // 4. Official 105' ET Half-Time pause (0x002202A1, state 5) before live ET2 >=106' play starts (incl. after 105+X'!)
    if (mr_flags_is_official_et_ht_pure(mi_flags) && !live_et2_106_tick_seen &&
        (real_min == 0 || (real_min >= 104 && real_min <= 112))) {
        return true;
    }
    // 5. Exact 105:00 ET-HT -> ET2 kickoff commit (0x002202A0 at real_min==105 before 106'+)
    if (mr_flags_is_official_et2_play_pure(mi_flags) && real_min == 105 && !live_et2_106_tick_seen) {
        return true;
    }
    return false;
}

// Latch live_2h_46_tick_seen ONLY when genuine 2nd-half (or ET) live play has reached >=46'!
// NEVER poison on 1st-half stoppage time 45+1'/45+2' (0x220250) or official HT pause (0x220291 / mc_state==3)!
static inline bool mr_should_latch_2h_46_tick_pure(uint32_t mi_flags, int real_min,
                                                   bool mc_is_ht_pause = false) {
    if (mc_is_ht_pause) return false;
    if (mr_flags_is_official_1h_pure(mi_flags) || mr_flags_is_official_ht_pure(mi_flags)) return false;
    if (mr_flags_is_official_2h_pure(mi_flags) && real_min >= 46) return true;
    if ((mi_flags & 0x20u) != 0u && real_min >= 90) return true;
    if (mi_flags == 0u && real_min >= 46) return true;
    return false;
}

// Pure decoder matching FM 2006's binary-verified 0x008EE0B0 + 0x008EE100 (MATCH_INFO + 0xA0C flags):
//   Native 0x008EE0B0 enum:
//     (fl & 0x51) == 0x51 (0x220251) -> 0 = Kick Off (1H)
//     (fl & 0x51) == 0x11 (0x220291) -> 1 = Half Time (FREE window when !second_half_reached, incl. after 45+X'!)
//     (fl & 0x51) == 0x50 (0x220250) -> 2 = First Half IN PLAY (1H — incl. 45+1'/45+2' stoppage time! NEVER latches 2H!)
//     (fl & 0x51) == 0x10 (0x220290) -> 3 = Second Half IN PLAY (2H — latches second_half_reached at >=46'!)
//   Once second_half_reached == true (or minute >= 53), Halftime can NEVER trigger again!
static inline MatchSubPeriod mr_decode_period_pure(uint32_t mi_flags, int32_t cur_slice,
                                                   bool second_half_reached = false) {
    int minute = (cur_slice > 0) ? (cur_slice / 240) : 0;
    bool official_1h = mr_flags_is_official_1h_pure(mi_flags);
    bool official_ht = mr_flags_is_official_ht_pure(mi_flags);
    bool in_second_half = second_half_reached || (!official_1h && !official_ht && minute >= 46);
    if (mi_flags != 0u) {
        if ((mi_flags & 0x10u) != 0u) {
            uint32_t reg_bits = (mi_flags & 0x51u);
            if (reg_bits == 0x11u) {
                // Native 0x008EE0B0 == 1 (Half Time, e.g. 0x220291).
                // Allow real_min 44..52 for 1st-half added time (45+1'..45+7') prior to 2H kickoff;
                // reject >=53' (stale flag in 2H) or second_half_reached!
                if (!second_half_reached && (cur_slice == 0 || (minute >= 44 && minute <= 52))) {
                    return MR_PERIOD_HALFTIME;
                }
                return (second_half_reached || minute >= 53) ? MR_PERIOD_SECOND_HALF : MR_PERIOD_FIRST_HALF;
            }
            if (reg_bits == 0x10u) {
                // Native 0x008EE0B0 == 3 (Second Half IN PLAY, e.g. 0x220290)
                return MR_PERIOD_SECOND_HALF;
            }
            if (reg_bits == 0x50u || reg_bits == 0x51u) {
                // Native 0x008EE0B0 == 2 (First Half IN PLAY, 0x220250 — incl. 45+1'/45+2'!) or 0 (Kick Off, 0x220251)
                return (second_half_reached || minute >= 48) ? MR_PERIOD_SECOND_HALF : MR_PERIOD_FIRST_HALF;
            }
        }
        if ((mi_flags & 0x20u) != 0u) {
            if (cur_slice == 0 || cur_slice >= 89 * 240) return MR_PERIOD_EXTRA_TIME;
        }
        if ((mi_flags & 0x20000u) != 0u && cur_slice >= 90 * 240) {
            return MR_PERIOD_EXTRA_TIME;
        }
    }
    if (minute >= 95) return MR_PERIOD_EXTRA_TIME;
    if (!in_second_half && minute == 45) return MR_PERIOD_HALFTIME;
    if (in_second_half || minute > 45)   return MR_PERIOD_SECOND_HALF;
    return MR_PERIOD_FIRST_HALF;
}

static inline bool mr_flags_indicate_second_half_pure(uint32_t mi_flags, int real_min) {
    // 1st-half in-play (0x50, incl. 45+1'/45+2' added time!) & official HT pause (0x11) NEVER mean 2nd half!
    if (mr_flags_is_official_1h_pure(mi_flags) || mr_flags_is_official_ht_pure(mi_flags)) return false;
    if (real_min >= 46) return true;
    // At real_min == 45, FM 2006 flips mi_flags from 0x220291 (HT) -> 0x220290 (2H)
    // right as Halftime Team Talk / "Return to match? Yes" confirms Halftime substitutions at 45:00 kickoff.
    // Do NOT prematurely latch second_half_reached at real_min == 45!
    if (mr_flags_is_official_2h_pure(mi_flags) && real_min != 45) return true;
    if ((mi_flags & 0x20u) != 0u && (real_min == 0 || real_min >= 90)) return true; // Extra Time
    return false;
}

// Pure Halftime Free-Window Classifier (handles 45+X' added time, "Return to match? Yes" on Player Ratings,
// 45:00 HT->2H kickoff commit, and strict paid windows for 1H 45+1' stoppage & all >=46' new 2H subs):
static inline bool mr_is_free_halftime_window_pure(uint32_t mi_flags, int real_min,
                                                   bool live_2h_46_tick_seen,
                                                   bool ht_ceiling_active,
                                                   bool mc_is_ht_pause = false) {
    // 1. Sub staged during Half Time pause: stays FREE across the HT -> 2H kickoff commit/execution
    //    (including "Return to match? Yes" when real_min is 45..47 after 45+X' added time!).
    if (ht_ceiling_active && real_min <= 47 && !mr_flags_is_official_1h_pure(mi_flags)) {
        return true;
    }
    // 2. Once a genuine live 2nd-half >=46' play tick has occurred, NO new free HT window is allowed!
    if (live_2h_46_tick_seen) return false;

    // 3. Explicit native Half-Time pause (MATCH_CONTROLLER +0x10 == 3, not 1H in-play)
    if (mc_is_ht_pause && !mr_flags_is_official_1h_pure(mi_flags) &&
        (real_min == 0 || (real_min >= 44 && real_min <= 52))) {
        return true;
    }

    uint32_t reg_bits = (mi_flags & 0x51u);
    if ((mi_flags & 0x10u) != 0u) {
        if (reg_bits == 0x11u && (real_min == 0 || (real_min >= 44 && real_min <= 52))) {
            return true; // Official HT pause (including right after 45+1'..45+7' 1H added time!)
        }
        if (reg_bits == 0x10u && real_min == 45) {
            return true; // Exact 45:00 HT->2H kickoff commit!
        }
        return false; // 0x50 = 1st-half in-play (incl. 45+1' stoppage!) OR 0x10 at >=46' -> PAID window!
    }
    if (mi_flags == 0u && real_min == 45) return true;
    return false;
}

static inline const char* mr_period_name(MatchSubPeriod p) {
    switch (p) {
        case MR_PERIOD_FIRST_HALF:  return "1H";
        case MR_PERIOD_HALFTIME:    return "HT";
        case MR_PERIOD_SECOND_HALF: return "2H";
        case MR_PERIOD_EXTRA_TIME:  return "ET";
        case MR_PERIOD_ET_BREAK:    return "ET_BRK";
        default:                    return "??";
    }
}

// Count pending substitutions currently staged in MATCH_TACTICS (+0x58 + 0x5B0 = +0x608, 11 entries, stride 12)
static inline int mr_count_pending_subs_tb(const void* tb) {
    if (!is_plausible_ptr(tb)) return 0;
    const uint8_t* p = reinterpret_cast<const uint8_t*>(tb) + 0x608;
    int cnt = 0;
    for (int i = 0; i < 11; ++i) {
        int8_t s_in  = static_cast<int8_t>(p[0]);
        int8_t s_out = static_cast<int8_t>(p[1]);
        if (s_in >= 0 && s_out >= 0) ++cnt;
        p += 12;
    }
    return cnt;
}

// Clear all pending substitutions in MATCH_TACTICS (+0x608) when a 4th-window Confirm is blocked
static inline void mr_clear_pending_subs_tb(void* tb) {
    if (!is_plausible_ptr(tb)) return;
    uint8_t* p = reinterpret_cast<uint8_t*>(tb) + 0x608;
    for (int i = 0; i < 11; ++i) {
        p[0] = 0xFFu;
        p[1] = 0xFFu;
        p += 12;
    }
}

// Count already-committed subs on pitch directly from MATCH_FIXTURE (+0xB80/+0xC70 -> +0xCC -> +0x22)
static inline uint8_t mr_count_committed_subs_fx(const void* fx, int side) {
    if (!is_plausible_ptr(fx) || side < 0 || side > 1) return 0u;
    const uint8_t* ts = reinterpret_cast<const uint8_t*>(fx) + (side == 0 ? 0xB80u : 0xC70u);
    uint8_t npl = ts[0x0C];
    if (npl > 23u) npl = 23u;
    const uint8_t* mps_arr = *reinterpret_cast<const uint8_t* const*>(ts + 0xCC);
    if (!is_plausible_ptr(mps_arr)) return 0u;
    uint8_t cnt = 0u;
    for (uint8_t i = 0; i < npl; ++i) {
        if (mps_arr[static_cast<size_t>(i) * 0x50u + 0x22u] != 0u) ++cnt;
    }
    return cnt;
}

// Unified reconciliation of executed subs on pitch from authoritative MATCH_PLAYER_STATS (+0x22).
// NEVER swallows a sub window when called from mr_sync_fx_and_period in Only Commentary / Key Highlights!
static inline void mr_reconcile_committed_subs_live(const void* fx, int side,
                                                    MatchSubPeriod per, int real_min, int32_t csl,
                                                    bool friendly_now) {
    if (!is_plausible_ptr(fx) || side < 0 || side > 1) return;
    uint8_t committed = mr_count_committed_subs_fx(fx, side);
    if (committed <= g_mr_last_committed_subs[side] && committed <= g_mr_live_match_subs.subs_used[side]) {
        return;
    }
    uint8_t prev_com = g_mr_last_committed_subs[side];
    uint8_t delta = (committed > prev_com) ? static_cast<uint8_t>(committed - prev_com) : 0u;
    if (committed > g_mr_last_committed_subs[side]) {
        g_mr_last_committed_subs[side] = committed;
        // v0.4.1.6 Fix: Once confirmed subs actually execute on the pitch, close the stoppage
        // batch immediately so ANY subsequent live-play Confirm ALWAYS opens a fresh window!
        g_mr_live_match_subs.last_batch_slice[side] = -1;
    }
    if (committed > 6u) {
        friendly_now = true;
        g_mr_live_is_friendly.store(true, std::memory_order_release);
    }
    if (committed > g_mr_live_match_subs.subs_used[side]) {
        int32_t stop_key = mr_compute_stoppage_key_pure(per, real_min, csl);
        uint32_t live_fl = g_mr_live_period_flags.load(std::memory_order_acquire);
        bool mc_ht_pause = (g_mr_live_mc_state.load(std::memory_order_acquire) == 3);
        bool ht_staged_exec = (g_mr_ht_sub_ceiling[side] > 0u && committed <= g_mr_ht_sub_ceiling[side] && real_min <= 47);
        bool et_brk_staged  = (g_mr_et_brk_sub_ceiling[side] > 0u && committed <= g_mr_et_brk_sub_ceiling[side] &&
                               ((real_min >= 89 && real_min <= 92) || (real_min >= 104 && real_min <= 107)));
        bool ht_45_free = mr_is_free_halftime_window_pure(live_fl, real_min,
                                                          g_mr_live_match_subs.live_2h_46_tick_seen,
                                                          ht_staged_exec, mc_ht_pause);
        bool et_brk_free = mr_is_free_et_break_window_pure(live_fl, real_min,
                                                           g_mr_live_match_subs.live_et1_91_tick_seen,
                                                           g_mr_live_match_subs.live_et2_106_tick_seen,
                                                           et_brk_staged);
        bool free_ht = ((mr_is_free_break_period_pure(per) || ht_staged_exec || ht_45_free || et_brk_staged || et_brk_free)
                        && g_mr_cfg.halftime_free_window);
        if (ht_staged_exec && committed >= g_mr_ht_sub_ceiling[side]) {
            g_mr_ht_sub_ceiling[side]       = 0u;
            g_mr_ht_confirmed_pending[side] = false;
        }
        if (et_brk_staged && committed >= g_mr_et_brk_sub_ceiling[side]) {
            g_mr_et_brk_sub_ceiling[side] = 0u;
            g_mr_et_brk_confirmed[side]   = false;
        }
        if (free_ht) {
            g_mr_live_match_subs.last_batch_slice[side] = -1;
        } else if (!friendly_now && g_mr_live_match_subs.last_batch_slice[side] != stop_key) {
            int max_w = g_mr_live_match_subs.max_windows_now(g_mr_cfg, mr_is_et_period_pure(per));
            if (static_cast<int>(g_mr_live_match_subs.windows_used[side]) < max_w) {
                g_mr_live_match_subs.windows_used[side]++;
            }
            g_mr_live_match_subs.last_batch_slice[side] = stop_key;
        }
        g_mr_live_match_subs.subs_used[side] = committed;
        if (g_mr_cfg.log_events && delta > 0u) {
            int lim_s = friendly_now
                ? static_cast<int>(g_mr_live_max_subs_side[side].load(std::memory_order_relaxed))
                : g_mr_live_match_subs.max_subs_now(g_mr_cfg, mr_is_et_period_pure(per));
            log_newgame_diag("MATCH_RULES_5IN3_EXEC: side=%d +%u min=%d' period=%s friendly=%d subs=%u/%d win=%u/%d",
                             side, static_cast<unsigned>(delta), real_min, mr_period_name(per),
                             friendly_now ? 1 : 0,
                             static_cast<unsigned>(g_mr_live_match_subs.subs_used[side]), lim_s,
                             static_cast<unsigned>(g_mr_live_match_subs.windows_used[side]),
                             g_mr_live_match_subs.max_windows_now(g_mr_cfg, mr_is_et_period_pure(per)));
        }
    }
    if (real_min >= 48 && g_mr_live_match_subs.live_2h_46_tick_seen) {
        g_mr_ht_sub_ceiling[side]       = 0u;
        g_mr_ht_confirmed_pending[side] = false;
    }
    if ((real_min >= 93 && real_min <= 103 && g_mr_live_match_subs.live_et1_91_tick_seen) ||
        (real_min >= 108 && g_mr_live_match_subs.live_et2_106_tick_seen)) {
        g_mr_et_brk_sub_ceiling[side] = 0u;
        g_mr_et_brk_confirmed[side]   = false;
    }
}

// Called from hd2d_read_snapshot_inner (2D Pitch) AND mr_poll_mc_tick_throttled (ALL match screens:
// Player Ratings / Overview / Commentary / Pitch — under VEH!) to keep real MATCH_INFO* slice/period
// and committed subs 100% synchronized regardless of which match screen the user is viewing!
static inline void mr_on_live_match_tick_veh_ex(const void* mi, const void* fx, int32_t mc_state) {
    if (!is_plausible_ptr(mi) || !is_plausible_ptr(fx)) return;
    const uint8_t* mib = reinterpret_cast<const uint8_t*>(mi);
    int32_t csl = *reinterpret_cast<const int32_t*>(mib + 0xC8);
    uint32_t fl = *reinterpret_cast<const uint32_t*>(mib + 0xA0C);
    if (csl < 0 || csl > 200000) csl = 0;
    int real_min = mr_read_real_minute_veh(mi, csl);
    if (real_min <= 0) {
        int16_t fmin = *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(fx) + 0x82);
        if (fmin > 0 && fmin <= 140) real_min = static_cast<int>(fmin);
    }
    bool is_fr = mr_is_friendly_match_live(fx, nullptr);
    uint8_t mi_max_subs[2] = { 0u, 0u };
    // Binary-verified at 0x00623F8F..0x00623F9C: [mi + side*4 + 0xA0] -> [+0x524] -> [+0xF78] = REMAINING subs allowed!
    // Total allowed subs for match = committed_subs_fx(side) + remaining_subs!
    if (g_orig_mr_recv_tactics != nullptr) {
        for (int s = 0; s < 2; ++s) {
            const uint8_t* mt = *reinterpret_cast<const uint8_t* const*>(mib + 0xA0u + static_cast<size_t>(s) * 4u);
            if (is_plausible_ptr(mt)) {
                const uint8_t* tts = *reinterpret_cast<const uint8_t* const*>(mt + 0x524u);
                if (is_plausible_ptr(tts)) {
                    uint8_t rem_s = tts[0xF78u];
                    uint8_t com_s = mr_count_committed_subs_fx(fx, s);
                    uint32_t tot_s = static_cast<uint32_t>(com_s) + static_cast<uint32_t>(rem_s);
                    if (tot_s >= 3u && tot_s <= 12u) {
                        mi_max_subs[s] = static_cast<uint8_t>(tot_s);
                        if (tot_s > 6u) is_fr = true;
                    }
                }
            }
        }
    }

    // IMPORTANT: detect & reset for a NEW match FIRST before publishing fresh mi/csl/real_min/fl!
    if (mr_is_same_or_new_match_reset(fx, is_fr)) {
        uint8_t m0 = mi_max_subs[0] ? mi_max_subs[0] : static_cast<uint8_t>(is_fr ? 12 : g_mr_cfg.max_subs_regular);
        uint8_t m1 = mi_max_subs[1] ? mi_max_subs[1] : static_cast<uint8_t>(is_fr ? 12 : g_mr_cfg.max_subs_regular);
        g_mr_live_max_subs_side[0].store(m0, std::memory_order_relaxed);
        g_mr_live_max_subs_side[1].store(m1, std::memory_order_relaxed);
    } else {
        if (is_fr) g_mr_live_is_friendly.store(true, std::memory_order_release);
        if (mi_max_subs[0]) g_mr_live_max_subs_side[0].store(mi_max_subs[0], std::memory_order_relaxed);
        if (mi_max_subs[1]) g_mr_live_max_subs_side[1].store(mi_max_subs[1], std::memory_order_relaxed);
    }

    g_mr_live_mi_ptr.store(mi, std::memory_order_release);
    g_mr_live_cur_slice.store(csl, std::memory_order_release);
    g_mr_live_real_minute.store(real_min, std::memory_order_release);
    g_mr_live_period_flags.store(fl, std::memory_order_release);
    if (mc_state >= 0) {
        g_mr_live_mc_state.store(mc_state, std::memory_order_release);
    }

    int32_t eff_mc_state = (mc_state >= 0) ? mc_state : g_mr_live_mc_state.load(std::memory_order_acquire);
    bool mc_ht_pause = (eff_mc_state == 3 && !mr_flags_is_official_1h_pure(fl) &&
                        !g_mr_live_match_subs.live_2h_46_tick_seen && real_min >= 44 && real_min <= 52);

    if (mr_should_latch_2h_46_tick_pure(fl, real_min, mc_ht_pause)) {
        g_mr_live_match_subs.live_2h_46_tick_seen = true;
    }
    if (mr_flags_is_official_et1_play_pure(fl) && real_min >= 91 && eff_mc_state != 3) {
        g_mr_live_match_subs.live_et1_91_tick_seen = true;
    }
    if (mr_flags_is_official_et2_play_pure(fl) && real_min >= 106 && eff_mc_state != 3) {
        g_mr_live_match_subs.live_et1_91_tick_seen  = true;
        g_mr_live_match_subs.live_et2_106_tick_seen = true;
    }
    if (mr_flags_indicate_second_half_pure(fl, real_min)) {
        g_mr_live_match_subs.second_half_reached = true;
    }
    // If live 2nd-half or ET play started and the user cancelled any unconfirmed break drag, drop stale ceiling!
    if (g_mr_live_match_subs.live_2h_46_tick_seen && eff_mc_state == 4 && real_min >= 46) {
        for (int s = 0; s < 2; ++s) {
            if (!g_mr_ht_confirmed_pending[s]) g_mr_ht_sub_ceiling[s] = 0u;
        }
    }
    if (eff_mc_state == 4 &&
        ((g_mr_live_match_subs.live_et1_91_tick_seen && real_min >= 91 && real_min <= 103) ||
         (g_mr_live_match_subs.live_et2_106_tick_seen && real_min >= 106))) {
        for (int s = 0; s < 2; ++s) {
            if (!g_mr_et_brk_confirmed[s]) g_mr_et_brk_sub_ceiling[s] = 0u;
        }
    }

    MatchSubPeriod per = mr_decode_period_pure(fl, real_min * 240, g_mr_live_match_subs.second_half_reached);
    if (mr_flags_is_official_1h_pure(fl) && !g_mr_live_match_subs.second_half_reached) {
        per = MR_PERIOD_FIRST_HALF;
    }
    if (mr_is_free_halftime_window_pure(fl, real_min, g_mr_live_match_subs.live_2h_46_tick_seen, false, mc_ht_pause)) {
        per = MR_PERIOD_HALFTIME;
    }
    if (mr_is_free_et_break_window_pure(fl, real_min,
                                        g_mr_live_match_subs.live_et1_91_tick_seen,
                                        g_mr_live_match_subs.live_et2_106_tick_seen, false)) {
        per = MR_PERIOD_ET_BREAK;
    }
    // Strictly require actual Extra Time flag (0x20) or post-90' non-regular period — NEVER show Win Y/4 in 1st/2nd half!
    if ((fl & 0x20u) != 0u && real_min >= 89) {
        g_mr_live_match_subs.et_reached = true;
    } else if (real_min < 90 || (fl & 0x10u) != 0u) {
        g_mr_live_match_subs.et_reached = false;
    }

    // Track executed subs on pitch from authoritative MATCH_PLAYER_STATS (+0x22)
    bool friendly_now = g_mr_live_is_friendly.load(std::memory_order_acquire);
    for (int side = 0; side < 2; ++side) {
        mr_reconcile_committed_subs_live(fx, side, per, real_min, csl, friendly_now);
    }
}

static inline void mr_on_live_match_tick_veh(const void* mi, const void* fx) {
    mr_on_live_match_tick_veh_ex(mi, fx, -1);
}

static void __cdecl mr_poll_mc_tick_inner(void* raw) {
    const uint8_t* mcb = reinterpret_cast<const uint8_t*>(raw);
    if (!is_plausible_ptr(mcb)) return;
    int32_t mc_state = *reinterpret_cast<const int32_t*>(mcb + 0x10u);
    const uint8_t* mi = *reinterpret_cast<const uint8_t* const*>(mcb + 0x38u);
    if (!is_plausible_ptr(mi)) return;
    const void* fx = *reinterpret_cast<const void* const*>(mi + 0xA8u);
    if (!is_plausible_ptr(fx)) return;
    mr_on_live_match_tick_veh_ex(mi, fx, mc_state);
}

// Lightweight (~10 Hz) match-screen-independent sync called from MATCH_CONTROLLER::tick (0x0064A0F0):
// keeps 5-in-3 subs, Half-Time pause detection, and committed subs 100% live even when the 2D Pitch
// is hidden (Player Ratings, Match Stats, Overview, Only Commentary)!
static inline void mr_poll_mc_tick_throttled(void* mc) {
    if (!g_mr_cfg.enabled || !g_mr_cfg.five_subs_three_windows || !is_plausible_ptr(mc)) return;
    if (g_mr_poll_qpc_freq <= 0) {
        LARGE_INTEGER fq{};
        QueryPerformanceFrequency(&fq);
        g_mr_poll_qpc_freq = (fq.QuadPart > 0) ? fq.QuadPart : 10000000LL;
    }
    LARGE_INTEGER now{};
    QueryPerformanceCounter(&now);
    bool new_mc = (mc != g_mr_last_poll_mc || g_mr_live_mi_ptr.load(std::memory_order_acquire) == nullptr);
    if (!new_mc && g_mr_last_poll_qpc > 0) {
        double el_ms = static_cast<double>(now.QuadPart - g_mr_last_poll_qpc) * 1000.0 /
                       static_cast<double>(g_mr_poll_qpc_freq);
        if (el_ms >= 0.0 && el_ms < 100.0) return;
    }
    g_mr_last_poll_mc  = mc;
    g_mr_last_poll_qpc = now.QuadPart;
    run_guarded_call(&mr_poll_mc_tick_inner, mc);
}

// Read-only HUD helper for MatchAnalytics left sidebar ("Subs: 2/5 | Win: 1/3")
static inline void mr_get_live_sub_hud(int side, int* out_subs, int* out_max_subs,
                                       int* out_win, int* out_max_win) {
    if (side < 0 || side > 1) side = 0;
    bool in_et = g_mr_live_match_subs.et_reached;
    bool is_fr = g_mr_live_is_friendly.load(std::memory_order_acquire);
    int max_s  = g_mr_live_match_subs.max_subs_now(g_mr_cfg, in_et);
    int eng_s  = static_cast<int>(g_mr_live_max_subs_side[side].load(std::memory_order_relaxed));
    if (is_fr && eng_s >= 6 && eng_s <= 12) max_s = eng_s;
    else if (eng_s >= 3 && eng_s <= 6 && eng_s < max_s) max_s = eng_s;
    if (out_subs)     *out_subs     = static_cast<int>(g_mr_live_match_subs.subs_used[side]);
    if (out_max_subs) *out_max_subs = max_s;
    if (out_win)      *out_win      = static_cast<int>(g_mr_live_match_subs.windows_used[side]);
    if (out_max_win)  *out_max_win  = is_fr ? 0 : g_mr_live_match_subs.max_windows_now(g_mr_cfg, in_et);
}

// Helper to ensure match state tracks current MATCH_FIXTURE* without EVER resetting mid-match!
// Always refreshes live minute/period from MATCH_INFO or MATCH_FIXTURE+0x82 and reconciles any
// newly committed subs WITHOUT swallowing sub windows!
static inline void mr_sync_fx_and_period(const void* fx, int side,
                                         int32_t* out_slice, MatchSubPeriod* out_period,
                                         int* out_real_min = nullptr) {
    if (is_plausible_ptr(fx)) {
        mr_is_same_or_new_match_reset(fx, mr_is_friendly_match_live(fx, nullptr));
    }
    // Always re-read live MATCH_INFO* directly when available (and verified against current match key!)
    const void* mi = g_mr_live_mi_ptr.load(std::memory_order_acquire);
    int32_t csl = g_mr_live_cur_slice.load(std::memory_order_acquire);
    int real_min = g_mr_live_real_minute.load(std::memory_order_acquire);
    uint32_t fl = g_mr_live_period_flags.load(std::memory_order_acquire);
    bool have_mi_clock = false;
    if (g_orig_mr_recv_tactics != nullptr && is_plausible_ptr(mi)) {
        const uint8_t* mib = reinterpret_cast<const uint8_t*>(mi);
        const void* mi_fx = *reinterpret_cast<const void* const*>(mib + 0xA8u);
        uint64_t mi_mkey = is_plausible_ptr(mi_fx) ? mr_compute_match_key_veh(mi_fx) : 0ull;
        bool mi_belongs = (g_mr_last_match_key == 0ull || mi_mkey == 0ull || mi_mkey == g_mr_last_match_key);
        if (mi_belongs) {
            int32_t live_csl = *reinterpret_cast<const int32_t*>(mib + 0xC8);
            if (live_csl >= 0 && live_csl <= 200000) {
                csl = live_csl;
                g_mr_live_cur_slice.store(csl, std::memory_order_release);
            }
            fl = *reinterpret_cast<const uint32_t*>(mib + 0xA0C);
            g_mr_live_period_flags.store(fl, std::memory_order_release);
            int live_min = mr_read_real_minute_veh(mi, csl);
            if (live_min >= 0 && live_min <= 140) {
                real_min = live_min;
                g_mr_live_real_minute.store(real_min, std::memory_order_release);
                have_mi_clock = true;
            }
        } else {
            g_mr_live_mi_ptr.store(nullptr, std::memory_order_release);
        }
    }
    // Only fall back to MATCH_FIXTURE+0x82 if MATCH_INFO clock is unavailable (0x008FEE1E writes +0x82 once at HT!)
    if (!have_mi_clock && real_min <= 0 && is_plausible_ptr(fx)) {
        int16_t fmin = *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(fx) + 0x82);
        if (fmin > 0 && fmin <= 140) {
            real_min = static_cast<int>(fmin);
            g_mr_live_real_minute.store(real_min, std::memory_order_release);
            if (csl <= 0) csl = static_cast<int32_t>(fmin) * 240;
        }
    }
    int32_t mc_st = g_mr_live_mc_state.load(std::memory_order_acquire);
    bool mc_ht_pause = (mc_st == 3 && !mr_flags_is_official_1h_pure(fl) &&
                        !g_mr_live_match_subs.live_2h_46_tick_seen && real_min >= 44 && real_min <= 52);
    if (mr_should_latch_2h_46_tick_pure(fl, real_min, mc_ht_pause)) {
        g_mr_live_match_subs.live_2h_46_tick_seen = true;
    }
    if (mr_flags_is_official_et1_play_pure(fl) && real_min >= 91 && mc_st != 3) {
        g_mr_live_match_subs.live_et1_91_tick_seen = true;
    }
    if (mr_flags_is_official_et2_play_pure(fl) && real_min >= 106 && mc_st != 3) {
        g_mr_live_match_subs.live_et1_91_tick_seen  = true;
        g_mr_live_match_subs.live_et2_106_tick_seen = true;
    }
    if (mr_flags_indicate_second_half_pure(fl, real_min)) {
        g_mr_live_match_subs.second_half_reached = true;
    }
    MatchSubPeriod per = mr_decode_period_pure(fl, real_min * 240, g_mr_live_match_subs.second_half_reached);
    if (mr_flags_is_official_1h_pure(fl) && !g_mr_live_match_subs.second_half_reached) {
        per = MR_PERIOD_FIRST_HALF;
    }
    bool side_ht_ceil = (side >= 0 && side <= 1 && g_mr_ht_sub_ceiling[side] > 0u);
    if (mr_is_free_halftime_window_pure(fl, real_min, g_mr_live_match_subs.live_2h_46_tick_seen, side_ht_ceil, mc_ht_pause)) {
        per = MR_PERIOD_HALFTIME;
    }
    bool side_et_ceil = (side >= 0 && side <= 1 && g_mr_et_brk_sub_ceiling[side] > 0u);
    if (mr_is_free_et_break_window_pure(fl, real_min,
                                        g_mr_live_match_subs.live_et1_91_tick_seen,
                                        g_mr_live_match_subs.live_et2_106_tick_seen, side_et_ceil)) {
        per = MR_PERIOD_ET_BREAK;
    }
    if ((fl & 0x20u) != 0u && real_min >= 89) {
        g_mr_live_match_subs.et_reached = true;
    } else if (real_min < 90 || (fl & 0x10u) != 0u) {
        g_mr_live_match_subs.et_reached = false;
    }
    if (side >= 0 && side <= 1 && is_plausible_ptr(fx)) {
        bool friendly_now = g_mr_live_is_friendly.load(std::memory_order_acquire);
        mr_reconcile_committed_subs_live(fx, side, per, real_min, csl, friendly_now);
    }
    if (out_slice)    *out_slice    = csl;
    if (out_period)   *out_period   = per;
    if (out_real_min) *out_real_min = real_min;
}

static inline bool dof_is_tactics_locked();
static inline bool dof_is_dof_coaching_locked();
static std::atomic<bool> g_dof_ai_sub_in_progress{ false };

// RAII pass-through guard: ensures internal Head Coach / Instant Result auto-subs ALWAYS
// pass hook_mr_can_more_subs (0x00623480) and hook_mr_recv_tactics (0x00648150) while
// manual user clicks remain strictly blocked in Watch from Director's Box!
struct DofAiSubScope {
    bool prev;
    DofAiSubScope() : prev(g_dof_ai_sub_in_progress.exchange(true, std::memory_order_acq_rel)) {}
    ~DofAiSubScope() { g_dof_ai_sub_in_progress.store(prev, std::memory_order_release); }
};

// Pure testable Director's Box gate decision (true = allowed, false = blocked)
static inline bool mr_dof_tactics_gate_allowed_pure(bool tactics_locked, bool ai_sub_in_progress) {
    return (!tactics_locked || ai_sub_in_progress);
}

// HOOK 1 (0x00648150): Real live Confirm in Match Tactics -> MATCH_CONTROLLER::receive_human_tactics(tb)
static void __fastcall hook_mr_recv_tactics(void* mc, void* /*edx*/, void* tb) {
    if (!g_orig_mr_recv_tactics) return;
    // Director's Box / DoF Coaching lock (Mode=dof): block manual tactics/subs, allow Head Coach / AI auto-subs!
    if (!mr_dof_tactics_gate_allowed_pure(dof_is_tactics_locked() || dof_is_dof_coaching_locked(),
                                          g_dof_ai_sub_in_progress.load(std::memory_order_acquire))) {
        if (is_plausible_ptr(tb)) mr_clear_pending_subs_tb(tb);
        return;
    }
    if (!era_is_modern_subs() || !g_mr_cfg.enabled || !g_mr_cfg.five_subs_three_windows ||
        !is_plausible_ptr(mc) || !is_plausible_ptr(tb)) {
        g_orig_mr_recv_tactics(mc, tb);
        return;
    }

    uint8_t* mcb = reinterpret_cast<uint8_t*>(mc);
    uint8_t* tbb = reinterpret_cast<uint8_t*>(tb);
    int32_t mc_state_now = *reinterpret_cast<const int32_t*>(mcb + 0x10u);
    const void* mi = *reinterpret_cast<const void* const*>(mcb + 0x38);
    const void* fx = *reinterpret_cast<const void* const*>(tbb + 0x1C);
    bool is_friendly_pre = mr_is_friendly_match_live(fx, tb);
    // Reset for a new match BEFORE storing fresh mi/csl/rmin/fl/mc_state so fresh values are preserved!
    if (is_plausible_ptr(fx)) {
        mr_is_same_or_new_match_reset(fx, is_friendly_pre);
    }
    g_mr_live_mc_state.store(mc_state_now, std::memory_order_release);
    if (is_plausible_ptr(mi)) {
        const uint8_t* mib = reinterpret_cast<const uint8_t*>(mi);
        int32_t csl_mi = *reinterpret_cast<const int32_t*>(mib + 0xC8);
        g_mr_live_mi_ptr.store(mi, std::memory_order_release);
        g_mr_live_cur_slice.store(csl_mi, std::memory_order_release);
        g_mr_live_real_minute.store(mr_read_real_minute_veh(mi, csl_mi), std::memory_order_release);
        g_mr_live_period_flags.store(*reinterpret_cast<const uint32_t*>(mib + 0xA0C), std::memory_order_release);
    }

    int side = static_cast<int>(static_cast<int8_t>(tbb[0x14]));
    if (side >= 0 && side <= 1 && tbb[0x26] != 0u) {
        bool is_friendly = is_friendly_pre;
        if (is_friendly) g_mr_live_is_friendly.store(true, std::memory_order_release);
        uint8_t committed_now = is_plausible_ptr(fx) ? mr_count_committed_subs_fx(fx, side) : 0u;
        uint32_t total_allowed = static_cast<uint32_t>(committed_now) + static_cast<uint32_t>(tbb[0x27]);
        if (total_allowed >= 3u && total_allowed <= 12u) {
            g_mr_live_max_subs_side[side].store(static_cast<uint8_t>(total_allowed), std::memory_order_relaxed);
        }
        int32_t csl = 0;
        int rmin = 0;
        MatchSubPeriod per = MR_PERIOD_FIRST_HALF;
        mr_sync_fx_and_period(fx, side, &csl, &per, &rmin);

        int pending = mr_count_pending_subs_tb(tb);
        if (pending > 0) {
            uint32_t live_fl = g_mr_live_period_flags.load(std::memory_order_acquire);
            bool mc_ht_pause = (mc_state_now == 3 && !mr_flags_is_official_1h_pure(live_fl) &&
                                !g_mr_live_match_subs.live_2h_46_tick_seen && rmin >= 44 && rmin <= 52);
            bool ht_ceil_act = (g_mr_ht_sub_ceiling[side] > 0u &&
                                static_cast<uint32_t>(committed_now) + static_cast<uint32_t>(pending) <= g_mr_ht_sub_ceiling[side] &&
                                rmin <= 47);
            bool et_ceil_act = (g_mr_et_brk_sub_ceiling[side] > 0u &&
                                static_cast<uint32_t>(committed_now) + static_cast<uint32_t>(pending) <= g_mr_et_brk_sub_ceiling[side] &&
                                ((rmin >= 89 && rmin <= 92) || (rmin >= 104 && rmin <= 107)));
            if (mr_is_free_halftime_window_pure(live_fl, rmin, g_mr_live_match_subs.live_2h_46_tick_seen,
                                                ht_ceil_act, mc_ht_pause)) {
                per = MR_PERIOD_HALFTIME;
                // Record confirmed HT ceiling so deferred 2H kickoff execution stays FREE (0 windows)!
                uint32_t ceil_u = static_cast<uint32_t>(committed_now) + static_cast<uint32_t>(pending);
                if (ceil_u > 25u) ceil_u = 25u;
                if (static_cast<uint8_t>(ceil_u) > g_mr_ht_sub_ceiling[side]) {
                    g_mr_ht_sub_ceiling[side] = static_cast<uint8_t>(ceil_u);
                }
                g_mr_ht_confirmed_pending[side] = true;
            } else if (mr_is_free_et_break_window_pure(live_fl, rmin,
                                                       g_mr_live_match_subs.live_et1_91_tick_seen,
                                                       g_mr_live_match_subs.live_et2_106_tick_seen,
                                                       et_ceil_act)) {
                per = MR_PERIOD_ET_BREAK;
                uint32_t ceil_u = static_cast<uint32_t>(committed_now) + static_cast<uint32_t>(pending);
                if (ceil_u > 25u) ceil_u = 25u;
                if (static_cast<uint8_t>(ceil_u) > g_mr_et_brk_sub_ceiling[side]) {
                    g_mr_et_brk_sub_ceiling[side] = static_cast<uint8_t>(ceil_u);
                }
                g_mr_et_brk_confirmed[side] = true;
            } else if (per == MR_PERIOD_HALFTIME &&
                       (g_mr_live_match_subs.live_2h_46_tick_seen || (rmin > 0 && rmin < 44) || rmin > 52)) {
                per = (rmin < 45 && !g_mr_live_match_subs.live_2h_46_tick_seen)
                    ? MR_PERIOD_FIRST_HALF : MR_PERIOD_SECOND_HALF;
            }
            int32_t stop_key = mr_compute_stoppage_key_pure(per, rmin, csl);
            bool ok_win = true;
            if (is_friendly) {
                // Friendly matches have NO 3-window cap & allow native limit (up to 12 subs)!
                uint32_t ns = static_cast<uint32_t>(committed_now) + static_cast<uint32_t>(pending);
                if (ns > g_mr_live_match_subs.subs_used[side]) {
                    g_mr_live_match_subs.subs_used[side] = static_cast<uint8_t>(ns > 25u ? 25u : ns);
                }
            } else {
                // Authoritative delta calculation:
                //   tot_if_applied = committed_now + pending
                // A repeated Confirm / tactics edit with already-accounted pending subs NEVER double-counts
                // subs_used or burns an extra window (fixes HT repeat-Confirm & 2nd-edit HT sub bugs)!
                uint32_t tot_if_applied = static_cast<uint32_t>(committed_now) + static_cast<uint32_t>(pending);
                if (tot_if_applied <= g_mr_live_match_subs.subs_used[side]) {
                    ok_win = true;
                } else {
                    int add_cnt = static_cast<int>(tot_if_applied - g_mr_live_match_subs.subs_used[side]);
                    int32_t eff_stop_key = stop_key;
                    if (!mr_is_free_break_period_pure(per) &&
                        g_mr_live_match_subs.last_batch_slice[side] >= 0 &&
                        committed_now == g_mr_last_committed_subs[side]) {
                        eff_stop_key = g_mr_live_match_subs.last_batch_slice[side];
                    }
                    ok_win = g_mr_live_match_subs.apply_sub_batch(side, add_cnt, per, eff_stop_key, g_mr_cfg);
                }
            }
            if (!ok_win) {
                // Hard block illegal 4th-window Confirm in official matches! Strip pending subs so tactical tweaks still apply safely.
                mr_clear_pending_subs_tb(tb);
                g_mr_live_sub_blocks.fetch_add(1u, std::memory_order_relaxed);
                if (g_mr_cfg.log_events) {
                    log_newgame_diag("MATCH_RULES_5IN3_CONFIRM_BLOCK: side=%d min=%d' period=%s pending=%d subs=%u/%d win=%u/%d",
                                     side, rmin, mr_period_name(per), pending,
                                     static_cast<unsigned>(g_mr_live_match_subs.subs_used[side]),
                                     g_mr_live_match_subs.max_subs_now(g_mr_cfg, mr_is_et_period_pure(per)),
                                     static_cast<unsigned>(g_mr_live_match_subs.windows_used[side]),
                                     g_mr_live_match_subs.max_windows_now(g_mr_cfg, mr_is_et_period_pure(per)));
                }
            } else {
                g_mr_live_sub_confirms.fetch_add(1u, std::memory_order_relaxed);
                if (g_mr_cfg.log_events) {
                    int lim_s = is_friendly ? static_cast<int>(total_allowed ? total_allowed : 12u)
                                            : g_mr_live_match_subs.max_subs_now(g_mr_cfg, mr_is_et_period_pure(per));
                    log_newgame_diag("MATCH_RULES_5IN3_CONFIRM: side=%d min=%d' period=%s friendly=%d batch=%d subs=%u/%d win=%u/%d",
                                     side, rmin, mr_period_name(per), is_friendly ? 1 : 0, pending,
                                     static_cast<unsigned>(g_mr_live_match_subs.subs_used[side]), lim_s,
                                     static_cast<unsigned>(g_mr_live_match_subs.windows_used[side]),
                                     g_mr_live_match_subs.max_windows_now(g_mr_cfg, mr_is_et_period_pure(per)));
                }
            }
        }
    }
    g_orig_mr_recv_tactics(mc, tb);
}

// HOOK 2 (0x00623480): UI gate MATCH_TACTICS::can_make_more_subs()
static uint8_t __fastcall hook_mr_can_more_subs(void* self, void* /*edx*/) {
    if (!g_orig_mr_can_more_subs) return 0u;
    if (!mr_dof_tactics_gate_allowed_pure(dof_is_tactics_locked() || dof_is_dof_coaching_locked(),
                                          g_dof_ai_sub_in_progress.load(std::memory_order_acquire))) {
        return 0u; // Manual subs locked in Watch from Director's Box / DoF mode!
    }
    uint8_t base_ok = g_orig_mr_can_more_subs(self);
    if (!base_ok || !era_is_modern_subs() || !g_mr_cfg.enabled || !g_mr_cfg.five_subs_three_windows || !is_plausible_ptr(self)) {
        return base_ok;
    }
    const uint8_t* tb = reinterpret_cast<const uint8_t*>(self);
    if (tb[0x26] == 0u || !is_plausible_ptr(*reinterpret_cast<const void* const*>(tb + 0x38))) {
        return base_ok;
    }
    int side = static_cast<int>(static_cast<int8_t>(tb[0x14]));
    if (side < 0 || side > 1) return base_ok;
    const void* fx = *reinterpret_cast<const void* const*>(tb + 0x1C);
    uint8_t committed_now = is_plausible_ptr(fx) ? mr_count_committed_subs_fx(fx, side) : 0u;
    uint32_t total_allowed = static_cast<uint32_t>(committed_now) + static_cast<uint32_t>(tb[0x27]);
    if (total_allowed >= 3u && total_allowed <= 12u) {
        g_mr_live_max_subs_side[side].store(static_cast<uint8_t>(total_allowed), std::memory_order_relaxed);
    }
    // Friendlies (comp == NULL, type == 4, or native max_subs > 6) bypass the 5-in-3 cap completely!
    if (mr_is_friendly_match_live(fx, self)) {
        g_mr_live_is_friendly.store(true, std::memory_order_release);
        return base_ok;
    }

    // If user already staged >= 1 pending sub in THIS Tactics visit, allow staging subs #2..#max in the SAME window!
    int pending = mr_count_pending_subs_tb(self);
    int32_t csl = 0;
    MatchSubPeriod per = MR_PERIOD_FIRST_HALF;
    mr_sync_fx_and_period(fx, side, &csl, &per);

    if (pending > 0) {
        int max_s = g_mr_live_match_subs.max_subs_now(g_mr_cfg, mr_is_et_period_pure(per));
        if (static_cast<int>(committed_now) + pending >= max_s) return 0u;
        return base_ok;
    }

    if (!g_mr_live_match_subs.can_make_sub(side, per, -1, g_mr_cfg)) {
        return 0u; // Blocks 4th window (or 5th ET window / 6th reg sub / 7th ET sub) right in UI!
    }
    return base_ok;
}

// HOOK 3 (0x006264D0): Bench-to-pitch drag guard MATCH_TACTICS::make_sub(slot_a, slot_b)
static uint8_t __fastcall hook_mr_make_sub(void* self, void* /*edx*/, uint32_t slot_a, uint32_t slot_b) {
    if (!g_orig_mr_make_sub) return 0u;
    if (!era_is_modern_subs() || !g_mr_cfg.enabled || !g_mr_cfg.five_subs_three_windows || !is_plausible_ptr(self)) {
        return g_orig_mr_make_sub(self, slot_a, slot_b);
    }

    uint8_t* tb = reinterpret_cast<uint8_t*>(self);
    if (tb[0x26] != 0u && is_plausible_ptr(*reinterpret_cast<void* const*>(tb + 0x38))) {
        const void* fx = *reinterpret_cast<const void* const*>(tb + 0x1C);
        if (mr_is_friendly_match_live(fx, self)) {
            g_mr_live_is_friendly.store(true, std::memory_order_release);
            return g_orig_mr_make_sub(self, slot_a, slot_b);
        }
        uint8_t a = static_cast<uint8_t>(slot_a & 0xFFu);
        uint8_t b = static_cast<uint8_t>(slot_b & 0xFFu);
        bool is_bench_sub = ((a < 11u && b >= 11u && b < 23u) || (b < 11u && a >= 11u && a < 23u));
        if (is_bench_sub) {
            int side = static_cast<int>(static_cast<int8_t>(tb[0x14]));
            int pending = mr_count_pending_subs_tb(self);
            if (side >= 0 && side <= 1 && pending == 0) {
                int32_t csl = 0;
                MatchSubPeriod per = MR_PERIOD_FIRST_HALF;
                mr_sync_fx_and_period(fx, side, &csl, &per);
                if (!g_mr_live_match_subs.can_make_sub(side, per, -1, g_mr_cfg)) {
                    g_mr_live_sub_blocks.fetch_add(1u, std::memory_order_relaxed);
                    if (g_mr_cfg.log_events) {
                        log_newgame_diag("MATCH_RULES_5IN3_UI_BLOCK: side=%d min=%d' period=%s subs=%u/%d win=%u/%d (4th window blocked!)",
                                         side, g_mr_live_real_minute.load(std::memory_order_acquire), mr_period_name(per),
                                         static_cast<unsigned>(g_mr_live_match_subs.subs_used[side]),
                                         g_mr_live_match_subs.max_subs_now(g_mr_cfg, per == MR_PERIOD_EXTRA_TIME),
                                         static_cast<unsigned>(g_mr_live_match_subs.windows_used[side]),
                                         g_mr_live_match_subs.max_windows_now(g_mr_cfg, per == MR_PERIOD_EXTRA_TIME));
                    }
                    // Let vanilla 0x006264D0 hit our blocked can_make_more_subs (0x00623480) -> shows native popup!
                    return g_orig_mr_make_sub(self, slot_a, slot_b);
                }
            }
            // If user stages a sub during Halftime or Extra-Time Break (90'->91' / 105'),
            // mark the expected post-break committed sub ceiling so kickoff execution stays FREE (0 windows)!
            uint8_t res_ok = g_orig_mr_make_sub(self, slot_a, slot_b);
            if (res_ok && side >= 0 && side <= 1) {
                int32_t csl_ht = 0;
                MatchSubPeriod per_ht = MR_PERIOD_FIRST_HALF;
                mr_sync_fx_and_period(fx, side, &csl_ht, &per_ht);
                if (per_ht == MR_PERIOD_HALFTIME) {
                    uint8_t com_ht = mr_count_committed_subs_fx(fx, side);
                    int pend_after = mr_count_pending_subs_tb(self);
                    uint8_t ceil_ht = static_cast<uint8_t>(com_ht + pend_after);
                    if (ceil_ht > g_mr_ht_sub_ceiling[side]) g_mr_ht_sub_ceiling[side] = ceil_ht;
                } else if (per_ht == MR_PERIOD_ET_BREAK) {
                    uint8_t com_et = mr_count_committed_subs_fx(fx, side);
                    int pend_after = mr_count_pending_subs_tb(self);
                    uint8_t ceil_et = static_cast<uint8_t>(com_et + pend_after);
                    if (ceil_et > g_mr_et_brk_sub_ceiling[side]) g_mr_et_brk_sub_ceiling[side] = ceil_et;
                }
            }
            return res_ok;
        }
    }
    return g_orig_mr_make_sub(self, slot_a, slot_b);
}

// HOOK 3B (0x008FF8FB): Native Extra-Time +1 Bonus Sub Hook (grants +1 to Home & Away tts+0xF78 via 0x008FFDB6!)
extern "C" int32_t __cdecl mr_et_bonus_sub_helper(const void* mi) {
    if (!is_plausible_ptr(mi)) return -11;
    const uint8_t* mib = reinterpret_cast<const uint8_t*>(mi);
    int8_t sr = static_cast<int8_t>(mib[0x44u]);
    const void* fx = *reinterpret_cast<const void* const*>(mib + 0xA8u);
    bool is_fr = mr_is_friendly_match_live(fx, nullptr);
    int32_t idx = mr_eval_et_sub_rule_switch_pure(sr, era_is_et_bonus_sub_enabled() && g_mr_cfg.enabled,
                                                  g_mr_cfg.extra_time_bonus_sub, is_fr);
    if (idx == 0 && (sr < 11 || sr > 14) && g_mr_cfg.log_events) {
        log_newgame_diag("MATCH_RULES_ET_BONUS_SUB_NATIVE: sub_rule=%d friendly=%d -> +1 sub granted to Home & Away (tts+0xF78)",
                         static_cast<int>(sr), is_fr ? 1 : 0);
    }
    return idx;
}

__attribute__((naked)) static void mr_et_bonus_sub_stub() {
    __asm__ volatile(
        "pushl %%ecx\n\t"
        "pushl %%edx\n\t"
        "pushl %%esi\n\t"
        "call _mr_et_bonus_sub_helper\n\t"
        "addl $4, %%esp\n\t"
        "popl %%edx\n\t"
        "popl %%ecx\n\t"
        "pushl $0x008FF902\n\t"
        "ret\n\t"
        ::: "memory"
    );
}

// Helper to safely read an ASCII-converted SI_STRING name from COMP* or CLUB* for audit logs (VEH-guarded + vtbl check!)
struct MrReadObjNameCtx {
    const void* obj;
    size_t      str_off;
    char*       out;
    size_t      cap;
};
static void __cdecl mr_read_obj_name_ascii_inner(void* raw) {
    auto* c = reinterpret_cast<MrReadObjNameCtx*>(raw);
    if (!c || !c->out || c->cap < 2 || !is_plausible_ptr(c->obj)) return;
    const uint8_t* p = reinterpret_cast<const uint8_t*>(c->obj) + c->str_off;
    // Verify SI_STRING primary vtable lies inside fm2006_2024.exe .rdata (rejects ARGB colors / raw ints!)
    uintptr_t svt = *reinterpret_cast<const uintptr_t*>(p);
    if (svt < 0x00E30000u || svt >= 0x012C0000u) return;
    const uint8_t* sd = *reinterpret_cast<const uint8_t* const*>(p + 0x08);
    if (!is_plausible_ptr(sd)) return;
    uint16_t len = *reinterpret_cast<const uint16_t*>(sd + 0x04);
    const wchar_t* wp = *reinterpret_cast<const wchar_t* const*>(sd + 0x08);
    if (len == 0u || len > 128u || !is_plausible_ptr(wp)) return;
    size_t n = (len < c->cap - 1) ? len : (c->cap - 1);
    for (size_t i = 0; i < n; ++i) {
        wchar_t ch = wp[i];
        c->out[i] = (ch >= 32 && ch < 127) ? static_cast<char>(ch) : '?';
    }
    c->out[n] = '\0';
}

static inline void mr_read_obj_name_ascii(const void* obj, size_t str_off, char* out, size_t cap) {
    if (!out || cap < 2) return;
    out[0] = '\0';
    if (!is_plausible_ptr(obj)) return;
    MrReadObjNameCtx ctx{ obj, str_off, out, cap };
    run_guarded_call(&mr_read_obj_name_ascii_inner, &ctx);
}

// HOOK 4 (0x00B668A0): Extend UEFA Homegrown List A/B registration windows to UECL (1301398) as well as UCL/UEL!
static void __cdecl hook_mr_eur_fix_rules(uint8_t mode, void* comp, uint16_t year) {
    if (!g_orig_mr_eur_fix_rules) return;
    uint8_t eff_mode = mode;
    if (era_is_modern_formats() && g_mr_cfg.enabled && g_mr_cfg.uefa_homegrown_enabled && mode == 2u && is_plausible_ptr(comp)) {
        int32_t cuid = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(comp) + 0x14);
        if (cuid == 1301398) { // UEFA Conference League -> apply full UEFA Art. 45 List A (25) + 4 HGC / 8 HGN + List B!
            eff_mode = 1u;
            if (g_mr_cfg.log_events) {
                log_newgame_diag("UEFA_HG_SETUP: promoted UECL (uid=1301398) mode 2->1 for full 4 HGC / 8 HGN / List A(25) + List B (yr=%u)",
                                 static_cast<unsigned>(year));
            }
        }
    }
    g_orig_mr_eur_fix_rules(eff_mode, comp, year);
}

static void* __cdecl hook_mr_uefa_hg_rules(uint16_t year) {
    // Ensure modern 2024+ seasons always receive the full UEFA Art. 45 List A rules (>= 2008 branch: 4 HGC + 8 HGN!)
    uint16_t eff_yr = (era_is_modern_formats() && g_mr_cfg.enabled && g_mr_cfg.uefa_homegrown_enabled && year >= 2006) ? 2008u : year;
    void* rg = g_orig_mr_uefa_hg_rules ? g_orig_mr_uefa_hg_rules(eff_yr) : nullptr;
    static std::atomic<uint32_t> s_hg_log_n{ 0u };
    if (g_mr_cfg.log_events && rg && s_hg_log_n.fetch_add(1u, std::memory_order_relaxed) < 12u) {
        log_newgame_diag("UEFA_HG_RULES_LIVE: yr=%u->%u rule_group=%p (HGC>=%d, HGN_tot>=%d)",
                         static_cast<unsigned>(year), static_cast<unsigned>(eff_yr), rg,
                         g_mr_cfg.uefa_min_hgc, g_mr_cfg.uefa_min_hgc + g_mr_cfg.uefa_min_hgn);
    }
    return rg;
}

static void __fastcall hook_mr_add_squad_reg(void* comp, void* /*edx*/,
                                             uint32_t max_sq, uint32_t arg2,
                                             uint32_t arg3, uint32_t arg4, uint32_t arg5,
                                             uint32_t arg6, uint32_t arg7, void* hg_rules,
                                             uint32_t arg9, uint32_t arg10) {
    if (g_mr_cfg.enabled && g_mr_cfg.uefa_homegrown_enabled && hg_rules != nullptr && max_sq == 25u) {
        if (g_mr_cfg.uefa_list_a_max >= 15 && g_mr_cfg.uefa_list_a_max <= 35) {
            max_sq = static_cast<uint32_t>(g_mr_cfg.uefa_list_a_max);
        }
        uint32_t idx = g_mr_live_reg_windows.fetch_add(1u, std::memory_order_relaxed);
        if (g_mr_cfg.log_events && idx < 24u && is_plausible_ptr(comp)) {
            int32_t cuid = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(comp) + 0x14);
            char cname[48] = {};
            mr_read_obj_name_ascii(comp, 0x20, cname, sizeof(cname));
            log_newgame_diag("UEFA_SQUAD_REG_WINDOW #%u: comp='%s'(uid=%d) ListA_max=%u HGC>=%d HGN>=%d U21_ListB_cutoff=%u rg=%p",
                             idx + 1u, cname[0] ? cname : "UEFA", cuid, max_sq,
                             g_mr_cfg.uefa_min_hgc, g_mr_cfg.uefa_min_hgc + g_mr_cfg.uefa_min_hgn,
                             arg6, hg_rules);
        }
    }
    if (g_orig_mr_add_squad_reg) {
        g_orig_mr_add_squad_reg(comp, max_sq, arg2, arg3, arg4, arg5, arg6, arg7, hg_rules, arg9, arg10);
    }
}

// HOOK 5 (0x00A578B0): Live Squad Registration Rule Rejection Audit (logs exact club + 0x26 HGC / 0x27 HGN block!)
static uint8_t __fastcall hook_mr_rule_violation(void* rule, void* /*edx*/,
                                                 void* arg1, void* arg2,
                                                 void* club_or_team, void* arg4, uint32_t arg5) {
    uint8_t rv = g_orig_mr_rule_viol ? g_orig_mr_rule_viol(rule, arg1, arg2, club_or_team, arg4, arg5) : 0u;
    if (rv != 0u && g_mr_cfg.enabled && g_mr_cfg.uefa_homegrown_enabled && is_plausible_ptr(rule)) {
        const uint8_t* rb = reinterpret_cast<const uint8_t*>(rule);
        uint8_t rtype = rb[0];
        if (rtype == 0x26u || rtype == 0x27u) {
            uint32_t req_val = *reinterpret_cast<const uint32_t*>(rb + 4);
            g_mr_live_hg_blocks.fetch_add(1u, std::memory_order_relaxed);
            if (g_mr_cfg.log_events) {
                char cname[48] = {};
                if (is_plausible_ptr(club_or_team)) {
                    mr_read_obj_name_ascii(club_or_team, 0x30, cname, sizeof(cname));
                    if (!cname[0]) mr_read_obj_name_ascii(club_or_team, 0x20, cname, sizeof(cname));
                }
                log_newgame_diag("UEFA_HG_REG_BLOCK: rule=0x%02X(%s >= %u) club='%s' -> registration blocked until quota met",
                                 static_cast<unsigned>(rtype),
                                 (rtype == 0x26u) ? "HGC_ClubTrained" : "HGN_NationTrained",
                                 req_val, cname[0] ? cname : "Club");
            }
        }
    }
    return rv;
}

// =============================================================================
// 5. Live Native UEFA Homegrown Rule Evaluator Hook (0x00A51080 -> 0x26 HGC / 0x27 HGN)
// =============================================================================
// Root cause in vanilla fm2006_2024.exe (binary-verified):
//   * 0x00A51080 (ACTUAL_PLAYER::evaluate_squad_rule) is the SINGLE central evaluator
//     driving Squad Registration counters (0x00A5937A -> 0x0054E83D..0x00552F1D),
//     Confirm Selection, Auto Select, AI Squad Selection (0x00A27C5F), AND the UI
//     HG status badges (0x008C1AF4 = 0x26 club-trained, 0x008C1B31 = 0x27 nation-trained).
//   * Rule 0x26 checks [player + 0x9C] == club_uid (single int32_t, initialized to -1!).
//   * Rule 0x27 checks club([player + 0x9C])->nation == team_nat OR PERSON relation 0x46.
//   * Vanilla daily tick 0x006CA631..0x006CA81A ONLY computes [player + 0x9C] / rel 0x46
//     for players currently age < 21 with >= 3 yrs since cl_dt (which defaults to 2024 in
//     the FM24->FM06 DB) and NEVER checks pl_hist_dt.dat or linked B/C-teams (e.g.
//     Real Madrid Castilla 1737, Real Madrid C 1738, Barca Atletic 1668, Bayern II 103287)!
//   * Fix: Hook 0x00A51080 for rules 0x26 & 0x27. Whenever vanilla returns 0, evaluate
//     mr_compute_homegrown_from_history() using a lazy low-RAM pl_hist reader (~3.9 MB
//     index + 512B contiguous slab reads from OS page cache, ZERO 66 MB heap spike!) +
//     ALL live CLUB->teams[] reserve/B/C UIDs + all 56 global independent B-teams +
//     post-2024 in-game tenure + 8192-slot O(1) result cache!
struct MrPlHistIdx {
    int32_t person_uid;
    int32_t slot;
};

struct MrRawPlHistRow {
    int16_t season_year;
    int32_t club_uid;
    bool    is_loan;
};

struct MrPlHistStore {
    bool initialized;
    bool ready;
    SRWLOCK lock;
    MrPlHistIdx* index;
    uint32_t index_count;
    HANDLE h_id;
    HANDLE h_dt;
    uint64_t dt_size;
    uint64_t id_size;
};

static MrPlHistStore g_mr_plhist = { false, false, SRWLOCK_INIT, nullptr, 0u, INVALID_HANDLE_VALUE, INVALID_HANDLE_VALUE, 0u, 0u };

static int __cdecl mr_plhist_idx_cmp(const void* a, const void* b) {
    int32_t ua = reinterpret_cast<const MrPlHistIdx*>(a)->person_uid;
    int32_t ub = reinterpret_cast<const MrPlHistIdx*>(b)->person_uid;
    return (ua < ub) ? -1 : (ua > ub ? 1 : 0);
}

static bool mr_plhist_try_open_dir(const char* dir) {
    if (!dir || !dir[0]) return false;
    char p_idx[MAX_PATH], p_id[MAX_PATH], p_dt[MAX_PATH];
    _snprintf(p_idx, sizeof(p_idx), "%s\\pl_hist_index.dat", dir); p_idx[sizeof(p_idx) - 1] = '\0';
    _snprintf(p_id,  sizeof(p_id),  "%s\\pl_hist_id.dat",    dir); p_id[sizeof(p_id) - 1]   = '\0';
    _snprintf(p_dt,  sizeof(p_dt),  "%s\\pl_hist_dt.dat",    dir); p_dt[sizeof(p_dt) - 1]   = '\0';

    HANDLE hi = CreateFileA(p_idx, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                            nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hi == INVALID_HANDLE_VALUE) return false;

    LARGE_INTEGER fsz{};
    if (!GetFileSizeEx(hi, &fsz) || fsz.QuadPart < 13 || fsz.QuadPart > 64LL * 1024 * 1024) {
        CloseHandle(hi);
        return false;
    }
    uint8_t hdr[13] = {};
    DWORD rd = 0;
    if (!ReadFile(hi, hdr, 13, &rd, nullptr) || rd != 13) {
        CloseHandle(hi);
        return false;
    }
    int32_t n_hi = 0;
    memcpy(&n_hi, hdr + 9, 4);
    if (n_hi <= 0 || n_hi > 2000000 || static_cast<int64_t>(13LL + static_cast<int64_t>(n_hi) * 8LL) > fsz.QuadPart) {
        CloseHandle(hi);
        return false;
    }

    DWORD want = static_cast<DWORD>(n_hi * 8);
    MrPlHistIdx* idx = reinterpret_cast<MrPlHistIdx*>(HeapAlloc(GetProcessHeap(), 0, want));
    if (!idx) {
        CloseHandle(hi);
        return false;
    }
    if (!ReadFile(hi, idx, want, &rd, nullptr) || rd != want) {
        HeapFree(GetProcessHeap(), 0, idx);
        CloseHandle(hi);
        return false;
    }
    CloseHandle(hi);

    HANDLE hid = CreateFileA(p_id, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                             nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    HANDLE hdt = CreateFileA(p_dt, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                             nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hid == INVALID_HANDLE_VALUE || hdt == INVALID_HANDLE_VALUE) {
        if (hid != INVALID_HANDLE_VALUE) CloseHandle(hid);
        if (hdt != INVALID_HANDLE_VALUE) CloseHandle(hdt);
        HeapFree(GetProcessHeap(), 0, idx);
        return false;
    }
    LARGE_INTEGER sz_id{}, sz_dt{};
    if (!GetFileSizeEx(hid, &sz_id) || !GetFileSizeEx(hdt, &sz_dt) || sz_id.QuadPart < 17 || sz_dt.QuadPart < 26) {
        CloseHandle(hid);
        CloseHandle(hdt);
        HeapFree(GetProcessHeap(), 0, idx);
        return false;
    }

    // Verify ascending sort by person_uid (pl_hist_index.dat is pre-sorted; sort only if needed)
    bool sorted = true;
    for (int32_t i = 1; i < n_hi; ++i) {
        if (idx[i - 1].person_uid > idx[i].person_uid) { sorted = false; break; }
    }
    if (!sorted) {
        qsort(idx, static_cast<size_t>(n_hi), sizeof(MrPlHistIdx), &mr_plhist_idx_cmp);
    }

    if (g_mr_plhist.index) { HeapFree(GetProcessHeap(), 0, g_mr_plhist.index); }
    g_mr_plhist.index       = idx;
    g_mr_plhist.index_count = static_cast<uint32_t>(n_hi);
    g_mr_plhist.h_id        = hid;
    g_mr_plhist.h_dt        = hdt;
    g_mr_plhist.id_size     = static_cast<uint64_t>(sz_id.QuadPart);
    g_mr_plhist.dt_size     = static_cast<uint64_t>(sz_dt.QuadPart);
    g_mr_plhist.ready       = true;
    return true;
}

static bool mr_plhist_ensure_loaded(const char* override_dir = nullptr) {
    if (g_mr_plhist.initialized && (!override_dir || !override_dir[0])) {
        return g_mr_plhist.ready;
    }
    AcquireSRWLockExclusive(&g_mr_plhist.lock);
    if (override_dir && override_dir[0]) {
        // Explicit re-init for standalone tests with a different DB directory
        if (g_mr_plhist.h_id != INVALID_HANDLE_VALUE) { CloseHandle(g_mr_plhist.h_id); g_mr_plhist.h_id = INVALID_HANDLE_VALUE; }
        if (g_mr_plhist.h_dt != INVALID_HANDLE_VALUE) { CloseHandle(g_mr_plhist.h_dt); g_mr_plhist.h_dt = INVALID_HANDLE_VALUE; }
        if (g_mr_plhist.index) { HeapFree(GetProcessHeap(), 0, g_mr_plhist.index); g_mr_plhist.index = nullptr; }
        g_mr_plhist.index_count = 0u;
        g_mr_plhist.ready = false;
        g_mr_plhist.initialized = true;
        mr_plhist_try_open_dir(override_dir);
        ReleaseSRWLockExclusive(&g_mr_plhist.lock);
        return g_mr_plhist.ready;
    }
    if (!g_mr_plhist.initialized) {
        g_mr_plhist.initialized = true;
        char dir_buf[MAX_PATH] = {};
        bool ok = false;
        // 1. Optional test override env var (0 hardcoded paths in source!)
        if (GetEnvironmentVariableA("FM2006_TEST_DB_DIR", dir_buf, MAX_PATH) > 0 && dir_buf[0]) {
            ok = mr_plhist_try_open_dir(dir_buf);
        }
        // 1b. Active Module 47 Era Profile DB directory (e.g. data\db_profiles\2026_27)
        if (!ok && era_get_active_db_dir_a(dir_buf, sizeof(dir_buf))) {
            ok = mr_plhist_try_open_dir(dir_buf);
        }
        // 2. Host executable directory -> <exe_dir>\data\db
        if (!ok) {
            DWORD n = GetModuleFileNameA(nullptr, dir_buf, MAX_PATH);
            if (n > 0 && n < MAX_PATH - 16) {
                char* sl = strrchr(dir_buf, '\\');
                if (sl) {
                    strcpy(sl + 1, "data\\db");
                    ok = mr_plhist_try_open_dir(dir_buf);
                }
            }
        }
        // 3. Fallback DLL directory -> <dll_dir>\data\db
        if (!ok) {
            HMODULE hm = nullptr;
            if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                   GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                   reinterpret_cast<LPCSTR>(&mr_plhist_ensure_loaded), &hm) && hm) {
                DWORD n = GetModuleFileNameA(hm, dir_buf, MAX_PATH);
                if (n > 0 && n < MAX_PATH - 16) {
                    char* sl = strrchr(dir_buf, '\\');
                    if (sl) {
                        strcpy(sl + 1, "data\\db");
                        ok = mr_plhist_try_open_dir(dir_buf);
                    }
                }
            }
        }
        if (ok && g_mr_cfg.log_events) {
            log_newgame_diag("UEFA_HG_PLHIST_INIT: loaded %u player history index entries (low-RAM slab mode)",
                             static_cast<unsigned>(g_mr_plhist.index_count));
        }
    }
    bool r = g_mr_plhist.ready;
    ReleaseSRWLockExclusive(&g_mr_plhist.lock);
    return r;
}

static bool mr_read_file_at(HANDLE h, uint64_t off, void* dst, DWORD len, DWORD* out_rd) {
    OVERLAPPED ov{};
    ov.Offset     = static_cast<DWORD>(off & 0xFFFFFFFFu);
    ov.OffsetHigh = static_cast<DWORD>(off >> 32);
    DWORD rd = 0;
    if (!ReadFile(h, dst, len, &rd, &ov)) return false;
    if (out_rd) *out_rd = rd;
    return true;
}

static void mr_plhist_shutdown() {
    AcquireSRWLockExclusive(&g_mr_plhist.lock);
    if (g_mr_plhist.h_id != INVALID_HANDLE_VALUE) { CloseHandle(g_mr_plhist.h_id); g_mr_plhist.h_id = INVALID_HANDLE_VALUE; }
    if (g_mr_plhist.h_dt != INVALID_HANDLE_VALUE) { CloseHandle(g_mr_plhist.h_dt); g_mr_plhist.h_dt = INVALID_HANDLE_VALUE; }
    if (g_mr_plhist.index) { HeapFree(GetProcessHeap(), 0, g_mr_plhist.index); g_mr_plhist.index = nullptr; }
    g_mr_plhist.index_count = 0u;
    g_mr_plhist.ready = false;
    g_mr_plhist.initialized = false;
    ReleaseSRWLockExclusive(&g_mr_plhist.lock);
}

// Loads up to `max_out` raw history records for `person_uid` using O(log N) binary search
// + single 512B contiguous slab read from OS page cache (ZERO 66 MB heap allocation!).
static int mr_plhist_load_raw(int32_t person_uid, MrRawPlHistRow* out, int max_out) {
    if (person_uid <= 0 || !out || max_out <= 0) return 0;
    if (!mr_plhist_ensure_loaded()) return 0;

    AcquireSRWLockExclusive(&g_mr_plhist.lock);
    if (!g_mr_plhist.ready || !g_mr_plhist.index || g_mr_plhist.index_count == 0u ||
        g_mr_plhist.h_id == INVALID_HANDLE_VALUE || g_mr_plhist.h_dt == INVALID_HANDLE_VALUE) {
        ReleaseSRWLockExclusive(&g_mr_plhist.lock);
        return 0;
    }

    // Binary search pre-sorted index
    const MrPlHistIdx* idx = g_mr_plhist.index;
    uint32_t lo = 0u, hi = g_mr_plhist.index_count;
    while (lo < hi) {
        uint32_t mid = lo + ((hi - lo) >> 1);
        if (idx[mid].person_uid < person_uid) lo = mid + 1u;
        else hi = mid;
    }
    if (lo >= g_mr_plhist.index_count || idx[lo].person_uid != person_uid) {
        ReleaseSRWLockExclusive(&g_mr_plhist.lock);
        return 0;
    }

    int32_t slot = idx[lo].slot;
    if (slot < 0) { ReleaseSRWLockExclusive(&g_mr_plhist.lock); return 0; }
    uint64_t id_off = 9ULL + static_cast<uint64_t>(slot) * 8ULL;
    if (id_off + 8ULL > g_mr_plhist.id_size) { ReleaseSRWLockExclusive(&g_mr_plhist.lock); return 0; }

    int32_t offs[2] = { -1, -1 };
    DWORD rd = 0;
    if (!mr_read_file_at(g_mr_plhist.h_id, id_off, offs, 8, &rd) || rd != 8) {
        ReleaseSRWLockExclusive(&g_mr_plhist.lock);
        return 0;
    }
    int32_t s_off = offs[0], e_off = offs[1];
    if (s_off < 0) { ReleaseSRWLockExclusive(&g_mr_plhist.lock); return 0; }

    // Contiguous 512B slab covers ~30 17-byte records in ONE syscall!
    uint8_t slab[512];
    uint64_t slab_base = 9ULL + static_cast<uint64_t>(s_off);
    DWORD slab_len = 0;
    if (slab_base < g_mr_plhist.dt_size) {
        uint64_t avail = g_mr_plhist.dt_size - slab_base;
        DWORD want = (avail < sizeof(slab)) ? static_cast<DWORD>(avail) : static_cast<DWORD>(sizeof(slab));
        if (!mr_read_file_at(g_mr_plhist.h_dt, slab_base, slab, want, &slab_len)) slab_len = 0;
    }

    int count = 0;
    int32_t cur = s_off;
    for (int guard = 0; cur >= 0 && guard < 80 && count < max_out; ++guard) {
        uint64_t foff = 9ULL + static_cast<uint64_t>(cur);
        if (foff + 17ULL > g_mr_plhist.dt_size) break;
        const uint8_t* rec = nullptr;
        uint8_t single[17];
        if (foff >= slab_base && (foff - slab_base) + 17ULL <= slab_len) {
            rec = slab + static_cast<size_t>(foff - slab_base);
        } else {
            if (!mr_read_file_at(g_mr_plhist.h_dt, foff, single, 17, &rd) || rd != 17) break;
            rec = single;
        }
        uint16_t yr = 0;
        int32_t cl_u = 0, nxt = -1;
        memcpy(&yr,   rec + 0,  2);
        uint8_t fl  = rec[2];
        memcpy(&cl_u, rec + 9,  4);
        memcpy(&nxt,  rec + 13, 4);
        out[count].season_year = static_cast<int16_t>(yr);
        out[count].club_uid    = cl_u;
        out[count].is_loan     = (fl & 1u) != 0u;
        ++count;
        if (cur == e_off) break;
        cur = nxt;
    }
    ReleaseSRWLockExclusive(&g_mr_plhist.lock);
    return count;
}

// Fast 4096-slot club_uid -> nation_uid cache (32 KB static array)
struct MrClubNatSlot {
    int32_t club_uid;
    int32_t nat_uid;
};
static constexpr uint32_t MR_CNAT_CAP  = 4096u;
static constexpr uint32_t MR_CNAT_MASK = MR_CNAT_CAP - 1u;
static MrClubNatSlot g_mr_cnat_cache[MR_CNAT_CAP] = {};

static inline int32_t mr_resolve_club_nat_live_veh(int32_t club_uid) {
    if (club_uid <= 0) return 0;
    uint32_t h = (static_cast<uint32_t>(club_uid) * 2654435761u) & MR_CNAT_MASK;
    for (uint32_t p = 0; p < 8u; ++p) {
        const auto& sl = g_mr_cnat_cache[(h + p) & MR_CNAT_MASK];
        if (sl.club_uid == club_uid) return sl.nat_uid;
        if (sl.club_uid == 0) break;
    }
    int32_t nat_uid = 0;
    DbTable* club_db = *reinterpret_cast<DbTable**>(VA_CLUB_DB_PTR);
    if (is_plausible_ptr(club_db)) {
        void* club = hook_find_by_uid(club_db, nullptr, club_uid);
        if (is_plausible_ptr(club)) {
            void* nat = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(club) + 0xDC);
            if (is_plausible_ptr(nat)) nat_uid = safe_get_uid(nat);
        }
    }
    for (uint32_t p = 0; p < 8u; ++p) {
        auto& sl = g_mr_cnat_cache[(h + p) & MR_CNAT_MASK];
        if (sl.club_uid == 0 || sl.club_uid == club_uid) {
            sl.club_uid = club_uid;
            sl.nat_uid  = nat_uid;
            break;
        }
    }
    return nat_uid;
}

// Fast 8192-slot O(1) cache keyed by (person_uid, target_club_uid, target_nat_uid, ref_season_year)
struct MrHgCacheEntry {
    int32_t person_uid;
    int32_t target_club_uid;
    int32_t target_nat_uid;
    int16_t ref_season_year;
    uint8_t flags; // bit0=valid, bit1=is_hgc, bit2=is_hgn, bit3=is_list_b, bit4=logged
    uint8_t club_yrs;
    uint8_t nat_yrs;
};
static constexpr uint32_t MR_HGC_CAP  = 8192u;
static constexpr uint32_t MR_HGC_MASK = MR_HGC_CAP - 1u;
static MrHgCacheEntry g_mr_hg_cache[MR_HGC_CAP] = {};
static int16_t        g_mr_hg_last_season_year  = 0;
static std::atomic<uint32_t> g_mr_hg_log_lines{ 0u };
static std::atomic<uint32_t> g_mr_hg_cache_clears{ 0u };

static void mr_hg_cache_clear() {
    memset(g_mr_hg_cache, 0, sizeof(g_mr_hg_cache));
    memset(g_mr_cnat_cache, 0, sizeof(g_mr_cnat_cache));
    g_mr_hg_last_season_year = 0;
    g_mr_hg_log_lines.store(0u, std::memory_order_relaxed);
    g_mr_hg_cache_clears.fetch_add(1u, std::memory_order_relaxed);
}

static inline uint32_t mr_hg_cache_hash(int32_t puid, int32_t cuid, int32_t nuid, int16_t yr) {
    uint32_t h = static_cast<uint32_t>(puid) * 2654435761u;
    h ^= static_cast<uint32_t>(cuid) * 2246822519u;
    h ^= static_cast<uint32_t>(nuid) * 3266489917u;
    h ^= static_cast<uint32_t>(yr)   * 668265263u;
    return (h ^ (h >> 16)) & MR_HGC_MASK;
}

static inline bool mr_hg_cache_probe(int32_t puid, int32_t cuid, int32_t nuid, int16_t yr,
                                     bool* out_hgc, bool* out_hgn, bool* out_list_b) {
    uint32_t slot = mr_hg_cache_hash(puid, cuid, nuid, yr);
    const auto& ce = g_mr_hg_cache[slot];
    if ((ce.flags & 1u) != 0u &&
        ce.person_uid == puid &&
        ce.target_club_uid == cuid &&
        ce.target_nat_uid == nuid &&
        ce.ref_season_year == yr) {
        if (out_hgc)    *out_hgc    = (ce.flags & 2u) != 0u;
        if (out_hgn)    *out_hgn    = (ce.flags & 4u) != 0u;
        if (out_list_b) *out_list_b = (ce.flags & 8u) != 0u;
        return true;
    }
    return false;
}

static inline void mr_hg_cache_store(int32_t puid, int32_t cuid, int32_t nuid, int16_t yr,
                                     const HomegrownStatus& st) {
    if (g_mr_hg_last_season_year != 0 && g_mr_hg_last_season_year != yr) {
        // Automatic full flush on season rollover so U21 players never keep stale status across seasons!
        mr_hg_cache_clear();
    }
    g_mr_hg_last_season_year = yr;
    uint32_t slot = mr_hg_cache_hash(puid, cuid, nuid, yr);
    auto& ce = g_mr_hg_cache[slot];
    ce.person_uid      = puid;
    ce.target_club_uid = cuid;
    ce.target_nat_uid  = nuid;
    ce.ref_season_year = yr;
    ce.flags           = static_cast<uint8_t>(1u | (st.is_hgc ? 2u : 0u) | (st.is_hgn ? 4u : 0u) | (st.is_list_b_eligible ? 8u : 0u));
    ce.club_yrs        = st.club_years_15_21;
    ce.nat_yrs         = st.nation_years_15_21;
}

// Safely reads ASCII player name from PERSON subobject (common_name or first + second name)
static inline void mr_read_person_name_ascii(const uint8_t* p, char* out, size_t cap) {
    if (!out || cap < 2) return;
    out[0] = '\0';
    if (!is_plausible_ptr(p)) return;
    auto try_name_obj = [&](const void* nobj, char* dst, size_t dcap) -> bool {
        if (!is_plausible_ptr(nobj)) return false;
        mr_read_obj_name_ascii(nobj, 0x20, dst, dcap);
        if (dst[0]) return true;
        mr_read_obj_name_ascii(nobj, 0x1C, dst, dcap);
        return dst[0] != '\0';
    };
    const void* cn = *reinterpret_cast<const void* const*>(p - 0xCC);
    if (try_name_obj(cn, out, cap)) return;
    char fn[32] = {}, sn[32] = {};
    const void* fobj = *reinterpret_cast<const void* const*>(p - 0xD4);
    const void* sobj = *reinterpret_cast<const void* const*>(p - 0xD0);
    try_name_obj(fobj, fn, sizeof(fn));
    try_name_obj(sobj, sn, sizeof(sn));
    if (fn[0] && sn[0])      _snprintf(out, cap, "%s %s", fn, sn);
    else if (sn[0])          _snprintf(out, cap, "%s", sn);
    else if (fn[0])          _snprintf(out, cap, "%s", fn);
    out[cap - 1] = '\0';
}

struct MrLiveHgEvalCtx {
    void*    player;
    void*    team;
    uint8_t  rule_type;
    int32_t  result;
};

static void __cdecl mr_eval_live_hg_inner(void* raw) {
    auto* c = reinterpret_cast<MrLiveHgEvalCtx*>(raw);
    c->result = 0;
    if (!is_plausible_ptr(c->player) || !is_plausible_ptr(c->team)) return;

    // 1. Validate TEAM* is a club team (offset +0x40 == 0) and extract target CLUB* + NATION*
    const uint8_t* tb = reinterpret_cast<const uint8_t*>(c->team);
    if (tb[0x40] != 0u) return;
    void* club = *reinterpret_cast<void* const*>(tb + 0x38);
    if (!is_plausible_ptr(club)) return;
    int32_t target_club_uid = safe_get_uid(club);
    void* club_nat = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(club) + 0xDC);
    if (!is_plausible_ptr(club_nat)) return;
    int32_t target_nat_uid = safe_get_uid(club_nat);
    if (target_club_uid <= 0 || target_nat_uid <= 0) return;

    // 2. Navigate ACTUAL_PLAYER* -> PERSON interface via vbptr[1] (works for BOTH ACTUAL_PLAYER
    //    0x010F12F4 AND ACTUAL_PLAYER_AND_NON_PLAYER 0x0110AFEC!)
    const uint8_t* plb = reinterpret_cast<const uint8_t*>(c->player);
    const int32_t* vb  = *reinterpret_cast<const int32_t* const*>(plb + 4);
    if (!is_plausible_ptr(vb)) return;
    int32_t vb1 = vb[1];
    if (vb1 < 0x40 || vb1 > 0x400) return;
    const uint8_t* person_iface = plb + 4 + vb1;
    if (!is_plausible_ptr(person_iface)) return;

    int32_t person_uid = *reinterpret_cast<const int32_t*>(person_iface + 0x14);
    if (person_uid <= 0) return;

    // Current game date from global SI_DATE at 0x014EAB34 (+4=day_of_year, +6=year)
    int16_t g_day  = *reinterpret_cast<const int16_t*>(VA_MR_GAME_DATE_GLOB + 4u);
    int16_t g_year = *reinterpret_cast<const int16_t*>(VA_MR_GAME_DATE_GLOB + 6u);
    if (g_year < 2005 || g_year > 2150) g_year = static_cast<int>(era_start_year());
    // Before June 20 (day < 170, e.g. Feb 1 winter KO registration), the current season started in g_year - 1!
    int16_t ref_season_year = (g_day < 170) ? static_cast<int16_t>(g_year - 1) : g_year;

    // 3. Season-change flush + O(1) Cache fast path
    if (g_mr_hg_last_season_year != 0 && g_mr_hg_last_season_year != ref_season_year) {
        mr_hg_cache_clear();
    }
    g_mr_hg_last_season_year = ref_season_year;

    uint32_t slot = mr_hg_cache_hash(person_uid, target_club_uid, target_nat_uid, ref_season_year);
    auto& ce = g_mr_hg_cache[slot];
    if ((ce.flags & 1u) != 0u &&
        ce.person_uid == person_uid &&
        ce.target_club_uid == target_club_uid &&
        ce.target_nat_uid == target_nat_uid &&
        ce.ref_season_year == ref_season_year) {
        bool hit = (c->rule_type == 0x26u) ? ((ce.flags & 2u) != 0u) : ((ce.flags & 4u) != 0u);
        c->result = hit ? 1 : 0;
        return;
    }

    // 4. Extract PERSON fields via vtordisp -> person_sub (+0x100, exact match with 0x00A52440 / 0x00A02640)
    int32_t vtordisp = *reinterpret_cast<const int32_t*>(person_iface - 4);
    if (vtordisp < -0x400 || vtordisp > 0x400) return;
    const uint8_t* p = person_iface - vtordisp + 0x100;
    if (!is_plausible_ptr(p - 0xD8) || !is_plausible_ptr(p)) return;

    int16_t dob_day  = *reinterpret_cast<const int16_t*>(p - 0xB8);
    int16_t dob_year = *reinterpret_cast<const int16_t*>(p - 0xB6);
    if (dob_year < 1940 || dob_year > 2130) return;

    int16_t joined_club_yr = *reinterpret_cast<const int16_t*>(p - 0x7E); // [p - 0x84] SI_DATE + 6
    if (joined_club_yr < 1970 || joined_club_yr > 2150) joined_club_yr = 0;

    // Current player club & nation from [p - 0x8C] (TEAM*)
    int32_t cur_club_uid = 0;
    int32_t cur_club_nat = 0;
    void* cur_team = *reinterpret_cast<void* const*>(p - 0x8C);
    if (is_plausible_ptr(cur_team) && reinterpret_cast<const uint8_t*>(cur_team)[0x40] == 0u) {
        void* cur_club = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(cur_team) + 0x38);
        if (is_plausible_ptr(cur_club)) {
            cur_club_uid = safe_get_uid(cur_club);
            void* cnat = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(cur_club) + 0xDC);
            if (is_plausible_ptr(cnat)) cur_club_nat = safe_get_uid(cnat);
        }
    }

    // Player nationality via person_iface->vt[+0xB0]() (exact match with 0x00A5146F)
    int32_t player_nat_uid = 0;
    using PersonGetNatFn = void* (__thiscall*)(const void*);
    void* const* pvt = *reinterpret_cast<void* const* const*>(person_iface);
    if (is_plausible_ptr(pvt) && is_plausible_ptr(pvt[0xB0 / 4])) {
        void* pnat = reinterpret_cast<PersonGetNatFn>(pvt[0xB0 / 4])(person_iface);
        if (is_plausible_ptr(pnat)) player_nat_uid = safe_get_uid(pnat);
    }

    // 5. Collect ALL reserve/B/C-team UIDs directly from live CLUB->teams[] (0x00A1E0B0)!
    //    Automatically links Real Madrid Castilla (1737) & Real Madrid C (1738) -> Real Madrid (1736),
    //    Barcelona Atletic (1668) -> Barcelona (1708), Bayern II (103287) -> Bayern (915), etc.!
    int32_t extra_club_uids[16] = {};
    int extra_cnt = 0;
    const uint8_t* cb = reinterpret_cast<const uint8_t*>(club);
    int8_t tcnt = *reinterpret_cast<const int8_t*>(cb + 0x6C);
    if (tcnt > 0 && tcnt <= 16) {
        void* const* teams = *reinterpret_cast<void* const* const*>(cb + 0x68);
        if (is_plausible_ptr(teams)) {
            for (int i = 0; i < tcnt && extra_cnt < 16; ++i) {
                if (is_plausible_ptr(teams[i])) {
                    int32_t tuid = safe_get_uid(teams[i]);
                    if (tuid > 0 && tuid != target_club_uid) {
                        extra_club_uids[extra_cnt++] = tuid;
                    }
                }
            }
        }
    }

    // Determine whether player currently belongs to target_club (or any of its B/C teams!)
    bool at_target_now = (cur_club_uid == target_club_uid);
    if (!at_target_now && cur_club_uid > 0) {
        if (bteams_lookup_parent_uid(cur_club_uid) == target_club_uid) at_target_now = true;
        for (int k = 0; k < extra_cnt && !at_target_now; ++k) {
            if (cur_club_uid == extra_club_uids[k]) at_target_now = true;
        }
    }

    // 6. Load player's historical seasons from pl_hist_*.dat + append post-2024 in-game seasons!
    MrRawPlHistRow raw_rows[64];
    int n_raw = mr_plhist_load_raw(person_uid, raw_rows, 56);
    PlayerHistoryYearRec hist[64];
    int n_hist = 0;
    for (int i = 0; i < n_raw && n_hist < 56; ++i) {
        hist[n_hist].season_year  = raw_rows[i].season_year;
        hist[n_hist].club_uid     = raw_rows[i].club_uid;
        hist[n_hist].club_nat_uid = mr_resolve_club_nat_live_veh(raw_rows[i].club_uid);
        hist[n_hist].is_loan      = raw_rows[i].is_loan;
        ++n_hist;
    }
    const int sy_base = static_cast<int>(era_start_year());
    if (ref_season_year > sy_base && cur_club_uid > 0) {
        int start_y = (joined_club_yr > sy_base) ? joined_club_yr : sy_base;
        for (int y = start_y; y < ref_season_year && n_hist < 64; ++y) {
            bool dup = false;
            for (int j = 0; j < n_hist; ++j) {
                if (hist[j].season_year == y) { dup = true; break; }
            }
            if (!dup) {
                hist[n_hist].season_year  = static_cast<int16_t>(y);
                hist[n_hist].club_uid     = cur_club_uid;
                hist[n_hist].club_nat_uid = (cur_club_nat > 0) ? cur_club_nat : mr_resolve_club_nat_live_veh(cur_club_uid);
                hist[n_hist].is_loan      = false;
                ++n_hist;
            }
        }
    }

    // 7. Compute exact UEFA Art. 45 Homegrown status!
    HomegrownStatus st = mr_compute_homegrown_from_history(
        dob_year, target_club_uid, target_nat_uid, ref_season_year,
        hist, n_hist, joined_club_yr, player_nat_uid, 0,
        dob_day, extra_club_uids, extra_cnt, at_target_now, cur_club_nat);

    ce.person_uid      = person_uid;
    ce.target_club_uid = target_club_uid;
    ce.target_nat_uid  = target_nat_uid;
    ce.ref_season_year = ref_season_year;
    ce.flags           = static_cast<uint8_t>(1u | (st.is_hgc ? 2u : 0u) | (st.is_hgn ? 4u : 0u) | (st.is_list_b_eligible ? 8u : 0u));
    ce.club_yrs        = st.club_years_15_21;
    ce.nat_yrs         = st.nation_years_15_21;

    if (st.is_hgc) g_mr_live_hg_hgc_hits.fetch_add(1u, std::memory_order_relaxed);
    if (st.is_hgn) g_mr_live_hg_hgn_hits.fetch_add(1u, std::memory_order_relaxed);

    bool hit = (c->rule_type == 0x26u) ? st.is_hgc : st.is_hgn;
    c->result = hit ? 1 : 0;

    if (hit && g_mr_cfg.log_events && (ce.flags & 16u) == 0u) {
        ce.flags |= 16u;
        uint32_t ln = g_mr_hg_log_lines.fetch_add(1u, std::memory_order_relaxed);
        if (ln < 64u) {
            char cname[48] = {}, pname[64] = {};
            mr_read_obj_name_ascii(club, 0x20, cname, sizeof(cname));
            if (!cname[0]) mr_read_obj_name_ascii(club, 0x30, cname, sizeof(cname));
            mr_read_person_name_ascii(p, pname, sizeof(pname));
            log_newgame_diag("UEFA_HG_LIVE_EVAL #%u: club='%s'(uid=%d,bteams=%d) player='%s'(uid=%d,born=%d) yr=%d -> HGC=%d(%uy) HGN=%d(%uy) ListB=%d [rule=0x%02X]",
                             ln + 1u, cname[0] ? cname : "Club", target_club_uid, extra_cnt,
                             pname[0] ? pname : "Player", person_uid, static_cast<int>(dob_year),
                             static_cast<int>(ref_season_year),
                             st.is_hgc ? 1 : 0, static_cast<unsigned>(st.club_years_15_21),
                             st.is_hgn ? 1 : 0, static_cast<unsigned>(st.nation_years_15_21),
                             st.is_list_b_eligible ? 1 : 0, static_cast<unsigned>(c->rule_type));
        }
    }
}

// HOOK 6 (0x00A51080): Central native ACTUAL_PLAYER::evaluate_squad_rule(rule_type, team, arg3)
static int32_t __fastcall hook_mr_eval_squad_rule(void* player, void* /*edx*/,
                                                  uint32_t rule_type_u32, void* team, void* arg3) {
    if (!g_orig_mr_eval_squad_rule) return 0;
    uint8_t rule_type = static_cast<uint8_t>(rule_type_u32 & 0xFFu);
    if (rule_type != 0x26u && rule_type != 0x27u) {
        return g_orig_mr_eval_squad_rule(player, rule_type_u32, team, arg3);
    }
    int32_t orig = g_orig_mr_eval_squad_rule(player, rule_type_u32, team, arg3);
    if (orig != 0 || !g_mr_cfg.enabled || !g_mr_cfg.uefa_homegrown_enabled) {
        return orig;
    }
    g_mr_live_hg_eval_calls.fetch_add(1u, std::memory_order_relaxed);
    MrLiveHgEvalCtx ctx{ player, team, rule_type, 0 };
    if (run_guarded_call(&mr_eval_live_hg_inner, &ctx)) {
        return ctx.result;
    }
    return 0;
}

// Standalone DB-backed helper for x86 unit tests (exercises the EXACT same MrPlHistStore +
// mr_compute_homegrown_from_history pipeline used by hook_mr_eval_squad_rule!)
using MrTestClubNatFn = int32_t (*)(int32_t club_uid, void* user_ctx);
static inline HomegrownStatus mr_eval_player_hg_from_plhist_files(
    const char* db_dir,
    int32_t person_uid,
    int32_t birth_year,
    int32_t dob_day_of_year,
    int32_t player_nat_uid,
    int32_t target_club_uid,
    int32_t target_nat_uid,
    int32_t ref_season_year,
    int32_t joined_club_yr,
    const int32_t* extra_club_uids,
    int extra_club_count,
    MrTestClubNatFn club_nat_fn,
    void* club_nat_ctx) {
    HomegrownStatus empty{};
    if (!mr_plhist_ensure_loaded(db_dir)) return empty;
    MrRawPlHistRow raw_rows[64];
    int n_raw = mr_plhist_load_raw(person_uid, raw_rows, 64);
    PlayerHistoryYearRec hist[64];
    for (int i = 0; i < n_raw; ++i) {
        hist[i].season_year  = raw_rows[i].season_year;
        hist[i].club_uid     = raw_rows[i].club_uid;
        hist[i].club_nat_uid = club_nat_fn ? club_nat_fn(raw_rows[i].club_uid, club_nat_ctx) : 0;
        hist[i].is_loan      = raw_rows[i].is_loan;
    }
    return mr_compute_homegrown_from_history(
        birth_year, target_club_uid, target_nat_uid, ref_season_year,
        hist, n_raw, joined_club_yr, player_nat_uid, 0,
        dob_day_of_year, extra_club_uids, extra_club_count, true, target_nat_uid);
}

static void install_match_rules_v04_hooks() {
    match_rules_load_ini_config();
    g_mr_live_match_subs.reset_kickoff();
    g_mr_live_max_subs_side[0].store(static_cast<uint8_t>(g_mr_cfg.max_subs_regular), std::memory_order_relaxed);
    g_mr_live_max_subs_side[1].store(static_cast<uint8_t>(g_mr_cfg.max_subs_regular), std::memory_order_relaxed);
    if (!g_mr_cfg.enabled) {
        log_newgame_diag("MatchRules v0.4 (Module 35): disabled via [MatchRules] enabled=0 / FM2006_NO_MATCH_RULES=1");
        return;
    }

    bool ok_recv = false, ok_can = false, ok_sub = false, ok_et_sub = false;
    bool ok_eur = false, ok_hg_fn = false, ok_hg_imm = false, ok_reg = false, ok_viol = false, ok_eval = false;

    // 1. Live 5-in-3 Substitution Window Hooks:
    //    - 0x00648150 (MATCH_CONTROLLER::receive_human_tactics -> real Confirm commit!)
    //    - 0x00623480 (MATCH_TACTICS::can_make_more_subs -> UI 4th-window gate!)
    //    - 0x006264D0 (MATCH_TACTICS::make_sub -> drag guard!)
    //    - 0x008FF8FB (MATCH_INFO ET entry -> native +1 bonus sub to Home & Away tts+0xF78!)
    if (g_mr_cfg.five_subs_three_windows) {
        static const uint8_t exp_recv[6] = { 0x64, 0xA1, 0x00, 0x00, 0x00, 0x00 };
        g_orig_mr_recv_tactics = reinterpret_cast<MrRecvTacticsFn>(
            install_hook(VA_MR_RECV_TACTICS, exp_recv, sizeof(exp_recv),
                         reinterpret_cast<void*>(&hook_mr_recv_tactics), true));
        ok_recv = (g_orig_mr_recv_tactics != nullptr);

        static const uint8_t exp_can[7] = { 0x56, 0x8B, 0xF1, 0x80, 0x7E, 0x24, 0x00 };
        g_orig_mr_can_more_subs = reinterpret_cast<MrCanMoreSubsFn>(
            install_hook(VA_MR_CAN_MORE_SUBS, exp_can, sizeof(exp_can),
                         reinterpret_cast<void*>(&hook_mr_can_more_subs), true));
        ok_can = (g_orig_mr_can_more_subs != nullptr);

        static const uint8_t exp_sub[6] = { 0x64, 0xA1, 0x00, 0x00, 0x00, 0x00 };
        g_orig_mr_make_sub = reinterpret_cast<MrMakeSubFn>(
            install_hook(VA_MR_MAKE_SUB, exp_sub, sizeof(exp_sub),
                         reinterpret_cast<void*>(&hook_mr_make_sub), true));
        ok_sub = (g_orig_mr_make_sub != nullptr);

        if (g_mr_cfg.extra_time_bonus_sub) {
            static const uint8_t exp_et[7] = { 0x0F, 0xBE, 0x46, 0x44, 0x83, 0xC0, 0xF5 };
            if (verify_bytes(VA_MR_ET_BONUS_SUB, exp_et, sizeof(exp_et))) {
                uint8_t pat_et[7] = { 0xE9, 0, 0, 0, 0, 0x90, 0x90 };
                int32_t rel = static_cast<int32_t>(
                    reinterpret_cast<uintptr_t>(&mr_et_bonus_sub_stub) - (VA_MR_ET_BONUS_SUB + 5u));
                memcpy(pat_et + 1, &rel, 4);
                ok_et_sub = patch_code_bytes(VA_MR_ET_BONUS_SUB, pat_et, sizeof(pat_et));
            }
        }
    }

    // 2. Live UEFA Homegrown List A (25) / HGC (4) / HGN (8) / List B Hooks (UCL + UEL + UECL!)
    if (g_mr_cfg.uefa_homegrown_enabled) {
        static const uint8_t exp_eur[5] = { 0x8A, 0x44, 0x24, 0x04, 0x56 };
        g_orig_mr_eur_fix_rules = reinterpret_cast<MrEurFixRulesFn>(
            install_hook(VA_MR_EUR_FIX_RULES, exp_eur, sizeof(exp_eur),
                         reinterpret_cast<void*>(&hook_mr_eur_fix_rules), true));
        ok_eur = (g_orig_mr_eur_fix_rules != nullptr);

        static const uint8_t exp_hg[6] = { 0x64, 0xA1, 0x00, 0x00, 0x00, 0x00 };
        g_orig_mr_uefa_hg_rules = reinterpret_cast<MrUefaHgRulesFn>(
            install_hook(VA_MR_UEFA_HG_RULES, exp_hg, sizeof(exp_hg),
                         reinterpret_cast<void*>(&hook_mr_uefa_hg_rules), true));
        ok_hg_fn = (g_orig_mr_uefa_hg_rules != nullptr);

        static const uint8_t exp_reg[7] = { 0x6A, 0xFF, 0x68, 0x38, 0x96, 0xDE, 0x00 };
        g_orig_mr_add_squad_reg = reinterpret_cast<MrAddSquadRegFn>(
            install_hook(VA_MR_ADD_SQUAD_REG, exp_reg, sizeof(exp_reg),
                         reinterpret_cast<void*>(&hook_mr_add_squad_reg), true));
        ok_reg = (g_orig_mr_add_squad_reg != nullptr);

        static const uint8_t exp_viol[7] = { 0x6A, 0xFF, 0x68, 0x68, 0x4F, 0xDE, 0x00 };
        g_orig_mr_rule_viol = reinterpret_cast<MrRuleViolationFn>(
            install_hook(VA_MR_RULE_VIOLATION, exp_viol, sizeof(exp_viol),
                         reinterpret_cast<void*>(&hook_mr_rule_violation), true));
        ok_viol = (g_orig_mr_rule_viol != nullptr);

        static const uint8_t exp_eval[6] = { 0x64, 0xA1, 0x00, 0x00, 0x00, 0x00 };
        g_orig_mr_eval_squad_rule = reinterpret_cast<MrEvalSquadRuleFn>(
            install_hook(VA_MR_EVAL_SQUAD_RULE, exp_eval, sizeof(exp_eval),
                         reinterpret_cast<void*>(&hook_mr_eval_squad_rule), true));
        ok_eval = (g_orig_mr_eval_squad_rule != nullptr);

        static const uint8_t exp_hg_seq[29] = {
            0x6A, 0x00, 0x6A, 0x01, 0x6A, 0x04, 0x6A, 0x26, 0x8B, 0xCE, 0xE8, 0x6A, 0x2A, 0xEF, 0xFF,
            0x6A, 0x00, 0x6A, 0x01, 0x6A, 0x08, 0x8B, 0xCE, 0x6A, 0x27, 0xE8, 0x5B, 0x2A, 0xEF
        };
        if (verify_bytes(VA_MR_UEFA_HG_PATCH, exp_hg_seq, sizeof(exp_hg_seq))) {
            uint8_t hgc_v = static_cast<uint8_t>(g_mr_cfg.uefa_min_hgc < 0 ? 0 : (g_mr_cfg.uefa_min_hgc > 12 ? 12 : g_mr_cfg.uefa_min_hgc));
            int tot_i = g_mr_cfg.uefa_min_hgc + g_mr_cfg.uefa_min_hgn;
            uint8_t hgt_v = static_cast<uint8_t>(tot_i < hgc_v ? hgc_v : (tot_i > 16 ? 16 : tot_i));
            if (hgc_v != 4u) patch_code_bytes(VA_MR_UEFA_HG_PATCH + 5u,  &hgc_v, 1);
            if (hgt_v != 8u) patch_code_bytes(VA_MR_UEFA_HG_PATCH + 20u, &hgt_v, 1);
            ok_hg_imm = true;
        }
    }

    log_newgame_diag("MatchRules v0.4 (Module 35): installed (recv=0x648150:%d can=0x623480:%d sub=0x6264D0:%d et_sub=0x8FF8FB:%d | eur=0xB668A0:%d hg=0xB660E0:%d imm=%d reg=0xAE03B0:%d viol=0xA578B0:%d eval=0xA51080:%d | 5in3=%d/%d | UEFA_HG=%d+%d/%d)",
                     ok_recv ? 1 : 0, ok_can ? 1 : 0, ok_sub ? 1 : 0, ok_et_sub ? 1 : 0,
                     ok_eur ? 1 : 0, ok_hg_fn ? 1 : 0, ok_hg_imm ? 1 : 0, ok_reg ? 1 : 0, ok_viol ? 1 : 0, ok_eval ? 1 : 0,
                     g_mr_cfg.max_subs_regular, g_mr_cfg.max_windows_regular,
                     g_mr_cfg.uefa_min_hgc, g_mr_cfg.uefa_min_hgn, g_mr_cfg.uefa_list_a_max);
}

// Env-gated (FM2006_ERA_VERIFY_DUMP=1) live in-memory verification snapshot for multi-era QA.
// Strictly NO-OP unless FM2006_ERA_VERIFY_DUMP=1 is set in the process environment.
struct EraLiveDumpCtx {
    uint16_t    cur_year;
    uint16_t    cur_doy;
    const char* trigger;
};

static void __cdecl era_dump_live_verification_inner(void* raw) {
    const auto* ctx = reinterpret_cast<const EraLiveDumpCtx*>(raw);
    log_newgame_diag("ERA_VERIFY_SNAPSHOT_BEGIN: profile=%s loaded_srv=%s start_year=%u cur=%u doy=%u trigger=%s db_redirects=%u db_reloads=%u",
                     g_era.profile_id,
                     g_era_loaded_srv_profile[0] ? g_era_loaded_srv_profile : "none",
                     static_cast<unsigned>(g_era.start_year),
                     static_cast<unsigned>(ctx->cur_year), static_cast<unsigned>(ctx->cur_doy),
                     ctx->trigger ? ctx->trigger : "?",
                     static_cast<unsigned>(g_era_db_redirects.load(std::memory_order_relaxed)),
                     static_cast<unsigned>(g_era_db_reloads.load(std::memory_order_relaxed)));

    DbTable* club_db = *reinterpret_cast<DbTable**>(VA_CLUB_DB_PTR);
    DbTable* team_db = *reinterpret_cast<DbTable**>(VA_TEAM_DB_PTR);
    DbTable* comp_db = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
    DbTable* ch_db   = *reinterpret_cast<DbTable**>(VA_COMP_HISTORY_DB_PTR);
    DbTable* pers_db = *reinterpret_cast<DbTable**>(0x014EAA20u + 0x34u);

    // 1. Premier League (UID 11) 20-club roster from live TEAM_DB (team_type==0 && div_uid==11)
    if (is_plausible_ptr(team_db) && is_plausible_ptr(team_db->arr) && is_plausible_ptr(team_db->arr->data)) {
        char pl_buf[1536] = {};
        size_t pos = 0u;
        int pl_cnt = 0;
        StepArray* tarr = team_db->arr;
        for (int32_t i = 0; i < tarr->count; ++i) {
            uint8_t* tm = reinterpret_cast<uint8_t*>(get_array_elem(tarr, i));
            if (!is_plausible_ptr(tm)) continue;
            if (tm[0x40] != 0u || tm[0x41] != 0u) continue;
            void* div = *reinterpret_cast<void**>(tm + 0x54);
            if (!is_plausible_ptr(div) || safe_get_uid(div) != 11) continue;
            void* cl = *reinterpret_cast<void**>(tm + 0x38);
            if (!is_plausible_ptr(cl)) continue;
            char cname[64] = {};
            read_club_best_name(cl, cname, sizeof(cname));
            int32_t cuid = safe_get_uid(cl);
            pos += static_cast<size_t>(snprintf(pl_buf + pos, sizeof(pl_buf) - pos, "%s%s(%d)",
                                                pl_cnt ? ", " : "", cname[0] ? cname : "?", static_cast<int>(cuid)));
            ++pl_cnt;
            if (pos + 48u >= sizeof(pl_buf)) break;
        }
        log_newgame_diag("ERA_VERIFY_PL_ROSTER (%d clubs): %s", pl_cnt, pl_buf);
    }

    // 2. Liverpool (UID 676) live squad + James Milner & Lamine Yamal lookup from PERSON_DB
    void* liv_club = (is_plausible_ptr(club_db)) ? hook_find_by_uid(club_db, nullptr, 676) : nullptr;
    int32_t milner_uid = 0, yamal_uid = 0, salah_uid = 0;
    if (is_plausible_ptr(pers_db) && is_plausible_ptr(pers_db->arr) && is_plausible_ptr(pers_db->arr->data)) {
        char liv_buf[2048] = {};
        size_t lpos = 0u;
        int liv_cnt = 0;
        StepArray* parr = pers_db->arr;
        using PersonGetClubFn = void* (__thiscall*)(void*);
        auto get_club = reinterpret_cast<PersonGetClubFn>(0x00A4F4F0u);
        for (int32_t i = 0; i < parr->count; ++i) {
            void* p = get_array_elem(parr, i);
            if (!is_plausible_ptr(p)) continue;
            void* pc = get_club(p);
            char pname[64] = {};
            if (liv_club && pc == liv_club) {
                mr_read_person_name_ascii(reinterpret_cast<const uint8_t*>(p), pname, sizeof(pname));
                int32_t puid = safe_get_uid(p);
                void** pvt = *reinterpret_cast<void***>(p);
                bool has_player = false;
                if (is_plausible_ptr(pvt)) {
                    using GetPlayerFn = void* (__thiscall*)(void*);
                    has_player = (reinterpret_cast<GetPlayerFn>(pvt[0x274 / 4])(p) != nullptr);
                }
                if (has_player) {
                    ++liv_cnt;
                    if (lpos + 64u < sizeof(liv_buf)) {
                        lpos += static_cast<size_t>(snprintf(liv_buf + lpos, sizeof(liv_buf) - lpos, "%s%s(%d)",
                                                             liv_cnt > 1 ? ", " : "", pname[0] ? pname : "?", static_cast<int>(puid)));
                    }
                }
            }
            if (milner_uid == 0 || yamal_uid == 0 || salah_uid == 0) {
                int32_t puid = safe_get_uid(p);
                if (puid == 98028755) salah_uid = puid;
                if (pname[0] == '\0') mr_read_person_name_ascii(reinterpret_cast<const uint8_t*>(p), pname, sizeof(pname));
                if (milner_uid == 0 && _stricmp(pname, "James Milner") == 0) milner_uid = puid;
                if (yamal_uid  == 0 && strstr(pname, "Yamal") != nullptr)    yamal_uid  = puid;
            }
        }
        log_newgame_diag("ERA_VERIFY_LIVERPOOL_SQUAD (%d players): %s", liv_cnt, liv_buf);
    }

    // 3. UCL (1301394) & FIFA World Cup (1301385) COMP_HISTORY (recent entries >= 2018)
    if (is_plausible_ptr(ch_db) && is_plausible_ptr(ch_db->arr) && is_plausible_ptr(ch_db->arr->data)) {
        char ucl_h[768] = {}, wc_h[768] = {};
        size_t up = 0u, wp = 0u;
        StepArray* harr = ch_db->arr;
        for (int32_t i = 0; i < harr->count; ++i) {
            uint8_t* h = reinterpret_cast<uint8_t*>(get_array_elem(harr, i));
            if (!is_plausible_ptr(h)) continue;
            void* comp = *reinterpret_cast<void**>(h + 0x1C);
            if (!is_plausible_ptr(comp)) continue;
            int32_t cuid = safe_get_uid(comp);
            if (cuid != 1301394 && cuid != 1301385) continue;
            int16_t yr = *reinterpret_cast<const int16_t*>(h + 0x20);
            if (yr < 2018) continue;
            auto get_tm_owner_name = [](void* tm, char* out, size_t cap) -> int32_t {
                out[0] = '\0';
                if (!is_plausible_ptr(tm)) return 0;
                uint8_t* tb = reinterpret_cast<uint8_t*>(tm);
                void* own = *reinterpret_cast<void**>(tb + 0x38);
                if (!is_plausible_ptr(own)) return 0;
                if (tb[0x40] == 0u) read_club_best_name(own, out, cap);
                else mr_read_obj_name_ascii(own, 0x20, out, cap);
                return safe_get_uid(own);
            };
            char wn[48] = {}, rn[48] = {};
            int32_t wuid = get_tm_owner_name(*reinterpret_cast<void**>(h + 0x24), wn, sizeof(wn));
            int32_t ruid = get_tm_owner_name(*reinterpret_cast<void**>(h + 0x28), rn, sizeof(rn));
            if (cuid == 1301394 && up + 80u < sizeof(ucl_h)) {
                up += static_cast<size_t>(snprintf(ucl_h + up, sizeof(ucl_h) - up, "%s%d:%s(%d)>%s(%d)",
                                                   up ? " | " : "", static_cast<int>(yr),
                                                   wn[0] ? wn : "?", static_cast<int>(wuid),
                                                   rn[0] ? rn : "?", static_cast<int>(ruid)));
            } else if (cuid == 1301385 && wp + 80u < sizeof(wc_h)) {
                wp += static_cast<size_t>(snprintf(wc_h + wp, sizeof(wc_h) - wp, "%s%d:%s(%d)>%s(%d)",
                                                   wp ? " | " : "", static_cast<int>(yr),
                                                   wn[0] ? wn : "?", static_cast<int>(wuid),
                                                   rn[0] ? rn : "?", static_cast<int>(ruid)));
            }
        }
        log_newgame_diag("ERA_VERIFY_UCL_HISTORY (>=2018): %s", ucl_h[0] ? ucl_h : "NONE");
        log_newgame_diag("ERA_VERIFY_WC_HISTORY (>=2018): %s", wc_h[0] ? wc_h : "NONE");
    }

    // 4. Live WC_WORLD_CUP (1301385) state: year (+0x9C), qualified teams ([wc+0x120])
    if (is_plausible_ptr(comp_db)) {
        void* wc = hook_find_by_uid(comp_db, nullptr, 1301385);
        if (is_plausible_ptr(wc)) {
            uint8_t* wb = reinterpret_cast<uint8_t*>(wc);
            uint16_t wc_yr = *reinterpret_cast<const uint16_t*>(wb + 0x9C);
            int16_t qcnt   = *reinterpret_cast<const int16_t*>(wb + 0x120);
            char qbuf[512] = {};
            size_t qp = 0u;
            if (qcnt > 0 && qcnt <= 256) {
                void* qvec = wb + 0x118;
                void** qvt = *reinterpret_cast<void***>(qvec);
                if (is_plausible_ptr(qvt)) {
                    using VecGetFn = void* (__thiscall*)(void*, int);
                    auto qget = reinterpret_cast<VecGetFn>(qvt[10]);
                    for (int i = 0; i < qcnt && i < 16 && qp + 32u < sizeof(qbuf); ++i) {
                        uint8_t* ent = reinterpret_cast<uint8_t*>(qget(qvec, i));
                        void* tm = is_plausible_ptr(ent) ? *reinterpret_cast<void**>(ent) : nullptr;
                        void* own = is_plausible_ptr(tm) ? *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(tm) + 0x38) : nullptr;
                        char nn[32] = {};
                        if (is_plausible_ptr(own)) mr_read_obj_name_ascii(own, 0x20, nn, sizeof(nn));
                        qp += static_cast<size_t>(snprintf(qbuf + qp, sizeof(qbuf) - qp, "%s%s(%d)",
                                                           i ? "," : "", nn[0] ? nn : "?", safe_get_uid(own)));
                    }
                }
            }
            log_newgame_diag("ERA_VERIFY_WC_LIVE: next_yr=%u qcnt=%d first_q=[%s]",
                             static_cast<unsigned>(wc_yr), static_cast<int>(qcnt), qbuf);
        }
    }

    // 5. Active pl_hist verification (James Milner, Lamine Yamal, Mohamed Salah)
    auto dump_plhist = [&](const char* label, int32_t uid) {
        if (uid <= 0) {
            log_newgame_diag("ERA_VERIFY_PLHIST (%s): NOT_FOUND_IN_PERSON_DB", label);
            return;
        }
        MrRawPlHistRow rows[48] = {};
        int nr = mr_plhist_load_raw(uid, rows, 48);
        char hb[768] = {};
        size_t hp = 0u;
        int start = (nr > 8) ? (nr - 8) : 0;
        for (int i = start; i < nr && hp + 40u < sizeof(hb); ++i) {
            hp += static_cast<size_t>(snprintf(hb + hp, sizeof(hb) - hp, "%s%d:club=%d",
                                               i > start ? "," : "",
                                               static_cast<int>(rows[i].season_year),
                                               static_cast<int>(rows[i].club_uid)));
        }
        log_newgame_diag("ERA_VERIFY_PLHIST (%s uid=%d total=%d idx_cnt=%u): last=[%s]",
                         label, static_cast<int>(uid), nr,
                         static_cast<unsigned>(g_mr_plhist.index_count), hb);
    };
    dump_plhist("James Milner", milner_uid);
    dump_plhist("Lamine Yamal", yamal_uid);
    dump_plhist("Mohamed Salah", salah_uid);
    log_newgame_diag("ERA_VERIFY_SNAPSHOT_END");
}

static void era_maybe_dump_live_verification_snapshot(uint16_t cur_year, uint16_t cur_doy, const char* trigger) {
    char env[16] = {};
    if (GetEnvironmentVariableA("FM2006_ERA_VERIFY_DUMP", env, sizeof(env)) == 0 || env[0] != '1') return;
    EraLiveDumpCtx ctx{ cur_year, cur_doy, trigger };
    run_guarded_call(&era_dump_live_verification_inner, &ctx);
}
