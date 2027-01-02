// =============================================================================
// Module 48: Multi-Era Timeline Rules, Historical Hosts, Geopolitical Evolution
//            (SCG -> SRB + MNE 2006, GIB 2013, KOS 2016) & Historical Regens
// =============================================================================
// 100% CC0 clean-room engine module for exp/multi-era Phase 1+.
//   * Strictly gated by g_era.start_year / current in-game year (ZERO impact on
//     existing 2024/25 and 2026/27 saves!).
//   * Pure unit-testable core functions for every rule, host lookup, co-host
//     safety check, dormant nation guard, SCG->SRB+MNE migration, and
//     historical regen scheduler / Small-DB star fallback.
//   * Zero edits to .fm binary save format (spawned regen UIDs & timeline flags
//     persisted atomically in <save>.fm.regens.json alongside .profile.json).
// =============================================================================
#pragma once
#define FM2006_ERA_TIMELINE_RULES_INCLUDED 1

#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <atomic>

// Forward hooks implemented in historical_events_mod.h (Module 50)
static inline void     hist_events_reset_runtime_state();
static inline uint32_t hist_events_get_takeover_mask();
static inline uint32_t hist_events_get_rename_mask();
static inline void     hist_events_set_masks_from_sidecar(uint32_t to_mask, uint32_t rn_mask);
static void            hist_events_on_date_tick_live(uint16_t cur_year, uint8_t cur_month, uint8_t cur_day);
static void            hist_events_reapply_renames_live();
static inline bool     hist_events_renames_enabled();

// =============================================================================
// 1. Competition & Nation UID Constants (Binary-Verified on Stock FM 2006 DB)
// =============================================================================
static constexpr uint32_t ET_COMP_WORLD_CUP    = 1301385u;
static constexpr uint32_t ET_COMP_EURO_CHAMP   = 1301388u;
static constexpr uint32_t ET_COMP_CONFED_NL    = 131306u;
static constexpr uint32_t ET_COMP_COPA_AMERICA = 1301389u;
static constexpr uint32_t ET_COMP_AFCON        = 1301390u;
static constexpr uint32_t ET_COMP_ASIAN_CUP    = 102414u;
static constexpr uint32_t ET_COMP_GOLD_CUP     = 145509u;
static constexpr uint32_t ET_COMP_OFC_NATIONS  = 129986u;
static constexpr uint32_t ET_COMP_OLYMPICS     = 1301387u;
static constexpr uint32_t ET_COMP_EURO_U21     = 150783u;
static constexpr uint32_t ET_COMP_EURO_U19     = 150786u;
static constexpr uint32_t ET_COMP_UCL          = 1301394u;
static constexpr uint32_t ET_COMP_UEFA_CUP_UEL = 1301396u;
static constexpr uint32_t ET_COMP_INTERTOTO    = 1301398u; // UECL host in modern eras
static constexpr uint32_t ET_COMP_CLUB_WC      = 121092u;  // FIFA Club World Championship (2005) -> FIFA Club World Cup (2006+)
static constexpr uint32_t ET_COMP_ENG_LG_CUP   = 1301427u; // Football League Cup (<2016) -> EFL Cup (2016+)
static constexpr uint32_t ET_COMP_GER_SUPERCUP = 109135u;  // DFB-Ligapokal (<2010) -> DFL-Supercup (>=2010)
static constexpr uint32_t ET_COMP_YUG_FIRST    = 132321u;  // Prva Liga SCG (<Jul 2006) -> Serbian SuperLiga (>=Jul 2006)
static constexpr uint32_t ET_COMP_YUG_SRB_D2   = 5776050u; // Serbian First League (20 teams)
static constexpr uint32_t ET_COMP_YUG_MNE_D1   = 5745020u; // Montenegrin First League -> Prva CFL Montenegro (10 teams)
static constexpr uint32_t ET_COMP_YUG_MNE_D2   = 5754888u; // Montenegrin Second League (12+ teams)
static constexpr uint32_t ET_COMP_YUG_LOWER    = 132323u;  // SCG Lower League (inactive reserve pool)
static constexpr uint32_t ET_COMP_KOS_SUPERLIGA = 8351580u; // Dardanian Superliga -> Kosovo Superliga (>=May 2016)

static constexpr int32_t  ET_NAT_SCG_SRB       = 802;
static constexpr int32_t  ET_NAT_MONTENEGRO    = 68002127;
static constexpr int32_t  ET_NAT_KOSOVO        = 68002128;
static constexpr int32_t  ET_NAT_GIBRALTAR     = 68002129;

static constexpr int32_t  ET_STAD_POD_GORICOM  = 1301371;
static constexpr int32_t  ET_STAD_FADIL_VOKRRI = 120782;

// Binary-verified FM 2006 (6.0.2f72973) addresses
static constexpr uintptr_t VA_ET_ADD_HOST_FOR_YEAR  = 0x00B50C70u; // HOST_COMP_INFO::add_host_for_year(u16 yr, HOST_COMP_CHOICE*)
static constexpr uintptr_t VA_ET_FIND_NATION_UID    = 0x00582440u; // DB_TABLE::find_by_uid
static constexpr uintptr_t VA_ET_DB_FIND_OR_ADD_NM  = 0x009EF400u; // DATABASE::find_or_add_person_name(table_kind, SI_STRING*, NATION*)
static constexpr uintptr_t VA_ET_DB_ON_NAME_CHANGED = 0x009E2580u; // DATABASE::on_name_changed(DB_OBJECT*)
static constexpr uintptr_t VA_ET_REGEN_NEW_PLAYER   = 0x00775B90u; // REGENERATION_MANAGER::regenerate_new_player (7B: 6A FF 68 94 62 DC 00)
static constexpr uintptr_t VA_ET_SI_STR_CTOR_WCHAR  = 0x00C52090u; // SI_STRING::ctor_wchar(const wchar_t*)
static constexpr uintptr_t VA_ET_SI_STR_DTOR        = 0x00C50B30u; // SI_STRING::dtor()
static constexpr uintptr_t VA_ET_SI_DATE_CTOR       = 0x00C561B0u; // SI_DATE::ctor(doy, year)
static constexpr uintptr_t VA_ET_SI_DATE_COPY       = 0x004010F0u; // SI_DATE::operator=(tmp_ret, src)
static constexpr uintptr_t VA_ET_SI_NULL_DATE       = 0x014ED67Cu; // Static null SI_DATE
static constexpr uintptr_t VA_ET_GAME_SERVER_PTR    = 0x014EB678u; // GAME_SERVER* (+0x5EC = NATIONAL_TEAM_MGR*)
static constexpr uintptr_t VA_ET_NT_REBUILD_POOLS   = 0x00B1DBF0u; // NATIONAL_TEAM_MGR::rebuild_all_national_pools()
static constexpr uintptr_t VA_ET_NT_SELECT_SQUAD    = 0x00B21410u; // NATIONAL_TEAM_MGR::select_squad(team, a2, a3, a4)
static constexpr uintptr_t VA_ET_NT_IS_HUMAN_TEAM   = 0x00B1B1D0u; // NATIONAL_TEAM_MGR::is_human_managed(team)
static constexpr uintptr_t VA_ET_CUP_SETUP_FIX_RULE = 0x00B43020u; // CUP_STAGE::setup_fixture_rules(fix_core, rnd, leg) (8B: 6A FF 64 A1 00 00 00 00)
static constexpr uintptr_t VA_ET_YUG_D2_GET_PROMO   = 0x00BA4BC0u; // YUG_SECOND_DIVISION::get_promo_count() (5B: 56 8B F1 8B 06)
static constexpr uintptr_t VA_ET_YUG_D2_SLOT71      = 0x00BA8E00u; // YUG_SECOND_DIVISION::slot71_setup(stage, *n_teams) (6B: 8A 44 24 04 84 C0)
static constexpr uintptr_t VA_ET_EUR_SEED_SETUP_YR  = 0x00B662D0u; // EUR_SEEDING::setup_year() (7B: 6A FF 68 EB 09 DF 00)
static constexpr uintptr_t VA_ET_EUR_SEED_FIND_NAT  = 0x00B5EB60u; // EUR_SEEDING::find_nation_entry(NATION*) (5B: 53 66 8B 59 50)
static constexpr uintptr_t VA_ET_COPA_VALID_YEAR    = 0x00C28910u; // COPA_AMERICA::vtbl[+0x150] is_valid_year (7B: 66 8B 81 9C 00 00 00)
static constexpr uintptr_t VA_ET_EURO_SETUP_GROUPS  = 0x00C2A630u; // EURO_CHAMP::setup_groups (7B: 6A FF 68 73 AD DF 00)
static constexpr uintptr_t VA_ET_CLUB_DB_PTR        = 0x014EAA30u; // Global CLUB_DB*
static constexpr uintptr_t VA_ET_TEAM_SET_CONT_COMP = 0x00A1CE50u; // TEAM_BASE::set_continental_comp(COMP*)
static constexpr uintptr_t VA_ET_TEAM_SET_CONT_RND  = 0x00A1CE60u; // TEAM_BASE::set_continental_round(u8 rnd)
// Binary-verified FM 2006 (6.0.2f72973) Club Transfer / Contract / Career History APIs
// (verified directly from REGENERATION_MANAGER::regenerate_new_player 0x00779430..0x00779669 & CONTRACT_MANAGER 0x007DC9A0..0x007DD1E5)
static constexpr uintptr_t VA_ET_CRT_NEW_OBJ        = 0x00C4E070u; // operator new (FULL_CONTRACT size 0x70)
static constexpr uintptr_t VA_ET_POOL_NEW_OBJ       = 0x00A3BB00u; // pool operator new (PLAYER_HISTORY size 0x24)
static constexpr uintptr_t VA_ET_FULL_CT_CTOR       = 0x0053F1E0u; // FULL_CONTRACT::ctor (vt=0x00EB3954)
static constexpr uintptr_t VA_ET_FULL_CT_SET_EXP    = 0x0053ED20u; // FULL_CONTRACT::set_expiry(const SI_DATE*)
static constexpr uintptr_t VA_ET_PERSON_ADD_CT      = 0x00A52790u; // PERSON_DATA::add_contract(CONTRACT*)
static constexpr uintptr_t VA_ET_CONTRACT_MGR       = 0x01330C38u; // g_CONTRACT_MANAGER
static constexpr uintptr_t VA_ET_RELEASE_ON_FREE    = 0x007DD0D0u; // CONTRACT_MANAGER::release_person_on_free(PERSON*, TEAM*, u8 send_news)
static constexpr uintptr_t VA_ET_PL_HIST_CTOR       = 0x00773290u; // PLAYER_HISTORY::ctor (vt=0x010B697C, clean empty career)
static constexpr uintptr_t VA_ET_PL_HIST_DB_PTR     = 0x014EAA58u; // g_player_history_db*
static constexpr uintptr_t VA_ET_PERSON_INIT_HIST   = 0x00A54B10u; // PERSON_DATA::init_career_history(const SI_DATE* now, void* rng)
static constexpr uintptr_t VA_ET_PSI_CLEAR          = 0x00AB14F0u; // PLAYER_STATS_INFO::clear() (wipes current-season stats +0x14..+0x28)
static constexpr uintptr_t VA_ET_PSI_VTBL           = 0x0110DDA0u; // PLAYER_STATS_INFO primary vtable (+0x10 = hist_id, -1 = none)
static constexpr uintptr_t VA_ET_ACTUAL_PLAYER_VTBL = 0x010F12F4u; // ACTUAL_PLAYER primary vtable (+0x3C = PSI*, +0x92 = weight_kg u16, +0x94 = height_cm u16)
static constexpr uintptr_t VA_ET_ACT_PL_NONPL_VTBL  = 0x0110AFECu; // ACTUAL_PLAYER_AND_NON_PLAYER primary vtable (same +0x3C/+0x92/+0x94 layout)
static constexpr uintptr_t VA_ET_CUR_DATE_PTR       = 0x014EAB34u; // Global current SI_DATE
static constexpr uintptr_t VA_ET_GLOBAL_RNG_PTR     = 0x014EC000u; // Global RNG instance

// Pure unit-testable helpers for Historical Legend reshaping & portrait/history integrity:
//   - PERSON+0x1C bit 0x40 is FM 2006's IS_NEWGEN / SUPPRESS_UID_PORTRAIT flag (verified @ 0x00A25579:
//     `mov al,[esi+0x1C]; shr eax,6; test al,1; jnz skip_portrait`). NEVER set bit 0x40 on real/legend people!
static inline void era_unblock_person_portrait_bit_pure(uint8_t* person_flags_1c) {
    if (!person_flags_1c) return;
    *person_flags_1c &= static_cast<uint8_t>(~0x40u);
}

// Writes real height_cm (+0x94 uint16) & weight_kg (+0x92 uint16) onto ACTUAL_PLAYER / ACTUAL_PLAYER_AND_NON_PLAYER
static inline bool era_apply_actual_player_hw_pure(uint8_t* actual_player, uint8_t height_cm, uint8_t weight_kg) {
    if (!actual_player) return false;
    bool wrote = false;
    if (weight_kg >= 45u && weight_kg <= 125u) {
        *reinterpret_cast<uint16_t*>(actual_player + 0x92u) = static_cast<uint16_t>(weight_kg);
        wrote = true;
    }
    if (height_cm >= 150u && height_cm <= 212u) {
        *reinterpret_cast<uint16_t*>(actual_player + 0x94u) = static_cast<uint16_t>(height_cm);
        wrote = true;
    }
    return wrote;
}

// Detaches donor runtime career history (`player_stats_hist_dt.cmt`) from PLAYER_STATS_INFO (+0x10 = hist_id = -1)
static inline bool era_detach_psi_donor_history_pure(uint8_t* psi_bytes) {
    if (!psi_bytes) return false;
    *reinterpret_cast<int32_t*>(psi_bytes + 0x10u) = -1;
    return true;
}

// Returns true iff PLAYER_STATS_INFO has a non-negative runtime hist_id (+0x10 >= 0) AND zero current-season
// match-stat subobjects (+0x14..+0x28 all NULL), identifying untouched donor-released phantom rows on load.
static inline bool era_psi_has_zero_current_stats_pure(const uint8_t* psi_bytes) {
    if (!psi_bytes) return false;
    if (*reinterpret_cast<const int32_t*>(psi_bytes + 0x10u) < 0) return false;
    const void* const* slots = reinterpret_cast<const void* const*>(psi_bytes + 0x14u);
    for (int i = 0; i < 6; ++i) {
        if (slots[i] != nullptr) return false;
    }
    return true;
}

static bool g_et_post_load_heal_pending = false;
static void era_maybe_heal_spawned_legends_post_load_live();

// =============================================================================
// 1B. Exact Calendar & Dormant Nation Guard Helpers (Pure, Unit-Testable)
// =============================================================================
static inline bool era_is_leap_year_pure(uint16_t y) {
    return ((y % 4u) == 0u && ((y % 100u) != 0u || (y % 400u) == 0u));
}

static inline void era_doy_to_month_day_pure(uint16_t year, uint16_t doy0,
                                             uint8_t* out_month, uint8_t* out_day) {
    const uint8_t mdays[12] = {
        31u, static_cast<uint8_t>(era_is_leap_year_pure(year) ? 29u : 28u),
        31u, 30u, 31u, 30u, 31u, 31u, 30u, 31u, 30u, 31u
    };
    uint16_t rem = doy0;
    for (uint8_t m = 0u; m < 12u; ++m) {
        if (rem < mdays[m]) {
            if (out_month) *out_month = static_cast<uint8_t>(m + 1u);
            if (out_day)   *out_day   = static_cast<uint8_t>(rem + 1u);
            return;
        }
        rem = static_cast<uint16_t>(rem - mdays[m]);
    }
    if (out_month) *out_month = 12u;
    if (out_day)   *out_day   = 31u;
}

static inline uint32_t era_pack_ymd_pure(uint16_t y, uint8_t m, uint8_t d) {
    return (static_cast<uint32_t>(y) * 10000u) +
           (static_cast<uint32_t>(m) * 100u) +
           static_cast<uint32_t>(d);
}

// Pure historical dormant-nation guard:
//   - 2024/25 & 2026/27 (start_year >= 2024): ALWAYS false (ZERO impact!)
//   - MNE (68002127): dormant while start_year <= 2005 && date < 2006-07-01
//   - GIB (68002129): dormant while start_year <= 2012 && date < 2013-05-24
//   - KOS (68002128): dormant while start_year <= 2015 && date < 2016-05-03
static inline bool era_is_nation_dormant_pure(int32_t  nat_uid,
                                              uint16_t start_year,
                                              uint16_t cur_year,
                                              uint8_t  cur_month,
                                              uint8_t  cur_day) {
    if (start_year >= 2024u) return false;
    if (cur_year < start_year) { cur_year = start_year; cur_month = 7u; cur_day = 1u; }
    uint32_t ymd = era_pack_ymd_pure(cur_year, cur_month, cur_day);
    if (nat_uid == ET_NAT_MONTENEGRO && start_year <= 2005u) return ymd < 20060701u;
    if (nat_uid == ET_NAT_GIBRALTAR  && start_year <= 2012u) return ymd < 20130524u;
    if (nat_uid == ET_NAT_KOSOVO     && start_year <= 2015u) return ymd < 20160503u;
    return false;
}

static bool era_is_nation_dormant_live(int32_t nat_uid) {
    if (g_era.start_year >= 2024u) return false;
    if (nat_uid != ET_NAT_MONTENEGRO && nat_uid != ET_NAT_GIBRALTAR && nat_uid != ET_NAT_KOSOVO) return false;
    uint16_t yr  = g_in_fm2006_host ? *reinterpret_cast<const volatile uint16_t*>(0x014EAB3Au) : g_era.start_year;
    uint16_t doy = g_in_fm2006_host ? *reinterpret_cast<const volatile uint16_t*>(0x014EAB38u) : 181u;
    uint8_t mon = 7u, day = 1u;
    if (yr < g_era.start_year || yr > 2150u) {
        yr = g_era.start_year;
    } else {
        era_doy_to_month_day_pure(yr, doy, &mon, &day);
    }
    return era_is_nation_dormant_pure(nat_uid, g_era.start_year, yr, mon, day);
}

// =============================================================================
// 2. Pure Current-Year Timeline Rules & Phase 2 Transition Stubs
// =============================================================================
struct EraTimelineState {
    // Active / retiring competitions
    bool intertoto_active;      // Stops spawning after 2008 (classic saves)
    bool confed_active;         // Stops spawning after 2017 (classic saves)
    // Competition renames (via load_lang_one + build_cmps_menu + DB-ready)
    bool uefa_cup_is_uel;       // >= Jul 2009: UEFA Cup -> UEFA Europa League
    bool confed_is_nl;          // >= 2018: Confederations Cup -> UEFA Nations League
    bool ecl_is_pre24;          // 2021..2023: UEFA Europa Conference League
    bool ecl_is_uecl;           // >= 2024: UEFA Conference League
    bool club_wc_is_cup;        // >= 2006: FIFA Club World Championship -> FIFA Club World Cup
    bool eng_lg_cup_is_efl;     // >= 2016: Football League Cup -> EFL Cup
    // Phase 2 dynamic format transitions (WIRED cycle-boundary-gated in retro saves when DynamicFormatEvolution=1!)
    bool euro24_stub_due;       // >= 2016-06-01: Euro-16 -> Euro-24 (WIRED on Euro-2016 cycle!)
    bool nl_stub_due;           // >= 2018-09-01: UEFA Nations League (WIRED on 2018/19 cycle!)
    bool five_subs_stub_due;    // >= 2020-05-01: 3 -> 5 substitutions (WIRED!)
    bool subs_5in3_active;      // LIVE scalar toggle: classic 3 subs (<2020-05-01) -> 5-in-3 + ET sub (>=2020-05-01)
    bool away_goals_abolished;  // LIVE scalar toggle: UEFA away goals ON (<2021-07-01) -> OFF (>=2021-07-01)
    bool uecl_stub_due;         // >= 2021-07-01: UEFA Conference League (WIRED: UECL-32 2021..2023 -> Swiss-36 2024+!)
    bool swiss36_stub_due;      // >= 2024-07-01: 36-team Swiss UCL/UEL/UECL (WIRED on 2024/25 season!)
    bool cwc32_stub_due;        // >= 2025-06-01: FIFA Club World Cup 32-team (stub only — no CWC-32 module exists)
    bool wc48_stub_due;         // >= 2026-06-01: WC-32 -> WC-48 (WIRED on WC-2026 cycle!)
    // Live dynamic format evolution status (respects FM2006_NO_DYNAMIC_FORMAT_EVOLUTION=1 kill-switch)
    bool euro24_dynamic_active; // True when Euro-24 is live for this timeline point (Euro-2016+ cycle)
    bool nl_dynamic_active;     // True when UEFA Nations League is live for this timeline point (2018/19+)
    bool uecl_pre_swiss_active; // True during 2021/22..2023/24 pre-Swiss 32-team UECL bridge
    bool swiss36_dynamic_active;// True when 36-team Swiss UCL/UEL/UECL is live (2024/25+)
    bool wc48_dynamic_active;   // True when WC-48 is live (WC-2026+ cycle)
    // Geopolitical evolution (holiday-skip-proof >= activation date)
    bool scg_split_active;      // >= 2006-07-01 (post-WC 2006): SCG -> SRB + MNE
    bool gib_active;            // >= 2013-05-24: Gibraltar UEFA/FIFA activation
    bool kos_active;            // >= 2016-05-03: Kosovo UEFA/FIFA activation
};

// =============================================================================
// 2B. Safe Year-Gated Scalar Match Rules (Pure, Holiday-Skip-Proof, Zero-Risk)
// =============================================================================
// Cutoffs (apply ONLY when start_year < 2024; 2024/25 & 2026/27 stay 100% unchanged!):
//   * 3 -> 5 substitutions (IFAB temporary -> permanent): >= 2020-05-01
//   * UEFA Away Goals abolition (UCL 1301394, UEFA Cup/UEL 1301396, Intertoto/UECL 1301398): >= 2021-07-01
static inline bool era_subs_5in3_active_on_date_pure(uint16_t start_year,
                                                     uint16_t cur_year,
                                                     uint8_t  cur_month,
                                                     uint8_t  cur_day,
                                                     bool     cfg_modern_subs) {
    if (start_year >= 2024u) return cfg_modern_subs;
    if (cur_year < start_year) { cur_year = start_year; cur_month = 7u; cur_day = 1u; }
    return era_pack_ymd_pure(cur_year, cur_month, cur_day) >= 20200501u;
}

static inline bool era_is_uefa_club_away_goals_comp_pure(uint32_t comp_uid) {
    return (comp_uid == ET_COMP_UCL || comp_uid == ET_COMP_UEFA_CUP_UEL || comp_uid == ET_COMP_INTERTOTO);
}

static inline bool era_away_goals_active_on_date_pure(uint32_t comp_uid,
                                                      uint16_t start_year,
                                                      uint16_t cur_year,
                                                      uint8_t  cur_month,
                                                      uint8_t  cur_day) {
    if (!era_is_uefa_club_away_goals_comp_pure(comp_uid)) return false;
    if (start_year >= 2024u) return false; // Modern 2024/25 & 2026/27: away goals permanently OFF (unchanged)
    if (cur_year < start_year) { cur_year = start_year; cur_month = 7u; cur_day = 1u; }
    return era_pack_ymd_pure(cur_year, cur_month, cur_day) < 20210701u;
}

// Pure scalar fixture rule adjuster for FIXTURE_CORE+0x6C (match_flags: 0x04=AwayGoals90, 0x08=AwayGoalsET):
//   - Returns true iff *io_match_flags was modified.
//   - STRICT NO-OP when start_year >= 2024 (2024/25 & 2026/27 100% untouched!).
static inline bool era_apply_fixture_rules_pure(uint32_t  comp_uid,
                                                uint16_t  start_year,
                                                uint16_t  fix_year,
                                                uint8_t   fix_month,
                                                uint8_t   fix_day,
                                                uint16_t* io_match_flags) {
    if (start_year >= 2024u || !io_match_flags) return false;
    if (!era_is_uefa_club_away_goals_comp_pure(comp_uid)) return false;
    uint16_t orig = *io_match_flags;
    bool ag_on = era_away_goals_active_on_date_pure(comp_uid, start_year, fix_year, fix_month, fix_day);
    if (!ag_on) {
        // Strip Away Goals 90m (0x04) & Away Goals ET (0x08), preserving ET (0x01) / Pens (0x02) / other flags!
        *io_match_flags = static_cast<uint16_t>(orig & ~0x000Cu);
    }
    return (*io_match_flags != orig);
}

// Binary-verified fm.exe (6.0.2f72973) <-> fm2006_2024.exe runtime scalar match-rule byte tables:
//   * Table A (22 bytes): get_max_subs (0x008E89F0), format_sub_rule_desc (0x00AD4FE0), get_max_bench (0x00AD5420)
//     Switches cleanly between authentic classic 3-of-5/7 rules (<2020-05-01) and modern 5-of-9 rules (>=2020-05-01).
//   * Table B (5 bytes): UEFA 2-leg knockout rule flags (0x00B675F4..0x00B6AC40)
//     Switches cleanly between classic 0x0F (ET+Pens+AwayGoals, <2021-07-01) and modern 0x03 (ET+Pens only, >=2021-07-01).
struct EraScalarRuleByteSite {
    uintptr_t va;
    uint8_t   classic_val;
    uint8_t   modern_val;
};

static constexpr int ERA_SUBS_RULE_SITE_COUNT = 22;
static constexpr EraScalarRuleByteSite kEraSubsRuleSites[ERA_SUBS_RULE_SITE_COUNT] = {
    // get_max_subs (0x008E89F0): 3->5, 4->5 (leaves 6/7/12 friendlies untouched!)
    { 0x008E8A09u, 0x03u, 0x05u },
    { 0x008E8A0Cu, 0x04u, 0x05u },
    // format_sub_rule_desc (0x00AD4FE0): UI competition rules text ("3 from 5/7" <-> "5 from 9")
    { 0x00AD4FFDu, 0x07u, 0x09u },
    { 0x00AD500Du, 0x03u, 0x05u },
    { 0x00AD5022u, 0x07u, 0x09u },
    { 0x00AD502Eu, 0x05u, 0x09u },
    { 0x00AD503Au, 0x07u, 0x09u },
    { 0x00AD504Au, 0x04u, 0x05u },
    { 0x00AD505Au, 0x05u, 0x09u },
    { 0x00AD5063u, 0x03u, 0x09u },
    { 0x00AD506Cu, 0x04u, 0x09u },
    { 0x00AD5075u, 0x06u, 0x09u },
    { 0x00AD5096u, 0x07u, 0x09u },
    { 0x00AD5111u, 0x08u, 0x09u },
    { 0x00AD513Fu, 0x03u, 0x05u },
    { 0x00AD5166u, 0x05u, 0x09u },
    // get_max_bench (0x00AD5420): matchday bench capacity (3..8 <-> 9, leaves 11/12 friendlies untouched!)
    { 0x00AD5439u, 0x03u, 0x09u },
    { 0x00AD543Cu, 0x04u, 0x09u },
    { 0x00AD543Fu, 0x06u, 0x09u },
    { 0x00AD5442u, 0x07u, 0x09u },
    { 0x00AD5445u, 0x08u, 0x09u },
    { 0x00AD5464u, 0x05u, 0x09u },
};

static constexpr int ERA_UEFA_AG_SITE_COUNT = 5;
static constexpr EraScalarRuleByteSite kEraUefaAgSites[ERA_UEFA_AG_SITE_COUNT] = {
    { 0x00B675F4u, 0x0Fu, 0x03u },
    { 0x00B6838Bu, 0x0Fu, 0x03u },
    { 0x00B68A15u, 0x0Fu, 0x03u },
    { 0x00B6A664u, 0x0Fu, 0x03u },
    { 0x00B6AC40u, 0x0Fu, 0x03u },
};

static inline int era_apply_scalar_rule_table_to_buf_pure(uint8_t* img, size_t img_size,
                                                          uintptr_t base_va,
                                                          const EraScalarRuleByteSite* sites,
                                                          int count,
                                                          bool use_modern) {
    if (!img || !sites || count <= 0) return -1;
    int patched = 0;
    for (int i = 0; i < count; ++i) {
        if (sites[i].va < base_va) return -2;
        size_t off = static_cast<size_t>(sites[i].va - base_va);
        if (off >= img_size) return -3;
        img[off] = use_modern ? sites[i].modern_val : sites[i].classic_val;
        ++patched;
    }
    return patched;
}

static std::atomic<int> g_et_applied_subs_modern{ 1 };  // fm2006_2024.exe boots with modern 5-sub bytes
static std::atomic<int> g_et_applied_uefa_ag_mod{ 1 };  // fm2006_2024.exe boots with modern 0x03 (no away goals)

static inline void era_patch_exe_rule_sites_live(const EraScalarRuleByteSite* sites, int count, bool use_modern) {
    if (!g_in_fm2006_host || !sites || count <= 0) return;
    for (int i = 0; i < count; ++i) {
        uint8_t* p = reinterpret_cast<uint8_t*>(sites[i].va);
        uint8_t want = use_modern ? sites[i].modern_val : sites[i].classic_val;
        if (*p == want) continue;
        DWORD oldp = 0;
        if (VirtualProtect(p, 1u, PAGE_EXECUTE_READWRITE, &oldp)) {
            *p = want;
            VirtualProtect(p, 1u, oldp, &oldp);
        }
    }
    FlushInstructionCache(GetCurrentProcess(), nullptr, 0);
}

static inline void era_get_live_date_clamped(uint16_t* out_yr, uint8_t* out_mon, uint8_t* out_day) {
    uint16_t yr = g_era.start_year ? g_era.start_year : 2024u;
    uint8_t mon = 7u, day = 1u;
    if (g_in_fm2006_host) {
        uint16_t gyr  = *reinterpret_cast<const volatile uint16_t*>(0x014EAB3Au);
        uint16_t gdoy = *reinterpret_cast<const volatile uint16_t*>(0x014EAB38u);
        if (gyr >= yr && gyr <= 2150u && gdoy <= 366u) {
            yr = gyr;
            era_doy_to_month_day_pure(yr, gdoy, &mon, &day);
        }
    }
    if (out_yr)  *out_yr  = yr;
    if (out_mon) *out_mon = mon;
    if (out_day) *out_day = day;
}

static inline bool era_et_bonus_sub_active_on_date_pure(uint16_t start_year,
                                                        uint16_t cur_year,
                                                        uint8_t  cur_month,
                                                        uint8_t  cur_day) {
    if (start_year >= 2024u) return true;
    if (cur_year < start_year) { cur_year = start_year; cur_month = 7u; cur_day = 1u; }
    // IFAB introduced the 4th Extra-Time substitution at FIFA World Cup 2018 (June 2018) / 2018/19 UEFA cups
    return era_pack_ymd_pure(cur_year, cur_month, cur_day) >= 20180601u;
}

static inline uint8_t era_epl_bench_limit_on_date_pure(uint16_t start_year,
                                                       uint16_t cur_year,
                                                       uint8_t  cur_month,
                                                       uint8_t  cur_day,
                                                       bool     modern_subs_cfg) {
    if (start_year >= 2024u) return modern_subs_cfg ? 9u : 7u;
    if (cur_year < start_year) { cur_year = start_year; cur_month = 7u; cur_day = 1u; }
    uint32_t ymd = era_pack_ymd_pure(cur_year, cur_month, cur_day);
    if (ymd >= 20200501u) return 9u; // 2020/21+: 5-from-9 modern bench
    if (ymd >= 20080701u) return 7u; // 2008/09..2019/20: EPL raised bench from 5 to 7!
    return 5u;                       // 1999/00..2007/08: classic EPL 3-from-5 bench
}

// Pure Copa America year validator (1301389):
//   - start_year >= 2005: stock FM 2006 (2007, 2011, 2015, ...)
//   - start_year <  2005: unlocks authentic 2001 (COL) -> 2004 (PER) -> 2007 (VEN) -> 2011 (ARG)...!
static inline bool era_copa_is_valid_year_pure(uint16_t comp_year, uint16_t start_year) {
    if (start_year < 2005u) {
        if (comp_year == 2001u || comp_year == 2004u) return true;
    }
    return (comp_year >= 2007u && ((comp_year - 2003u) % 4u == 0u));
}

// Pure historical EU membership evaluator (NATION + 0xE5: 2 = EU member, 1 = Non-EU, 0 = unmanaged):
//   * 1999/00       : 15 EU members (AUT, BEL, DEN, FIN, FRA, GER, GRE, IRL, ITA, LUX, NED, POR, ESP, SWE + UK)
//   * >= 2004-05-01 : +10 join (POL, CZE, SVK, HUN, SVN, LTU, LVA, EST, CYP, MLT)
//   * >= 2007-01-01 : +2 join  (BUL, ROU)
//   * >= 2013-07-01 : +1 joins (CRO)
//   * >= 2021-01-01 : UK Brexit (ENG, SCO, WAL, NIR -> Non-EU = 1)
static inline uint8_t era_eu_epoch_bucket_pure(uint32_t cur_ymd) {
    if (cur_ymd < 20040501u) return 0u;
    if (cur_ymd < 20070101u) return 1u;
    if (cur_ymd < 20130701u) return 2u;
    if (cur_ymd < 20210101u) return 3u;
    return 4u;
}

static inline uint8_t era_nation_eu_member_on_date_pure(int32_t nat_uid, uint32_t cur_ymd) {
    switch (nat_uid) {
        // Original EU-15 (non-UK): always EU (2) across 1999..2100+
        case 755: case 757: case 764: case 768: case 769: case 771: case 772:
        case 789: case 776: case 780: case 784: case 788: case 796: case 797:
            return 2u;
        // United Kingdom (ENG, SCO, WAL, NIR): EU until Brexit 01.01.2021, then Non-EU (1)
        case 765: case 793: case 801: case 785:
            return (cur_ymd < 20210101u) ? 2u : 1u;
        // 2004-05-01 accession (POL, CZE, SVK, HUN, SVN, LTU, LVA, EST, CYP, MLT)
        case 787: case 763: case 794: case 773: case 795:
        case 779: case 777: case 766: case 762: case 782:
            return (cur_ymd >= 20040501u) ? 2u : 1u;
        // 2007-01-01 accession (BUL, ROU)
        case 760: case 790:
            return (cur_ymd >= 20070101u) ? 2u : 1u;
        // 2013-07-01 accession (CRO)
        case 761:
            return (cur_ymd >= 20130701u) ? 2u : 1u;
        default:
            return 0u; // Unmanaged nation (leave untouched)
    }
}

static bool era_is_modern_subs_live() {
    if (g_era.start_year >= 2024u || !g_in_fm2006_host) return g_era.modern_subs_5in3;
    uint16_t yr = 0u; uint8_t mon = 7u, day = 1u;
    era_get_live_date_clamped(&yr, &mon, &day);
    return era_subs_5in3_active_on_date_pure(g_era.start_year, yr, mon, day, g_era.modern_subs_5in3);
}

static bool era_is_et_bonus_sub_live() {
    if (g_era.start_year >= 2024u || !g_in_fm2006_host) return true;
    uint16_t yr = 0u; uint8_t mon = 7u, day = 1u;
    era_get_live_date_clamped(&yr, &mon, &day);
    return era_et_bonus_sub_active_on_date_pure(g_era.start_year, yr, mon, day);
}

static std::atomic<int> g_et_applied_epl_bench{ 9 }; // fm2006_2024.exe boots with 9
static uint32_t         g_et_pre2004_seeded_mask = 0u;
static std::atomic<int> g_et_last_eu_epoch{ -1 };
static void era_timeline_sync_eu_membership_live(uint16_t cur_year, uint8_t cur_month, uint8_t cur_day, bool force = false);

static void era_timeline_sync_match_rules_live(const char* reason) {
    if (!g_in_fm2006_host) return;
    bool want_subs_modern = true;
    bool want_ag_modern   = true; // modern = away goals OFF (0x03)
    uint8_t want_epl_b    = 9u;
    uint16_t yr = g_era.start_year ? g_era.start_year : 2024u;
    uint8_t mon = 7u, day = 1u;
    if (g_era.start_year < 2024u) {
        era_get_live_date_clamped(&yr, &mon, &day);
        want_subs_modern = era_subs_5in3_active_on_date_pure(g_era.start_year, yr, mon, day, g_era.modern_subs_5in3);
        want_ag_modern   = !era_away_goals_active_on_date_pure(ET_COMP_UCL, g_era.start_year, yr, mon, day);
        want_epl_b       = era_epl_bench_limit_on_date_pure(g_era.start_year, yr, mon, day, g_era.modern_subs_5in3);
    } else {
        want_subs_modern = g_era.modern_subs_5in3;
        want_ag_modern   = true;
        want_epl_b       = g_era.modern_subs_5in3 ? 9u : 7u;
    }

    int want_s = want_subs_modern ? 1 : 0;
    int want_a = want_ag_modern   ? 1 : 0;
    int want_b = static_cast<int>(want_epl_b);
    bool changed_s = (g_et_applied_subs_modern.load(std::memory_order_acquire) != want_s);
    bool changed_a = (g_et_applied_uefa_ag_mod.load(std::memory_order_acquire) != want_a);
    bool changed_b = (g_et_applied_epl_bench.load(std::memory_order_acquire)   != want_b);
    if (changed_s) {
        era_patch_exe_rule_sites_live(kEraSubsRuleSites, ERA_SUBS_RULE_SITE_COUNT, want_subs_modern);
        g_et_applied_subs_modern.store(want_s, std::memory_order_release);
    }
    // Apply exact EPL bench tier (5 in 1999-2007, 7 in 2008-2019, 9 in 2020+) across all 4 rule-5 sites!
    if (changed_s || changed_b) {
        static const uintptr_t kEplBenchVas[4] = { 0x00AD5464u, 0x00AD502Eu, 0x00AD505Au, 0x00AD5166u };
        for (uintptr_t va : kEplBenchVas) {
            uint8_t* p = reinterpret_cast<uint8_t*>(va);
            if (*p == want_epl_b) continue;
            DWORD oldp = 0;
            if (VirtualProtect(p, 1u, PAGE_EXECUTE_READWRITE, &oldp)) {
                *p = want_epl_b;
                VirtualProtect(p, 1u, oldp, &oldp);
            }
        }
        FlushInstructionCache(GetCurrentProcess(), nullptr, 0);
        g_et_applied_epl_bench.store(want_b, std::memory_order_release);
    }
    if (changed_a) {
        era_patch_exe_rule_sites_live(kEraUefaAgSites, ERA_UEFA_AG_SITE_COUNT, want_ag_modern);
        g_et_applied_uefa_ag_mod.store(want_a, std::memory_order_release);
    }
    era_timeline_sync_eu_membership_live(yr, mon, day, false);
    if (changed_s || changed_a || changed_b) {
        log_newgame_diag("ERA_MATCH_RULES_SYNC (%s): era=%s date=%04u-%02u-%02u subs=%s epl_bench=%u et_sub=%d uefa_away_goals=%s",
                         reason ? reason : "?", g_era.profile_id,
                         static_cast<unsigned>(yr), static_cast<unsigned>(mon), static_cast<unsigned>(day),
                         want_subs_modern ? "5-in-3" : "3-classic",
                         static_cast<unsigned>(want_epl_b),
                         era_et_bonus_sub_active_on_date_pure(g_era.start_year, yr, mon, day) ? 1 : 0,
                         want_ag_modern ? "OFF(0x03)" : "ON(0x0F)");
    }
}

static inline EraTimelineState era_timeline_eval_pure(uint16_t start_year,
                                                      uint16_t current_year,
                                                      uint8_t  current_month,
                                                      bool     modern_formats_cfg,
                                                      uint8_t  current_day = 1u) {
    EraTimelineState s{};
    if (current_year < start_year) {
        current_year  = start_year;
        current_month = 7u;
        current_day   = 1u;
    }
    const uint32_t ymd = era_pack_ymd_pure(current_year, current_month, current_day);
    s.intertoto_active     = (!modern_formats_cfg && current_year <= 2008u);
    s.confed_active        = (!modern_formats_cfg && current_year <= 2017u);
    s.uefa_cup_is_uel      = (ymd >= 20090701u);
    s.confed_is_nl         = (current_year >= 2018u);
    s.ecl_is_pre24         = (ymd >= 20210701u && current_year <= 2023u);
    s.ecl_is_uecl          = (current_year >= 2024u);
    s.club_wc_is_cup       = (current_year >= 2006u);
    s.eng_lg_cup_is_efl    = (current_year >= 2016u);
    s.euro24_stub_due      = (ymd >= 20160601u);
    s.nl_stub_due          = (current_year >= 2018u);
    s.five_subs_stub_due   = (ymd >= 20200501u);
    s.subs_5in3_active     = era_subs_5in3_active_on_date_pure(start_year, current_year, current_month, current_day, modern_formats_cfg);
    s.away_goals_abolished = !era_away_goals_active_on_date_pure(ET_COMP_UCL, start_year, current_year, current_month, current_day);
    s.uecl_stub_due        = (ymd >= 20210701u);
    s.swiss36_stub_due     = (ymd >= 20240701u);
    s.cwc32_stub_due       = (ymd >= 20250601u);
    s.wc48_stub_due        = (ymd >= 20260601u);

    const bool dyn_en = era_dynamic_format_evolution_enabled();
    const uint16_t euro_sy = mf_calc_euro_season_year_pure(current_year, current_month);
    s.euro24_dynamic_active  = modern_formats_cfg || (dyn_en && ymd >= 20140701u); // Euro-2016 cycle start (qual + finals)
    s.nl_dynamic_active      = modern_formats_cfg || (dyn_en && current_year >= 2018u);
    s.uecl_pre_swiss_active  = (!modern_formats_cfg && dyn_en && euro_sy >= 2021u && euro_sy <= 2023u);
    s.swiss36_dynamic_active = modern_formats_cfg || (dyn_en && euro_sy >= 2024u);
    s.wc48_dynamic_active    = modern_formats_cfg || (dyn_en && current_year >= 2023u); // WC-2026 qualifying cycle start!

    s.scg_split_active = !era_is_nation_dormant_pure(ET_NAT_MONTENEGRO, start_year, current_year, current_month, current_day);
    s.gib_active       = !era_is_nation_dormant_pure(ET_NAT_GIBRALTAR,  start_year, current_year, current_month, current_day);
    s.kos_active       = !era_is_nation_dormant_pure(ET_NAT_KOSOVO,     start_year, current_year, current_month, current_day);
    return s;
}

static inline const char* era_timeline_comp_rename_pure(uint32_t comp_uid,
                                                        uint16_t start_year,
                                                        uint16_t current_year,
                                                        bool     is_short,
                                                        bool     is_ru,
                                                        uint8_t  current_month = 7u) {
    (void)is_ru; // Competition names ALWAYS stay clean English/Latin across BOTH EN and RU UI!
    if (start_year >= 2024u) return nullptr;
    if (current_year < start_year) {
        current_year  = start_year;
        current_month = 7u;
    }
    if (comp_uid == ET_COMP_UCL) {
        return is_short ? "Champions League" : "UEFA Champions League";
    }
    if (comp_uid == ET_COMP_UEFA_CUP_UEL) {
        bool is_uel = (current_year > 2009u) || (current_year == 2009u && current_month >= 7u);
        if (is_uel) return is_short ? "Europa League" : "UEFA Europa League";
        return "UEFA Cup";
    }
    if (comp_uid == ET_COMP_INTERTOTO) {
        if (current_year >= 2024u) return is_short ? "Conference League" : "UEFA Conference League";
        if (current_year >= 2021u) return is_short ? "Conference League" : "UEFA Europa Conference League";
        return is_short ? "Intertoto Cup" : "UEFA Intertoto Cup";
    }
    if (comp_uid == ET_COMP_CONFED_NL) {
        if (current_year >= 2018u) return is_short ? "Nations League" : "UEFA Nations League";
        return is_short ? "Confederations Cup" : "FIFA Confederations Cup";
    }
    if (comp_uid == ET_COMP_CLUB_WC) {
        if (current_year >= 2006u) return is_short ? "Club World Cup" : "FIFA Club World Cup";
        return is_short ? "Club World Champ." : "FIFA Club World Championship";
    }
    if (comp_uid == ET_COMP_ENG_LG_CUP) {
        if (current_year >= 2016u) return "EFL Cup";
        return is_short ? "League Cup" : "Football League Cup";
    }
    if (comp_uid == ET_COMP_GER_SUPERCUP) {
        if (current_year >= 2010u) return is_short ? "Supercup" : "DFL-Supercup";
        return is_short ? "Ligapokal" : "DFB-Ligapokal";
    }
    if (start_year <= 2005u) {
        bool post_split = (current_year > 2006u) || (current_year == 2006u && current_month >= 7u);
        if (comp_uid == ET_COMP_YUG_FIRST && post_split) {
            return is_short ? "SuperLiga" : "Serbian SuperLiga";
        }
        if (comp_uid == ET_COMP_YUG_MNE_D1 && post_split) {
            return is_short ? "Prva CFL" : "Prva CFL Montenegro";
        }
    }
    if (start_year < 2017u && comp_uid == ET_COMP_KOS_SUPERLIGA) {
        EraTimelineState st_kos = era_timeline_eval_pure(start_year, current_year, current_month, false, 3u);
        if (st_kos.kos_active) {
            return is_short ? "Superliga" : "Kosovo Superliga";
        }
    }
    return nullptr;
}

static inline const char* era_timeline_nation_rename_pure(int32_t  nat_uid,
                                                          uint16_t start_year,
                                                          uint16_t current_year,
                                                          uint8_t  current_month,
                                                          bool     is_code3,
                                                          bool     is_ru) {
    if (nat_uid != ET_NAT_SCG_SRB || start_year > 2005u) return nullptr;
    EraTimelineState st = era_timeline_eval_pure(start_year, current_year, current_month, false, 1u);
    if (!st.scg_split_active) {
        if (start_year <= 2002u && ((current_year > 2003u) || (current_year == 2003u && current_month >= 2u))) {
            if (is_code3) return "SCG";
            return is_ru ? "\xD0\xA1\xD0\xB5\xD1\x80\xD0\xB1\xD0\xB8\xD1\x8F \xD0\xB8 \xD0\xA7\xD0\xB5\xD1\x80\xD0\xBD\xD0\xBE\xD0\xB3\xD0\xBE\xD1\x80\xD0\xB8\xD1\x8F" : "Serbia & Montenegro";
        }
        return nullptr; // Keep FR Yugoslavia (<2003-02) or Serbia & Montenegro until July 1, 2006!
    }
    if (is_code3) return "SRB";
    return is_ru ? "Сербия" : "Serbia";
}

// =============================================================================
// 3. Real Historical & Confirmed Tournament Hosts (All 9 Competitions)
// =============================================================================
struct HistoricalHostEntry {
    uint32_t comp_uid;
    uint16_t year;
    int32_t  host1_uid;
    int32_t  host2_uid;
};

static const HistoricalHostEntry kEraHistoricalHosts[] = {
    // --- FIFA World Cup (1301385) ---
    { ET_COMP_WORLD_CUP, 2002u,  116,  135 }, // Japan / South Korea (1999/00 start!)
    { ET_COMP_WORLD_CUP, 2006u,  771,   -1 },
    { ET_COMP_WORLD_CUP, 2010u,   45,   -1 },
    { ET_COMP_WORLD_CUP, 2014u, 1651,   -1 },
    { ET_COMP_WORLD_CUP, 2018u,  791,   -1 },
    { ET_COMP_WORLD_CUP, 2022u,  132,   -1 },
    { ET_COMP_WORLD_CUP, 2026u,  390,   -1 },
    { ET_COMP_WORLD_CUP, 2030u,  796,  788 },
    { ET_COMP_WORLD_CUP, 2034u,  133,   -1 },

    // --- UEFA Euro (1301388) ---
    { ET_COMP_EURO_CHAMP, 2000u, 757,  784 }, // Belgium / Netherlands (1999/00 start!)
    { ET_COMP_EURO_CHAMP, 2004u, 788,   -1 }, // Portugal
    { ET_COMP_EURO_CHAMP, 2008u, 755,  798 },
    { ET_COMP_EURO_CHAMP, 2012u, 787,  800 },
    { ET_COMP_EURO_CHAMP, 2016u, 769,   -1 },
    { ET_COMP_EURO_CHAMP, 2020u, 765,   -1 },
    { ET_COMP_EURO_CHAMP, 2024u, 771,   -1 },
    { ET_COMP_EURO_CHAMP, 2028u, 765,  789 },
    { ET_COMP_EURO_CHAMP, 2032u, 776,  799 },

    // --- FIFA Confederations Cup (131306, retired after 2017) ---
    { ET_COMP_CONFED_NL, 2001u,  135,  116 },
    { ET_COMP_CONFED_NL, 2003u,  769,   -1 },
    { ET_COMP_CONFED_NL, 2005u,  771,   -1 },
    { ET_COMP_CONFED_NL, 2009u,   45,   -1 },
    { ET_COMP_CONFED_NL, 2013u, 1651,   -1 },
    { ET_COMP_CONFED_NL, 2017u,  791,   -1 },

    // --- Copa America (1301389) ---
    { ET_COMP_COPA_AMERICA, 2001u, 1653, -1 }, // Colombia
    { ET_COMP_COPA_AMERICA, 2004u, 1656, -1 }, // Peru
    { ET_COMP_COPA_AMERICA, 2007u, 1658, -1 },
    { ET_COMP_COPA_AMERICA, 2011u, 1649, -1 },
    { ET_COMP_COPA_AMERICA, 2015u, 1652, -1 },
    { ET_COMP_COPA_AMERICA, 2016u,  390, -1 },
    { ET_COMP_COPA_AMERICA, 2019u, 1651, -1 },
    { ET_COMP_COPA_AMERICA, 2021u, 1651, -1 },
    { ET_COMP_COPA_AMERICA, 2024u,  390, -1 },

    // --- AFCON (1301390) ---
    { ET_COMP_AFCON, 2000u,   21,   38 }, // Ghana / Nigeria
    { ET_COMP_AFCON, 2002u,   31,   -1 }, // Mali
    { ET_COMP_AFCON, 2004u,   51,   -1 }, // Tunisia
    { ET_COMP_AFCON, 2006u,   16,   -1 },
    { ET_COMP_AFCON, 2008u,   21,   -1 },
    { ET_COMP_AFCON, 2010u,    6,   -1 },
    { ET_COMP_AFCON, 2012u,   19,   17 },
    { ET_COMP_AFCON, 2013u,   45,   -1 },
    { ET_COMP_AFCON, 2015u,   17,   -1 },
    { ET_COMP_AFCON, 2017u,   19,   -1 },
    { ET_COMP_AFCON, 2019u,   16,   -1 },
    { ET_COMP_AFCON, 2021u,   11,   -1 },
    { ET_COMP_AFCON, 2023u,   24,   -1 },
    { ET_COMP_AFCON, 2025u,   34,   -1 },

    // --- AFC Asian Cup (102414) ---
    { ET_COMP_ASIAN_CUP, 2000u,  122,   -1 }, // Lebanon
    { ET_COMP_ASIAN_CUP, 2004u,  110,   -1 }, // China
    { ET_COMP_ASIAN_CUP, 2007u,  145,  140 },
    { ET_COMP_ASIAN_CUP, 2011u,  132,   -1 },
    { ET_COMP_ASIAN_CUP, 2015u, 1435,   -1 },
    { ET_COMP_ASIAN_CUP, 2019u,  143,   -1 },
    { ET_COMP_ASIAN_CUP, 2023u,  132,   -1 },
    { ET_COMP_ASIAN_CUP, 2027u,  133,   -1 },

    // --- Summer Olympics Football (1301387) ---
    { ET_COMP_OLYMPICS, 2000u, 1435,   -1 }, // Australia
    { ET_COMP_OLYMPICS, 2004u,  772,   -1 }, // Greece
    { ET_COMP_OLYMPICS, 2008u,  110,   -1 },
    { ET_COMP_OLYMPICS, 2012u,  765,   -1 },
    { ET_COMP_OLYMPICS, 2016u, 1651,   -1 },
    { ET_COMP_OLYMPICS, 2020u,  116,   -1 },
    { ET_COMP_OLYMPICS, 2024u,  769,   -1 },
    { ET_COMP_OLYMPICS, 2028u,  390,   -1 },
    { ET_COMP_OLYMPICS, 2032u, 1435,   -1 },

    // --- CONCACAF Gold Cup (145509) ---
    { ET_COMP_GOLD_CUP, 2000u,  390,   -1 }, // USA
    { ET_COMP_GOLD_CUP, 2002u,  390,   -1 }, // USA
    { ET_COMP_GOLD_CUP, 2003u,  390,  379 }, // USA / Mexico
    { ET_COMP_GOLD_CUP, 2005u,  390,   -1 }, // USA

    // --- OFC Nations Cup (129986) ---
    { ET_COMP_OFC_NATIONS, 2000u, 1441, -1 }, // Tahiti
    { ET_COMP_OFC_NATIONS, 2002u, 1438, -1 }, // New Zealand
    { ET_COMP_OFC_NATIONS, 2004u, 1435, -1 }, // Australia

    // --- UEFA Euro U-21 (150783) ---
    { ET_COMP_EURO_U21, 2000u,  794,   -1 }, // Slovakia
    { ET_COMP_EURO_U21, 2002u,  798,   -1 }, // Switzerland
    { ET_COMP_EURO_U21, 2004u,  771,   -1 }, // Germany
    { ET_COMP_EURO_U21, 2006u,  788,   -1 },
    { ET_COMP_EURO_U21, 2007u,  784,   -1 },
    { ET_COMP_EURO_U21, 2009u,  797,   -1 },
    { ET_COMP_EURO_U21, 2011u,  764,   -1 },
    { ET_COMP_EURO_U21, 2013u,  775,   -1 },
    { ET_COMP_EURO_U21, 2015u,  763,   -1 },
    { ET_COMP_EURO_U21, 2017u,  787,   -1 },
    { ET_COMP_EURO_U21, 2019u,  776,  792 },
    { ET_COMP_EURO_U21, 2021u,  773,  795 },
    { ET_COMP_EURO_U21, 2023u,  790,  770 },
    { ET_COMP_EURO_U21, 2025u,  794,   -1 },
    { ET_COMP_EURO_U21, 2027u,  752,  802 },

    // --- UEFA Euro U-19 (150786; 2020/2021 omitted -> clean native fallback) ---
    { ET_COMP_EURO_U19, 2000u,  771,   -1 }, // Germany
    { ET_COMP_EURO_U19, 2001u,  768,   -1 }, // Finland
    { ET_COMP_EURO_U19, 2002u,  786,   -1 }, // Norway
    { ET_COMP_EURO_U19, 2003u,  778,   -1 }, // Liechtenstein
    { ET_COMP_EURO_U19, 2004u,  798,   -1 }, // Switzerland
    { ET_COMP_EURO_U19, 2005u,  785,   -1 }, // Northern Ireland
    { ET_COMP_EURO_U19, 2006u,  787,   -1 },
    { ET_COMP_EURO_U19, 2007u,  755,   -1 },
    { ET_COMP_EURO_U19, 2008u,  763,   -1 },
    { ET_COMP_EURO_U19, 2009u,  800,   -1 },
    { ET_COMP_EURO_U19, 2010u,  769,   -1 },
    { ET_COMP_EURO_U19, 2011u,  790,   -1 },
    { ET_COMP_EURO_U19, 2012u,  766,   -1 },
    { ET_COMP_EURO_U19, 2013u,  779,   -1 },
    { ET_COMP_EURO_U19, 2014u,  773,   -1 },
    { ET_COMP_EURO_U19, 2015u,  772,   -1 },
    { ET_COMP_EURO_U19, 2016u,  771,   -1 },
    { ET_COMP_EURO_U19, 2017u,  770,   -1 },
    { ET_COMP_EURO_U19, 2018u,  768,   -1 },
    { ET_COMP_EURO_U19, 2019u,  754,   -1 },
    { ET_COMP_EURO_U19, 2022u,  794,   -1 },
    { ET_COMP_EURO_U19, 2023u,  782,   -1 },
    { ET_COMP_EURO_U19, 2024u,  785,   -1 },
    { ET_COMP_EURO_U19, 2025u,  790,   -1 },
    { ET_COMP_EURO_U19, 2026u,  801,   -1 },
    { ET_COMP_EURO_U19, 2027u,  763,   -1 },
};
static constexpr int ET_HIST_HOST_COUNT =
    static_cast<int>(sizeof(kEraHistoricalHosts) / sizeof(kEraHistoricalHosts[0]));

static inline bool era_lookup_historical_host_pure(uint32_t comp_uid,
                                                   uint16_t year,
                                                   bool     comp_allows_cohost,
                                                   int32_t* out_h1,
                                                   int32_t* out_h2) {
    return mf_resolve_verified_tournament_host_pure(comp_uid, year, comp_allows_cohost, out_h1, out_h2, false);
}

// =============================================================================
// 4. TEAM_NAT+0x4C/+0x50 Safety Guard & Geopolitical Split Engine (SCG->SRB+MNE)
// =============================================================================
static constexpr uint32_t ET_TEAM_NAT_4C_SAFE = 0x3FF00000u;
static constexpr uint32_t ET_TEAM_NAT_50_SAFE = 0x00000000u;

static inline bool era_enforce_team_nat_4c50_safe_pure(uint8_t* team_nat_mem) {
    if (!team_nat_mem) return false;
    uint32_t cur4c = *reinterpret_cast<const uint32_t*>(team_nat_mem + 0x4C);
    uint32_t cur50 = *reinterpret_cast<const uint32_t*>(team_nat_mem + 0x50);
    bool fixed = (cur4c != ET_TEAM_NAT_4C_SAFE || cur50 != ET_TEAM_NAT_50_SAFE);
    *reinterpret_cast<uint32_t*>(team_nat_mem + 0x4C) = ET_TEAM_NAT_4C_SAFE;
    *reinterpret_cast<uint32_t*>(team_nat_mem + 0x50) = ET_TEAM_NAT_50_SAFE;
    return fixed;
}

static inline bool era_verify_team_nat_4c50_clean_pure(const uint8_t* team_nat_mem) {
    if (!team_nat_mem) return false;
    uint32_t cur4c = *reinterpret_cast<const uint32_t*>(team_nat_mem + 0x4C);
    uint32_t cur50 = *reinterpret_cast<const uint32_t*>(team_nat_mem + 0x50);
    return (cur4c == ET_TEAM_NAT_4C_SAFE && cur50 == ET_TEAM_NAT_50_SAFE && (team_nat_mem[0x52] & 1u) == 0u);
}

static constexpr int ET_MAX_MNE_UIDS = 4096;
static int32_t  g_et_mne_uids[ET_MAX_MNE_UIDS] = {};
static int      g_et_mne_uid_count = 0;
static bool     g_et_mne_uids_loaded = false;
static bool     g_et_scg_split_done  = false;
static bool     g_et_scg_clubs_split_done = false;
static bool     g_et_gib_active_done = false;
static bool     g_et_kos_active_done = false;
static bool     g_et_kos_clubs_migrated_done = false;
static uint16_t g_et_star_intake_last_year = 0u;
static uint32_t g_et_last_day_key = 0u;
static void*    g_et_europe_continent_ptr = nullptr;
static void*    g_et_nt_mgr_ptr = nullptr;
static std::atomic<uint32_t> g_et_host_overrides{ 0u };
static std::atomic<uint32_t> g_et_scg_players_moved{ 0u };
static std::atomic<uint32_t> g_et_scg_clubs_migrated{ 0u };
static std::atomic<uint32_t> g_et_kos_clubs_migrated{ 0u };
static std::atomic<uint32_t> g_et_mne_uefa_assigned{ 0u };
static std::atomic<uint32_t> g_et_emerging_uefa_assigned{ 0u };

// Canonical sorted list of all 14 Kosovar clubs in 2005/06 & 2008/09 DBs
// (12 in 8351580 Dardanian Superliga + 8351453 KF Ballkani + 5740639 FK Trepca Kosovska Mitrovica;
//  ZERO sit inside playable Serbian or Albanian leagues -> 0 division-size disruption!)
static constexpr int ET_KOS_CLUB_UID_COUNT = 14;
static constexpr int32_t kEraKosClubUids[ET_KOS_CLUB_UID_COUNT] = {
    5740639, 8351453, 8351579, 8351581, 8351582, 8351583, 8351584,
    8351585, 8351586, 8351587, 8351588, 8351589, 8351590, 8351591
};

static inline bool era_is_kos_club_uid_pure(int32_t club_uid) {
    if (club_uid <= 0) return false;
    int lo = 0, hi = ET_KOS_CLUB_UID_COUNT - 1;
    while (lo <= hi) {
        int mid = lo + ((hi - lo) >> 1);
        if (kEraKosClubUids[mid] == club_uid) return true;
        if (kEraKosClubUids[mid] < club_uid) lo = mid + 1;
        else hi = mid - 1;
    }
    return false;
}

// Canonical sorted list of all 38 Montenegrin clubs in the 2005/06 DB
// (verified via FM 2009 nation==Montenegro intersected with 2005/06 SCG clubs + 5745020/5754888)
static constexpr int ET_MNE_CLUB_UID_COUNT = 38;
static constexpr int32_t kEraMneClubUids[ET_MNE_CLUB_UID_COUNT] = {
    130827,  131120,  136474,  136475,  136476,  136477,  401748, 1102443,
    5740813, 5742716, 5742976, 5742980, 5742983, 5742995, 5742998, 5744823,
    5744873, 5745944, 5747123, 5749334, 5753190, 5753197, 5753204, 5753995,
    5754232, 5754426, 5754719, 5754723, 5755130, 5755132, 5755136, 5755138,
    5755141, 5755142, 5756187, 5757090, 5773564, 5779224
};

static inline bool era_is_mne_club_uid_pure(int32_t club_uid) {
    if (club_uid <= 0) return false;
    int lo = 0, hi = ET_MNE_CLUB_UID_COUNT - 1;
    while (lo <= hi) {
        int mid = lo + ((hi - lo) >> 1);
        if (kEraMneClubUids[mid] == club_uid) return true;
        if (kEraMneClubUids[mid] < club_uid) lo = mid + 1;
        else hi = mid - 1;
    }
    return false;
}

static inline bool era_is_srb_tier3_div_pure(uint32_t div_uid) {
    return (div_uid == 5754885u || div_uid == 5770142u ||
            div_uid == 5770143u || div_uid == 5754884u);
}

// Pure unit-testable SCG -> SRB + MNE club/league separation engine (July 2006):
//   * Switches all Montenegrin clubs from SCG (802) -> MNE (68002127)
//   * Moves MNE clubs out of Serbian divisions (132321, 5776050, SRB D3) -> Prva CFL Montenegro (5745020)
//   * Rebalances 5745020 to EXACTLY 10 MNE clubs (matching YUG_SECOND_DIV::sub_BA7F10) & sends overflow -> 5754888
//   * Refills Serbian SuperLiga (132321) to EXACTLY 12 SRB clubs from 5776050 (matching YUG_FIRST >= 2006!)
//   * Refills Serbian First League (5776050) to EXACTLY 20 SRB clubs from SRB D3 / 132323
struct EraScgClubSlot {
    int32_t  club_uid;
    int32_t  nation_uid;
    uint32_t div_uid;
    uint8_t  last_pos;
    int16_t  rep;
    bool     was_top_flight;
    bool     changed;
};

struct EraScgSplitReport {
    int mne_clubs_reassigned;
    int mne_removed_from_srb;
    int srb_d1_count;
    int srb_d2_count;
    int mne_d1_count;
    int mne_d2_count;
    int srb_in_mne_leaks;
    int mne_in_srb_leaks;
};

static inline int era_scg_club_priority_pure(const EraScgClubSlot& c, bool prefer_top_flight) {
    int sc = 0;
    if (prefer_top_flight && c.was_top_flight) sc += 500000;
    if (c.last_pos >= 1u && c.last_pos <= 24u) {
        sc += (25 - static_cast<int>(c.last_pos)) * 5000;
    }
    sc += static_cast<int>(c.rep);
    return sc;
}

static inline EraScgSplitReport era_scg_split_leagues_pure(EraScgClubSlot* clubs, int n) {
    EraScgSplitReport rpt{};
    if (!clubs || n <= 0) return rpt;

    // 1. Reassign all Montenegrin clubs to MNE (68002127) and pull them out of Serbian divisions
    for (int i = 0; i < n; ++i) {
        clubs[i].changed = false;
        clubs[i].was_top_flight = (clubs[i].div_uid == ET_COMP_YUG_FIRST);
        if (era_is_mne_club_uid_pure(clubs[i].club_uid) ||
            clubs[i].div_uid == ET_COMP_YUG_MNE_D1 || clubs[i].div_uid == ET_COMP_YUG_MNE_D2) {
            if (clubs[i].nation_uid != ET_NAT_MONTENEGRO) {
                clubs[i].nation_uid = ET_NAT_MONTENEGRO;
                clubs[i].changed = true;
                ++rpt.mne_clubs_reassigned;
            }
            if (clubs[i].div_uid == ET_COMP_YUG_FIRST || clubs[i].div_uid == ET_COMP_YUG_SRB_D2 ||
                era_is_srb_tier3_div_pure(clubs[i].div_uid)) {
                clubs[i].div_uid = ET_COMP_YUG_MNE_D1;
                clubs[i].changed = true;
                ++rpt.mne_removed_from_srb;
            }
        } else {
            // Ensure no Serbian club sits inside Montenegrin leagues
            if (clubs[i].div_uid == ET_COMP_YUG_MNE_D1 || clubs[i].div_uid == ET_COMP_YUG_MNE_D2) {
                clubs[i].div_uid = ET_COMP_YUG_SRB_D2;
                clubs[i].changed = true;
            }
        }
    }

    auto count_div = [&](uint32_t d) {
        int c = 0;
        for (int i = 0; i < n; ++i) if (clubs[i].div_uid == d) ++c;
        return c;
    };

    // 2. Rebalance Prva CFL Montenegro (5745020) to EXACTLY 10 MNE clubs (overflow -> 5754888)
    while (count_div(ET_COMP_YUG_MNE_D1) > 10) {
        int worst = -1, worst_sc = 0x7FFFFFFF;
        for (int i = 0; i < n; ++i) {
            if (clubs[i].div_uid != ET_COMP_YUG_MNE_D1) continue;
            int sc = era_scg_club_priority_pure(clubs[i], true);
            if (sc < worst_sc) { worst_sc = sc; worst = i; }
        }
        if (worst < 0) break;
        clubs[worst].div_uid = ET_COMP_YUG_MNE_D2;
        clubs[worst].changed = true;
    }
    while (count_div(ET_COMP_YUG_MNE_D1) < 10) {
        int best = -1, best_sc = -0x7FFFFFFF;
        for (int i = 0; i < n; ++i) {
            if (clubs[i].nation_uid != ET_NAT_MONTENEGRO || clubs[i].div_uid == ET_COMP_YUG_MNE_D1) continue;
            int sc = era_scg_club_priority_pure(clubs[i], false) +
                     (clubs[i].div_uid == ET_COMP_YUG_MNE_D2 ? 200000 : 0);
            if (sc > best_sc) { best_sc = sc; best = i; }
        }
        if (best < 0) break;
        clubs[best].div_uid = ET_COMP_YUG_MNE_D1;
        clubs[best].changed = true;
    }

    // 3. Rebalance Serbian SuperLiga (132321) to EXACTLY 12 SRB clubs (refill from 5776050)
    while (count_div(ET_COMP_YUG_FIRST) < 12) {
        int best = -1, best_sc = -0x7FFFFFFF;
        for (int i = 0; i < n; ++i) {
            if (clubs[i].nation_uid == ET_NAT_MONTENEGRO || clubs[i].div_uid != ET_COMP_YUG_SRB_D2) continue;
            int sc = era_scg_club_priority_pure(clubs[i], false);
            if (sc > best_sc) { best_sc = sc; best = i; }
        }
        if (best < 0) break;
        clubs[best].div_uid = ET_COMP_YUG_FIRST;
        clubs[best].changed = true;
    }
    while (count_div(ET_COMP_YUG_FIRST) > 12) {
        int worst = -1, worst_sc = 0x7FFFFFFF;
        for (int i = 0; i < n; ++i) {
            if (clubs[i].div_uid != ET_COMP_YUG_FIRST) continue;
            int sc = era_scg_club_priority_pure(clubs[i], false);
            if (sc < worst_sc) { worst_sc = sc; worst = i; }
        }
        if (worst < 0) break;
        clubs[worst].div_uid = ET_COMP_YUG_SRB_D2;
        clubs[worst].changed = true;
    }

    // 4. Refill Serbian First League (5776050) to EXACTLY 20 SRB clubs (from SRB Tier 3 / Lower)
    while (count_div(ET_COMP_YUG_SRB_D2) < 20) {
        int best = -1, best_sc = -0x7FFFFFFF;
        for (int i = 0; i < n; ++i) {
            if (clubs[i].nation_uid == ET_NAT_MONTENEGRO) continue;
            if (!era_is_srb_tier3_div_pure(clubs[i].div_uid) && clubs[i].div_uid != ET_COMP_YUG_LOWER) continue;
            int sc = era_scg_club_priority_pure(clubs[i], false) +
                     (era_is_srb_tier3_div_pure(clubs[i].div_uid) ? 200000 : 0);
            if (sc > best_sc) { best_sc = sc; best = i; }
        }
        if (best < 0) break;
        clubs[best].div_uid = ET_COMP_YUG_SRB_D2;
        clubs[best].changed = true;
    }

    // 5. Final integrity tally
    for (int i = 0; i < n; ++i) {
        if (clubs[i].div_uid == ET_COMP_YUG_FIRST) {
            ++rpt.srb_d1_count;
            if (clubs[i].nation_uid == ET_NAT_MONTENEGRO) ++rpt.mne_in_srb_leaks;
        } else if (clubs[i].div_uid == ET_COMP_YUG_SRB_D2) {
            ++rpt.srb_d2_count;
            if (clubs[i].nation_uid == ET_NAT_MONTENEGRO) ++rpt.mne_in_srb_leaks;
        } else if (clubs[i].div_uid == ET_COMP_YUG_MNE_D1) {
            ++rpt.mne_d1_count;
            if (clubs[i].nation_uid != ET_NAT_MONTENEGRO) ++rpt.srb_in_mne_leaks;
        } else if (clubs[i].div_uid == ET_COMP_YUG_MNE_D2) {
            ++rpt.mne_d2_count;
            if (clubs[i].nation_uid != ET_NAT_MONTENEGRO) ++rpt.srb_in_mne_leaks;
        }
    }
    return rpt;
}

// Pure YUG_SECOND_DIVISION post-2006 promotion count override:
//   - 5745020 (Prva CFL Montenegro): 0 promotions to Serbian SuperLiga!
//   - 5776050 (Serbian First League): 3 direct promotions (2 when flag_1a4==1), matching 12-team SRB D1!
static inline int era_yug_d2_promo_count_pure(uint32_t comp_uid,
                                              uint16_t start_year,
                                              uint16_t cur_year,
                                              uint8_t  flag_1a4) {
    if (start_year > 2005u || cur_year < 2006u) return -1; // use native stock value
    if (comp_uid == ET_COMP_YUG_MNE_D1) return 0;
    if (comp_uid == ET_COMP_YUG_SRB_D2) return (flag_1a4 == 0u) ? 3 : 2;
    return -1;
}

// Pure Montenegro 2007/08+ UEFA slot selector (1 UCL 1QR + 2 UEFA Cup 1QR, zero slot overflow / 0 OOB!):
struct EraEuroSlotCand {
    int32_t  club_uid;
    int32_t  nation_uid;
    uint32_t div_uid;
    uint8_t  last_pos;
    int16_t  rep;
    uint32_t cont_comp_uid; // 0, ET_COMP_UCL, ET_COMP_UEFA_CUP_UEL
    uint8_t  cont_round;    // 3=UCL 1QR, 2=UEFA Cup 1QR
    bool     is_human;
};

struct EraMneUefaResult {
    int32_t ucl_q1_uid;
    int32_t uefa_q1_uids[2];
    int     ucl_q1_total_before;
    int     ucl_q1_total_after;
    int     uefa_q1_total_before;
    int     uefa_q1_total_after;
    int     swapped_out_count;
};

static inline bool era_should_assign_mne_uefa_pure(uint16_t start_year,
                                                   uint16_t cur_year,
                                                   bool     modern_formats_cfg) {
    return (start_year <= 2005u && !modern_formats_cfg && cur_year >= 2007u);
}

static inline bool era_should_assign_gib_uefa_pure(uint16_t start_year,
                                                   uint16_t cur_year,
                                                   bool     modern_formats_cfg) {
    return (start_year < 2014u && !modern_formats_cfg && cur_year >= 2014u);
}

static inline bool era_should_assign_kos_uefa_pure(uint16_t start_year,
                                                   uint16_t cur_year,
                                                   bool     modern_formats_cfg) {
    return (start_year < 2017u && !modern_formats_cfg && cur_year >= 2017u);
}

static inline bool era_is_protected_emerging_uefa_nat_pure(int32_t nat_uid) {
    return (nat_uid == ET_NAT_MONTENEGRO || nat_uid == ET_NAT_GIBRALTAR || nat_uid == ET_NAT_KOSOVO);
}

enum EraEmergingUefaMode : uint8_t {
    ERA_EMERGING_CLASSIC = 0u, // <2021 (or DynamicFormatEvolution=0): UCL 1QR + UEFA Cup/UEL 1QR
    ERA_EMERGING_UECL32  = 1u, // 2021..2023 pre-Swiss UECL-32: UCL 1QR + UECL (1301398)
    ERA_EMERGING_SWISS36 = 2u  // 2024+ Swiss-36: yield cleanly to 55-nation Access List
};

static inline EraEmergingUefaMode era_emerging_uefa_mode_pure(uint16_t cur_year,
                                                              bool     uecl32_active,
                                                              bool     swiss36_active) {
    if (swiss36_active && cur_year >= 2024u) return ERA_EMERGING_SWISS36;
    if (uecl32_active && cur_year >= 2021u && cur_year <= 2023u) return ERA_EMERGING_UECL32;
    return ERA_EMERGING_CLASSIC;
}

// Pure predicate: should a newly woken emerging UEFA nation be registered inside EUR_SEEDING+0x48
// so EUR_SEEDING::update_coefficients (0x00B63AA0) & Access List track its live 5-year UEFA coeff?
static inline bool era_should_register_eur_coeff_nation_pure(int32_t  nat_uid,
                                                             uint16_t start_year,
                                                             uint16_t cur_year) {
    if (start_year >= 2024u) return false;
    if (nat_uid == ET_NAT_MONTENEGRO) return (cur_year >= 2006u);
    if (nat_uid == ET_NAT_GIBRALTAR)  return (cur_year >= 2013u);
    if (nat_uid == ET_NAT_KOSOVO)     return (cur_year >= 2016u);
    return false;
}

struct EraEmergingUefaResult {
    int32_t mne_ucl_uid;
    int32_t mne_uefa_uids[2];
    int32_t gib_ucl_uid;
    int32_t gib_uefa_uid;
    int32_t kos_ucl_uid;
    int32_t kos_uefa_uid;
    int32_t mne_uecl_uids[2];
    int32_t gib_uecl_uid;
    int32_t kos_uecl_uid;
    int     ucl_q1_total_before;
    int     ucl_q1_total_after;
    int     uefa_q1_total_before;
    int     uefa_q1_total_after;
    int     swapped_out_count;
};

// Unified emerging-UEFA-nation Q1 slot allocator (MNE >= 2007, GIB >= 2014, KOS >= 2017):
//   * Strictly no-op when start_year >= 2024, modern_formats_cfg == true, or Swiss-36 (2024+) is active!
//   * In Classic mode (<2021): preserves EXACT UCL 1QR & UEFA Cup 1QR bracket counts (0 array-access OOB).
//   * In UECL-32 mode (2021..2023): preserves exact UCL 1QR count & assigns emerging runners-up directly
//     to UECL (1301398, round=1) matching real 2021-2023 UEFA Access List (ranks 34-55 -> UCL 1QR + UECL).
//   * Never evicts human-managed clubs OR any already-admitted MNE / GIB / KOS club
//     (zero slot duplication or cross-nation eviction conflicts when all 3 coexist!).
static inline EraEmergingUefaResult era_assign_emerging_uefa_nations_pure(
    EraEuroSlotCand*    pool,
    int                 n,
    uint16_t            start_year,
    uint16_t            cur_year,
    bool                modern_formats_cfg,
    EraEmergingUefaMode mode = ERA_EMERGING_CLASSIC) {
    EraEmergingUefaResult res{};
    res.mne_ucl_uid = res.mne_uefa_uids[0] = res.mne_uefa_uids[1] = -1;
    res.gib_ucl_uid = res.gib_uefa_uid = -1;
    res.kos_ucl_uid = res.kos_uefa_uid = -1;
    res.mne_uecl_uids[0] = res.mne_uecl_uids[1] = -1;
    res.gib_uecl_uid = res.kos_uecl_uid = -1;
    if (!pool || n <= 0) return res;

    for (int i = 0; i < n; ++i) {
        if (pool[i].cont_comp_uid == ET_COMP_UCL && pool[i].cont_round == 3u) ++res.ucl_q1_total_before;
        if (pool[i].cont_comp_uid == ET_COMP_UEFA_CUP_UEL && pool[i].cont_round == 2u) ++res.uefa_q1_total_before;
    }

    if (start_year >= 2024u || modern_formats_cfg || mode == ERA_EMERGING_SWISS36) {
        res.ucl_q1_total_after  = res.ucl_q1_total_before;
        res.uefa_q1_total_after = res.uefa_q1_total_before;
        return res;
    }

    auto find_lowest_victim = [&](uint32_t comp_uid, uint8_t rnd) -> int {
        int vic = -1, lowest_rep = 0x7FFFFFFF;
        for (int i = 0; i < n; ++i) {
            if (pool[i].cont_comp_uid != comp_uid || pool[i].cont_round != rnd) continue;
            if (pool[i].is_human || era_is_protected_emerging_uefa_nat_pure(pool[i].nation_uid)) continue;
            if (pool[i].rep < lowest_rep) { lowest_rep = pool[i].rep; vic = i; }
        }
        return vic;
    };

    auto admit_nation = [&](int32_t nat_uid, uint32_t pref_div, int want_ucl, int want_sec,
                            int32_t* out_ucl, int32_t* out_uefa, int32_t* out_uecl, int out_sec_cap) {
        int need_total = want_ucl + want_sec;
        if (need_total <= 0) return;

        int picked[4] = { -1, -1, -1, -1 };
        int picked_n = 0;
        for (int k = 0; k < need_total && k < 4; ++k) {
            int best = -1, best_sc = -0x7FFFFFFF;
            for (int i = 0; i < n; ++i) {
                if (pool[i].nation_uid != nat_uid) continue;
                if (pool[i].cont_comp_uid != 0u) continue;
                bool dup = false;
                for (int j = 0; j < picked_n; ++j) if (picked[j] == i) dup = true;
                if (dup) continue;
                int sc = ((pref_div != 0u && pool[i].div_uid == pref_div) ? 1000000 : 0) +
                         ((pool[i].last_pos >= 1u && pool[i].last_pos <= 24u)
                              ? (25 - static_cast<int>(pool[i].last_pos)) * 10000 : 0) +
                         static_cast<int>(pool[i].rep);
                if (sc > best_sc) { best_sc = sc; best = i; }
            }
            if (best >= 0) picked[picked_n++] = best;
        }
        if (picked_n <= 0) return;

        int cur_ucl = 0, cur_sec = 0;
        const uint32_t sec_comp = (mode == ERA_EMERGING_UECL32) ? ET_COMP_INTERTOTO : ET_COMP_UEFA_CUP_UEL;
        for (int i = 0; i < n; ++i) {
            if (pool[i].nation_uid != nat_uid) continue;
            if (pool[i].cont_comp_uid == ET_COMP_UCL) ++cur_ucl;
            if (pool[i].cont_comp_uid == sec_comp)    ++cur_sec;
        }

        int cursor = 0;
        while (cur_ucl < want_ucl && cursor < picked_n) {
            int vic = find_lowest_victim(ET_COMP_UCL, 3u);
            if (vic < 0) break;
            pool[vic].cont_comp_uid = 0u;
            pool[vic].cont_round    = 0u;
            pool[picked[cursor]].cont_comp_uid = ET_COMP_UCL;
            pool[picked[cursor]].cont_round    = 3u;
            if (out_ucl) *out_ucl = pool[picked[cursor]].club_uid;
            ++cur_ucl;
            ++cursor;
            ++res.swapped_out_count;
        }
        int u_out = 0;
        while (cur_sec < want_sec && cursor < picked_n) {
            if (mode == ERA_EMERGING_UECL32) {
                // Direct UECL (1301398) tag without shrinking UEL bracket; uecl32_launch_stage0_qual prioritizes tagged clubs!
                pool[picked[cursor]].cont_comp_uid = ET_COMP_INTERTOTO;
                pool[picked[cursor]].cont_round    = 1u;
                if (out_uecl && u_out < out_sec_cap) out_uecl[u_out++] = pool[picked[cursor]].club_uid;
                ++cur_sec;
                ++cursor;
                ++res.swapped_out_count;
            } else {
                int vic = find_lowest_victim(ET_COMP_UEFA_CUP_UEL, 2u);
                if (vic < 0) break;
                pool[vic].cont_comp_uid = 0u;
                pool[vic].cont_round    = 0u;
                pool[picked[cursor]].cont_comp_uid = ET_COMP_UEFA_CUP_UEL;
                pool[picked[cursor]].cont_round    = 2u;
                if (out_uefa && u_out < out_sec_cap) out_uefa[u_out++] = pool[picked[cursor]].club_uid;
                ++cur_sec;
                ++cursor;
                ++res.swapped_out_count;
            }
        }
    };

    if (era_should_assign_mne_uefa_pure(start_year, cur_year, modern_formats_cfg)) {
        admit_nation(ET_NAT_MONTENEGRO, ET_COMP_YUG_MNE_D1, 1, 2, &res.mne_ucl_uid, res.mne_uefa_uids, res.mne_uecl_uids, 2);
    }
    if (era_should_assign_gib_uefa_pure(start_year, cur_year, modern_formats_cfg)) {
        admit_nation(ET_NAT_GIBRALTAR, 36532636u, 1, 1, &res.gib_ucl_uid, &res.gib_uefa_uid, &res.gib_uecl_uid, 1);
    }
    if (era_should_assign_kos_uefa_pure(start_year, cur_year, modern_formats_cfg)) {
        admit_nation(ET_NAT_KOSOVO, ET_COMP_KOS_SUPERLIGA, 1, 1, &res.kos_ucl_uid, &res.kos_uefa_uid, &res.kos_uecl_uid, 1);
    }

    for (int i = 0; i < n; ++i) {
        if (pool[i].cont_comp_uid == ET_COMP_UCL && pool[i].cont_round == 3u) ++res.ucl_q1_total_after;
        if (pool[i].cont_comp_uid == ET_COMP_UEFA_CUP_UEL && pool[i].cont_round == 2u) ++res.uefa_q1_total_after;
    }
    return res;
}

static inline EraMneUefaResult era_assign_mne_uefa_2007_pure(EraEuroSlotCand* pool, int n) {
    EraEmergingUefaResult er = era_assign_emerging_uefa_nations_pure(pool, n, 2005u, 2007u, false);
    EraMneUefaResult res{};
    res.ucl_q1_uid           = er.mne_ucl_uid;
    res.uefa_q1_uids[0]      = er.mne_uefa_uids[0];
    res.uefa_q1_uids[1]      = er.mne_uefa_uids[1];
    res.ucl_q1_total_before  = er.ucl_q1_total_before;
    res.ucl_q1_total_after   = er.ucl_q1_total_after;
    res.uefa_q1_total_before = er.uefa_q1_total_before;
    res.uefa_q1_total_after  = er.uefa_q1_total_after;
    res.swapped_out_count    = er.swapped_out_count;
    return res;
}

static void era_timeline_capture_nt_mgr_live(void* nt_mgr) {
    if (is_plausible_ptr(nt_mgr)) g_et_nt_mgr_ptr = nt_mgr;
}

static void* era_timeline_get_nt_mgr_live() {
    if (is_plausible_ptr(g_et_nt_mgr_ptr)) return g_et_nt_mgr_ptr;
    void* gs = *reinterpret_cast<void**>(VA_ET_GAME_SERVER_PTR);
    if (is_plausible_ptr(gs)) {
        void* nm = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(gs) + 0x5EC);
        if (is_plausible_ptr(nm)) {
            g_et_nt_mgr_ptr = nm;
            return nm;
        }
    }
    return nullptr;
}

static inline bool era_is_mne_heritage_uid_pure(int32_t uid, const int32_t* sorted_uids, int n) {
    if (!sorted_uids || n <= 0 || uid <= 0) return false;
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int mid = lo + ((hi - lo) >> 1);
        if (sorted_uids[mid] == uid) return true;
        if (sorted_uids[mid] < uid) lo = mid + 1;
        else hi = mid - 1;
    }
    return false;
}

static void era_build_profile_asset_path_w(const wchar_t* filename_w, wchar_t* out_w, size_t cap) {
    if (!out_w || cap == 0u) return;
    out_w[0] = L'\0';
    if (g_era.db_dir_w[0]) {
        _snwprintf(out_w, cap - 1u, L"%ls\\%ls", g_era.db_dir_w, filename_w);
        if (GetFileAttributesW(out_w) != INVALID_FILE_ATTRIBUTES) return;
    }
    // Fallback relative to DLL directory (e.g. if save loaded before profile db_dir_w was refreshed)
    HMODULE hm = nullptr;
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&era_build_profile_asset_path_w), &hm) && hm) {
        wchar_t base[MAX_PATH] = {};
        if (GetModuleFileNameW(hm, base, MAX_PATH) > 0) {
            wchar_t* sl = wcsrchr(base, L'\\');
            if (sl) {
                *sl = L'\0';
                wchar_t pid_w[32] = L"2005_06";
                if (g_era.profile_id[0]) {
                    MultiByteToWideChar(CP_UTF8, 0, g_era.profile_id, -1, pid_w, 32);
                }
                _snwprintf(out_w, cap - 1u, L"%ls\\data\\db_profiles\\%ls\\%ls", base, pid_w, filename_w);
                if (GetFileAttributesW(out_w) != INVALID_FILE_ATTRIBUTES) return;
                _snwprintf(out_w, cap - 1u, L"%ls\\data\\db_profiles\\2005_06\\%ls", base, filename_w);
            }
        }
    }
}

static void era_load_scg_to_mne_uids_from_profile() {
    g_et_mne_uid_count = 0;
    g_et_mne_uids_loaded = true;
    wchar_t path_w[MAX_PATH] = {};
    era_build_profile_asset_path_w(L"scg_to_mne_uids.bin", path_w, MAX_PATH);
    if (!path_w[0]) return;
    HANDLE hf = CreateFileW(path_w, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                            OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return;
    uint8_t hdr[8] = {};
    DWORD rd = 0;
    if (ReadFile(hf, hdr, 8, &rd, nullptr) && rd == 8 && memcmp(hdr, "MNEU", 4) == 0) {
        uint32_t cnt = *reinterpret_cast<const uint32_t*>(hdr + 4);
        if (cnt > static_cast<uint32_t>(ET_MAX_MNE_UIDS)) cnt = static_cast<uint32_t>(ET_MAX_MNE_UIDS);
        if (cnt > 0 && ReadFile(hf, g_et_mne_uids, cnt * sizeof(int32_t), &rd, nullptr)) {
            g_et_mne_uid_count = static_cast<int>(rd / sizeof(int32_t));
        }
    }
    CloseHandle(hf);
    log_newgame_diag("ERA_TIMELINE: loaded %d verified SCG->MNE heritage UIDs", g_et_mne_uid_count);
}

static bool era_timeline_is_mne_heritage_uid_live(int32_t puid) {
    if (g_era.start_year > 2005u || puid <= 0) return false;
    if (!g_et_mne_uids_loaded) era_load_scg_to_mne_uids_from_profile();
    return era_is_mne_heritage_uid_pure(puid, g_et_mne_uids, g_et_mne_uid_count);
}

// Binary-verified split DB_TABLE accessor matching 0x00B1DCFC & 0x00B21B8F
static inline int32_t et_per_db_count(void* per_db) {
    if (!is_plausible_ptr(per_db)) return 0;
    void* arr = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(per_db) + 4);
    if (!is_plausible_ptr(arr)) return 0;
    int32_t cnt = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(arr) + 8);
    return (cnt > 0 && cnt < 2000000) ? cnt : 0;
}

static inline void* et_per_db_get_at(void* per_db, int32_t idx) {
    if (!is_plausible_ptr(per_db) || idx < 0) return nullptr;
    uint8_t* pdb = reinterpret_cast<uint8_t*>(per_db);
    void* arr = *reinterpret_cast<void**>(pdb + 4);
    if (!is_plausible_ptr(arr)) return nullptr;
    int32_t cnt = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(arr) + 8);
    if (idx >= cnt) return nullptr;
    int32_t split_n = *reinterpret_cast<const int32_t*>(pdb + 0x18);
    void* container = (idx < split_n) ? static_cast<void*>(pdb + 0x10) : arr;
    void** vt = *reinterpret_cast<void***>(container);
    if (!is_plausible_ptr(vt) || !is_plausible_ptr(vt[0x28 / 4])) return nullptr;
    using GetAtFn = void* (__thiscall*)(void*, int32_t);
    return reinterpret_cast<GetAtFn>(vt[0x28 / 4])(container, idx);
}

// =============================================================================
// 5. Historical Youth Regens Table & Pure Scheduler (regens_2005_06.bin)
// =============================================================================
#pragma pack(push, 1)
struct HistRegenRec {
    int32_t  uid;
    int32_t  nation_uid;
    int32_t  debut_club_uid;
    uint16_t debut_year;
    uint16_t dob_year;
    uint16_t dob_doy;
    uint8_t  pos_idx;      // 0..14: GK,SW,DL,DC,DR,DM,ML,MC,MR,AML,AMC,AMR,ST,WBL,WBR
    uint8_t  start_ca;
    uint8_t  target_pa;
    uint8_t  height_cm;
    uint8_t  weight_kg;
    uint8_t  pad;
    char     first_name[32];
    char     second_name[32];
    char     common_name[40];
};
#pragma pack(pop)
static_assert(sizeof(HistRegenRec) == 128, "HistRegenRec must be exactly 128 bytes");

static constexpr int     ET_MAX_HIST_REGENS       = 6144;
static constexpr uint8_t ET_STAR_GLOBAL_PA_MIN    = 155u; // Always-spawn global icons on Small DB (12 stars in 2006)
static constexpr uint8_t ET_STAR_LOADED_PA_MIN    = 145u; // Additional stars for playable/loaded nations
static constexpr int     ET_STAR_FALLBACK_MAX_YR  = 64;

static HistRegenRec g_et_regens[ET_MAX_HIST_REGENS] = {};
static uint8_t      g_et_regen_spawned[ET_MAX_HIST_REGENS] = {};
static int32_t      g_et_reshaped_live_puids[ET_MAX_HIST_REGENS] = {};
static int          g_et_reshaped_live_count = 0;
static int          g_et_regen_count = 0;
static bool         g_et_regens_loaded = false;
static SRWLOCK      g_et_regen_srw = SRWLOCK_INIT;
static std::atomic<uint32_t> g_et_regens_spawned_total{ 0u };

static inline bool era_is_live_puid_reshaped(int32_t puid) {
    for (int i = 0; i < g_et_reshaped_live_count; ++i) {
        if (g_et_reshaped_live_puids[i] == puid) return true;
    }
    return false;
}

static inline void era_record_live_puid_reshaped(int32_t puid) {
    if (puid <= 0 || era_is_live_puid_reshaped(puid)) return;
    if (g_et_reshaped_live_count < ET_MAX_HIST_REGENS) {
        g_et_reshaped_live_puids[g_et_reshaped_live_count++] = puid;
    }
}

static inline bool era_load_hist_regens_from_file_w(const wchar_t* bin_path_w,
                                                    HistRegenRec* out_arr,
                                                    int cap,
                                                    int* out_count) {
    if (out_count) *out_count = 0;
    if (!bin_path_w || !bin_path_w[0] || !out_arr || cap <= 0) return false;
    HANDLE hf = CreateFileW(bin_path_w, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                            OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return false;
    struct { char magic[4]; uint32_t ver; uint32_t count; uint32_t rec_sz; } hdr{};
    DWORD rd = 0;
    bool ok = false;
    if (ReadFile(hf, &hdr, sizeof(hdr), &rd, nullptr) && rd == sizeof(hdr) &&
        memcmp(hdr.magic, "HREG", 4) == 0 && hdr.ver == 1u && hdr.rec_sz == sizeof(HistRegenRec)) {
        int n = static_cast<int>(hdr.count);
        if (n > cap) n = cap;
        if (n > 0) {
            DWORD want = static_cast<DWORD>(n * sizeof(HistRegenRec));
            if (ReadFile(hf, out_arr, want, &rd, nullptr) && rd == want) {
                if (out_count) *out_count = n;
                ok = true;
            }
        }
    }
    CloseHandle(hf);
    return ok;
}

static void era_ensure_hist_regens_loaded() {
    if (g_et_regens_loaded) return;
    AcquireSRWLockExclusive(&g_et_regen_srw);
    if (!g_et_regens_loaded) {
        g_et_regens_loaded = true;
        g_et_regen_count = 0;
        memset(g_et_regen_spawned, 0, sizeof(g_et_regen_spawned));
        if (g_era.start_year < 2024u) {
            wchar_t pid_w[32] = L"2005_06";
            if (g_era.profile_id[0]) {
                MultiByteToWideChar(CP_UTF8, 0, g_era.profile_id, -1, pid_w, 32);
            }
            wchar_t fname_w[64] = {};
            _snwprintf(fname_w, 63, L"regens_%ls.bin", pid_w);
            wchar_t path_w[MAX_PATH] = {};
            era_build_profile_asset_path_w(fname_w, path_w, MAX_PATH);
            int cnt = 0;
            if (era_load_hist_regens_from_file_w(path_w, g_et_regens, ET_MAX_HIST_REGENS, &cnt)) {
                g_et_regen_count = cnt;
                log_newgame_diag("ERA_HIST_REGENS: loaded %d balanced historical regens for profile=%s",
                                 cnt, g_era.profile_id);
            }
        }
    }
    ReleaseSRWLockExclusive(&g_et_regen_srw);
}

// Pure unit-testable historical regen picker:
//   - Picks highest-priority unspawned historical regen due in `cur_year`
//     (exact debut_club_uid match first, then same nation_uid match; optional 1-year catch-up).
//   - Marks spawned[idx] = 1 atomically so zero duplicate spawns ever occur.
//   - Enforces valid start_ca <= target_pa.
static inline int era_regen_pick_next_pure(const HistRegenRec* arr,
                                           uint8_t* spawned,
                                           int count,
                                           uint16_t cur_year,
                                           int32_t club_uid,
                                           int32_t nation_uid) {
    if (!arr || !spawned || count <= 0 || cur_year < 2000u) return -1;
    // Pass 1: exact (debut_year == cur_year, debut_club_uid == club_uid)
    if (club_uid > 0) {
        for (int i = 0; i < count; ++i) {
            if (spawned[i]) continue;
            if (arr[i].debut_year == cur_year && arr[i].debut_club_uid == club_uid &&
                arr[i].start_ca <= arr[i].target_pa) {
                spawned[i] = 1u;
                return i;
            }
        }
    }
    // Pass 2: exact (debut_year == cur_year, nation_uid == nation_uid)
    if (nation_uid > 0) {
        for (int i = 0; i < count; ++i) {
            if (spawned[i]) continue;
            if (arr[i].debut_year == cur_year && arr[i].nation_uid == nation_uid &&
                arr[i].start_ca <= arr[i].target_pa) {
                spawned[i] = 1u;
                return i;
            }
        }
    }
    // Pass 3: 1-year catch-up for stars whose debut club wasn't loaded last intake
    if (nation_uid > 0 && cur_year >= 2001u) {
        for (int i = 0; i < count; ++i) {
            if (spawned[i]) continue;
            if (arr[i].debut_year == static_cast<uint16_t>(cur_year - 1u) &&
                arr[i].nation_uid == nation_uid && arr[i].target_pa >= ET_STAR_GLOBAL_PA_MIN &&
                arr[i].start_ca <= arr[i].target_pa) {
                spawned[i] = 1u;
                return i;
            }
        }
    }
    return -1;
}

// Pure holiday-skip-proof Small-DB Star Fallback schedule check
static inline bool era_should_run_star_fallback_pure(uint16_t start_year,
                                                     uint16_t cur_year,
                                                     uint8_t  cur_month,
                                                     uint8_t  cur_day,
                                                     uint16_t last_intake_year) {
    if (start_year >= 2024u) return false;
    if (cur_year <= start_year || cur_year < 2000u || cur_year > 2026u) return false;
    if (cur_year <= last_intake_year) return false;
    return (cur_month > 6u) || (cur_month == 6u && cur_day >= 20u);
}

static inline bool era_is_star_fallback_eligible_pure(const HistRegenRec& rec,
                                                      uint16_t cur_year,
                                                      bool nation_is_playable) {
    if (rec.debut_year != cur_year) return false;
    if (rec.start_ca == 0u || rec.start_ca > rec.target_pa || rec.target_pa > 200u) return false;
    if (rec.target_pa >= ET_STAR_GLOBAL_PA_MIN) return true;
    return nation_is_playable && (rec.target_pa >= ET_STAR_LOADED_PA_MIN);
}

// Pure position writer for FM 2006 80-byte PLAYING_DATA+0x1C (verified exact offsets!)
static inline void era_apply_regen_pos_to_pld80_pure(uint8_t pld80[80], uint8_t pos_idx, uint8_t ca) {
    if (!pld80) return;
    if (pos_idx > 14u) pos_idx = 7u; // MC fallback
    static const uint8_t kPosOff[15] = { 0, 1, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24 };
    for (int i = 0; i < 15; ++i) pld80[kPosOff[i]] = 1u;
    pld80[kPosOff[pos_idx]] = 20u;
    uint8_t dl = pld80[12], dc = pld80[13], dr = pld80[14], dm = pld80[15];
    uint8_t ml = pld80[16], mc = pld80[17], mr = pld80[18];
    uint8_t aml = pld80[19], amc = pld80[20], amr = pld80[21], st = pld80[22];
    uint8_t wbl = pld80[23], wbr = pld80[24];
    auto mx2 = [](uint8_t a, uint8_t b) { return a > b ? a : b; };
    auto mx3 = [&](uint8_t a, uint8_t b, uint8_t c) { return mx2(mx2(a, b), c); };
    auto mx4 = [&](uint8_t a, uint8_t b, uint8_t c, uint8_t d) { return mx2(mx2(a, b), mx2(c, d)); };
    pld80[2]  = mx3(dl, dc, dr);
    pld80[3]  = dm;
    pld80[4]  = mx3(ml, mc, mr);
    pld80[5]  = mx3(aml, amc, amr);
    pld80[6]  = st;
    pld80[7]  = mx2(wbl, wbr);
    pld80[8]  = (mx4(aml, amc, amr, st) >= 15u) ? 10u : 1u;
    pld80[9]  = mx4(dr, mr, amr, wbr);
    pld80[10] = mx4(dl, ml, aml, wbl);
    pld80[11] = mx2(mx3(dc, dm, mc), mx2(amc, st));
    (void)ca;
}

// =============================================================================
// 5A. Atomic <save>.fm.regens.json Sidecar Persistence (Schema v2, v1-compat)
//     ALWAYS written on every save when g_era.start_year < 2024 (even if 0
//     regens spawned yet), guaranteeing deterministic timeline & regen state!
// =============================================================================
struct EraRegensSidecarState {
    uint16_t start_year;
    bool     scg_split_done;
    bool     gib_active_done;
    bool     kos_active_done;
    uint16_t star_intake_last_year;
    int      spawned_uid_count;
    int      face_remap_count;
    uint32_t hist_takeover_mask;
    uint32_t hist_rename_mask;
};

static bool era_regens_write_sidecar_explicit_w(const wchar_t* sc_path_w,
                                                const char*    profile_id,
                                                uint16_t       start_year,
                                                bool           scg_done,
                                                bool           gib_done,
                                                bool           kos_done,
                                                uint16_t       star_last_yr,
                                                const HistRegenRec* recs,
                                                const uint8_t* spawned,
                                                int            rec_count,
                                                const EraFaceRemapEntry* face_remaps = nullptr,
                                                int            face_remap_count = 0,
                                                uint32_t       hist_to_mask = 0u,
                                                uint32_t       hist_rn_mask = 0u) {
    if (!sc_path_w || !sc_path_w[0] || start_year >= 2024u) return false;
    wchar_t tmp_w[MAX_PATH] = {};
    _snwprintf(tmp_w, MAX_PATH - 1u, L"%ls.tmp", sc_path_w);
    HANDLE hf = CreateFileW(tmp_w, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return false;

    static constexpr size_t BUF_CAP = 262144u;
    char* s_buf = reinterpret_cast<char*>(HeapAlloc(GetProcessHeap(), 0, BUF_CAP));
    if (!s_buf) { CloseHandle(hf); DeleteFileW(tmp_w); return false; }

    size_t p = static_cast<size_t>(snprintf(
        s_buf, BUF_CAP,
        "{\"schema\":4,\"profile\":\"%s\",\"start_year\":%u,"
        "\"scg_split_done\":%d,\"gib_active_done\":%d,\"kos_active_done\":%d,"
        "\"star_intake_last_year\":%u,\"hist_takeover_mask\":%u,\"hist_rename_mask\":%u,\"spawned_uids\":[",
        (profile_id && profile_id[0]) ? profile_id : "2005_06",
        static_cast<unsigned>(start_year),
        scg_done ? 1 : 0, gib_done ? 1 : 0, kos_done ? 1 : 0,
        static_cast<unsigned>(star_last_yr),
        static_cast<unsigned>(hist_to_mask),
        static_cast<unsigned>(hist_rn_mask)));
    bool first = true;
    if (recs && spawned && rec_count > 0) {
        for (int i = 0; i < rec_count && p + 32u < BUF_CAP; ++i) {
            if (!spawned[i]) continue;
            p += static_cast<size_t>(snprintf(s_buf + p, BUF_CAP - p, "%s%d", first ? "" : ",", recs[i].uid));
            first = false;
        }
    }
    p += static_cast<size_t>(snprintf(s_buf + p, BUF_CAP - p, "],\"face_remaps\":["));
    first = true;
    if (face_remaps && face_remap_count > 0) {
        for (int i = 0; i < face_remap_count && p + 40u < BUF_CAP; ++i) {
            if (face_remaps[i].live_puid <= 0 || face_remaps[i].face_uid <= 0) continue;
            p += static_cast<size_t>(snprintf(s_buf + p, BUF_CAP - p, "%s[%d,%d]",
                                              first ? "" : ",",
                                              face_remaps[i].live_puid, face_remaps[i].face_uid));
            first = false;
        }
    }
    p += static_cast<size_t>(snprintf(s_buf + p, BUF_CAP - p, "]}\n"));
    DWORD wr = 0;
    BOOL wok = WriteFile(hf, s_buf, static_cast<DWORD>(p), &wr, nullptr);
    HeapFree(GetProcessHeap(), 0, s_buf);
    FlushFileBuffers(hf);
    CloseHandle(hf);
    if (!wok || wr != static_cast<DWORD>(p)) {
        DeleteFileW(tmp_w);
        return false;
    }
    if (!MoveFileExW(tmp_w, sc_path_w, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        MoveFileExW(tmp_w, sc_path_w, MOVEFILE_REPLACE_EXISTING);
    }
    return true;
}

static bool era_regens_read_sidecar_explicit_w(const wchar_t*         sc_path_w,
                                               const HistRegenRec*    recs,
                                               uint8_t*               spawned,
                                               int                    rec_count,
                                               EraRegensSidecarState* out_state,
                                               EraFaceRemapEntry*     out_remaps = nullptr,
                                               int                    out_remaps_cap = 0) {
    if (out_state) *out_state = EraRegensSidecarState{};
    if (!sc_path_w || !sc_path_w[0]) return false;
    HANDLE hf = CreateFileW(sc_path_w, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                            OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return false;
    DWORD fsz = GetFileSize(hf, nullptr);
    if (fsz == INVALID_FILE_SIZE || fsz == 0 || fsz > 1048576u) { CloseHandle(hf); return false; }
    char* buf = reinterpret_cast<char*>(HeapAlloc(GetProcessHeap(), 0, fsz + 1u));
    if (!buf) { CloseHandle(hf); return false; }
    DWORD rd = 0;
    BOOL ok = ReadFile(hf, buf, fsz, &rd, nullptr);
    CloseHandle(hf);
    if (!ok || rd == 0) { HeapFree(GetProcessHeap(), 0, buf); return false; }
    buf[rd] = '\0';

    auto parse_int_key = [&](const char* key, long def_val) -> long {
        const char* k = strstr(buf, key);
        if (!k) return def_val;
        const char* col = strchr(k, ':');
        if (!col) return def_val;
        return strtol(col + 1, nullptr, 10);
    };

    EraRegensSidecarState st{};
    st.start_year            = static_cast<uint16_t>(parse_int_key("\"start_year\"", 2005));
    st.scg_split_done        = (parse_int_key("\"scg_split_done\"", 0) != 0);
    st.gib_active_done       = (parse_int_key("\"gib_active_done\"", 0) != 0);
    st.kos_active_done       = (parse_int_key("\"kos_active_done\"", 0) != 0);
    st.star_intake_last_year = static_cast<uint16_t>(parse_int_key("\"star_intake_last_year\"", 0));
    st.hist_takeover_mask    = static_cast<uint32_t>(parse_int_key("\"hist_takeover_mask\"", 0));
    st.hist_rename_mask      = static_cast<uint32_t>(parse_int_key("\"hist_rename_mask\"", 0));

    if (spawned && rec_count > 0) {
        memset(spawned, 0, static_cast<size_t>(rec_count));
    }
    const char* arr = strstr(buf, "\"spawned_uids\"");
    const char* p   = arr ? strchr(arr, '[') : strchr(buf, '[');
    if (p) {
        ++p;
        while (*p && *p != ']') {
            while (*p && (*p < '0' || *p > '9') && *p != ']') ++p;
            if (*p == ']' || !*p) break;
            char* endp = nullptr;
            long uid = strtol(p, &endp, 10);
            if (endp == p) break;
            p = endp;
            ++st.spawned_uid_count;
            if (recs && spawned && rec_count > 0) {
                for (int i = 0; i < rec_count; ++i) {
                    if (recs[i].uid == static_cast<int32_t>(uid)) {
                        spawned[i] = 1u;
                        break;
                    }
                }
            }
        }
    }

    // Schema v3: restore persistent donor_live_puid -> historical_face_uid portrait mappings
    const char* fm = strstr(buf, "\"face_remaps\"");
    const char* fp = fm ? strchr(fm, '[') : nullptr;
    if (fp) {
        ++fp;
        while (*fp && *fp != ']') {
            while (*fp && *fp != '[' && *fp != ']') ++fp;
            if (*fp != '[') break;
            ++fp;
            char* e1 = nullptr;
            long live_u = strtol(fp, &e1, 10);
            if (e1 == fp) break;
            fp = e1;
            while (*fp && *fp != ',' && *fp != ']') ++fp;
            if (*fp != ',') break;
            ++fp;
            char* e2 = nullptr;
            long face_u = strtol(fp, &e2, 10);
            if (e2 == fp) break;
            fp = e2;
            while (*fp && *fp != ']') ++fp;
            if (*fp == ']') ++fp;
            if (live_u > 0 && face_u > 0) {
                if (out_remaps && st.face_remap_count < out_remaps_cap) {
                    out_remaps[st.face_remap_count] = { static_cast<int32_t>(live_u), static_cast<int32_t>(face_u) };
                }
                ++st.face_remap_count;
            }
        }
    }

    HeapFree(GetProcessHeap(), 0, buf);
    if (out_state) *out_state = st;
    return true;
}

static void era_regens_save_sidecar_w(const wchar_t* fm_path) {
    if (!fm_path || !fm_path[0] || g_era.start_year >= 2024u) return;
    wchar_t sc[MAX_PATH] = {};
    _snwprintf(sc, MAX_PATH - 1u, L"%ls.regens.json", fm_path);
    static EraFaceRemapEntry s_snap[ERA_MAX_FACE_REMAPS];
    int fmap_n = era_face_remap_snapshot(s_snap, ERA_MAX_FACE_REMAPS);
    AcquireSRWLockShared(&g_et_regen_srw);
    int spawned_n = 0;
    for (int i = 0; i < g_et_regen_count; ++i) if (g_et_regen_spawned[i]) ++spawned_n;
    bool ok = era_regens_write_sidecar_explicit_w(
        sc, g_era.profile_id, g_era.start_year,
        g_et_scg_split_done, g_et_gib_active_done, g_et_kos_active_done,
        g_et_star_intake_last_year,
        g_et_regens, g_et_regen_spawned, g_et_regen_count,
        s_snap, fmap_n,
        hist_events_get_takeover_mask(), hist_events_get_rename_mask());
    ReleaseSRWLockShared(&g_et_regen_srw);
    log_newgame_diag("ERA_REGENS_SIDECAR_SAVE: ok=%d profile=%s scg=%d star_yr=%u spawned=%d face_remaps=%d hist_to=0x%X hist_rn=0x%X",
                     ok ? 1 : 0, g_era.profile_id,
                     g_et_scg_split_done ? 1 : 0,
                     static_cast<unsigned>(g_et_star_intake_last_year), spawned_n, fmap_n,
                     static_cast<unsigned>(hist_events_get_takeover_mask()),
                     static_cast<unsigned>(hist_events_get_rename_mask()));
}

static void era_regens_load_sidecar_w(const wchar_t* fm_path) {
    if (!fm_path || !fm_path[0] || g_era.start_year >= 2024u) return;
    era_ensure_hist_regens_loaded();
    g_et_last_day_key = 0u;
    g_et_reshaped_live_count = 0;
    era_face_remap_clear();
    wchar_t sc[MAX_PATH] = {};
    _snwprintf(sc, MAX_PATH - 1u, L"%ls.regens.json", fm_path);
    static EraFaceRemapEntry s_loaded_remaps[ERA_MAX_FACE_REMAPS];
    EraRegensSidecarState st{};
    AcquireSRWLockExclusive(&g_et_regen_srw);
    bool ok = era_regens_read_sidecar_explicit_w(
        sc, g_et_regens, g_et_regen_spawned, g_et_regen_count, &st,
        s_loaded_remaps, ERA_MAX_FACE_REMAPS);
    if (ok) {
        g_et_scg_split_done          = st.scg_split_done;
        g_et_gib_active_done         = st.gib_active_done;
        g_et_kos_active_done         = st.kos_active_done;
        g_et_kos_clubs_migrated_done = false;
        g_et_star_intake_last_year   = st.star_intake_last_year;
        hist_events_set_masks_from_sidecar(st.hist_takeover_mask, st.hist_rename_mask);
    } else {
        // Legacy classic save created before .regens.json existed: allow idempotent self-heal on load!
        memset(g_et_regen_spawned, 0, sizeof(g_et_regen_spawned));
        g_et_scg_split_done          = false;
        g_et_gib_active_done         = false;
        g_et_kos_active_done         = false;
        g_et_kos_clubs_migrated_done = false;
        g_et_star_intake_last_year   = 0u;
        hist_events_reset_runtime_state();
    }
    ReleaseSRWLockExclusive(&g_et_regen_srw);
    if (ok && st.face_remap_count > 0) {
        int lim = (st.face_remap_count < ERA_MAX_FACE_REMAPS) ? st.face_remap_count : ERA_MAX_FACE_REMAPS;
        for (int i = 0; i < lim; ++i) {
            era_face_remap_set(s_loaded_remaps[i].live_puid, s_loaded_remaps[i].face_uid);
            era_record_live_puid_reshaped(s_loaded_remaps[i].live_puid);
        }
    }
    g_et_post_load_heal_pending = (ok && (st.face_remap_count > 0 || g_et_scg_split_done));
    log_newgame_diag("ERA_REGENS_SIDECAR_LOAD: found=%d scg=%d star_yr=%u spawned=%d face_remaps=%d",
                     ok ? 1 : 0, g_et_scg_split_done ? 1 : 0,
                     static_cast<unsigned>(g_et_star_intake_last_year),
                     st.spawned_uid_count, st.face_remap_count);
}

static void era_timeline_reset_runtime_state() {
    AcquireSRWLockExclusive(&g_et_regen_srw);
    g_et_regens_loaded       = false;
    g_et_regen_count         = 0;
    g_et_reshaped_live_count = 0;
    memset(g_et_regen_spawned, 0, sizeof(g_et_regen_spawned));
    ReleaseSRWLockExclusive(&g_et_regen_srw);
    era_face_remap_clear();
    g_et_post_load_heal_pending = false;
    g_et_mne_uids_loaded       = false;
    g_et_mne_uid_count         = 0;
    g_et_scg_split_done        = false;
    g_et_scg_clubs_split_done  = false;
    g_et_gib_active_done       = false;
    g_et_kos_active_done       = false;
    g_et_kos_clubs_migrated_done = false;
    g_et_star_intake_last_year = 0u;
    g_et_last_day_key          = 0u;
    g_et_pre2004_seeded_mask   = 0u;
    g_et_last_eu_epoch.store(-1, std::memory_order_release);
    g_et_europe_continent_ptr  = nullptr;
    hist_events_reset_runtime_state();
}

// =============================================================================
// 5B. Live Runtime Branding Helper (English/Latin Competition Names in BOTH
//     EN & RU UI across all historical transitions; RU Nation Names intact!)
// =============================================================================
// Index map for g_et_ui_str[24]:
//   0/1:   UEFA Champions League / Champions League
//   2/3:   UEFA Cup / UEFA Cup
//   4/5:   UEFA Europa League / Europa League
//   6/7:   UEFA Intertoto Cup / Intertoto Cup
//   8/9:   UEFA Europa Conference League / Conference League
//   10/11: UEFA Conference League / Conference League
//   12/13: FIFA Confederations Cup / Confederations Cup
//   14/15: UEFA Nations League / Nations League
//   16/17: FIFA Club World Championship / Club World Champ.
//   18/19: FIFA Club World Cup / Club World Cup
//   20/21: Football League Cup / League Cup
//   22/23: EFL Cup / EFL Cup
//   24/25: Serbia / Serbia (or Сербия / Сербия in RU UI)
//   26/27: Serbian SuperLiga / SuperLiga (132321 from July 2006)
//   28/29: Prva CFL Montenegro / Prva CFL (5745020 from July 2006)
//   30/31: Kosovo Superliga / Superliga (8351580 from May 2016)
//   32/33: DFB-Ligapokal / Ligapokal (109135 <2010)
//   34/35: DFL-Supercup / Supercup (109135 >=2010)
static constexpr int ET_UI_STR_COUNT = 36;
alignas(4) static StaticSiString     g_et_ui_str[ET_UI_STR_COUNT]   = {};
alignas(4) static StaticSiStringData g_et_ui_sdata[ET_UI_STR_COUNT] = {};
static bool                          g_et_ui_str_init  = false;
static bool                          g_et_ui_str_is_ru = false;

static void era_timeline_init_ui_strings(bool is_ru) {
    if (g_et_ui_str_init && g_et_ui_str_is_ru == is_ru) return;
    static const wchar_t* kBase[ET_UI_STR_COUNT] = {
        L"UEFA Champions League",          L"Champions League",
        L"UEFA Cup",                       L"UEFA Cup",
        L"UEFA Europa League",             L"Europa League",
        L"UEFA Intertoto Cup",             L"Intertoto Cup",
        L"UEFA Europa Conference League",  L"Conference League",
        L"UEFA Conference League",         L"Conference League",
        L"FIFA Confederations Cup",        L"Confederations Cup",
        L"UEFA Nations League",            L"Nations League",
        L"FIFA Club World Championship",   L"Club World Champ.",
        L"FIFA Club World Cup",            L"Club World Cup",
        L"Football League Cup",            L"League Cup",
        L"EFL Cup",                        L"EFL Cup",
        L"Serbia",                         L"Serbia",
        L"Serbian SuperLiga",              L"SuperLiga",
        L"Prva CFL Montenegro",            L"Prva CFL",
        L"Kosovo Superliga",               L"Superliga",
        L"DFB-Ligapokal",                  L"Ligapokal",
        L"DFL-Supercup",                   L"Supercup"
    };
    static const wchar_t* kSrbRu = L"\u0421\u0435\u0440\u0431\u0438\u044F";
    for (int i = 0; i < ET_UI_STR_COUNT; ++i) {
        const wchar_t* ws = (is_ru && (i == 24 || i == 25)) ? kSrbRu : kBase[i];
        uint16_t len = static_cast<uint16_t>(wcslen(ws));
        g_et_ui_sdata[i].ref_cnt  = 0xFFFFu;
        g_et_ui_sdata[i].pool_idx = 0u;
        g_et_ui_sdata[i].len      = len;
        g_et_ui_sdata[i].cap      = static_cast<uint16_t>(len + 1u);
        g_et_ui_sdata[i].wbuf     = ws;
        g_et_ui_str[i].vtbl0      = static_cast<uint32_t>(VA_SI_STR_VTBL0);
        g_et_ui_str[i].vtbl4      = static_cast<uint32_t>(VA_SI_STR_VTBL4);
        g_et_ui_str[i].data       = &g_et_ui_sdata[i];
        g_et_ui_str[i].pad        = 0u;
    }
    g_et_ui_str_init  = true;
    g_et_ui_str_is_ru = is_ru;
}

static void __cdecl era_timeline_apply_renames_inner(void* /*arg*/) {
    if (g_era.start_year >= 2024u) return;
    uint16_t cur_yr  = *reinterpret_cast<const uint16_t*>(0x014EAB3Au);
    uint16_t cur_doy = *reinterpret_cast<const uint16_t*>(0x014EAB38u);
    uint8_t  cur_mon = 7u, cur_day = 1u;
    if (cur_yr < g_era.start_year || cur_yr > 2150u) {
        cur_yr = g_era.start_year;
    } else {
        era_doy_to_month_day_pure(cur_yr, cur_doy, &cur_mon, &cur_day);
    }

    EraTimelineState st = era_timeline_eval_pure(g_era.start_year, cur_yr, cur_mon, g_era.modern_formats, cur_day);
    bool is_ru = mf_v02_detect_is_russian_live();
    era_timeline_init_ui_strings(is_ru);
    auto assign_fn  = reinterpret_cast<FmStrAssignFn>(VA_FM_STR_ASSIGN);
    auto changed_fn = reinterpret_cast<DbOnNameChangedFn>(VA_DB_ON_NAME_CHANGED);

    DbTable* comp_db = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
    if (is_plausible_ptr(comp_db)) {
        auto rename_comp = [&](uint32_t uid, int long_i, int short_i) {
            void* c = hook_find_by_uid(comp_db, nullptr, static_cast<int32_t>(uid));
            if (!is_plausible_ptr(c)) return;
            uint8_t* cb = reinterpret_cast<uint8_t*>(c);
            bool mod = false;
            if (!fm_str_equals_wstr(cb + 0x34, g_et_ui_sdata[long_i].wbuf))  { assign_fn(cb + 0x34, &g_et_ui_str[long_i]);  mod = true; }
            if (!fm_str_equals_wstr(cb + 0x24, g_et_ui_sdata[short_i].wbuf)) { assign_fn(cb + 0x24, &g_et_ui_str[short_i]); mod = true; }
            if (mod) changed_fn(reinterpret_cast<void*>(VA_DATABASE_INST), c);
        };
        // Enforce BOTH pre-transition historical names AND post-transition modern names (English/Latin in EN & RU UI!)
        rename_comp(ET_COMP_UCL,          0, 1);
        if (hist_events_renames_enabled()) {
            rename_comp(ET_COMP_UEFA_CUP_UEL, st.uefa_cup_is_uel   ? 4  : 2,  st.uefa_cup_is_uel   ? 5  : 3);
        }
        rename_comp(ET_COMP_INTERTOTO,    st.ecl_is_uecl       ? 10 : (st.ecl_is_pre24 ? 8 : 6),
                                          st.ecl_is_uecl       ? 11 : (st.ecl_is_pre24 ? 9 : 7));
        rename_comp(ET_COMP_CONFED_NL,    st.confed_is_nl      ? 14 : 12, st.confed_is_nl      ? 15 : 13);
        rename_comp(ET_COMP_CLUB_WC,      st.club_wc_is_cup    ? 18 : 16, st.club_wc_is_cup    ? 19 : 17);
        rename_comp(ET_COMP_ENG_LG_CUP,   st.eng_lg_cup_is_efl ? 22 : 20, st.eng_lg_cup_is_efl ? 23 : 21);
        rename_comp(ET_COMP_GER_SUPERCUP, (cur_yr >= 2010u)    ? 34 : 32, (cur_yr >= 2010u)    ? 35 : 33);
        if (st.scg_split_active && g_era.start_year <= 2005u) {
            rename_comp(ET_COMP_YUG_FIRST,  26, 27);
            rename_comp(ET_COMP_YUG_MNE_D1, 28, 29);
        }
        if (st.kos_active && g_era.start_year < 2017u) {
            rename_comp(ET_COMP_KOS_SUPERLIGA, 30, 31);
        }
    }

    if (st.scg_split_active && g_era.start_year <= 2005u) {
        void* nat_db = *reinterpret_cast<void**>(0x014EAA4Cu);
        if (is_plausible_ptr(nat_db)) {
            using FindUidFn = void* (__thiscall*)(void*, int32_t);
            void* scg = reinterpret_cast<FindUidFn>(VA_ET_FIND_NATION_UID)(nat_db, ET_NAT_SCG_SRB);
            if (is_plausible_ptr(scg)) {
                uint8_t* nb = reinterpret_cast<uint8_t*>(scg);
                bool mod = false;
                if (!fm_str_equals_wstr(nb + 0x20, g_et_ui_sdata[24].wbuf)) { assign_fn(nb + 0x20, &g_et_ui_str[24]); mod = true; }
                if (!fm_str_equals_wstr(nb + 0x30, g_et_ui_sdata[25].wbuf)) { assign_fn(nb + 0x30, &g_et_ui_str[25]); mod = true; }
                if (mod) changed_fn(reinterpret_cast<void*>(VA_DATABASE_INST), scg);
            }
        }
    }
}

static void era_timeline_maybe_apply_renames_live() {
    if (!g_in_fm2006_host || g_era.start_year >= 2024u) return;
    run_guarded_call(&era_timeline_apply_renames_inner, nullptr);
    hist_events_reapply_renames_live();
    era_maybe_heal_spawned_legends_post_load_live();
}

// =============================================================================
// 6. Live Engine Hooks: Historical Hosts, Dormant Guard, SCG Split, Regens
// =============================================================================
using EtAddHostYearFn = void (__thiscall*)(void* host_comp_info, uint16_t year, void* host_choice);
static EtAddHostYearFn g_orig_et_add_host_year = nullptr;

static inline uint32_t et_pre2004_host_comp_bit(uint32_t comp_uid) {
    switch (comp_uid) {
        case ET_COMP_EURO_CHAMP:   return 1u << 0;
        case ET_COMP_AFCON:        return 1u << 1;
        case ET_COMP_ASIAN_CUP:    return 1u << 2;
        case ET_COMP_COPA_AMERICA: return 1u << 3;
        case ET_COMP_CONFED_NL:    return 1u << 4;
        case ET_COMP_OLYMPICS:     return 1u << 5;
        case ET_COMP_GOLD_CUP:     return 1u << 6;
        case ET_COMP_OFC_NATIONS:  return 1u << 7;
        case ET_COMP_EURO_U21:     return 1u << 8;
        case ET_COMP_EURO_U19:     return 1u << 9;
        default:                   return 0u;
    }
}

static void __fastcall hook_et_add_host_for_year(void* host_comp_info, void* /*edx*/,
                                                 uint16_t year, void* host_choice) {
    if (is_plausible_ptr(host_comp_info) && is_plausible_ptr(host_choice)) {
        uint8_t* hci = reinterpret_cast<uint8_t*>(host_comp_info);
        void* comp = *reinterpret_cast<void**>(hci + 0x14);
        if (is_plausible_ptr(comp)) {
            uint32_t comp_uid = static_cast<uint32_t>(safe_get_uid(comp));
            bool allows_cohost = (hci[0x1F] != 0u);
            void* nat_db = *reinterpret_cast<void**>(0x014EAA4Cu);
            using FindUidFn = void* (__thiscall*)(void*, int32_t);
            auto find_nat = reinterpret_cast<FindUidFn>(VA_ET_FIND_NATION_UID);

            // For pre-2004 starts (e.g. 1999/00), prepend missing 2000..2003 historical host entries
            // strictly BEFORE the first stock 2003/2004 entry so ACTUAL_COMP (0x00AC2E5D) never skips 2000..2002!
            if (g_era.start_year < 2004u && is_plausible_ptr(nat_db) && g_orig_et_add_host_year) {
                uint32_t bit = et_pre2004_host_comp_bit(comp_uid);
                if (bit != 0u && (g_et_pre2004_seeded_mask & bit) == 0u) {
                    g_et_pre2004_seeded_mask |= bit;
                    for (int i = 0; i < ET_HIST_HOST_COUNT; ++i) {
                        const auto& e = kEraHistoricalHosts[i];
                        if (e.comp_uid != comp_uid) continue;
                        if (e.year <= g_era.start_year || e.year >= year) continue;
                        void* n1 = find_nat(nat_db, e.host1_uid);
                        if (!is_plausible_ptr(n1)) continue;
                        void* n2 = (allows_cohost && e.host2_uid > 0) ? find_nat(nat_db, e.host2_uid) : nullptr;
                        if (n2 == n1) n2 = nullptr;
                        uint8_t local_ch[0x24];
                        memcpy(local_ch, host_choice, sizeof(local_ch));
                        *reinterpret_cast<void**>(local_ch + 0x08) = n1;
                        *reinterpret_cast<void**>(local_ch + 0x0C) = is_plausible_ptr(n2) ? n2 : nullptr;
                        *reinterpret_cast<void**>(local_ch + 0x10) = nullptr;
                        g_orig_et_add_host_year(host_comp_info, e.year, local_ch);
                        g_et_host_overrides.fetch_add(1u, std::memory_order_relaxed);
                    }
                }
            }

            int32_t h1_uid = -1, h2_uid = -1;
            if (era_lookup_historical_host_pure(comp_uid, year, allows_cohost, &h1_uid, &h2_uid)) {
                if (is_plausible_ptr(nat_db)) {
                    void* n1 = find_nat(nat_db, h1_uid);
                    if (is_plausible_ptr(n1)) {
                        void* n2 = (h2_uid > 0) ? find_nat(nat_db, h2_uid) : nullptr;
                        if (n2 == n1) n2 = nullptr;
                        uint8_t* ch = reinterpret_cast<uint8_t*>(host_choice);
                        *reinterpret_cast<void**>(ch + 0x08) = n1;
                        *reinterpret_cast<void**>(ch + 0x0C) = is_plausible_ptr(n2) ? n2 : nullptr;
                        *reinterpret_cast<void**>(ch + 0x10) = nullptr;
                        g_et_host_overrides.fetch_add(1u, std::memory_order_relaxed);
                    }
                }
            }
        }
    }
    if (g_orig_et_add_host_year) g_orig_et_add_host_year(host_comp_info, year, host_choice);
}

// Hook A (1999/00 International Cycles): COPA_AMERICA::vtbl[+0x150] (0x00C28910)
// Allows authentic 2001 (COL) -> 2004 (PER) -> 2007 (VEN) -> 2011 (ARG)... when start_year < 2005!
using EtCopaValidYrFn = uint8_t (__thiscall*)(void* comp);
static EtCopaValidYrFn g_orig_et_copa_valid_yr = nullptr;

static uint8_t __fastcall hook_et_copa_valid_yr(void* comp, void* /*edx*/) {
    if (g_era.start_year < 2005u && is_plausible_ptr(comp)) {
        uint16_t yr = *reinterpret_cast<const uint16_t*>(reinterpret_cast<const uint8_t*>(comp) + 0x9Cu);
        return era_copa_is_valid_year_pure(yr, g_era.start_year) ? 1u : 0u;
    }
    return g_orig_et_copa_valid_yr ? g_orig_et_copa_valid_yr(comp) : 0u;
}

// Hook B (1999/00 Euro 2000 Direct 16-Team Seeding): EURO_CHAMP::setup_groups (0x00C2A630)
// In a July 1999 start, Euro 2000 has no completed 1998-99 qualifiers in EURO_QUAL (100109).
// Seeding the exact 16 real UEFA Euro 2000 finalists (BEL/NED hosts + 14 qualifiers) into Stage 0
// ensures UEFA Euro 2000 plays natively in June 2000 with zero stalled schedule!
using EtEuroSetupGrpsFn = void (__thiscall*)(void* comp);
static EtEuroSetupGrpsFn g_orig_et_euro_setup_grps = nullptr;

struct Euro2000SeedCtx { void* comp; bool seeded; };
static void __cdecl era_seed_euro2000_groups_inner(void* raw) {
    auto* c = reinterpret_cast<Euro2000SeedCtx*>(raw);
    c->seeded = false;
    if (!is_plausible_ptr(c->comp)) return;
    // Exact 16 real UEFA Euro 2000 finalists ordered by Pot 1..4 (Hosts BEL/NED + Defending GER + Top Seeds)
    static const int32_t kEuro2000Uids[16] = {
        757, 784, 771, 796, // Pot 1: Belgium (host), Netherlands (host), Germany (holders), Spain
        769, 776, 765, 763, // Pot 2: France, Italy, England, Czech Republic
        788, 797, 786, 790, // Pot 3: Portugal, Sweden, Norway, Romania
        764, 799, 802, 795  // Pot 4: Denmark, Turkey, FR Yugoslavia, Slovenia
    };
    static const uint8_t kEuro2000Pots[16] = {
        1u, 1u, 1u, 1u,  2u, 2u, 2u, 2u,  3u, 3u, 3u, 3u,  4u, 4u, 4u, 4u
    };
    FmTeamVec tvec;
    fm_team_vec_init(&tvec);
    for (int i = 0; i < 16; ++i) {
        void* nat = mf_find_nation_by_uid(kEuro2000Uids[i]);
        void* tm  = is_plausible_ptr(nat) ? mf_get_senior_team_of_nation(nat) : nullptr;
        if (is_plausible_ptr(tm)) fm_team_vec_push(&tvec, tm);
    }
    if (tvec.count == 16u) {
        using GameNewFn = void*   (__cdecl*)(uint32_t);
        using GsCtorFn  = void*   (__thiscall*)(void*, uint8_t, void*, const uint8_t*);
        using AttachFn  = uint8_t (__thiscall*)(void*, void*, uint8_t);
        void* gs_mem = reinterpret_cast<GameNewFn>(VA_GAME_NEW)(0x34u);
        void* gs = gs_mem ? reinterpret_cast<GsCtorFn>(VA_MF_GS_CTOR)(gs_mem, 0u, &tvec, kEuro2000Pots) : nullptr;
        if (gs) {
            reinterpret_cast<AttachFn>(VA_COMP_ATTACH_STAGE)(c->comp, gs, 1u);
            c->seeded = true;
            log_newgame_diag("ERA_EURO_2000_SEED: seeded exact 16 real Euro 2000 finalists into Stage 0 (BEL/NED hosts)!");
        }
    }
    fm_team_vec_destroy(&tvec);
}

static void __fastcall hook_et_euro_setup_groups(void* comp, void* /*edx*/) {
    if (g_era.start_year < 2001u && is_plausible_ptr(comp)) {
        uint16_t yr = *reinterpret_cast<const uint16_t*>(reinterpret_cast<const uint8_t*>(comp) + 0x9Cu);
        if (yr == 2000u) {
            Euro2000SeedCtx ctx{ comp, false };
            if (run_guarded_call(&era_seed_euro2000_groups_inner, &ctx) && ctx.seeded) {
                return;
            }
        }
    }
    if (g_orig_et_euro_setup_grps) g_orig_et_euro_setup_grps(comp);
}

// Dynamic Historical EU Membership Runtime Sync (NATION + 0xE5: 2 = EU, 1 = Non-EU):
// Strictly idempotent, O(1) epoch-cached across 1999 -> 2004-05-01 -> 2007-01-01 -> 2013-07-01 -> 2021-01-01!
struct EuSyncCtx { uint32_t cur_ymd; uint32_t changed; };
static void __cdecl era_sync_eu_membership_inner(void* raw) {
    auto* c = reinterpret_cast<EuSyncCtx*>(raw);
    c->changed = 0u;
    void* nat_db = *reinterpret_cast<void**>(0x014EAA4Cu);
    if (!is_plausible_ptr(nat_db)) return;
    static const int32_t kManagedEuUids[31] = {
        755, 757, 764, 768, 769, 771, 772, 789, 776, 780, 784, 788, 796, 797, // EU-14
        765, 793, 801, 785,                                                   // UK (Brexit 2021-01-01)
        787, 763, 794, 773, 795, 779, 777, 766, 762, 782,                     // 2004-05-01 (+10)
        760, 790,                                                             // 2007-01-01 (BUL, ROU)
        761                                                                   // 2013-07-01 (CRO)
    };
    using FindUidFn = void* (__thiscall*)(void*, int32_t);
    auto find_nat = reinterpret_cast<FindUidFn>(VA_ET_FIND_NATION_UID);
    for (int32_t uid : kManagedEuUids) {
        uint8_t want = era_nation_eu_member_on_date_pure(uid, c->cur_ymd);
        if (want == 0u) continue;
        void* nat = find_nat(nat_db, uid);
        if (!is_plausible_ptr(nat)) continue;
        uint8_t* p_eu = reinterpret_cast<uint8_t*>(nat) + 0xE5u;
        if (*p_eu != want) {
            *p_eu = want;
            ++c->changed;
        }
    }
}

static void era_timeline_sync_eu_membership_live(uint16_t cur_year, uint8_t cur_month, uint8_t cur_day, bool force) {
    if (!g_in_fm2006_host) return;
    uint32_t ymd = era_pack_ymd_pure(cur_year, cur_month, cur_day);
    int epoch = static_cast<int>(era_eu_epoch_bucket_pure(ymd));
    if (!force && g_et_last_eu_epoch.load(std::memory_order_acquire) == epoch) return;
    EuSyncCtx ctx{ ymd, 0u };
    if (run_guarded_call(&era_sync_eu_membership_inner, &ctx)) {
        g_et_last_eu_epoch.store(epoch, std::memory_order_release);
        if (ctx.changed > 0u) {
            log_newgame_diag("ERA_EU_MEMBERSHIP_SYNC: date=%04u-%02u-%02u epoch=%d updated=%u/31 nations (NATION+0xE5)",
                             static_cast<unsigned>(cur_year), static_cast<unsigned>(cur_month),
                             static_cast<unsigned>(cur_day), epoch, ctx.changed);
        }
    }
}

static void* era_resolve_europe_continent_ptr_live() {
    if (is_plausible_ptr(g_et_europe_continent_ptr)) return g_et_europe_continent_ptr;
    void* nat_db = *reinterpret_cast<void**>(0x014EAA4Cu);
    if (!is_plausible_ptr(nat_db)) return nullptr;
    using FindUidFn = void* (__thiscall*)(void*, int32_t);
    auto find_uid = reinterpret_cast<FindUidFn>(VA_ET_FIND_NATION_UID);
    void* scg = find_uid(nat_db, ET_NAT_SCG_SRB);
    if (is_plausible_ptr(scg)) {
        void* cont = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(scg) + 0xC8);
        if (is_plausible_ptr(cont)) {
            g_et_europe_continent_ptr = cont;
            return cont;
        }
    }
    return nullptr;
}

// Enforce dormant state (NATION+0xC8 == NULL && NATION+0xE8 == 0, matching stock SI Monaco/USSR)
static void __cdecl era_enforce_dormant_nations_inner(void* /*arg*/) {
    if (g_era.start_year >= 2024u) return;
    era_resolve_europe_continent_ptr_live();
    void* nat_db = *reinterpret_cast<void**>(0x014EAA4Cu);
    if (!is_plausible_ptr(nat_db)) return;
    using FindUidFn = void* (__thiscall*)(void*, int32_t);
    auto find_uid = reinterpret_cast<FindUidFn>(VA_ET_FIND_NATION_UID);
    auto get_fn   = reinterpret_cast<TcGetTeamFn>(VA_TC_GET_TEAM);

    static const int32_t kDormant[3] = { ET_NAT_MONTENEGRO, ET_NAT_GIBRALTAR, ET_NAT_KOSOVO };
    uint32_t enforced = 0u;
    for (int32_t uid : kDormant) {
        if (!era_is_nation_dormant_live(uid)) continue;
        void* nat = find_uid(nat_db, uid);
        if (!is_plausible_ptr(nat)) continue;
        uint8_t* nb = reinterpret_cast<uint8_t*>(nat);
        if (*reinterpret_cast<void**>(nb + 0xC8) != nullptr || nb[0xE8] != 0u) {
            *reinterpret_cast<void**>(nb + 0xC8) = nullptr;
            nb[0xE8] = 0u;
            ++enforced;
        }
        // Keep TEAM_NAT+0x4C/+0x50 clean even while dormant
        void* sen = get_fn(nat, FM_TEAM_TYPE_SENIOR);
        if (is_plausible_ptr(sen)) era_enforce_team_nat_4c50_safe_pure(reinterpret_cast<uint8_t*>(sen));
    }
    static bool s_logged = false;
    if (!s_logged || enforced > 0u) {
        s_logged = true;
        log_newgame_diag("ERA_DORMANT_GUARD: enforced=%u (start_yr=%u europe_cont=%p)",
                         enforced, static_cast<unsigned>(g_era.start_year), g_et_europe_continent_ptr);
    }
}

static void era_timeline_enforce_dormant_nations_live() {
    if (!g_in_fm2006_host || g_era.start_year >= 2024u) return;
    run_guarded_call(&era_enforce_dormant_nations_inner, nullptr);
}

// Live geopolitical activation helper: restores Europe CONTINENT*, FIFA membership,
// clean TEAM_NAT+0x4C/+0x50, home stadium, youth teams, and SI_DATE fields!
static void era_timeline_activate_dormant_nation_live(int32_t nat_uid, int32_t /*home_stad_uid*/, int16_t init_fifa_pts) {
    void* nat_db = *reinterpret_cast<void**>(0x014EAA4Cu);
    if (!is_plausible_ptr(nat_db)) return;
    using FindUidFn = void* (__thiscall*)(void*, int32_t);
    auto find_uid = reinterpret_cast<FindUidFn>(VA_ET_FIND_NATION_UID);
    void* nat = find_uid(nat_db, nat_uid);
    if (!is_plausible_ptr(nat)) return;
    uint8_t* nb = reinterpret_cast<uint8_t*>(nat);

    // 1. Restore Europe CONTINENT* (so NT_MGR, WCQ, ECQ, and UEFA recognize the activated nation!)
    void* europe_cont = era_resolve_europe_continent_ptr_live();
    if (is_plausible_ptr(europe_cont) && *reinterpret_cast<void**>(nb + 0xC8) == nullptr) {
        *reinterpret_cast<void**>(nb + 0xC8) = europe_cont;
    }
    nb[0xE8] = 1u;                             // FIFA full member
    nb[0x16A] &= static_cast<uint8_t>(~0x02u); // Clear FAKE_NATIONAL_TEAM bit
    if (*reinterpret_cast<int16_t*>(nb + 0x11E) <= 0 && init_fifa_pts > 0) {
        *reinterpret_cast<int16_t*>(nb + 0x11E) = init_fifa_pts;
    }
    // Ensure 5-year UEFA coefficient array (NATION+0x148) has >= 6 float slots before EUR_SEEDING reads 0..4!
    dynrep_ensure_nation_coeff_array_min6_live(nat);

    // 2. Ensure youth national teams exist (since nation was dormant during Day-1 precheck)
    comp_ensure_nation_youth_team(nat, FM_TEAM_TYPE_U21, nullptr);
    comp_ensure_nation_youth_team(nat, FM_TEAM_TYPE_U19, nullptr);
    comp_ensure_nation_youth_team(nat, FM_TEAM_TYPE_U23, nullptr);

    // 3. Enforce clean TEAM_NAT+0x4C/+0x50, valid stadium, and initialized SI_DATE fields
    void* nat_stad = *reinterpret_cast<void**>(nb + 0x100);
    auto get_fn    = reinterpret_cast<TcGetTeamFn>(VA_TC_GET_TEAM);
    using DateCopyFn = void* (__thiscall*)(void*, void*, const void*);
    auto date_copy = reinterpret_cast<DateCopyFn>(VA_ET_SI_DATE_COPY);
    static const int32_t kTypes[4] = {
        FM_TEAM_TYPE_SENIOR, FM_TEAM_TYPE_U21, FM_TEAM_TYPE_U19, FM_TEAM_TYPE_U23
    };
    for (int32_t tt : kTypes) {
        void* tm = get_fn(nat, tt);
        if (!is_plausible_ptr(tm)) continue;
        uint8_t* tb = reinterpret_cast<uint8_t*>(tm);
        era_enforce_team_nat_4c50_safe_pure(tb);
        if (is_plausible_ptr(nat_stad) && !is_plausible_ptr(*reinterpret_cast<void**>(tb + 0x68))) {
            *reinterpret_cast<void**>(tb + 0x68) = nat_stad;
        }
        // Mirror NT_MGR::init (0x00B21BE6..0x00B21C35) if TEAM_NAT dates were uninitialized while dormant
        if (*reinterpret_cast<const uint32_t*>(tb + 0x140) == 0u) {
            uint8_t tmp1[16] = {}, tmp2[16] = {};
            date_copy(tb + 0x140, tmp1, reinterpret_cast<const void*>(VA_ET_SI_NULL_DATE));
            date_copy(tb + 0x148, tmp2, reinterpret_cast<const void*>(VA_ET_SI_NULL_DATE));
            tb[0x150] = 0u;
            tb[0x151] = 0u;
        }
    }
}

static void era_rebuild_and_select_nt_squads_live(void* nat, int* out_sen_sq) {
    if (out_sen_sq) *out_sen_sq = -1;
    if (!is_plausible_ptr(nat)) return;
    void* nt_mgr = era_timeline_get_nt_mgr_live();
    if (!is_plausible_ptr(nt_mgr)) return;
    auto get_fn = reinterpret_cast<TcGetTeamFn>(VA_TC_GET_TEAM);
    using IsHumanFn = uint8_t (__thiscall*)(void*, void*);
    auto is_human = reinterpret_cast<IsHumanFn>(VA_ET_NT_IS_HUMAN_TEAM);
    NtSelectSquadFn sel_fn = g_orig_nt_select_squad
        ? g_orig_nt_select_squad
        : reinterpret_cast<NtSelectSquadFn>(VA_ET_NT_SELECT_SQUAD);

    static const int32_t kTypes[3] = { FM_TEAM_TYPE_SENIOR, FM_TEAM_TYPE_U21, FM_TEAM_TYPE_U19 };
    for (int32_t tt : kTypes) {
        void* tm = get_fn(nat, tt);
        if (!is_plausible_ptr(tm)) continue;
        uint8_t* tb = reinterpret_cast<uint8_t*>(tm);
        era_enforce_team_nat_4c50_safe_pure(tb);
        if ((tb[0x52] & 1u) != 0u) continue;
        if (is_human(nt_mgr, tm) != 0u) continue; // Never overwrite a human NT manager's squad!
        sel_fn(nt_mgr, tm, nullptr, nullptr, 0u);
        if (tt == FM_TEAM_TYPE_SENIOR && out_sen_sq) {
            *out_sen_sq = static_cast<int>(*reinterpret_cast<const int16_t*>(tb + 0x88));
        }
    }
}

struct ScgSplitCtx {
    uint16_t cur_year;
    uint8_t  cur_month;
    uint8_t  cur_day;
};

static void __cdecl era_timeline_run_scg_split_inner(void* raw) {
    auto* c = reinterpret_cast<ScgSplitCtx*>(raw);
    if (!g_et_mne_uids_loaded) era_load_scg_to_mne_uids_from_profile();

    void* nat_db = *reinterpret_cast<void**>(0x014EAA4Cu);
    void* per_db = *reinterpret_cast<void**>(0x014EAA54u);
    if (!is_plausible_ptr(nat_db) || !is_plausible_ptr(per_db)) return;

    using FindUidFn = void* (__thiscall*)(void*, int32_t);
    auto find_nat = reinterpret_cast<FindUidFn>(VA_ET_FIND_NATION_UID);
    void* srb_nat = find_nat(nat_db, ET_NAT_SCG_SRB);
    void* mne_nat = find_nat(nat_db, ET_NAT_MONTENEGRO);
    if (!is_plausible_ptr(srb_nat) || !is_plausible_ptr(mne_nat)) return;

    uint8_t* mne_b = reinterpret_cast<uint8_t*>(mne_nat);
    auto get_fn = reinterpret_cast<TcGetTeamFn>(VA_TC_GET_TEAM);
    void* mne_sen_tm = get_fn(mne_nat, FM_TEAM_TYPE_SENIOR);
    int mne_sen_pre = is_plausible_ptr(mne_sen_tm)
        ? static_cast<int>(*reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(mne_sen_tm) + 0x88))
        : 0;
    bool mne_was_dormant = (*reinterpret_cast<void**>(mne_b + 0xC8) == nullptr || mne_b[0xE8] == 0u);

    // Save/Load idempotency: if already marked done AND MNE is active with >= 10 real squad players, skip!
    if (g_et_scg_split_done && !mne_was_dormant && mne_sen_pre >= 10) return;

    // 1. Activate Montenegro & ensure clean TEAM_NAT+0x4C/+0x50 on both MNE and SRB
    era_timeline_activate_dormant_nation_live(ET_NAT_MONTENEGRO, ET_STAD_POD_GORICOM, 380);
    {
        static const int32_t kTypes[4] = { FM_TEAM_TYPE_SENIOR, FM_TEAM_TYPE_U21, FM_TEAM_TYPE_U19, FM_TEAM_TYPE_U23 };
        for (int32_t tt : kTypes) {
            void* stm = get_fn(srb_nat, tt);
            if (is_plausible_ptr(stm)) era_enforce_team_nat_4c50_safe_pure(reinterpret_cast<uint8_t*>(stm));
        }
    }

    // 2. Migrate ALL verified Montenegrin heritage people from SCG (802) -> MNE (68002127)
    //    using native PERSON::set_nation (vtbl +0x1A4 -> 0x00A471D0 -> 0x0076C380) across
    //    BOTH static (< [per_db+0x18]) and dynamic (>= [per_db+0x18]) segments of per_db!
    uint32_t moved = 0u, mne_total = 0u;
    int vucinic_state = 0; // 0=not found, 1=migrated now, 2=already MNE
    int32_t p_cnt = et_per_db_count(per_db);
    if (p_cnt > 0 && g_et_mne_uid_count > 0) {
        using GetNatFn  = void* (__thiscall*)(void*);
        using SetNatFn  = void  (__thiscall*)(void*, void*);
        auto changed_fn = reinterpret_cast<DbOnNameChangedFn>(VA_ET_DB_ON_NAME_CHANGED);
        void* g_db      = reinterpret_cast<void*>(VA_DATABASE_INST);

        for (int32_t i = 0; i < p_cnt; ++i) {
            void* p = et_per_db_get_at(per_db, i);
            if (!is_plausible_ptr(p)) continue;
            int32_t puid = safe_get_uid(p);
            if (!era_is_mne_heritage_uid_pure(puid, g_et_mne_uids, g_et_mne_uid_count)) continue;
            void** pvt = *reinterpret_cast<void***>(p);
            if (!is_plausible_ptr(pvt)) continue;
            uintptr_t fn_get = reinterpret_cast<uintptr_t>(pvt[0xB0 / 4]);
            uintptr_t fn_set = reinterpret_cast<uintptr_t>(pvt[0x1A4 / 4]);
            if (fn_get < 0x00401000u || fn_get > 0x01000000u ||
                fn_set < 0x00401000u || fn_set > 0x01000000u) continue;

            void* cur_nat = reinterpret_cast<GetNatFn>(fn_get)(p);
            if (cur_nat == srb_nat) {
                reinterpret_cast<SetNatFn>(fn_set)(p, mne_nat);
                void* post_nat = reinterpret_cast<GetNatFn>(fn_get)(p);
                if (post_nat == mne_nat) {
                    // Never set PERSON+0x1C bit 0x40 (FM 2006 suppresses UID portraits when bit 0x40 == 1!)
                    era_unblock_person_portrait_bit_pure(reinterpret_cast<uint8_t*>(p) + 0x1Cu);
                    changed_fn(g_db, p);
                    ++moved;
                    ++mne_total;
                    if (puid == 830573) vucinic_state = 1;
                }
            } else if (cur_nat == mne_nat) {
                ++mne_total;
                if (puid == 830573) vucinic_state = 2;
            }
        }
    }

    // 3. Immediately rebuild national pools (0x00B1DBF0) & re-select MNE + SRB squads (0x00B21410)
    //    so stale grey fillers are wiped and real Montenegrin internationals populate MNE immediately!
    int mne_sen_post = -1, srb_sen_post = -1;
    void* nt_mgr = era_timeline_get_nt_mgr_live();
    if (is_plausible_ptr(nt_mgr) && (moved > 0u || mne_was_dormant || mne_sen_pre < 10)) {
        using RebuildPoolsFn = void (__thiscall*)(void*);
        reinterpret_cast<RebuildPoolsFn>(VA_ET_NT_REBUILD_POOLS)(nt_mgr);
        era_rebuild_and_select_nt_squads_live(mne_nat, &mne_sen_post);
        era_rebuild_and_select_nt_squads_live(srb_nat, &srb_sen_post);
    }

    g_et_scg_split_done = true;
    g_et_scg_players_moved.fetch_add(moved, std::memory_order_relaxed);
    log_newgame_diag(
        "ERA_SCG_SPLIT_2006: SCG->SRB+MNE executed (date=%04u-%02u-%02u moved=%u mne_total=%u vucinic=%d "
        "nt_mgr=%p MNE_sen_sq=%d->%d SRB_sen_sq=%d MNE_fifa=1 MNE_cont=%p TEAM_NAT_4C50=SAFE)",
        static_cast<unsigned>(c->cur_year), static_cast<unsigned>(c->cur_month), static_cast<unsigned>(c->cur_day),
        moved, mne_total, vucinic_state, nt_mgr, mne_sen_pre, mne_sen_post, srb_sen_post,
        *reinterpret_cast<void**>(mne_b + 0xC8));
}

// =============================================================================
// 6A. Live SCG -> SRB + MNE Club & League Separation (July 2006) +
//     YUG_SECOND_DIVISION Post-2006 Rules + Montenegro 2007/08+ UEFA Admission
// =============================================================================
static inline int32_t et_club_db_count(void* club_db) {
    if (!is_plausible_ptr(club_db)) return 0;
    void* arr = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(club_db) + 4);
    if (!is_plausible_ptr(arr)) return 0;
    int32_t cnt = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(arr) + 8);
    return (cnt > 0 && cnt < 200000) ? cnt : 0;
}

static inline void* et_club_db_get_at(void* club_db, int32_t idx) {
    if (!is_plausible_ptr(club_db) || idx < 0) return nullptr;
    void* arr = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(club_db) + 4);
    if (!is_plausible_ptr(arr)) return nullptr;
    int32_t cnt = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(arr) + 8);
    if (idx >= cnt) return nullptr;
    void** vt = *reinterpret_cast<void***>(arr);
    if (!is_plausible_ptr(vt) || !is_plausible_ptr(vt[0x28 / 4])) return nullptr;
    using GetAtFn = void* (__thiscall*)(void*, int32_t);
    return reinterpret_cast<GetAtFn>(vt[0x28 / 4])(arr, idx);
}

static void __cdecl era_scg_split_clubs_and_leagues_inner(void* raw) {
    auto* c = reinterpret_cast<ScgSplitCtx*>(raw);
    if (g_era.start_year > 2005u) return;

    void* nat_db  = *reinterpret_cast<void**>(0x014EAA4Cu);
    void* club_db = *reinterpret_cast<void**>(VA_ET_CLUB_DB_PTR);
    DbTable* comp_db = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
    if (!is_plausible_ptr(nat_db) || !is_plausible_ptr(club_db) || !is_plausible_ptr(comp_db)) return;

    using FindUidFn = void* (__thiscall*)(void*, int32_t);
    auto find_nat = reinterpret_cast<FindUidFn>(VA_ET_FIND_NATION_UID);
    void* srb_nat = find_nat(nat_db, ET_NAT_SCG_SRB);
    void* mne_nat = find_nat(nat_db, ET_NAT_MONTENEGRO);
    if (!is_plausible_ptr(srb_nat) || !is_plausible_ptr(mne_nat)) return;

    void* comp_srb_d1 = hook_find_by_uid(comp_db, nullptr, static_cast<int32_t>(ET_COMP_YUG_FIRST));
    void* comp_srb_d2 = hook_find_by_uid(comp_db, nullptr, static_cast<int32_t>(ET_COMP_YUG_SRB_D2));
    void* comp_mne_d1 = hook_find_by_uid(comp_db, nullptr, static_cast<int32_t>(ET_COMP_YUG_MNE_D1));
    void* comp_mne_d2 = hook_find_by_uid(comp_db, nullptr, static_cast<int32_t>(ET_COMP_YUG_MNE_D2));
    if (!is_plausible_ptr(comp_srb_d1) || !is_plausible_ptr(comp_srb_d2) ||
        !is_plausible_ptr(comp_mne_d1) || !is_plausible_ptr(comp_mne_d2)) return;

    // Switch Montenegrin competition owners to Montenegro (COMP+0x58 = nation*)
    *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(comp_mne_d1) + 0x58) = mne_nat;
    *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(comp_mne_d2) + 0x58) = mne_nat;

    // Collect all SCG / MNE clubs and their senior teams
    static constexpr int MAX_SCG_CLUBS = 640;
    static EraScgClubSlot s_slots[MAX_SCG_CLUBS];
    static void*          s_club_ptrs[MAX_SCG_CLUBS];
    static void*          s_team_ptrs[MAX_SCG_CLUBS];
    int n_clubs = 0;

    auto get_fn = reinterpret_cast<TcGetTeamFn>(VA_TC_GET_TEAM);
    int32_t total_cl = et_club_db_count(club_db);
    bool any_mne_pending = false;

    for (int32_t i = 0; i < total_cl && n_clubs < MAX_SCG_CLUBS; ++i) {
        void* cl = et_club_db_get_at(club_db, i);
        if (!is_plausible_ptr(cl)) continue;
        uint8_t* cb = reinterpret_cast<uint8_t*>(cl);
        void* cnat = *reinterpret_cast<void**>(cb + 0xDC);
        if (cnat != srb_nat && cnat != mne_nat) continue;

        int32_t cuid = safe_get_uid(cl);
        void* tm = get_fn(cl, FM_TEAM_TYPE_SENIOR);
        uint32_t duid = 0u;
        uint8_t  lpos = 0u;
        int16_t  rep  = 0;
        if (is_plausible_ptr(tm)) {
            uint8_t* tb = reinterpret_cast<uint8_t*>(tm);
            void* dp = *reinterpret_cast<void**>(tb + 0x54);
            if (!is_plausible_ptr(dp)) dp = *reinterpret_cast<void**>(tb + 0x58);
            if (is_plausible_ptr(dp)) duid = static_cast<uint32_t>(safe_get_uid(dp));
            int8_t rp = static_cast<int8_t>(tb[0x60]);
            lpos = (rp >= 1 && rp <= 24) ? static_cast<uint8_t>(rp) : 0u;
            rep  = *reinterpret_cast<const int16_t*>(tb + 0x6C);
        }

        if (era_is_mne_club_uid_pure(cuid)) {
            if (cnat != mne_nat || duid == ET_COMP_YUG_FIRST || duid == ET_COMP_YUG_SRB_D2 ||
                era_is_srb_tier3_div_pure(duid)) {
                any_mne_pending = true;
            }
        }

        s_slots[n_clubs].club_uid   = cuid;
        s_slots[n_clubs].nation_uid = (cnat == mne_nat) ? ET_NAT_MONTENEGRO : ET_NAT_SCG_SRB;
        s_slots[n_clubs].div_uid    = duid;
        s_slots[n_clubs].last_pos   = lpos;
        s_slots[n_clubs].rep        = rep;
        s_club_ptrs[n_clubs]        = cl;
        s_team_ptrs[n_clubs]        = tm;
        ++n_clubs;
    }

    if (g_et_scg_clubs_split_done && !any_mne_pending) return;

    EraScgSplitReport rpt = era_scg_split_leagues_pure(s_slots, n_clubs);
    auto div_ptr_for = [&](uint32_t duid) -> void* {
        if (duid == ET_COMP_YUG_FIRST)  return comp_srb_d1;
        if (duid == ET_COMP_YUG_SRB_D2) return comp_srb_d2;
        if (duid == ET_COMP_YUG_MNE_D1) return comp_mne_d1;
        if (duid == ET_COMP_YUG_MNE_D2) return comp_mne_d2;
        return nullptr;
    };

    uint32_t written = 0u;
    for (int i = 0; i < n_clubs; ++i) {
        if (!s_slots[i].changed) continue;
        uint8_t* cb = reinterpret_cast<uint8_t*>(s_club_ptrs[i]);
        *reinterpret_cast<void**>(cb + 0xDC) =
            (s_slots[i].nation_uid == ET_NAT_MONTENEGRO) ? mne_nat : srb_nat;
        if (is_plausible_ptr(s_team_ptrs[i])) {
            void* new_div = div_ptr_for(s_slots[i].div_uid);
            if (is_plausible_ptr(new_div)) {
                uint8_t* tb = reinterpret_cast<uint8_t*>(s_team_ptrs[i]);
                *reinterpret_cast<void**>(tb + 0x54) = new_div;
                *reinterpret_cast<void**>(tb + 0x58) = new_div;
            }
        }
        ++written;
    }

    g_et_scg_clubs_split_done = true;
    g_et_scg_clubs_migrated.fetch_add(written, std::memory_order_relaxed);
    log_newgame_diag(
        "ERA_SCG_LEAGUE_SPLIT_2006: date=%04u-%02u-%02u clubs_scanned=%d updated=%u mne_reassigned=%d "
        "mne_from_srb=%d | counts: SRB_D1=%d SRB_D2=%d MNE_D1=%d MNE_D2=%d | leaks: srb_in_mne=%d mne_in_srb=%d",
        static_cast<unsigned>(c->cur_year), static_cast<unsigned>(c->cur_month), static_cast<unsigned>(c->cur_day),
        n_clubs, written, rpt.mne_clubs_reassigned, rpt.mne_removed_from_srb,
        rpt.srb_d1_count, rpt.srb_d2_count, rpt.mne_d1_count, rpt.mne_d2_count,
        rpt.srb_in_mne_leaks, rpt.mne_in_srb_leaks);
}

// Hook 1: YUG_SECOND_DIVISION::get_promo_count (0x00BA4BC0)
using EtYugD2GetPromoFn = int (__thiscall*)(void* self);
static EtYugD2GetPromoFn g_orig_et_yug_d2_get_promo = nullptr;

static int __fastcall hook_et_yug_d2_get_promo(void* self, void* /*edx*/) {
    if (g_in_fm2006_host && g_era.start_year <= 2005u && is_plausible_ptr(self)) {
        uint16_t yr = *reinterpret_cast<const volatile uint16_t*>(0x014EAB3Au);
        uint32_t cuid = static_cast<uint32_t>(safe_get_uid(self));
        uint8_t flg = reinterpret_cast<const uint8_t*>(self)[0x1A4];
        int ov = era_yug_d2_promo_count_pure(cuid, g_era.start_year, yr, flg);
        if (ov >= 0) return ov;
    }
    return g_orig_et_yug_d2_get_promo ? g_orig_et_yug_d2_get_promo(self) : 0;
}

// Hook 2: YUG_SECOND_DIVISION::slot71_setup (0x00BA8E00, ret 8)
using EtYugD2Slot71Fn = void* (__thiscall*)(void* self, uint8_t stage_idx, uint16_t* io_team_count);
static EtYugD2Slot71Fn g_orig_et_yug_d2_slot71 = nullptr;

static void* __fastcall hook_et_yug_d2_slot71(void* self, void* /*edx*/, uint8_t stage_idx, uint16_t* io_team_count) {
    void* ret = g_orig_et_yug_d2_slot71 ? g_orig_et_yug_d2_slot71(self, stage_idx, io_team_count) : nullptr;
    if (g_in_fm2006_host && g_era.start_year <= 2005u && stage_idx == 0u &&
        is_plausible_ptr(self) && is_plausible_ptr(ret)) {
        uint16_t yr = *reinterpret_cast<const volatile uint16_t*>(0x014EAB3Au);
        if (yr >= 2006u) {
            uint32_t cuid = static_cast<uint32_t>(safe_get_uid(self));
            uint8_t* rb = reinterpret_cast<uint8_t*>(ret);
            if (cuid == ET_COMP_YUG_MNE_D1) {
                rb[0x11] = 0u; // Stop Prva CFL Montenegro from promoting into Serbian SuperLiga!
                rb[0x13] = 0u;
            } else if (cuid == ET_COMP_YUG_SRB_D2) {
                rb[0x11] = 3u; // 3 Serbian First League clubs promote to 12-team Serbian SuperLiga!
            }
        }
    }
    return ret;
}

// Hook 3: EUR_SEEDING::find_nation_entry (0x00B5EB60, ret 4) NULL-safety shield for 4 unguarded callers
using EtEurFindNatFn = void* (__thiscall*)(void* seeding, void* nat);
static EtEurFindNatFn g_orig_et_eur_find_nat = nullptr;
alignas(16) static uint8_t g_et_dummy_seeding_nat[64] = {};

static void* __fastcall hook_et_eur_find_nat(void* seeding, void* /*edx*/, void* nat) {
    void* res = g_orig_et_eur_find_nat ? g_orig_et_eur_find_nat(seeding, nat) : nullptr;
    if (!res && g_in_fm2006_host && g_era.start_year < 2024u && is_plausible_ptr(nat)) {
        uintptr_t ra = reinterpret_cast<uintptr_t>(__builtin_return_address(0));
        // Binary-verified unguarded dereference sites: Intertoto entry (+0x16) & Fair Play awards (+0x28)
        if (ra == 0x00B5FAA8u || ra == 0x00B628CCu || ra == 0x00B628FCu || ra == 0x00B62908u) {
            memset(g_et_dummy_seeding_nat, 0, sizeof(g_et_dummy_seeding_nat));
            *reinterpret_cast<void**>(g_et_dummy_seeding_nat) = nat;
            return g_et_dummy_seeding_nat;
        }
    }
    return res;
}

// Hook 4: EUR_SEEDING::setup_year (0x00B662D0) — Unified Emerging UEFA Nations Admission
//         (MNE >= 2007: 1 UCL + 2 UC; GIB >= 2014: 1 UCL + 1 UC; KOS >= 2017: 1 UCL + 1 UC)
using EtEurSetupYrFn = void (__thiscall*)(void* seeding);
static EtEurSetupYrFn g_orig_et_eur_setup_yr = nullptr;

// Idempotent 2016+ Kosovo clubs & Dardanian Superliga -> Kosovo Superliga activation
// (0 playable Serbian/Albanian divisions affected!)
static void __cdecl era_activate_kos_clubs_and_league_inner(void* raw) {
    auto* c = reinterpret_cast<ScgSplitCtx*>(raw);
    if (g_era.start_year >= 2017u) return;

    void* nat_db  = *reinterpret_cast<void**>(0x014EAA4Cu);
    void* club_db = *reinterpret_cast<void**>(VA_ET_CLUB_DB_PTR);
    DbTable* comp_db = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
    if (!is_plausible_ptr(nat_db) || !is_plausible_ptr(club_db) || !is_plausible_ptr(comp_db)) return;

    using FindUidFn = void* (__thiscall*)(void*, int32_t);
    void* kos_nat = reinterpret_cast<FindUidFn>(VA_ET_FIND_NATION_UID)(nat_db, ET_NAT_KOSOVO);
    if (!is_plausible_ptr(kos_nat)) return;

    void* comp_kos = hook_find_by_uid(comp_db, nullptr, static_cast<int32_t>(ET_COMP_KOS_SUPERLIGA));
    if (is_plausible_ptr(comp_kos)) {
        *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(comp_kos) + 0x58) = kos_nat;
    }

    int32_t total_cl = et_club_db_count(club_db);
    uint32_t moved = 0u;
    for (int32_t i = 0; i < total_cl; ++i) {
        void* cl = et_club_db_get_at(club_db, i);
        if (!is_plausible_ptr(cl)) continue;
        int32_t cuid = safe_get_uid(cl);
        if (!era_is_kos_club_uid_pure(cuid)) continue;
        uint8_t* cb = reinterpret_cast<uint8_t*>(cl);
        if (*reinterpret_cast<void**>(cb + 0xDC) != kos_nat) {
            *reinterpret_cast<void**>(cb + 0xDC) = kos_nat;
            ++moved;
        }
    }
    g_et_kos_clubs_migrated_done = true;
    if (moved > 0u) {
        g_et_kos_clubs_migrated.fetch_add(moved, std::memory_order_relaxed);
        log_newgame_diag(
            "ERA_KOS_CLUBS_2016: date=%04u-%02u-%02u reassigned=%u canonical clubs + comp 8351580 -> KOS (68002128)",
            c ? static_cast<unsigned>(c->cur_year) : 0u,
            c ? static_cast<unsigned>(c->cur_month) : 0u,
            c ? static_cast<unsigned>(c->cur_day) : 0u, moved);
    }
}

// Binary-verified registration of newly woken UEFA nations (MNE >= 2006, GIB >= 2013, KOS >= 2016)
// into EUR_SEEDING+0x48 (DEL_ARRAY<UEFA_NATION_COEFF*, int16_t>, sizeof(UEFA_NATION_COEFF) == 0x2C @ 0x00B648E8):
// Prevents -1.000 / missing coeff records in EUR_SEEDING::update_coefficients (0x00B63AA0) and enables
// real seasonal 5-year UEFA coefficient accumulation & Access List ranking across Dynamic Format Evolution!
static void __cdecl era_ensure_emerging_nations_in_eur_seeding_inner(void* eur_seed) {
    if (!is_plausible_ptr(eur_seed) || g_era.start_year >= 2024u) return;
    uint16_t yr = *reinterpret_cast<const volatile uint16_t*>(0x014EAB3Au);
    if (yr < 2006u || yr > 2150u) return;

    void* nat_db = *reinterpret_cast<void**>(0x014EAA4Cu);
    if (!is_plausible_ptr(nat_db)) return;
    using FindUidFn = void* (__thiscall*)(void*, int32_t);
    auto find_nat = reinterpret_cast<FindUidFn>(VA_ET_FIND_NATION_UID);

    void* ref_eu = find_nat(nat_db, 765 /*England*/);
    void* europe_cont = is_plausible_ptr(ref_eu)
        ? *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(ref_eu) + 0xB8u) : nullptr;
    if (!is_plausible_ptr(europe_cont)) return;

    uint8_t* es = reinterpret_cast<uint8_t*>(eur_seed);
    void*    vec = es + 0x48u;
    void**   vt  = *reinterpret_cast<void***>(vec);
    if (!is_plausible_ptr(vt)) return;

    static const int32_t kEmgNats[3] = { ET_NAT_MONTENEGRO, ET_NAT_GIBRALTAR, ET_NAT_KOSOVO };
    using GameNewFn  = void* (__cdecl*)(uint32_t);
    using VecAddFn   = void  (__thiscall*)(void*, void*);

    for (int k = 0; k < 3; ++k) {
        int32_t nuid = kEmgNats[k];
        if (!era_should_register_eur_coeff_nation_pure(nuid, g_era.start_year, yr)) continue;
        void* nat = find_nat(nat_db, nuid);
        if (!is_plausible_ptr(nat)) continue;
        if (*reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(nat) + 0xB8u) != europe_cont) continue;

        // Guarantee 5-year UEFA coefficient array (NATION+0x148) has >= 6 float slots before EUR_SEEDING reads 0..4!
        dynrep_ensure_nation_coeff_array_min6_live(nat);

        void**  data = *reinterpret_cast<void***>(es + 0x4Cu);
        int16_t cnt  = *reinterpret_cast<const int16_t*>(es + 0x50u);
        if (cnt < 0 || cnt >= 58) continue;

        bool found = false;
        if (is_plausible_ptr(data)) {
            for (int16_t i = 0; i < cnt; ++i) {
                uint8_t* ent = reinterpret_cast<uint8_t*>(data[i]);
                if (is_plausible_ptr(ent) && *reinterpret_cast<void* const*>(ent) == nat) {
                    found = true;
                    break;
                }
            }
        }
        if (found) continue;

        uint8_t* rec = reinterpret_cast<uint8_t*>(reinterpret_cast<GameNewFn>(0x00C4E070u)(0x2Cu));
        if (!rec) continue;
        memset(rec, 0, 0x2Cu);
        *reinterpret_cast<void**>(rec + 0x00u) = nat;
        reinterpret_cast<VecAddFn>(vt[0])(vec, rec);
        int16_t new_cnt = *reinterpret_cast<const int16_t*>(es + 0x50u);
        log_newgame_diag("ERA_EUR_COEFF_REGISTER: added nat_uid=%d into EUR_SEEDING+0x48 (cnt=%d->%d, year=%u)",
                         nuid, static_cast<int>(cnt), static_cast<int>(new_cnt), static_cast<unsigned>(yr));
    }
}

static void era_ensure_emerging_nations_in_eur_seeding_live(void* eur_seed) {
    if (g_in_fm2006_host && g_era.start_year < 2024u && is_plausible_ptr(eur_seed)) {
        run_guarded_call(&era_ensure_emerging_nations_in_eur_seeding_inner, eur_seed);
    }
}

static void __cdecl era_assign_emerging_uefa_live_inner(void* eur_seed) {
    uint16_t yr = *reinterpret_cast<const volatile uint16_t*>(0x014EAB3Au);
    bool want_mne = era_should_assign_mne_uefa_pure(g_era.start_year, yr, g_era.modern_formats);
    bool want_gib = era_should_assign_gib_uefa_pure(g_era.start_year, yr, g_era.modern_formats);
    bool want_kos = era_should_assign_kos_uefa_pure(g_era.start_year, yr, g_era.modern_formats);
    if (!want_mne && !want_gib && !want_kos) return;

    const EraEmergingUefaMode mode = era_emerging_uefa_mode_pure(
        yr, mf_uecl_pre_swiss32_active_for_season(yr), mf_uecl_swiss36_active_for_season(yr));
    if (mode == ERA_EMERGING_SWISS36) return; // 55-nation Swiss-36 Access List handles MNE/GIB/KOS natively!

    void* nat_db  = *reinterpret_cast<void**>(0x014EAA4Cu);
    void* club_db = *reinterpret_cast<void**>(VA_ET_CLUB_DB_PTR);
    DbTable* comp_db = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
    if (!is_plausible_ptr(nat_db) || !is_plausible_ptr(club_db) || !is_plausible_ptr(comp_db)) return;

    void* ucl_comp  = hook_find_by_uid(comp_db, nullptr, static_cast<int32_t>(ET_COMP_UCL));
    void* uefa_comp = hook_find_by_uid(comp_db, nullptr, static_cast<int32_t>(ET_COMP_UEFA_CUP_UEL));
    void* uecl_comp = hook_find_by_uid(comp_db, nullptr, static_cast<int32_t>(ET_COMP_INTERTOTO));
    if (!is_plausible_ptr(ucl_comp) || !is_plausible_ptr(uefa_comp)) return;

    using FindUidFn = void* (__thiscall*)(void*, int32_t);
    auto find_nat = reinterpret_cast<FindUidFn>(VA_ET_FIND_NATION_UID);
    void* mne_nat = find_nat(nat_db, ET_NAT_MONTENEGRO);
    void* gib_nat = find_nat(nat_db, ET_NAT_GIBRALTAR);
    void* kos_nat = find_nat(nat_db, ET_NAT_KOSOVO);

    static constexpr int MAX_EURO_POOL = 640;
    static EraEuroSlotCand s_pool[MAX_EURO_POOL];
    static void*           s_teams[MAX_EURO_POOL];
    static void*           s_nats[MAX_EURO_POOL];
    static uint32_t        s_orig_comp[MAX_EURO_POOL];
    int pool_n = 0;

    auto get_fn = reinterpret_cast<TcGetTeamFn>(VA_TC_GET_TEAM);
    int32_t total_cl = et_club_db_count(club_db);
    for (int32_t i = 0; i < total_cl && pool_n < MAX_EURO_POOL; ++i) {
        void* cl = et_club_db_get_at(club_db, i);
        if (!is_plausible_ptr(cl)) continue;
        void* cnat = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(cl) + 0xDC);
        if (!is_plausible_ptr(cnat)) continue;
        void* tm = get_fn(cl, FM_TEAM_TYPE_SENIOR);
        if (!is_plausible_ptr(tm)) continue;

        uint8_t* tb = reinterpret_cast<uint8_t*>(tm);
        void* cc = *reinterpret_cast<void**>(tb + 0xAC);
        uint8_t cr = tb[0xB0];
        bool is_emg = (want_mne && cnat == mne_nat) ||
                      (want_gib && cnat == gib_nat) ||
                      (want_kos && cnat == kos_nat);
        bool is_q1_ucl  = (cc == ucl_comp  && cr == 3u);
        bool is_q1_uefa = (cc == uefa_comp && cr == 2u);
        bool is_uecl    = (mode == ERA_EMERGING_UECL32 && is_plausible_ptr(uecl_comp) && cc == uecl_comp);
        if (!is_emg && !is_q1_ucl && !is_q1_uefa && !is_uecl) continue;

        void* dp = *reinterpret_cast<void**>(tb + 0x54);
        if (!is_plausible_ptr(dp)) dp = *reinterpret_cast<void**>(tb + 0x5C);
        uint32_t duid = is_plausible_ptr(dp) ? static_cast<uint32_t>(safe_get_uid(dp)) : 0u;
        int8_t rp = static_cast<int8_t>(tb[0x60]);

        s_pool[pool_n].club_uid      = safe_get_uid(cl);
        s_pool[pool_n].nation_uid    = safe_get_uid(cnat);
        s_pool[pool_n].div_uid       = duid;
        s_pool[pool_n].last_pos      = (rp >= 1 && rp <= 24) ? static_cast<uint8_t>(rp) : 0u;
        s_pool[pool_n].rep           = *reinterpret_cast<const int16_t*>(tb + 0x6C);
        s_pool[pool_n].cont_comp_uid = is_q1_ucl ? ET_COMP_UCL
                                     : (is_q1_uefa ? ET_COMP_UEFA_CUP_UEL : (is_uecl ? ET_COMP_INTERTOTO : 0u));
        s_pool[pool_n].cont_round    = is_q1_ucl ? 3u : (is_q1_uefa ? 2u : (is_uecl ? 1u : 0u));
        s_pool[pool_n].is_human      = ((tb[0x52] & 1u) != 0u);
        s_teams[pool_n]              = tm;
        s_nats[pool_n]               = cnat;
        s_orig_comp[pool_n]          = s_pool[pool_n].cont_comp_uid;
        ++pool_n;
    }

    EraEmergingUefaResult res = era_assign_emerging_uefa_nations_pure(
        s_pool, pool_n, g_era.start_year, yr, g_era.modern_formats, mode);
    if (res.swapped_out_count <= 0) return;

    using SetCompFn = void (__thiscall*)(void*, void*);
    using SetRndFn  = void (__thiscall*)(void*, uint8_t);
    auto set_comp = reinterpret_cast<SetCompFn>(VA_ET_TEAM_SET_CONT_COMP);
    auto set_rnd  = reinterpret_cast<SetRndFn>(VA_ET_TEAM_SET_CONT_RND);

    auto bump_coeff_denom = [&](void* nat_ptr, int delta) {
        if (!is_plausible_ptr(eur_seed) || !is_plausible_ptr(nat_ptr) || delta == 0) return;
        uint8_t* es = reinterpret_cast<uint8_t*>(eur_seed);
        void**  data = *reinterpret_cast<void***>(es + 0x4Cu);
        int16_t cnt  = *reinterpret_cast<const int16_t*>(es + 0x50u);
        if (!is_plausible_ptr(data) || cnt <= 0 || cnt > 64) return;
        for (int16_t j = 0; j < cnt; ++j) {
            uint8_t* ent = reinterpret_cast<uint8_t*>(data[j]);
            if (is_plausible_ptr(ent) && *reinterpret_cast<void* const*>(ent) == nat_ptr) {
                int v = static_cast<int>(ent[0x16]) + delta;
                if (v < 0) v = 0;
                if (v > 12) v = 12;
                ent[0x16] = static_cast<uint8_t>(v);
                return;
            }
        }
    };

    for (int i = 0; i < pool_n; ++i) {
        if (s_pool[i].cont_comp_uid == s_orig_comp[i]) continue;
        void* dst_comp = (s_pool[i].cont_comp_uid == ET_COMP_UCL) ? ucl_comp
                       : (s_pool[i].cont_comp_uid == ET_COMP_UEFA_CUP_UEL ? uefa_comp
                       : (s_pool[i].cont_comp_uid == ET_COMP_INTERTOTO ? uecl_comp : nullptr));
        set_comp(s_teams[i], dst_comp);
        set_rnd(s_teams[i], s_pool[i].cont_round);
        // Keep UEFA coefficient denominator (UEFA_NATION_COEFF+0x16) accurate so newly admitted
        // emerging nations' points are NOT zeroed out by EUR_SEEDING::update_coefficients (0x00B63AE8)!
        if (s_orig_comp[i] == 0u && s_pool[i].cont_comp_uid != 0u) {
            bump_coeff_denom(s_nats[i], +1);
        } else if (s_orig_comp[i] != 0u && s_pool[i].cont_comp_uid == 0u) {
            bump_coeff_denom(s_nats[i], -1);
        }
    }

    g_et_mne_uefa_assigned.fetch_add(static_cast<uint32_t>(res.swapped_out_count), std::memory_order_relaxed);
    g_et_emerging_uefa_assigned.fetch_add(static_cast<uint32_t>(res.swapped_out_count), std::memory_order_relaxed);
    log_newgame_diag(
        "ERA_EMERGING_UEFA_%04u (mode=%u): MNE(UCL=%d UC=%d,%d UECL=%d,%d) GIB(UCL=%d UC=%d UECL=%d) KOS(UCL=%d UC=%d UECL=%d) | "
        "totals: UCL_Q1=%d->%d UEFA_Q1=%d->%d (0 overflow)",
        static_cast<unsigned>(yr), static_cast<unsigned>(mode),
        res.mne_ucl_uid, res.mne_uefa_uids[0], res.mne_uefa_uids[1], res.mne_uecl_uids[0], res.mne_uecl_uids[1],
        res.gib_ucl_uid, res.gib_uefa_uid, res.gib_uecl_uid,
        res.kos_ucl_uid, res.kos_uefa_uid, res.kos_uecl_uid,
        res.ucl_q1_total_before, res.ucl_q1_total_after,
        res.uefa_q1_total_before, res.uefa_q1_total_after);
}

static void era_on_eur_seed_all_post_live(void* seeding) {
    if (g_in_fm2006_host && g_era.start_year < 2024u && !g_era.modern_formats) {
        run_guarded_call(&era_assign_emerging_uefa_live_inner, seeding);
    }
}

static void __fastcall hook_et_eur_setup_yr(void* seeding, void* /*edx*/) {
    era_ensure_emerging_nations_in_eur_seeding_live(seeding);
    if (g_orig_et_eur_setup_yr) g_orig_et_eur_setup_yr(seeding);
    era_on_eur_seed_all_post_live(seeding);
}

// =============================================================================
// 6B. Live Historical Regen Shaper (Club Move, Career History Wipe, Valid Fresh
//     Contract >= 30.6.(yr+3), Persistent Portrait UID Remap -> ALL Waves!)
// =============================================================================
struct EraRegenContractPlan {
    uint16_t expiry_year;
    uint16_t expiry_doy;      // 30 June (180 normal, 181 leap)
    int32_t  weekly_wage_gbp;
    uint8_t  is_youth;        // 1 if age <= 17, 0 if age >= 18
    uint8_t  contract_type;   // 2 = Youth, 1 = Full-Time
};

static inline EraRegenContractPlan era_plan_hist_regen_contract_pure(uint16_t cur_year,
                                                                     uint16_t dob_year,
                                                                     uint8_t  start_ca,
                                                                     int16_t  club_rep) {
    EraRegenContractPlan p{};
    int age = (cur_year > dob_year) ? static_cast<int>(cur_year - dob_year) : 16;
    p.is_youth      = (age <= 17) ? 1u : 0u;
    p.contract_type = p.is_youth ? 2u : 1u;
    p.expiry_year   = static_cast<uint16_t>(cur_year + 3u);
    p.expiry_doy    = era_is_leap_year_pure(p.expiry_year) ? 181u : 180u; // June 30 (0-based DOY)
    int rep_c = (club_rep < 1000) ? 1000 : ((club_rep > 10000) ? 10000 : static_cast<int>(club_rep));
    if (p.is_youth) {
        p.weekly_wage_gbp = 75 + (rep_c * 280) / 10000 + static_cast<int>(start_ca);
        if (p.weekly_wage_gbp < 80)  p.weekly_wage_gbp = 80;
        if (p.weekly_wage_gbp > 450) p.weekly_wage_gbp = 450;
    } else {
        p.weekly_wage_gbp = 350 + (rep_c * 1400) / 10000 + static_cast<int>(start_ca) * 5;
        if (p.weekly_wage_gbp < 400)  p.weekly_wage_gbp = 400;
        if (p.weekly_wage_gbp > 2500) p.weekly_wage_gbp = 2500;
    }
    return p;
}

struct EraRegenClubCand {
    int32_t club_uid;
    int32_t nation_uid;
    int16_t rep;
};

// Pure unit-testable home-club resolver for historical regens:
//   1. Exact debut_club_uid when present in DB;
//   2. Else highest-reputation club in player's OWN nation_uid;
//   3. NEVER picks a club from another country!
static inline int32_t era_resolve_regen_club_pure(int32_t debut_club_uid,
                                                  int32_t nation_uid,
                                                  const EraRegenClubCand* clubs,
                                                  int count) {
    if (!clubs || count <= 0) return -1;
    if (debut_club_uid > 0) {
        for (int i = 0; i < count; ++i) {
            if (clubs[i].club_uid == debut_club_uid) return clubs[i].club_uid;
        }
    }
    int32_t best_uid = -1;
    int16_t best_rep = -1;
    for (int i = 0; i < count; ++i) {
        if (clubs[i].nation_uid == nation_uid && clubs[i].club_uid > 0) {
            if (best_uid < 0 || clubs[i].rep > best_rep) {
                best_rep = clubs[i].rep;
                best_uid = clubs[i].club_uid;
            }
        }
    }
    return best_uid;
}

// Pure Montenegro (68002127) multi-season lifecycle evaluator (Block 3):
//   - Pre-Jul 2006 (2005/06): dormant, NO Euro 2008 Qualifying
//   - 2006/07 (Jul 2006 - Jun 2007): independent Prva CFL Montenegro (10), MNE NT plays friendlies (no Euro 2008 qual)
//   - 2007/08 (Jul 2007 - Jun 2008): MNE clubs enter UEFA qualifiers (1 UCL + 2 UEFA Cup)
//   - 2008/09+ (Jul 2008+): MNE NT guaranteed into official WC 2010 Qualifying (WC_EUROPE 100105, 53 UEFA teams = 8x6 + 1x5)
struct EraMneLifecycleState {
    bool is_dormant;
    bool leagues_split;
    bool in_euro_2008_qual;
    bool uefa_clubs_active;
    bool in_wc_2010_qual;
    int  expected_uefa_wcq_teams;
};

static inline EraMneLifecycleState era_mne_lifecycle_eval_pure(uint16_t start_year,
                                                               uint16_t cur_year,
                                                               uint8_t  cur_month,
                                                               uint8_t  cur_day,
                                                               bool     modern_formats) {
    EraMneLifecycleState s{};
    s.is_dormant        = era_is_nation_dormant_pure(ET_NAT_MONTENEGRO, start_year, cur_year, cur_month, cur_day);
    EraTimelineState ts = era_timeline_eval_pure(start_year, cur_year, cur_month, modern_formats, cur_day);
    s.leagues_split     = ts.scg_split_active;
    s.in_euro_2008_qual = false; // Euro 2008 qual drew before Jul 1, 2006 split -> MNE plays friendlies in 2006/07
    s.uefa_clubs_active = era_should_assign_mne_uefa_pure(start_year, cur_year, modern_formats);
    uint32_t ymd        = era_pack_ymd_pure(cur_year, cur_month, cur_day);
    s.in_wc_2010_qual   = (!s.is_dormant && ts.scg_split_active && ymd >= 20080701u);
    s.expected_uefa_wcq_teams = s.is_dormant ? 52 : (ts.kos_active ? 55 : (ts.gib_active ? 54 : 53));
    return s;
}

// Resolve target CLUB* (exact debut_club_uid, else highest-rep club in rec.nation_uid) & best TEAM*
static void* era_find_regen_target_club_live(int32_t debut_club_uid, void* target_nat_ptr, int16_t* out_rep) {
    if (out_rep) *out_rep = 5000;
    void* club_db = *reinterpret_cast<void**>(VA_ET_CLUB_DB_PTR);
    if (!is_plausible_ptr(club_db)) return nullptr;

    // 1. Direct O(1) lookup of exact rec.debut_club_uid
    if (debut_club_uid > 0) {
        void* exact = hook_find_by_uid(reinterpret_cast<DbTable*>(club_db), nullptr, debut_club_uid);
        if (is_plausible_ptr(exact)) {
            int16_t rep = 5000;
            void* const* teams = *reinterpret_cast<void* const* const*>(reinterpret_cast<const uint8_t*>(exact) + 0x68);
            int8_t tcnt = *reinterpret_cast<const int8_t*>(reinterpret_cast<const uint8_t*>(exact) + 0x6C);
            if (tcnt > 0 && tcnt <= 16 && is_plausible_ptr(teams) && is_plausible_ptr(teams[0])) {
                rep = *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(teams[0]) + 0x6C);
            }
            if (out_rep) *out_rep = rep;
            return exact;
        }
    }

    // 2. Fallback strictly within player's OWN nation_uid (highest-reputation club in nation!)
    if (!is_plausible_ptr(target_nat_ptr)) return nullptr;
    int32_t total = et_club_db_count(club_db);
    void* best_club = nullptr;
    int16_t best_rep = -1;
    for (int32_t i = 0; i < total; ++i) {
        void* cl = et_club_db_get_at(club_db, i);
        if (!is_plausible_ptr(cl)) continue;
        const uint8_t* cb = reinterpret_cast<const uint8_t*>(cl);
        if (*reinterpret_cast<void* const*>(cb + 0xDC) != target_nat_ptr) continue;
        int8_t tcnt = *reinterpret_cast<const int8_t*>(cb + 0x6C);
        void* const* teams = *reinterpret_cast<void* const* const*>(cb + 0x68);
        if (tcnt <= 0 || tcnt > 16 || !is_plausible_ptr(teams) || !is_plausible_ptr(teams[0])) continue;
        int16_t rep = *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(teams[0]) + 0x6C);
        if (!best_club || rep > best_rep) {
            best_rep  = rep;
            best_club = cl;
        }
    }
    if (out_rep && best_club) *out_rep = best_rep;
    return best_club;
}

static void* era_pick_club_team_for_regen_live(void* club, bool prefer_youth) {
    if (!is_plausible_ptr(club)) return nullptr;
    const uint8_t* cb = reinterpret_cast<const uint8_t*>(club);
    int8_t tcnt = *reinterpret_cast<const int8_t*>(cb + 0x6C);
    void* const* teams = *reinterpret_cast<void* const* const*>(cb + 0x68);
    if (tcnt <= 0 || tcnt > 16 || !is_plausible_ptr(teams)) return nullptr;
    void* senior = is_plausible_ptr(teams[0]) ? teams[0] : nullptr;
    if (!prefer_youth || tcnt == 1) return senior;
    // Prefer U18 / U19 / U20 / Youth team (ttype >= 6) when club has one, else Reserve, else Senior
    void* youth = nullptr;
    void* resv  = nullptr;
    for (int i = 1; i < tcnt; ++i) {
        if (!is_plausible_ptr(teams[i])) continue;
        int32_t tt = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(teams[i]) + 0x3C);
        if (tt >= 6 && tt <= 16) { youth = teams[i]; break; }
        if (!resv) resv = teams[i];
    }
    if (youth) return youth;
    if (resv)  return resv;
    return senior;
}

static bool era_shape_live_person_as_regen(void* person,
                                           const HistRegenRec& rec,
                                           void* target_nat_ptr,
                                           uint16_t cur_year,
                                           bool set_nation,
                                           const char* source_tag) {
    if (!is_plausible_ptr(person) || !is_plausible_ptr(target_nat_ptr)) return false;
    void** per_vt = *reinterpret_cast<void***>(person);
    if (!is_plausible_ptr(per_vt)) return false;

    // 1. Resolve ACTUAL_PLAYER* via PERSON::as_player (vtbl +0x278 -> 0x00A474B0: person - 0xCC)
    uintptr_t fn_as_pl = reinterpret_cast<uintptr_t>(per_vt[0x278 / 4]);
    if (fn_as_pl < 0x00401000u || fn_as_pl > 0x01000000u) return false;
    using AsPlayerFn = void* (__thiscall*)(void*);
    void* player = reinterpret_cast<AsPlayerFn>(fn_as_pl)(person);
    if (!is_plausible_ptr(player)) return false;

    // Resolve PERSON_DATA subobject from ACTUAL_PLAYER* (verified @ 0x0077952E: [esi+4]->[+8] + esi + 4)
    void* psub = nullptr;
    {
        const uint8_t* pl_raw = reinterpret_cast<const uint8_t*>(player);
        const int32_t* vbt = *reinterpret_cast<const int32_t* const*>(pl_raw + 0x04);
        if (is_plausible_ptr(vbt)) {
            int32_t off8 = vbt[2];
            if (off8 >= 0 && off8 < 0x1000) {
                psub = reinterpret_cast<uint8_t*>(player) + 4 + off8;
            }
        }
    }

    // 2. Optionally update nationality cleanly via native PERSON::set_nation (vtbl +0x1A4)
    using SetPtrFn = void (__thiscall*)(void*, void*);
    if (set_nation) {
        uintptr_t fn_set_nat = reinterpret_cast<uintptr_t>(per_vt[0x1A4 / 4]);
        if (fn_set_nat >= 0x00401000u && fn_set_nat <= 0x01000000u) {
            reinterpret_cast<SetPtrFn>(fn_set_nat)(person, target_nat_ptr);
        }
    }

    // 3. Set lossless UTF-16LE First / Second / Common names via SI_STRING::ctor_wchar (0x00C52090)
    //    + DATABASE::find_or_add_person_name (0x009EF400), explicitly clearing stale common_name!
    using SiStrWctorFn = void* (__thiscall*)(void*, const wchar_t*);
    using SiStrDtorFn  = void  (__thiscall*)(void*);
    using FindAddNmFn  = void* (__thiscall*)(void*, int32_t, void*, void*);
    using SiDateCtorFn = void* (__thiscall*)(void*, int32_t, int32_t);
    using SiDateCopyFn = void* (__thiscall*)(void*, void*, const void*);
    auto si_wctor = reinterpret_cast<SiStrWctorFn>(VA_ET_SI_STR_CTOR_WCHAR);
    auto si_dtor  = reinterpret_cast<SiStrDtorFn>(VA_ET_SI_STR_DTOR);
    auto find_nm  = reinterpret_cast<FindAddNmFn>(VA_ET_DB_FIND_OR_ADD_NM);
    void* g_db    = reinterpret_cast<void*>(VA_DATABASE_INST);

    auto apply_name_slot = [&](int32_t tbl_kind, size_t vtbl_off, const char* utf8, bool clear_if_empty) {
        if (!utf8 || !utf8[0]) {
            if (clear_if_empty) {
                reinterpret_cast<SetPtrFn>(per_vt[vtbl_off / 4])(person, nullptr);
            }
            return;
        }
        wchar_t wname[64] = {};
        if (MultiByteToWideChar(CP_UTF8, 0, utf8, -1, wname, 64) <= 0) return;
        uint8_t sbuf[32] = {};
        si_wctor(sbuf, wname);
        void* nm_ptr = find_nm(g_db, tbl_kind, sbuf, target_nat_ptr);
        si_dtor(sbuf);
        if (is_plausible_ptr(nm_ptr)) {
            reinterpret_cast<SetPtrFn>(per_vt[vtbl_off / 4])(person, nm_ptr);
        }
    };
    apply_name_slot(0x0F, 0x194u, rec.first_name,  false);
    apply_name_slot(0x10, 0x198u, rec.second_name, false);
    apply_name_slot(0x11, 0x19Cu, rec.common_name, true); // Wipe leftover nickname if none!

    // 4. Exact real DOB (day-of-year + birth year)
    if (rec.dob_year >= 1985u && rec.dob_year <= 2015u) {
        uint8_t dbuf[16] = {};
        reinterpret_cast<SiDateCtorFn>(VA_ET_SI_DATE_CTOR)(dbuf, rec.dob_doy, rec.dob_year);
        reinterpret_cast<SetPtrFn>(per_vt[0x1A0u / 4])(person, dbuf);
    }

    // 5. Write balanced starting CA & sustained peak_ca-derived PA on ACTUAL_PLAYER* (+0x14 CA, +0x16 PA)
    //    AND real height_cm (+0x94 u16) & weight_kg (+0x92 u16) so legends never inherit donor body build!
    uint8_t* plb = reinterpret_cast<uint8_t*>(player);
    *reinterpret_cast<int16_t*>(plb + 0x14) = static_cast<int16_t>(rec.start_ca);
    *reinterpret_cast<int16_t*>(plb + 0x16) = static_cast<int16_t>(rec.target_pa);
    bool hw_applied = false;
    {
        uintptr_t pvt0 = *reinterpret_cast<const uintptr_t*>(player);
        if (pvt0 == VA_ET_ACTUAL_PLAYER_VTBL || pvt0 == VA_ET_ACT_PL_NONPL_VTBL) {
            hw_applied = era_apply_actual_player_hw_pure(plb, rec.height_cm, rec.weight_kg);
        }
    }

    // 6. Shape PLAYING_DATA+0x1C positions via ACTUAL_PLAYER::get_playing_data (vtbl +0xF8)
    void** pl_vt = *reinterpret_cast<void***>(player);
    if (is_plausible_ptr(pl_vt)) {
        using GetPdFn = void* (__thiscall*)(void*);
        void* pd = reinterpret_cast<GetPdFn>(pl_vt[0xF8 / 4])(player);
        if (is_plausible_ptr(pd)) {
            era_apply_regen_pos_to_pld80_pure(reinterpret_cast<uint8_t*>(pd) + 0x1C, rec.pos_idx, rec.start_ca);
        }
    }

    // 7. BLOCK 1 FIX: Move EVERY historical star to their REAL home club (or own-nation academy
    //    fallback — NEVER leave in another country!), wipe donor career history completely,
    //    and create a fresh valid contract until 30.6.(cur_year + 3)!
    int16_t target_club_rep = 5000;
    void* target_club = era_find_regen_target_club_live(rec.debut_club_uid, target_nat_ptr, &target_club_rep);
    EraRegenContractPlan cplan = era_plan_hist_regen_contract_pure(cur_year, rec.dob_year, rec.start_ca, target_club_rep);
    bool moved_club = false, hist_wiped = false, ct_fresh = false;

    if (is_plausible_ptr(target_club) && is_plausible_ptr(psub)) {
        void* target_team = era_pick_club_team_for_regen_live(target_club, cplan.is_youth != 0u);
        if (is_plausible_ptr(target_team)) {
            using GetPtrFn = void* (__thiscall*)(void*);
            void* old_team = nullptr;
            uintptr_t fn_get_ctm = reinterpret_cast<uintptr_t>(per_vt[0x164 / 4]);
            if (fn_get_ctm >= 0x00401000u && fn_get_ctm <= 0x01000000u) {
                old_team = reinterpret_cast<GetPtrFn>(fn_get_ctm)(person);
            }
            // 7A. Release cleanly from old club/team & terminate donor's old/expired contract (silent, send_news=0)
            using ReleaseOnFreeFn = void (__thiscall*)(void*, void*, void*, uint8_t);
            if (is_plausible_ptr(old_team)) {
                reinterpret_cast<ReleaseOnFreeFn>(VA_ET_RELEASE_ON_FREE)(
                    reinterpret_cast<void*>(VA_ET_CONTRACT_MGR), person, old_team, 0u);
            } else {
                // Ensure stale contracts on free donor are cleared before attaching new club contract
                uint8_t* psub_b = reinterpret_cast<uint8_t*>(psub);
                void** ct_arr_vt = *reinterpret_cast<void***>(psub_b + 0x70);
                if (is_plausible_ptr(ct_arr_vt) && is_plausible_ptr(ct_arr_vt[0x14 / 4])) {
                    using ClearArrFn = void (__thiscall*)(void*, uint8_t, uint8_t);
                    reinterpret_cast<ClearArrFn>(ct_arr_vt[0x14 / 4])(psub_b + 0x70, 1u, 1u);
                }
            }

            // 7B. Complete donor career history wipe (mirrors regenerate_new_player 0x0077960B..0x00779669):
            //     allocates fresh empty PLAYER_HISTORY (0x24B, vt=0x010B697C) and registers in g_player_history_db!
            using PoolNewFn   = void* (__cdecl*)(size_t);
            using PlHistCtor  = void* (__thiscall*)(void*);
            void* raw_hist = reinterpret_cast<PoolNewFn>(VA_ET_POOL_NEW_OBJ)(0x24u);
            if (is_plausible_ptr(raw_hist)) {
                void* new_hist = reinterpret_cast<PlHistCtor>(VA_ET_PL_HIST_CTOR)(raw_hist);
                if (is_plausible_ptr(new_hist)) {
                    uintptr_t fn_set_hist = reinterpret_cast<uintptr_t>(per_vt[0x1B4 / 4]);
                    if (fn_set_hist >= 0x00401000u && fn_set_hist <= 0x01000000u) {
                        reinterpret_cast<SetPtrFn>(fn_set_hist)(person, new_hist);
                        void* hdb = *reinterpret_cast<void**>(VA_ET_PL_HIST_DB_PTR);
                        if (is_plausible_ptr(hdb)) {
                            void* harr = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(hdb) + 4);
                            if (is_plausible_ptr(harr)) {
                                void** hvt = *reinterpret_cast<void***>(harr);
                                if (is_plausible_ptr(hvt) && is_plausible_ptr(hvt[0])) {
                                    using RegHistFn = int32_t (__thiscall*)(void*, void*);
                                    int32_t hid = reinterpret_cast<RegHistFn>(hvt[0])(harr, new_hist);
                                    *reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(new_hist) + 0x18) = hid;
                                }
                            }
                        }
                        hist_wiped = true;
                    }
                }
            }

            // 7C. Allocate & attach fresh valid FULL_CONTRACT (0x70B, vt=0x00EB3954, expires 30.6.(cur_year+3))
            using CrtNewFn      = void* (__cdecl*)(size_t);
            using FullCtCtorFn  = void* (__thiscall*)(void*);
            using FullCtExpFn   = void  (__thiscall*)(void*, const void*);
            using AddContractFn = void  (__thiscall*)(void*, void*);
            void* raw_ct = reinterpret_cast<CrtNewFn>(VA_ET_CRT_NEW_OBJ)(0x70u);
            if (is_plausible_ptr(raw_ct)) {
                void* new_ct = reinterpret_cast<FullCtCtorFn>(VA_ET_FULL_CT_CTOR)(raw_ct);
                if (is_plausible_ptr(new_ct)) {
                    uint8_t* ctb = reinterpret_cast<uint8_t*>(new_ct);
                    *reinterpret_cast<void**>(ctb + 0x08)   = target_club;
                    *reinterpret_cast<int32_t*>(ctb + 0x10) = cplan.weekly_wage_gbp;
                    uint8_t tmp_d[16] = {};
                    reinterpret_cast<SiDateCopyFn>(VA_ET_SI_DATE_COPY)(
                        ctb + 0x14, tmp_d, reinterpret_cast<const void*>(VA_ET_CUR_DATE_PTR));
                    uint8_t exp_d[16] = {};
                    reinterpret_cast<SiDateCtorFn>(VA_ET_SI_DATE_CTOR)(exp_d, cplan.expiry_doy, cplan.expiry_year);
                    reinterpret_cast<FullCtExpFn>(VA_ET_FULL_CT_SET_EXP)(new_ct, exp_d);
                    ctb[0x3A] = 1u; // Full-Time contract status (NEVER 0!)
                    ctb[0x3B] = 0u; // Standard contract (0/185,910 stock FM06 contracts have +0x3B!=0; avoids "No Contract"!)
                    ctb[0x45] = 1u; // JOB_PLAYER
                    reinterpret_cast<AddContractFn>(VA_ET_PERSON_ADD_CT)(psub, new_ct);
                    ct_fresh = true;
                }
            }

            // 7D. Register cleanly into target_club & target_team via CLUB::add_person (club->vt[+0x80])
            void** cl_vt = *reinterpret_cast<void***>(target_club);
            if (is_plausible_ptr(cl_vt) && is_plausible_ptr(cl_vt[0x80 / 4])) {
                using ClubAddPersonFn = void (__thiscall*)(void*, void*, uint8_t, void*, const void*, int32_t, uint8_t);
                reinterpret_cast<ClubAddPersonFn>(cl_vt[0x80 / 4])(
                    target_club, person, 1u /*JOB_PLAYER*/, target_team,
                    reinterpret_cast<const void*>(VA_ET_CUR_DATE_PTR), -1, 0u);
                moved_club = true;
            }

            // 7E. Initialize clean single current-season career entry at target_club (0 apps) + refresh player status
            using InitHistFn = void (__thiscall*)(void*, const void*, void*);
            reinterpret_cast<InitHistFn>(VA_ET_PERSON_INIT_HIST)(
                psub, reinterpret_cast<const void*>(VA_ET_CUR_DATE_PTR),
                reinterpret_cast<void*>(VA_ET_GLOBAL_RNG_PTR));
            if (is_plausible_ptr(pl_vt) && is_plausible_ptr(pl_vt[0x1C4 / 4])) {
                using VoidCallFn = void (__thiscall*)(void*);
                reinterpret_cast<VoidCallFn>(pl_vt[0x1C4 / 4])(player);
            }
        }
    }

    // 7F. Wipe donor's archived runtime career history from PLAYER_STATS_INFO (ACTUAL_PLAYER+0x3C):
    //     RELEASE_ON_FREE (Step 7A) flushes the donor's old club spell (e.g. "2000-01 Man Utd - 0 apps")
    //     into player_stats_hist_dt.cmt and stores its hist_id at PSI+0x10. Clearing PSI + resetting
    //     PSI+0x10 = -1 leaves ONLY the clean current-season target_club entry (100% .fm save-compatible)!
    bool psi_detached = false;
    {
        uintptr_t pvt0 = *reinterpret_cast<const uintptr_t*>(player);
        if (pvt0 == VA_ET_ACTUAL_PLAYER_VTBL || pvt0 == VA_ET_ACT_PL_NONPL_VTBL) {
            void* psi = *reinterpret_cast<void**>(plb + 0x3Cu);
            if (is_plausible_ptr(psi) && *reinterpret_cast<const uintptr_t*>(psi) == VA_ET_PSI_VTBL) {
                using PsiClearFn = void (__thiscall*)(void*);
                reinterpret_cast<PsiClearFn>(VA_ET_PSI_CLEAR)(psi);
                era_detach_psi_donor_history_pure(reinterpret_cast<uint8_t*>(psi));
                psi_detached = true;
                hist_wiped   = true;
            }
        }
    }

    // 8. Clear PERSON+0x1C bit 0x40 (IS_NEWGEN / suppress UID portrait flag @ 0x00A25579!) so FM 2006
    //    queries "pictures/person/<live_puid>/portrait" -> remapped to canonical legend face PNG, then
    //    notify DATABASE::on_name_changed (0x009E2580) to refresh UI search/display caches immediately!
    era_unblock_person_portrait_bit_pure(reinterpret_cast<uint8_t*>(person) + 0x1Cu);
    reinterpret_cast<DbOnNameChangedFn>(VA_ET_DB_ON_NAME_CHANGED)(g_db, person);

    // 9. Record live_puid -> rec.uid persistent portrait remap (Block 2B: real faces across ALL waves!)
    int32_t live_puid = safe_get_uid(person);
    era_record_live_puid_reshaped(live_puid);
    era_face_remap_set(live_puid, rec.uid);

    int32_t actual_club_uid = -1;
    uintptr_t fn_club = reinterpret_cast<uintptr_t>(per_vt[0xF4 / 4]);
    if (fn_club >= 0x00401000u && fn_club <= 0x01000000u) {
        using GetPtrFn = void* (__thiscall*)(void*);
        void* cp = reinterpret_cast<GetPtrFn>(fn_club)(person);
        if (is_plausible_ptr(cp)) actual_club_uid = safe_get_uid(cp);
    }

    g_et_regens_spawned_total.fetch_add(1u, std::memory_order_relaxed);
    log_newgame_diag(
        "HIST_REGEN_SPAWN [%s]: %s %s (%s) | yr=%u | live_puid=%d->face_uid=%d | club=%d(target=%d,moved=%d) | hist_wiped=%d(psi=%d) hw=%u/%u(ok=%d) ct_exp=%u-06-30(ok=%d) | nat=%d(set=%d) | CA/PA=%u/%u",
        source_tag ? source_tag : "HOOK",
        rec.first_name, rec.second_name, rec.common_name,
        static_cast<unsigned>(cur_year), live_puid, rec.uid,
        actual_club_uid, rec.debut_club_uid, moved_club ? 1 : 0,
        hist_wiped ? 1 : 0, psi_detached ? 1 : 0,
        static_cast<unsigned>(rec.height_cm), static_cast<unsigned>(rec.weight_kg), hw_applied ? 1 : 0,
        static_cast<unsigned>(cplan.expiry_year), ct_fresh ? 1 : 0,
        rec.nation_uid, set_nation ? 1 : 0,
        static_cast<unsigned>(rec.start_ca), static_cast<unsigned>(rec.target_pa));
    return true;
}

// One-shot save-load self-heal for already-spawned historical legends & migrated Montenegrins in
// existing classic saves (e.g. saves created prior to clearing PERSON+0x1C bit 0x40, H/W, and PSI+0x10):
//   1. Unblocks bit 0x40 so real legend & MNE portraits immediately appear without restarting a save.
//   2. Applies real height_cm/weight_kg from regens_*.bin onto ACTUAL_PLAYER +0x92/+0x94.
//   3. Detaches untouched donor-released phantom career rows (PSI+0x10 = -1) for freshly spawned legends.
static void __cdecl era_heal_spawned_legends_post_load_inner(void* /*raw*/) {
    void* per_db = *reinterpret_cast<void**>(0x014EAA54u);
    int32_t p_cnt = et_per_db_count(per_db);
    if (p_cnt <= 0) return;

    g_et_post_load_heal_pending = false;
    era_ensure_hist_regens_loaded();
    if (g_et_scg_split_done && !g_et_mne_uids_loaded) {
        era_load_scg_to_mne_uids_from_profile();
    }

    static EraFaceRemapEntry s_heal_remaps[ERA_MAX_FACE_REMAPS];
    int fmap_n = era_face_remap_snapshot(s_heal_remaps, ERA_MAX_FACE_REMAPS);
    if (fmap_n <= 0 && (!g_et_scg_split_done || g_et_mne_uid_count <= 0)) return;

    uint16_t cur_year = *reinterpret_cast<const volatile uint16_t*>(0x014EAB3Au);
    uint32_t faces_unblocked = 0u, hw_fixed = 0u, psi_detached = 0u, mne_unblocked = 0u;
    using AsPlayerFn = void* (__thiscall*)(void*);

    for (int32_t i = 0; i < p_cnt; ++i) {
        void* p = et_per_db_get_at(per_db, i);
        if (!is_plausible_ptr(p)) continue;
        int32_t puid = safe_get_uid(p);
        if (puid <= 0) continue;

        int32_t face_uid = 0;
        for (int r = 0; r < fmap_n; ++r) {
            if (s_heal_remaps[r].live_puid == puid) {
                face_uid = s_heal_remaps[r].face_uid;
                break;
            }
        }
        if (face_uid > 0) {
            uint8_t* f1c = reinterpret_cast<uint8_t*>(p) + 0x1Cu;
            if ((*f1c & 0x40u) != 0u) {
                era_unblock_person_portrait_bit_pure(f1c);
                ++faces_unblocked;
            }
            const HistRegenRec* matched = nullptr;
            for (int k = 0; k < g_et_regen_count; ++k) {
                if (g_et_regens[k].uid == face_uid) { matched = &g_et_regens[k]; break; }
            }
            if (matched) {
                void** pvt = *reinterpret_cast<void***>(p);
                uintptr_t fn_as_pl = is_plausible_ptr(pvt) ? reinterpret_cast<uintptr_t>(pvt[0x278 / 4]) : 0u;
                if (fn_as_pl >= 0x00401000u && fn_as_pl <= 0x01000000u) {
                    void* player = reinterpret_cast<AsPlayerFn>(fn_as_pl)(p);
                    if (is_plausible_ptr(player)) {
                        uintptr_t pvt0 = *reinterpret_cast<const uintptr_t*>(player);
                        if (pvt0 == VA_ET_ACTUAL_PLAYER_VTBL || pvt0 == VA_ET_ACT_PL_NONPL_VTBL) {
                            uint8_t* plb = reinterpret_cast<uint8_t*>(player);
                            if (era_apply_actual_player_hw_pure(plb, matched->height_cm, matched->weight_kg)) {
                                ++hw_fixed;
                            }
                            if (cur_year >= g_era.start_year && cur_year <= static_cast<uint16_t>(matched->debut_year + 1u)) {
                                void* psi = *reinterpret_cast<void**>(plb + 0x3Cu);
                                if (is_plausible_ptr(psi) && *reinterpret_cast<const uintptr_t*>(psi) == VA_ET_PSI_VTBL) {
                                    uint8_t* psib = reinterpret_cast<uint8_t*>(psi);
                                    if (era_psi_has_zero_current_stats_pure(psib)) {
                                        era_detach_psi_donor_history_pure(psib);
                                        ++psi_detached;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        } else if (g_et_scg_split_done && g_et_mne_uid_count > 0 &&
                   era_is_mne_heritage_uid_pure(puid, g_et_mne_uids, g_et_mne_uid_count)) {
            uint8_t* f1c = reinterpret_cast<uint8_t*>(p) + 0x1Cu;
            if ((*f1c & 0x40u) != 0u) {
                era_unblock_person_portrait_bit_pure(f1c);
                ++mne_unblocked;
            }
        }
    }

    if (faces_unblocked > 0u || hw_fixed > 0u || psi_detached > 0u || mne_unblocked > 0u) {
        log_newgame_diag(
            "ERA_POST_LOAD_HEAL: remaps=%d faces_unblocked=%u hw_fixed=%u psi_hist_detached=%u mne_faces=%u",
            fmap_n, faces_unblocked, hw_fixed, psi_detached, mne_unblocked);
    }
}

static void era_maybe_heal_spawned_legends_post_load_live() {
    if (!g_et_post_load_heal_pending || !g_in_fm2006_host || g_era.start_year >= 2024u) return;
    run_guarded_call(&era_heal_spawned_legends_post_load_inner, nullptr);
}

struct StarFallbackCtx {
    uint16_t cur_year;
    uint8_t  cur_month;
    uint8_t  cur_day;
};

struct ExpendableYouthCand {
    void*   person;
    int32_t puid;
    int32_t club_uid;
    int32_t nat_uid;
    int16_t cur_pa;
    uint8_t is_runtime_regen;
    uint8_t used;
};

static void __cdecl era_timeline_star_regen_fallback_inner(void* raw) {
    auto* c = reinterpret_cast<StarFallbackCtx*>(raw);
    era_ensure_hist_regens_loaded();
    if (g_et_regen_count <= 0) {
        g_et_star_intake_last_year = c->cur_year;
        return;
    }

    void* nat_db = *reinterpret_cast<void**>(0x014EAA4Cu);
    void* per_db = *reinterpret_cast<void**>(0x014EAA54u);
    if (!is_plausible_ptr(nat_db) || !is_plausible_ptr(per_db)) return;
    int32_t p_cnt = et_per_db_count(per_db);
    if (p_cnt <= 0) return;

    using FindUidFn = void* (__thiscall*)(void*, int32_t);
    auto find_nat = reinterpret_cast<FindUidFn>(VA_ET_FIND_NATION_UID);

    // 1. Gather unspawned headline stars due in cur_year (global PA >= 155 + loaded-nation PA >= 145)
    int due_idx[ET_STAR_FALLBACK_MAX_YR] = {};
    void* due_nat_ptrs[ET_STAR_FALLBACK_MAX_YR] = {};
    int due_n = 0;

    AcquireSRWLockShared(&g_et_regen_srw);
    for (int i = 0; i < g_et_regen_count && due_n < ET_STAR_FALLBACK_MAX_YR; ++i) {
        if (g_et_regen_spawned[i]) continue;
        const HistRegenRec& rec = g_et_regens[i];
        if (rec.debut_year != c->cur_year) continue;
        if (rec.target_pa < ET_STAR_LOADED_PA_MIN) continue;
        void* nptr = find_nat(nat_db, rec.nation_uid);
        if (!is_plausible_ptr(nptr)) continue;
        bool nat_play = (reinterpret_cast<const uint8_t*>(nptr)[0xFF] != 0u);
        if (!era_is_star_fallback_eligible_pure(rec, c->cur_year, nat_play)) continue;
        due_idx[due_n]      = i;
        due_nat_ptrs[due_n] = nptr;
        ++due_n;
    }
    ReleaseSRWLockShared(&g_et_regen_srw);

    if (due_n <= 0) {
        g_et_star_intake_last_year = c->cur_year;
        return;
    }

    // Sort due stars by target_pa DESC so world-class icons get first choice of club/nation slots
    for (int i = 1; i < due_n; ++i) {
        int ki = due_idx[i];
        void* kn = due_nat_ptrs[i];
        uint8_t kpa = g_et_regens[ki].target_pa;
        int j = i - 1;
        while (j >= 0 && g_et_regens[due_idx[j]].target_pa < kpa) {
            due_idx[j + 1]      = due_idx[j];
            due_nat_ptrs[j + 1] = due_nat_ptrs[j];
            --j;
        }
        due_idx[j + 1]      = ki;
        due_nat_ptrs[j + 1] = kn;
    }

    // 2. Single pass over per_db to gather expendable 15-19yo low-PA ACTUAL_PLAYERs
    //    (NEVER touches negative PA wonderkids -7..-10, real stars PA > 110, or MNE heritage!)
    static constexpr int MAX_CANDS = 512;
    static ExpendableYouthCand s_cands[MAX_CANDS];
    int cand_n = 0;

    using GetPtrFn = void*   (__thiscall*)(void*);
    using GetAgeFn = uint8_t (__thiscall*)(void*, uint32_t);
    for (int32_t i = 0; i < p_cnt && cand_n < MAX_CANDS; ++i) {
        void* p = et_per_db_get_at(per_db, i);
        if (!is_plausible_ptr(p)) continue;
        int32_t puid = safe_get_uid(p);
        if (puid <= 0 || era_is_live_puid_reshaped(puid)) continue;
        if (era_timeline_is_mne_heritage_uid_live(puid)) continue;

        void** pvt = *reinterpret_cast<void***>(p);
        if (!is_plausible_ptr(pvt)) continue;
        uintptr_t fn_pl  = reinterpret_cast<uintptr_t>(pvt[0x278 / 4]);
        uintptr_t fn_age = reinterpret_cast<uintptr_t>(pvt[0x6C / 4]);
        uintptr_t fn_nat = reinterpret_cast<uintptr_t>(pvt[0xB0 / 4]);
        uintptr_t fn_clb = reinterpret_cast<uintptr_t>(pvt[0xF4 / 4]);
        if (fn_pl < 0x00401000u || fn_pl > 0x01000000u ||
            fn_age < 0x00401000u || fn_age > 0x01000000u ||
            fn_nat < 0x00401000u || fn_nat > 0x01000000u ||
            fn_clb < 0x00401000u || fn_clb > 0x01000000u) continue;

        void* player = reinterpret_cast<GetPtrFn>(fn_pl)(p);
        if (!is_plausible_ptr(player)) continue;
        uint8_t age = reinterpret_cast<GetAgeFn>(fn_age)(p, 0u);
        if (age < 15u || age > 19u) continue;

        const uint8_t* plb = reinterpret_cast<const uint8_t*>(player);
        int16_t cur_ca = *reinterpret_cast<const int16_t*>(plb + 0x14);
        int16_t cur_pa = *reinterpret_cast<const int16_t*>(plb + 0x16);
        bool is_regen  = (puid >= 100000000);
        int16_t pa_cap = is_regen ? 130 : 110;
        if (cur_ca <= 0 || cur_ca > 80 || cur_pa <= 0 || cur_pa > pa_cap) continue;

        void* nptr = reinterpret_cast<GetPtrFn>(fn_nat)(p);
        void* cptr = reinterpret_cast<GetPtrFn>(fn_clb)(p);
        s_cands[cand_n].person           = p;
        s_cands[cand_n].puid             = puid;
        s_cands[cand_n].club_uid         = is_plausible_ptr(cptr) ? safe_get_uid(cptr) : -1;
        s_cands[cand_n].nat_uid          = is_plausible_ptr(nptr) ? safe_get_uid(nptr) : -1;
        s_cands[cand_n].cur_pa           = cur_pa;
        s_cands[cand_n].is_runtime_regen = is_regen ? 1u : 0u;
        s_cands[cand_n].used             = 0u;
        ++cand_n;
    }

    // Sort candidates: runtime regens first, then lowest cur_pa first
    for (int i = 1; i < cand_n; ++i) {
        ExpendableYouthCand key = s_cands[i];
        int j = i - 1;
        while (j >= 0 && (s_cands[j].is_runtime_regen < key.is_runtime_regen ||
                          (s_cands[j].is_runtime_regen == key.is_runtime_regen &&
                           s_cands[j].cur_pa > key.cur_pa))) {
            s_cands[j + 1] = s_cands[j];
            --j;
        }
        s_cands[j + 1] = key;
    }

    // 3. Match & reshape each due star (Pass 1: exact club -> Pass 2: same nation -> Pass 3: generic youth + set_nation)
    int spawned_now = 0, club_hits = 0, nat_hits = 0, cross_hits = 0;
    for (int d = 0; d < due_n; ++d) {
        int ridx = due_idx[d];
        const HistRegenRec& rec = g_et_regens[ridx];
        int best = -1;
        bool need_set_nat = false;

        // Pass 1: exact debut_club_uid
        if (rec.debut_club_uid > 0) {
            for (int k = 0; k < cand_n; ++k) {
                if (!s_cands[k].used && s_cands[k].club_uid == rec.debut_club_uid) {
                    best = k;
                    need_set_nat = (s_cands[k].nat_uid != rec.nation_uid);
                    ++club_hits;
                    break;
                }
            }
        }
        // Pass 2: same nation_uid
        if (best < 0) {
            for (int k = 0; k < cand_n; ++k) {
                if (!s_cands[k].used && s_cands[k].nat_uid == rec.nation_uid) {
                    best = k;
                    need_set_nat = false;
                    ++nat_hits;
                    break;
                }
            }
        }
        // Pass 3: Small-DB cross-nation expendable youth (updates nation via native PERSON::set_nation)
        if (best < 0) {
            for (int k = 0; k < cand_n; ++k) {
                if (!s_cands[k].used) {
                    best = k;
                    need_set_nat = (s_cands[k].nat_uid != rec.nation_uid);
                    ++cross_hits;
                    break;
                }
            }
        }
        if (best < 0) break;

        s_cands[best].used = 1u;
        AcquireSRWLockExclusive(&g_et_regen_srw);
        bool already = (g_et_regen_spawned[ridx] != 0u);
        if (!already) g_et_regen_spawned[ridx] = 1u;
        ReleaseSRWLockExclusive(&g_et_regen_srw);
        if (already) continue;

        if (era_shape_live_person_as_regen(s_cands[best].person, rec, due_nat_ptrs[d],
                                           c->cur_year, need_set_nat, "STAR_FALLBACK")) {
            ++spawned_now;
        }
    }

    g_et_star_intake_last_year = c->cur_year;
    log_newgame_diag(
        "ERA_STAR_FALLBACK_%04u: date=%04u-%02u-%02u due=%d cands=%d spawned=%d (club=%d nat=%d cross=%d)",
        static_cast<unsigned>(c->cur_year),
        static_cast<unsigned>(c->cur_year), static_cast<unsigned>(c->cur_month), static_cast<unsigned>(c->cur_day),
        due_n, cand_n, spawned_now, club_hits, nat_hits, cross_hits);
}

static void era_timeline_on_date_tick_live(uint16_t cur_year, uint8_t cur_month, uint8_t cur_day, uint16_t /*cur_doy*/) {
    if (!g_in_fm2006_host || g_era.start_year >= 2024u) return;
    EraTimelineState st = era_timeline_eval_pure(g_era.start_year, cur_year, cur_month, g_era.modern_formats, cur_day);

    // 0. Keep dormant nations natively dormant (cont=NULL, fifa=0) until their activation date
    if (!st.scg_split_active || !st.gib_active || !st.kos_active) {
        era_timeline_enforce_dormant_nations_live();
    }

    // 1. SCG -> SRB + MNE (holiday-skip-proof >= 2006-07-01, save-load idempotent!)
    if (st.scg_split_active && g_era.start_year <= 2005u) {
        ScgSplitCtx sctx{ cur_year, cur_month, cur_day };
        run_guarded_call(&era_timeline_run_scg_split_inner, &sctx);
        run_guarded_call(&era_scg_split_clubs_and_leagues_inner, &sctx);
    }

    // 2. Dormant Gibraltar (>= 2013-05-24) & Kosovo (>= 2016-05-03) activation hooks
    if (st.gib_active && !g_et_gib_active_done && g_era.start_year <= 2012u) {
        g_et_gib_active_done = true;
        era_timeline_activate_dormant_nation_live(ET_NAT_GIBRALTAR, ET_STAD_POD_GORICOM, 120);
        log_newgame_diag("ERA_GEO_2013: Gibraltar (68002129) activated (date=%04u-%02u-%02u cont=UEFA fifa=1 TEAM_NAT_4C50=SAFE)",
                         static_cast<unsigned>(cur_year), static_cast<unsigned>(cur_month), static_cast<unsigned>(cur_day));
    }
    if (st.kos_active && !g_et_kos_active_done && g_era.start_year <= 2015u) {
        g_et_kos_active_done = true;
        era_timeline_activate_dormant_nation_live(ET_NAT_KOSOVO, ET_STAD_FADIL_VOKRRI, 280);
        log_newgame_diag("ERA_GEO_2016: Kosovo (68002128) activated (date=%04u-%02u-%02u cont=UEFA fifa=1 TEAM_NAT_4C50=SAFE)",
                         static_cast<unsigned>(cur_year), static_cast<unsigned>(cur_month), static_cast<unsigned>(cur_day));
    }
    if (st.kos_active && !g_et_kos_clubs_migrated_done && g_era.start_year < 2017u) {
        ScgSplitCtx kctx{ cur_year, cur_month, cur_day };
        run_guarded_call(&era_activate_kos_clubs_and_league_inner, &kctx);
    }

    // 3. Holiday-skip-proof annual June 20-30 Small-DB / Unloaded-League Star Regen Fallback
    if (era_should_run_star_fallback_pure(g_era.start_year, cur_year, cur_month, cur_day, g_et_star_intake_last_year)) {
        StarFallbackCtx fctx{ cur_year, cur_month, cur_day };
        run_guarded_call(&era_timeline_star_regen_fallback_inner, &fctx);
    }

    era_timeline_maybe_apply_renames_live();
    nl_timeline_check_2018_transition_live(cur_year, cur_month, cur_day);
    hist_events_on_date_tick_live(cur_year, cur_month, cur_day);
    era_timeline_sync_match_rules_live("date_tick");
    era_timeline_sync_eu_membership_live(cur_year, cur_month, cur_day, false);
}

// Lightweight O(1) daily tick invoked via g_hook_era_day_tick_cb (never skips July 1 / June 20 on holiday!)
static void era_timeline_on_day_tick_live() {
    if (!g_in_fm2006_host) return;
    deg_check_year_rollover_live(); // Runs across ALL 6 eras (incl. 2024/25 & 2026/27) on July 1!
    if (g_era.start_year >= 2024u) return;
    uint16_t yr  = *reinterpret_cast<const volatile uint16_t*>(0x014EAB3Au);
    uint16_t doy = *reinterpret_cast<const volatile uint16_t*>(0x014EAB38u);
    if (yr < g_era.start_year || yr > 2150u || doy > 366u) return;
    uint32_t key = (static_cast<uint32_t>(yr) << 16) | static_cast<uint32_t>(doy);
    if (key == g_et_last_day_key) return;
    g_et_last_day_key = key;
    uint8_t mon = 1u, day = 1u;
    era_doy_to_month_day_pure(yr, doy, &mon, &day);
    era_timeline_on_date_tick_live(yr, mon, day, doy);
}

// Live Historical Regen post-shaper hook on REGENERATION_MANAGER::regenerate_new_player (0x00775B90)
using EtRegenNewPlayerFn = uint8_t (__thiscall*)(void* regen_mgr, void* regen_item, int32_t idx);
static EtRegenNewPlayerFn g_orig_et_regen_new_player = nullptr;

struct RegenHookCtx {
    void*    new_person;
    uint16_t cur_year;
};

static void __cdecl era_regen_hook_post_inner(void* raw) {
    auto* c = reinterpret_cast<RegenHookCtx*>(raw);
    if (!is_plausible_ptr(c->new_person)) return;
    void** pvt = *reinterpret_cast<void***>(c->new_person);
    if (!is_plausible_ptr(pvt)) return;
    using GetPtrFn = void* (__thiscall*)(void*);
    void* nat_ptr  = reinterpret_cast<GetPtrFn>(pvt[0xB0 / 4])(c->new_person);
    void* club_ptr = reinterpret_cast<GetPtrFn>(pvt[0xF4 / 4])(c->new_person);
    int32_t nat_uid  = is_plausible_ptr(nat_ptr)  ? safe_get_uid(nat_ptr)  : -1;
    int32_t club_uid = is_plausible_ptr(club_ptr) ? safe_get_uid(club_ptr) : -1;

    int picked = -1;
    AcquireSRWLockExclusive(&g_et_regen_srw);
    picked = era_regen_pick_next_pure(g_et_regens, g_et_regen_spawned, g_et_regen_count,
                                      c->cur_year, club_uid, nat_uid);
    ReleaseSRWLockExclusive(&g_et_regen_srw);
    if (picked >= 0) {
        void* target_nat = nat_ptr;
        bool need_set_nat = false;
        if (g_et_regens[picked].nation_uid != nat_uid) {
            void* nat_db = *reinterpret_cast<void**>(0x014EAA4Cu);
            if (is_plausible_ptr(nat_db)) {
                using FindUidFn = void* (__thiscall*)(void*, int32_t);
                void* tn = reinterpret_cast<FindUidFn>(VA_ET_FIND_NATION_UID)(nat_db, g_et_regens[picked].nation_uid);
                if (is_plausible_ptr(tn)) { target_nat = tn; need_set_nat = true; }
            }
        }
        era_shape_live_person_as_regen(c->new_person, g_et_regens[picked], target_nat,
                                       c->cur_year, need_set_nat, "REGEN_HOOK");
    }
}

static uint8_t __fastcall hook_et_regen_new_player(void* regen_mgr, void* /*edx*/, void* regen_item, int32_t idx) {
    int32_t cnt_before = 0;
    void* per_db = nullptr;
    if (g_era.start_year < 2024u && g_in_fm2006_host) {
        per_db = *reinterpret_cast<void**>(0x014EAA54u);
        cnt_before = et_per_db_count(per_db);
    }

    uint8_t ok = g_orig_et_regen_new_player ? g_orig_et_regen_new_player(regen_mgr, regen_item, idx) : 0u;
    if (!ok || g_era.start_year >= 2024u || !g_in_fm2006_host) return ok;

    uint16_t cur_year = *reinterpret_cast<const uint16_t*>(0x014EAB3Au);
    if (cur_year <= g_era.start_year || cur_year < 2000u) return ok;
    era_ensure_hist_regens_loaded();
    if (g_et_regen_count <= 0) return ok;

    if (!is_plausible_ptr(per_db)) per_db = *reinterpret_cast<void**>(0x014EAA54u);
    int32_t cnt_after = et_per_db_count(per_db);
    if (cnt_after <= cnt_before || cnt_after <= 0) return ok;

    void* new_person = et_per_db_get_at(per_db, cnt_after - 1);
    if (!is_plausible_ptr(new_person)) return ok;

    RegenHookCtx ctx{ new_person, cur_year };
    run_guarded_call(&era_regen_hook_post_inner, &ctx);
    return ok;
}

// Live post-hook on CUP_STAGE::setup_fixture_rules (0x00B43020, ret 0xC) for classic eras (<2024):
// Ensures any UEFA 2-leg knockout fixture created on/after 2021-07-01 strips Away Goals bits (0x04|0x08)
// even mid-season/after holiday-skip, while keeping 2024/25 & 2026/27 100% untouched (strict no-op!).
using EtCupSetupFixRuleFn = void (__thiscall*)(void* cup_stage, void* fix_core, void* rnd, uint32_t leg_flag);
static EtCupSetupFixRuleFn g_orig_et_cup_setup_fix_rule = nullptr;

static void __cdecl era_cup_fix_rule_post_inner(void* raw_fc) {
    if (!is_plausible_ptr(raw_fc) || g_era.start_year >= 2024u) return;
    uint8_t* fc = reinterpret_cast<uint8_t*>(raw_fc);
    void* comp = *reinterpret_cast<void* const*>(fc + 0x08);
    if (!is_plausible_ptr(comp)) return;
    uint32_t cuid = static_cast<uint32_t>(safe_get_uid(comp));
    if (!era_is_uefa_club_away_goals_comp_pure(cuid)) return;
    uint16_t f_doy = *reinterpret_cast<const uint16_t*>(fc + 0x3C);
    uint16_t f_yr  = *reinterpret_cast<const uint16_t*>(fc + 0x3E);
    uint8_t mon = 7u, day = 1u;
    if (f_yr < g_era.start_year || f_yr > 2150u || f_doy > 366u) {
        era_get_live_date_clamped(&f_yr, &mon, &day);
    } else {
        era_doy_to_month_day_pure(f_yr, f_doy, &mon, &day);
    }
    uint16_t* pflags = reinterpret_cast<uint16_t*>(fc + 0x6C);
    era_apply_fixture_rules_pure(cuid, g_era.start_year, f_yr, mon, day, pflags);
}

static void __fastcall hook_et_cup_setup_fix_rule(void* cup_stage, void* /*edx*/,
                                                  void* fix_core, void* rnd, uint32_t leg_flag) {
    if (g_orig_et_cup_setup_fix_rule) {
        g_orig_et_cup_setup_fix_rule(cup_stage, fix_core, rnd, leg_flag);
    }
    if (g_era.start_year < 2024u && g_in_fm2006_host && is_plausible_ptr(fix_core)) {
        run_guarded_call(&era_cup_fix_rule_post_inner, fix_core);
    }
}

static void install_era_timeline_rules_hooks() {
    if (!g_in_fm2006_host) return;
    // 1. Unified Historical, Confirmed & Future Tournament Hosts hook (0x00B50C70) is now installed
    //    inside install_modern_formats_common_hooks() so BOTH main and exp/multi-era share 1 clean hook!
    if (!g_orig_mf_add_host_year) {
        static const uint8_t exp_host[5] = { 0x56, 0x6A, 0x24, 0x8B, 0xF1 };
        g_orig_et_add_host_year = reinterpret_cast<EtAddHostYearFn>(
            install_hook(VA_ET_ADD_HOST_FOR_YEAR, exp_host, sizeof(exp_host),
                         reinterpret_cast<void*>(&hook_et_add_host_for_year), true));
    }

    // 1B. 1999/00 International Cycles: Copa America valid-year hook (0x00C28910) + Euro 2000 16-team seed hook (0x00C2A630)
    static const uint8_t exp_copa_yr[7] = { 0x66, 0x8B, 0x81, 0x9C, 0x00, 0x00, 0x00 };
    g_orig_et_copa_valid_yr = reinterpret_cast<EtCopaValidYrFn>(
        install_hook(VA_ET_COPA_VALID_YEAR, exp_copa_yr, sizeof(exp_copa_yr),
                     reinterpret_cast<void*>(&hook_et_copa_valid_yr), true));

    static const uint8_t exp_euro_sg[7] = { 0x6A, 0xFF, 0x68, 0x73, 0xAD, 0xDF, 0x00 };
    g_orig_et_euro_setup_grps = reinterpret_cast<EtEuroSetupGrpsFn>(
        install_hook(VA_ET_EURO_SETUP_GROUPS, exp_euro_sg, sizeof(exp_euro_sg),
                     reinterpret_cast<void*>(&hook_et_euro_setup_groups), true));

    // 2. Historical Youth Regens hook at REGENERATION_MANAGER::regenerate_new_player (0x00775B90)
    static const uint8_t exp_regen[7] = { 0x6A, 0xFF, 0x68, 0x94, 0x62, 0xDC, 0x00 };
    g_orig_et_regen_new_player = reinterpret_cast<EtRegenNewPlayerFn>(
        install_hook(VA_ET_REGEN_NEW_PLAYER, exp_regen, sizeof(exp_regen),
                     reinterpret_cast<void*>(&hook_et_regen_new_player), true));

    // 3. Safe year-gated scalar fixture-rule hook at CUP_STAGE::setup_fixture_rules (0x00B43020, classic eras <2024 only)
    static const uint8_t exp_cfr[8] = { 0x6A, 0xFF, 0x64, 0xA1, 0x00, 0x00, 0x00, 0x00 };
    g_orig_et_cup_setup_fix_rule = reinterpret_cast<EtCupSetupFixRuleFn>(
        install_hook(VA_ET_CUP_SETUP_FIX_RULE, exp_cfr, sizeof(exp_cfr),
                     reinterpret_cast<void*>(&hook_et_cup_setup_fix_rule), true));

    // 3B. SCG -> SRB + MNE post-2006 division hooks & Montenegro 2007/08+ UEFA admission hooks (2005/06 era only!)
    static const uint8_t exp_yug_pr[5] = { 0x56, 0x8B, 0xF1, 0x8B, 0x06 };
    g_orig_et_yug_d2_get_promo = reinterpret_cast<EtYugD2GetPromoFn>(
        install_hook(VA_ET_YUG_D2_GET_PROMO, exp_yug_pr, sizeof(exp_yug_pr),
                     reinterpret_cast<void*>(&hook_et_yug_d2_get_promo), true));

    static const uint8_t exp_yug_s71[6] = { 0x8A, 0x44, 0x24, 0x04, 0x84, 0xC0 };
    g_orig_et_yug_d2_slot71 = reinterpret_cast<EtYugD2Slot71Fn>(
        install_hook(VA_ET_YUG_D2_SLOT71, exp_yug_s71, sizeof(exp_yug_s71),
                     reinterpret_cast<void*>(&hook_et_yug_d2_slot71), true));

    // Share 0x00B662D0 (EUR_SEEDING::setup_year) & 0x00B63AA0 (EUR_UPD_COEFF) cleanly with Module 13
    // via post/pre callbacks whenever Module 13 already owns 0x00B662D0 (eliminates eur_mne_hooks=0/1!).
    g_hook_eur_upd_coeff_pre_cb = &era_ensure_emerging_nations_in_eur_seeding_live;
    bool eur_seed_shared = false;
    if (g_orig_eur_seed_all != nullptr) {
        g_hook_eur_seed_post_cb = &era_on_eur_seed_all_post_live;
        eur_seed_shared = true;
    } else {
        static const uint8_t exp_eur_sy[7] = { 0x6A, 0xFF, 0x68, 0xEB, 0x09, 0xDF, 0x00 };
        g_orig_et_eur_setup_yr = reinterpret_cast<EtEurSetupYrFn>(
            install_hook(VA_ET_EUR_SEED_SETUP_YR, exp_eur_sy, sizeof(exp_eur_sy),
                         reinterpret_cast<void*>(&hook_et_eur_setup_yr), true));
    }

    static const uint8_t exp_eur_fn[5] = { 0x53, 0x66, 0x8B, 0x59, 0x50 };
    g_orig_et_eur_find_nat = reinterpret_cast<EtEurFindNatFn>(
        install_hook(VA_ET_EUR_SEED_FIND_NAT, exp_eur_fn, sizeof(exp_eur_fn),
                     reinterpret_cast<void*>(&hook_et_eur_find_nat), true));

    // 4. Register lightweight O(1) daily tick callback (holiday-skip-proof July 1 / May 1 / June 20!)
    g_hook_era_day_tick_cb = &era_timeline_on_day_tick_live;

    // 5. Synchronize in-memory scalar match rules for currently active era immediately
    era_timeline_sync_match_rules_live("boot");

    log_newgame_diag("EraTimelineRules (Module 48): host_hook=%d (unified=%d entries=%d) regen_hook=%d fix_rule_hook=%d yug_hooks=%d/%d eur_mne_hooks=%d/%d (shared=%d) day_tick=1 active_era=%s",
                     (g_orig_mf_add_host_year || g_orig_et_add_host_year) ? 1 : 0,
                     g_orig_mf_add_host_year ? 1 : 0, MF_VERIFIED_HOST_COUNT,
                     g_orig_et_regen_new_player ? 1 : 0,
                     g_orig_et_cup_setup_fix_rule ? 1 : 0,
                     g_orig_et_yug_d2_get_promo ? 1 : 0, g_orig_et_yug_d2_slot71 ? 1 : 0,
                     (g_orig_et_eur_setup_yr || eur_seed_shared) ? 1 : 0, g_orig_et_eur_find_nat ? 1 : 0,
                     eur_seed_shared ? 1 : 0,
                     g_era.profile_id);
}
