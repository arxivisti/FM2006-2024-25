// =============================================================================
// Module 40A: Director of Football (DoF) Career Mode — v0.5.0 (Full Polish)
// =============================================================================
// Clean-Room (CC0 1.0). Complete Sporting Director career experience on top of
// FM 2006 (6.0.2f72973) with 100% vanilla Manager Mode isolation:
//   * [CareerMode] Mode=manager (default) -> ZERO DoF gameplay/role hooks installed,
//       100% vanilla parity; compact Main Menu Mode Switcher lets user switch
//       to DoF in 1 click without manually editing .ini (or Ctrl+Shift+M in-game).
//   * [CareerMode] Mode=dof               -> Display-only role swap (never mutates
//       raw job_role byte!), live memory binding (HUMAN_NON_PLAYER -> CLUB ->
//       Assistant Manager / Head Coach -> Squad / U23 / Wishlist / Bosman /
//       Loan Watch / CurrencyScale-synced Finances), Watch from Director's Box,
//       Instant Result (Head Coach), theme-synced RU/EN Direct2D DoF Hub
//       (F9 outside match / Ctrl+Shift+D anywhere / top pill), 30 bilingual
//       dilemmas (`data/dof_events.json`), and atomic sidecar JSON persistence
//       (`dof_saves/<save_id>.json` + `dof_career.json`, 0 .fm format edits!).
//
// Binary-verified FM 2006 6.0.2f72973 addresses & offsets (under VEH):
//   - 0x014EAB38 : GAME_DATE u32 (u16 day_of_year | (u16 year << 16))
//   - 0x014EAA30 : g_CLUB_DB*, 0x014EAA54 : g_PERSON_DB*, 0x014EAA84 : g_TEAM_DB*
//                  (each DB_TABLE has StepArray* at +0x04 -> data at +0x04, count at +0x08!)
//   - TEAM*      : +0x38 CLUB*, +0x3C team_type (0=first), +0x40 is_nat (0=club),
//                  +0x6C int16 rep, +0x70 manager PERSON*, +0x80 squad StepArray (+0x88 int16 cnt)
//   - PERSON*    : vd = *(int32*)(iface - 4); p = iface - vd + 0x100;
//                  p-0xD4 first_name*, p-0xD0 second_name*, p-0xCC common_name*,
//                  p-0xB8 dob_day, p-0xB6 dob_yr, p-0x8C cur_team*, p-0x88 club_job u8,
//                  p-0x6C contracts TINY_ARRAY (data at p-0x68, int8 cnt at p-0x64)
//   - ACTUAL_PLAYER*     : +0x14 int16 CA, +0x16 int16 PA, +0x1C value, +0x29 morale, +0xAC pdata*
//   - ACTUAL_NON_PLAYER* : +0x0A int16 rep, +0x0E int16 CA, +0x12 pref_formation, +0x3C np_data*
//   - ACTUAL_CLUB_FINANCE (CLUB+0x118, vt 0x010EFE20): +0x04 bal, +0x1C rem_tb, +0x20 season_tb, +0x8C wage
//   - FULL_CONTRACT (vt 0x00EB3954): +0x08 org*, +0x10 weekly_wage, +0x20 exp_day, +0x22 exp_yr, +0x45 job_role
//   - Display-only role hooks (NEVER mutate raw job_role!):
//       * 0x008B6B00 PERSON_PROPERTIES::get_property ('Pcjo' 0x50636A6F)
//       * 0x00A35D10 CONTRACT::get_property          ('Cjob' 0x436A6F62)
//       * 0x00A265A0 format_job_title_string         (sentinels 0x7C=DoF, 0x7E=Head Coach)
//       * 0x00A244B0 job_sort_order                  (0x7C->0x50, 0x7E->0x32)
// =============================================================================
#pragma once

#include "dof_events_mod.h"
#include <d2d1.h>
#include <dwrite.h>
#include <math.h>
#include <atomic>

static constexpr uintptr_t VA_DOF_GAME_DATE_U32        = 0x014EAB38u;
static constexpr uintptr_t VA_DOF_CLUB_DB_PTR          = 0x014EAA30u;
static constexpr uintptr_t VA_DOF_PERSON_DB_PTR        = 0x014EAA54u;
static constexpr uintptr_t VA_DOF_TEAM_DB_PTR          = 0x014EAA84u;
static constexpr uintptr_t VA_DOF_VT_HUMAN_NP          = 0x010F724Cu;
static constexpr uintptr_t VA_DOF_VT_HUMAN_NP_PERSON   = 0x010F6F8Cu;
static constexpr uintptr_t VA_DOF_VT_ACTUAL_NP         = 0x010F87DCu;
static constexpr uintptr_t VA_DOF_VT_ACTUAL_NP_PERSON  = 0x010F851Cu;
static constexpr uintptr_t VA_DOF_VT_ACTUAL_PL         = 0x010F12F4u;
static constexpr uintptr_t VA_DOF_VT_ACTUAL_PL_PERSON  = 0x010F1034u;
static constexpr uintptr_t VA_DOF_VT_ACTUAL_PLNP       = 0x0110AFECu;
static constexpr uintptr_t VA_DOF_VT_ACTUAL_PLNP_PERS  = 0x0110ABF4u;
static constexpr uintptr_t VA_DOF_VT_ACTUAL_CF_LIVE    = 0x010EFE14u; // Live FM06 CLUB_FINANCE vtable (0x00A316D4)
static constexpr uintptr_t VA_DOF_VT_ACTUAL_CF         = 0x010EFE14u;
static constexpr uintptr_t VA_DOF_VT_ACTUAL_CF_LEGACY  = 0x010EFE20u; // Legacy test mock compatibility
static constexpr uintptr_t VA_DOF_TACTIC_MGR           = 0x01330608u; // g_TACTIC_MANAGER (43 loaded .tac presets)
static constexpr uintptr_t VA_DOF_FIND_PRESET_TACT     = 0x0079EC80u; // TACTIC* TACTIC_MANAGER::find_preset(uint8_t form_enum)
static constexpr uintptr_t VA_DOF_MT_APPLY_TACTIC      = 0x006228E0u; // MATCH_TACTICS::apply_tactic(const TACTIC*)
static constexpr uintptr_t VA_DOF_TACTIC_ASSIGN        = 0x008DF130u; // TACTIC::operator=(const TACTIC*)

static inline bool dof_is_club_finance_vt(uintptr_t vt) {
    return (vt == VA_DOF_VT_ACTUAL_CF_LIVE || vt == VA_DOF_VT_ACTUAL_CF_LEGACY);
}
static constexpr uintptr_t VA_DOF_VT_FULL_CONTRACT     = 0x00EB3954u;
static constexpr uintptr_t VA_DOF_VT_CONTRACT          = 0x010F006Cu;
static constexpr uintptr_t VA_DOF_VT_LEAGUE_CONTRACT   = 0x010D5DACu;
static constexpr uintptr_t VA_DOF_VT_LOAN_CONTRACT     = 0x010BAAD4u;
static constexpr uintptr_t VA_DOF_VT_CLUB_ORG          = 0x010F5444u;
static constexpr uintptr_t VA_DOF_CONTRACT_MGR         = 0x01330C38u; // g_CONTRACT_MANAGER (this for 0x007DD0D0!)
static constexpr uintptr_t VA_DOF_TERMINATE_CONTRACT   = 0x007DD0D0u; // CONTRACT_MANAGER::release_person_on_free(PERSON*, TEAM*, show_news, comp_override)
static constexpr uintptr_t VA_DOF_CALC_COMP            = 0x007C0030u; // calc_contract_termination_comp(PERSON*) -> int32 GBP
static constexpr uintptr_t VA_DOF_ACF_GET_CUR_WAGES    = 0x00A80DE0u; // ACTUAL_CLUB_FINANCE::get_current_wages() -> [cf+0x90]
static constexpr uintptr_t VA_DOF_ACF_CALC_WAGE_BUDGET = 0x00A7BEC0u; // ACTUAL_CLUB_FINANCE::calc_wage_budget(bool write_back) -> +0x88
static constexpr uintptr_t VA_DOF_CLIENT_WRITE_CTX     = 0x0051D340u; // GAME_SCREEN_CLIENT::write_team_ctx (for Ask Assistant To Pick msg_type=0x10!)
static constexpr uintptr_t VA_DOF_CLIENT_GET_HUMAN     = 0x00519B00u; // GAME_SCREEN_CLIENT::get_active_human()
static constexpr uintptr_t VA_DOF_STREAM_WRITE_OBJ     = 0x00C59A00u; // SI_STREAM::write_obj_ref
static constexpr uintptr_t VA_DOF_DB_WRITE_PERSON      = 0x009F2510u; // g_DB_REF::write_person(PERSON*, stream, 0)
static constexpr uintptr_t VA_DOF_DB_REF_GLOB          = 0x014EAA20u; // g_DB_REF singleton
static constexpr uintptr_t VA_DOF_DYNAMIC_CAST         = 0x00D7ED5Du; // __RTDynamicCast
static constexpr uintptr_t VA_DOF_RTTI_BASE_SCR        = 0x012CF3A4u; // RTTI descriptor GAME_SCREEN_CLIENT base
static constexpr uintptr_t VA_DOF_RTTI_TEAM_SCR        = 0x012D0CF4u; // RTTI descriptor TEAM_CLIENT_BASE
static constexpr uintptr_t VA_DOF_PERSON_GET_PROP      = 0x008B6B00u; // 6B: 55 8B EC 83 E4 F8
static constexpr uintptr_t VA_DOF_CONTRACT_GET_PROP    = 0x00A35D10u; // 6B: 55 8B EC 83 E4 F8
static constexpr uintptr_t VA_DOF_FORMAT_JOB_TITLE     = 0x00A265A0u; // 7B: 6A FF 68 C1 37 DE 00
static constexpr uintptr_t VA_DOF_JOB_SORT_ORDER       = 0x00A244B0u; // 6B: 8B 4C 24 04 8A D1
static constexpr uintptr_t VA_DOF_VARIANT_CTOR_U8      = 0x00C74B90u;
static constexpr uintptr_t VA_DOF_VARIANT_ASSIGN       = 0x00C72670u;
static constexpr uintptr_t VA_DOF_VARIANT_DTOR         = 0x00C72650u;
static constexpr uintptr_t VA_DOF_SI_STR_CTOR_EMPTY    = 0x00C50A00u;
// Binary-verified 1-Click Open Player Profile (PERSON_SCREEN scid=12, 0x004F6730/0x008BB155/0x00C816F0)
static constexpr uintptr_t VA_DOF_SCREEN_GOTO          = 0x00C816F0u; // SCREEN_MANAGER::goto_screen(SI_EVENT*)
static constexpr uintptr_t VA_DOF_SI_EVT_CTOR          = 0x00C80BC0u; // SI_EVENT::ctor(fourcc, flags)
static constexpr uintptr_t VA_DOF_SI_EVT_DTOR          = 0x00C61AB0u; // SI_EVENT::~SI_EVENT()
static constexpr uintptr_t VA_DOF_SI_EVT_SET_PROP      = 0x00C60EB0u; // SI_RECORD::set_property(key, const VARIANT*)
static constexpr uintptr_t VA_DOF_VAR_CTOR_EMPTY       = 0x00C74A80u; // VARIANT::ctor_empty()
static constexpr uintptr_t VA_DOF_VAR_CTOR_I32         = 0x00C74B10u; // VARIANT::ctor_i32(int32_t)
static constexpr uintptr_t VA_DOF_VAR_CTOR_FOURCC      = 0x00C74C10u; // VARIANT::ctor_fourcc(uint32_t)
static constexpr uintptr_t VA_DOF_DB_REF_CTOR          = 0x0049DDA0u; // DB_REF::ctor(int32_t -1, uint32_t type_id, VARIANT*)
static constexpr uintptr_t VA_DOF_DB_REF_PERSON_TYPE   = 0x010F7D40u; // uint32_t DB_REF person type_id
static constexpr uintptr_t VA_DOF_DB_REF_TO_VAR        = 0x00A626A0u; // DB_REF::to_variant(VARIANT* out)
static constexpr int32_t   DOF_SCID_PERSON_SCREEN      = 12;          // PERSON_SCREEN scid
// Binary-verified Native Board Confidence ([TEAM+0xF0] -> CLUB_MANAGER_CONFIDENCE vt 0x010A7404, +0x24 int16 0..10000)
static constexpr uintptr_t VA_DOF_VT_CLUB_MGR_CONF     = 0x010A7404u;
static constexpr int16_t   DOF_NATIVE_BOARD_SHIELD_FLOOR = 4200;      // Level 3 Acceptable (>3500; sacking zone <=3000)
// Exact fm2006_modern_wide v3.2 skin chrome dimensions (PNG + global panels.xml verified)
static constexpr int       DOF_SKIN_HEADER_H           = 97;          // Top titlebar (64px) + menubar (30px) + border
static constexpr int       DOF_SKIN_SIDEBAR_W          = 172;         // Left navigation tree panel width
static constexpr int       DOF_SKIN_FOOTER_H           = 59;          // Bottom breadcrumbs + ticker + Continue bar
static constexpr int       DOF_SKIN_SCCA_PAD           = 4;           // Central content container (scca) inset

// Stricter heap-pointer check (>= 0x00100000 in live fm.exe, < 0xF0000000 for LAA WoW64 & ARGB color rejection!)
static inline bool dof_is_heap_ptr(const void* ptr) {
    uintptr_t v = reinterpret_cast<uintptr_t>(ptr);
    uintptr_t lo = (g_orig_ir_mc_tick != nullptr) ? 0x00100000u : 0x00010000u;
    return (v >= lo && v < 0xF0000000u);
}

static inline bool dof_is_player_contract_vt(uintptr_t cvt) {
    return (cvt == VA_DOF_VT_FULL_CONTRACT || cvt == VA_DOF_VT_CONTRACT || cvt == VA_DOF_VT_LEAGUE_CONTRACT);
}

static constexpr uint8_t   DOF_FM06_JOB_PLAYER         = 0x01u;
static constexpr uint8_t   DOF_FM06_JOB_DOF            = 0x0Au;
static constexpr uint8_t   DOF_FM06_JOB_MANAGER        = 0x10u;
static constexpr uint8_t   DOF_FM06_JOB_ASST_MGR       = 0x14u;
// Positive even display-only sentinels (never sign-extend in VARIANT::ctor_u8, never collide with FM06 0x00..0x36!)
static constexpr uint8_t   DOF_DISPLAY_SENTINEL_OWNER  = 0x7Au;
static constexpr uint8_t   DOF_DISPLAY_SENTINEL_DOF    = 0x7Cu;
static constexpr uint8_t   DOF_DISPLAY_SENTINEL_HC     = 0x7Eu;

enum DofCareerMode : uint8_t {
    DOF_CAREER_MANAGER = 0,
    DOF_CAREER_DOF     = 1,
    DOF_CAREER_OWNER   = 2,
};

enum DofClubProfile : uint8_t {
    DOF_PROFILE_STANDARD      = 0,
    DOF_PROFILE_SELLING_CLUB  = 1,
    DOF_PROFILE_YOUTH_PROJECT = 2,
};

enum DofLanguageMode : uint8_t {
    DOF_LANG_AUTO = 0,
    DOF_LANG_RU   = 1,
    DOF_LANG_EN   = 2,
};

enum DofMatchMode : uint8_t {
    DOF_MATCH_NONE       = 0,
    DOF_MATCH_INSTANT_HC = 1, // Instant Result driven by Head Coach (Assistant Manager)
    DOF_MATCH_WATCH_BOX  = 2, // Live HD 2D++ + MatchAnalytics, tactics/subs locked to Head Coach!
};

enum DofDealGrade : uint8_t {
    DOF_GRADE_S    = 0,
    DOF_GRADE_A    = 1,
    DOF_GRADE_B    = 2,
    DOF_GRADE_C    = 3,
    DOF_GRADE_FLOP = 4,
};

static inline const char* dof_grade_str(uint8_t g, bool is_ru = false) {
    switch (g) {
        case DOF_GRADE_S: return "S";
        case DOF_GRADE_A: return "A";
        case DOF_GRADE_B: return "B";
        case DOF_GRADE_C: return "C";
        default:          return is_ru ? "Провал" : "Flop";
    }
}

static inline const char* dof_profile_ini_name(uint8_t p) {
    switch (p) {
        case DOF_PROFILE_SELLING_CLUB:  return "selling_club";
        case DOF_PROFILE_YOUTH_PROJECT: return "youth_project";
        default:                        return "standard";
    }
}

static inline const char* dof_profile_name(uint8_t p, bool is_ru = false) {
    if (is_ru) {
        switch (p) {
            case DOF_PROFILE_SELLING_CLUB:  return "Клуб-донор";
            case DOF_PROFILE_YOUTH_PROJECT: return "Молодёжный проект";
            default:                        return "Стандарт";
        }
    }
    switch (p) {
        case DOF_PROFILE_SELLING_CLUB:  return "Selling Club";
        case DOF_PROFILE_YOUTH_PROJECT: return "Youth Project";
        default:                        return "Standard";
    }
}

// Binary-verified FM 2006 NON_PLAYER+0x12 preferred_formation enum (0x008DBA00 / jump table 0x008DBD20, 1..35!)
static inline const char* dof_formation_name(uint8_t f) {
    switch (f) {
        case 1:  return "5-3-2 Sweeper";
        case 2:  return "5-3-2";
        case 3:  return "4-4-2";
        case 4:  return "4-3-3";
        case 5:  return "4-2-4";
        case 6:  return "3-5-2";
        case 7:  return "4-1-2-1-2";
        case 8:  return "4-5-1";
        case 9:  return "3-4-3";
        case 10: return "3-4-1-2";
        case 11: return "3-4-2-1";
        case 12: return "4-3-2-1";
        case 13: return "3-5-2 Sweeper";
        case 14: return "4-3-1-2";
        case 15: return "5-4-1";
        case 16: return "4-4-1-1";
        case 17: return "4-4-2 Sweeper";
        case 18: return "4-2-3-1";
        case 19: return "4-1-3-1-1";
        case 20: return "4-1-3-2";
        case 21: return "4-2-3-1 DK";
        case 22: return "4-4-2 DM";
        case 23: return "4-5-1 DM";
        case 24: return "4-2-2-2";
        case 25: return "4-4-2 Diamond";
        case 26: return "4-4-2 Attacking";
        case 27: return "4-4-2 Defensive";
        case 28: return "5-3-2 Attacking";
        case 29: return "5-3-2 Defensive";
        case 30: return "2-3-5";
        case 31: return "2-4-4";
        case 32: return "2-5-3";
        case 33: return "3-2-5";
        case 34: return "3-3-4";
        case 35: return "5-2-3";
        default: return "4-4-2";
    }
}

struct DofConfig {
    bool    active;                   // true when Mode=dof OR Mode=owner (default false -> 0 hooks!)
    uint8_t career_mode;              // DofCareerMode: 0=manager, 1=dof, 2=owner
    uint8_t club_profile;             // 0=standard, 1=selling_club, 2=youth_project
    uint8_t lang_mode;                // 0=auto, 1=ru, 2=en
    int     global_event_cd_days;     // 21..30 (default 24)
    bool    log_events;
    char    mode_str[24];
    char    ini_path[MAX_PATH];
    wchar_t base_dir[MAX_PATH];
};

struct DofHeadCoachInfo {
    bool    present;
    int32_t person_uid;
    uint8_t raw_job_role;             // Binary-verified job byte (e.g. 0x14) — READ-ONLY!
    void*   np_ptr;                   // ACTUAL_NON_PLAYER* (runtime only, never serialized)
    char    name[80];
    uint8_t preferred_formation;
    uint8_t attacking;                // 1..20 ([np_data+0x1C])
    uint8_t directness;               // 1..20 ([np_data+0x1E])
    uint8_t pressing;                 // 1..20 ([np_data+0x24])
    uint8_t use_of_subs;              // 1..20 ([np_data+0x27])
    uint8_t working_youngsters;       // 1..20 ([np_data+0x28])
    uint8_t man_management;           // 1..20 ([np_data+0x3A])
    uint8_t motivating;               // 1..20 ([np_data+0x3B])
    uint8_t tactical_knowledge;       // 1..20 ([np_data+0x3D])
    int     warn_matches_left;        // 0 = none, 1..3 = formal warning probation
    bool    publicly_backed;          // true if DoF staked own reputation publicly
};

struct DofTransferRecord {
    int32_t person_uid;
    char    player_name[64];
    bool    is_sale;
    int32_t fee_gbp;
    int32_t value_at_deal_gbp;
    int32_t current_value_gbp;
    int     minutes_played;
    float   avg_rating;
    uint8_t grade;                    // DofDealGrade (S/A/B/C/Flop)
};

struct DofProjectPlayer {
    bool    active;
    int32_t person_uid;
    char    name[64];
    uint8_t age;
    int     minutes_played;
    int     matches_played;
    int     ignored_streak;           // Consecutive matches ignored while fit >=80% (>=5 triggers dilemma!)
};

struct DofWishlistItem {
    bool    active;
    bool    fulfilled;
    uint8_t role_group;               // 1=DEF, 2=DM, 3=MID, 4=AM, 5=FWD
    char    position_tag[16];         // e.g. "D L/R/C", "DM", "MC", "AM", "ST"
    char    description[96];          // EN description
    char    description_ru[144];      // RU description
    uint8_t urgency;                  // 1..3
};

struct DofBosmanTarget {
    int32_t person_uid;
    char    name[64];
    uint8_t age;
    uint8_t role_group;
    char    pos_tag[16];
    int32_t weekly_wage_gbp;
    int16_t expiry_year;
    int16_t expiry_day;
    int16_t days_left;
    int16_t ca_est;
    bool    matches_wishlist;
    void*   person_sub_ptr;           // runtime only (re-verified by UID before profile open!)
};

struct DofLoanWatchItem {
    int32_t person_uid;
    char    name[64];
    char    loan_club[64];
    int     apps;
    int     minutes;
    float   avg_rating;
    int     goals;
    int     assists;
    bool    low_minutes_alert;        // true -> "Low minutes - consider recall"
    void*   person_sub_ptr;           // runtime only
};

struct DofSquadCandidate {
    int32_t person_uid;
    char    name[64];
    uint8_t age;
    uint8_t role_group;
    uint8_t morale;
    int32_t value_gbp;
    void*   player_ptr;               // runtime only
    void*   person_sub_ptr;           // runtime only
};

struct DofCareerHallOfFame {
    int     seasons_completed;
    int     clubs_managed;
    int64_t total_net_profit_gbp;
    int     s_grade_signings;
    int     trophies_won;
    int     decisions_logged;
    float   career_avg_grade_pts;     // 4.0=S, 3.0=A, 2.0=B, 1.0=C, 0.0=Flop
    char    best_club[64];
    char    last_season_grade;        // 'S','A','B','C','F' or '\0'
};

struct DofSeasonReview {
    bool    valid;
    int16_t season_year;
    char    grade_char;               // 'S', 'A', 'B', 'C', 'F'
    int     score_0_100;
    int     budget_bonus_pct;         // +12 (S), +8 (A), 0 (B/C/F)
    int32_t budget_bonus_gbp;         // Clamped internal GBP reward
    char    summary_ru[220];
    char    summary_en[220];
};

static constexpr int DOF_MAX_TRANSFERS   = 32;
static constexpr int DOF_MAX_PROJECTS    = 2;
static constexpr int DOF_MAX_WISHLIST    = 3;
static constexpr int DOF_MAX_BOSMAN      = 15;
static constexpr int DOF_MAX_LOAN_WATCH  = 12;
static constexpr int DOF_MAX_FORM_HIST   = 10;
static constexpr int DOF_MAX_U23_CANDS   = 16;

struct DofMatchDigest {
    bool    valid;
    int     user_goals;
    int     opp_goals;
    int     hc_subs_made;
    int     proj_mins[DOF_MAX_PROJECTS];
    int     delta_board;
    int     delta_coach;
    int     delta_dressing;
    char    summary_ru[220];
    char    summary_en[220];
};

struct DofBosmanDiag {
    int     total_persons;
    int     players;
    int     with_contract;
    int16_t cur_year;
    int16_t cur_doy;
    int     exp_le_180;
    int     passed_filter;
};

struct DofSaveState {
    char    save_id[64];
    char    club_name[80];
    int32_t club_uid;
    int16_t season_year;

    // Pressure Triangle & Confidence (0..100)
    int     board_pressure;
    int     coach_trust;
    int     dressing_room;
    int     board_confidence;
    int     fan_confidence;

    // Match form (last 10) + xG vs Goals from MatchAnalytics
    int     matches_played;
    int     points_earned;
    int     winless_streak;
    int     win_streak;
    char    form_last10[DOF_MAX_FORM_HIST + 1];
    int     form_len;
    float   xg_for_10;
    float   goals_for_10;

    // Finance & Squad KPIs (internal GBP; displayed scaled by active currency + [CurrencyScale]!)
    int64_t season_buys_gbp;
    int64_t season_sales_gbp;
    int32_t balance_gbp;
    int32_t rem_transfer_budget_gbp;
    int32_t season_transfer_budget_gbp;
    int32_t wage_budget_gbp;
    int32_t current_wages_gbp;        // Binary-verified [ACTUAL_CLUB_FINANCE + 0x90] (0x00A80DE0)
    int     squad_count;
    float   squad_avg_age;
    int     caretaker_matches_used;
    int32_t sacked_coach_uid;         // Last sacked coach UID
    int     board_shield_matches;     // "Щит спортдира" — 6-match Board Trust buffer after sacking HC!
    int     last_window_audit_key;    // Tracks Sep 1 / Feb 1 transfer window close wishlist check
    uint32_t last_committed_match_id; // Idempotent FT commit guard (prevents double-count or missed exits!)
    DofMatchDigest  last_digest;      // Post-Match DoF Digest shown on Tab 1
    // v0.5.0.3 Upgrades: dynamic wishlist keys, star-sale conflict & June 1 Season Review
    int32_t         wishlist_coach_uid;
    uint8_t         wishlist_coach_form;
    int             wishlist_window_key;
    bool            star_sale_conflict_pending;
    int16_t         last_season_review_year;
    DofSeasonReview last_season_review;

    // Subsystems
    DofHeadCoachInfo  coach;
    int               transfer_count;
    DofTransferRecord transfers[DOF_MAX_TRANSFERS];
    DofProjectPlayer  projects[DOF_MAX_PROJECTS];
    int               wishlist_count;
    DofWishlistItem   wishlist[DOF_MAX_WISHLIST];

    // Dilemma anti-spam & journal
    int32_t         last_any_event_day;
    int32_t         last_event_days[DOF_MAX_EVENTS];
    int             active_event_idx;  // -1 = none
    int             journal_count;
    DofJournalEntry journal[DOF_MAX_JOURNAL];
};

// Skin v3.2 theme-synced Direct2D color palette
struct DofThemePalette {
    D2D1_COLOR_F bg_outer;
    D2D1_COLOR_F bg_card;
    D2D1_COLOR_F bg_zebra;
    D2D1_COLOR_F bg_btn;
    D2D1_COLOR_F bg_btn_hover;
    D2D1_COLOR_F bg_btn_active;
    D2D1_COLOR_F border_main;
    D2D1_COLOR_F border_subtle;
    D2D1_COLOR_F accent;
    D2D1_COLOR_F gold_sel;
    D2D1_COLOR_F text_primary;
    D2D1_COLOR_F text_secondary;
    D2D1_COLOR_F text_muted;
};

static inline DofThemePalette dof_palette_for_skin_theme(SkinThemeId id) {
    if (id == SKIN_THEME_EMERALD) {
        return {
            d2d_rgba(0.055f, 0.114f, 0.090f, 1.00f), // bg_outer (#0E1D17 — exact skin v3.2 emerald surface)
            d2d_rgba(0.075f, 0.149f, 0.118f, 1.00f), // bg_card  (#13261E)
            d2d_rgba(0.094f, 0.184f, 0.145f, 1.00f), // bg_zebra (#182F25)
            d2d_rgba(0.098f, 0.196f, 0.153f, 1.00f), // bg_btn
            d2d_rgba(0.129f, 0.275f, 0.212f, 1.00f), // bg_btn_hover
            d2d_rgba(0.094f, 0.420f, 0.267f, 1.00f), // bg_btn_active
            d2d_rgba(0.220f, 0.470f, 0.350f, 0.90f), // border_main (calm 1px)
            d2d_rgba(0.157f, 0.282f, 0.227f, 0.85f), // border_subtle
            d2d_rgba(0.470f, 0.840f, 0.650f, 1.00f), // accent
            d2d_rgba(0.898f, 0.776f, 0.365f, 1.00f), // gold_sel (muted FM06 gold)
            d2d_rgba(0.915f, 0.960f, 0.935f, 1.00f), // text_primary
            d2d_rgba(0.710f, 0.825f, 0.765f, 1.00f), // text_secondary
            d2d_rgba(0.510f, 0.635f, 0.575f, 1.00f), // text_muted
        };
    }
    if (id == SKIN_THEME_OBSIDIAN_CRIMSON) {
        return {
            d2d_rgba(0.086f, 0.090f, 0.106f, 1.00f), // bg_outer (#16171B — exact obsidian surface)
            d2d_rgba(0.114f, 0.118f, 0.141f, 1.00f), // bg_card  (#1D1E24)
            d2d_rgba(0.141f, 0.149f, 0.176f, 1.00f), // bg_zebra (#24262D)
            d2d_rgba(0.165f, 0.137f, 0.157f, 1.00f), // bg_btn
            d2d_rgba(0.260f, 0.160f, 0.188f, 1.00f), // bg_btn_hover
            d2d_rgba(0.560f, 0.165f, 0.227f, 1.00f), // bg_btn_active
            d2d_rgba(0.580f, 0.270f, 0.320f, 0.90f), // border_main
            d2d_rgba(0.245f, 0.215f, 0.240f, 0.85f), // border_subtle
            d2d_rgba(0.880f, 0.540f, 0.580f, 1.00f), // accent
            d2d_rgba(0.898f, 0.745f, 0.365f, 1.00f), // gold_sel (muted FM06 gold)
            d2d_rgba(0.930f, 0.940f, 0.955f, 1.00f), // text_primary
            d2d_rgba(0.770f, 0.745f, 0.765f, 1.00f), // text_secondary
            d2d_rgba(0.560f, 0.545f, 0.575f, 1.00f), // text_muted
        };
    }
    // Default: SKIN_THEME_MIDNIGHT (exact fm2006_modern_wide v3.2 flat dark slate)
    return {
        d2d_rgba(0.067f, 0.098f, 0.141f, 1.00f), // bg_outer (#111924 — matches scca main panel)
        d2d_rgba(0.086f, 0.125f, 0.180f, 1.00f), // bg_card  (#16202E)
        d2d_rgba(0.106f, 0.153f, 0.216f, 1.00f), // bg_zebra (#1B2737)
        d2d_rgba(0.114f, 0.165f, 0.235f, 1.00f), // bg_btn
        d2d_rgba(0.153f, 0.235f, 0.345f, 1.00f), // bg_btn_hover
        d2d_rgba(0.180f, 0.345f, 0.525f, 1.00f), // bg_btn_active
        d2d_rgba(0.255f, 0.415f, 0.600f, 0.90f), // border_main (calm 1px)
        d2d_rgba(0.165f, 0.235f, 0.330f, 0.85f), // border_subtle
        d2d_rgba(0.525f, 0.785f, 0.945f, 1.00f), // accent
        d2d_rgba(0.906f, 0.776f, 0.353f, 1.00f), // gold_sel (muted FM06 gold #E7C65A)
        d2d_rgba(0.915f, 0.940f, 0.968f, 1.00f), // text_primary
        d2d_rgba(0.715f, 0.790f, 0.875f, 1.00f), // text_secondary
        d2d_rgba(0.505f, 0.590f, 0.685f, 1.00f), // text_muted
    };
}

struct DofRuntime {
    std::atomic<bool>    hub_open{ false };
    std::atomic<uint8_t> active_tab{ 0u };        // 0=Coach, 1=Finance/Deals, 2=Projects/Wishlist, 3=Bosman/Loans/HoF
    std::atomic<uint8_t> match_mode{ DOF_MATCH_NONE };
    std::atomic<bool>    tactics_locked{ false };
    std::atomic<bool>    holiday_guard_flag{ false }; // Always MUST stay false!
    std::atomic<HWND>    ui_hwnd{ nullptr };
    bool                 ui_cls_reg;
    uint8_t              ui_mode;                 // 0=hidden, 1=pill bar, 2=full DoF Hub modal, 3=Director's Box badge, 4=Main Menu Mode Switcher
    DWORD                last_poll_ms;
    DWORD                last_scan_ms;
    DWORD                last_lang_ms;
    bool                 cached_is_ru;
    bool                 lang_checked;
    int32_t              last_sync_day;
    bool                 box_ht_done;
    bool                 box_w1_done;
    bool                 box_w2_done;
    bool                 box_w3_done;
    bool                 box_et_done;
    int                  box_last_min;
    int                  box_subs_made;

    // Live pointers (strictly runtime, NEVER serialized!)
    void*                live_club_ptr;
    void*                live_human_team_ptr;
    void*                live_cf_ptr;
    void*                live_human_ptr;          // HUMAN_NON_PLAYER primary
    void*                live_human_person_ptr;   // HUMAN_NON_PLAYER PERSON interface
    void*                live_human_contract_ptr; // HUMAN_NON_PLAYER club FULL_CONTRACT*
    int32_t              live_human_uid;
    void*                live_hc_person_ptr;      // Assistant Manager PERSON interface
    void*                live_hc_contract_ptr;    // Assistant Manager club FULL_CONTRACT*
    int32_t              last_logged_bind_club;
    int32_t              last_logged_bind_hc;
    bool                 live_bound_ok;
    bool                 force_bosman_diag_log;
    void*                autopick_panel_ptr;
    bool                 autopick_done_for_panel;
    int32_t              hc_tactics_applied_uid;
    void*                hc_tactics_applied_panel;
    const void*          active_match_fx_ptr;
    int                  active_match_side;
    int                  live_match_max_min_seen;
    int32_t              known_squad_club_uid;
    int                  known_squad_count;
    int32_t              known_squad_uids[64];
    int16_t              known_squad_cas[64];
    uint8_t              known_squad_rgs[64];
    char                 known_squad_names[64][48];
    int32_t              hub_opened_scid;
    const void*          hub_opened_scr_ptr;
    int16_t              live_club_rep;
    DofBosmanDiag        last_bosman_diag;

    int                  u23_cand_count;
    DofSquadCandidate    u23_cands[DOF_MAX_U23_CANDS];
    int                  bosman_count;
    DofBosmanTarget      bosman[DOF_MAX_BOSMAN];
    int                  loan_count;
    DofLoanWatchItem     loans[DOF_MAX_LOAN_WATCH];

    char                 last_toast[220];
    DWORD                last_toast_ms;
    DWORD                sack_confirm_until_ms;   // 2-click safety confirm for Sack Head Coach!
    float                hover_x;
    float                hover_y;
    bool                 hover_active;
    uint32_t             rollbacks_count;
    uint32_t             hooks_installed;         // Strictly 0 at startup when Mode=manager!
    bool                 role_hooks_installed;    // True once display-only role hooks are patched

    // Clickable rects inside standalone Direct2D window
    D2D1_RECT_F rc_pill_hub;
    D2D1_RECT_F rc_pill_ir_hc;
    D2D1_RECT_F rc_pill_watch_box;
    D2D1_RECT_F rc_close;
    D2D1_RECT_F rc_hdr_mode_toggle;
    D2D1_RECT_F rc_hdr_profile_cycle;
    D2D1_RECT_F rc_hdr_lang_toggle;
    D2D1_RECT_F rc_mm_mode_mgr;
    D2D1_RECT_F rc_mm_mode_dof;
    D2D1_RECT_F rc_mm_mode_owner;
    D2D1_RECT_F rc_mm_sub[3];
    D2D1_RECT_F rc_mm_prof[3];
    D2D1_RECT_F rc_tabs[4];
    D2D1_RECT_F rc_btn_back_coach;
    D2D1_RECT_F rc_btn_warn_coach;
    D2D1_RECT_F rc_btn_sack_coach;
    D2D1_RECT_F rc_btn_proj_toggle[6];
    D2D1_RECT_F rc_btn_refresh_radar;
    D2D1_RECT_F rc_btn_event_opt[DOF_MAX_EVENT_OPTIONS];
    D2D1_RECT_F rc_bosman_rows[8];
    D2D1_RECT_F rc_loan_rows[4];
};

static DofConfig           g_dof_cfg    = {};
static DofEventDb          g_dof_evdb   = {};
static DofSaveState        g_dof_state  = {};
static DofCareerHallOfFame g_dof_hof    = {};
static DofRuntime          g_dof_rt     = {};

// Forward declarations
static void dof_sync_standalone_ui(bool force_repaint);
static bool dof_save_sidecar_state();
static bool dof_save_career_hof();
static void dof_apply_event_choice_live(int opt_idx);
static void dof_ensure_role_hooks_installed();
static bool dof_set_career_mode_live(bool enable_dof, uint8_t club_profile, bool persist_ini = true);
static bool dof_set_career_mode_v055_live(uint8_t new_career_mode, uint8_t club_profile, bool persist_ini = true);
static inline void eco_close_hub_from_outside_click();
static inline void eco_get_submodules_flags(bool* out_campus, bool* out_life, bool* out_merch);
static void eco_set_submodules_live(bool campus_en, bool pl_en, bool merch_en, bool persist_ini);
static bool eco_update_ini_all_sections_file(const wchar_t* ini_wpath,
                                             const char* mode_str, uint8_t club_profile,
                                             bool campus_en, bool pl_en, bool merch_en);
static void eco_sync_standalone_ui(bool force_repaint);
static void dof_apply_native_board_shield_live();
static bool dof_open_person_profile_by_uid(int32_t person_uid);
static const void* dof_get_active_screen_ptr_safe();
static inline bool dof_av_should_isolate_sidecar();
static inline void dof_av_capture_tactics_before(const void* tact_mt);
struct DofHcTacticsReport;
static inline void dof_av_capture_tactics_after(const void* tact_mt, const DofHeadCoachInfo& hc, const DofHcTacticsReport& rep);

// -----------------------------------------------------------------------------
// 0. Language Detection ([CareerMode] Language=auto | ru | en) & Currency Helpers
// -----------------------------------------------------------------------------
static void __cdecl dof_detect_lang_live_inner(void* raw_out) {
    bool* out = reinterpret_cast<bool*>(raw_out);
    if (!out) return;
    // Authoritative check once DB is loaded: STAGE_NAME_DB / NATION_DB Cyrillic probe!
    void* stage_db = *reinterpret_cast<void* const*>(VA_STAGE_NAME_DB_TABLE);
    void* nat_db   = *reinterpret_cast<void* const*>(VA_NATION_DB_TABLE);
    if (is_plausible_ptr(stage_db) || is_plausible_ptr(nat_db)) {
        *out = mf_v02_detect_is_russian_live();
        return;
    }
    // Pre-DB Main Menu fallback: check Windows UI language (Russian/Ukrainian/Belarusian -> RU)
    LANGID lid = GetUserDefaultUILanguage();
    WORD prim  = PRIMARYLANGID(lid);
    *out = (prim == LANG_RUSSIAN || prim == LANG_UKRAINIAN || prim == LANG_BELARUSIAN);
}

static inline bool dof_is_ru_active() {
    if (g_dof_cfg.lang_mode == DOF_LANG_RU) return true;
    if (g_dof_cfg.lang_mode == DOF_LANG_EN) return false;
    DWORD now = GetTickCount();
    if (!g_dof_rt.lang_checked || (now - g_dof_rt.last_lang_ms) >= 2000u) {
        g_dof_rt.last_lang_ms = now;
        g_dof_rt.lang_checked = true;
        bool det = false;
        if (run_guarded_call(&dof_detect_lang_live_inner, &det)) {
            g_dof_rt.cached_is_ru = det;
        }
    }
    return g_dof_rt.cached_is_ru;
}

// Compute active display money multiplier (respects [CurrencyScale] x2.80 AND live active currency!)
static inline double dof_get_money_display_rate_pure(bool curr_inited, double active_rate,
                                                     bool scale_enabled, double scale_mult) {
    if (curr_inited && active_rate > 0.05 && active_rate < 100000.0) {
        return active_rate;
    }
    return (scale_enabled && scale_mult > 0.1) ? scale_mult : 1.0;
}

static inline double dof_get_live_money_rate() {
    bool inited = false;
    double ar = 0.0;
    // Safe read only if FM06 currency globals are mapped (unit tests run without fm.exe!)
    if (g_orig_cash_set_currency != nullptr) {
        inited = (*reinterpret_cast<const uint8_t*>(VA_CASH_CURR_INITED) != 0u);
        if (inited) ar = *reinterpret_cast<const double*>(VA_CASH_ACTIVE_RATE);
    }
    return dof_get_money_display_rate_pure(inited, ar, g_curr_scale_cfg.enabled, g_curr_scale_cfg.multiplier);
}

static inline const char* dof_get_live_money_symbol() {
    if (g_orig_cash_set_currency != nullptr &&
        *reinterpret_cast<const uint8_t*>(VA_CASH_CURR_INITED) != 0u) {
        int8_t idx = *reinterpret_cast<const int8_t*>(VA_CASH_ACTIVE_IDX);
        if (idx == 0) return "£";
        if (idx == 7) return "€";
        if (idx == 1) return "$";
    }
    return g_curr_scale_cfg.enabled ? "€" : "£";
}

static inline void dof_format_money_scaled(int64_t internal_gbp, double rate, const char* sym,
                                           bool show_plus, char* out, size_t cap) {
    if (!out || cap == 0) return;
    double v = static_cast<double>(internal_gbp) * rate;
    double av = fabs(v);
    const char* sgn = (v < -0.5) ? "-" : (show_plus && v > 0.5 ? "+" : "");
    const char* cs  = (sym && sym[0]) ? sym : "€";
    if (av >= 1000000.0) {
        snprintf(out, cap, "%s%s%.2fM", sgn, cs, av / 1000000.0);
    } else if (av >= 1000.0) {
        snprintf(out, cap, "%s%s%.0fk", sgn, cs, av / 1000.0);
    } else {
        snprintf(out, cap, "%s%s%.0f", sgn, cs, av);
    }
}

// -----------------------------------------------------------------------------
// 1. Seasonal Focus Calendar & Pure Game Logic Engines (100% L1 Unit-Testable!)
// -----------------------------------------------------------------------------
struct DofSeasonPhaseInfo {
    const char* badge;
    const char* summary;
};

static inline DofSeasonPhaseInfo dof_seasonal_focus_for_month(int month, bool is_ru = false) {
    if (is_ru) {
        if (month == 9 || month == 10) {
            return { "СЕН–ОКТ | АУДИТ ЛЕТНИХ СДЕЛОК", "Оценивайте новичков по xG/рейтингу и решайте конфликты по заявке" };
        }
        if (month == 11 || month == 12) {
            return { "НОЯ–ДЕК | БОСМАН И ПОЖЕЛАНИЯ", "Отбирайте игроков с истекающими контрактами (<=6 мес) к 1 января" };
        }
        if (month == 1) {
            return { "ЯНВ | ЗИМНЕЕ ОКНО И ДЕДЛАЙН", "Закрывайте список желаний тренера и отбивайте офферы грандов" };
        }
        if (month >= 2 && month <= 4) {
            return { "ФЕВ–АПР | ПРОДЛЕНИЯ И АРЕНДЫ", "Продлевайте лидеров, проверяйте минуты в арендах и итоги тренера" };
        }
        if (month == 5) {
            return { "МАЙ | ОЦЕНКА СДЕЛОК И ЗАЛ СЛАВЫ", "Итоговые оценки трансферов (S..Провал), аудит 30+ и Зал славы" };
        }
        return { "ИЮН–АВГ | ЛЕТНЯЯ ПЕРЕСТРОЙКА", "Формирование состава, контроль сальдо сделок и синхронизация с тренером" };
    }
    if (month == 9 || month == 10) {
        return { "SEP-OCT | SUMMER AUDIT", "Audit new signings (xG & ratings) and resolve squad registration conflicts" };
    }
    if (month == 11 || month == 12) {
        return { "NOV-DEC | BOSMAN & WISHLIST", "Hunt expiring <=6mo Bosman deals for Jan 1 & compile Coach Wishlist" };
    }
    if (month == 1) {
        return { "JAN | WINTER DEADLINE", "Execute winter wishlist moves & defend key starters from giant-club bids" };
    }
    if (month >= 2 && month <= 4) {
        return { "FEB-APR | RENEWALS & LOANS", "Extend core contracts, audit Loan Watch minutes & evaluate Head Coach future" };
    }
    if (month == 5) {
        return { "MAY | DEAL GRADER & HOF", "Final Deal Grader verdicts (S..Flop), 30+ squad review & Hall of Fame update" };
    }
    return { "JUN-AUG | SUMMER WINDOW", "Squad overhaul, net-spend compliance & pre-season Head Coach alignment" };
}

static inline void dof_decode_fm_date(uint32_t packed_u32, int16_t* out_year, int* out_month, int* out_day, int32_t* out_abs) {
    int doy  = static_cast<int>(packed_u32 & 0xFFFFu);
    int year = static_cast<int>((packed_u32 >> 16) & 0xFFFFu);
    if (year < 1990 || year > 2200) { year = 2024; doy = 220; }
    if (doy < 0) doy = 0;
    if (doy > 365) doy = 365;
    static const int kMonthDays[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    int rem = doy;
    int m = 1;
    for (int i = 0; i < 12; ++i) {
        int dm = kMonthDays[i] + ((i == 1 && (year % 4 == 0)) ? 1 : 0);
        if (rem < dm) { m = i + 1; break; }
        rem -= dm;
    }
    if (out_year)  *out_year  = static_cast<int16_t>(year);
    if (out_month) *out_month = m;
    if (out_day)   *out_day   = rem + 1;
    if (out_abs)   *out_abs   = static_cast<int32_t>(year * 365 + doy);
}

static inline uint8_t dof_grade_transfer_pure(int32_t fee_gbp, int minutes_played, float avg_rating,
                                              int32_t value_before_gbp, int32_t value_after_gbp, bool is_sale) {
    if (is_sale) {
        if (value_before_gbp <= 0) return (fee_gbp >= 1000000) ? DOF_GRADE_A : DOF_GRADE_B;
        float ratio = static_cast<float>(fee_gbp) / static_cast<float>(value_before_gbp);
        if (ratio >= 1.50f) return DOF_GRADE_S;
        if (ratio >= 1.15f) return DOF_GRADE_A;
        if (ratio >= 0.85f) return DOF_GRADE_B;
        if (ratio >= 0.60f) return DOF_GRADE_C;
        return DOF_GRADE_FLOP;
    }

    float score = 50.0f;
    if (avg_rating > 0.1f) score += (avg_rating - 6.80f) * 32.0f;
    if (minutes_played >= 2000)      score += 18.0f;
    else if (minutes_played >= 1200) score += 10.0f;
    else if (minutes_played >= 600)  score += 2.0f;
    else if (minutes_played < 300)   score -= 18.0f;

    int32_t base_ref = (fee_gbp > 0) ? fee_gbp : ((value_before_gbp > 0) ? value_before_gbp : 1000000);
    float val_ratio = static_cast<float>(value_after_gbp) / static_cast<float>(base_ref);
    if (fee_gbp == 0 && avg_rating >= 7.0f && minutes_played >= 1000) score += 18.0f;
    else if (val_ratio >= 1.50f) score += 16.0f;
    else if (val_ratio >= 1.10f) score += 7.0f;
    else if (val_ratio < 0.65f && fee_gbp >= 5000000) score -= 22.0f;

    if (score >= 88.0f) return DOF_GRADE_S;
    if (score >= 68.0f) return DOF_GRADE_A;
    if (score >= 48.0f) return DOF_GRADE_B;
    if (score >= 32.0f) return DOF_GRADE_C;
    return DOF_GRADE_FLOP;
}

static inline int dof_project_player_priority_boost_pure(int32_t person_uid, uint8_t condition_pct,
                                                         bool injured, bool sent_off,
                                                         const DofProjectPlayer projects[DOF_MAX_PROJECTS]) {
    if (injured || sent_off || condition_pct < 80u || !projects) return 0;
    for (int i = 0; i < DOF_MAX_PROJECTS; ++i) {
        if (projects[i].active && projects[i].person_uid == person_uid && projects[i].age <= 23u) {
            return 28 + dof_clamp_i(projects[i].ignored_streak * 6, 0, 30);
        }
    }
    return 0;
}

static inline bool dof_record_project_player_match_pure(DofProjectPlayer projects[DOF_MAX_PROJECTS],
                                                        const int32_t* played_uids, const int* played_mins, int n_played,
                                                        const int32_t* fit_squad_uids, int n_fit,
                                                        int out_proj_mins[DOF_MAX_PROJECTS] = nullptr,
                                                        int* out_trust_delta = nullptr) {
    bool conflict_triggered = false;
    int trust_delta = 0;
    for (int i = 0; i < DOF_MAX_PROJECTS; ++i) {
        if (out_proj_mins) out_proj_mins[i] = 0;
        if (!projects[i].active) continue;
        int mins = 0;
        for (int k = 0; k < n_played; ++k) {
            if (played_uids[k] == projects[i].person_uid) { mins = played_mins[k]; break; }
        }
        if (out_proj_mins) out_proj_mins[i] = mins;
        if (mins > 0) {
            projects[i].minutes_played += mins;
            projects[i].matches_played += 1;
            projects[i].ignored_streak  = 0;
        } else {
            bool was_fit = false;
            for (int f = 0; f < n_fit; ++f) {
                if (fit_squad_uids[f] == projects[i].person_uid) { was_fit = true; break; }
            }
            if (was_fit) {
                projects[i].ignored_streak += 1;
                if (projects[i].ignored_streak >= 3) {
                    conflict_triggered = true;
                    trust_delta -= 4; // 3+ consecutive ignored matches while fit >=80% lowers HC Trust!
                }
            }
        }
    }
    if (out_trust_delta) *out_trust_delta = trust_delta;
    return conflict_triggered;
}

// Pure Auto-Lineup + Auto-Captain + Project Player Soft Priority engine (100% unit-testable + GK double-lock!)
struct DofPrematchSlot {
    int32_t person_uid;
    uint8_t is_gk;          // 1 if ACTUAL_PLAYER::get_pos_gk (0x00A46A60) >= 10
    uint8_t gk_rating;      // 0..20
    uint8_t role_group;     // 0=GK,1=DEF,2=DM,3=MID,4=AM,5=FWD
    uint8_t condition_pct;  // 0..100
    uint8_t injured;
    uint8_t suspended;
    uint8_t leadership;     // 1..20 (for auto-captain)
    uint8_t ca;             // 1..200
    uint8_t age;
    uint8_t selected;       // 0=unselected, 1=starter (XI), 2=bench
};

// Negative Detector (Test 99): catches ANY outfield player placed in GK slot 0 OR any GK placed outfield (1..10)!
static inline bool dof_detect_gk_lineup_violation_pure(const DofPrematchSlot* xi, int xi_cnt) {
    if (!xi || xi_cnt < 11) return true;
    bool slot0_is_gk = (xi[0].is_gk != 0u || xi[0].gk_rating >= 10u);
    if (!slot0_is_gk) return true; // Outfield player placed in goal!
    for (int i = 1; i < 11; ++i) {
        if (xi[i].is_gk != 0u || xi[i].gk_rating >= 10u) return true; // GK placed outfield!
    }
    return false;
}

// Pure Head Coach Auto-Lineup + Auto-Captain + Project Player soft priority (never violates GK double-lock!)
static inline int dof_apply_prematch_autopick_and_projects_pure(
    DofPrematchSlot* squad, int squad_cnt,
    const DofProjectPlayer projects[DOF_MAX_PROJECTS],
    DofPrematchSlot out_xi[11],
    int* out_captain_slot,
    int* out_proj_promoted) {
    if (out_captain_slot) *out_captain_slot = -1;
    if (out_proj_promoted) *out_proj_promoted = 0;
    if (!squad || squad_cnt < 11 || !out_xi) return 0;

    bool used[64] = {};
    int sc = (squad_cnt > 64) ? 64 : squad_cnt;
    for (int i = 0; i < sc; ++i) squad[i].selected = 0u;

    // 1. Slot 0: STRICT GK ONLY (ACTUAL_PLAYER::get_pos_gk >= 10)
    int best_gk = -1, best_gk_sc = -9999;
    for (int i = 0; i < sc; ++i) {
        if (squad[i].injured || squad[i].suspended) continue;
        if (!(squad[i].is_gk != 0u || squad[i].gk_rating >= 10u)) continue;
        int s = static_cast<int>(squad[i].ca) * 2 + static_cast<int>(squad[i].condition_pct) +
                static_cast<int>(squad[i].gk_rating) * 4;
        if (s > best_gk_sc) { best_gk_sc = s; best_gk = i; }
    }
    if (best_gk < 0) return 0;
    used[best_gk] = true;
    squad[best_gk].selected = 1u;
    out_xi[0] = squad[best_gk];

    // 2. Slots 1..10: Best 10 fit outfielders (STRICTLY is_gk == 0 && gk_rating < 10!)
    int xi_n = 1;
    while (xi_n < 11) {
        int best_i = -1, best_sc = -9999;
        for (int i = 0; i < sc; ++i) {
            if (used[i] || squad[i].injured || squad[i].suspended) continue;
            if (squad[i].is_gk != 0u || squad[i].gk_rating >= 10u) continue; // IRONCLAD GK LOCK!
            int s = static_cast<int>(squad[i].ca) * 2 + static_cast<int>(squad[i].condition_pct);
            if (s > best_sc) { best_sc = s; best_i = i; }
        }
        if (best_i < 0) break;
        used[best_i] = true;
        squad[best_i].selected = 1u;
        out_xi[xi_n++] = squad[best_i];
    }
    if (xi_n < 11) return xi_n;

    // 3. Softly promote up to 2 fit (>=80%) U23 Project Players into starting XI in natural role_group!
    int promoted = 0;
    if (projects) {
        for (int p = 0; p < DOF_MAX_PROJECTS; ++p) {
            if (!projects[p].active || projects[p].person_uid <= 0) continue;
            int idx = -1;
            for (int i = 0; i < sc; ++i) {
                if (squad[i].person_uid == projects[p].person_uid) { idx = i; break; }
            }
            if (idx < 0) continue;
            const auto& pr = squad[idx];
            if (pr.injured || pr.suspended || pr.condition_pct < 80u || pr.age > 23u) continue;
            // Already in starting XI? Count as fulfilled!
            bool already_xi = false;
            for (int k = 0; k < 11; ++k) {
                if (out_xi[k].person_uid == pr.person_uid) { already_xi = true; break; }
            }
            if (already_xi) { ++promoted; continue; }

            bool pr_gk = (pr.is_gk != 0u || pr.gk_rating >= 10u);
            if (pr_gk) {
                // Only ever replace slot 0 (GK -> GK), NEVER outfield!
                if (out_xi[0].is_gk != 0u || out_xi[0].gk_rating >= 10u) {
                    out_xi[0] = pr;
                    squad[idx].selected = 1u;
                    ++promoted;
                }
            } else {
                // Replace lowest-priority outfield starter (1..10), preferring same role_group!
                int rep_k = -1, worst_sc = 999999;
                for (int k = 1; k < 11; ++k) {
                    // Never displace the other Project Player!
                    bool is_other_proj = false;
                    for (int q = 0; q < DOF_MAX_PROJECTS; ++q) {
                        if (projects[q].active && projects[q].person_uid == out_xi[k].person_uid) is_other_proj = true;
                    }
                    if (is_other_proj) continue;
                    int role_pen = (out_xi[k].role_group == pr.role_group) ? -250 : 0;
                    int sc_k = static_cast<int>(out_xi[k].ca) * 2 + static_cast<int>(out_xi[k].condition_pct) + role_pen;
                    if (sc_k < worst_sc) { worst_sc = sc_k; rep_k = k; }
                }
                if (rep_k >= 1 && rep_k < 11) {
                    out_xi[rep_k] = pr;
                    squad[idx].selected = 1u;
                    ++promoted;
                }
            }
        }
    }
    if (out_proj_promoted) *out_proj_promoted = promoted;

    // 4. Auto-Captain: pick highest leadership + experience starter in XI
    int best_cap = 0, best_cap_sc = -1;
    for (int k = 0; k < 11; ++k) {
        int csc = static_cast<int>(out_xi[k].leadership) * 10 + static_cast<int>(out_xi[k].age) * 2 +
                  static_cast<int>(out_xi[k].ca) / 4;
        if (csc > best_cap_sc) { best_cap_sc = csc; best_cap = k; }
    }
    if (out_captain_slot) *out_captain_slot = best_cap;
    return xi_n;
}

// Pure Wishlist fulfillment & transfer-window-close audit (100% unit-testable!)
static inline int dof_check_wishlist_signing_pure(DofWishlistItem wishlist[DOF_MAX_WISHLIST], int wl_cnt,
                                                  uint8_t new_player_role_group, int* io_coach_trust) {
    int closed = 0;
    for (int i = 0; i < wl_cnt && i < DOF_MAX_WISHLIST; ++i) {
        if (wishlist[i].active && !wishlist[i].fulfilled && wishlist[i].role_group == new_player_role_group) {
            wishlist[i].fulfilled = true;
            ++closed;
            if (io_coach_trust) *io_coach_trust = dof_clamp_0_100(*io_coach_trust + 6);
            break;
        }
    }
    return closed;
}

static inline int dof_apply_window_close_wishlist_penalty_pure(const DofWishlistItem wishlist[DOF_MAX_WISHLIST],
                                                               int wl_cnt, int* io_coach_trust) {
    int unfulfilled_crit = 0;
    for (int i = 0; i < wl_cnt && i < DOF_MAX_WISHLIST; ++i) {
        if (wishlist[i].active && !wishlist[i].fulfilled && wishlist[i].urgency >= 2u) {
            ++unfulfilled_crit;
        }
    }
    if (unfulfilled_crit > 0 && io_coach_trust) {
        *io_coach_trust = dof_clamp_0_100(*io_coach_trust - unfulfilled_crit * 4);
    }
    return unfulfilled_crit;
}

struct DofSquadRoleMetrics {
    int   fit_count[6];     // 0=GK,1=DEF,2=DM,3=MID,4=AM,5=FWD
    int   injured_count[6];
    float avg_rating[6];
};

static inline int dof_generate_coach_wishlist_pure(const DofHeadCoachInfo& coach,
                                                   const DofSquadRoleMetrics& m,
                                                   DofWishlistItem out_items[DOF_MAX_WISHLIST]) {
    memset(out_items, 0, sizeof(DofWishlistItem) * DOF_MAX_WISHLIST);
    // Formation-driven depth targets & tactical role profiles (4-3-3 / 3-5-2 / 4-2-3-1 / 4-4-2)
    uint8_t pf = coach.preferred_formation;
    bool is_3back = (pf == 1 || pf == 2 || pf == 6 || pf == 9 || pf == 10 || pf == 11 || pf == 13 || pf == 15 || pf == 28 || pf == 29 || pf == 35);
    bool is_433   = (pf == 4 || pf == 12 || pf == 34);
    bool is_4231  = (pf == 18 || pf == 21 || pf == 8 || pf == 23);

    int req[6]   = { 2, 7, 2, 5, 2, 4 }; // 4-4-2 baseline
    int boost[6] = { 0, 4, 0, 8, 0, 10 };
    if (is_3back) {
        // 3-5-2 / 5-3-2: heavy need for Wing-Backs + 3 CBs, Central Midfielders, and 2 Strikers
        req[1] = 9; req[2] = 2; req[3] = 5; req[4] = 1; req[5] = 4;
        boost[1] = 18; boost[2] = 0; boost[3] = 10; boost[4] = -10; boost[5] = 14;
    } else if (is_4231) {
        // 4-2-3-1: Creative #10 (AMC), Double-Pivot DM, and Complete Lone Striker
        req[1] = 7; req[2] = 4; req[3] = 3; req[4] = 5; req[5] = 2;
        boost[1] = 2; boost[2] = 16; boost[3] = -4; boost[4] = 18; boost[5] = 8;
    } else if (is_433) {
        // 4-3-3: Wide Wingers/Inside Forwards, Anchor DM, Mobile Striker
        req[1] = 7; req[2] = 3; req[3] = 4; req[4] = 4; req[5] = 3;
        boost[1] = 2; boost[2] = 14; boost[3] = 4; boost[4] = 18; boost[5] = 10;
    }

    struct Cand { uint8_t rg; int score; const char* tag; const char* desc_en; const char* desc_ru; };
    Cand cands[5] = {
        { 1, 0,
          is_3back ? "WB/DC" : "D L/R/C",
          is_3back ? "Wing-Back / Ball-Playing Center-Back (3-5-2)"
                   : ((coach.attacking >= 13) ? "Attacking Full-Back (Crossing/Pace)" : "Composed Center-Back (Marking/Positioning)"),
          is_3back ? "Латераль / ЦЗ для тройки защитников (3-5-2)"
                   : ((coach.attacking >= 13) ? "Атакующий крайний защитник (навесы и скорость)" : "Надёжный ЦЗ (опека и выбор позиции)") },
        { 2, 0, "DM",
          is_4231 ? "Double-Pivot Holding DM (4-2-3-1)"
                  : (is_433 ? "Single-Pivot Anchor DM (4-3-3)"
                            : ((coach.pressing >= 13) ? "Ball-Winning DM (Work Rate/Tackling)" : "Deep-Lying Anchor DM")),
          is_4231 ? "Опорник в двойку перед защитой (4-2-3-1)"
                  : (is_433 ? "Опорник-якорь под тройку центра (4-3-3)"
                            : ((coach.pressing >= 13) ? "Опорник-разрушитель (отбор и прессинг)" : "Глубокий опорник под ротацию")) },
        { 3, 0, "MC",
          is_3back ? "Dynamic Box-to-Box Midfielder (3-5-2 Engine)"
                   : ((coach.directness >= 13) ? "Box-to-Box Midfielder (Passing/Stamina)" : "Tempo-Controlling Central Midfielder"),
          is_3back ? "Выносливый центрхав box-to-box для 3-5-2"
                   : ((coach.directness >= 13) ? "Центрхав box-to-box (пас и выносливость)" : "Центральный полузащитник контроля темпа") },
        { 4, 0,
          is_433 ? "AM L/R" : (is_4231 ? "AMC" : "AM L/R/C"),
          is_433 ? "Direct Winger / Inside Forward (4-3-3)"
                 : (is_4231 ? "Creative #10 Playmaker (4-2-3-1)"
                            : ((coach.attacking >= 13) ? "Creative Winger / Inside Forward" : "Versatile Attacking Midfielder")),
          is_433 ? "Скоростной вингер / инсайд для 4-3-3"
                 : (is_4231 ? "Креативный плеймейкер «десятка» (4-2-3-1)"
                            : ((coach.attacking >= 13) ? "Креативный вингер / инсайд для взлома" : "Универсальный атакующий полузащитник")) },
        { 5, 0, "ST",
          is_3back ? "Twin-Striker Finisher (3-5-2 Partnership)"
                   : (is_4231 ? "Complete Lone Striker (4-2-3-1 Focal Point)"
                              : ((coach.directness >= 13) ? "Target Striker (Strength/Finishing)" : "Mobile Pressing Forward (Off the Ball)")),
          is_3back ? "Форвард в пару нападающих (3-5-2)"
                   : (is_4231 ? "Разносторонний центрфорвард на острие (4-2-3-1)"
                              : ((coach.directness >= 13) ? "Таргетмен в штрафную (сила и завершение)" : "Мобильный прессингующий форвард")) },
    };

    for (int i = 0; i < 5; ++i) {
        int rg = cands[i].rg;
        int deficit = req[rg] - (m.fit_count[rg] - m.injured_count[rg]);
        int sc = deficit * 25 + m.injured_count[rg] * 14 + boost[rg];
        if (m.avg_rating[rg] > 0.1f && m.avg_rating[rg] < 6.75f) {
            sc += static_cast<int>((6.90f - m.avg_rating[rg]) * 45.0f);
        }
        cands[i].score = sc;
    }
    for (int i = 0; i < 5; ++i) {
        for (int j = i + 1; j < 5; ++j) {
            if (cands[j].score > cands[i].score) { Cand t = cands[i]; cands[i] = cands[j]; cands[j] = t; }
        }
    }
    int cnt = 0;
    for (int i = 0; i < 3; ++i) {
        if (cnt >= 2 && cands[i].score <= 0) break;
        out_items[cnt].active     = true;
        out_items[cnt].fulfilled  = false;
        out_items[cnt].role_group = cands[i].rg;
        out_items[cnt].urgency    = (cands[i].score >= 45) ? 3u : ((cands[i].score >= 22) ? 2u : 1u);
        snprintf(out_items[cnt].position_tag,   sizeof(out_items[cnt].position_tag),   "%s", cands[i].tag);
        snprintf(out_items[cnt].description,    sizeof(out_items[cnt].description),    "%s", cands[i].desc_en);
        snprintf(out_items[cnt].description_ru, sizeof(out_items[cnt].description_ru), "%s", cands[i].desc_ru);
        ++cnt;
    }
    return cnt;
}

// -----------------------------------------------------------------------------
// 1A. Docked UI Layout, Auto-Dismiss, Star-Sale Conflict, Season Review & Native Shield
//     (100% Pure & L1 Unit-Testable!)
// -----------------------------------------------------------------------------
struct DofDockedLayout {
    int hub_x, hub_y, hub_w, hub_h; // Central content pane (scca) — 0 overlap with FM06 chrome!
    int sb_x,  sb_y,  sb_w,  sb_h;  // Organic Left Sidebar entry inside [0..172] rail
};

static inline DofDockedLayout dof_compute_docked_layout_pure(int lw, int lh, bool prematch) {
    DofDockedLayout L{};
    if (lw < 800) lw = 800;
    if (lh < 560) lh = 560;
    L.hub_x = DOF_SKIN_SIDEBAR_W + DOF_SKIN_SCCA_PAD;                   // 176 >= 172 (left sidebar clear)
    L.hub_y = DOF_SKIN_HEADER_H  + DOF_SKIN_SCCA_PAD;                   // 101 >= 97  (top header clear)
    L.hub_w = lw - L.hub_x - DOF_SKIN_SCCA_PAD;                         // right edge = lw - 4
    L.hub_h = lh - L.hub_y - DOF_SKIN_FOOTER_H - DOF_SKIN_SCCA_PAD;     // bottom edge = lh - 63 <= lh - 59 (footer clear)
    if (L.hub_w < 480) L.hub_w = 480;
    if (L.hub_h < 380) L.hub_h = 380;

    // Organic left-sidebar entry placed strictly inside the 172px left rail below the tree & above bottom actions!
    L.sb_x = 8;
    L.sb_w = DOF_SKIN_SIDEBAR_W - 16;                                   // 156px strictly inside [0..172]
    L.sb_h = prematch ? 88 : 28;
    int pref_y = lh - DOF_SKIN_FOOTER_H - (prematch ? 236 : 186);
    int min_y  = 360;
    int max_y  = lh - DOF_SKIN_FOOTER_H - L.sb_h - 10;
    if (min_y > max_y) min_y = max_y;
    L.sb_y = dof_clamp_i(pref_y, min_y, max_y);
    return L;
}

static inline bool dof_should_autodismiss_on_screen_change_pure(bool hub_open,
                                                                int32_t opened_scid, const void* opened_scr,
                                                                int32_t cur_scid,    const void* cur_scr) {
    if (!hub_open) return false;
    if (opened_scid > 0 && cur_scid > 0 && cur_scid != opened_scid) return true;
    if (opened_scr != nullptr && cur_scr != nullptr && cur_scr != opened_scr) return true;
    return false;
}

// Upgrade 2.2: Detects when a Top-11 CA key starter leaves the squad without a replacement in that role_group!
// Returns number of unreplaced key starter departures; lowers Coach Trust by -6 and flags `star_sale_conflict`!
static inline int dof_detect_star_sale_conflict_pure(
    const int32_t* prev_uids, const int16_t* prev_cas, const uint8_t* prev_rgs, const char (*prev_names)[48], int prev_cnt,
    const int32_t* cur_uids,  const uint8_t* cur_rgs, int cur_cnt,
    int* io_coach_trust, bool* io_conflict_pending,
    char* out_player_name, size_t out_name_cap) {
    if (out_player_name && out_name_cap > 0) out_player_name[0] = '\0';
    if (!prev_uids || !prev_cas || !prev_rgs || !cur_uids || !cur_rgs) return 0;
    if (prev_cnt < 12 || cur_cnt < 1) return 0;

    // Compute 11th-highest CA threshold in previous squad
    int16_t sorted_ca[64] = {};
    int n_p = (prev_cnt > 64) ? 64 : prev_cnt;
    for (int i = 0; i < n_p; ++i) sorted_ca[i] = prev_cas[i];
    for (int i = 0; i < n_p; ++i) {
        for (int j = i + 1; j < n_p; ++j) {
            if (sorted_ca[j] > sorted_ca[i]) { int16_t t = sorted_ca[i]; sorted_ca[i] = sorted_ca[j]; sorted_ca[j] = t; }
        }
    }
    int16_t top11_ca = sorted_ca[10];
    if (top11_ca < 20) return 0;

    // Collect newly arrived role groups
    bool new_role_arrived[6] = {};
    for (int ci = 0; ci < cur_cnt; ++ci) {
        bool was_in_prev = false;
        for (int pi = 0; pi < n_p; ++pi) {
            if (prev_uids[pi] == cur_uids[ci]) { was_in_prev = true; break; }
        }
        if (!was_in_prev && cur_rgs[ci] < 6u) new_role_arrived[cur_rgs[ci]] = true;
    }

    int conflicts = 0;
    for (int pi = 0; pi < n_p; ++pi) {
        if (prev_uids[pi] <= 0 || prev_cas[pi] < top11_ca) continue;
        bool still_here = false;
        for (int ci = 0; ci < cur_cnt; ++ci) {
            if (cur_uids[ci] == prev_uids[pi]) { still_here = true; break; }
        }
        if (still_here) continue;
        uint8_t rg = prev_rgs[pi];
        if (rg < 6u && new_role_arrived[rg]) continue; // Replaced cleanly!

        ++conflicts;
        if (conflicts == 1 && out_player_name && out_name_cap > 0 && prev_names) {
            dof_utf8_copy_safe(out_player_name, out_name_cap, prev_names[pi]);
        }
        if (io_coach_trust) *io_coach_trust = dof_clamp_0_100(*io_coach_trust - 6);
        if (io_conflict_pending) *io_conflict_pending = true;
        break; // Cap penalty to 1 conflict per sync tick to avoid double-hits
    }
    return conflicts;
}

// Upgrade 2.3: End-of-Season Verdict & DoF Grade (S / A / B / C / F) on June 1!
// Evaluates 4 objective metrics (Points/PPG, Net Balance vs ClubProfile, Deal Grader avg, Project Minutes),
// updates Hall of Fame (`dof_career.json`), and calculates clamped next-window Transfer Budget Bonus (+12% S / +8% A).
static inline DofSeasonReview dof_evaluate_season_grade_pure(
    int16_t season_year, uint8_t club_profile, const char* club_name,
    int matches_played, int points_earned, float squad_avg_age,
    int64_t season_buys_gbp, int64_t season_sales_gbp,
    const DofTransferRecord* transfers, int transfer_count,
    const DofProjectPlayer projects[DOF_MAX_PROJECTS],
    int32_t cur_rem_tb_gbp, int32_t cur_season_tb_gbp,
    DofCareerHallOfFame* io_hof) {
    DofSeasonReview rev{};
    rev.valid       = true;
    rev.season_year = season_year;

    // Metric 1: Sporting / Table performance (0..35 pts)
    float ppg = (matches_played > 0) ? (static_cast<float>(points_earned) / static_cast<float>(matches_played)) : 1.35f;
    int m1 = (ppg >= 2.15f) ? 35 : (ppg >= 1.80f) ? 28 : (ppg >= 1.45f) ? 21 : (ppg >= 1.15f) ? 13 : 5;

    // Metric 2: Net Transfer Balance vs ClubProfile (0..25 pts)
    int64_t net_spend = season_buys_gbp - season_sales_gbp; // <= 0 is net profit
    int m2 = 15;
    if (club_profile == DOF_PROFILE_SELLING_CLUB) {
        m2 = (net_spend <= -5000000LL) ? 25 : (net_spend <= 0LL) ? 20 : (net_spend <= 5000000LL) ? 10 : 2;
    } else if (club_profile == DOF_PROFILE_YOUTH_PROJECT) {
        m2 = (squad_avg_age <= 23.5f) ? 25 : (squad_avg_age <= 24.5f) ? 19 : (squad_avg_age <= 25.5f) ? 11 : 4;
    } else {
        m2 = (net_spend <= 0LL) ? 24 : (net_spend <= 15000000LL) ? 19 : (net_spend <= 35000000LL) ? 12 : 5;
    }

    // Metric 3: Deal Grader Average (0..20 pts)
    int m3 = 13;
    int s_deals = 0;
    if (transfers && transfer_count > 0) {
        int sum_g = 0;
        for (int i = 0; i < transfer_count; ++i) {
            switch (transfers[i].grade) {
                case DOF_GRADE_S: sum_g += 20; ++s_deals; break;
                case DOF_GRADE_A: sum_g += 16; break;
                case DOF_GRADE_B: sum_g += 12; break;
                case DOF_GRADE_C: sum_g += 7;  break;
                default:          sum_g += 1;  break;
            }
        }
        m3 = sum_g / transfer_count;
    }

    // Metric 4: Project Player Minutes (0..20 pts)
    int m4 = 10;
    int proj_act = 0, proj_mins = 0;
    if (projects) {
        for (int i = 0; i < DOF_MAX_PROJECTS; ++i) {
            if (projects[i].active) { ++proj_act; proj_mins += projects[i].minutes_played; }
        }
    }
    if (proj_act > 0) {
        m4 = (proj_mins >= 1800) ? 20 : (proj_mins >= 1000) ? 15 : (proj_mins >= 450) ? 10 : (proj_mins > 0) ? 6 : 2;
    }

    int score = dof_clamp_0_100(m1 + m2 + m3 + m4);
    rev.score_0_100 = score;
    if      (score >= 85) { rev.grade_char = 'S'; rev.budget_bonus_pct = 12; }
    else if (score >= 72) { rev.grade_char = 'A'; rev.budget_bonus_pct = 8;  }
    else if (score >= 56) { rev.grade_char = 'B'; rev.budget_bonus_pct = 0;  }
    else if (score >= 40) { rev.grade_char = 'C'; rev.budget_bonus_pct = 0;  }
    else                  { rev.grade_char = 'F'; rev.budget_bonus_pct = 0;  }

    // Clamped Next-Window Transfer Budget Bonus (+12% S, +8% A, capped strictly <= 15M internal GBP!)
    if (rev.budget_bonus_pct > 0) {
        int64_t base_tb = (cur_season_tb_gbp > cur_rem_tb_gbp) ? cur_season_tb_gbp : cur_rem_tb_gbp;
        if (base_tb < 250000LL) base_tb = 250000LL;
        int64_t bonus = (base_tb * static_cast<int64_t>(rev.budget_bonus_pct)) / 100LL;
        if (bonus < 0) bonus = 0;
        if (bonus > 15000000LL) bonus = 15000000LL;
        rev.budget_bonus_gbp = static_cast<int32_t>(bonus);
    }

    if (io_hof) {
        io_hof->seasons_completed++;
        if (io_hof->clubs_managed <= 0) io_hof->clubs_managed = 1;
        io_hof->total_net_profit_gbp += (season_sales_gbp - season_buys_gbp);
        io_hof->s_grade_signings     += s_deals;
        io_hof->last_season_grade     = rev.grade_char;
        float gpts = (rev.grade_char == 'S') ? 4.0f : (rev.grade_char == 'A') ? 3.0f
                   : (rev.grade_char == 'B') ? 2.0f : (rev.grade_char == 'C') ? 1.0f : 0.0f;
        io_hof->career_avg_grade_pts = (io_hof->seasons_completed <= 1)
            ? gpts
            : ((io_hof->career_avg_grade_pts * static_cast<float>(io_hof->seasons_completed - 1) + gpts) /
               static_cast<float>(io_hof->seasons_completed));
        if (club_name && club_name[0] && (!io_hof->best_club[0] || rev.grade_char == 'S' || rev.grade_char == 'A')) {
            dof_utf8_copy_safe(io_hof->best_club, sizeof(io_hof->best_club), club_name);
        }
    }

    snprintf(rev.summary_ru, sizeof(rev.summary_ru),
             "Итоги сезона %d: Оценка %c (%d/100) | Очков/игру %.2f | Проекты %d' | Бонус бюджета +%d%%",
             static_cast<int>(season_year), rev.grade_char, score, ppg, proj_mins, rev.budget_bonus_pct);
    dof_utf8_truncate_ellipsis(rev.summary_ru, sizeof(rev.summary_ru) - 1u);
    snprintf(rev.summary_en, sizeof(rev.summary_en),
             "Season %d Review: Grade %c (%d/100) | PPG %.2f | Projects %d' | Budget Bonus +%d%%",
             static_cast<int>(season_year), rev.grade_char, score, ppg, proj_mins, rev.budget_bonus_pct);
    dof_utf8_truncate_ellipsis(rev.summary_en, sizeof(rev.summary_en) - 1u);
    return rev;
}

// Upgrade 2.4: Real Native "Щит спортдира" — protects FM 2006 native Board Confidence ([TEAM+0xF0]+0x24, 0..10000)
// from falling below safe floor 4200 (Level 3 Acceptable; sacking threshold <= 3000) during 6-match rebuild!
static inline bool dof_apply_native_board_shield_pure(int board_shield_matches, int16_t* io_native_board_conf_10k) {
    if (!io_native_board_conf_10k || board_shield_matches <= 0) return false;
    if (*io_native_board_conf_10k < DOF_NATIVE_BOARD_SHIELD_FLOOR) {
        *io_native_board_conf_10k = DOF_NATIVE_BOARD_SHIELD_FLOOR;
        return true;
    }
    return false;
}

struct DofBosmanInput {
    int32_t person_uid;
    char    name[64];
    uint8_t age;
    uint8_t role_group;
    char    pos_tag[16];
    int32_t weekly_wage_gbp;
    int16_t expiry_year;
    int16_t expiry_day;
    int16_t ca_est;
    int16_t rep_world;
    void*   person_sub_ptr;
};

static inline int dof_filter_bosman_radar_pure(const DofBosmanInput* pool, int pool_cnt,
                                               int32_t cur_abs_day, int32_t max_weekly_wage_gbp,
                                               int16_t club_rep,
                                               const DofWishlistItem* wishlist, int wl_cnt,
                                               DofBosmanTarget* out_targets, int max_out,
                                               bool allow_small_club_fallback = true) {
    if (!pool || pool_cnt <= 0 || !out_targets || max_out <= 0) return 0;
    int out_n = 0;
    int scores[DOF_MAX_BOSMAN] = {};
    if (max_out > DOF_MAX_BOSMAN) max_out = DOF_MAX_BOSMAN;

    auto run_pass = [&](int32_t eff_max_wage, int16_t eff_rep_slack, int16_t eff_min_ca) {
        for (int i = 0; i < pool_cnt; ++i) {
            const auto& p = pool[i];
            int32_t exp_abs = static_cast<int32_t>(p.expiry_year) * 365 + static_cast<int32_t>(p.expiry_day);
            int32_t days_left = exp_abs - cur_abs_day;
            if (days_left < 0 || days_left > 185) continue;
            if (p.ca_est < eff_min_ca) continue;
            if (eff_max_wage > 0 && p.weekly_wage_gbp > eff_max_wage) continue;
            if (club_rep > 0 && p.rep_world > club_rep + eff_rep_slack) continue;

            // Skip duplicates already added in Pass 1
            bool dup = false;
            for (int d = 0; d < out_n; ++d) {
                if (out_targets[d].person_uid == p.person_uid) { dup = true; break; }
            }
            if (dup) continue;

            bool wl_hit = false;
            for (int w = 0; w < wl_cnt; ++w) {
                if (wishlist[w].active && !wishlist[w].fulfilled && wishlist[w].role_group == p.role_group) {
                    wl_hit = true;
                    break;
                }
            }
            int sc = static_cast<int>(p.ca_est) * 3 + (wl_hit ? 140 : 0) - static_cast<int>(p.age) * 2;
            int ins = -1;
            if (out_n < max_out) {
                ins = out_n++;
            } else {
                int worst = 0;
                for (int k = 1; k < out_n; ++k) if (scores[k] < scores[worst]) worst = k;
                if (sc > scores[worst]) ins = worst;
            }
            if (ins >= 0) {
                scores[ins] = sc;
                auto& t = out_targets[ins];
                memset(&t, 0, sizeof(t));
                t.person_uid       = p.person_uid;
                snprintf(t.name, sizeof(t.name), "%s", p.name);
                t.age              = p.age;
                t.role_group       = p.role_group;
                snprintf(t.pos_tag, sizeof(t.pos_tag), "%s", p.pos_tag);
                t.weekly_wage_gbp  = p.weekly_wage_gbp;
                t.expiry_year      = p.expiry_year;
                t.expiry_day       = p.expiry_day;
                t.days_left        = static_cast<int16_t>(days_left);
                t.ca_est           = p.ca_est;
                t.matches_wishlist = wl_hit;
                t.person_sub_ptr   = p.person_sub_ptr;
            }
        }
    };

    // Pass 1: Club-tier calibrated strict pass (hard-caps weekly wage at max_weekly_wage_gbp = <=15% wage_budget!)
    int16_t min_ca_p1 = (club_rep > 0 && club_rep < 2500) ? 55 : ((club_rep > 0 && club_rep < 4500) ? 72 : 1);
    run_pass(max_weekly_wage_gbp, 2200, min_ca_p1);

    // Pass 2: Small-club soft fallback (club_rep < 4500) relaxes CA & rep ONLY — NEVER breaches the 15% wage cap!
    if (allow_small_club_fallback && out_n < 5 && club_rep > 0 && club_rep < 4500) {
        run_pass(max_weekly_wage_gbp, 4500, 1);
    }

    for (int i = 0; i < out_n; ++i) {
        for (int j = i + 1; j < out_n; ++j) {
            if (scores[j] > scores[i]) {
                int ts = scores[i]; scores[i] = scores[j]; scores[j] = ts;
                DofBosmanTarget tt = out_targets[i]; out_targets[i] = out_targets[j]; out_targets[j] = tt;
            }
        }
    }
    return out_n;
}

static inline InstantResultPlan dof_choose_plan_from_coach(const DofHeadCoachInfo& hc, uint8_t club_profile) {
    if (club_profile == DOF_PROFILE_YOUTH_PROJECT || hc.working_youngsters >= 15u || hc.use_of_subs >= 15u) {
        return IR_PLAN_ROTATE;
    }
    if (hc.attacking >= 13u || hc.pressing >= 14u) return IR_PLAN_WIN;
    if (hc.attacking <= 9u) return IR_PLAN_DEFEND;
    return IR_PLAN_WIN;
}

// -----------------------------------------------------------------------------
// 1B. Pure Display-Only Role Mapper + L3 Negative Detector (NEVER mutates raw job_role!)
// -----------------------------------------------------------------------------
enum DofRoleSubject : uint8_t {
    DOF_SUBJ_OTHER          = 0,
    DOF_SUBJ_HUMAN_DOF      = 1,
    DOF_SUBJ_CLUB_ASSISTANT = 2,
    DOF_SUBJ_HUMAN_OWNER    = 3,
};

static inline uint8_t dof_map_display_job_byte_pure(bool dof_active, DofRoleSubject subj, uint8_t raw_job) {
    if (!dof_active) return raw_job;
    if (subj == DOF_SUBJ_HUMAN_OWNER)    return DOF_DISPLAY_SENTINEL_OWNER;
    if (subj == DOF_SUBJ_HUMAN_DOF)      return DOF_DISPLAY_SENTINEL_DOF;
    if (subj == DOF_SUBJ_CLUB_ASSISTANT) return DOF_DISPLAY_SENTINEL_HC;
    return raw_job;
}

static inline const wchar_t* dof_format_display_role_wstr_pure(bool dof_active, uint8_t job_byte,
                                                               bool is_ru, bool short_flag) {
    if (!dof_active) return nullptr;
    if (job_byte == DOF_DISPLAY_SENTINEL_OWNER) {
        if (is_ru) return short_flag ? L"Президент" : L"Президент клуба";
        return short_flag ? L"Owner" : L"Club Owner";
    }
    if (job_byte == DOF_DISPLAY_SENTINEL_DOF) {
        if (is_ru) return short_flag ? L"Спортдир" : L"Спортивный директор";
        return short_flag ? L"Dir. of Football" : L"Director of Football";
    }
    if (job_byte == DOF_DISPLAY_SENTINEL_HC) {
        if (is_ru) return short_flag ? L"Гл. тренер" : L"Главный тренер";
        return L"Head Coach";
    }
    return nullptr;
}

// L3 Negative Detector: catches ANY mutation of the raw internal job_role byte on HUMAN_NON_PLAYER or CONTRACT!
static inline bool dof_detect_raw_job_role_mutation(uint8_t raw_before, uint8_t raw_after) {
    return (raw_before != raw_after);
}

// -----------------------------------------------------------------------------
// 2. Match Lifecycle Invariant & L3 Negative Detector (NEVER stuck on holiday!)
// -----------------------------------------------------------------------------
static inline int dof_get_project_player_boost_live(int32_t person_uid, uint8_t condition_pct, bool injured, bool sent_off) {
    if (!g_dof_cfg.active) return 0;
    return dof_project_player_priority_boost_pure(person_uid, condition_pct, injured, sent_off, g_dof_state.projects);
}

static inline bool dof_is_active() { return g_dof_cfg.active; }
static inline bool dof_is_hub_open() { return g_dof_cfg.active && g_dof_rt.hub_open.load(std::memory_order_acquire); }
static inline bool dof_is_watch_box_active() {
    return g_dof_cfg.active && (g_dof_rt.match_mode.load(std::memory_order_acquire) == DOF_MATCH_WATCH_BOX);
}
static inline bool dof_is_tactics_locked() {
    return g_dof_cfg.active && g_dof_rt.tactics_locked.load(std::memory_order_acquire);
}
static inline bool dof_detect_stuck_holiday_flag(bool holiday_flag) {
    return holiday_flag;
}
static inline void dof_close_hub_from_outside_click() {
    if (g_dof_rt.hub_open.exchange(false, std::memory_order_acq_rel)) {
        g_dof_rt.sack_confirm_until_ms = 0u;
        dof_sync_standalone_ui(true);
    }
}

static inline int dof_get_hc_use_of_subs_live() {
    if (!g_dof_cfg.active || !g_dof_state.coach.present) return 0;
    return static_cast<int>(dof_clamp_attr_1_20(g_dof_state.coach.use_of_subs));
}

static inline void dof_begin_match_mode(DofMatchMode mode) {
    if (!g_dof_cfg.active) return;
    g_dof_rt.match_mode.store(static_cast<uint8_t>(mode), std::memory_order_release);
    g_dof_rt.tactics_locked.store(mode == DOF_MATCH_WATCH_BOX, std::memory_order_release);
    g_dof_rt.holiday_guard_flag.store(false, std::memory_order_release);
    g_dof_ai_sub_in_progress.store(false, std::memory_order_release);
    g_dof_rt.box_ht_done  = false;
    g_dof_rt.box_w1_done  = false;
    g_dof_rt.box_w2_done  = false;
    g_dof_rt.box_w3_done  = false;
    g_dof_rt.box_et_done  = false;
    g_dof_rt.box_last_min = -1;
    g_dof_rt.box_subs_made = 0;
    g_dof_rt.active_match_fx_ptr     = nullptr;
    g_dof_rt.live_match_max_min_seen = 0;
    if (mode == DOF_MATCH_WATCH_BOX) {
        // Ensure Watch from Box gets clean HT/W1/W2/W3/ET autosub checkpoints via instant_result_mod.h!
        g_ir_rt.autosub_ht_done = false;
        g_ir_rt.autosub_w1_done = false;
        g_ir_rt.autosub_w2_done = false;
        g_ir_rt.autosub_w3_done = false;
        g_ir_rt.autosub_et_done = false;
        g_ir_rt.autosub_last_min_checked  = -1;
        g_ir_rt.autosub_last_commit_slice = -1000;
        g_ir_rt.autosub_diag_logged_mask  = 0;
        g_ir_rt.autosubs_made.store(0u, std::memory_order_relaxed);
    }
    if (g_dof_cfg.log_events) {
        log_newgame_diag("DOF_MATCH_START: mode=%s coach=%s(%d) use_of_subs=%u tactics_locked=%d holiday=0",
                         (mode == DOF_MATCH_WATCH_BOX) ? "WatchFromBox" : "InstantHC",
                         g_dof_state.coach.present ? g_dof_state.coach.name : "CARETAKER",
                         g_dof_state.coach.present ? 1 : 0,
                         static_cast<unsigned>(g_dof_state.coach.use_of_subs),
                         (mode == DOF_MATCH_WATCH_BOX) ? 1 : 0);
    }
}

struct DofMatchProjExtractCtx {
    const void* fx;
    int         side;
    int32_t     played_uids[23];
    int         played_mins[23];
    int         n_played;
    int32_t     fit_uids[23];
    int         n_fit;
};

static void __cdecl dof_extract_match_proj_mins_inner(void* raw) {
    auto* c = reinterpret_cast<DofMatchProjExtractCtx*>(raw);
    c->n_played = 0;
    c->n_fit    = 0;
    if (!dof_is_heap_ptr(c->fx) || c->side < 0 || c->side > 1) return;
    const uint8_t* fx = reinterpret_cast<const uint8_t*>(c->fx);
    const uint8_t* ts = fx + (c->side == 0 ? 0xB80u : 0xC70u);
    int npl = static_cast<int>(ts[0x0Cu]);
    if (npl < 11) return;
    if (npl > 23) npl = 23;
    const uint8_t* mps_arr = *reinterpret_cast<const uint8_t* const*>(ts + 0xCCu);
    if (!dof_is_heap_ptr(mps_arr)) return;

    int match_end_min = static_cast<int>(*reinterpret_cast<const int16_t*>(fx + 0x82u));
    if (match_end_min < 85 || match_end_min > 130) match_end_min = 90;

    // Path 0: If ir_try_live_autosubs_inner didn't cache real person_uids yet (e.g. 0-sub WatchFromBox),
    //         populate directly from MATCH_CONTROLLER's MATCH_TACTICS via VA_IR_TACT_GET_PERSON (0x006243B0)!
    if (g_ir_rt.last_squad_npl < 11 && dof_is_heap_ptr(g_ir_rt.active_mc)) {
        const uint8_t* mcb = reinterpret_cast<const uint8_t*>(g_ir_rt.active_mc);
        void* tb = *reinterpret_cast<void* const*>(mcb + (c->side == 0 ? 0x304Cu : 0x3050u));
        if (dof_is_heap_ptr(tb)) {
            const uint8_t* tbb = reinterpret_cast<const uint8_t*>(tb);
            using GetPersonFn = void* (__thiscall*)(void*, uint8_t);
            g_ir_rt.last_squad_npl = npl;
            for (int sl = 0; sl < npl; ++sl) {
                int32_t db_id = *reinterpret_cast<const int32_t*>(tbb + 0x60u + static_cast<size_t>(sl) * 4u);
                void* person  = reinterpret_cast<GetPersonFn>(VA_IR_TACT_GET_PERSON)(tb, static_cast<uint8_t>(sl));
                g_ir_rt.last_squad_pids[sl] = ir_person_to_uid_veh(person, db_id);
            }
        }
    }

    // Path 1: Authoritative MATCH_FIXTURE mps_arr + cached real person_uid[0..22] (works in Instant HC & Watch Box!)
    if (g_ir_rt.last_squad_npl >= 11) {
        int lim = (g_ir_rt.last_squad_npl < npl) ? g_ir_rt.last_squad_npl : npl;
        for (int sl = 0; sl < lim; ++sl) {
            int32_t pid = g_ir_rt.last_squad_pids[sl];
            if (pid <= 0) continue;
            const uint8_t* mps = mps_arr + static_cast<size_t>(sl) * 0x50u;
            uint8_t sub_off = mps[0x22u];
            uint8_t sub_on  = mps[0x25u];
            uint8_t injured = mps[0x1Eu];
            int mins = 0;
            if (sl < 11) {
                mins = (sub_off > 0u && sub_off < match_end_min) ? static_cast<int>(sub_off) : match_end_min;
            } else if (sub_on > 0u && sub_on < match_end_min) {
                int end_m = (sub_off > sub_on && sub_off < match_end_min) ? static_cast<int>(sub_off) : match_end_min;
                mins = end_m - static_cast<int>(sub_on);
                if (mins < 1) mins = 1;
            }
            if (mins > 0 && c->n_played < 23) {
                c->played_uids[c->n_played] = pid;
                c->played_mins[c->n_played] = mins;
                c->n_played++;
            }
            if (injured == 0u && c->n_fit < 23) {
                c->fit_uids[c->n_fit++] = pid;
            }
        }
    }

    // Path 2: MatchAnalytics person_id-keyed live tracking fallback (pos_samples @ 2 Hz)
    if (c->n_played == 0) {
        for (int i = 0; i < g_ana.player_count && i < 64; ++i) {
            if (!g_ana.players[i].used || g_ana.players[i].team_side != c->side) continue;
            int32_t pid = g_ana.players[i].person_id;
            if (pid <= 0) continue;
            int mins = static_cast<int>(g_ana.players[i].pos_samples / 120u);
            if (mins == 0 && (g_ana.players[i].on_pitch_now || g_ana.players[i].touches > 0u)) mins = 15;
            if (mins > match_end_min) mins = match_end_min;
            if (mins > 0 && c->n_played < 23) {
                c->played_uids[c->n_played] = pid;
                c->played_mins[c->n_played] = mins;
                c->n_played++;
            }
            if (c->n_fit < 23) c->fit_uids[c->n_fit++] = pid;
        }
    }
}

// Pure Post-Match DoF state updater (Project minutes/ignore streak, Board Shield, Post-Match Digest & Journal!)
static inline void dof_finalize_match_state_pure(DofSaveState& st,
                                                 int user_goals, int opp_goals, float user_xg,
                                                 int hc_subs_made,
                                                 const int32_t* played_uids, const int* played_mins, int n_played,
                                                 const int32_t* fit_uids, int n_fit,
                                                 bool is_official = true,
                                                 bool is_ru = false) {
    int b0 = st.board_pressure;
    int c0 = st.coach_trust;
    int d0 = st.dressing_room;

    st.matches_played++;
    char res_c = 'D';
    if (user_goals > opp_goals) {
        res_c = 'W';
        st.points_earned += 3;
        st.win_streak++;
        st.winless_streak = 0;
        st.board_pressure = dof_clamp_0_100(st.board_pressure + 2);
        st.dressing_room  = dof_clamp_0_100(st.dressing_room + 2);
    } else if (user_goals < opp_goals) {
        res_c = 'L';
        st.winless_streak++;
        st.win_streak = 0;
        // Board Shield ("Щит спортдира"): softens negative board pressure hit from -3 to -1 during rebuild!
        int b_hit = (st.board_shield_matches > 0) ? -1 : -3;
        st.board_pressure = dof_clamp_0_100(st.board_pressure + b_hit);
        st.dressing_room  = dof_clamp_0_100(st.dressing_room - 2);
    } else {
        st.points_earned += 1;
        st.winless_streak++;
        st.win_streak = 0;
    }
    if (is_official && st.board_shield_matches > 0) st.board_shield_matches--;

    if (st.form_len < DOF_MAX_FORM_HIST) {
        st.form_last10[st.form_len++] = res_c;
    } else {
        memmove(st.form_last10, st.form_last10 + 1, DOF_MAX_FORM_HIST - 1);
        st.form_last10[DOF_MAX_FORM_HIST - 1] = res_c;
    }
    st.form_last10[st.form_len] = '\0';
    st.goals_for_10 = st.goals_for_10 * 0.85f + static_cast<float>(user_goals);
    st.xg_for_10    = st.xg_for_10 * 0.85f + ((user_xg > 0.0f) ? user_xg : static_cast<float>(user_goals));

    if (st.coach.warn_matches_left > 0) {
        st.coach.warn_matches_left--;
        if (st.coach.warn_matches_left == 0 && res_c == 'W') {
            st.coach_trust = dof_clamp_0_100(st.coach_trust + 6);
        }
    }

    // Real Project Player minutes & ignore streak (3+ ignored while fit >=80% lowers coach_trust!)
    int proj_mins[DOF_MAX_PROJECTS] = { 0, 0 };
    int proj_trust_delta = 0;
    dof_record_project_player_match_pure(st.projects, played_uids, played_mins, n_played,
                                         fit_uids, n_fit, proj_mins, &proj_trust_delta);
    if (proj_trust_delta != 0) {
        st.coach_trust = dof_clamp_0_100(st.coach_trust + proj_trust_delta);
    }

    // Build Post-Match DoF Digest for Tab 1 AND append a compact entry into Decision & Match Journal!
    auto& dg = st.last_digest;
    memset(&dg, 0, sizeof(dg));
    dg.valid          = true;
    dg.user_goals     = user_goals;
    dg.opp_goals      = opp_goals;
    dg.hc_subs_made   = (hc_subs_made > 0) ? hc_subs_made : 0;
    dg.proj_mins[0]   = proj_mins[0];
    dg.proj_mins[1]   = proj_mins[1];
    dg.delta_board    = st.board_pressure - b0;
    dg.delta_coach    = st.coach_trust - c0;
    dg.delta_dressing = st.dressing_room - d0;

    snprintf(dg.summary_ru, sizeof(dg.summary_ru),
             "Последний матч: %d-%d | Замен ГТ: %d | Проекты: %d', %d' | Доверие: Совет %+d / ГТ %+d / Раздев. %+d",
             dg.user_goals, dg.opp_goals, dg.hc_subs_made,
             dg.proj_mins[0], dg.proj_mins[1],
             dg.delta_board, dg.delta_coach, dg.delta_dressing);
    dof_utf8_truncate_ellipsis(dg.summary_ru, sizeof(dg.summary_ru) - 1u);
    snprintf(dg.summary_en, sizeof(dg.summary_en),
             "Last Match: %d-%d | HC Subs: %d | Projects: %d', %d' | Trust: Board %+d / HC %+d / Squad %+d",
             dg.user_goals, dg.opp_goals, dg.hc_subs_made,
             dg.proj_mins[0], dg.proj_mins[1],
             dg.delta_board, dg.delta_coach, dg.delta_dressing);
    dof_utf8_truncate_ellipsis(dg.summary_en, sizeof(dg.summary_en) - 1u);

    // Append compact Post-Match Digest entry to Tab 1 Journal!
    if (st.journal_count >= DOF_MAX_JOURNAL) {
        memmove(st.journal, st.journal + 1, sizeof(DofJournalEntry) * (DOF_MAX_JOURNAL - 1));
        st.journal_count = DOF_MAX_JOURNAL - 1;
    }
    auto& je = st.journal[st.journal_count++];
    memset(&je, 0, sizeof(je));
    snprintf(je.event_id, sizeof(je.event_id), "match_ft_%d", st.matches_played);
    char lbl_buf[128], out_buf[220];
    if (is_ru) {
        snprintf(lbl_buf, sizeof(lbl_buf), "Матч #%d (%c %d-%d)", st.matches_played, res_c, dg.user_goals, dg.opp_goals);
        snprintf(out_buf, sizeof(out_buf), "Замен ГТ: %d | Проекты: %d'/%d' | Щит: %d | Совет %+d / ГТ %+d",
                 dg.hc_subs_made, dg.proj_mins[0], dg.proj_mins[1], st.board_shield_matches,
                 dg.delta_board, dg.delta_coach);
    } else {
        snprintf(lbl_buf, sizeof(lbl_buf), "Match #%d (%c %d-%d)", st.matches_played, res_c, dg.user_goals, dg.opp_goals);
        snprintf(out_buf, sizeof(out_buf), "HC Subs: %d | Projects: %d'/%d' | Shield: %d | Board %+d / HC %+d",
                 dg.hc_subs_made, dg.proj_mins[0], dg.proj_mins[1], st.board_shield_matches,
                 dg.delta_board, dg.delta_coach);
    }
    dof_utf8_copy_safe(je.choice_label, sizeof(je.choice_label), lbl_buf);
    dof_utf8_copy_safe(je.outcome_line, sizeof(je.outcome_line), out_buf);
}

// Single Idempotent Match FT Commit Gate (shared across Watch from Box, Instant Result HC, match exit & Test 105!)
static inline bool dof_commit_match_ft_once_pure(DofSaveState& st,
                                                 uint32_t match_id,
                                                 int user_goals, int opp_goals, float user_xg,
                                                 int hc_subs_made, bool is_official,
                                                 const int32_t* played_uids, const int* played_mins, int n_played,
                                                 const int32_t* fit_uids, int n_fit,
                                                 bool is_ru = false) {
    if (user_goals < 0 || opp_goals < 0) return false;
    if (match_id != 0u && st.last_committed_match_id == match_id) return false; // Idempotent: ignore duplicate commit!
    if (match_id != 0u) st.last_committed_match_id = match_id;
    dof_finalize_match_state_pure(st, user_goals, opp_goals, user_xg, hc_subs_made,
                                  played_uids, played_mins, n_played, fit_uids, n_fit, is_official, is_ru);
    return true;
}

// Authoritative MATCH_FIXTURE -> FIXTURE (+0x08, vt 0x010A1854) score & minute reader (works even when 2D skips rendering!)
struct DofFixtureScoreQuery {
    const void* fx;
    int         side;
    bool        ok;
    int         user_goals;
    int         opp_goals;
    int         match_min;
    bool        is_official;
    uint32_t    match_id;
};

static void __cdecl dof_read_fixture_score_inner(void* raw) {
    auto* q = reinterpret_cast<DofFixtureScoreQuery*>(raw);
    q->ok = false; q->user_goals = -1; q->opp_goals = -1; q->match_min = 0; q->is_official = true; q->match_id = 0u;
    if (!dof_is_heap_ptr(q->fx)) return;
    const uint8_t* fx = reinterpret_cast<const uint8_t*>(q->fx);
    const uint8_t* fcore = *reinterpret_cast<const uint8_t* const*>(fx + 0x08u);
    if (!dof_is_heap_ptr(fcore)) return;
    if (*reinterpret_cast<const uintptr_t*>(fcore) != 0x010A1854u) return;

    int8_t sh = *reinterpret_cast<const int8_t*>(fcore + 0x88u);
    int8_t sa = *reinterpret_cast<const int8_t*>(fcore + 0x8Eu);
    if (sh < 0 || sh > 40 || sa < 0 || sa > 40) return;

    int16_t mmin = *reinterpret_cast<const int16_t*>(fx + 0x82u);
    q->user_goals  = (q->side == 1) ? static_cast<int>(sa) : static_cast<int>(sh);
    q->opp_goals   = (q->side == 1) ? static_cast<int>(sh) : static_cast<int>(sa);
    q->match_min   = (mmin >= 0 && mmin <= 140) ? static_cast<int>(mmin) : 0;
    q->is_official = !mr_is_friendly_match_live(fx, nullptr, nullptr);
    q->match_id    = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(fcore));
    q->ok          = true;
}

static bool dof_read_fixture_score_safe(const void* fx_ptr, int user_side, int* out_ug, int* out_og,
                                        int* out_min, bool* out_official, uint32_t* out_match_id) {
    DofFixtureScoreQuery q{};
    q.fx = fx_ptr; q.side = (user_side == 1) ? 1 : 0;
    if (!run_guarded_call(&dof_read_fixture_score_inner, &q) || !q.ok) return false;
    if (out_ug)       *out_ug       = q.user_goals;
    if (out_og)       *out_og       = q.opp_goals;
    if (out_min)      *out_min      = q.match_min;
    if (out_official) *out_official = q.is_official;
    if (out_match_id) *out_match_id = q.match_id;
    return true;
}

static inline void dof_end_match_rollback(const char* reason, int user_goals, int opp_goals, float user_xg,
                                          int subs_made_override, const void* fx_ptr, int user_side) {
    uint8_t prev = g_dof_rt.match_mode.exchange(DOF_MATCH_NONE, std::memory_order_acq_rel);
    g_dof_rt.tactics_locked.store(false, std::memory_order_release);
    g_dof_rt.holiday_guard_flag.store(false, std::memory_order_release);
    g_dof_ai_sub_in_progress.store(false, std::memory_order_release);
    g_dof_rt.box_ht_done = g_dof_rt.box_w1_done = g_dof_rt.box_w2_done = g_dof_rt.box_w3_done = g_dof_rt.box_et_done = false;
    g_dof_rt.autopick_done_for_panel = false;
    g_dof_rt.autopick_panel_ptr      = nullptr;

    const void* eff_fx = fx_ptr ? fx_ptr : (g_dof_rt.active_match_fx_ptr ? g_dof_rt.active_match_fx_ptr : g_ir_rt.last_fx_ptr);
    int max_min_seen = g_dof_rt.live_match_max_min_seen;
    bool has_pending_commit = (prev != DOF_MATCH_NONE) || (eff_fx != nullptr && max_min_seen >= 75);
    g_dof_rt.active_match_fx_ptr     = nullptr;
    g_dof_rt.live_match_max_min_seen = 0;
    if (!has_pending_commit) return;
    g_dof_rt.rollbacks_count++;

    int subs_made = g_dof_rt.box_subs_made;
    if (subs_made_override > subs_made) subs_made = subs_made_override;
    int ir_sm = static_cast<int>(g_ir_rt.autosubs_made.load(std::memory_order_relaxed));
    if (ir_sm > subs_made) subs_made = ir_sm;

    // Authoritatively read score, played minutes, official flag & match_id directly from MATCH_FIXTURE!
    int eff_ug = user_goals, eff_og = opp_goals, fx_min = 0;
    bool is_official = true;
    uint32_t match_id = 0u;
    bool got_fx = false;
    if (eff_fx && user_goals >= 0) {
        got_fx = dof_read_fixture_score_safe(eff_fx, user_side, &eff_ug, &eff_og, &fx_min, &is_official, &match_id);
    }

    // Reject abort/clear calls AND spurious pre-kickoff / penalty-shootout / leftover dummy st==5 ticks
    bool is_abort = (reason && (strstr(reason, "database_clear") != nullptr ||
                                strstr(reason, "abort") != nullptr ||
                                strstr(reason, "user_esc") != nullptr));
    bool live_time_ok = (eff_fx == nullptr)
        ? true
        : (max_min_seen >= 70 || (reason && strstr(reason, "batch") != nullptr && (!got_fx || fx_min >= 80)));
    bool is_real_ft = !is_abort &&
                      (user_goals >= 0 && opp_goals >= 0) &&
                      live_time_ok &&
                      (!got_fx || fx_min >= 80 || max_min_seen >= 70);

    DofMatchProjExtractCtx pex{};
    pex.fx   = eff_fx;
    pex.side = (user_side == 1) ? 1 : 0;
    if (eff_fx && is_real_ft) {
        run_guarded_call(&dof_extract_match_proj_mins_inner, &pex);
        for (int p = 0; p < DOF_MAX_PROJECTS; ++p) {
            if (!g_dof_state.projects[p].active) continue;
            bool in_fit = false;
            for (int f = 0; f < pex.n_fit; ++f) {
                if (pex.fit_uids[f] == g_dof_state.projects[p].person_uid) { in_fit = true; break; }
            }
            if (!in_fit && pex.n_fit < 23) pex.fit_uids[pex.n_fit++] = g_dof_state.projects[p].person_uid;
        }
    }

    bool committed = false;
    if (is_real_ft) {
        if (match_id == 0u && eff_fx) match_id = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(eff_fx));
        committed = dof_commit_match_ft_once_pure(
            g_dof_state, match_id, eff_ug, eff_og, user_xg, subs_made, is_official,
            pex.played_uids, pex.played_mins, pex.n_played, pex.fit_uids, pex.n_fit, dof_is_ru_active());
        if (committed) {
            dof_apply_native_board_shield_live();
            dof_save_sidecar_state();
            if (g_dof_cfg.log_events) {
                log_newgame_diag("DOF_MATCH_FT_COMMIT: match_id=0x%08X score=%d-%d official=%d shield_rem=%d form_cnt=%d proj_mins=%d,%d",
                                 match_id, eff_ug, eff_og, is_official ? 1 : 0,
                                 g_dof_state.board_shield_matches, g_dof_state.form_len,
                                 g_dof_state.last_digest.proj_mins[0], g_dof_state.last_digest.proj_mins[1]);
            }
        }
    }
    if (g_dof_cfg.log_events) {
        log_newgame_diag("DOF_MATCH_SUBS: mode=%s hc=%s use_of_subs=%u subs_made=%d proj_mins=%d,%d",
                         (prev == DOF_MATCH_WATCH_BOX) ? "box" : "instant_hc",
                         g_dof_state.coach.present ? g_dof_state.coach.name : "CARETAKER",
                         static_cast<unsigned>(g_dof_state.coach.use_of_subs),
                         subs_made,
                         g_dof_state.last_digest.proj_mins[0],
                         g_dof_state.last_digest.proj_mins[1]);
        log_newgame_diag("DOF_MATCH_END: reason=%s prev_mode=%u committed=%d fx_min=%d max_min=%d score=%d-%d xg=%.2f subs=%d shield=%d holiday=0 rollbacks=%u",
                         reason ? reason : "ft", static_cast<unsigned>(prev), committed ? 1 : 0,
                         fx_min, max_min_seen, eff_ug, eff_og, user_xg, subs_made,
                         g_dof_state.board_shield_matches, g_dof_rt.rollbacks_count);
    }
}

// -----------------------------------------------------------------------------
// 3. Atomic Sidecar JSON + Atomic [CareerMode] INI Persistence
// -----------------------------------------------------------------------------
static void dof_json_escape(const char* src, char* dst, size_t dst_sz) {
    if (!dst || dst_sz == 0) return;
    size_t n = 0;
    if (src) {
        for (const char* p = src; *p && n + 2 < dst_sz; ++p) {
            unsigned char uc = static_cast<unsigned char>(*p);
            if (*p == '"' || *p == '\\') { dst[n++] = '\\'; dst[n++] = *p; }
            else if (uc >= 32u) { dst[n++] = *p; }
        }
    }
    dst[n] = '\0';
}

static bool dof_atomic_write_file_w(const wchar_t* dst_path, const char* data, size_t len) {
    if (!dst_path || !dst_path[0] || !data || len == 0) return false;
    wchar_t dir[MAX_PATH] = {};
    wcsncpy(dir, dst_path, MAX_PATH - 1);
    wchar_t* sl = wcsrchr(dir, L'\\');
    if (sl) { *sl = L'\0'; CreateDirectoryW(dir, nullptr); }

    wchar_t tmp_path[MAX_PATH] = {};
    wchar_t bak_path[MAX_PATH] = {};
    _snwprintf(tmp_path, MAX_PATH - 1, L"%ls.tmp", dst_path);
    _snwprintf(bak_path, MAX_PATH - 1, L"%ls.bak", dst_path);

    HANDLE h = CreateFileW(tmp_path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD wr = 0;
    BOOL ok = WriteFile(h, data, static_cast<DWORD>(len), &wr, nullptr) && (wr == len);
    if (ok) FlushFileBuffers(h);
    CloseHandle(h);
    if (!ok) { DeleteFileW(tmp_path); return false; }
    if (GetFileAttributesW(dst_path) != INVALID_FILE_ATTRIBUTES) {
        CopyFileW(dst_path, bak_path, FALSE);
    }
    if (!MoveFileExW(tmp_path, dst_path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(tmp_path);
        return false;
    }
    return true;
}

// Atomically updates ONLY Mode= and ClubProfile= inside [CareerMode] of fm2006_speedup.ini
// preserving every other section, comment and blank line byte-for-byte!
static bool dof_update_ini_career_mode_file(const wchar_t* ini_wpath, bool enable_dof, uint8_t club_profile) {
    if (!ini_wpath || !ini_wpath[0]) return false;
    const char* mode_val = enable_dof ? "dof" : "manager";
    const char* prof_val = dof_profile_ini_name(club_profile);

    HANDLE h = CreateFileW(ini_wpath, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    char* in_buf = nullptr;
    size_t in_len = 0;
    if (h != INVALID_HANDLE_VALUE) {
        LARGE_INTEGER sz{};
        if (GetFileSizeEx(h, &sz) && sz.QuadPart > 0 && sz.QuadPart < 512 * 1024) {
            in_len = static_cast<size_t>(sz.QuadPart);
            in_buf = reinterpret_cast<char*>(HeapAlloc(GetProcessHeap(), 0, in_len + 4));
            if (in_buf) {
                DWORD rd = 0;
                if (!ReadFile(h, in_buf, static_cast<DWORD>(in_len), &rd, nullptr) || rd != in_len) {
                    HeapFree(GetProcessHeap(), 0, in_buf);
                    in_buf = nullptr; in_len = 0;
                } else {
                    in_buf[in_len] = '\0';
                }
            }
        }
        CloseHandle(h);
    }

    size_t out_cap = in_len + 512;
    char* out_buf = reinterpret_cast<char*>(HeapAlloc(GetProcessHeap(), 0, out_cap));
    if (!out_buf) { if (in_buf) HeapFree(GetProcessHeap(), 0, in_buf); return false; }
    size_t out_len = 0;
    auto emit = [&](const char* s, size_t n) {
        if (out_len + n + 1 < out_cap) { memcpy(out_buf + out_len, s, n); out_len += n; out_buf[out_len] = '\0'; }
    };
    auto emit_cstr = [&](const char* s) { emit(s, strlen(s)); };

    bool in_cm = false;
    bool seen_cm = false;
    bool wrote_mode = false;
    bool wrote_prof = false;

    if (in_buf && in_len > 0) {
        const char* p = in_buf;
        while (*p) {
            const char* eol = p;
            while (*eol && *eol != '\n') ++eol;
            const char* next = (*eol == '\n') ? (eol + 1) : eol;
            // Line content without trailing \r\n
            size_t line_len = static_cast<size_t>(eol - p);
            bool has_cr = (line_len > 0 && p[line_len - 1] == '\r');
            size_t core_len = has_cr ? (line_len - 1) : line_len;
            const char* nl = has_cr ? "\r\n" : "\n";

            // Trim leading spaces for key/section detection
            size_t lead = 0;
            while (lead < core_len && (p[lead] == ' ' || p[lead] == '\t')) ++lead;
            const char* trimmed = p + lead;
            size_t tlen = core_len - lead;

            if (tlen >= 2 && trimmed[0] == '[') {
                // Leaving [CareerMode]? Flush missing Mode/ClubProfile before next section!
                if (in_cm) {
                    if (!wrote_mode) { char b[64]; snprintf(b, sizeof(b), "Mode=%s%s", mode_val, nl); emit_cstr(b); wrote_mode = true; }
                    if (!wrote_prof) { char b[64]; snprintf(b, sizeof(b), "ClubProfile=%s%s", prof_val, nl); emit_cstr(b); wrote_prof = true; }
                    in_cm = false;
                }
                if (tlen >= 12 && _strnicmp(trimmed, "[CareerMode]", 12) == 0) {
                    in_cm = true;
                    seen_cm = true;
                }
                emit(p, static_cast<size_t>(next - p));
            } else if (in_cm && tlen >= 5 && _strnicmp(trimmed, "Mode=", 5) == 0) {
                char b[64]; snprintf(b, sizeof(b), "Mode=%s%s", mode_val, (*eol == '\n') ? nl : "");
                emit_cstr(b);
                wrote_mode = true;
            } else if (in_cm && tlen >= 12 && _strnicmp(trimmed, "ClubProfile=", 12) == 0) {
                char b[64]; snprintf(b, sizeof(b), "ClubProfile=%s%s", prof_val, (*eol == '\n') ? nl : "");
                emit_cstr(b);
                wrote_prof = true;
            } else {
                emit(p, static_cast<size_t>(next - p));
            }
            p = next;
        }
    }

    if (in_cm) {
        if (out_len > 0 && out_buf[out_len - 1] != '\n') emit_cstr("\r\n");
        if (!wrote_mode) { char b[64]; snprintf(b, sizeof(b), "Mode=%s\r\n", mode_val); emit_cstr(b); }
        if (!wrote_prof) { char b[64]; snprintf(b, sizeof(b), "ClubProfile=%s\r\n", prof_val); emit_cstr(b); }
    } else if (!seen_cm) {
        if (out_len > 0 && out_buf[out_len - 1] != '\n') emit_cstr("\r\n");
        char b[256];
        snprintf(b, sizeof(b), "\r\n[CareerMode]\r\nMode=%s\r\nClubProfile=%s\r\nLanguage=auto\r\nGlobalEventCooldownDays=24\r\nLogEvents=1\r\n",
                 mode_val, prof_val);
        emit_cstr(b);
    }

    bool ok = dof_atomic_write_file_w(ini_wpath, out_buf, out_len);
    HeapFree(GetProcessHeap(), 0, out_buf);
    if (in_buf) HeapFree(GetProcessHeap(), 0, in_buf);
    return ok;
}

static void dof_init_default_state(DofSaveState& st, const char* save_id) {
    memset(&st, 0, sizeof(st));
    snprintf(st.save_id, sizeof(st.save_id), "%s", (save_id && save_id[0]) ? save_id : "active_dof_save");
    snprintf(st.club_name, sizeof(st.club_name), "Active Club");
    st.season_year      = 2024;
    st.board_pressure   = 70;
    st.coach_trust      = 72;
    st.dressing_room    = 70;
    st.board_confidence = 70;
    st.fan_confidence   = 68;
    st.squad_avg_age    = 24.8f;
    st.active_event_idx = -1;
}

static bool dof_serialize_state_json(const DofSaveState& st, char* buf, size_t cap, size_t* out_len) {
    if (!buf || cap < 1024) return false;
    char e_sid[128], e_club[160], e_hc[160], e_dru[320], e_den[320], e_sru[320], e_sen[320];
    dof_json_escape(st.save_id, e_sid, sizeof(e_sid));
    dof_json_escape(st.club_name, e_club, sizeof(e_club));
    dof_json_escape(st.coach.name, e_hc, sizeof(e_hc));
    dof_json_escape(st.last_digest.summary_ru, e_dru, sizeof(e_dru));
    dof_json_escape(st.last_digest.summary_en, e_den, sizeof(e_den));
    dof_json_escape(st.last_season_review.summary_ru, e_sru, sizeof(e_sru));
    dof_json_escape(st.last_season_review.summary_en, e_sen, sizeof(e_sen));
    size_t pos = 0;
    auto app = [&](const char* fmt, ...) -> bool {
        if (pos + 4 >= cap) return false;
        va_list ap; va_start(ap, fmt);
        int r = vsnprintf(buf + pos, cap - pos, fmt, ap);
        va_end(ap);
        if (r < 0 || pos + static_cast<size_t>(r) >= cap) return false;
        pos += static_cast<size_t>(r);
        return true;
    };
    if (!app("{\n"
             "  \"schema\": 1,\n"
             "  \"save_id\": \"%s\",\n"
             "  \"club_name\": \"%s\",\n"
             "  \"club_uid\": %d,\n"
             "  \"season_year\": %d,\n"
             "  \"board_pressure\": %d,\n"
             "  \"coach_trust\": %d,\n"
             "  \"dressing_room\": %d,\n"
             "  \"board_confidence\": %d,\n"
             "  \"fan_confidence\": %d,\n"
             "  \"matches_played\": %d,\n"
             "  \"points_earned\": %d,\n"
             "  \"winless_streak\": %d,\n"
             "  \"win_streak\": %d,\n"
             "  \"form_last10\": \"%s\",\n"
             "  \"season_buys_gbp\": %lld,\n"
             "  \"season_sales_gbp\": %lld,\n"
             "  \"last_any_event_day\": %d,\n"
             "  \"coach_name\": \"%s\",\n"
             "  \"coach_warn_left\": %d,\n"
             "  \"sacked_coach_uid\": %d,\n"
             "  \"board_shield_matches\": %d,\n"
             "  \"last_window_audit_key\": %d,\n"
             "  \"last_committed_match_id\": %u,\n"
             "  \"last_season_review_year\": %d,\n"
             "  \"season_review_grade\": %d,\n"
             "  \"season_review_score\": %d,\n"
             "  \"season_review_bonus_pct\": %d,\n"
             "  \"season_review_bonus_gbp\": %d,\n"
             "  \"season_review_ru\": \"%s\",\n"
             "  \"season_review_en\": \"%s\",\n"
             "  \"digest_ru\": \"%s\",\n"
             "  \"digest_en\": \"%s\",\n"
             "  \"projects\": [",
             e_sid, e_club, st.club_uid, static_cast<int>(st.season_year),
             st.board_pressure, st.coach_trust, st.dressing_room,
             st.board_confidence, st.fan_confidence,
             st.matches_played, st.points_earned, st.winless_streak, st.win_streak,
             st.form_last10, static_cast<long long>(st.season_buys_gbp), static_cast<long long>(st.season_sales_gbp),
             st.last_any_event_day, e_hc, st.coach.warn_matches_left, st.sacked_coach_uid,
             st.board_shield_matches, st.last_window_audit_key, st.last_committed_match_id,
             static_cast<int>(st.last_season_review_year),
             static_cast<int>(st.last_season_review.grade_char),
             st.last_season_review.score_0_100,
             st.last_season_review.budget_bonus_pct,
             st.last_season_review.budget_bonus_gbp,
             e_sru, e_sen, e_dru, e_den)) return false;

    for (int i = 0; i < DOF_MAX_PROJECTS; ++i) {
        char en[128]; dof_json_escape(st.projects[i].name, en, sizeof(en));
        if (!app("%s{\"active\":%d,\"uid\":%d,\"name\":\"%s\",\"age\":%u,\"mins\":%d,\"ign\":%d}",
                 i ? "," : "", st.projects[i].active ? 1 : 0, st.projects[i].person_uid, en,
                 static_cast<unsigned>(st.projects[i].age), st.projects[i].minutes_played, st.projects[i].ignored_streak))
            return false;
    }
    if (!app("],\n  \"journal\": [")) return false;
    for (int i = 0; i < st.journal_count && i < DOF_MAX_JOURNAL; ++i) {
        char ei[96], ec[192], eo[320];
        dof_json_escape(st.journal[i].event_id, ei, sizeof(ei));
        dof_json_escape(st.journal[i].choice_label, ec, sizeof(ec));
        dof_json_escape(st.journal[i].outcome_line, eo, sizeof(eo));
        if (!app("%s{\"day\":%d,\"id\":\"%s\",\"choice\":\"%s\",\"out\":\"%s\"}",
                 i ? "," : "", st.journal[i].abs_game_day, ei, ec, eo))
            return false;
    }
    if (!app("]\n}\n")) return false;
    if (out_len) *out_len = pos;
    return true;
}

static bool dof_parse_state_json(const char* buf, DofSaveState& st) {
    if (!buf) return false;
    DofSaveState tmp{};
    dof_init_default_state(tmp, "loaded");
    const char* p = buf;
    dof_json_skip_ws(p);
    if (*p != '{') return false;
    ++p;
    bool got_schema = false;
    while (*p) {
        dof_json_skip_ws(p);
        if (*p == '}') { ++p; if (!got_schema) return false; st = tmp; return true; }
        char key[48] = {};
        if (!dof_json_read_string(p, key, sizeof(key))) return false;
        dof_json_skip_ws(p); if (*p != ':') return false; ++p; dof_json_skip_ws(p);
        int64_t iv = 0;
        if (strcmp(key, "schema") == 0) { if (!dof_json_read_int(p, &iv) || iv != 1) return false; got_schema = true; }
        else if (strcmp(key, "save_id") == 0) { if (!dof_json_read_string(p, tmp.save_id, sizeof(tmp.save_id))) return false; }
        else if (strcmp(key, "club_name") == 0) { if (!dof_json_read_string(p, tmp.club_name, sizeof(tmp.club_name))) return false; }
        else if (strcmp(key, "form_last10") == 0) { if (!dof_json_read_string(p, tmp.form_last10, sizeof(tmp.form_last10))) return false; tmp.form_len = static_cast<int>(strlen(tmp.form_last10)); }
        else if (strcmp(key, "coach_name") == 0) { if (!dof_json_read_string(p, tmp.coach.name, sizeof(tmp.coach.name))) return false; }
        else if (strcmp(key, "digest_ru") == 0) { if (!dof_json_read_string(p, tmp.last_digest.summary_ru, sizeof(tmp.last_digest.summary_ru))) return false; if (tmp.last_digest.summary_ru[0]) tmp.last_digest.valid = true; }
        else if (strcmp(key, "digest_en") == 0) { if (!dof_json_read_string(p, tmp.last_digest.summary_en, sizeof(tmp.last_digest.summary_en))) return false; if (tmp.last_digest.summary_en[0]) tmp.last_digest.valid = true; }
        else if (strcmp(key, "season_review_ru") == 0) { if (!dof_json_read_string(p, tmp.last_season_review.summary_ru, sizeof(tmp.last_season_review.summary_ru))) return false; if (tmp.last_season_review.summary_ru[0]) tmp.last_season_review.valid = true; }
        else if (strcmp(key, "season_review_en") == 0) { if (!dof_json_read_string(p, tmp.last_season_review.summary_en, sizeof(tmp.last_season_review.summary_en))) return false; if (tmp.last_season_review.summary_en[0]) tmp.last_season_review.valid = true; }
        else if (strcmp(key, "projects") == 0 && *p == '[') {
            ++p; int pi = 0;
            while (*p) {
                dof_json_skip_ws(p); if (*p == ']') { ++p; break; }
                if (*p != '{') return false; ++p;
                DofProjectPlayer pr{};
                while (*p) {
                    dof_json_skip_ws(p); if (*p == '}') { ++p; break; }
                    char pk[32] = {}; if (!dof_json_read_string(p, pk, sizeof(pk))) return false;
                    dof_json_skip_ws(p); if (*p != ':') return false; ++p; dof_json_skip_ws(p);
                    int64_t piv = 0;
                    if (strcmp(pk, "name") == 0) dof_json_read_string(p, pr.name, sizeof(pr.name));
                    else if (dof_json_read_int(p, &piv)) {
                        if (strcmp(pk, "active") == 0) pr.active = (piv != 0);
                        else if (strcmp(pk, "uid") == 0) pr.person_uid = static_cast<int32_t>(piv);
                        else if (strcmp(pk, "age") == 0) pr.age = static_cast<uint8_t>(dof_clamp_i(static_cast<int>(piv), 15, 45));
                        else if (strcmp(pk, "mins") == 0) pr.minutes_played = static_cast<int>(piv);
                        else if (strcmp(pk, "ign") == 0) pr.ignored_streak = static_cast<int>(piv);
                    } else dof_json_skip_value(p);
                    dof_json_skip_ws(p); if (*p == ',') ++p;
                }
                if (pi < DOF_MAX_PROJECTS) tmp.projects[pi++] = pr;
                dof_json_skip_ws(p); if (*p == ',') ++p;
            }
        } else if (strcmp(key, "journal") == 0 && *p == '[') {
            ++p;
            while (*p) {
                dof_json_skip_ws(p); if (*p == ']') { ++p; break; }
                if (*p != '{') return false; ++p;
                DofJournalEntry je{};
                while (*p) {
                    dof_json_skip_ws(p); if (*p == '}') { ++p; break; }
                    char jk[32] = {}; if (!dof_json_read_string(p, jk, sizeof(jk))) return false;
                    dof_json_skip_ws(p); if (*p != ':') return false; ++p; dof_json_skip_ws(p);
                    int64_t jiv = 0;
                    if (strcmp(jk, "id") == 0) dof_json_read_string(p, je.event_id, sizeof(je.event_id));
                    else if (strcmp(jk, "choice") == 0) dof_json_read_string(p, je.choice_label, sizeof(je.choice_label));
                    else if (strcmp(jk, "out") == 0) dof_json_read_string(p, je.outcome_line, sizeof(je.outcome_line));
                    else if (strcmp(jk, "day") == 0 && dof_json_read_int(p, &jiv)) je.abs_game_day = static_cast<int32_t>(jiv);
                    else dof_json_skip_value(p);
                    dof_json_skip_ws(p); if (*p == ',') ++p;
                }
                if (tmp.journal_count < DOF_MAX_JOURNAL) tmp.journal[tmp.journal_count++] = je;
                dof_json_skip_ws(p); if (*p == ',') ++p;
            }
        } else if (dof_json_read_int(p, &iv)) {
            if      (strcmp(key, "club_uid") == 0)           tmp.club_uid           = static_cast<int32_t>(iv);
            else if (strcmp(key, "season_year") == 0)        tmp.season_year        = static_cast<int16_t>(iv);
            else if (strcmp(key, "board_pressure") == 0)     tmp.board_pressure     = dof_clamp_0_100(static_cast<int>(iv));
            else if (strcmp(key, "coach_trust") == 0)        tmp.coach_trust        = dof_clamp_0_100(static_cast<int>(iv));
            else if (strcmp(key, "dressing_room") == 0)      tmp.dressing_room      = dof_clamp_0_100(static_cast<int>(iv));
            else if (strcmp(key, "board_confidence") == 0)   tmp.board_confidence   = dof_clamp_0_100(static_cast<int>(iv));
            else if (strcmp(key, "fan_confidence") == 0)     tmp.fan_confidence     = dof_clamp_0_100(static_cast<int>(iv));
            else if (strcmp(key, "matches_played") == 0)     tmp.matches_played     = static_cast<int>(iv);
            else if (strcmp(key, "points_earned") == 0)      tmp.points_earned      = static_cast<int>(iv);
            else if (strcmp(key, "winless_streak") == 0)     tmp.winless_streak     = static_cast<int>(iv);
            else if (strcmp(key, "win_streak") == 0)         tmp.win_streak         = static_cast<int>(iv);
            else if (strcmp(key, "season_buys_gbp") == 0)    tmp.season_buys_gbp    = iv;
            else if (strcmp(key, "season_sales_gbp") == 0)   tmp.season_sales_gbp   = iv;
            else if (strcmp(key, "last_any_event_day") == 0) tmp.last_any_event_day = static_cast<int32_t>(iv);
            else if (strcmp(key, "coach_warn_left") == 0)       tmp.coach.warn_matches_left = dof_clamp_i(static_cast<int>(iv), 0, 3);
            else if (strcmp(key, "sacked_coach_uid") == 0)      tmp.sacked_coach_uid        = static_cast<int32_t>(iv);
            else if (strcmp(key, "board_shield_matches") == 0)  tmp.board_shield_matches    = dof_clamp_i(static_cast<int>(iv), 0, 12);
            else if (strcmp(key, "last_window_audit_key") == 0) tmp.last_window_audit_key   = static_cast<int>(iv);
            else if (strcmp(key, "last_committed_match_id") == 0) tmp.last_committed_match_id = static_cast<uint32_t>(iv);
            else if (strcmp(key, "last_season_review_year") == 0) { tmp.last_season_review_year = static_cast<int16_t>(iv); tmp.last_season_review.season_year = static_cast<int16_t>(iv); }
            else if (strcmp(key, "season_review_grade") == 0)     { tmp.last_season_review.grade_char = static_cast<char>(iv); if (iv) tmp.last_season_review.valid = true; }
            else if (strcmp(key, "season_review_score") == 0)     tmp.last_season_review.score_0_100      = dof_clamp_0_100(static_cast<int>(iv));
            else if (strcmp(key, "season_review_bonus_pct") == 0) tmp.last_season_review.budget_bonus_pct = dof_clamp_i(static_cast<int>(iv), 0, 20);
            else if (strcmp(key, "season_review_bonus_gbp") == 0) tmp.last_season_review.budget_bonus_gbp = dof_clamp_money_gbp(iv);
        } else dof_json_skip_value(p);
        dof_json_skip_ws(p); if (*p == ',') ++p;
    }
    return false;
}

static bool dof_load_state_file_safe(const wchar_t* path, DofSaveState& st, bool* out_recovered_corrupt = nullptr) {
    if (out_recovered_corrupt) *out_recovered_corrupt = false;
    auto try_one = [&](const wchar_t* fp) -> bool {
        HANDLE h = CreateFileW(fp, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h == INVALID_HANDLE_VALUE) return false;
        LARGE_INTEGER sz{};
        bool ok = false;
        if (GetFileSizeEx(h, &sz) && sz.QuadPart > 8 && sz.QuadPart < 512 * 1024) {
            size_t len = static_cast<size_t>(sz.QuadPart);
            char* buf = reinterpret_cast<char*>(HeapAlloc(GetProcessHeap(), 0, len + 1));
            if (buf) {
                DWORD rd = 0;
                if (ReadFile(h, buf, static_cast<DWORD>(len), &rd, nullptr) && rd == len) {
                    buf[len] = '\0';
                    ok = dof_parse_state_json(buf, st);
                }
                HeapFree(GetProcessHeap(), 0, buf);
            }
        }
        CloseHandle(h);
        return ok;
    };
    if (try_one(path)) return true;
    bool existed = (GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES);
    wchar_t bak[MAX_PATH] = {};
    _snwprintf(bak, MAX_PATH - 1, L"%ls.bak", path);
    if (try_one(bak)) { if (out_recovered_corrupt) *out_recovered_corrupt = existed; return true; }
    if (existed && out_recovered_corrupt) *out_recovered_corrupt = true;
    dof_init_default_state(st, "recovered_dof_save");
    return false;
}

static bool dof_save_state_file_atomic(const wchar_t* path, const DofSaveState& st) {
    char* buf = reinterpret_cast<char*>(HeapAlloc(GetProcessHeap(), 0, 32768));
    if (!buf) return false;
    size_t len = 0;
    bool ok = dof_serialize_state_json(st, buf, 32768, &len) && dof_atomic_write_file_w(path, buf, len);
    HeapFree(GetProcessHeap(), 0, buf);
    return ok;
}

static bool dof_save_career_hof_file_atomic(const wchar_t* path, const DofCareerHallOfFame& hof) {
    char e_club[160];
    dof_json_escape(hof.best_club, e_club, sizeof(e_club));
    char buf[1024];
    int n = snprintf(buf, sizeof(buf),
                     "{\n"
                     "  \"schema\": 1,\n"
                     "  \"seasons_completed\": %d,\n"
                     "  \"clubs_managed\": %d,\n"
                     "  \"total_net_profit_gbp\": %lld,\n"
                     "  \"s_grade_signings\": %d,\n"
                     "  \"trophies_won\": %d,\n"
                     "  \"decisions_logged\": %d,\n"
                     "  \"last_season_grade\": %d,\n"
                     "  \"best_club\": \"%s\"\n"
                     "}\n",
                     hof.seasons_completed, hof.clubs_managed,
                     static_cast<long long>(hof.total_net_profit_gbp),
                     hof.s_grade_signings, hof.trophies_won, hof.decisions_logged,
                     static_cast<int>(hof.last_season_grade), e_club);
    return (n > 0) && dof_atomic_write_file_w(path, buf, static_cast<size_t>(n));
}

static bool dof_load_career_hof_file_safe(const wchar_t* path, DofCareerHallOfFame& hof) {
    memset(&hof, 0, sizeof(hof));
    HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    char buf[2048] = {};
    DWORD rd = 0;
    bool ok = ReadFile(h, buf, sizeof(buf) - 1, &rd, nullptr) && rd > 8;
    CloseHandle(h);
    if (!ok) return false;
    buf[rd] = '\0';
    const char* p = buf;
    dof_json_skip_ws(p); if (*p != '{') return false; ++p;
    bool got_schema = false;
    while (*p) {
        dof_json_skip_ws(p); if (*p == '}') { ++p; return got_schema; }
        char key[48] = {}; if (!dof_json_read_string(p, key, sizeof(key))) return false;
        dof_json_skip_ws(p); if (*p != ':') return false; ++p; dof_json_skip_ws(p);
        int64_t iv = 0;
        if (strcmp(key, "best_club") == 0) dof_json_read_string(p, hof.best_club, sizeof(hof.best_club));
        else if (dof_json_read_int(p, &iv)) {
            if      (strcmp(key, "schema") == 0 && iv == 1)     got_schema = true;
            else if (strcmp(key, "seasons_completed") == 0)     hof.seasons_completed    = static_cast<int>(iv);
            else if (strcmp(key, "clubs_managed") == 0)         hof.clubs_managed        = static_cast<int>(iv);
            else if (strcmp(key, "total_net_profit_gbp") == 0)  hof.total_net_profit_gbp = iv;
            else if (strcmp(key, "s_grade_signings") == 0)      hof.s_grade_signings     = static_cast<int>(iv);
            else if (strcmp(key, "trophies_won") == 0)          hof.trophies_won         = static_cast<int>(iv);
            else if (strcmp(key, "decisions_logged") == 0)      hof.decisions_logged     = static_cast<int>(iv);
            else if (strcmp(key, "last_season_grade") == 0)     hof.last_season_grade    = static_cast<char>(iv);
        } else dof_json_skip_value(p);
        dof_json_skip_ws(p); if (*p == ',') ++p;
    }
    return false;
}

static bool dof_save_sidecar_state() {
    if (dof_av_should_isolate_sidecar()) return true; // Never pollute user's real dof_saves/*.json during L6 Auto-Soak!
    if (!g_dof_cfg.base_dir[0]) return false;
    wchar_t p[MAX_PATH] = {};
    wchar_t sid_w[64] = {};
    for (int i = 0; i < 63 && g_dof_state.save_id[i]; ++i) {
        char c = g_dof_state.save_id[i];
        sid_w[i] = ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-')
                   ? static_cast<wchar_t>(c) : L'_';
    }
    _snwprintf(p, MAX_PATH - 1, L"%ls\\dof_saves\\%ls.json", g_dof_cfg.base_dir, sid_w[0] ? sid_w : L"active_dof_save");
    return dof_save_state_file_atomic(p, g_dof_state);
}

static bool dof_save_career_hof() {
    if (dof_av_should_isolate_sidecar()) return true; // Never pollute user's real dof_career.json during L6 Auto-Soak!
    if (!g_dof_cfg.base_dir[0]) return false;
    wchar_t p[MAX_PATH] = {};
    _snwprintf(p, MAX_PATH - 1, L"%ls\\dof_career.json", g_dof_cfg.base_dir);
    return dof_save_career_hof_file_atomic(p, g_dof_hof);
}

// -----------------------------------------------------------------------------
// 4. Binary-Verified Live Memory Scanner (StepArray + SI_STRING + vtordisp!)
//    Shared directly between live VEH scan AND Test 95 realistic layout mocks!
// -----------------------------------------------------------------------------
static inline void dof_read_name_obj_utf8(const void* nobj, char* out, size_t cap) {
    if (!out || cap == 0) return;
    out[0] = '\0';
    if (!is_plausible_ptr(nobj)) return;
    const uint8_t* nb = reinterpret_cast<const uint8_t*>(nobj);
    extract_fm_str_utf8(nb + 0x20u, out, cap);
    if (!out[0]) extract_fm_str_utf8(nb + 0x1Cu, out, cap);
}

static inline void dof_read_person_name_from_p_utf8(const uint8_t* p, int32_t fallback_uid, char* out, size_t cap) {
    if (!out || cap == 0) return;
    out[0] = '\0';
    if (!is_plausible_ptr(p - 0xD8)) {
        snprintf(out, cap, "Person #%d", fallback_uid);
        return;
    }
    const void* cn = *reinterpret_cast<const void* const*>(p - 0xCC);
    if (is_plausible_ptr(cn)) {
        dof_read_name_obj_utf8(cn, out, cap);
        if (out[0]) return;
    }
    char fn[40] = {}, sn[40] = {};
    const void* fobj = *reinterpret_cast<const void* const*>(p - 0xD4);
    const void* sobj = *reinterpret_cast<const void* const*>(p - 0xD0);
    if (is_plausible_ptr(fobj)) dof_read_name_obj_utf8(fobj, fn, sizeof(fn));
    if (is_plausible_ptr(sobj)) dof_read_name_obj_utf8(sobj, sn, sizeof(sn));
    if (fn[0] && sn[0])      snprintf(out, cap, "%s %s", fn, sn);
    else if (sn[0])          snprintf(out, cap, "%s", sn);
    else if (fn[0])          snprintf(out, cap, "%s", fn);
    else                     snprintf(out, cap, "Staff #%d", fallback_uid);
}

static inline void dof_read_club_name_utf8(const void* club, int32_t fallback_uid, char* out, size_t cap) {
    if (!out || cap == 0) return;
    out[0] = '\0';
    if (is_plausible_ptr(club)) {
        read_club_best_name(const_cast<void*>(club), out, cap);
        if (!out[0]) extract_fm_str_utf8(reinterpret_cast<const uint8_t*>(club) + 0x20u, out, cap);
        if (!out[0]) extract_fm_str_utf8(reinterpret_cast<const uint8_t*>(club) + 0x30u, out, cap);
    }
    if (!out[0]) snprintf(out, cap, "Club #%d", fallback_uid);
}

// Binary-verified PLAYER_DATA+0x1C (pos[0..24], identical to 0x00A46A60..0x00A46BF0 / ir_classify_pos_bytes):
//   [0x00]=GK, [0x01]=SW, [0x02]=DEF, [0x03]=DM, [0x04]=MID, [0x05]=AM, [0x06]=FWD,
//   [0x0C..0x0E]=DR/DC/DL, [0x0F]=DM, [0x10..0x12]=MR/MC/ML, [0x13..0x15]=AMR/AMC/AML, [0x16]=ST, [0x17..0x18]=WBR/WBL!
static inline uint8_t dof_role_group_from_pdata(const uint8_t* pd) {
    if (!is_plausible_ptr(pd)) return 3u;
    auto pval = [&](int idx) -> uint8_t {
        int8_t v = static_cast<int8_t>(pd[0x1Cu + idx]);
        return (v > 0 && v <= 20) ? static_cast<uint8_t>(v) : 0u;
    };
    uint8_t gk = pval(0x00);
    uint8_t d_v = std::max({ pval(0x01), pval(0x02), pval(0x0C), pval(0x0D), pval(0x0E), pval(0x17), pval(0x18) });
    uint8_t dm_v = std::max(pval(0x03), pval(0x0F));
    uint8_t m_v = std::max({ pval(0x04), pval(0x10), pval(0x11), pval(0x12) });
    uint8_t am_v = std::max({ pval(0x05), pval(0x13), pval(0x14), pval(0x15) });
    uint8_t st_v = std::max(pval(0x06), pval(0x16));

    uint8_t max_out = std::max({ d_v, dm_v, m_v, am_v, st_v });
    if (gk >= 12u || (gk > 0u && gk > max_out)) return 0u; // GK

    uint8_t vals[6] = { 0u, d_v, dm_v, m_v, am_v, st_v };
    uint8_t best_v = 0u, best_r = 3u;
    for (uint8_t r = 1u; r < 6u; ++r) {
        if (vals[r] > best_v) { best_v = vals[r]; best_r = r; }
    }
    return best_r;
}

static inline bool dof_resolve_person_layout(const uint8_t* obj,
                                             const uint8_t** out_iface,
                                             const uint8_t** out_p,
                                             const uint8_t** out_pl,
                                             const uint8_t** out_np) {
    if (!is_plausible_ptr(obj)) return false;
    uintptr_t vt = *reinterpret_cast<const uintptr_t*>(obj);
    const uint8_t* iface = nullptr;
    const uint8_t* pl    = nullptr;
    const uint8_t* np    = nullptr;

    if (vt == VA_DOF_VT_ACTUAL_PL_PERSON) {
        iface = obj;
        int32_t vd = *reinterpret_cast<const int32_t*>(iface - 4);
        if (vd < -0x400 || vd > 0x400) return false;
        const uint8_t* p = iface - vd + 0x100;
        pl = p - 0x1CC;
        if (out_iface) *out_iface = iface;
        if (out_p) *out_p = p;
        if (out_pl) *out_pl = pl;
        if (out_np) *out_np = nullptr;
        return true;
    }
    if (vt == VA_DOF_VT_ACTUAL_PLNP_PERS) {
        iface = obj;
        int32_t vd = *reinterpret_cast<const int32_t*>(iface - 4);
        if (vd < -0x400 || vd > 0x400) return false;
        const uint8_t* p = iface - vd + 0x100;
        pl = p - 0x214;
        np = p - 0x14C;
        if (out_iface) *out_iface = iface;
        if (out_p) *out_p = p;
        if (out_pl) *out_pl = pl;
        if (out_np) *out_np = np;
        return true;
    }
    if (vt == VA_DOF_VT_ACTUAL_NP_PERSON) {
        iface = obj;
        int32_t vd = *reinterpret_cast<const int32_t*>(iface - 4);
        if (vd < -0x400 || vd > 0x400) return false;
        const uint8_t* p = iface - vd + 0x100;
        np = p - 0x144;
        if (out_iface) *out_iface = iface;
        if (out_p) *out_p = p;
        if (out_pl) *out_pl = nullptr;
        if (out_np) *out_np = np;
        return true;
    }
    if (vt == VA_DOF_VT_HUMAN_NP_PERSON) {
        iface = obj;
        int32_t vd = *reinterpret_cast<const int32_t*>(iface - 4);
        if (vd < -0x400 || vd > 0x400) return false;
        const uint8_t* p = iface - vd + 0x100;
        if (out_iface) *out_iface = iface;
        if (out_p) *out_p = p;
        if (out_pl) *out_pl = nullptr;
        if (out_np) *out_np = nullptr;
        return true;
    }
    // Primary object pointer (via vbptr[1] -> PERSON interface!)
    if (vt == VA_DOF_VT_ACTUAL_PL || vt == VA_DOF_VT_ACTUAL_PLNP ||
        vt == VA_DOF_VT_ACTUAL_NP || vt == VA_DOF_VT_HUMAN_NP) {
        const int32_t* vb = *reinterpret_cast<const int32_t* const*>(obj + 4);
        if (!is_plausible_ptr(vb)) return false;
        int32_t vb1 = vb[1];
        if (vb1 < 0x20 || vb1 > 0x400) return false;
        iface = obj + 4 + vb1;
        if (!is_plausible_ptr(iface)) return false;
        int32_t vd = *reinterpret_cast<const int32_t*>(iface - 4);
        if (vd < -0x400 || vd > 0x400) return false;
        const uint8_t* p = iface - vd + 0x100;
        if (vt == VA_DOF_VT_ACTUAL_PL)   pl = obj;
        if (vt == VA_DOF_VT_ACTUAL_PLNP) { pl = obj; np = p - 0x14C; }
        if (vt == VA_DOF_VT_ACTUAL_NP)   np = obj;
        if (out_iface) *out_iface = iface;
        if (out_p) *out_p = p;
        if (out_pl) *out_pl = pl;
        if (out_np) *out_np = np;
        return true;
    }
    return false;
}

struct DofLiveScanEnv {
    void*       team_db;          // DbTable* (g_TEAM_DB)
    void*       person_db;        // DbTable* (g_PERSON_DB)
    uint32_t    game_date_u32;    // packed (day_of_year | year<<16)
    double      money_disp_rate;  // e.g. 2.80 (GBP) or 4.06 (EUR)
    bool        allow_sidecar_io; // true in live game, false in isolated memory mock test
    bool        allow_events;     // true in live game
};

struct DofLiveScanResult {
    bool        human_found;
    bool        hc_found;
    int         squad_count;
    int         u23_count;
    int         wishlist_count;
    int         bosman_count;
    int         loan_count;
    int32_t     club_uid;
    int32_t     balance_gbp;
    int32_t     rem_tb_gbp;
    int32_t     wage_budget_gbp;
    int32_t     current_wages_gbp;
    double      rem_tb_disp;
    DofBosmanDiag bosman_diag;
};

static inline void* dof_find_person_iface_by_uid_pure(void* person_db, int32_t person_uid) {
    if (!dof_is_heap_ptr(person_db) || person_uid <= 0) return nullptr;
    StepArray* parr = *reinterpret_cast<StepArray* const*>(reinterpret_cast<const uint8_t*>(person_db) + 0x04u);
    if (!dof_is_heap_ptr(parr) || parr->count <= 0 || parr->count > 950000) return nullptr;
    for (int32_t i = 0; i < parr->count; ++i) {
        const uint8_t* raw_obj = reinterpret_cast<const uint8_t*>(get_array_elem(parr, i));
        const uint8_t *iface = nullptr, *p = nullptr, *pl = nullptr, *np = nullptr;
        if (!dof_resolve_person_layout(raw_obj, &iface, &p, &pl, &np) || !dof_is_heap_ptr(iface)) continue;
        if (*reinterpret_cast<const int32_t*>(iface + 0x14u) == person_uid) {
            return const_cast<uint8_t*>(iface);
        }
    }
    return nullptr;
}

static DofLiveScanResult dof_sync_live_club_core(const DofLiveScanEnv& env, DofSaveState& st, DofRuntime& rt) {
    DofLiveScanResult res{};
    int16_t cur_yr = 2024;
    int cur_mon = 8, cur_dom = 1;
    int32_t abs_day = 2024 * 365 + 220;
    int16_t cur_doy = static_cast<int16_t>(env.game_date_u32 & 0xFFFFu);
    dof_decode_fm_date(env.game_date_u32, &cur_yr, &cur_mon, &cur_dom, &abs_day);
    st.season_year = cur_yr;

    // 1. Locate Human Manager's TEAM* & CLUB* via DbTable -> +0x04 StepArray!
    if (!dof_is_heap_ptr(env.team_db)) return res;
    StepArray* tarr = *reinterpret_cast<StepArray* const*>(reinterpret_cast<const uint8_t*>(env.team_db) + 0x04u);
    if (!dof_is_heap_ptr(tarr) || tarr->count <= 0 || tarr->count > 300000) return res;

    const uint8_t* human_team   = nullptr;
    const uint8_t* human_club   = nullptr;
    const uint8_t* human_mgr    = nullptr;
    const uint8_t* human_iface  = nullptr;
    const uint8_t* human_p      = nullptr;
    int16_t        club_rep     = 4500;

    for (int32_t i = 0; i < tarr->count; ++i) {
        const uint8_t* tm = reinterpret_cast<const uint8_t*>(get_array_elem(tarr, i));
        if (!dof_is_heap_ptr(tm)) continue;
        if (tm[0x40u] != 0u) continue; // Club teams only
        const uint8_t* mgr = *reinterpret_cast<const uint8_t* const*>(tm + 0x70u);
        if (!dof_is_heap_ptr(mgr)) continue;

        uintptr_t mvt = *reinterpret_cast<const uintptr_t*>(mgr);
        bool is_hum = (mvt == VA_DOF_VT_HUMAN_NP || mvt == VA_DOF_VT_HUMAN_NP_PERSON);
        if (!is_hum && dof_is_heap_ptr(reinterpret_cast<void*>(mvt))) {
            void* const* vt_arr = reinterpret_cast<void* const*>(mvt);
            if (reinterpret_cast<uintptr_t>(vt_arr[0x280u / 4u]) == 0x00A5EBA0u) is_hum = true;
        }
        if (!is_hum) continue;

        // Verified: TEAM + 0x38 == CLUB*!
        const uint8_t* club = *reinterpret_cast<const uint8_t* const*>(tm + 0x38u);
        if (!dof_is_heap_ptr(club)) continue;

        // Prefer First Team (team_type == 0 at +0x3C), fallback to any human club team
        int32_t ttype = *reinterpret_cast<const int32_t*>(tm + 0x3Cu);
        if (!human_team || ttype == 0) {
            human_team = tm;
            human_club = club;
            human_mgr  = mgr;
            club_rep   = *reinterpret_cast<const int16_t*>(tm + 0x6Cu);
            if (club_rep <= 0 || club_rep > 10000) club_rep = 4500;
            if (ttype == 0) break;
        }
    }
    if (!dof_is_heap_ptr(human_club) || !dof_is_heap_ptr(human_team)) return res;

    res.human_found = true;
    rt.live_club_ptr       = const_cast<uint8_t*>(human_club);
    rt.live_human_team_ptr = const_cast<uint8_t*>(human_team);
    rt.live_human_ptr      = const_cast<uint8_t*>(human_mgr);
    rt.live_club_rep       = club_rep;
    rt.live_human_person_ptr   = nullptr;
    rt.live_human_contract_ptr = nullptr;
    rt.live_human_uid          = 0;

    // 1B. Native Board & Fan Confidence ([TEAM + 0xF0] -> CLUB_MANAGER_CONFIDENCE vt 0x010A7404)
    //     + Real Native "Щит спортдира" clamping +0x24 >= 4200 during 6-match rebuild after sacking HC!
    {
        uint8_t* mconf = *reinterpret_cast<uint8_t* const*>(human_team + 0xF0u);
        if (dof_is_heap_ptr(mconf) &&
            *reinterpret_cast<const uintptr_t*>(mconf) == VA_DOF_VT_CLUB_MGR_CONF &&
            *reinterpret_cast<const void* const*>(mconf + 0x1Cu) == human_team) {
            int16_t* p_b10k = reinterpret_cast<int16_t*>(mconf + 0x24u);
            int16_t* p_f10k = reinterpret_cast<int16_t*>(mconf + 0x3Cu);
            int16_t b_before = *p_b10k;
            if (dof_apply_native_board_shield_pure(st.board_shield_matches, p_b10k) && env.allow_sidecar_io && g_dof_cfg.log_events) {
                log_newgame_diag("DOF_NATIVE_BOARD_SHIELD: conf=0x%08X board_10k=%d->%d shield_left=%d",
                                 static_cast<unsigned>(reinterpret_cast<uintptr_t>(mconf)),
                                 static_cast<int>(b_before), static_cast<int>(*p_b10k), st.board_shield_matches);
            }
            if (*p_b10k >= 0 && *p_b10k <= 10000) st.board_confidence = dof_clamp_0_100(*p_b10k / 100);
            if (*p_f10k >= 0 && *p_f10k <= 10000) st.fan_confidence   = dof_clamp_0_100(*p_f10k / 100);
        }
    }

    if (dof_resolve_person_layout(human_mgr, &human_iface, &human_p, nullptr, nullptr) && dof_is_heap_ptr(human_iface)) {
        rt.live_human_person_ptr = const_cast<uint8_t*>(human_iface);
        rt.live_human_uid        = *reinterpret_cast<const int32_t*>(human_iface + 0x14u);
        // Find human manager's club contract (for display-only 'Cjob' hook — READ-ONLY!)
        if (dof_is_heap_ptr(human_p - 0x6C)) {
            int8_t hc_cnt = *reinterpret_cast<const int8_t*>(human_p - 0x64);
            const uint8_t* const* hc_arr = *reinterpret_cast<const uint8_t* const* const*>(human_p - 0x68);
            if (hc_cnt > 0 && hc_cnt <= 8 && dof_is_heap_ptr(hc_arr)) {
                for (int8_t ci = 0; ci < hc_cnt; ++ci) {
                    const uint8_t* ct = hc_arr[ci];
                    if (dof_is_heap_ptr(ct) && dof_is_player_contract_vt(*reinterpret_cast<const uintptr_t*>(ct)) &&
                        *reinterpret_cast<const uint8_t* const*>(ct + 0x08u) == human_club) {
                        rt.live_human_contract_ptr = const_cast<uint8_t*>(ct);
                        break;
                    }
                }
            }
        }
    }

    int32_t cuid = *reinterpret_cast<const int32_t*>(human_club + 0x14u);
    if (cuid != st.club_uid && cuid > 0) {
        st.club_uid = cuid;
        snprintf(st.save_id, sizeof(st.save_id), "dof_club_%d", cuid);
        if (env.allow_sidecar_io && !dof_av_should_isolate_sidecar() && g_dof_cfg.base_dir[0]) {
            wchar_t sp[MAX_PATH] = {};
            _snwprintf(sp, MAX_PATH - 1, L"%ls\\dof_saves\\dof_club_%d.json", g_dof_cfg.base_dir, cuid);
            if (GetFileAttributesW(sp) != INVALID_FILE_ATTRIBUTES) {
                dof_load_state_file_safe(sp, st);
                st.club_uid = cuid;
            }
        }
    }
    res.club_uid = cuid;
    dof_read_club_name_utf8(human_club, cuid, st.club_name, sizeof(st.club_name));

    // 2. Finances from ACTUAL_CLUB_FINANCE (CLUB + 0x118, live vt 0x010EFE14 / legacy mock 0x010EFE20)
    //    Binary-verified from FINANCES_PANEL_INFO (0x006B6B43 & 0x006A0338) and vt 0x010EFE14:
    //      +0x04 balance, +0x1C rem_tb, +0x20 season_tb,
    //      +0x88 wage_budget (if 0, read-only calc_wage_budget(0) @ 0x00A7BEC0),
    //      +0x90 current_wages (vt[19]=0x00A80DE0), +0x94 max_single_player_wage (vt[18]=0x00A317C0)!
    uint8_t* cf = *reinterpret_cast<uint8_t* const*>(human_club + 0x118u);
    if (dof_is_heap_ptr(cf) && dof_is_club_finance_vt(*reinterpret_cast<const uintptr_t*>(cf))) {
        rt.live_cf_ptr               = cf;
        st.balance_gbp               = *reinterpret_cast<const int32_t*>(cf + 0x04u);
        st.rem_transfer_budget_gbp   = *reinterpret_cast<const int32_t*>(cf + 0x1Cu);
        st.season_transfer_budget_gbp= *reinterpret_cast<const int32_t*>(cf + 0x20u);
        int32_t wb = *reinterpret_cast<const int32_t*>(cf + 0x88u);
        if (wb <= 0 && env.allow_sidecar_io && g_orig_ir_mc_tick != nullptr) {
            using AcfCalcWbudFn = int32_t (__thiscall*)(void*, uint8_t);
            int32_t calc_wb = reinterpret_cast<AcfCalcWbudFn>(VA_DOF_ACF_CALC_WAGE_BUDGET)(cf, 0u);
            if (calc_wb > 0 && calc_wb < 500000000) wb = calc_wb;
        }
        if (wb <= 0) wb = *reinterpret_cast<const int32_t*>(cf + 0x8Cu); // Legacy mock fallback
        st.wage_budget_gbp           = (wb > 0) ? wb : 0;
        int32_t cw = *reinterpret_cast<const int32_t*>(cf + 0x90u);
        if (cw <= 0 && env.allow_sidecar_io && g_orig_ir_mc_tick != nullptr) {
            using AcfCurWagesFn = int32_t (__thiscall*)(void*);
            int32_t calc_cw = reinterpret_cast<AcfCurWagesFn>(VA_DOF_ACF_GET_CUR_WAGES)(cf);
            if (calc_cw >= 0 && calc_cw < 500000000) cw = calc_cw;
        }
        st.current_wages_gbp = (cw >= 0) ? cw : 0;
    }
    res.balance_gbp       = st.balance_gbp;
    res.rem_tb_gbp        = st.rem_transfer_budget_gbp;
    res.wage_budget_gbp   = st.wage_budget_gbp;
    res.current_wages_gbp = st.current_wages_gbp;
    res.rem_tb_disp       = static_cast<double>(st.rem_transfer_budget_gbp) * env.money_disp_rate;

    // 3. Direct First-Team Squad Scan from TEAM + 0x80 StepArray + New Signing Wishlist Fulfillment Check!
    rt.u23_cand_count = 0;
    DofSquadRoleMetrics sq_m{};
    int age_sum = 0, age_cnt = 0;
    int32_t seen_u23_uids[DOF_MAX_U23_CANDS] = {};
    int32_t cur_sq_uids[64] = {};
    int16_t cur_sq_cas[64]  = {};
    uint8_t cur_sq_rgs[64]  = {};
    char    cur_sq_names[64][48] = {};
    int     cur_sq_n = 0;

    int16_t sq_cnt = *reinterpret_cast<const int16_t*>(human_team + 0x88u);
    if (sq_cnt > 0 && sq_cnt <= 128) {
        StepArray* sq_arr = reinterpret_cast<StepArray*>(const_cast<uint8_t*>(human_team + 0x80u));
        for (int16_t si = 0; si < sq_cnt; ++si) {
            const uint8_t* pers = reinterpret_cast<const uint8_t*>(get_array_elem(sq_arr, si));
            const uint8_t *iface = nullptr, *p = nullptr, *pl = nullptr, *np = nullptr;
            if (!dof_resolve_person_layout(pers, &iface, &p, &pl, &np) || !dof_is_heap_ptr(pl) || !dof_is_heap_ptr(iface)) continue;
            if ((*reinterpret_cast<const uint16_t*>(iface + 0x1Cu) & 0x0401u) != 0u) continue;

            int32_t puid    = *reinterpret_cast<const int32_t*>(iface + 0x14u);
            int16_t dob_day = *reinterpret_cast<const int16_t*>(p - 0xB8);
            int16_t dob_yr  = *reinterpret_cast<const int16_t*>(p - 0xB6);
            int age = (dob_yr >= 1950 && dob_yr <= cur_yr)
                    ? (static_cast<int>(cur_yr) - static_cast<int>(dob_yr) - (dob_day > cur_doy ? 1 : 0))
                    : 24;
            if (age < 15 || age > 48) age = 24;
            age_sum += age;
            age_cnt += 1;

            const uint8_t* pd = *reinterpret_cast<const uint8_t* const*>(pl + 0xACu);
            uint8_t rg = dof_role_group_from_pdata(pd);
            if (rg < 6u) sq_m.fit_count[rg]++;

            if (cur_sq_n < 64) {
                int16_t sq_ca = *reinterpret_cast<const int16_t*>(pl + 0x14u);
                if (sq_ca < 1 || sq_ca > 200) sq_ca = 80;
                cur_sq_uids[cur_sq_n] = puid;
                cur_sq_cas[cur_sq_n]  = sq_ca;
                cur_sq_rgs[cur_sq_n]  = rg;
                dof_read_person_name_from_p_utf8(p, puid, cur_sq_names[cur_sq_n], 48);
                cur_sq_n++;
            }

            if (age <= 23 && rt.u23_cand_count < DOF_MAX_U23_CANDS) {
                auto& uc = rt.u23_cands[rt.u23_cand_count];
                uc.person_uid     = puid;
                dof_read_person_name_from_p_utf8(p, puid, uc.name, sizeof(uc.name));
                uc.age            = static_cast<uint8_t>(age);
                uc.role_group     = rg;
                uc.morale         = pl[0x29u];
                uc.value_gbp      = *reinterpret_cast<const int32_t*>(pl + 0x1Cu);
                uc.player_ptr     = const_cast<uint8_t*>(pl);
                uc.person_sub_ptr = const_cast<uint8_t*>(iface);
                seen_u23_uids[rt.u23_cand_count++] = puid;
            }
        }
    }

    // 4. Single Fast Pass Over g_PERSON_DB (0x014EAA54 -> +0x04 StepArray!) for:
    //    (a) Club's Assistant Manager -> Head Coach (job_role at FULL_CONTRACT+0x45 & p-0x88)
    //    (b) Fallback squad / U23 players if TEAM+0x80 was empty
    //    (c) Loan Watch (club players with active LOAN_CONTRACT elsewhere)
    //    (d) UNBOUNDED Bosman Radar across ALL player contract vtables (FULL_CONTRACT 0x00EB3954,
    //        CONTRACT 0x010F006C, LEAGUE_CONTRACT 0x010D5DAC) with Pass 1 + small-club Pass 2 fallback!
    st.coach.present        = false;
    st.coach.np_ptr         = nullptr;
    rt.live_hc_person_ptr   = nullptr;
    rt.live_hc_contract_ptr = nullptr;
    rt.loan_count           = 0;

    // Stream ALL expiring players (ZERO 128-cap truncation!) into top-K strict + top-K fallback pools!
    static DofBosmanInput s_bos_strict[32];
    static int            s_bos_strict_sc[32];
    static DofBosmanInput s_bos_soft[32];
    static int            s_bos_soft_sc[32];
    int strict_n = 0, soft_n = 0;

    int16_t min_bos_ca   = (club_rep < 2500) ? 55 : ((club_rep < 4500) ? 72 : ((club_rep < 6500) ? 92 : 108));
    // Hard 15% cap of club's REAL weekly wage budget (e.g. Larne ~€30k/wk -> max target ~€4.5k/wk, never €12k/wk!)
    int32_t max_bos_wage = (st.wage_budget_gbp > 0)
                         ? std::max<int32_t>((st.wage_budget_gbp * 15) / 100, 150)
                         : ((club_rep < 3500) ? 1200 : 12000);
    int32_t soft_bos_wage= max_bos_wage;

    DofBosmanDiag bdiag{};
    bdiag.cur_year = cur_yr;
    bdiag.cur_doy  = cur_doy;

    auto insert_bos = [](DofBosmanInput* arr, int* sc_arr, int& cnt, int cap, const DofBosmanInput& cand, int sc) {
        int ins = -1;
        if (cnt < cap) {
            ins = cnt++;
        } else {
            int worst = 0;
            for (int k = 1; k < cnt; ++k) if (sc_arr[k] < sc_arr[worst]) worst = k;
            if (sc > sc_arr[worst]) ins = worst;
        }
        if (ins >= 0) {
            arr[ins]    = cand;
            sc_arr[ins] = sc;
        }
    };

    if (dof_is_heap_ptr(env.person_db)) {
        StepArray* parr = *reinterpret_cast<StepArray* const*>(reinterpret_cast<const uint8_t*>(env.person_db) + 0x04u);
        if (dof_is_heap_ptr(parr) && parr->count > 0 && parr->count <= 950000) {
            bdiag.total_persons = parr->count;
            for (int32_t i = 0; i < parr->count; ++i) {
                const uint8_t* raw_obj = reinterpret_cast<const uint8_t*>(get_array_elem(parr, i));
                const uint8_t *iface = nullptr, *p = nullptr, *pl = nullptr, *np = nullptr;
                if (!dof_resolve_person_layout(raw_obj, &iface, &p, &pl, &np) || !dof_is_heap_ptr(iface)) continue;
                if ((*reinterpret_cast<const uint16_t*>(iface + 0x1Cu) & 0x0401u) != 0u) continue;
                if (!dof_is_heap_ptr(p - 0xD8)) continue;

                int32_t puid = *reinterpret_cast<const int32_t*>(iface + 0x14u);
                if (puid == rt.live_human_uid && puid > 0) continue; // Skip user himself

                if (pl) bdiag.players++;

                int8_t c_cnt = *reinterpret_cast<const int8_t*>(p - 0x64);
                const uint8_t* const* c_arr = (c_cnt > 0 && c_cnt <= 8)
                    ? *reinterpret_cast<const uint8_t* const* const*>(p - 0x68) : nullptr;

                const uint8_t* cur_tm   = *reinterpret_cast<const uint8_t* const*>(p - 0x8C);
                uint8_t        pers_job = *reinterpret_cast<const uint8_t*>(p - 0x88);

                bool belongs_to_us = false;
                bool loaned_out    = false;
                const uint8_t* loan_club_ptr = nullptr;
                const uint8_t* player_ct     = nullptr;
                const uint8_t* our_ct        = nullptr;
                uint8_t        our_ct_job    = 0u;

                if (dof_is_heap_ptr(c_arr)) {
                    for (int8_t ci = 0; ci < c_cnt; ++ci) {
                        const uint8_t* ct = c_arr[ci];
                        if (!dof_is_heap_ptr(ct)) continue;
                        uintptr_t cvt = *reinterpret_cast<const uintptr_t*>(ct);
                        const uint8_t* org = *reinterpret_cast<const uint8_t* const*>(ct + 0x08u);
                        if (dof_is_player_contract_vt(cvt)) {
                            if (!player_ct || cvt == VA_DOF_VT_FULL_CONTRACT) player_ct = ct;
                            if (org == human_club) {
                                belongs_to_us = true;
                                our_ct        = ct;
                                our_ct_job    = (cvt == VA_DOF_VT_FULL_CONTRACT) ? ct[0x45u] : pers_job;
                            }
                        } else if (cvt == VA_DOF_VT_LOAN_CONTRACT && org != human_club && dof_is_heap_ptr(org)) {
                            loaned_out    = true;
                            loan_club_ptr = org;
                        }
                    }
                }
                if (pl && player_ct) bdiag.with_contract++;
                if (!belongs_to_us && cur_tm == human_team) {
                    belongs_to_us = true;
                }

                // (a) Head Coach (Assistant Manager: 0x14 Asst Mgr or 0x15 Player/Asst Mgr!)
                if (belongs_to_us && np && !st.coach.present && puid != st.sacked_coach_uid) {
                    uint8_t eff_job = our_ct_job ? our_ct_job : pers_job;
                    if ((eff_job & 0xFEu) == DOF_FM06_JOB_ASST_MGR) {
                        st.coach.present      = true;
                        st.coach.person_uid   = puid;
                        st.coach.raw_job_role = eff_job;
                        st.coach.np_ptr       = const_cast<uint8_t*>(np);
                        rt.live_hc_person_ptr = const_cast<uint8_t*>(iface);
                        rt.live_hc_contract_ptr = const_cast<uint8_t*>(our_ct);
                        dof_read_person_name_from_p_utf8(p, puid, st.coach.name, sizeof(st.coach.name));
                        st.coach.preferred_formation = np[0x12u];
                        const uint8_t* npd = *reinterpret_cast<const uint8_t* const*>(np + 0x3Cu);
                        if (dof_is_heap_ptr(npd)) {
                            st.coach.attacking          = dof_clamp_attr_1_20(npd[0x1Cu] ? npd[0x1Cu] : 11);
                            st.coach.directness         = dof_clamp_attr_1_20(npd[0x1Eu] ? npd[0x1Eu] : 10);
                            st.coach.pressing           = dof_clamp_attr_1_20(npd[0x24u] ? npd[0x24u] : 11);
                            st.coach.use_of_subs        = dof_clamp_attr_1_20(npd[0x27u] ? npd[0x27u] : 12);
                            st.coach.working_youngsters = dof_clamp_attr_1_20(npd[0x28u] ? npd[0x28u] : 12);
                            st.coach.man_management     = dof_clamp_attr_1_20(npd[0x3Au] ? npd[0x3Au] : 12);
                            st.coach.motivating         = dof_clamp_attr_1_20(npd[0x3Bu] ? npd[0x3Bu] : 12);
                            st.coach.tactical_knowledge = dof_clamp_attr_1_20(npd[0x3Du] ? npd[0x3Du] : 12);
                        } else {
                            st.coach.attacking = st.coach.pressing = 11;
                            st.coach.directness = 10;
                            st.coach.use_of_subs = st.coach.working_youngsters = 12;
                            st.coach.man_management = st.coach.motivating = st.coach.tactical_knowledge = 12;
                        }
                    }
                }

                // (b) Club's Players: Loan Watch + fallback U23 / Squad Age
                if (belongs_to_us && pl) {
                    int16_t dob_day = *reinterpret_cast<const int16_t*>(p - 0xB8);
                    int16_t dob_yr  = *reinterpret_cast<const int16_t*>(p - 0xB6);
                    int age = (dob_yr >= 1950 && dob_yr <= cur_yr)
                            ? (static_cast<int>(cur_yr) - static_cast<int>(dob_yr) - (dob_day > cur_doy ? 1 : 0))
                            : 24;
                    if (age < 15 || age > 48) age = 24;
                    const uint8_t* pd = *reinterpret_cast<const uint8_t* const*>(pl + 0xACu);
                    uint8_t rg = dof_role_group_from_pdata(pd);

                    if (loaned_out) {
                        if (rt.loan_count < DOF_MAX_LOAN_WATCH) {
                            auto& lw = rt.loans[rt.loan_count++];
                            memset(&lw, 0, sizeof(lw));
                            lw.person_uid     = puid;
                            lw.person_sub_ptr = const_cast<uint8_t*>(iface);
                            dof_read_person_name_from_p_utf8(p, puid, lw.name, sizeof(lw.name));
                            dof_read_club_name_utf8(loan_club_ptr, 0, lw.loan_club, sizeof(lw.loan_club));
                            lw.apps = 0; lw.minutes = 0; lw.avg_rating = 6.70f;
                            lw.low_minutes_alert = (st.matches_played >= 6 && lw.apps < 3);
                        }
                    } else {
                        if (sq_cnt <= 0) {
                            age_sum += age;
                            age_cnt += 1;
                            if (rg < 6u) sq_m.fit_count[rg]++;
                            if (cur_sq_n < 64) {
                                int16_t sq_ca = *reinterpret_cast<const int16_t*>(pl + 0x14u);
                                if (sq_ca < 1 || sq_ca > 200) sq_ca = 80;
                                cur_sq_uids[cur_sq_n] = puid;
                                cur_sq_cas[cur_sq_n]  = sq_ca;
                                cur_sq_rgs[cur_sq_n]  = rg;
                                dof_read_person_name_from_p_utf8(p, puid, cur_sq_names[cur_sq_n], 48);
                                cur_sq_n++;
                            }
                        }
                        if (age <= 23 && rt.u23_cand_count < DOF_MAX_U23_CANDS) {
                            bool dup = false;
                            for (int k = 0; k < rt.u23_cand_count; ++k) {
                                if (seen_u23_uids[k] == puid) { dup = true; break; }
                            }
                            if (!dup) {
                                auto& uc = rt.u23_cands[rt.u23_cand_count];
                                uc.person_uid     = puid;
                                dof_read_person_name_from_p_utf8(p, puid, uc.name, sizeof(uc.name));
                                uc.age            = static_cast<uint8_t>(age);
                                uc.role_group     = rg;
                                uc.morale         = pl[0x29u];
                                uc.value_gbp      = *reinterpret_cast<const int32_t*>(pl + 0x1Cu);
                                uc.player_ptr     = const_cast<uint8_t*>(pl);
                                uc.person_sub_ptr = const_cast<uint8_t*>(iface);
                                seen_u23_uids[rt.u23_cand_count++] = puid;
                            }
                        }
                    }
                }
                // (c) Bosman Radar: expiring <= 185 days across ALL player contract vtables!
                //     Binary-verified: CONTRACT+0x1C SI_DATE (+0x20 day, +0x22 year), +0x10 wage, pl+0x14 CA, pl+0x0E rep_world!
                else if (!belongs_to_us && pl && player_ct) {
                    int16_t exp_d  = *reinterpret_cast<const int16_t*>(player_ct + 0x20u);
                    int16_t exp_yr = *reinterpret_cast<const int16_t*>(player_ct + 0x22u);
                    if (exp_yr >= cur_yr && exp_yr <= cur_yr + 1 && exp_d >= 0 && exp_d <= 366) {
                        int32_t dleft = static_cast<int32_t>(exp_yr) * 365 + static_cast<int32_t>(exp_d) - abs_day;
                        if (dleft >= 0 && dleft <= 185) {
                            bdiag.exp_le_180++;
                            int16_t ca16 = *reinterpret_cast<const int16_t*>(pl + 0x14u);
                            if (ca16 < 1 || ca16 > 200) {
                                const uint8_t* pd2 = *reinterpret_cast<const uint8_t* const*>(pl + 0xACu);
                                if (dof_is_heap_ptr(pd2)) ca16 = static_cast<int16_t>(*reinterpret_cast<const uint16_t*>(pd2 + 0x04u));
                            }
                            if (ca16 >= 20 && ca16 <= 200) {
                                int16_t dob_yr = *reinterpret_cast<const int16_t*>(p - 0xB6);
                                int age = (dob_yr >= 1950 && dob_yr <= cur_yr) ? (cur_yr - dob_yr) : 25;
                                if (age >= 16 && age <= 36) {
                                    int32_t wage = *reinterpret_cast<const int32_t*>(player_ct + 0x10u);
                                    if (wage < 0 || wage > 2000000) wage = 0;
                                    // Binary-verified ACTUAL_PLAYER::vt[4] (0x00A5E6C0): [pl + 0x0E] = rep_world, [pl + 0x10] = rep_cur!
                                    int16_t rw = *reinterpret_cast<const int16_t*>(pl + 0x0Eu);
                                    if (rw <= 0 || rw > 10000) rw = *reinterpret_cast<const int16_t*>(pl + 0x10u);
                                    if (rw <= 0 || rw > 10000) rw = static_cast<int16_t>(ca16 * 40);

                                    bool pass_strict = (ca16 >= min_bos_ca && age >= 17 && age <= 35 &&
                                                        wage <= max_bos_wage && rw <= club_rep + 2200);
                                    bool pass_soft   = (!pass_strict && wage <= soft_bos_wage && rw <= club_rep + 4500);
                                    if (pass_strict || pass_soft) {
                                        DofBosmanInput bi{};
                                        bi.person_uid      = puid;
                                        dof_read_person_name_from_p_utf8(p, puid, bi.name, sizeof(bi.name));
                                        bi.age             = static_cast<uint8_t>(age);
                                        const uint8_t* pd  = *reinterpret_cast<const uint8_t* const*>(pl + 0xACu);
                                        bi.role_group      = dof_role_group_from_pdata(pd);
                                        static const char* kRgTag[6] = { "GK", "D", "DM", "M", "AM", "ST" };
                                        snprintf(bi.pos_tag, sizeof(bi.pos_tag), "%s", kRgTag[bi.role_group < 6u ? bi.role_group : 3u]);
                                        bi.weekly_wage_gbp = wage;
                                        bi.expiry_year     = exp_yr;
                                        bi.expiry_day      = exp_d;
                                        bi.ca_est          = ca16;
                                        bi.rep_world       = rw;
                                        bi.person_sub_ptr  = const_cast<uint8_t*>(iface);
                                        int sc = static_cast<int>(ca16) * 3 - age * 2;
                                        if (pass_strict) insert_bos(s_bos_strict, s_bos_strict_sc, strict_n, 32, bi, sc);
                                        else             insert_bos(s_bos_soft,   s_bos_soft_sc,   soft_n,   32, bi, sc);
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    st.squad_count = age_cnt;
    if (age_cnt > 0) {
        st.squad_avg_age = static_cast<float>(age_sum) / static_cast<float>(age_cnt);
    }

    // Dynamic Formation-Driven Coach Wishlist (auto-rebuilds on HC hire/change OR transfer window start Jan/Jul!)
    int cur_wl_win = (cur_mon == 1 || cur_mon == 7) ? (static_cast<int>(cur_yr) * 100 + cur_mon) : st.wishlist_window_key;
    bool hc_changed = st.coach.present &&
                      (st.wishlist_coach_uid != st.coach.person_uid || st.wishlist_coach_form != st.coach.preferred_formation);
    bool win_opened = (cur_mon == 1 || cur_mon == 7) && (st.wishlist_window_key != cur_wl_win);
    if (st.wishlist_count == 0 || !st.wishlist[0].description_ru[0] || hc_changed || win_opened) {
        DofHeadCoachInfo wl_hc = st.coach;
        if (!wl_hc.present) {
            wl_hc.preferred_formation = 18; // 4-2-3-1 sensible default (FM06 enum 18)
            wl_hc.attacking = 12; wl_hc.pressing = 12; wl_hc.directness = 11;
        }
        st.wishlist_count = dof_generate_coach_wishlist_pure(wl_hc, sq_m, st.wishlist);
        if (st.coach.present) {
            st.wishlist_coach_uid  = st.coach.person_uid;
            st.wishlist_coach_form = st.coach.preferred_formation;
        }
        st.wishlist_window_key = cur_wl_win;
        if ((hc_changed || win_opened) && env.allow_sidecar_io && g_dof_cfg.log_events) {
            log_newgame_diag("DOF_WISHLIST_REBUILT: hc=%s form=%s(%u) win_key=%d items=%d",
                             st.coach.present ? st.coach.name : "DEFAULT",
                             dof_formation_name(wl_hc.preferred_formation),
                             static_cast<unsigned>(wl_hc.preferred_formation), cur_wl_win, st.wishlist_count);
        }
    }

    // Live Coach Wishlist Fulfillment + Key Starter (Top-11 CA) Sale Conflict Check!
    if (cur_sq_n > 0) {
        if (rt.known_squad_club_uid == cuid && rt.known_squad_count > 0) {
            for (int si = 0; si < cur_sq_n; ++si) {
                bool was_known = false;
                for (int ki = 0; ki < rt.known_squad_count; ++ki) {
                    if (rt.known_squad_uids[ki] == cur_sq_uids[si]) { was_known = true; break; }
                }
                if (!was_known && cur_sq_uids[si] > 0) {
                    if (dof_check_wishlist_signing_pure(st.wishlist, st.wishlist_count, cur_sq_rgs[si], &st.coach_trust) > 0) {
                        bool ru = dof_is_ru_active();
                        snprintf(rt.last_toast, sizeof(rt.last_toast),
                                 ru ? "Пожелание тренера ВЫПОЛНЕНО (%s) — Доверие тренера +6!"
                                    : "Coach Wishlist FULFILLED (%s) — Head Coach Trust +6!",
                                 cur_sq_names[si]);
                        rt.last_toast_ms = GetTickCount();
                        if (env.allow_sidecar_io) {
                            log_newgame_diag("DOF_WISHLIST_FULFILLED: player=%s uid=%d rg=%u coach_trust=%d",
                                             cur_sq_names[si], cur_sq_uids[si], static_cast<unsigned>(cur_sq_rgs[si]), st.coach_trust);
                            dof_save_sidecar_state();
                        }
                    }
                }
            }
            // Upgrade 2.2: Detect unreplaced Top-11 CA key starter sale!
            char sold_name[48] = {};
            if (dof_detect_star_sale_conflict_pure(
                    rt.known_squad_uids, rt.known_squad_cas, rt.known_squad_rgs, rt.known_squad_names, rt.known_squad_count,
                    cur_sq_uids, cur_sq_rgs, cur_sq_n,
                    &st.coach_trust, &st.star_sale_conflict_pending, sold_name, sizeof(sold_name)) > 0) {
                bool ru = dof_is_ru_active();
                if (st.journal_count >= DOF_MAX_JOURNAL) {
                    memmove(st.journal, st.journal + 1, sizeof(DofJournalEntry) * (DOF_MAX_JOURNAL - 1));
                    st.journal_count = DOF_MAX_JOURNAL - 1;
                }
                auto& je = st.journal[st.journal_count++];
                memset(&je, 0, sizeof(je));
                je.abs_game_day = abs_day; je.year = cur_yr; je.month = static_cast<int8_t>(cur_mon); je.day = static_cast<int8_t>(cur_dom);
                snprintf(je.event_id, sizeof(je.event_id), "star_sale_conflict");
                char jl_b[128], jo_b[220];
                snprintf(jl_b, sizeof(jl_b), ru ? "Продажа лидера основы: %s" : "Key Starter Sold: %s", sold_name[0] ? sold_name : "Starter");
                snprintf(jo_b, sizeof(jo_b), ru ? "Позиция не закрыта — Доверие ГТ -6 (конфликт)" : "Position unreplaced — HC Trust -6 (conflict)");
                dof_utf8_copy_safe(je.choice_label, sizeof(je.choice_label), jl_b);
                dof_utf8_copy_safe(je.outcome_line, sizeof(je.outcome_line), jo_b);
                snprintf(rt.last_toast, sizeof(rt.last_toast), "%s — %s", jl_b, jo_b);
                rt.last_toast_ms = GetTickCount();
                if (env.allow_sidecar_io) {
                    log_newgame_diag("DOF_STAR_SALE_CONFLICT: player=%s coach_trust=%d", sold_name, st.coach_trust);
                    dof_save_sidecar_state();
                }
            }
        }
        rt.known_squad_club_uid = cuid;
        rt.known_squad_count    = cur_sq_n;
        memcpy(rt.known_squad_uids,  cur_sq_uids,  sizeof(int32_t) * static_cast<size_t>(cur_sq_n));
        memcpy(rt.known_squad_cas,   cur_sq_cas,   sizeof(int16_t) * static_cast<size_t>(cur_sq_n));
        memcpy(rt.known_squad_rgs,   cur_sq_rgs,   sizeof(uint8_t) * static_cast<size_t>(cur_sq_n));
        memcpy(rt.known_squad_names, cur_sq_names, sizeof(cur_sq_names[0]) * static_cast<size_t>(cur_sq_n));
    }

    // Upgrade 2.3: End-of-Season Verdict & DoF Grade (S / A / B / C / F) on June 1 (idempotent per season!)
    if (cur_mon == 6 && cur_dom >= 1 && st.last_season_review_year != cur_yr && st.matches_played >= 5) {
        st.last_season_review_year = cur_yr;
        st.last_season_review = dof_evaluate_season_grade_pure(
            cur_yr, g_dof_cfg.club_profile, st.club_name,
            st.matches_played, st.points_earned, st.squad_avg_age,
            st.season_buys_gbp, st.season_sales_gbp,
            st.transfers, st.transfer_count, st.projects,
            st.rem_transfer_budget_gbp, st.season_transfer_budget_gbp,
            env.allow_sidecar_io ? &g_dof_hof : nullptr);
        if (st.last_season_review.budget_bonus_gbp > 0 &&
            dof_is_heap_ptr(rt.live_cf_ptr) &&
            dof_is_club_finance_vt(*reinterpret_cast<const uintptr_t*>(rt.live_cf_ptr))) {
            uint8_t* cf_w = reinterpret_cast<uint8_t*>(rt.live_cf_ptr);
            int32_t* p_rtb = reinterpret_cast<int32_t*>(cf_w + 0x1Cu);
            int32_t* p_stb = reinterpret_cast<int32_t*>(cf_w + 0x20u);
            *p_rtb = dof_clamp_money_gbp(static_cast<int64_t>(*p_rtb) + st.last_season_review.budget_bonus_gbp);
            *p_stb = dof_clamp_money_gbp(static_cast<int64_t>(*p_stb) + st.last_season_review.budget_bonus_gbp);
            st.rem_transfer_budget_gbp    = *p_rtb;
            st.season_transfer_budget_gbp = *p_stb;
        }
        if (env.allow_sidecar_io) {
            log_newgame_diag("DOF_SEASON_REVIEW: yr=%d grade=%c score=%d bonus_pct=+%d%% bonus_gbp=%d",
                             static_cast<int>(cur_yr), st.last_season_review.grade_char,
                             st.last_season_review.score_0_100, st.last_season_review.budget_bonus_pct,
                             st.last_season_review.budget_bonus_gbp);
            dof_save_sidecar_state();
            dof_save_career_hof();
        }
    }

    // Transfer Window Close Audit (Sep 1 / Feb 1): unfulfilled critical Wishlist requests lower Head Coach Trust!
    if ((cur_mon == 9 && cur_dom >= 1 && cur_dom <= 7) || (cur_mon == 2 && cur_dom >= 1 && cur_dom <= 7)) {
        int wkey = static_cast<int>(cur_yr) * 10 + ((cur_mon == 9) ? 1 : 2);
        if (st.last_window_audit_key != wkey && st.wishlist_count > 0) {
            st.last_window_audit_key = wkey;
            int open_crit = dof_apply_window_close_wishlist_penalty_pure(st.wishlist, st.wishlist_count, &st.coach_trust);
            if (open_crit > 0 && env.allow_sidecar_io) {
                log_newgame_diag("DOF_WISHLIST_WINDOW_PENALTY: date=%d-%02d-%02d open_crit=%d coach_trust=%d",
                                 static_cast<int>(cur_yr), cur_mon, cur_dom, open_crit, st.coach_trust);
                dof_save_sidecar_state();
            }
        }
    }

    // Merge strict + soft fallback pools and run final ranked Bosman filter!
    static DofBosmanInput s_bos_merged[64];
    int merged_n = 0;
    for (int k = 0; k < strict_n && merged_n < 64; ++k) s_bos_merged[merged_n++] = s_bos_strict[k];
    for (int k = 0; k < soft_n   && merged_n < 64; ++k) s_bos_merged[merged_n++] = s_bos_soft[k];

    rt.bosman_count = dof_filter_bosman_radar_pure(
        s_bos_merged, merged_n, abs_day, max_bos_wage, club_rep,
        st.wishlist, st.wishlist_count, rt.bosman, DOF_MAX_BOSMAN, true);
    bdiag.passed_filter = rt.bosman_count;
    rt.last_bosman_diag = bdiag;
    res.bosman_diag     = bdiag;

    rt.live_bound_ok   = true;
    res.hc_found       = st.coach.present;
    res.squad_count    = st.squad_count;
    res.u23_count      = rt.u23_cand_count;
    res.wishlist_count = st.wishlist_count;
    res.bosman_count   = rt.bosman_count;
    res.loan_count     = rt.loan_count;

    // Mandatory diagnostic proof log lines whenever club / Head Coach binds or Refresh Radar clicked!
    bool should_log_bind = (rt.last_logged_bind_club != cuid || rt.last_logged_bind_hc != st.coach.person_uid);
    if (env.allow_sidecar_io && (should_log_bind || rt.force_bosman_diag_log)) {
        rt.last_logged_bind_club = cuid;
        rt.last_logged_bind_hc   = st.coach.person_uid;
        rt.force_bosman_diag_log = false;
        log_newgame_diag("DOF_LIVE_BIND: human=1 club=%s(uid=%d) hc=%s(role=0x%02X) squad=%d u23=%d wishlist=%d bosman=%d loans=%d bal=%.2fM rem_tb=%.2fM(disp=%.2fM) wbud=%d cur_wages=%d",
                         st.club_name, cuid,
                         st.coach.present ? st.coach.name : "NONE",
                         static_cast<unsigned>(st.coach.present ? st.coach.raw_job_role : 0u),
                         res.squad_count, res.u23_count, res.wishlist_count, res.bosman_count, res.loan_count,
                         static_cast<double>(res.balance_gbp) / 1e6,
                         static_cast<double>(res.rem_tb_gbp) / 1e6, res.rem_tb_disp / 1e6,
                         res.wage_budget_gbp, res.current_wages_gbp);
        log_newgame_diag("DOF_BOSMAN_DIAG: total_persons=%d players=%d with_contract=%d cur_date=%d-%d exp_le_180=%d passed_filter=%d",
                         bdiag.total_persons, bdiag.players, bdiag.with_contract,
                         static_cast<int>(bdiag.cur_year), static_cast<int>(bdiag.cur_doy),
                         bdiag.exp_le_180, bdiag.passed_filter);
    }

    // Evaluate contextual dilemmas once per in-game day (strictly real triggers + anti-spam cooldowns!)
    if (env.allow_events && abs_day != rt.last_sync_day && st.active_event_idx < 0 && g_dof_evdb.loaded) {
        rt.last_sync_day = abs_day;
        DofTriggerSnapshot snap{};
        snap.abs_game_day         = abs_day;
        snap.month                = cur_mon;
        snap.day_of_month         = cur_dom;
        snap.club_profile         = g_dof_cfg.club_profile;
        snap.matches_played       = st.matches_played;
        snap.winless_streak       = st.winless_streak;
        snap.win_streak           = st.win_streak;
        snap.xg_minus_goals_10    = st.xg_for_10 - st.goals_for_10;
        snap.goals_per_match_10   = (st.matches_played > 0) ? (st.goals_for_10 / 5.0f) : 1.5f;
        for (int i = 0; i < DOF_MAX_PROJECTS; ++i) {
            if (st.projects[i].active && st.projects[i].ignored_streak > snap.project_ignored_max) {
                snap.project_ignored_max = st.projects[i].ignored_streak;
            }
        }
        for (int i = 0; i < st.wishlist_count; ++i) {
            if (st.wishlist[i].active && !st.wishlist[i].fulfilled) snap.unfilled_wishlist++;
        }
        for (int i = 0; i < st.transfer_count; ++i) {
            if (st.transfers[i].grade == DOF_GRADE_FLOP) snap.flop_signings++;
        }
        for (int i = 0; i < rt.loan_count; ++i) {
            if (rt.loans[i].low_minutes_alert) snap.low_min_loanees++;
        }
        snap.net_spend_gbp         = st.season_buys_gbp - st.season_sales_gbp;
        snap.transfer_surplus_gbp  = st.rem_transfer_budget_gbp;
        snap.has_head_coach        = st.coach.present;
        snap.points_earned         = st.points_earned;
        snap.club_rep              = club_rep;
        snap.board_pressure        = st.board_pressure;
        snap.dressing_room         = st.dressing_room;
        snap.active_projects_count = (st.projects[0].active ? 1 : 0) + (st.projects[1].active ? 1 : 0);
        snap.star_sale_conflict    = st.star_sale_conflict_pending;
        snap.in_european_comp      = (club_rep >= 6200);

        int picked = dof_pick_eligible_event_pure(
            g_dof_evdb, snap, st.last_any_event_day,
            st.last_event_days, DOF_MAX_EVENTS, g_dof_cfg.global_event_cd_days);
        if (picked >= 0) {
            st.active_event_idx = picked;
            bool ru = dof_is_ru_active();
            snprintf(rt.last_toast, sizeof(rt.last_toast),
                     ru ? "Новая дилемма спортдира: %s (F9 / Ctrl+Shift+D)"
                        : "New DoF Dilemma: %s (F9 / Ctrl+Shift+D)",
                     dof_ev_title(g_dof_evdb.events[picked], ru));
            rt.last_toast_ms = GetTickCount();
            if (g_dof_cfg.log_events) {
                log_newgame_diag("DOF_EVENT_TRIGGERED: id=%s cat=%s day=%d",
                                 g_dof_evdb.events[picked].id,
                                 dof_cat_name(g_dof_evdb.events[picked].category), abs_day);
            }
        }
    }
    return res;
}

static void __cdecl dof_sync_live_club_inner(void* /*unused*/) {
    if (!g_dof_cfg.active) return;
    DofLiveScanEnv env{};
    env.team_db          = *reinterpret_cast<void* const*>(VA_DOF_TEAM_DB_PTR);
    env.person_db        = *reinterpret_cast<void* const*>(VA_DOF_PERSON_DB_PTR);
    env.game_date_u32    = *reinterpret_cast<const uint32_t*>(VA_DOF_GAME_DATE_U32);
    env.money_disp_rate  = dof_get_live_money_rate();
    env.allow_sidecar_io = true;
    env.allow_events     = true;
    dof_sync_live_club_core(env, g_dof_state, g_dof_rt);
}

// -----------------------------------------------------------------------------
// 4B. Display-Only Role Override Hooks (VEH-guarded, Mode=dof ONLY, 0 raw mutations!)
// -----------------------------------------------------------------------------
using DofPersonGetPropFn   = uint8_t (__thiscall*)(void* prop_this, uint32_t fourcc, void* out_var);
using DofContractGetPropFn = uint8_t (__thiscall*)(void* ct_this,   uint32_t fourcc, void* out_var);
using DofFormatJobTitleFn  = void*   (__cdecl*)(void* out_si_str, uint32_t job_u32, uint8_t ignore_pl, uint8_t short_flag, void* team_ptr);
using DofJobSortOrderFn    = int32_t (__cdecl*)(uint32_t job_u32);

static DofPersonGetPropFn   g_orig_dof_person_get_prop   = nullptr;
static DofContractGetPropFn g_orig_dof_contract_get_prop = nullptr;
static DofFormatJobTitleFn  g_orig_dof_format_job_title  = nullptr;
static DofJobSortOrderFn    g_orig_dof_job_sort_order    = nullptr;

static StaticSiStringData g_dof_role_sdata[6];
static StaticSiString     g_dof_role_si_str[6];
static bool               g_dof_role_si_inited = false;
static bool               g_dof_role_si_ru     = false;

static void dof_init_role_static_strings(bool is_ru) {
    if (g_dof_role_si_inited && g_dof_role_si_ru == is_ru) return;
    g_dof_role_si_inited = true;
    g_dof_role_si_ru     = is_ru;
    const wchar_t* strs[6] = {
        dof_format_display_role_wstr_pure(true, DOF_DISPLAY_SENTINEL_DOF,   is_ru, false),
        dof_format_display_role_wstr_pure(true, DOF_DISPLAY_SENTINEL_DOF,   is_ru, true),
        dof_format_display_role_wstr_pure(true, DOF_DISPLAY_SENTINEL_HC,    is_ru, false),
        dof_format_display_role_wstr_pure(true, DOF_DISPLAY_SENTINEL_HC,    is_ru, true),
        dof_format_display_role_wstr_pure(true, DOF_DISPLAY_SENTINEL_OWNER, is_ru, false),
        dof_format_display_role_wstr_pure(true, DOF_DISPLAY_SENTINEL_OWNER, is_ru, true),
    };
    for (int i = 0; i < 6; ++i) {
        const wchar_t* w = strs[i] ? strs[i] : L"";
        uint16_t len = static_cast<uint16_t>(wcslen(w));
        g_dof_role_sdata[i].ref_cnt  = 0xFFFFu;
        g_dof_role_sdata[i].pool_idx = 0u;
        g_dof_role_sdata[i].len      = len;
        g_dof_role_sdata[i].cap      = static_cast<uint16_t>(len + 1u);
        g_dof_role_sdata[i].wbuf     = w;
        g_dof_role_si_str[i].vtbl0   = static_cast<uint32_t>(VA_SI_STR_VTBL0);
        g_dof_role_si_str[i].vtbl4   = static_cast<uint32_t>(VA_SI_STR_VTBL4);
        g_dof_role_si_str[i].data    = &g_dof_role_sdata[i];
        g_dof_role_si_str[i].pad     = 0u;
    }
}

static inline void dof_write_variant_u8_native(void* out_var, uint8_t val) {
    alignas(8) uint8_t tmp_var[64] = {};
    using VarCtorU8Fn = void* (__thiscall*)(void*, uint32_t);
    using VarAssignFn = void* (__thiscall*)(void*, const void*);
    using VarDtorFn   = void  (__thiscall*)(void*);
    reinterpret_cast<VarCtorU8Fn>(VA_DOF_VARIANT_CTOR_U8)(tmp_var, static_cast<uint32_t>(val));
    reinterpret_cast<VarAssignFn>(VA_DOF_VARIANT_ASSIGN)(out_var, tmp_var);
    reinterpret_cast<VarDtorFn>(VA_DOF_VARIANT_DTOR)(tmp_var);
}

struct DofPropRoleOverrideCtx {
    void*    obj;
    void*    out_var;
    bool     is_contract;
};

static void __cdecl dof_apply_role_override_inner(void* raw) {
    auto* c = reinterpret_cast<DofPropRoleOverrideCtx*>(raw);
    if (!c || !is_plausible_ptr(c->obj) || !is_plausible_ptr(c->out_var)) return;

    DofRoleSubject subj = DOF_SUBJ_OTHER;
    DofRoleSubject hum_subj = (g_dof_cfg.career_mode == DOF_CAREER_OWNER) ? DOF_SUBJ_HUMAN_OWNER : DOF_SUBJ_HUMAN_DOF;
    if (c->is_contract) {
        if (c->obj == g_dof_rt.live_human_contract_ptr && g_dof_rt.live_human_contract_ptr != nullptr) {
            subj = hum_subj;
        } else if (g_dof_state.coach.present && c->obj == g_dof_rt.live_hc_contract_ptr && g_dof_rt.live_hc_contract_ptr != nullptr) {
            subj = DOF_SUBJ_CLUB_ASSISTANT;
        }
    } else {
        // PERSON_PROPERTIES* this_ptr == person_iface + 4 (verified at 0x008B73D4!)
        const uint8_t* iface = reinterpret_cast<const uint8_t*>(c->obj) - 4;
        if (!is_plausible_ptr(iface)) return;
        uintptr_t vt = *reinterpret_cast<const uintptr_t*>(iface);
        if (vt == VA_DOF_VT_HUMAN_NP_PERSON ||
            (g_dof_rt.live_human_person_ptr != nullptr && iface == g_dof_rt.live_human_person_ptr)) {
            subj = hum_subj;
        } else if (g_dof_state.coach.present &&
                   ((g_dof_rt.live_hc_person_ptr != nullptr && iface == g_dof_rt.live_hc_person_ptr) ||
                    (g_dof_state.coach.person_uid > 0 && *reinterpret_cast<const int32_t*>(iface + 0x14u) == g_dof_state.coach.person_uid))) {
            subj = DOF_SUBJ_CLUB_ASSISTANT;
        }
    }

    if (subj != DOF_SUBJ_OTHER) {
        uint8_t sentinel = dof_map_display_job_byte_pure(true, subj, 0u);
        if (sentinel == DOF_DISPLAY_SENTINEL_DOF || sentinel == DOF_DISPLAY_SENTINEL_HC || sentinel == DOF_DISPLAY_SENTINEL_OWNER) {
            dof_write_variant_u8_native(c->out_var, sentinel);
        }
    }
}

static uint8_t __fastcall hook_dof_person_get_prop(void* prop_this, void* /*edx*/, uint32_t fourcc, void* out_var) {
    uint8_t ok = g_orig_dof_person_get_prop ? g_orig_dof_person_get_prop(prop_this, fourcc, out_var) : 0u;
    if (ok && g_dof_cfg.active && fourcc == 0x50636A6Fu /* 'Pcjo' */ && is_plausible_ptr(out_var)) {
        DofPropRoleOverrideCtx ctx{ prop_this, out_var, false };
        run_guarded_call(&dof_apply_role_override_inner, &ctx);
    }
    return ok;
}

static uint8_t __fastcall hook_dof_contract_get_prop(void* ct_this, void* /*edx*/, uint32_t fourcc, void* out_var) {
    uint8_t ok = g_orig_dof_contract_get_prop ? g_orig_dof_contract_get_prop(ct_this, fourcc, out_var) : 0u;
    if (ok && g_dof_cfg.active && fourcc == 0x436A6F62u /* 'Cjob' */ && is_plausible_ptr(out_var)) {
        DofPropRoleOverrideCtx ctx{ ct_this, out_var, true };
        run_guarded_call(&dof_apply_role_override_inner, &ctx);
    }
    return ok;
}

static void* __cdecl hook_dof_format_job_title(void* out_si_str, uint32_t job_u32,
                                               uint8_t ignore_pl, uint8_t short_flag, void* team_ptr) {
    uint8_t job = static_cast<uint8_t>(job_u32 & 0xFFu);
    if (g_dof_cfg.active &&
        (job == DOF_DISPLAY_SENTINEL_DOF || job == DOF_DISPLAY_SENTINEL_HC || job == DOF_DISPLAY_SENTINEL_OWNER) &&
        is_plausible_ptr(out_si_str)) {
        using SiCtorEmptyFn = void* (__thiscall*)(void*);
        reinterpret_cast<SiCtorEmptyFn>(VA_DOF_SI_STR_CTOR_EMPTY)(out_si_str);
        bool is_ru = dof_is_ru_active();
        dof_init_role_static_strings(is_ru);
        int slot = (job == DOF_DISPLAY_SENTINEL_OWNER) ? (short_flag ? 5 : 4)
                 : ((job == DOF_DISPLAY_SENTINEL_DOF)  ? (short_flag ? 1 : 0) : (short_flag ? 3 : 2));
        reinterpret_cast<FmStrAssignFn>(VA_FM_STR_ASSIGN)(out_si_str, &g_dof_role_si_str[slot]);
        return out_si_str;
    }
    return g_orig_dof_format_job_title
         ? g_orig_dof_format_job_title(out_si_str, job_u32, ignore_pl, short_flag, team_ptr)
         : out_si_str;
}

static int32_t __cdecl hook_dof_job_sort_order(uint32_t job_u32) {
    uint8_t job = static_cast<uint8_t>(job_u32 & 0xFFu);
    if (g_dof_cfg.active) {
        if (job == DOF_DISPLAY_SENTINEL_OWNER) return 0x58; // Club Owner / President sort rank
        if (job == DOF_DISPLAY_SENTINEL_DOF)   return 0x50; // Director of Football sort rank
        if (job == DOF_DISPLAY_SENTINEL_HC)    return 0x32; // Manager / Head Coach sort rank
    }
    return g_orig_dof_job_sort_order ? g_orig_dof_job_sort_order(job_u32) : 0;
}

static void dof_ensure_role_hooks_installed() {
    if (g_dof_rt.role_hooks_installed) return;
    g_dof_rt.role_hooks_installed = true;

    static const uint8_t exp_pprop[6] = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
    static const uint8_t exp_cprop[6] = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
    static const uint8_t exp_fmt[7]   = { 0x6A, 0xFF, 0x68, 0xC1, 0x37, 0xDE, 0x00 };
    static const uint8_t exp_sort[6]  = { 0x8B, 0x4C, 0x24, 0x04, 0x8A, 0xD1 };

    g_orig_dof_person_get_prop = reinterpret_cast<DofPersonGetPropFn>(
        install_hook(VA_DOF_PERSON_GET_PROP, exp_pprop, sizeof(exp_pprop),
                     reinterpret_cast<void*>(&hook_dof_person_get_prop), true));
    g_orig_dof_contract_get_prop = reinterpret_cast<DofContractGetPropFn>(
        install_hook(VA_DOF_CONTRACT_GET_PROP, exp_cprop, sizeof(exp_cprop),
                     reinterpret_cast<void*>(&hook_dof_contract_get_prop), true));
    g_orig_dof_format_job_title = reinterpret_cast<DofFormatJobTitleFn>(
        install_hook(VA_DOF_FORMAT_JOB_TITLE, exp_fmt, sizeof(exp_fmt),
                     reinterpret_cast<void*>(&hook_dof_format_job_title), true));
    g_orig_dof_job_sort_order = reinterpret_cast<DofJobSortOrderFn>(
        install_hook(VA_DOF_JOB_SORT_ORDER, exp_sort, sizeof(exp_sort),
                     reinterpret_cast<void*>(&hook_dof_job_sort_order), true));

    int cnt = (g_orig_dof_person_get_prop ? 1 : 0) + (g_orig_dof_contract_get_prop ? 1 : 0) +
              (g_orig_dof_format_job_title ? 1 : 0) + (g_orig_dof_job_sort_order ? 1 : 0);
    g_dof_rt.hooks_installed = static_cast<uint32_t>(cnt);
    log_newgame_diag("DOF_ROLE_DISPLAY_HOOKS: installed %d/4 (Pcjo=%d Cjob=%d Fmt=%d Sort=%d; raw job_role=READ_ONLY)",
                     cnt, g_orig_dof_person_get_prop ? 1 : 0, g_orig_dof_contract_get_prop ? 1 : 0,
                     g_orig_dof_format_job_title ? 1 : 0, g_orig_dof_job_sort_order ? 1 : 0);
}

// -----------------------------------------------------------------------------
// 4C. Dilemma Choice & Soft Coach Sacking (2-Click Safe, Zero Contract Corruption!)
// -----------------------------------------------------------------------------
static void dof_apply_event_choice_inner(void* raw_idx) {
    int opt_idx = static_cast<int>(reinterpret_cast<intptr_t>(raw_idx));
    int ev_idx  = g_dof_state.active_event_idx;
    if (ev_idx < 0 || ev_idx >= g_dof_evdb.count) return;
    const auto& ev = g_dof_evdb.events[ev_idx];
    if (opt_idx < 0 || opt_idx >= ev.option_count) return;
    const auto& opt = ev.options[opt_idx];
    bool ru = dof_is_ru_active();

    DofMutableTargets tgt{};
    tgt.board_pressure   = &g_dof_state.board_pressure;
    tgt.coach_trust      = &g_dof_state.coach_trust;
    tgt.dressing_room    = &g_dof_state.dressing_room;
    tgt.board_confidence = &g_dof_state.board_confidence;
    tgt.fan_confidence   = &g_dof_state.fan_confidence;

    if (g_dof_state.coach.present && is_plausible_ptr(g_dof_state.coach.np_ptr)) {
        uint8_t* npd = *reinterpret_cast<uint8_t* const*>(reinterpret_cast<uint8_t*>(g_dof_state.coach.np_ptr) + 0x3Cu);
        if (is_plausible_ptr(npd)) {
            tgt.coach_attacking  = npd + 0x1Cu;
            tgt.coach_directness = npd + 0x1Eu;
            tgt.coach_pressing   = npd + 0x24u;
            tgt.coach_use_subs   = npd + 0x27u;
        }
    }
    if (g_dof_rt.u23_cand_count > 0 && is_plausible_ptr(g_dof_rt.u23_cands[0].player_ptr)) {
        uint8_t* pl = reinterpret_cast<uint8_t*>(g_dof_rt.u23_cands[0].player_ptr);
        tgt.player_morale = pl + 0x29u;
    }
    if (is_plausible_ptr(g_dof_rt.live_cf_ptr) &&
        dof_is_club_finance_vt(*reinterpret_cast<const uintptr_t*>(g_dof_rt.live_cf_ptr))) {
        uint8_t* cf = reinterpret_cast<uint8_t*>(g_dof_rt.live_cf_ptr);
        tgt.rem_transfer_budget    = reinterpret_cast<int32_t*>(cf + 0x1Cu);
        tgt.season_transfer_budget = reinterpret_cast<int32_t*>(cf + 0x20u);
        tgt.wage_budget            = reinterpret_cast<int32_t*>(cf + 0x88u);
    }

    char out_line[224] = {};
    dof_apply_event_effects_clamped(opt, tgt, out_line, sizeof(out_line), ru);

    uint32_t gdate = *reinterpret_cast<const uint32_t*>(VA_DOF_GAME_DATE_U32);
    int16_t yr = 2024; int mon = 8, dom = 1; int32_t abs_day = 2024 * 365 + 220;
    dof_decode_fm_date(gdate, &yr, &mon, &dom, &abs_day);
    g_dof_state.last_any_event_day      = abs_day;
    g_dof_state.last_event_days[ev_idx] = abs_day;
    if (strcmp(ev.trigger, "star_sale_conflict") == 0) g_dof_state.star_sale_conflict_pending = false;
    g_dof_state.active_event_idx        = -1;

    if (g_dof_state.journal_count >= DOF_MAX_JOURNAL) {
        memmove(g_dof_state.journal, g_dof_state.journal + 1, sizeof(DofJournalEntry) * (DOF_MAX_JOURNAL - 1));
        g_dof_state.journal_count = DOF_MAX_JOURNAL - 1;
    }
    auto& je = g_dof_state.journal[g_dof_state.journal_count++];
    memset(&je, 0, sizeof(je));
    je.abs_game_day = abs_day;
    je.year = yr; je.month = static_cast<int8_t>(mon); je.day = static_cast<int8_t>(dom);
    snprintf(je.event_id, sizeof(je.event_id), "%s", ev.id);
    dof_utf8_copy_safe(je.choice_label, sizeof(je.choice_label), dof_opt_label(opt, ru));
    dof_utf8_copy_safe(je.outcome_line, sizeof(je.outcome_line), out_line);

    g_dof_hof.decisions_logged++;
    snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast), ru ? "Применено: %s" : "Applied: %s", out_line);
    g_dof_rt.last_toast_ms = GetTickCount();
    dof_save_sidecar_state();
    dof_save_career_hof();

    if (g_dof_cfg.log_events) {
        log_newgame_diag("DOF_EVENT_RESOLVED: id=%s opt=%d B=%d C=%d DR=%d",
                         ev.id, opt_idx, g_dof_state.board_pressure, g_dof_state.coach_trust, g_dof_state.dressing_room);
    }
}

static void dof_apply_event_choice_live(int opt_idx) {
    run_guarded_call(&dof_apply_event_choice_inner, reinterpret_cast<void*>(static_cast<intptr_t>(opt_idx)));
    dof_sync_standalone_ui(true);
}

// -----------------------------------------------------------------------------
// 4C-2. Real Native Head Coach Sacking (0x007DD0D0 CONTRACT_MANAGER::release_person_on_free)
//       + Clamped Compensation Deduction + 6-Match Board Shield ("Щит спортдира")
// -----------------------------------------------------------------------------
struct DofSackOutcome {
    bool    terminated_native;
    int32_t comp_gbp;
    int     board_shield_matches;
    bool    caretaker_active;
    char    old_hc_name[80];
};

static inline int32_t dof_calc_clamped_comp_pure(int32_t weekly_wage_gbp, int32_t days_remaining) {
    if (weekly_wage_gbp <= 0 || days_remaining <= 0) return 0;
    if (days_remaining > 365 * 5) days_remaining = 365 * 5;
    int64_t comp = (static_cast<int64_t>(weekly_wage_gbp) * static_cast<int64_t>(days_remaining)) / 7LL;
    if (comp < 0) comp = 0;
    if (comp > 10000000LL) comp = 10000000LL;
    return static_cast<int32_t>(comp);
}

// Pure testable sacking state transition (shared between live native sack AND Test 102!)
static inline DofSackOutcome dof_sack_coach_apply_state_pure(DofSaveState& st,
                                                             int32_t* io_club_balance_gbp,
                                                             bool native_contract_removed,
                                                             int32_t comp_gbp,
                                                             bool deduct_if_mock) {
    DofSackOutcome out{};
    if (!st.coach.present) return out;
    snprintf(out.old_hc_name, sizeof(out.old_hc_name), "%s", st.coach.name);
    if (comp_gbp < 0) comp_gbp = 0;
    if (comp_gbp > 10000000) comp_gbp = 10000000;

    if (deduct_if_mock && io_club_balance_gbp) {
        *io_club_balance_gbp -= comp_gbp;
        st.balance_gbp = *io_club_balance_gbp;
    }

    st.sacked_coach_uid        = st.coach.person_uid;
    st.coach.present           = false;
    st.coach.np_ptr            = nullptr;
    st.coach.warn_matches_left = 0;
    st.caretaker_matches_used  = 0;
    st.board_shield_matches    = 6; // 6-match "Щит спортдира" rebuild buffer!
    st.coach_trust             = 50;
    st.board_pressure          = dof_clamp_0_100(st.board_pressure + 4);
    st.dressing_room           = dof_clamp_0_100(st.dressing_room - 6);

    out.terminated_native    = native_contract_removed;
    out.comp_gbp             = comp_gbp;
    out.board_shield_matches = st.board_shield_matches;
    out.caretaker_active     = !st.coach.present;
    return out;
}

struct DofNativeSackCtx {
    void*   hc_person_iface;
    void*   hc_contract;
    void*   cf_ptr;
    int32_t comp_gbp;
    bool    native_ok;
};

static void __cdecl dof_sack_coach_native_inner(void* raw) {
    auto* c = reinterpret_cast<DofNativeSackCtx*>(raw);
    c->native_ok = false;
    c->comp_gbp  = 0;
    if (!dof_is_heap_ptr(c->hc_person_iface) || g_orig_ir_mc_tick == nullptr) return;

    // 1. Compute exact native remaining contract compensation via 0x007C0030(PERSON*)!
    using CalcCompFn = int32_t (__cdecl*)(void* person_iface);
    int32_t raw_comp = reinterpret_cast<CalcCompFn>(VA_DOF_CALC_COMP)(c->hc_person_iface);
    if (raw_comp <= 0 && dof_is_heap_ptr(c->hc_contract)) {
        int32_t wage   = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(c->hc_contract) + 0x10u);
        int16_t exp_d  = *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(c->hc_contract) + 0x20u);
        int16_t exp_yr = *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(c->hc_contract) + 0x22u);
        uint32_t gd = *reinterpret_cast<const uint32_t*>(VA_DOF_GAME_DATE_U32);
        int32_t abs_cur = 0; dof_decode_fm_date(gd, nullptr, nullptr, nullptr, &abs_cur);
        int32_t dleft = static_cast<int32_t>(exp_yr) * 365 + static_cast<int32_t>(exp_d) - abs_cur;
        raw_comp = dof_calc_clamped_comp_pure(wage, dleft);
    }
    if (raw_comp < 0) raw_comp = 0;
    if (raw_comp > 10000000) raw_comp = 10000000;
    c->comp_gbp = raw_comp;

    // 2. Execute FM 2006's real native staff contract termination (0x007DD0D0 -> 0x007C5010):
    //    - Removes Head Coach from Club Staff & coaching duties
    //    - Clears contract -> turns them into a real Free Agent
    //    - Deducts `comp_gbp` from ACTUAL_CLUB_FINANCE via vt[+0x64]
    //    - Posts native FM 2006 release news item!
    using TerminateContractFn = void (__thiscall*)(void* cmgr, void* person_iface, void* team_or_null, uint8_t show_news, int32_t comp_override);
    reinterpret_cast<TerminateContractFn>(VA_DOF_TERMINATE_CONTRACT)(
        reinterpret_cast<void*>(VA_DOF_CONTRACT_MGR),
        c->hc_person_iface,
        nullptr,
        1u,
        c->comp_gbp);
    c->native_ok = true;
}

static void dof_sack_coach_safe() {
    if (!g_dof_state.coach.present) return;
    bool ru = dof_is_ru_active();

    DofNativeSackCtx nctx{};
    nctx.hc_person_iface = g_dof_rt.live_hc_person_ptr;
    nctx.hc_contract     = g_dof_rt.live_hc_contract_ptr;
    nctx.cf_ptr          = g_dof_rt.live_cf_ptr;

    bool native_ok = false;
    if (dof_is_heap_ptr(nctx.hc_person_iface) && g_orig_ir_mc_tick != nullptr) {
        if (run_guarded_call(&dof_sack_coach_native_inner, &nctx) && nctx.native_ok) {
            native_ok = true;
        }
    }

    // Refresh real club balance from ACTUAL_CLUB_FINANCE after native deduction!
    int32_t cur_bal = g_dof_state.balance_gbp;
    if (dof_is_heap_ptr(g_dof_rt.live_cf_ptr) &&
        dof_is_club_finance_vt(*reinterpret_cast<const uintptr_t*>(g_dof_rt.live_cf_ptr))) {
        cur_bal = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(g_dof_rt.live_cf_ptr) + 0x04u);
        g_dof_state.balance_gbp = cur_bal;
    }

    DofSackOutcome out = dof_sack_coach_apply_state_pure(
        g_dof_state, &cur_bal, native_ok, nctx.comp_gbp, !native_ok);

    g_dof_rt.live_hc_person_ptr    = nullptr;
    g_dof_rt.live_hc_contract_ptr  = nullptr;
    g_dof_rt.sack_confirm_until_ms = 0u;
    g_dof_rt.last_logged_bind_hc   = -1;

    char s_comp[32] = {};
    dof_format_money_scaled(out.comp_gbp, dof_get_live_money_rate(), dof_get_live_money_symbol(), false, s_comp, sizeof(s_comp));
    snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast),
             ru ? "ГТ %s уволен (компенсация %s) | Щит спортдира: 6 матчей | Режим и.о. (1 матч) — наймите нового ГТ!"
                : "Sacked Head Coach %s (comp %s) | Board Shield: 6 matches | Caretaker (1 match) — hire a new Head Coach!",
             out.old_hc_name, s_comp);
    g_dof_rt.last_toast_ms = GetTickCount();

    log_newgame_diag("DOF_SACK_HC: old_hc=%s terminated_native=%d comp=%d board_shield=%d",
                     out.old_hc_name, out.terminated_native ? 1 : 0, out.comp_gbp, out.board_shield_matches);

    dof_save_sidecar_state();
    // Immediately refresh FM 2006 Staff screen & DoF Hub!
    HWND parent = g_disp_hwnd.load(std::memory_order_acquire);
    if (parent && IsWindow(parent)) InvalidateRect(parent, nullptr, FALSE);
}

// -----------------------------------------------------------------------------
// 4C-2B. Real Head Coach Formation & Tactical Sliders (Binary-Verified TACTIC 0x494!)
//   - TACTIC slot position masks: uint16_t [tact + 0x72 + slot * 0x62] (& mirror +0x74)
//   - TEAM_INSTRUCTIONS (TACTIC + 0x470, verified at 0x0068D2C0..0x0068D5A0):
//       +0x478 (TEAM_INSTR+0x08): flags (clear 0x0A so Mentality slider byte is active!)
//       +0x485 (TEAM_INSTR+0x15): 'mtme' Mentality      <- HC Attacking  (1..20)
//       +0x48A (TEAM_INSTR+0x1A): 'mtss' Passing Style  <- HC Directness (1..20)
//       +0x486 (TEAM_INSTR+0x16): 'mtpr' Closing Down   <- HC Pressing   (1..20)
//   - Live game loads authentic FM 2006 .tac preset via g_TACTIC_MANAGER (0x01330608)
//     -> 0x0079EC80(preferred_formation) -> MATCH_TACTICS::apply_tactic(0x006228E0),
//     then projects real HC sliders & notifies panel ('etsh' + 'tase') BEFORE 'aatp'!
//   - Strictly NO-OP when Mode=manager OR Caretaker (!hc.present)!
// -----------------------------------------------------------------------------
struct DofHcTacticsReport {
    bool    applied;
    bool    used_preset;
    uint8_t pref_form;
    uint8_t ment;
    uint8_t pass;
    uint8_t press;
};

static inline void dof_write_formation_slots_pure(uint8_t* tact_494, uint8_t form_enum) {
    if (!tact_494) return;
    // Authentic FM 2006 16-bit slot bitmasks verified from 0x008DC5C0..0x008DC95E!
    static const uint16_t kForm442[11]   = { 0x0001, 0x0804, 0x0084, 0x0404, 0x0104, 0x0810, 0x0090, 0x0410, 0x0110, 0x0140, 0x0440 };
    static const uint16_t kForm4231[11]  = { 0x0001, 0x0804, 0x0084, 0x0404, 0x0104, 0x0108, 0x0408, 0x0820, 0x00A0, 0x0220, 0x0240 };
    static const uint16_t kForm433[11]   = { 0x0001, 0x0804, 0x0084, 0x0404, 0x0104, 0x0110, 0x0210, 0x0410, 0x00C0, 0x0240, 0x0840 };
    static const uint16_t kForm451[11]   = { 0x0001, 0x0804, 0x0084, 0x0404, 0x0104, 0x0090, 0x0810, 0x0110, 0x0410, 0x0210, 0x0240 };
    static const uint16_t kForm352[11]   = { 0x0001, 0x0104, 0x0404, 0x0204, 0x0210, 0x0110, 0x0410, 0x0090, 0x0810, 0x0140, 0x0440 };
    static const uint16_t kForm532[11]   = { 0x0001, 0x0204, 0x0104, 0x0404, 0x0088, 0x0808, 0x0110, 0x0210, 0x0410, 0x0140, 0x0440 };
    static const uint16_t kForm442D[11]  = { 0x0001, 0x0804, 0x0084, 0x0404, 0x0104, 0x0208, 0x0410, 0x0110, 0x0220, 0x0140, 0x0440 };
    static const uint16_t kForm4411[11]  = { 0x0001, 0x0804, 0x0084, 0x0404, 0x0104, 0x0810, 0x0090, 0x0410, 0x0110, 0x0220, 0x0240 };
    static const uint16_t kForm343[11]   = { 0x0001, 0x0104, 0x0404, 0x0204, 0x0810, 0x0090, 0x0410, 0x0110, 0x0140, 0x0440, 0x0240 };
    static const uint16_t kForm4312[11]  = { 0x0001, 0x0804, 0x0084, 0x0404, 0x0104, 0x0110, 0x0210, 0x0410, 0x0220, 0x0140, 0x0440 };
    static const uint16_t kForm4321[11]  = { 0x0001, 0x0804, 0x0084, 0x0404, 0x0104, 0x0210, 0x0410, 0x0110, 0x0120, 0x0420, 0x0240 };
    static const uint16_t kForm541[11]   = { 0x0001, 0x0204, 0x0104, 0x0404, 0x0088, 0x0808, 0x0090, 0x0810, 0x0110, 0x0410, 0x0240 };

    const uint16_t* src = kForm442;
    switch (form_enum) {
        case 18: case 21:                   src = kForm4231; break;
        case 4:                             src = kForm433;  break;
        case 8:  case 23:                   src = kForm451;  break;
        case 6:  case 10: case 13:          src = kForm352;  break;
        case 1:  case 2:  case 28: case 29: src = kForm532;  break;
        case 7:  case 25:                   src = kForm442D; break;
        case 16: case 19:                   src = kForm4411; break;
        case 9:  case 11: case 34:          src = kForm343;  break;
        case 14: case 20:                   src = kForm4312; break;
        case 12:                            src = kForm4321; break;
        case 15:                            src = kForm541;  break;
        default:                            src = kForm442;  break;
    }
    for (int i = 0; i < 11; ++i) {
        size_t off = 0x72u + static_cast<size_t>(i) * 0x62u;
        *reinterpret_cast<uint16_t*>(tact_494 + off)      = src[i];
        *reinterpret_cast<uint16_t*>(tact_494 + off + 2u) = src[i];
    }
}

static inline void dof_project_hc_sliders_to_tactic_pure(uint8_t* tact_494, const DofHeadCoachInfo& hc,
                                                         DofHcTacticsReport* out = nullptr) {
    if (!tact_494) return;
    uint8_t ment  = dof_clamp_attr_1_20(hc.attacking  ? hc.attacking  : 11);
    uint8_t pass  = dof_clamp_attr_1_20(hc.directness ? hc.directness : 10);
    uint8_t press = dof_clamp_attr_1_20(hc.pressing   ? hc.pressing   : 11);
    // Clear mentality min/max override flags at TEAM_INSTR+0x08 (TACTIC+0x478) so slider byte +0x485 is authoritative!
    uint32_t& tflags = *reinterpret_cast<uint32_t*>(tact_494 + 0x478u);
    tflags &= ~0x0Au;
    tact_494[0x485u] = ment;  // TEAM_INSTR+0x15 ('mtme' Mentality)
    tact_494[0x48Au] = pass;  // TEAM_INSTR+0x1A ('mtss' Passing Style)
    tact_494[0x486u] = press; // TEAM_INSTR+0x16 ('mtpr' Closing Down)
    if (out) {
        out->ment  = ment;
        out->pass  = pass;
        out->press = press;
    }
}

static inline bool dof_apply_hc_tactics_to_tactic_buf_pure(uint8_t* tact_494, const DofHeadCoachInfo& hc,
                                                           bool dof_active, const uint8_t* preset_494,
                                                           DofHcTacticsReport* out) {
    if (out) memset(out, 0, sizeof(*out));
    // STRICT ISOLATION: NEVER overwrite user tactics in Manager Mode OR Caretaker mode!
    if (!dof_active || !hc.present || !tact_494) return false;

    uint8_t pf = (hc.preferred_formation >= 1u && hc.preferred_formation <= 35u) ? hc.preferred_formation : 3u;
    if (preset_494) {
        for (int i = 0; i < 11; ++i) {
            size_t off = 0x72u + static_cast<size_t>(i) * 0x62u;
            *reinterpret_cast<uint16_t*>(tact_494 + off)      = *reinterpret_cast<const uint16_t*>(preset_494 + off);
            *reinterpret_cast<uint16_t*>(tact_494 + off + 2u) = *reinterpret_cast<const uint16_t*>(preset_494 + off + 2u);
        }
    } else {
        dof_write_formation_slots_pure(tact_494, pf);
    }
    dof_project_hc_sliders_to_tactic_pure(tact_494, hc, out);
    if (out) {
        out->applied     = true;
        out->used_preset = (preset_494 != nullptr);
        out->pref_form   = pf;
    }
    return true;
}

struct DofApplyHcTacticsCtx {
    void*              panel;
    void*              tact;
    DofHeadCoachInfo   hc;
    DofHcTacticsReport rep;
};

static void __cdecl dof_apply_hc_tactics_live_inner(void* raw) {
    auto* c = reinterpret_cast<DofApplyHcTacticsCtx*>(raw);
    memset(&c->rep, 0, sizeof(c->rep));
    if (!g_dof_cfg.active || !c->hc.present || !dof_is_heap_ptr(c->tact) || g_orig_ir_mc_tick == nullptr) return;

    uint8_t pf = (c->hc.preferred_formation >= 1u && c->hc.preferred_formation <= 35u) ? c->hc.preferred_formation : 3u;

    // 1. Load authentic native FM 2006 .tac preset from g_TACTIC_MANAGER (0x01330608) via 0x0079EC80!
    using FindPresetFn   = void* (__thiscall*)(void* mgr, uint32_t form_enum);
    using MtApplyTactFn  = void  (__thiscall*)(void* mt, const void* tact_494);
    void* preset = reinterpret_cast<FindPresetFn>(VA_DOF_FIND_PRESET_TACT)(
        reinterpret_cast<void*>(VA_DOF_TACTIC_MGR), static_cast<uint32_t>(pf));

    uint8_t* tbb = reinterpret_cast<uint8_t*>(c->tact);
    dof_av_capture_tactics_before(c->tact);
    if (dof_is_heap_ptr(preset)) {
        // Native MATCH_TACTICS::apply_tactic (0x006228E0) copies preset cleanly into BOTH +0x158 AND +0x40A8!
        reinterpret_cast<MtApplyTactFn>(VA_DOF_MT_APPLY_TACTIC)(c->tact, preset);
        c->rep.used_preset = true;
    } else {
        dof_write_formation_slots_pure(tbb + 0x158u, pf);
        dof_write_formation_slots_pure(tbb + 0x40A8u, pf);
    }

    // 2. Project real Head Coach tactical attributes (1..20) onto BOTH active (+0x158) and saved (+0x40A8) TACTIC!
    dof_project_hc_sliders_to_tactic_pure(tbb + 0x158u, c->hc, &c->rep);
    dof_project_hc_sliders_to_tactic_pure(tbb + 0x40A8u, c->hc, nullptr);
    c->rep.applied   = true;
    c->rep.pref_form = pf;
    dof_av_capture_tactics_after(c->tact, c->hc, c->rep);

    // 3. Refresh Team Selection UI & persist to server (EXACT sequence from 0x006848A2..0x006848BB: 'etsh' + 'tase')!
    if (dof_is_heap_ptr(c->panel)) {
        const uintptr_t* pvt = *reinterpret_cast<const uintptr_t* const*>(c->panel);
        if (is_plausible_ptr(pvt) && pvt[2] >= 0x00401000u && pvt[2] < 0x00E00000u) {
            using PanelEvtFn = void (__thiscall*)(void* pnl, uint32_t ev_id, void* arg);
            auto fn = reinterpret_cast<PanelEvtFn>(pvt[2]);
            fn(c->panel, 0x65747368u /* 'etsh' */, nullptr);
            fn(c->panel, 0x74617365u /* 'tase' */, nullptr);
        }
    }
}

// -----------------------------------------------------------------------------
// 4C-3. Native Pre-Match Auto-Lineup + Auto-Captain + Project Player Soft Priority
//       Binary-verified Ask Assistant To Pick (msg_type=0x10 at 0x00868D48..0x00868DC5)
// -----------------------------------------------------------------------------
struct DofAutoPickCtx {
    void* hc_person_iface;
    bool  sent_ok;
};

static void __cdecl dof_trigger_native_ask_asst_inner(void* raw) {
    auto* c = reinterpret_cast<DofAutoPickCtx*>(raw);
    c->sent_ok = false;
    if (!dof_is_heap_ptr(c->hc_person_iface) || g_orig_ir_mc_tick == nullptr) return;

    void* active_scr = *reinterpret_cast<void* const*>(VA_IR_ACTIVE_SCREEN);
    if (!dof_is_heap_ptr(active_scr)) return;

    // Exact RTTI cast verified at 0x00868C72..0x00868C88: dynamic_cast<TEAM_CLIENT_BASE*>(active_scr)
    using RtDynCastFn = void* (__cdecl*)(void* inptr, int vfdelta, void* src_rtti, void* dst_rtti, int is_ref);
    void* team_client = reinterpret_cast<RtDynCastFn>(VA_DOF_DYNAMIC_CAST)(
        active_scr, 0,
        reinterpret_cast<void*>(VA_DOF_RTTI_BASE_SCR),
        reinterpret_cast<void*>(VA_DOF_RTTI_TEAM_SCR), 0);
    if (!dof_is_heap_ptr(team_client)) return;

    // Exact native msg_type=0x10 ("Ask Assistant To Pick Team") packet verified at 0x00868D48..0x00868DC5!
    using PktCtorFn    = void    (__thiscall*)(void* pkt, int msg_type, void* sender, uint32_t target_id, uint8_t flag);
    using WriteCtxFn   = uint8_t (__thiscall*)(void* cli, void* out_tmp, void* pkt, uint8_t fl);
    using WriteU8Fn    = uint8_t (__thiscall*)(void* stream, uint8_t val);
    using GetHumanFn   = uint8_t*(__thiscall*)(void* cli);
    using WriteObjFn   = uint8_t (__thiscall*)(void* stream, void* obj);
    using WritePersFn  = uint8_t (__thiscall*)(void* dbref, void* person_iface, void* stream, uint8_t fl);
    using PktSendFn    = void    (__thiscall*)(void* pkt);
    using PktDtorFn    = void    (__thiscall*)(void* obj);

    // Verify human manager pointer BEFORE constructing packet (prevents NULL deref at 0x00C59A06 while TEAM_SCREEN initializes!)
    uint8_t* hum = reinterpret_cast<GetHumanFn>(VA_DOF_CLIENT_GET_HUMAN)(team_client);
    if (!dof_is_heap_ptr(hum)) return;
    void* hum_arg = hum + 4u;

    uint8_t pkt[0x90] = {};
    uint8_t tmp_out[0x20] = {};
    reinterpret_cast<PktCtorFn>(VA_IR_PKT_CTOR)(pkt, 0x10, team_client, 1u, 1u);
    void* stream = pkt + 0x08u;

    reinterpret_cast<WriteCtxFn>(VA_DOF_CLIENT_WRITE_CTX)(team_client, tmp_out, pkt, 1u);
    reinterpret_cast<WriteU8Fn>(VA_IR_PKT_WRITE_U8)(stream, 0u); // 0 = full match squad selection (not tactics-only)
    reinterpret_cast<WriteObjFn>(VA_DOF_STREAM_WRITE_OBJ)(stream, hum_arg);
    reinterpret_cast<WritePersFn>(VA_DOF_DB_WRITE_PERSON)(
        reinterpret_cast<void*>(VA_DOF_DB_REF_GLOB), c->hc_person_iface, stream, 0u);
    reinterpret_cast<PktSendFn>(VA_IR_PKT_SEND)(pkt);

    reinterpret_cast<PktDtorFn>(VA_IR_PKT_DTOR1)(pkt);
    reinterpret_cast<PktDtorFn>(VA_IR_PKT_DTOR2)(pkt + 0x68u);
    c->sent_ok = true;
}

struct DofPrematchPromoteCtx {
    void* tact;
    int   starters_filled;
    int   promoted;
};

static void __cdecl dof_prematch_promote_projects_inner(void* raw) {
    auto* c = reinterpret_cast<DofPrematchPromoteCtx*>(raw);
    c->starters_filled = 0;
    c->promoted        = 0;
    if (!dof_is_heap_ptr(c->tact) || g_orig_ir_mc_tick == nullptr) return;

    uint8_t* tbb = reinterpret_cast<uint8_t*>(c->tact);
    for (int i = 0; i < 11; ++i) {
        int32_t pid = *reinterpret_cast<const int32_t*>(tbb + 0x60u + static_cast<size_t>(i) * 4u);
        if (pid >= 0) c->starters_filled++;
    }
    if (c->starters_filled < 11) return;

    // Softly promote fit (>=80%) U23 Project Players sitting on bench (11..22) into compatible starter slot (1..10)
    // STRICTLY obeying ACTUAL_PLAYER::get_pos_gk (0x00A46A60) — NEVER outfield in goal or GK outfield!
    DofAiSubScope ai_guard;
    using GetPersonFn = void*   (__thiscall*)(void*, uint8_t);
    using MakeSubFn   = uint8_t (__thiscall*)(void*, uint32_t, uint32_t);

    IrLiveSlotInfo sls[23] = {};
    for (int i = 0; i < 23; ++i) {
        sls[i].slot      = static_cast<uint8_t>(i);
        int32_t db_id    = *reinterpret_cast<const int32_t*>(tbb + 0x60u + static_cast<size_t>(i) * 4u);
        sls[i].person_id = db_id;
        if (db_id < 0) continue;
        void* pers = reinterpret_cast<GetPersonFn>(VA_IR_TACT_GET_PERSON)(c->tact, static_cast<uint8_t>(i));
        if (!dof_is_heap_ptr(pers)) continue;
        sls[i].person_id = ir_person_to_uid_veh(pers, db_id);
        ir_fill_role_from_person_veh(pers, sls[i]);
        uint8_t c_live = tbb[0x6BCu + static_cast<size_t>(i) * 0x50u];
        sls[i].condition_pct = (c_live >= 1u && c_live <= 100u) ? c_live : 95u;
    }

    for (int p = 0; p < DOF_MAX_PROJECTS; ++p) {
        if (!g_dof_state.projects[p].active || g_dof_state.projects[p].person_uid <= 0) continue;
        int32_t target_uid = g_dof_state.projects[p].person_uid;

        int b_slot = -1;
        bool already_xi = false;
        for (int i = 0; i < 23; ++i) {
            if (sls[i].person_id == target_uid) {
                if (i < 11) already_xi = true;
                else        b_slot = i;
                break;
            }
        }
        if (already_xi || b_slot < 11 || sls[b_slot].condition_pct < 80u) continue;
        // Double GK lock: never promote a GK outfield or outfield into slot 0!
        if (sls[b_slot].is_gk || sls[b_slot].gk_rating >= 10u) continue;

        int rep_slot = -1, best_sc = -9999;
        for (int s = 1; s < 11; ++s) {
            if (sls[s].person_id < 0 || sls[s].is_gk || sls[s].gk_rating >= 10u) continue;
            bool is_other_proj = false;
            for (int q = 0; q < DOF_MAX_PROJECTS; ++q) {
                if (g_dof_state.projects[q].active && g_dof_state.projects[q].person_uid == sls[s].person_id) is_other_proj = true;
            }
            if (is_other_proj) continue;
            int psc = ir_sub_position_score(sls[s], sls[b_slot]);
            if (psc < 15) continue;
            int sc = psc * 2 + (100 - static_cast<int>(sls[s].condition_pct));
            if (sc > best_sc) { best_sc = sc; rep_slot = s; }
        }
        if (rep_slot >= 1 && rep_slot < 11) {
            if (reinterpret_cast<MakeSubFn>(VA_MR_MAKE_SUB)(
                    c->tact, static_cast<uint32_t>(rep_slot), static_cast<uint32_t>(b_slot)) != 0u) {
                IrLiveSlotInfo tmp = sls[rep_slot];
                sls[rep_slot] = sls[b_slot];
                sls[b_slot]   = tmp;
                c->promoted++;
            }
        }
    }
}

static void dof_on_team_selection_enter(void* panel, void* tact) {
    if (!g_dof_cfg.active) return;
    if (!g_dof_rt.live_bound_ok) run_guarded_call(&dof_sync_live_club_inner, nullptr);
    if (!g_dof_state.coach.present || !dof_is_heap_ptr(g_dof_rt.live_hc_person_ptr)) return;

    // Step 1: Apply Head Coach's REAL preferred formation & tactical sliders BEFORE Ask Assistant To Pick!
    if (tact && (g_dof_rt.hc_tactics_applied_panel != panel ||
                 g_dof_rt.hc_tactics_applied_uid != g_dof_state.coach.person_uid)) {
        DofApplyHcTacticsCtx tctx{};
        tctx.panel = panel;
        tctx.tact  = tact;
        tctx.hc    = g_dof_state.coach;
        if (run_guarded_call(&dof_apply_hc_tactics_live_inner, &tctx) && tctx.rep.applied) {
            g_dof_rt.hc_tactics_applied_panel = panel;
            g_dof_rt.hc_tactics_applied_uid   = g_dof_state.coach.person_uid;
            if (g_dof_cfg.log_events) {
                log_newgame_diag("DOF_HC_TACTICS: hc=%s pref_form=%s(%u) applied_form=1 preset=%d ment=%u pass=%u press=%u",
                                 g_dof_state.coach.name,
                                 dof_formation_name(tctx.rep.pref_form),
                                 static_cast<unsigned>(tctx.rep.pref_form),
                                 tctx.rep.used_preset ? 1 : 0,
                                 static_cast<unsigned>(tctx.rep.ment),
                                 static_cast<unsigned>(tctx.rep.pass),
                                 static_cast<unsigned>(tctx.rep.press));
            }
        }
    }

    // Step 2: Ask Assistant To Pick ('aatp' msg_type=0x10) — ONLY works when active screen is TEAM_SCREEN (scid=10);
    // latch done once sent OR when panel is on TACTIC_SCREEN (scid=25) so we never spam sent_msg10=0 every tick!
    if (g_dof_rt.autopick_panel_ptr == panel && g_dof_rt.autopick_done_for_panel) return;
    g_dof_rt.autopick_panel_ptr = panel;

    DofAutoPickCtx ap{ g_dof_rt.live_hc_person_ptr, false };
    run_guarded_call(&dof_trigger_native_ask_asst_inner, &ap);
    if (ap.sent_ok || ir_get_active_scid() == IR_SCID_TEAM_SELECT) {
        g_dof_rt.autopick_done_for_panel = true;
    }

    if (tact) {
        DofPrematchPromoteCtx pr{ tact, 0, 0 };
        run_guarded_call(&dof_prematch_promote_projects_inner, &pr);
    }
    if (g_dof_cfg.log_events) {
        log_newgame_diag("DOF_AUTOPICK: trigger=panel_enter hc=%s sent_msg10=%d",
                         g_dof_state.coach.name, ap.sent_ok ? 1 : 0);
    }
}

static void dof_on_team_selection_submit(void* panel, void* tact) {
    if (!g_dof_cfg.active) return;
    if (!g_dof_rt.live_bound_ok) run_guarded_call(&dof_sync_live_club_inner, nullptr);
    if (!g_dof_state.coach.present) return; // Caretaker mode: DoF manages 1 match manually

    // Ensure Head Coach formation & sliders were applied even if panel entered before HC bind
    if (tact && g_dof_rt.hc_tactics_applied_panel != panel) {
        DofApplyHcTacticsCtx tctx{};
        tctx.panel = panel;
        tctx.tact  = tact;
        tctx.hc    = g_dof_state.coach;
        if (run_guarded_call(&dof_apply_hc_tactics_live_inner, &tctx) && tctx.rep.applied) {
            g_dof_rt.hc_tactics_applied_panel = panel;
            g_dof_rt.hc_tactics_applied_uid   = g_dof_state.coach.person_uid;
            if (g_dof_cfg.log_events) {
                log_newgame_diag("DOF_HC_TACTICS: hc=%s pref_form=%s(%u) applied_form=1 preset=%d ment=%u pass=%u press=%u",
                                 g_dof_state.coach.name,
                                 dof_formation_name(tctx.rep.pref_form),
                                 static_cast<unsigned>(tctx.rep.pref_form),
                                 tctx.rep.used_preset ? 1 : 0,
                                 static_cast<unsigned>(tctx.rep.ment),
                                 static_cast<unsigned>(tctx.rep.pass),
                                 static_cast<unsigned>(tctx.rep.press));
            }
        }
    }

    DofPrematchPromoteCtx pr{ tact, 0, 0 };
    if (tact) run_guarded_call(&dof_prematch_promote_projects_inner, &pr);
    if (pr.starters_filled < 11 && dof_is_heap_ptr(g_dof_rt.live_hc_person_ptr)) {
        DofAutoPickCtx ap{ g_dof_rt.live_hc_person_ptr, false };
        run_guarded_call(&dof_trigger_native_ask_asst_inner, &ap);
        if (g_dof_cfg.log_events) {
            log_newgame_diag("DOF_AUTOPICK: trigger=submit_refill hc=%s starters=%d sent_msg10=%d",
                             g_dof_state.coach.name, pr.starters_filled, ap.sent_ok ? 1 : 0);
        }
    }
    // Always-On Director's Box Lock: clicking standard "Перейти к матчу" (CONT) enters Watch from Box
    // unless [Быстрый результат (ГТ)] was already armed!
    if (g_dof_rt.match_mode.load(std::memory_order_acquire) == DOF_MATCH_NONE &&
        !g_ir_rt.pending_instant_result.load(std::memory_order_acquire) &&
        !g_ir_rt.simulating.load(std::memory_order_acquire)) {
        dof_begin_match_mode(DOF_MATCH_WATCH_BOX);
    }
}

// -----------------------------------------------------------------------------
// 4D. Live Mode Switcher (Manager <-> DoF + Club Profile, Atomic INI Persist!)
// -----------------------------------------------------------------------------
static bool dof_set_career_mode_v055_live(uint8_t new_career_mode, uint8_t club_profile, bool persist_ini) {
    if (new_career_mode > DOF_CAREER_OWNER) new_career_mode = DOF_CAREER_MANAGER;
    if (club_profile > DOF_PROFILE_YOUTH_PROJECT) club_profile = DOF_PROFILE_STANDARD;
    bool enable_dof_or_owner = (new_career_mode != DOF_CAREER_MANAGER);
    g_dof_cfg.career_mode  = new_career_mode;
    g_dof_cfg.active       = enable_dof_or_owner;
    g_dof_cfg.club_profile = club_profile;
    const char* mstr = (new_career_mode == DOF_CAREER_OWNER) ? "owner"
                     : ((new_career_mode == DOF_CAREER_DOF)  ? "dof" : "manager");
    snprintf(g_dof_cfg.mode_str, sizeof(g_dof_cfg.mode_str), "%s", mstr);

    if (enable_dof_or_owner) {
        if (!g_dof_evdb.loaded && g_dof_cfg.base_dir[0]) {
            wchar_t ev_p[MAX_PATH] = {}, hof_p[MAX_PATH] = {};
            _snwprintf(ev_p,  MAX_PATH - 1, L"%ls\\data\\dof_events.json", g_dof_cfg.base_dir);
            _snwprintf(hof_p, MAX_PATH - 1, L"%ls\\dof_career.json", g_dof_cfg.base_dir);
            dof_load_events_json_file(ev_p, g_dof_evdb);
            dof_load_career_hof_file_safe(hof_p, g_dof_hof);
        }
        dof_ensure_role_hooks_installed();
        if (!g_mbg_intro_active.load(std::memory_order_acquire)) {
            run_guarded_call(&dof_sync_live_club_inner, nullptr);
        }
    } else {
        g_dof_rt.hub_open.store(false, std::memory_order_release);
        g_dof_rt.match_mode.store(DOF_MATCH_NONE, std::memory_order_release);
        g_dof_rt.tactics_locked.store(false, std::memory_order_release);
        g_dof_rt.holiday_guard_flag.store(false, std::memory_order_release);
        g_dof_rt.sack_confirm_until_ms = 0u;
    }

    bool saved = true;
    if (persist_ini && g_dof_cfg.base_dir[0]) {
        wchar_t ini_w[MAX_PATH] = {};
        _snwprintf(ini_w, MAX_PATH - 1, L"%ls\\fm2006_speedup.ini", g_dof_cfg.base_dir);
        bool sc = false, sp = false, sm = false;
        eco_get_submodules_flags(&sc, &sp, &sm);
        saved = eco_update_ini_all_sections_file(ini_w, mstr, club_profile, sc, sp, sm);
    }

    bool ru = dof_is_ru_active();
    const char* mlbl = (new_career_mode == DOF_CAREER_OWNER) ? (ru ? "Президент клуба" : "Club Owner")
                     : ((new_career_mode == DOF_CAREER_DOF)  ? (ru ? "Спортивный директор" : "Director of Football")
                                                             : (ru ? "Менеджер (ваниль)" : "Manager (Vanilla)"));
    snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast),
             ru ? "Режим: %s | Профиль: %s (сохранено в .ini)"
                : "Career Mode: %s | Profile: %s (saved to .ini)",
             mlbl, dof_profile_name(club_profile, ru));
    g_dof_rt.last_toast_ms = GetTickCount();

    log_newgame_diag("DOF_MODE_SWITCH: mode=%s profile=%s persisted=%d",
                     g_dof_cfg.mode_str, dof_profile_ini_name(club_profile), saved ? 1 : 0);

    HWND parent = g_disp_hwnd.load(std::memory_order_acquire);
    if (parent && IsWindow(parent)) InvalidateRect(parent, nullptr, FALSE);
    dof_sync_standalone_ui(true);
    eco_sync_standalone_ui(true);
    return saved;
}

static bool dof_set_career_mode_live(bool enable_dof, uint8_t club_profile, bool persist_ini) {
    return dof_set_career_mode_v055_live(enable_dof ? DOF_CAREER_DOF : DOF_CAREER_MANAGER, club_profile, persist_ini);
}

// -----------------------------------------------------------------------------
// 4E. VEH-Guarded Native Helpers: Active Screen Ptr, Board Shield & 1-Click Player Profile
// -----------------------------------------------------------------------------
static void __cdecl dof_read_active_scr_ptr_inner(void* raw_out) {
    const void** out = reinterpret_cast<const void**>(raw_out);
    if (!out || g_orig_ir_mc_tick == nullptr) return;
    *out = *reinterpret_cast<const void* const*>(VA_IR_ACTIVE_SCREEN);
}

static const void* dof_get_active_screen_ptr_safe() {
    if (g_orig_ir_mc_tick == nullptr) return nullptr;
    const void* scr = nullptr;
    if (run_guarded_call(&dof_read_active_scr_ptr_inner, &scr) && dof_is_heap_ptr(scr)) return scr;
    return nullptr;
}

static void __cdecl dof_apply_native_board_shield_inner(void* /*unused*/) {
    if (!g_dof_cfg.active || g_dof_state.board_shield_matches <= 0) return;
    if (!dof_is_heap_ptr(g_dof_rt.live_human_team_ptr)) return;
    const uint8_t* hteam = reinterpret_cast<const uint8_t*>(g_dof_rt.live_human_team_ptr);
    uint8_t* mconf = *reinterpret_cast<uint8_t* const*>(hteam + 0xF0u);
    if (!dof_is_heap_ptr(mconf)) return;
    if (*reinterpret_cast<const uintptr_t*>(mconf) != VA_DOF_VT_CLUB_MGR_CONF) return;
    if (*reinterpret_cast<const void* const*>(mconf + 0x1Cu) != hteam) return;
    int16_t* p_b10k = reinterpret_cast<int16_t*>(mconf + 0x24u);
    int16_t before = *p_b10k;
    if (dof_apply_native_board_shield_pure(g_dof_state.board_shield_matches, p_b10k) && g_dof_cfg.log_events) {
        log_newgame_diag("DOF_NATIVE_BOARD_SHIELD: conf=0x%08X board_10k=%d->%d shield_left=%d",
                         static_cast<unsigned>(reinterpret_cast<uintptr_t>(mconf)),
                         static_cast<int>(before), static_cast<int>(*p_b10k), g_dof_state.board_shield_matches);
    }
    if (*p_b10k >= 0 && *p_b10k <= 10000) {
        g_dof_state.board_confidence = dof_clamp_0_100(*p_b10k / 100);
    }
}

static void dof_apply_native_board_shield_live() {
    if (!g_dof_cfg.active || g_dof_state.board_shield_matches <= 0) return;
    run_guarded_call(&dof_apply_native_board_shield_inner, nullptr);
}

struct DofOpenProfileCtx {
    int32_t person_uid;
    bool    ok;
};

static void __cdecl dof_open_person_profile_by_uid_inner(void* raw) {
    auto* c = reinterpret_cast<DofOpenProfileCtx*>(raw);
    c->ok = false;
    if (!c || c->person_uid <= 0 || g_orig_ir_mc_tick == nullptr) return;

    // Always re-verify PERSON* from g_PERSON_DB by UID so stale cached pointers can NEVER crash!
    void* person_db    = *reinterpret_cast<void* const*>(VA_DOF_PERSON_DB_PTR);
    void* person_iface = dof_find_person_iface_by_uid_pure(person_db, c->person_uid);
    if (!dof_is_heap_ptr(person_iface)) return;

    void* active_scr = *reinterpret_cast<void* const*>(VA_IR_ACTIVE_SCREEN);
    if (!dof_is_heap_ptr(active_scr)) return;
    void* scr_mgr = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(active_scr) + 0x6Cu);
    if (!dof_is_heap_ptr(scr_mgr)) return;

    const uintptr_t* pvt = *reinterpret_cast<const uintptr_t* const*>(person_iface);
    if (!is_plausible_ptr(pvt) || pvt[9] < 0x00401000u || pvt[9] >= 0x00E00000u) return;

    using EvCtorFn    = void*   (__thiscall*)(void*, uint32_t, uint32_t);
    using EvDtorFn    = void    (__thiscall*)(void*);
    using EvSetFn     = void    (__thiscall*)(void*, uint32_t, const void*);
    using VarEmptyFn  = void*   (__thiscall*)(void*);
    using VarI32Fn    = void*   (__thiscall*)(void*, int32_t);
    using VarFourccFn = void*   (__thiscall*)(void*, uint32_t);
    using VarDtorFn   = void    (__thiscall*)(void*);
    using DbRefCtorFn = void*   (__thiscall*)(void*, int32_t, uint32_t, void*);
    using GetDbRefFn  = void*   (__thiscall*)(void*, void*);
    using DbRefToVFn  = void*   (__thiscall*)(void*, void*);
    using GotoScrFn   = uint8_t (__thiscall*)(void*, void*);

    alignas(8) uint8_t ev[0x60]      = {};
    alignas(8) uint8_t v_scid[0x30]  = {};
    alignas(8) uint8_t v_sect[0x30]  = {};
    alignas(8) uint8_t v_empty[0x30] = {};
    alignas(8) uint8_t v_pctx[0x30]  = {};
    alignas(8) uint8_t db_ref[0x40]  = {};

    reinterpret_cast<EvCtorFn>(VA_DOF_SI_EVT_CTOR)(ev, 0x474F544Fu /* 'GOTO' */, 0u);

    // 1. 'scid' = 12 (PERSON_SCREEN)
    reinterpret_cast<VarI32Fn>(VA_DOF_VAR_CTOR_I32)(v_scid, DOF_SCID_PERSON_SCREEN);
    reinterpret_cast<EvSetFn>(VA_DOF_SI_EVT_SET_PROP)(ev, 0x73636964u /* 'scid' */, v_scid);
    reinterpret_cast<VarDtorFn>(VA_DOF_VARIANT_DTOR)(v_scid);

    // 2. Build DB_REF via exact binary-verified 0x004F6730..0x004F67B8 / 0x008BB1F0..0x008BB27B sequence!
    uint32_t ptype = *reinterpret_cast<const uint32_t*>(VA_DOF_DB_REF_PERSON_TYPE);
    reinterpret_cast<VarEmptyFn>(VA_DOF_VAR_CTOR_EMPTY)(v_empty);
    reinterpret_cast<DbRefCtorFn>(VA_DOF_DB_REF_CTOR)(db_ref, -1, ptype, v_empty);
    reinterpret_cast<VarDtorFn>(VA_DOF_VARIANT_DTOR)(v_empty);

    void* ref_ret = reinterpret_cast<GetDbRefFn>(pvt[9])(person_iface, db_ref);
    void* ref_ptr = dof_is_heap_ptr(ref_ret) ? ref_ret : static_cast<void*>(db_ref);
    reinterpret_cast<DbRefToVFn>(VA_DOF_DB_REF_TO_VAR)(ref_ptr, v_pctx);
    reinterpret_cast<EvSetFn>(VA_DOF_SI_EVT_SET_PROP)(ev, 0x50637478u /* 'Pctx' */, v_pctx);
    reinterpret_cast<EvSetFn>(VA_DOF_SI_EVT_SET_PROP)(ev, 0x54746561u /* 'Ttea' */, v_pctx);
    reinterpret_cast<VarDtorFn>(VA_DOF_VARIANT_DTOR)(v_pctx);
    // Destroy embedded VARIANT inside DB_REF at +0x08 (verified at 0x004F67AC & 0x008BB270!)
    reinterpret_cast<VarDtorFn>(VA_DOF_VARIANT_DTOR)(db_ref + 8u);

    // 3. 'sect' = 'Pply' (Player Profile view)
    reinterpret_cast<VarFourccFn>(VA_DOF_VAR_CTOR_FOURCC)(v_sect, 0x50706C79u /* 'Pply' */);
    reinterpret_cast<EvSetFn>(VA_DOF_SI_EVT_SET_PROP)(ev, 0x73656374u /* 'sect' */, v_sect);
    reinterpret_cast<VarDtorFn>(VA_DOF_VARIANT_DTOR)(v_sect);

    uint8_t went = reinterpret_cast<GotoScrFn>(VA_DOF_SCREEN_GOTO)(scr_mgr, ev);
    reinterpret_cast<EvDtorFn>(VA_DOF_SI_EVT_DTOR)(ev);
    c->ok = (went != 0u);
}

static bool dof_open_person_profile_by_uid(int32_t person_uid) {
    if (!g_dof_cfg.active || person_uid <= 0) return false;
    DofOpenProfileCtx ctx{ person_uid, false };
    bool ok = run_guarded_call(&dof_open_person_profile_by_uid_inner, &ctx) && ctx.ok;
    if (ok) {
        g_dof_rt.hub_open.store(false, std::memory_order_release);
        g_dof_rt.sack_confirm_until_ms = 0u;
        dof_sync_standalone_ui(true);
        HWND parent = g_disp_hwnd.load(std::memory_order_acquire);
        if (parent && IsWindow(parent)) InvalidateRect(parent, nullptr, FALSE);
        if (g_dof_cfg.log_events) {
            log_newgame_diag("DOF_OPEN_PROFILE: person_uid=%d scid=12 ok=1", person_uid);
        }
    }
    return ok;
}

// -----------------------------------------------------------------------------
// 5. Theme-Synced RU/EN Direct2D UI (Main Menu Switcher, Pills, Full DoF Hub)
//    Zero extra threads, Zero GDI/User/Handle leaks, Hover + Zebra + Badges!
// -----------------------------------------------------------------------------
struct DofD2DTextCache {
    IDWriteTextFormat* f_hdr;
    IDWriteTextFormat* f_sub;
    IDWriteTextFormat* f_body;
    IDWriteTextFormat* f_body_wrap;
    IDWriteTextFormat* f_btn;
    IDWriteTextFormat* f_small;
    void release() {
        if (f_small)     { f_small->Release();     f_small     = nullptr; }
        if (f_btn)       { f_btn->Release();       f_btn       = nullptr; }
        if (f_body_wrap) { f_body_wrap->Release(); f_body_wrap = nullptr; }
        if (f_body)      { f_body->Release();      f_body      = nullptr; }
        if (f_sub)       { f_sub->Release();       f_sub       = nullptr; }
        if (f_hdr)       { f_hdr->Release();       f_hdr       = nullptr; }
    }
    bool ensure(IDWriteFactory* dw) {
        if (!dw) return false;
        if (f_hdr && f_sub && f_body && f_body_wrap && f_btn && f_small) return true;
        auto mk = [&](float sz, DWRITE_FONT_WEIGHT w, DWRITE_TEXT_ALIGNMENT al, bool wrap, IDWriteTextFormat** out) {
            if (*out) return;
            if (SUCCEEDED(dw->CreateTextFormat(L"Segoe UI", nullptr, w, DWRITE_FONT_STYLE_NORMAL,
                                               DWRITE_FONT_STRETCH_NORMAL, sz, L"", out)) && *out) {
                (*out)->SetTextAlignment(al);
                (*out)->SetParagraphAlignment(wrap ? DWRITE_PARAGRAPH_ALIGNMENT_NEAR : DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                (*out)->SetWordWrapping(wrap ? DWRITE_WORD_WRAPPING_WRAP : DWRITE_WORD_WRAPPING_NO_WRAP);
            }
        };
        mk(15.0f, DWRITE_FONT_WEIGHT_BOLD,      DWRITE_TEXT_ALIGNMENT_LEADING, false, &f_hdr);
        mk(12.5f, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_LEADING, false, &f_sub);
        mk(11.5f, DWRITE_FONT_WEIGHT_NORMAL,    DWRITE_TEXT_ALIGNMENT_LEADING, false, &f_body);
        mk(12.0f, DWRITE_FONT_WEIGHT_NORMAL,    DWRITE_TEXT_ALIGNMENT_LEADING, true,  &f_body_wrap);
        mk(11.5f, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_CENTER,  false, &f_btn);
        mk(10.5f, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_CENTER,  false, &f_small);
        return (f_hdr && f_sub && f_body && f_body_wrap && f_btn && f_small);
    }
};

struct DofUiD2DResources {
    ID2D1Factory*          fac;
    IDWriteFactory*        dw;
    ID2D1HwndRenderTarget* rt;
    ID2D1SolidColorBrush*  br;
    DofD2DTextCache        txt;
    HWND                   bound_hwnd;
    uint32_t               rt_w, rt_h;
    void release_rt() {
        if (br) { br->Release(); br = nullptr; }
        if (rt) { rt->Release(); rt = nullptr; }
        bound_hwnd = nullptr; rt_w = 0u; rt_h = 0u;
    }
    void release_all() {
        release_rt();
        txt.release();
        if (dw)  { dw->Release();  dw  = nullptr; }
        if (fac) { fac->Release(); fac = nullptr; }
    }
    bool ensure(HWND hwnd, uint32_t w, uint32_t h) {
        if (!hwnd || w < 40u || h < 16u) return false;
        if (!fac || !dw) {
            HMODULE hD2D = LoadLibraryA("d2d1.dll");
            HMODULE hDW  = LoadLibraryA("dwrite.dll");
            using D2DCreateFn = HRESULT (WINAPI*)(D2D1_FACTORY_TYPE, REFIID, const D2D1_FACTORY_OPTIONS*, void**);
            using DWCreateFn  = HRESULT (WINAPI*)(DWRITE_FACTORY_TYPE, REFIID, IUnknown**);
            auto pD2D = hD2D ? reinterpret_cast<D2DCreateFn>(GetProcAddress(hD2D, "D2D1CreateFactory")) : nullptr;
            auto pDW  = hDW  ? reinterpret_cast<DWCreateFn>(GetProcAddress(hDW, "DWriteCreateFactory")) : nullptr;
            if (!fac && pD2D) pD2D(D2D1_FACTORY_TYPE_SINGLE_THREADED, HD2D_IID_ID2D1Factory, nullptr, reinterpret_cast<void**>(&fac));
            if (!dw  && pDW)  pDW(DWRITE_FACTORY_TYPE_SHARED, HD2D_IID_IDWriteFactory, reinterpret_cast<IUnknown**>(&dw));
        }
        if (!fac || !dw) return false;
        if (!rt || bound_hwnd != hwnd) {
            release_rt();
            D2D1_RENDER_TARGET_PROPERTIES rtp = D2D1::RenderTargetProperties();
            D2D1_HWND_RENDER_TARGET_PROPERTIES hrtp =
                D2D1::HwndRenderTargetProperties(hwnd, D2D1::SizeU(w, h), D2D1_PRESENT_OPTIONS_IMMEDIATELY);
            if (FAILED(fac->CreateHwndRenderTarget(rtp, hrtp, &rt)) || !rt) return false;
            rt->SetDpi(96.0f, 96.0f);
            rt->CreateSolidColorBrush(d2d_rgba(1, 1, 1, 1), &br);
            bound_hwnd = hwnd; rt_w = w; rt_h = h;
        } else if (rt_w != w || rt_h != h) {
            rt->Resize(D2D1::SizeU(w, h));
            rt_w = w; rt_h = h;
        }
        return (rt && br);
    }
};

static DofUiD2DResources g_dof_d2d = {};

static inline bool dof_pt_in_rc(float x, float y, D2D1_RECT_F r) {
    return (x >= r.left && x <= r.right && y >= r.top && y <= r.bottom);
}

static inline bool dof_is_hovered(D2D1_RECT_F r) {
    return g_dof_rt.hover_active && dof_pt_in_rc(g_dof_rt.hover_x, g_dof_rt.hover_y, r);
}

static void dof_draw_text_utf8(ID2D1RenderTarget* rt, ID2D1SolidColorBrush* br, IDWriteTextFormat* fmt,
                               const char* s, D2D1_RECT_F rc, D2D1_COLOR_F col) {
    if (!s || !s[0]) return;
    wchar_t wb[512] = {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, wb, 511);
    if (n <= 1) return;
    br->SetColor(&col);
    rt->DrawText(wb, static_cast<UINT32>(n - 1), fmt, rc, br,
                 D2D1_DRAW_TEXT_OPTIONS_CLIP, DWRITE_MEASURING_MODE_NATURAL);
}

static void dof_draw_card(ID2D1RenderTarget* rt, ID2D1SolidColorBrush* br,
                          D2D1_RECT_F rc, const DofThemePalette& pal) {
    // Exact fm2006_modern_wide v3.2 flat panel: crisp 2px corners + subtle 1px border (no modal glow!)
    D2D1_ROUNDED_RECT rr{ rc, 2.f, 2.f };
    br->SetColor(&pal.bg_card);       rt->FillRoundedRectangle(&rr, br);
    br->SetColor(&pal.border_subtle); rt->DrawRoundedRectangle(&rr, br, 1.0f, nullptr);
}

static void dof_draw_pill(ID2D1RenderTarget* rt, ID2D1SolidColorBrush* br, IDWriteTextFormat* fmt,
                          D2D1_RECT_F rc, D2D1_COLOR_F bg, D2D1_COLOR_F bd, const char* label,
                          D2D1_COLOR_F txt_col = d2d_rgba(0.93f, 0.95f, 0.98f, 1.0f)) {
    bool hov = dof_is_hovered(rc);
    if (hov) {
        bg.r = (bg.r + 0.055f > 1.f) ? 1.f : (bg.r + 0.055f);
        bg.g = (bg.g + 0.055f > 1.f) ? 1.f : (bg.g + 0.055f);
        bg.b = (bg.b + 0.055f > 1.f) ? 1.f : (bg.b + 0.055f);
        bd.a = 0.95f;
    }
    D2D1_ROUNDED_RECT rr{ rc, 2.f, 2.f };
    br->SetColor(&bg); rt->FillRoundedRectangle(&rr, br);
    br->SetColor(&bd); rt->DrawRoundedRectangle(&rr, br, 1.0f, nullptr);
    if (label && label[0]) {
        D2D1_RECT_F trc = d2d_rc(rc.left + 4.f, rc.top, rc.right - 4.f, rc.bottom);
        dof_draw_text_utf8(rt, br, fmt, label, trc, txt_col);
    }
}

static void dof_draw_grade_badge(ID2D1RenderTarget* rt, ID2D1SolidColorBrush* br, IDWriteTextFormat* fmt,
                                 float x, float y, uint8_t grade, bool is_ru) {
    D2D1_COLOR_F bg, bd, fg;
    switch (grade) {
        case DOF_GRADE_S:    bg = d2d_rgba(0.40f, 0.31f, 0.07f, 1.f); bd = d2d_rgba(0.90f, 0.77f, 0.35f, 1.f); fg = d2d_rgba(0.98f, 0.90f, 0.56f, 1.f); break;
        case DOF_GRADE_A:    bg = d2d_rgba(0.08f, 0.30f, 0.19f, 1.f); bd = d2d_rgba(0.32f, 0.76f, 0.52f, 1.f); fg = d2d_rgba(0.76f, 0.96f, 0.85f, 1.f); break;
        case DOF_GRADE_B:    bg = d2d_rgba(0.11f, 0.24f, 0.38f, 1.f); bd = d2d_rgba(0.40f, 0.68f, 0.90f, 1.f); fg = d2d_rgba(0.84f, 0.93f, 0.98f, 1.f); break;
        case DOF_GRADE_C:    bg = d2d_rgba(0.34f, 0.23f, 0.09f, 1.f); bd = d2d_rgba(0.84f, 0.62f, 0.28f, 1.f); fg = d2d_rgba(0.96f, 0.88f, 0.70f, 1.f); break;
        default:             bg = d2d_rgba(0.40f, 0.12f, 0.15f, 1.f); bd = d2d_rgba(0.84f, 0.34f, 0.38f, 1.f); fg = d2d_rgba(0.96f, 0.82f, 0.84f, 1.f); break;
    }
    D2D1_RECT_F rc = d2d_rc(x, y, x + 52.f, y + 18.f);
    D2D1_ROUNDED_RECT rr{ rc, 2.f, 2.f };
    br->SetColor(&bg); rt->FillRoundedRectangle(&rr, br);
    br->SetColor(&bd); rt->DrawRoundedRectangle(&rr, br, 1.0f, nullptr);
    dof_draw_text_utf8(rt, br, fmt, dof_grade_str(grade, is_ru), rc, fg);
}

static void dof_draw_gauge(ID2D1RenderTarget* rt, ID2D1SolidColorBrush* br, DofD2DTextCache& txt,
                           const DofThemePalette& pal, float x, float y, float w, const char* label, int val) {
    val = dof_clamp_0_100(val);
    char hdr[96]; snprintf(hdr, sizeof(hdr), "%s: %d/100", label, val);
    dof_draw_text_utf8(rt, br, txt.f_sub, hdr, d2d_rc(x, y, x + w, y + 18.f), pal.text_primary);
    D2D1_RECT_F bg_rc = d2d_rc(x, y + 21.f, x + w, y + 31.f);
    br->SetColor(&pal.bg_outer);      rt->FillRectangle(bg_rc, br);
    br->SetColor(&pal.border_subtle); rt->DrawRectangle(bg_rc, br, 1.0f, nullptr);
    float fw = ((w - 2.f) * static_cast<float>(val)) / 100.0f;
    if (fw > 2.f) {
        D2D1_COLOR_F fg_c = (val >= 65) ? d2d_rgba(0.24f, 0.68f, 0.45f, 1.0f)
                          : (val >= 40) ? d2d_rgba(0.84f, 0.65f, 0.24f, 1.0f)
                                        : d2d_rgba(0.78f, 0.27f, 0.29f, 1.0f);
        br->SetColor(&fg_c);
        rt->FillRectangle(d2d_rc(x + 1.f, y + 22.f, x + 1.f + fw, y + 30.f), br);
    }
}

static void dof_paint_standalone_ui(HWND hwnd) {
    PAINTSTRUCT ps{};
    BeginPaint(hwnd, &ps);
    RECT rc{};
    GetClientRect(hwnd, &rc);
    uint32_t w = static_cast<uint32_t>(rc.right - rc.left);
    uint32_t h = static_cast<uint32_t>(rc.bottom - rc.top);
    if (w >= 40u && h >= 16u && g_dof_d2d.ensure(hwnd, w, h) && g_dof_d2d.txt.ensure(g_dof_d2d.dw)) {
        auto* rt = g_dof_d2d.rt;
        auto* br = g_dof_d2d.br;
        auto& tx = g_dof_d2d.txt;
        float fw = static_cast<float>(w), fh = static_cast<float>(h);
        const DofThemePalette pal = dof_palette_for_skin_theme(skin_theme_get_active_id());
        const bool ru = dof_is_ru_active();
        const double mrate = dof_get_live_money_rate();
        const char*  msym  = dof_get_live_money_symbol();

        rt->BeginDraw();
        rt->Clear(pal.bg_outer);

        if (g_dof_rt.ui_mode == 4u) {
            // MODE 4: Sleek Main Menu Glass Mode Switcher (v0.5.5: Manager | DoF | Owner + 3 Opt-In Ecosystem Modules!)
            D2D1_ROUNDED_RECT frame{ d2d_rc(1.5f, 1.5f, fw - 1.5f, fh - 1.5f), 7.f, 7.f };
            br->SetColor(&pal.bg_card);     rt->FillRoundedRectangle(&frame, br);
            br->SetColor(&pal.border_main); rt->DrawRoundedRectangle(&frame, br, 1.3f, nullptr);

            dof_draw_text_utf8(rt, br, tx.f_sub,
                               ru ? "Режим карьеры и экосистема v0.5.5 (Ctrl+Shift+M)"
                                  : "Career Mode & v0.5.5 Ecosystem (Ctrl+Shift+M)",
                               d2d_rc(12.f, 6.f, fw - 12.f, 24.f), pal.accent);

            float bw3 = (fw - 36.f) / 3.0f;
            g_dof_rt.rc_mm_mode_mgr   = d2d_rc(12.f,                 28.f, 12.f + bw3,              56.f);
            g_dof_rt.rc_mm_mode_dof   = d2d_rc(18.f + bw3,           28.f, 18.f + bw3 * 2.f,        56.f);
            g_dof_rt.rc_mm_mode_owner = d2d_rc(24.f + bw3 * 2.f,     28.f, fw - 12.f,               56.f);
            uint8_t cm = g_dof_cfg.career_mode;
            dof_draw_pill(rt, br, tx.f_btn, g_dof_rt.rc_mm_mode_mgr,
                          (cm == DOF_CAREER_MANAGER) ? pal.bg_btn_active : pal.bg_outer,
                          (cm == DOF_CAREER_MANAGER) ? pal.gold_sel      : pal.border_subtle,
                          ru ? "Менеджер" : "Manager",
                          (cm == DOF_CAREER_MANAGER) ? pal.gold_sel : pal.text_secondary);
            dof_draw_pill(rt, br, tx.f_btn, g_dof_rt.rc_mm_mode_dof,
                          (cm == DOF_CAREER_DOF) ? pal.bg_btn_active : pal.bg_outer,
                          (cm == DOF_CAREER_DOF) ? pal.gold_sel      : pal.border_subtle,
                          ru ? "Спортдир" : "Dir. of Football",
                          (cm == DOF_CAREER_DOF) ? pal.gold_sel : pal.text_secondary);
            dof_draw_pill(rt, br, tx.f_btn, g_dof_rt.rc_mm_mode_owner,
                          (cm == DOF_CAREER_OWNER) ? pal.bg_btn_active : pal.bg_outer,
                          (cm == DOF_CAREER_OWNER) ? pal.gold_sel      : pal.border_subtle,
                          ru ? "Владелец" : "Club Owner",
                          (cm == DOF_CAREER_OWNER) ? pal.gold_sel : pal.text_secondary);

            // Row 2: 3 Opt-In v0.5.5 Ecosystem Modules (work in ANY career mode; all OFF by default!)
            bool s_en[3] = {};
            eco_get_submodules_flags(&s_en[0], &s_en[1], &s_en[2]);
            const char* s_lbl_ru[3] = { "Кампус", "Лич. жизнь", "Мерч" };
            const char* s_lbl_en[3] = { "Campus", "Personal Life", "Merch" };
            for (int k = 0; k < 3; ++k) {
                g_dof_rt.rc_mm_sub[k] = d2d_rc(12.f + k * (bw3 + 6.f), 62.f, 12.f + k * (bw3 + 6.f) + bw3, 90.f);
                char chk[48];
                snprintf(chk, sizeof(chk), "%s %s", s_en[k] ? "[x]" : "[ ]", ru ? s_lbl_ru[k] : s_lbl_en[k]);
                dof_draw_pill(rt, br, tx.f_small, g_dof_rt.rc_mm_sub[k],
                              s_en[k] ? pal.bg_btn_active : pal.bg_outer,
                              s_en[k] ? pal.accent        : pal.border_subtle,
                              chk, s_en[k] ? pal.text_primary : pal.text_secondary);
            }

            if (g_dof_cfg.active && fh >= 126.f) {
                float pw3 = (fw - 36.f) / 3.0f;
                for (int p = 0; p < 3; ++p) {
                    g_dof_rt.rc_mm_prof[p] = d2d_rc(12.f + p * (pw3 + 6.f), 98.f, 12.f + p * (pw3 + 6.f) + pw3, 126.f);
                    bool sel = (g_dof_cfg.club_profile == static_cast<uint8_t>(p));
                    const char* lbl = (p == 0) ? (ru ? "Стандарт" : "Standard")
                                    : (p == 1) ? (ru ? "Клуб-донор" : "Selling Club")
                                               : (ru ? "Молодёжь" : "Youth Project");
                    dof_draw_pill(rt, br, tx.f_small, g_dof_rt.rc_mm_prof[p],
                                  sel ? pal.bg_btn_active : pal.bg_outer,
                                  sel ? pal.accent        : pal.border_subtle,
                                  lbl, sel ? pal.text_primary : pal.text_secondary);
                }
            }
        } else if (g_dof_rt.ui_mode == 1u) {
            // MODE 1: Organic Skin-v3.2 Left Sidebar Entry ("Кабинет Спортдира" / "DoF Hub")
            // Flush inside the 172px left rail with quiet amber (!) badge on active dilemma — NO floating top-bar popup!
            bool has_ev   = (g_dof_state.active_event_idx >= 0);
            bool prematch = ir_is_prematch_team_selection_active();

            // Subtle 1px divider separating DoF entry from native tree above
            br->SetColor(&pal.border_subtle);
            rt->DrawLine(D2D1::Point2F(2.f, 0.5f), D2D1::Point2F(fw - 2.f, 0.5f), br, 1.0f);

            g_dof_rt.rc_pill_hub = d2d_rc(0.f, 2.f, fw, 26.f);
            bool hov_hub = dof_is_hovered(g_dof_rt.rc_pill_hub);
            D2D1_COLOR_F row_bg = hov_hub ? pal.bg_btn_hover : pal.bg_card;
            br->SetColor(&row_bg);
            rt->FillRectangle(g_dof_rt.rc_pill_hub, br);
            // Quiet left indicator bar (gold on active dilemma, accent on hover)
            D2D1_COLOR_F ind_c = has_ev ? pal.gold_sel : (hov_hub ? pal.accent : pal.border_main);
            br->SetColor(&ind_c);
            rt->FillRectangle(d2d_rc(0.f, 2.f, 3.f, 26.f), br);
            dof_draw_text_utf8(rt, br, tx.f_sub,
                               ru ? "Кабинет Спортдира" : "DoF Hub",
                               d2d_rc(9.f, 2.f, has_ev ? (fw - 26.f) : (fw - 6.f), 26.f),
                               hov_hub ? pal.gold_sel : pal.text_primary);
            if (has_ev) {
                dof_draw_text_utf8(rt, br, tx.f_small, "(!)",
                                   d2d_rc(fw - 26.f, 2.f, fw - 4.f, 26.f), pal.gold_sel);
            }

            if (prematch && fh >= 80.f) {
                g_dof_rt.rc_pill_ir_hc     = d2d_rc(0.f, 32.f, fw, 56.f);
                g_dof_rt.rc_pill_watch_box = d2d_rc(0.f, 60.f, fw, 84.f);
                dof_draw_pill(rt, br, tx.f_small, g_dof_rt.rc_pill_ir_hc,
                              d2d_rgba(0.08f, 0.28f, 0.20f, 1.0f), d2d_rgba(0.28f, 0.72f, 0.50f, 0.90f),
                              ru ? "Быстрый рез. (ГТ)" : "Instant Result (HC)");
                dof_draw_pill(rt, br, tx.f_small, g_dof_rt.rc_pill_watch_box,
                              d2d_rgba(0.18f, 0.14f, 0.30f, 1.0f), d2d_rgba(0.56f, 0.46f, 0.80f, 0.90f),
                              ru ? "Смотреть из ложи" : "Watch from Box");
            }
        } else if (g_dof_rt.ui_mode == 3u) {
            // MODE 3: Live Director's Box header badge
            char badge[180];
            snprintf(badge, sizeof(badge),
                     ru ? "ЛОЖА ДИРЕКТОРА — Главный тренер: %s (Тактика у тренера)"
                        : "DIRECTOR'S BOX — Head Coach: %s (Tactics Locked)",
                     g_dof_state.coach.present ? g_dof_state.coach.name : (ru ? "И.о. тренера" : "Caretaker"));
            dof_draw_pill(rt, br, tx.f_btn, d2d_rc(1.f, 1.f, fw - 1.f, fh - 1.f),
                          d2d_rgba(0.16f, 0.12f, 0.28f, 0.96f), d2d_rgba(0.62f, 0.50f, 0.88f, 0.90f), badge);
        } else if (g_dof_rt.ui_mode == 2u) {
            // MODE 2: Native Docked Central Content Screen (exact fm2006_modern_wide v3.2 scca container!)
            // Top Header (0..97), Left Sidebar (0..172), Bottom Footer (lh-59..lh) stay 100% visible & clickable!
            br->SetColor(&pal.bg_outer);      rt->FillRectangle(d2d_rc(0.f, 0.f, fw, fh), br);
            br->SetColor(&pal.border_subtle); rt->DrawRectangle(d2d_rc(0.5f, 0.5f, fw - 0.5f, fh - 0.5f), br, 1.0f, nullptr);

            // Flat Native-Style Screen Header Bar
            dof_draw_card(rt, br, d2d_rc(8.f, 6.f, fw - 8.f, 54.f), pal);

            uint32_t gdate = 0u;
            int16_t yr = g_dof_state.season_year; int mon = 8, dom = 1; int32_t aday = 0;
            if (g_orig_ir_mc_tick) gdate = *reinterpret_cast<const uint32_t*>(VA_DOF_GAME_DATE_U32);
            if (gdate) dof_decode_fm_date(gdate, &yr, &mon, &dom, &aday);
            DofSeasonPhaseInfo phase = dof_seasonal_focus_for_month(mon, ru);

            // Compact flat header controls: [RU/EN] [Profile] [-> Менеджер] [Закрыть]
            g_dof_rt.rc_close             = d2d_rc(fw - 88.f,  12.f, fw - 14.f,  36.f);
            g_dof_rt.rc_hdr_mode_toggle   = d2d_rc(fw - 216.f, 12.f, fw - 94.f,  36.f);
            g_dof_rt.rc_hdr_profile_cycle = d2d_rc(fw - 362.f, 12.f, fw - 222.f, 36.f);
            g_dof_rt.rc_hdr_lang_toggle   = d2d_rc(fw - 404.f, 12.f, fw - 368.f, 36.f);

            char title[192];
            snprintf(title, sizeof(title), ru ? "КАБИНЕТ СПОРТДИРА  |  %s" : "DIRECTOR OF FOOTBALL  |  %s",
                     g_dof_state.club_name);
            dof_draw_text_utf8(rt, br, tx.f_hdr, title, d2d_rc(18.f, 8.f, fw - 412.f, 31.f), pal.gold_sel);

            char sub[256];
            snprintf(sub, sizeof(sub), "%s — %s", phase.badge, phase.summary);
            dof_draw_text_utf8(rt, br, tx.f_body, sub, d2d_rc(18.f, 31.f, fw - 18.f, 50.f), pal.text_secondary);

            dof_draw_pill(rt, br, tx.f_small, g_dof_rt.rc_hdr_lang_toggle,
                          pal.bg_outer, pal.border_subtle, ru ? "RU" : "EN", pal.gold_sel);
            dof_draw_pill(rt, br, tx.f_small, g_dof_rt.rc_hdr_profile_cycle,
                          pal.bg_btn, pal.border_subtle, dof_profile_name(g_dof_cfg.club_profile, ru), pal.text_primary);
            dof_draw_pill(rt, br, tx.f_small, g_dof_rt.rc_hdr_mode_toggle,
                          pal.bg_outer, pal.border_main, ru ? "⇄ Менеджер" : "⇄ Manager", pal.gold_sel);
            dof_draw_pill(rt, br, tx.f_btn, g_dof_rt.rc_close,
                          d2d_rgba(0.32f, 0.13f, 0.15f, 1.0f), d2d_rgba(0.74f, 0.34f, 0.36f, 0.90f),
                          ru ? "Закрыть" : "Close");

            // 4 Flat Skin-v3.2 Navigation Tabs
            const char* kTabs[4] = {
                ru ? "1. Тренер и давление"   : "1. Coach & Pressure",
                ru ? "2. Финансы и сделки"    : "2. Finance & Deals",
                ru ? "3. Проекты и пожелания" : "3. Projects & Wishlist",
                ru ? "4. Босман / Аренды / Зал" : "4. Bosman / Loans / HoF"
            };
            uint8_t tab = g_dof_rt.active_tab.load(std::memory_order_acquire);
            float tw = (fw - 34.f) / 4.0f;
            for (int t = 0; t < 4; ++t) {
                g_dof_rt.rc_tabs[t] = d2d_rc(8.f + t * (tw + 6.f), 60.f, 8.f + t * (tw + 6.f) + tw, 88.f);
                bool sel = (tab == static_cast<uint8_t>(t));
                dof_draw_pill(rt, br, tx.f_btn, g_dof_rt.rc_tabs[t],
                              sel ? pal.bg_btn_active : pal.bg_card,
                              sel ? pal.gold_sel      : pal.border_subtle,
                              kTabs[t], sel ? pal.gold_sel : pal.text_secondary);
            }

            float y0 = 96.f;
            if (g_dof_state.active_event_idx >= 0 && g_dof_state.active_event_idx < g_dof_evdb.count) {
                // Active Contextual Dilemma rendered in authentic FM 2006 News / Inbox style inside docked scca!
                const auto& ev = g_dof_evdb.events[g_dof_state.active_event_idx];
                dof_draw_card(rt, br, d2d_rc(8.f, y0, fw - 8.f, fh - 34.f), pal);

                // Inbox Meta Header Row (date + category)
                br->SetColor(&pal.bg_zebra);
                rt->FillRectangle(d2d_rc(9.f, y0 + 1.f, fw - 9.f, y0 + 28.f), br);
                char meta[160];
                snprintf(meta, sizeof(meta),
                         ru ? "ВХОДЯЩЕЕ СООБЩЕНИЕ СПОРТДИРА  |  %02d.%02d.%d  |  %s"
                            : "SPORTING DIRECTOR INBOX  |  %02d/%02d/%d  |  %s",
                         dom, mon, static_cast<int>(yr), dof_cat_name_loc(ev.category, ru));
                dof_draw_text_utf8(rt, br, tx.f_small, meta, d2d_rc(18.f, y0 + 2.f, fw - 18.f, y0 + 26.f), pal.accent);

                dof_draw_text_utf8(rt, br, tx.f_hdr, dof_ev_title(ev, ru),
                                   d2d_rc(18.f, y0 + 34.f, fw - 18.f, y0 + 62.f), pal.gold_sel);
                br->SetColor(&pal.border_subtle);
                rt->DrawLine(D2D1::Point2F(16.f, y0 + 66.f), D2D1::Point2F(fw - 16.f, y0 + 66.f), br, 1.0f);
                dof_draw_text_utf8(rt, br, tx.f_body_wrap, dof_ev_body(ev, ru),
                                   d2d_rc(18.f, y0 + 74.f, fw - 18.f, y0 + 150.f), pal.text_primary);
                for (int o = 0; o < ev.option_count; ++o) {
                    float oy = y0 + 158.f + o * 68.f;
                    g_dof_rt.rc_btn_event_opt[o] = d2d_rc(18.f, oy, fw - 18.f, oy + 58.f);
                    dof_draw_pill(rt, br, tx.f_sub, g_dof_rt.rc_btn_event_opt[o], pal.bg_btn, pal.border_main, "");
                    dof_draw_text_utf8(rt, br, tx.f_sub, dof_opt_label(ev.options[o], ru),
                                       d2d_rc(30.f, oy + 6.f, fw - 30.f, oy + 29.f), pal.text_primary);
                    dof_draw_text_utf8(rt, br, tx.f_body, dof_opt_summary(ev.options[o], ru),
                                       d2d_rc(30.f, oy + 30.f, fw - 30.f, oy + 52.f), pal.accent);
                }
            } else if (tab == 0u) {
                // TAB 1: Head Coach Card (with Auto-Pick status + Board Shield badge) + Pressure Triangle + Post-Match Digest + Journal
                dof_draw_card(rt, br, d2d_rc(12.f, y0, fw - 12.f, y0 + 104.f), pal);
                if (!g_dof_state.coach.present) {
                    dof_draw_pill(rt, br, tx.f_sub, d2d_rc(22.f, y0 + 16.f, fw - 22.f, y0 + 62.f),
                                  d2d_rgba(0.42f, 0.17f, 0.09f, 1.0f), d2d_rgba(0.98f, 0.56f, 0.24f, 1.0f),
                                  ru ? "НЕТ ГЛАВНОГО ТРЕНЕРА — режим и.о. на 1 матч, наймите нового Главного тренера (Ассистента) в Персонале"
                                     : "NO HEAD COACH — Caretaker mode (1 match), hire a new Head Coach (Assistant Manager) in Staff");
                    if (g_dof_state.board_shield_matches > 0) {
                        char sh[96];
                        snprintf(sh, sizeof(sh),
                                 ru ? "🛡 Щит спортдира активен: %d матчей (смягчает давление совета на время перестройки)"
                                    : "🛡 Board Shield Active: %d matches left (softens board pressure during rebuild)",
                                 g_dof_state.board_shield_matches);
                        dof_draw_pill(rt, br, tx.f_small, d2d_rc(22.f, y0 + 70.f, fw - 22.f, y0 + 96.f),
                                      d2d_rgba(0.08f, 0.28f, 0.34f, 1.0f), d2d_rgba(0.32f, 0.86f, 0.92f, 1.0f),
                                      sh, d2d_rgba(0.76f, 0.98f, 1.00f, 1.0f));
                    }
                } else {
                    const auto& hc = g_dof_state.coach;
                    char l1[200], l2[220], l3[240], l4[200];
                    snprintf(l1, sizeof(l1),
                             ru ? "Главный тренер: %s   |   Схема: %s"
                                : "Head Coach: %s   |   Preferred Formation: %s",
                             hc.name, dof_formation_name(hc.preferred_formation));
                    snprintf(l2, sizeof(l2),
                             ru ? "Атака %u  |  Прессинг %u  |  Прямолин. %u  |  Замены %u  |  Тактика %u  |  Мотив. %u  |  Молодёжь %u"
                                : "ATT %u  |  PRS %u  |  DIR %u  |  SUBS %u  |  TACT %u  |  MOT %u  |  YOUNG %u",
                             hc.attacking, hc.pressing, hc.directness, hc.use_of_subs,
                             hc.tactical_knowledge, hc.motivating, hc.working_youngsters);
                    snprintf(l3, sizeof(l3),
                             ru ? "Форма (10 игр): %s   |   xG %.1f против голов %.1f   |   Состав: %d (ср. возр. %.1f)   |   Предупр.: %d"
                                : "Form (last 10): %s   |   xG %.1f vs Goals %.1f   |   Squad: %d (avg %.1f)   |   Warn left: %d",
                             g_dof_state.form_len ? g_dof_state.form_last10 : (ru ? "нет матчей" : "N/A"),
                             g_dof_state.xg_for_10, g_dof_state.goals_for_10,
                             g_dof_state.squad_count, g_dof_state.squad_avg_age, hc.warn_matches_left);
                    snprintf(l4, sizeof(l4),
                             ru ? "Состав формирует: %s (автозаявка активна)"
                                : "Lineup by: %s (Auto-Pick Active)", hc.name);
                    float hdr_r = (g_dof_state.board_shield_matches > 0) ? (fw - 230.f) : (fw - 24.f);
                    dof_draw_text_utf8(rt, br, tx.f_hdr,  l1, d2d_rc(24.f, y0 + 6.f,  hdr_r,      y0 + 30.f), pal.gold_sel);
                    if (g_dof_state.board_shield_matches > 0) {
                        char shb[64];
                        snprintf(shb, sizeof(shb),
                                 ru ? "🛡 Щит спортдира: %d игр" : "🛡 Board Shield: %d",
                                 g_dof_state.board_shield_matches);
                        dof_draw_pill(rt, br, tx.f_small, d2d_rc(fw - 222.f, y0 + 8.f, fw - 22.f, y0 + 32.f),
                                      d2d_rgba(0.08f, 0.28f, 0.34f, 1.0f), d2d_rgba(0.32f, 0.86f, 0.92f, 1.0f),
                                      shb, d2d_rgba(0.76f, 0.98f, 1.00f, 1.0f));
                    }
                    dof_draw_text_utf8(rt, br, tx.f_sub,  l2, d2d_rc(24.f, y0 + 32.f, fw - 24.f, y0 + 52.f), pal.accent);
                    dof_draw_text_utf8(rt, br, tx.f_body, l3, d2d_rc(24.f, y0 + 54.f, fw - 24.f, y0 + 74.f), pal.text_secondary);
                    dof_draw_text_utf8(rt, br, tx.f_sub,  l4, d2d_rc(24.f, y0 + 76.f, fw - 24.f, y0 + 98.f), d2d_rgba(0.45f, 0.92f, 0.64f, 1.0f));
                }

                // Pressure Triangle Card
                float gy = y0 + 112.f;
                dof_draw_card(rt, br, d2d_rc(12.f, gy, fw - 12.f, gy + 110.f), pal);
                float gw = (fw - 72.f) / 3.0f;
                dof_draw_gauge(rt, br, tx, pal, 24.f,              gy + 10.f, gw, ru ? "Доверие совета"   : "Board Trust",      g_dof_state.board_pressure);
                dof_draw_gauge(rt, br, tx, pal, 36.f + gw,         gy + 10.f, gw, ru ? "Доверие тренера"  : "Head Coach Trust", g_dof_state.coach_trust);
                dof_draw_gauge(rt, br, tx, pal, 48.f + gw * 2.0f,  gy + 10.f, gw, ru ? "Атмосфера в раздевалке" : "Dressing Room", g_dof_state.dressing_room);

                float by = gy + 62.f;
                g_dof_rt.rc_btn_back_coach = d2d_rc(24.f,             by, 24.f + gw,         by + 36.f);
                g_dof_rt.rc_btn_warn_coach = d2d_rc(36.f + gw,        by, 36.f + gw * 2.0f,  by + 36.f);
                g_dof_rt.rc_btn_sack_coach = d2d_rc(48.f + gw * 2.0f, by, 48.f + gw * 3.0f,  by + 36.f);
                bool sack_armed = (g_dof_rt.sack_confirm_until_ms != 0u && GetTickCount() < g_dof_rt.sack_confirm_until_ms);

                dof_draw_pill(rt, br, tx.f_btn, g_dof_rt.rc_btn_back_coach,
                              d2d_rgba(0.09f, 0.32f, 0.24f, 1.0f), d2d_rgba(0.28f, 0.84f, 0.56f, 0.95f),
                              ru ? "Поддержать тренера" : "Publicly Back Coach");
                dof_draw_pill(rt, br, tx.f_btn, g_dof_rt.rc_btn_warn_coach,
                              d2d_rgba(0.38f, 0.26f, 0.08f, 1.0f), d2d_rgba(0.95f, 0.74f, 0.22f, 0.95f),
                              ru ? "Предупредить (3 матча)" : "Warn (3 Matches)");
                dof_draw_pill(rt, br, tx.f_btn, g_dof_rt.rc_btn_sack_coach,
                              sack_armed ? d2d_rgba(0.72f, 0.12f, 0.14f, 1.0f) : d2d_rgba(0.42f, 0.12f, 0.15f, 1.0f),
                              sack_armed ? pal.gold_sel : d2d_rgba(0.94f, 0.34f, 0.36f, 0.95f),
                              sack_armed ? (ru ? "Подтвердить увольнение?" : "Confirm Sack Coach?")
                                         : (ru ? "Уволить тренера" : "Sack Head Coach"));

                // Post-Match DoF Digest + Season Review Card + Decision Journal Card with Zebra rows
                float jy0 = gy + 118.f;
                dof_draw_card(rt, br, d2d_rc(12.f, jy0, fw - 12.f, fh - 40.f), pal);
                float cur_jy = jy0 + 8.f;
                if (g_dof_state.last_season_review.valid) {
                    const char* stxt = (ru && g_dof_state.last_season_review.summary_ru[0])
                        ? g_dof_state.last_season_review.summary_ru : g_dof_state.last_season_review.summary_en;
                    dof_draw_pill(rt, br, tx.f_small, d2d_rc(20.f, cur_jy, fw - 20.f, cur_jy + 24.f),
                                  d2d_rgba(0.24f, 0.20f, 0.08f, 1.0f), pal.gold_sel, stxt, pal.gold_sel);
                    cur_jy += 28.f;
                }
                if (g_dof_state.last_digest.valid) {
                    const char* dtxt = (ru && g_dof_state.last_digest.summary_ru[0])
                        ? g_dof_state.last_digest.summary_ru : g_dof_state.last_digest.summary_en;
                    dof_draw_pill(rt, br, tx.f_small, d2d_rc(20.f, cur_jy, fw - 20.f, cur_jy + 24.f),
                                  d2d_rgba(0.09f, 0.18f, 0.25f, 1.0f), pal.border_main, dtxt, pal.text_primary);
                    cur_jy += 28.f;
                }
                dof_draw_text_utf8(rt, br, tx.f_sub,
                                   ru ? "Журнал решений и матчей:" : "Director Decision & Match Journal:",
                                   d2d_rc(24.f, cur_jy, fw - 24.f, cur_jy + 20.f), pal.accent);
                float j_list_y = cur_jy + 24.f;
                if (g_dof_state.journal_count == 0) {
                    dof_draw_text_utf8(rt, br, tx.f_body,
                                       ru ? "Решений пока нет — контекстные дилеммы и сводки матчей появляются по ходу сезона."
                                          : "No decisions logged yet — contextual dilemmas & match digests appear during the season.",
                                       d2d_rc(24.f, j_list_y, fw - 24.f, j_list_y + 22.f), pal.text_muted);
                }
                int start_j = (g_dof_state.journal_count > 5) ? (g_dof_state.journal_count - 5) : 0;
                for (int j = start_j; j < g_dof_state.journal_count; ++j) {
                    int row_i = j - start_j;
                    float ry = j_list_y + static_cast<float>(row_i) * 23.f;
                    if (ry + 21.f > fh - 46.f) break;
                    if ((row_i & 1) == 1) {
                        br->SetColor(&pal.bg_zebra);
                        rt->FillRectangle(d2d_rc(18.f, ry, fw - 18.f, ry + 21.f), br);
                    }
                    char jl[384];
                    snprintf(jl, sizeof(jl), "• %s  →  %s", g_dof_state.journal[j].choice_label, g_dof_state.journal[j].outcome_line);
                    dof_utf8_truncate_ellipsis(jl, 220u);
                    dof_draw_text_utf8(rt, br, tx.f_body, jl, d2d_rc(24.f, ry, fw - 24.f, ry + 21.f), pal.text_primary);
                }
            } else if (tab == 1u) {
                // TAB 2: Finance KPIs (ALL 4 CurrencyScale-synced!) + Deal Grader Ledger with Colored Badges & Zebra Rows
                dof_draw_card(rt, br, d2d_rc(12.f, y0, fw - 12.f, y0 + 96.f), pal);
                int64_t net_spend = g_dof_state.season_buys_gbp - g_dof_state.season_sales_gbp;
                char s_net[32], s_tb[32], s_wb[32], s_cw[32], s_bal[32];
                dof_format_money_scaled(net_spend, mrate, msym, true, s_net, sizeof(s_net));
                dof_format_money_scaled(g_dof_state.rem_transfer_budget_gbp, mrate, msym, false, s_tb, sizeof(s_tb));
                dof_format_money_scaled(g_dof_state.wage_budget_gbp, mrate, msym, false, s_wb, sizeof(s_wb));
                dof_format_money_scaled(g_dof_state.current_wages_gbp, mrate, msym, false, s_cw, sizeof(s_cw));
                dof_format_money_scaled(g_dof_state.balance_gbp, mrate, msym, false, s_bal, sizeof(s_bal));

                char kpi1[256];
                snprintf(kpi1, sizeof(kpi1),
                         ru ? "Баланс клуба: %s   |   Ост. трансф. бюджет: %s"
                            : "Club Balance: %s   |   Rem. Transfer Budget: %s",
                         s_bal, s_tb);
                char kpi2[256];
                snprintf(kpi2, sizeof(kpi2),
                         ru ? "Бюджет зарплат: %s/нед   |   Текущие зарплаты: %s/нед   |   Сальдо сезона: %s"
                            : "Wage Budget: %s/wk   |   Current Wages: %s/wk   |   Net Spend: %s",
                         s_wb, s_cw, s_net);
                dof_draw_text_utf8(rt, br, tx.f_sub,  kpi1, d2d_rc(24.f, y0 + 10.f, fw - 24.f, y0 + 32.f), pal.text_primary);
                dof_draw_text_utf8(rt, br, tx.f_body, kpi2, d2d_rc(24.f, y0 + 35.f, fw - 24.f, y0 + 57.f), pal.accent);

                char prof_line[220];
                if (g_dof_cfg.club_profile == DOF_PROFILE_SELLING_CLUB) {
                    snprintf(prof_line, sizeof(prof_line),
                             ru ? "Цель «Клуб-донор» (сальдо <= 0): %s   |   Ср. возраст основы: %.1f (%d игр.)"
                                : "Selling Club Goal (Net Profit >= 0): %s   |   First-Team Avg Age: %.1f (%d players)",
                             (net_spend <= 0) ? (ru ? "В ПЛАНЕ" : "ON TRACK") : (ru ? "В МИНУСЕ" : "BEHIND"),
                             g_dof_state.squad_avg_age, g_dof_state.squad_count);
                } else if (g_dof_cfg.club_profile == DOF_PROFILE_YOUTH_PROJECT) {
                    snprintf(prof_line, sizeof(prof_line),
                             ru ? "Цель «Молодёжный проект» (ср. возраст <= 24.0): %.1f (%s)   |   Состав: %d игр."
                                : "Youth Project Goal (Avg Age <= 24.0): %.1f (%s)   |   Squad: %d players",
                             g_dof_state.squad_avg_age,
                             (g_dof_state.squad_avg_age <= 24.0f) ? (ru ? "В ПЛАНЕ" : "ON TRACK") : (ru ? "ПРЕВЫШЕНИЕ" : "OVER TARGET"),
                             g_dof_state.squad_count);
                } else {
                    snprintf(prof_line, sizeof(prof_line),
                             ru ? "Профиль «Стандарт»: Совет %d/100  |  Фанаты %d/100  |  Ср. возраст основы: %.1f (%d игр.)"
                                : "Standard Club Profile: Board %d/100  |  Fans %d/100  |  Avg Age: %.1f (%d players)",
                             g_dof_state.board_confidence, g_dof_state.fan_confidence,
                             g_dof_state.squad_avg_age, g_dof_state.squad_count);
                }
                dof_draw_text_utf8(rt, br, tx.f_body, prof_line, d2d_rc(24.f, y0 + 62.f, fw - 24.f, y0 + 84.f), d2d_rgba(0.48f, 0.90f, 0.66f, 1.0f));

                // Deal Grader Table Card
                float ty0 = y0 + 106.f;
                dof_draw_card(rt, br, d2d_rc(12.f, ty0, fw - 12.f, fh - 40.f), pal);
                dof_draw_text_utf8(rt, br, tx.f_sub,
                                   ru ? "Книга трансферов сезона (Оценка сделок: S / A / B / C / Провал):"
                                      : "Season Transfer Ledger (Deal Grader: S / A / B / C / Flop):",
                                   d2d_rc(24.f, ty0 + 8.f, fw - 24.f, ty0 + 30.f), pal.gold_sel);
                if (g_dof_state.transfer_count == 0) {
                    dof_draw_text_utf8(rt, br, tx.f_body,
                                       ru ? "Сделки этого сезона появятся здесь автоматически после покупок или продаж игроков."
                                          : "No transfers tracked yet this season. Sign or sell players natively to populate Deal Grader.",
                                       d2d_rc(24.f, ty0 + 38.f, fw - 24.f, ty0 + 62.f), pal.text_muted);
                }
                for (int i = 0; i < g_dof_state.transfer_count && i < 12; ++i) {
                    const auto& tr = g_dof_state.transfers[i];
                    float ry = ty0 + 36.f + i * 26.f;
                    if (ry + 24.f > fh - 46.f) break;
                    if ((i & 1) == 1) {
                        br->SetColor(&pal.bg_zebra);
                        rt->FillRectangle(d2d_rc(18.f, ry, fw - 18.f, ry + 24.f), br);
                    }
                    dof_draw_grade_badge(rt, br, tx.f_small, 24.f, ry + 3.f, tr.grade, ru);
                    char s_fee[24], s_v0[24], s_v1[24];
                    dof_format_money_scaled(tr.fee_gbp, mrate, msym, false, s_fee, sizeof(s_fee));
                    dof_format_money_scaled(tr.value_at_deal_gbp, mrate, msym, false, s_v0, sizeof(s_v0));
                    dof_format_money_scaled(tr.current_value_gbp, mrate, msym, false, s_v1, sizeof(s_v1));
                    char row[220];
                    snprintf(row, sizeof(row),
                             ru ? "%s (%s %s)  |  Мин: %d  |  Ср. оц: %.2f  |  Цена: %s → %s"
                                : "%s (%s %s)  |  Mins: %d  |  Avg: %.2f  |  Val: %s -> %s",
                             tr.player_name, tr.is_sale ? (ru ? "ПРОДАЖА" : "OUT") : (ru ? "ПОКУПКА" : "IN"),
                             s_fee, tr.minutes_played, tr.avg_rating, s_v0, s_v1);
                    dof_draw_text_utf8(rt, br, tx.f_body, row, d2d_rc(86.f, ry, fw - 22.f, ry + 24.f), pal.text_primary);
                }
            } else if (tab == 2u) {
                // TAB 3: Project Players (2 U23 slots + clickable squad buttons) + Coach Wishlist
                dof_draw_card(rt, br, d2d_rc(12.f, y0, fw - 12.f, y0 + 184.f), pal);
                dof_draw_text_utf8(rt, br, tx.f_sub,
                                   ru ? "Проектные игроки (до 2 слотов U23 — мягкий приоритет в составе при готовности >=80%):"
                                      : "Project Players (Up to 2 U23 Slots — soft match priority when fit >=80%):",
                                   d2d_rc(24.f, y0 + 8.f, fw - 24.f, y0 + 30.f), pal.accent);
                for (int i = 0; i < DOF_MAX_PROJECTS; ++i) {
                    char pln[200];
                    if (g_dof_state.projects[i].active) {
                        bool is_conf = (g_dof_state.projects[i].ignored_streak >= 3);
                        snprintf(pln, sizeof(pln),
                                 ru ? "Слот %d: %s (%u лет)  |  Минут: %d  |  Пропусков подряд: %d%s"
                                    : "Slot %d: %s (Age %u)  |  Mins: %d  |  Ignored Streak: %d%s",
                                 i + 1, g_dof_state.projects[i].name, g_dof_state.projects[i].age,
                                 g_dof_state.projects[i].minutes_played, g_dof_state.projects[i].ignored_streak,
                                 is_conf ? (ru ? "  [КОНФЛИКТ! 3+ пропусков]" : "  [CONFLICT! 3+ IGNORED]") : "");
                    } else {
                        snprintf(pln, sizeof(pln),
                                 ru ? "Слот %d: [Свободно — выберите U23 игрока из состава ниже]"
                                    : "Slot %d: [Empty — click a U23 squad candidate below to designate]", i + 1);
                    }
                    float py = y0 + 34.f + i * 24.f;
                    if (i == 1) { br->SetColor(&pal.bg_zebra); rt->FillRectangle(d2d_rc(18.f, py, fw - 18.f, py + 22.f), br); }
                    bool hl_conf = (g_dof_state.projects[i].active && g_dof_state.projects[i].ignored_streak >= 3);
                    dof_draw_text_utf8(rt, br, tx.f_body, pln, d2d_rc(24.f, py, fw - 24.f, py + 22.f),
                                       hl_conf ? d2d_rgba(0.98f, 0.48f, 0.28f, 1.0f) : pal.text_primary);
                }

                if (g_dof_rt.u23_cand_count == 0) {
                    dof_draw_text_utf8(rt, br, tx.f_body,
                                       ru ? "В первой команде не найдено игроков <= 23 лет (или сохранение не загружено)."
                                          : "No U23 first-team candidates detected yet.",
                                       d2d_rc(24.f, y0 + 96.f, fw - 24.f, y0 + 118.f), pal.text_muted);
                }
                float cw = (fw - 68.f) / 3.0f;
                for (int c = 0; c < g_dof_rt.u23_cand_count && c < 6; ++c) {
                    float bx = 24.f + (c % 3) * (cw + 10.f);
                    float by = y0 + 92.f + (c / 3) * 40.f;
                    g_dof_rt.rc_btn_proj_toggle[c] = d2d_rc(bx, by, bx + cw, by + 32.f);
                    bool is_sel = false;
                    for (int s = 0; s < DOF_MAX_PROJECTS; ++s) {
                        if (g_dof_state.projects[s].active && g_dof_state.projects[s].person_uid == g_dof_rt.u23_cands[c].person_uid) is_sel = true;
                    }
                    char lb[96];
                    snprintf(lb, sizeof(lb), "%s %s (%u)", is_sel ? "★" : "+", g_dof_rt.u23_cands[c].name, g_dof_rt.u23_cands[c].age);
                    dof_draw_pill(rt, br, tx.f_btn, g_dof_rt.rc_btn_proj_toggle[c],
                                  is_sel ? pal.bg_btn_active : pal.bg_btn,
                                  is_sel ? pal.gold_sel      : pal.border_main,
                                  lb, is_sel ? pal.gold_sel : pal.text_primary);
                }

                // Coach Wishlist Card
                float wy = y0 + 196.f;
                dof_draw_card(rt, br, d2d_rc(12.f, wy, fw - 12.f, fh - 40.f), pal);
                dof_draw_text_utf8(rt, br, tx.f_sub,
                                   ru ? "Список желаний главного тренера (позиции и профили к трансферному окну):"
                                      : "Coach Wishlist (Pre-Window Position & Profile Requests):",
                                   d2d_rc(24.f, wy + 10.f, fw - 24.f, wy + 32.f), pal.gold_sel);
                for (int w = 0; w < g_dof_state.wishlist_count; ++w) {
                    const auto& wl = g_dof_state.wishlist[w];
                    float ry = wy + 40.f + w * 32.f;
                    if ((w & 1) == 1) { br->SetColor(&pal.bg_zebra); rt->FillRectangle(d2d_rc(18.f, ry, fw - 18.f, ry + 28.f), br); }
                    char wln[256];
                    const char* desc = (ru && wl.description_ru[0]) ? wl.description_ru : wl.description;
                    snprintf(wln, sizeof(wln),
                             ru ? "%d. [%s]  %s   |   Приоритет %u/3   —   %s"
                                : "%d. [%s]  %s   |   Urgency %u/3   —   %s",
                             w + 1, wl.position_tag, desc, wl.urgency,
                             wl.fulfilled ? (ru ? "ВЫПОЛНЕНО" : "FULFILLED") : (ru ? "ОТКРЫТО" : "OPEN"));
                    dof_draw_text_utf8(rt, br, tx.f_body, wln, d2d_rc(24.f, ry, fw - 24.f, ry + 28.f),
                                       wl.fulfilled ? d2d_rgba(0.42f, 0.90f, 0.56f, 1.0f) : pal.text_primary);
                }
            } else {
                // TAB 4: Bosman Radar (top 10-15) + Loan Watch + Career Hall of Fame
                dof_draw_card(rt, br, d2d_rc(12.f, y0, fw - 12.f, y0 + 236.f), pal);
                g_dof_rt.rc_btn_refresh_radar = d2d_rc(fw - 178.f, y0 + 8.f, fw - 22.f, y0 + 34.f);
                dof_draw_pill(rt, br, tx.f_btn, g_dof_rt.rc_btn_refresh_radar,
                              pal.bg_btn, pal.border_main, ru ? "Обновить сканер" : "Refresh Radar");
                char bhdr[160];
                snprintf(bhdr, sizeof(bhdr),
                         ru ? "Радар Босмана (%d — контракты <= 6 мес., по зарплате и пожеланиям):"
                            : "Bosman Radar (%d — Expiring <= 6 Months, Wage & Wishlist Filtered):",
                         g_dof_rt.bosman_count);
                dof_draw_text_utf8(rt, br, tx.f_sub, bhdr, d2d_rc(24.f, y0 + 10.f, fw - 188.f, y0 + 32.f), pal.accent);
                if (g_dof_rt.bosman_count == 0) {
                    dof_draw_text_utf8(rt, br, tx.f_body,
                                       ru ? "Нажмите «Обновить сканер» — нет доступных целей с истекающим контрактом <=6 мес."
                                          : "Click Refresh Radar — no expiring <=6mo targets matching wage & club tier.",
                                       d2d_rc(24.f, y0 + 44.f, fw - 24.f, y0 + 66.f), pal.text_muted);
                }
                for (int b = 0; b < 8; ++b) g_dof_rt.rc_bosman_rows[b] = d2d_rc(0.f, 0.f, 0.f, 0.f);
                for (int b = 0; b < g_dof_rt.bosman_count && b < 8; ++b) {
                    const auto& bt = g_dof_rt.bosman[b];
                    float ry = y0 + 40.f + b * 23.f;
                    D2D1_RECT_F rrc = d2d_rc(18.f, ry, fw - 18.f, ry + 22.f);
                    g_dof_rt.rc_bosman_rows[b] = rrc;
                    bool hov_b = dof_is_hovered(rrc);
                    if (hov_b) {
                        br->SetColor(&pal.bg_btn_hover); rt->FillRectangle(rrc, br);
                        br->SetColor(&pal.accent);       rt->FillRectangle(d2d_rc(18.f, ry, 21.f, ry + 22.f), br);
                    } else if ((b & 1) == 1) {
                        br->SetColor(&pal.bg_zebra); rt->FillRectangle(rrc, br);
                    }
                    char swg[24];
                    dof_format_money_scaled(bt.weekly_wage_gbp, mrate, msym, false, swg, sizeof(swg));
                    char bln[200];
                    snprintf(bln, sizeof(bln),
                             ru ? "%s (%s, %u)  |  З/п %s/нед  |  ост. %d дн.  |  CA ~%d%s"
                                : "%s (%s, %u)  |  Wage %s/wk  |  %dd left  |  CA ~%d%s",
                             bt.name, bt.pos_tag, bt.age, swg, bt.days_left, bt.ca_est,
                             bt.matches_wishlist ? (ru ? "  [ПОЖЕЛАНИЕ]" : "  [WISHLIST]") : "");
                    dof_draw_text_utf8(rt, br, tx.f_body, bln, d2d_rc(26.f, ry, fw - 175.f, ry + 22.f),
                                       hov_b ? pal.gold_sel : (bt.matches_wishlist ? pal.gold_sel : pal.text_primary));
                    dof_draw_text_utf8(rt, br, tx.f_small,
                                       ru ? "Клик — профиль →" : "Click — profile →",
                                       d2d_rc(fw - 172.f, ry, fw - 22.f, ry + 22.f),
                                       hov_b ? pal.accent : pal.text_muted);
                }

                // Loan Watch + Hall of Fame Card
                float ly = y0 + 246.f;
                dof_draw_card(rt, br, d2d_rc(12.f, ly, fw - 12.f, fh - 40.f), pal);
                char lhdr[140];
                snprintf(lhdr, sizeof(lhdr),
                         ru ? "Монитор аренд (%d игроков клуба в аренде — клик открывает профиль):"
                            : "Loan Watch (%d club players out on loan — click to open profile):", g_dof_rt.loan_count);
                dof_draw_text_utf8(rt, br, tx.f_sub, lhdr, d2d_rc(24.f, ly + 8.f, fw - 24.f, ly + 28.f), pal.gold_sel);
                if (g_dof_rt.loan_count == 0) {
                    dof_draw_text_utf8(rt, br, tx.f_body,
                                       ru ? "Сейчас нет игроков клуба в аренде в других клубах."
                                          : "No club players are currently out on loan.",
                                       d2d_rc(24.f, ly + 34.f, fw - 24.f, ly + 56.f), pal.text_muted);
                }
                for (int l = 0; l < 4; ++l) g_dof_rt.rc_loan_rows[l] = d2d_rc(0.f, 0.f, 0.f, 0.f);
                for (int l = 0; l < g_dof_rt.loan_count && l < 4; ++l) {
                    const auto& lw = g_dof_rt.loans[l];
                    float ry = ly + 32.f + l * 22.f;
                    if (ry + 44.f > fh - 40.f) break;
                    D2D1_RECT_F lrc = d2d_rc(18.f, ry, fw - 18.f, ry + 21.f);
                    g_dof_rt.rc_loan_rows[l] = lrc;
                    bool hov_l = dof_is_hovered(lrc);
                    if (hov_l) {
                        br->SetColor(&pal.bg_btn_hover); rt->FillRectangle(lrc, br);
                        br->SetColor(&pal.accent);       rt->FillRectangle(d2d_rc(18.f, ry, 21.f, ry + 21.f), br);
                    } else if ((l & 1) == 1) {
                        br->SetColor(&pal.bg_zebra); rt->FillRectangle(lrc, br);
                    }
                    char lln[220];
                    snprintf(lln, sizeof(lln),
                             ru ? "%s @ %s  |  Матчи %d (%d')  |  Ср. %.2f  |  Г%d П%d%s"
                                : "%s @ %s  |  Apps %d (%d')  |  Avg %.2f  |  G%d A%d%s",
                             lw.name, lw.loan_club, lw.apps, lw.minutes, lw.avg_rating, lw.goals, lw.assists,
                             lw.low_minutes_alert ? (ru ? "  [МАЛО МИНУТ — ОТОЗВАТЬ?]" : "  [LOW MINS - CONSIDER RECALL]") : "");
                    dof_draw_text_utf8(rt, br, tx.f_body, lln, d2d_rc(26.f, ry, fw - 175.f, ry + 21.f),
                                       hov_l ? pal.gold_sel : (lw.low_minutes_alert ? d2d_rgba(0.95f, 0.62f, 0.28f, 1.0f) : pal.text_primary));
                    dof_draw_text_utf8(rt, br, tx.f_small,
                                       ru ? "Клик — профиль →" : "Click — profile →",
                                       d2d_rc(fw - 172.f, ry, fw - 22.f, ry + 21.f),
                                       hov_l ? pal.accent : pal.text_muted);
                }

                char s_prof[32];
                dof_format_money_scaled(g_dof_hof.total_net_profit_gbp, mrate, msym, true, s_prof, sizeof(s_prof));
                char hof_s[240];
                snprintf(hof_s, sizeof(hof_s),
                         ru ? "Зал славы (dof_career.json): Сезонов %d  |  Чистая прибыль %s  |  S-сделок %d  |  Решений %d"
                            : "Hall of Fame (dof_career.json): Seasons %d  |  Net Profit %s  |  S-Deals %d  |  Decisions %d",
                         g_dof_hof.seasons_completed, s_prof, g_dof_hof.s_grade_signings, g_dof_hof.decisions_logged);
                dof_draw_text_utf8(rt, br, tx.f_body, hof_s, d2d_rc(24.f, fh - 66.f, fw - 24.f, fh - 44.f), d2d_rgba(0.54f, 0.90f, 0.72f, 1.0f));
            }

            // Bottom toast status bar
            if (g_dof_rt.last_toast[0]) {
                dof_draw_text_utf8(rt, br, tx.f_body, g_dof_rt.last_toast,
                                   d2d_rc(16.f, fh - 34.f, fw - 16.f, fh - 8.f), pal.gold_sel);
            }
        }

        HRESULT hr = rt->EndDraw(nullptr, nullptr);
        if (hr == D2DERR_RECREATE_TARGET) g_dof_d2d.release_rt();
    }
    EndPaint(hwnd, &ps);
}

static LRESULT CALLBACK dof_standalone_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_ERASEBKGND:    return 1;
        case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
        case WM_SETCURSOR:     SetCursor(LoadCursorA(nullptr, IDC_HAND)); return TRUE;
        case WM_PAINT:         dof_paint_standalone_ui(hwnd); return 0;
        case WM_MOUSEMOVE: {
            float fx = static_cast<float>(static_cast<int16_t>(LOWORD(lp)));
            float fy = static_cast<float>(static_cast<int16_t>(HIWORD(lp)));
            if (!g_dof_rt.hover_active) {
                TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hwnd, 0 };
                TrackMouseEvent(&tme);
            }
            bool moved = (!g_dof_rt.hover_active || fabsf(fx - g_dof_rt.hover_x) > 2.f || fabsf(fy - g_dof_rt.hover_y) > 2.f);
            g_dof_rt.hover_x = fx;
            g_dof_rt.hover_y = fy;
            g_dof_rt.hover_active = true;
            if (moved) InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        case WM_MOUSELEAVE:
            g_dof_rt.hover_active = false;
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        case WM_LBUTTONDOWN: {
            float fx = static_cast<float>(static_cast<int16_t>(LOWORD(lp)));
            float fy = static_cast<float>(static_cast<int16_t>(HIWORD(lp)));
            bool ru = dof_is_ru_active();

            if (g_dof_rt.ui_mode == 4u) {
                // Main Menu Mode & v0.5.5 Ecosystem Switcher
                if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_mm_mode_mgr)) {
                    dof_set_career_mode_v055_live(DOF_CAREER_MANAGER, g_dof_cfg.club_profile, true);
                } else if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_mm_mode_dof)) {
                    dof_set_career_mode_v055_live(DOF_CAREER_DOF, g_dof_cfg.club_profile, true);
                } else if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_mm_mode_owner)) {
                    dof_set_career_mode_v055_live(DOF_CAREER_OWNER, g_dof_cfg.club_profile, true);
                } else {
                    bool handled_sub = false;
                    bool sc = false, sp = false, sm = false;
                    eco_get_submodules_flags(&sc, &sp, &sm);
                    for (int k = 0; k < 3; ++k) {
                        if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_mm_sub[k])) {
                            if (k == 0) sc = !sc;
                            else if (k == 1) sp = !sp;
                            else sm = !sm;
                            eco_set_submodules_live(sc, sp, sm, true);
                            InvalidateRect(hwnd, nullptr, FALSE);
                            handled_sub = true;
                            break;
                        }
                    }
                    if (!handled_sub && g_dof_cfg.active) {
                        for (int p = 0; p < 3; ++p) {
                            if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_mm_prof[p])) {
                                dof_set_career_mode_v055_live(g_dof_cfg.career_mode, static_cast<uint8_t>(p), true);
                                break;
                            }
                        }
                    }
                }
                return 0;
            }
            if (g_dof_rt.ui_mode == 1u) {
                if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_pill_hub)) {
                    eco_close_hub_from_outside_click();
                    run_guarded_call(&dof_sync_live_club_inner, nullptr);
                    g_dof_rt.hub_opened_scid    = ir_get_active_scid();
                    g_dof_rt.hub_opened_scr_ptr = dof_get_active_screen_ptr_safe();
                    g_dof_rt.hub_open.store(true, std::memory_order_release);
                    g_dof_rt.sack_confirm_until_ms = 0u;
                    dof_sync_standalone_ui(true);
                } else if (ir_is_prematch_team_selection_active() && dof_pt_in_rc(fx, fy, g_dof_rt.rc_pill_ir_hc)) {
                    run_guarded_call(&dof_sync_live_club_inner, nullptr);
                    if (g_dof_state.coach.present && g_ir_rt.prematch_panel) {
                        dof_on_team_selection_submit(g_ir_rt.prematch_panel, g_ir_rt.prematch_tact);
                    }
                    InstantResultPlan pl = dof_choose_plan_from_coach(g_dof_state.coach, g_dof_cfg.club_profile);
                    g_ir_rt.selected_plan.store(static_cast<uint8_t>(pl), std::memory_order_release);
                    dof_begin_match_mode(DOF_MATCH_INSTANT_HC);
                    ir_confirm_selected_plan(false);
                } else if (ir_is_prematch_team_selection_active() && dof_pt_in_rc(fx, fy, g_dof_rt.rc_pill_watch_box)) {
                    run_guarded_call(&dof_sync_live_club_inner, nullptr);
                    if (g_dof_state.coach.present && g_ir_rt.prematch_panel) {
                        dof_on_team_selection_submit(g_ir_rt.prematch_panel, g_ir_rt.prematch_tact);
                    }
                    dof_begin_match_mode(DOF_MATCH_WATCH_BOX);
                    ir_trigger_native_continue_key();
                    dof_sync_standalone_ui(true);
                }
                return 0;
            }
            if (g_dof_rt.ui_mode == 2u) {
                if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_close)) {
                    g_dof_rt.hub_open.store(false, std::memory_order_release);
                    g_dof_rt.sack_confirm_until_ms = 0u;
                    dof_sync_standalone_ui(true);
                    return 0;
                }
                if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_hdr_lang_toggle)) {
                    g_dof_cfg.lang_mode = ru ? DOF_LANG_EN : DOF_LANG_RU;
                    g_dof_role_si_inited = false;
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
                if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_hdr_profile_cycle)) {
                    uint8_t next_p = static_cast<uint8_t>((g_dof_cfg.club_profile + 1u) % 3u);
                    dof_set_career_mode_live(true, next_p, true);
                    return 0;
                }
                if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_hdr_mode_toggle)) {
                    dof_set_career_mode_live(false, g_dof_cfg.club_profile, true);
                    return 0;
                }
                for (int t = 0; t < 4; ++t) {
                    if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_tabs[t])) {
                        g_dof_rt.active_tab.store(static_cast<uint8_t>(t), std::memory_order_release);
                        g_dof_rt.sack_confirm_until_ms = 0u;
                        InvalidateRect(hwnd, nullptr, FALSE);
                        return 0;
                    }
                }
                if (g_dof_state.active_event_idx >= 0 && g_dof_state.active_event_idx < g_dof_evdb.count) {
                    int oc = g_dof_evdb.events[g_dof_state.active_event_idx].option_count;
                    for (int o = 0; o < oc; ++o) {
                        if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_btn_event_opt[o])) {
                            dof_apply_event_choice_live(o);
                            return 0;
                        }
                    }
                    return 0;
                }
                uint8_t tab = g_dof_rt.active_tab.load(std::memory_order_acquire);
                if (tab == 0u) {
                    if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_btn_back_coach)) {
                        g_dof_rt.sack_confirm_until_ms = 0u;
                        g_dof_state.coach.publicly_backed = true;
                        g_dof_state.coach_trust    = dof_clamp_0_100(g_dof_state.coach_trust + 10);
                        g_dof_state.dressing_room  = dof_clamp_0_100(g_dof_state.dressing_room + 4);
                        g_dof_state.board_pressure = dof_clamp_0_100(g_dof_state.board_pressure - 4);
                        snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast),
                                 ru ? "Публичная поддержка тренера (Тренер +10, Раздевалка +4, Совет -4)"
                                    : "Publicly backed Head Coach (Coach +10, Squad +4, Board -4)");
                        dof_save_sidecar_state();
                        InvalidateRect(hwnd, nullptr, FALSE);
                    } else if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_btn_warn_coach)) {
                        g_dof_rt.sack_confirm_until_ms = 0u;
                        g_dof_state.coach.warn_matches_left = 3;
                        g_dof_state.board_pressure = dof_clamp_0_100(g_dof_state.board_pressure + 6);
                        g_dof_state.coach_trust    = dof_clamp_0_100(g_dof_state.coach_trust - 8);
                        snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast),
                                 ru ? "Тренеру вынесено предупреждение на 3 матча (Совет +6, Тренер -8)"
                                    : "Formal 3-match warning issued to Head Coach (Board +6, Coach -8)");
                        dof_save_sidecar_state();
                        InvalidateRect(hwnd, nullptr, FALSE);
                    } else if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_btn_sack_coach)) {
                        DWORD now = GetTickCount();
                        if (g_dof_rt.sack_confirm_until_ms != 0u && now < g_dof_rt.sack_confirm_until_ms) {
                            dof_sack_coach_safe();
                        } else {
                            g_dof_rt.sack_confirm_until_ms = now + 4000u;
                            snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast),
                                     ru ? "Нажмите «Подтвердить увольнение?» ещё раз в течение 4 секунд"
                                        : "Click 'Confirm Sack Coach?' again within 4 seconds to confirm");
                        }
                        InvalidateRect(hwnd, nullptr, FALSE);
                    }
                } else if (tab == 2u) {
                    for (int c = 0; c < g_dof_rt.u23_cand_count && c < 6; ++c) {
                        if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_btn_proj_toggle[c])) {
                            int32_t uid = g_dof_rt.u23_cands[c].person_uid;
                            int free_slot = -1, exist_slot = -1;
                            for (int s = 0; s < DOF_MAX_PROJECTS; ++s) {
                                if (g_dof_state.projects[s].active && g_dof_state.projects[s].person_uid == uid) exist_slot = s;
                                else if (!g_dof_state.projects[s].active && free_slot < 0) free_slot = s;
                            }
                            if (exist_slot >= 0) {
                                g_dof_state.projects[exist_slot].active = false;
                                snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast),
                                         ru ? "%s снят со статуса Проектного игрока" : "Removed %s from Project Players",
                                         g_dof_rt.u23_cands[c].name);
                            } else {
                                int dst = (free_slot >= 0) ? free_slot : 1;
                                auto& pr = g_dof_state.projects[dst];
                                memset(&pr, 0, sizeof(pr));
                                pr.active = true; pr.person_uid = uid; pr.age = g_dof_rt.u23_cands[c].age;
                                snprintf(pr.name, sizeof(pr.name), "%s", g_dof_rt.u23_cands[c].name);
                                snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast),
                                         ru ? "%s назначен Проектным игроком #%d" : "Designated %s as Project Player #%d",
                                         pr.name, dst + 1);
                            }
                            dof_save_sidecar_state();
                            InvalidateRect(hwnd, nullptr, FALSE);
                            break;
                        }
                    }
                } else if (tab == 3u) {
                    if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_btn_refresh_radar)) {
                        g_dof_rt.force_bosman_diag_log = true;
                        run_guarded_call(&dof_sync_live_club_inner, nullptr);
                        snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast),
                                 ru ? "Сканер обновлён: Босман (%d), Аренды (%d)" : "Refreshed Bosman Radar (%d) & Loan Watch (%d)",
                                 g_dof_rt.bosman_count, g_dof_rt.loan_count);
                        InvalidateRect(hwnd, nullptr, FALSE);
                    } else {
                        for (int b = 0; b < g_dof_rt.bosman_count && b < 8; ++b) {
                            if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_bosman_rows[b])) {
                                dof_open_person_profile_by_uid(g_dof_rt.bosman[b].person_uid);
                                return 0;
                            }
                        }
                        for (int l = 0; l < g_dof_rt.loan_count && l < 4; ++l) {
                            if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_loan_rows[l])) {
                                dof_open_person_profile_by_uid(g_dof_rt.loans[l].person_uid);
                                return 0;
                            }
                        }
                    }
                }
                return 0;
            }
            return 0;
        }
        case WM_DESTROY:
            g_dof_d2d.release_rt();
            return 0;
        default:
            return DefWindowProcW(hwnd, msg, wp, lp);
    }
}

static void dof_sync_standalone_ui(bool force_repaint) {
    HWND parent = g_disp_hwnd.load(std::memory_order_acquire);
    if (!parent || !IsWindow(parent)) return;
    if (GetWindowThreadProcessId(parent, nullptr) != GetCurrentThreadId()) return;

    bool intro_vis = g_mbg_intro_active.load(std::memory_order_acquire);
    bool hd2d_vis  = g_hd2d_pitch_visible.load(std::memory_order_acquire);
    bool hub_open  = g_dof_cfg.active && g_dof_rt.hub_open.load(std::memory_order_acquire);
    bool watch_box = dof_is_watch_box_active();

    uint8_t want_mode = 0u;
    if (intro_vis && !hd2d_vis) {
        // Show sleek Main Menu Mode Switcher in BOTH Manager & DoF modes (0 gameplay hooks when Manager!)
        want_mode = 4u;
    } else if (g_dof_cfg.active) {
        if (hub_open) want_mode = 2u;
        else if (watch_box && hd2d_vis) want_mode = 3u;
        else if (!hd2d_vis && !ir_is_simulating() && !ir_is_modal_open()) want_mode = 1u;
    }

    HWND ch = g_dof_rt.ui_hwnd.load(std::memory_order_acquire);
    if (want_mode == 0u) {
        g_dof_rt.ui_mode = 0u;
        if (ch && IsWindow(ch) && IsWindowVisible(ch)) {
            ShowWindow(ch, SW_HIDE);
            g_dof_d2d.release_rt();
            InvalidateRect(parent, nullptr, FALSE);
        }
        return;
    }

    int lw = g_disp_log_w.load(std::memory_order_acquire);
    int lh = g_disp_log_h.load(std::memory_order_acquire);
    if (lw < 800 || lh < 560) {
        RECT crc{}; GetClientRect(parent, &crc);
        lw = crc.right - crc.left; lh = crc.bottom - crc.top;
    }
    if (lw < 640 || lh < 420) return;

    bool prematch = ir_is_prematch_team_selection_active();
    DofDockedLayout dlay = dof_compute_docked_layout_pure(lw, lh, prematch);
    int rx = dlay.sb_x, ry = dlay.sb_y, rw = dlay.sb_w, rh = dlay.sb_h;
    if (want_mode == 4u) {
        // Top-left open space above compact HD 2D++ preview box (zero overlap with right 394px menu column!)
        rx = 24;
        ry = 18;
        rw = 452;
        rh = g_dof_cfg.active ? 136 : 102;
        if (rx + rw > lw - 410) rw = std::max(300, lw - 434);
    } else if (want_mode == 1u) {
        // Organic Left Sidebar item strictly inside [0..172] rail (0 overlap with header/footer/content!)
        rx = dlay.sb_x;
        ry = dlay.sb_y;
        rw = dlay.sb_w;
        rh = dlay.sb_h;
    } else if (want_mode == 2u) {
        // Native Docked Central Content Area (scca: x=176, y=101, w=lw-180, h=lh-164)
        rx = dlay.hub_x;
        ry = dlay.hub_y;
        rw = dlay.hub_w;
        rh = dlay.hub_h;
    } else if (want_mode == 3u) {
        rw = 480; rh = 26;
        rx = (lw - rw) / 2;
        ry = 66;
    }

    int px = rx, py = ry, pw = rw, ph = rh;
    display_map_overlay_rect(static_cast<int16_t>(rx), static_cast<int16_t>(ry),
                             static_cast<int16_t>(rw), static_cast<int16_t>(rh),
                             &px, &py, &pw, &ph);
    if (pw < 80 || ph < 20) return;

    if (!ch || !IsWindow(ch)) {
        static const wchar_t kCls[] = L"FM2006_DoFHub_D2D";
        HINSTANCE hInst = GetModuleHandleW(nullptr);
        if (!g_dof_rt.ui_cls_reg) {
            WNDCLASSEXW wc{};
            wc.cbSize = sizeof(wc); wc.style = CS_OWNDC;
            wc.lpfnWndProc = &dof_standalone_wndproc;
            wc.hInstance = hInst; wc.lpszClassName = kCls;
            RegisterClassExW(&wc);
            g_dof_rt.ui_cls_reg = true;
        }
        ch = CreateWindowExW(WS_EX_NOPARENTNOTIFY, kCls, L"",
                             WS_CHILD | WS_CLIPSIBLINGS,
                             px, py, pw, ph, parent, nullptr, hInst, nullptr);
        if (!ch) return;
        g_dof_rt.ui_hwnd.store(ch, std::memory_order_release);
    }

    bool changed = (g_dof_rt.ui_mode != want_mode);
    g_dof_rt.ui_mode = want_mode;
    RECT cw{}; GetWindowRect(ch, &cw);
    MapWindowPoints(nullptr, parent, reinterpret_cast<LPPOINT>(&cw), 2);
    if (changed || cw.left != px || cw.top != py || (cw.right - cw.left) != pw || (cw.bottom - cw.top) != ph) {
        SetWindowPos(ch, HWND_TOP, px, py, pw, ph, SWP_NOACTIVATE);
        force_repaint = true;
    }
    if (!IsWindowVisible(ch)) { ShowWindow(ch, SW_SHOWNA); force_repaint = true; }
    if (force_repaint) InvalidateRect(ch, nullptr, FALSE);
}

static bool dof_handle_keydown(WPARAM vk) {
    bool ctrl  = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
    bool shift = (GetKeyState(VK_SHIFT)   & 0x8000) != 0;
    bool in_pitch = g_hd2d_pitch_visible.load(std::memory_order_acquire);

    // Ctrl+Shift+M cycles Manager -> DoF -> Club Owner -> Manager live anywhere!
    if (ctrl && shift && vk == 'M') {
        uint8_t next_cm = static_cast<uint8_t>((g_dof_cfg.career_mode + 1u) % 3u);
        dof_set_career_mode_v055_live(next_cm, g_dof_cfg.club_profile, true);
        return true;
    }
    if (!g_dof_cfg.active) return false;

    // F9 outside live 2D pitch OR Ctrl+Shift+D anywhere toggles DoF Hub (preserves F9 = HD 2D++ in matches!)
    if ((vk == VK_F9 && !in_pitch) || (ctrl && shift && vk == 'D')) {
        bool next = !g_dof_rt.hub_open.load(std::memory_order_acquire);
        if (next) {
            eco_close_hub_from_outside_click();
            run_guarded_call(&dof_sync_live_club_inner, nullptr);
            g_dof_rt.hub_opened_scid    = ir_get_active_scid();
            g_dof_rt.hub_opened_scr_ptr = dof_get_active_screen_ptr_safe();
        }
        g_dof_rt.hub_open.store(next, std::memory_order_release);
        g_dof_rt.sack_confirm_until_ms = 0u;
        dof_sync_standalone_ui(true);
        return true;
    }
    if (g_dof_rt.hub_open.load(std::memory_order_acquire)) {
        if (vk == VK_ESCAPE) {
            g_dof_rt.hub_open.store(false, std::memory_order_release);
            g_dof_rt.sack_confirm_until_ms = 0u;
            dof_sync_standalone_ui(true);
            return true;
        }
        if (vk >= '1' && vk <= '4') {
            g_dof_rt.active_tab.store(static_cast<uint8_t>(vk - '1'), std::memory_order_release);
            g_dof_rt.sack_confirm_until_ms = 0u;
            dof_sync_standalone_ui(true);
            return true;
        }
    }
    return false;
}

static void dof_poll_ui_from_wndproc(bool force) {
    bool intro_vis = g_mbg_intro_active.load(std::memory_order_acquire);
    // In Mode=manager outside Main Menu: zero polling cost (only hide once if child still visible)!
    if (!g_dof_cfg.active && !intro_vis) {
        if (g_dof_rt.ui_mode != 0u) dof_sync_standalone_ui(false);
        return;
    }
    DWORD now = GetTickCount();
    if (!force && (now - g_dof_rt.last_poll_ms) < 160u) return;
    g_dof_rt.last_poll_ms = now;
    if (g_dof_cfg.active && !intro_vis && !g_hd2d_pitch_visible.load(std::memory_order_acquire)) {
        // Docked UI Auto-Dismiss: if FM 2006 changed active screen (Continue / hotkey / navigation), auto-close Hub!
        if (g_dof_rt.hub_open.load(std::memory_order_acquire)) {
            int32_t cur_scid    = ir_get_active_scid();
            const void* cur_scr = dof_get_active_screen_ptr_safe();
            if (dof_should_autodismiss_on_screen_change_pure(true, g_dof_rt.hub_opened_scid, g_dof_rt.hub_opened_scr_ptr,
                                                             cur_scid, cur_scr)) {
                g_dof_rt.hub_open.store(false, std::memory_order_release);
                g_dof_rt.sack_confirm_until_ms = 0u;
                force = true;
            }
        }
        // Fallback Post-Match FT Commit when exiting match screen (guarantees FT commit even if mc_state==5 tick was skipped!)
        if (g_dof_rt.active_match_fx_ptr != nullptr && !ir_is_simulating() &&
            ir_get_active_scid() != IR_SCID_MATCH) {
            int ug = -1, og = -1, fmin = 0;
            bool is_off = true;
            uint32_t mid = 0u;
            int side = g_dof_rt.active_match_side;
            if (dof_read_fixture_score_safe(g_dof_rt.active_match_fx_ptr, side, &ug, &og, &fmin, &is_off, &mid) &&
                g_dof_rt.live_match_max_min_seen >= 70 &&
                (fmin >= 80 || g_dof_rt.live_match_max_min_seen >= 75)) {
                float uxg = (side == 1) ? g_ana.xg_total[1] : g_ana.xg_total[0];
                dof_end_match_rollback("match_exit_ft", ug, og, uxg, -1, g_dof_rt.active_match_fx_ptr, side);
            } else {
                g_dof_rt.active_match_fx_ptr     = nullptr;
                g_dof_rt.live_match_max_min_seen = 0;
            }
        }
        // Retry HC tactics + 'aatp' autopick on Team Selection once *0x014EF828 has switched to scid=25!
        if (ir_is_prematch_team_selection_active() && g_dof_state.coach.present &&
            g_ir_rt.prematch_panel && !g_dof_rt.autopick_done_for_panel) {
            dof_on_team_selection_enter(g_ir_rt.prematch_panel, g_ir_rt.prematch_tact);
        }
        DWORD interval = g_dof_rt.live_bound_ok ? 4000u : 750u;
        if ((now - g_dof_rt.last_scan_ms) >= interval) {
            g_dof_rt.last_scan_ms = now;
            run_guarded_call(&dof_sync_live_club_inner, nullptr);
        }
    }
    dof_sync_standalone_ui(force);
}

static void dof_shutdown_ui() {
    g_dof_d2d.release_all();
    HWND ch = g_dof_rt.ui_hwnd.exchange(nullptr, std::memory_order_acq_rel);
    if (ch && IsWindow(ch)) DestroyWindow(ch);
}

// -----------------------------------------------------------------------------
// 6. Live Match Tick Bridge — Always-On Director's Box Lock & Live HC Auto-Subs!
//    Called on EVERY MATCH_CONTROLLER::tick (0x0064A0F0) when Mode=dof is active!
// -----------------------------------------------------------------------------
static void dof_on_live_mc_tick(void* mc) {
    if (!g_dof_cfg.active || !ir_is_live_game_mc(mc)) return;

    const uint8_t* mcb = reinterpret_cast<const uint8_t*>(mc);
    int32_t st = *reinterpret_cast<const int32_t*>(mcb + 0x10u);
    uint8_t mode = g_dof_rt.match_mode.load(std::memory_order_acquire);

    // ALWAYS-ON DIRECTOR'S BOX LOCK: closes standard "Перейти к матчу" loophole!
    // Whenever Mode=dof enters ANY live match with a Head Coach present (not Caretaker),
    // automatically engage Watch from Box (or Instant HC if IR is running)!
    if (mode == DOF_MATCH_NONE && st != 5 && g_dof_state.coach.present) {
        if (ir_is_simulating() || g_ir_rt.pending_instant_result.load(std::memory_order_acquire)) {
            dof_begin_match_mode(DOF_MATCH_INSTANT_HC);
            mode = DOF_MATCH_INSTANT_HC;
        } else {
            dof_begin_match_mode(DOF_MATCH_WATCH_BOX);
            mode = DOF_MATCH_WATCH_BOX;
            dof_sync_standalone_ui(true);
        }
    }
    if (mode == DOF_MATCH_NONE) return;

    const uint8_t* mi = *reinterpret_cast<const uint8_t* const*>(mcb + 0x38u);
    const void* fx = dof_is_heap_ptr(mi) ? *reinterpret_cast<const void* const*>(mi + 0xA8u) : nullptr;
    if (dof_is_heap_ptr(fx)) {
        g_ir_rt.last_fx_ptr = fx;
        if (st >= 1 && st <= 4) {
            g_dof_rt.active_match_fx_ptr = fx;
            int side_live = ir_resolve_user_side_veh(mcb, mi, nullptr, nullptr);
            g_dof_rt.active_match_side = side_live;
            g_ir_rt.last_user_side     = side_live;
            int32_t csl_live = *reinterpret_cast<const int32_t*>(mi + 0xC8u);
            int rmin_live = mr_read_real_minute_veh(mi, csl_live);
            if (rmin_live > g_dof_rt.live_match_max_min_seen) {
                g_dof_rt.live_match_max_min_seen = rmin_live;
            }
        }
    }

    if (st == 5) {
        int side = g_ir_rt.last_user_side;
        if (dof_is_heap_ptr(mi)) {
            side = ir_resolve_user_side_veh(mcb, mi, nullptr, nullptr);
            g_ir_rt.last_user_side = side;
        }
        int ug = (side == 1) ? g_ana.score_away : g_ana.score_home;
        int og = (side == 1) ? g_ana.score_home : g_ana.score_away;
        int fx_ug = -1, fx_og = -1;
        if (dof_is_heap_ptr(fx) &&
            dof_read_fixture_score_safe(fx, side, &fx_ug, &fx_og, nullptr, nullptr, nullptr) &&
            fx_ug >= 0 && fx_og >= 0) {
            ug = fx_ug;
            og = fx_og;
        }
        float uxg = (side == 1) ? g_ana.xg_total[1] : g_ana.xg_total[0];
        int real_subs = g_dof_rt.box_subs_made;
        if (dof_is_heap_ptr(fx)) {
            int fx_s = static_cast<int>(mr_count_committed_subs_fx(fx, side));
            if (fx_s > real_subs) real_subs = fx_s;
        }
        dof_end_match_rollback("full_time", ug, og, uxg, real_subs, fx, side);
        return;
    }

    // LIVE WATCH FROM DIRECTOR'S BOX AUTO-SUBS:
    // FIXED: FM 2006 live play is st == 4 and Half-Time is st == 3 (NOT st == 2)!
    // Routed through verified ir_poll_live_autosubs (with DofAiSubScope pass-through + HC Use of Subs)!
    if (mode == DOF_MATCH_WATCH_BOX && (st == 3 || st == 4)) {
        if (!dof_is_heap_ptr(mi)) return;
        int32_t csl = *reinterpret_cast<const int32_t*>(mi + 0xC8u);
        int real_min = mr_read_real_minute_veh(mi, csl);
        if (real_min != g_dof_rt.box_last_min || st == 3) {
            g_dof_rt.box_last_min = real_min;
            InstantResultPlan hc_pl = dof_choose_plan_from_coach(g_dof_state.coach, g_dof_cfg.club_profile);
            g_ir_rt.selected_plan.store(static_cast<uint8_t>(hc_pl), std::memory_order_release);
            int made = ir_poll_live_autosubs(mc, st, csl, real_min);
            if (made > 0) {
                g_dof_rt.box_subs_made += made;
            }
        }
    }
}

// -----------------------------------------------------------------------------
// 7. INI Loader & Strict Zero-Hook Isolation when [CareerMode] Mode=manager
// -----------------------------------------------------------------------------
static void init_dof_mode_mod() {
    memset(&g_dof_cfg, 0, sizeof(g_dof_cfg));
    snprintf(g_dof_cfg.mode_str, sizeof(g_dof_cfg.mode_str), "manager");
    g_dof_cfg.active               = false;
    g_dof_cfg.club_profile         = DOF_PROFILE_STANDARD;
    g_dof_cfg.lang_mode            = DOF_LANG_AUTO;
    g_dof_cfg.global_event_cd_days = 24;
    g_dof_cfg.log_events           = true;
    g_dof_rt.hooks_installed       = 0u;
    g_dof_rt.role_hooks_installed  = false;
    g_dof_rt.live_bound_ok         = false;
    g_dof_rt.last_logged_bind_club = -1;
    g_dof_rt.last_logged_bind_hc   = -1;
    dof_init_default_state(g_dof_state, "active_dof_save");

    char ini_path[MAX_PATH] = {};
    HMODULE hm = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&init_dof_mode_mod), &hm) && hm) {
        wchar_t wmod[MAX_PATH] = {};
        if (GetModuleFileNameW(hm, wmod, MAX_PATH) > 0) {
            wchar_t* ws = wcsrchr(wmod, L'\\');
            if (ws) *ws = L'\0';
            wcsncpy(g_dof_cfg.base_dir, wmod, MAX_PATH - 1);
        }
        DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 24) {
            char* slash = strrchr(ini_path, '\\');
            if (slash) {
                strcpy(slash + 1, "fm2006_speedup.ini");
                snprintf(g_dof_cfg.ini_path, sizeof(g_dof_cfg.ini_path), "%s", ini_path);
                GetPrivateProfileStringA("CareerMode", "Mode", "manager",
                                         g_dof_cfg.mode_str, sizeof(g_dof_cfg.mode_str), ini_path);
                char prof[32] = {};
                GetPrivateProfileStringA("CareerMode", "ClubProfile", "standard",
                                         prof, sizeof(prof), ini_path);
                if (_stricmp(prof, "selling_club") == 0)       g_dof_cfg.club_profile = DOF_PROFILE_SELLING_CLUB;
                else if (_stricmp(prof, "youth_project") == 0) g_dof_cfg.club_profile = DOF_PROFILE_YOUTH_PROJECT;
                else                                           g_dof_cfg.club_profile = DOF_PROFILE_STANDARD;

                char lang[24] = {};
                GetPrivateProfileStringA("CareerMode", "Language", "auto", lang, sizeof(lang), ini_path);
                if (_stricmp(lang, "ru") == 0 || _stricmp(lang, "russian") == 0)      g_dof_cfg.lang_mode = DOF_LANG_RU;
                else if (_stricmp(lang, "en") == 0 || _stricmp(lang, "english") == 0) g_dof_cfg.lang_mode = DOF_LANG_EN;
                else                                                                  g_dof_cfg.lang_mode = DOF_LANG_AUTO;

                int gcd = static_cast<int>(GetPrivateProfileIntA("CareerMode", "GlobalEventCooldownDays", 24, ini_path));
                g_dof_cfg.global_event_cd_days = dof_clamp_i(gcd, DOF_MIN_GLOBAL_CD_DAYS, DOF_MAX_GLOBAL_CD_DAYS);
                g_dof_cfg.log_events = GetPrivateProfileIntA("CareerMode", "LogEvents", 1, ini_path) != 0;
            }
        }
    }

    char env_buf[16] = {};
    if (GetEnvironmentVariableA("FM2006_DOF_MODE", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        snprintf(g_dof_cfg.mode_str, sizeof(g_dof_cfg.mode_str), "dof");
    }
    if (GetEnvironmentVariableA("FM2006_OWNER_MODE", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        snprintf(g_dof_cfg.mode_str, sizeof(g_dof_cfg.mode_str), "owner");
    }
    if (GetEnvironmentVariableA("FM2006_NO_DOF", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        snprintf(g_dof_cfg.mode_str, sizeof(g_dof_cfg.mode_str), "manager");
    }

    if (_stricmp(g_dof_cfg.mode_str, "owner") == 0) {
        g_dof_cfg.career_mode = DOF_CAREER_OWNER;
        g_dof_cfg.active      = true;
    } else if (_stricmp(g_dof_cfg.mode_str, "dof") == 0) {
        g_dof_cfg.career_mode = DOF_CAREER_DOF;
        g_dof_cfg.active      = true;
    } else {
        g_dof_cfg.career_mode = DOF_CAREER_MANAGER;
        g_dof_cfg.active      = false;
    }
    if (!g_dof_cfg.active) {
        // STRICT VANILLA ISOLATION: 0 DoF/Owner gameplay/role hooks installed at startup!
        log_newgame_diag("CareerMode (Module 40 DoF/Owner): Mode=manager (0 DoF hooks installed, 100%% vanilla parity; Main Menu & Ctrl+Shift+M switcher ready)");
        return;
    }

    if (g_dof_cfg.base_dir[0]) {
        wchar_t ev_p[MAX_PATH] = {}, hof_p[MAX_PATH] = {};
        _snwprintf(ev_p,  MAX_PATH - 1, L"%ls\\data\\dof_events.json", g_dof_cfg.base_dir);
        _snwprintf(hof_p, MAX_PATH - 1, L"%ls\\dof_career.json", g_dof_cfg.base_dir);
        dof_load_events_json_file(ev_p, g_dof_evdb);
        dof_load_career_hof_file_safe(hof_p, g_dof_hof);
    }
    dof_ensure_role_hooks_installed();
    log_newgame_diag("CareerMode (Module 40 DoF/Owner): Mode=%s Profile=%s lang=%u events=%d/%d global_cd=%dd hof_seasons=%d hooks=%u (F9/F10/Ctrl+Shift+M)",
                     g_dof_cfg.mode_str,
                     dof_profile_ini_name(g_dof_cfg.club_profile),
                     static_cast<unsigned>(g_dof_cfg.lang_mode),
                     g_dof_evdb.count, DOF_MAX_EVENTS,
                     g_dof_cfg.global_event_cd_days, g_dof_hof.seasons_completed,
                     g_dof_rt.hooks_installed);
}
