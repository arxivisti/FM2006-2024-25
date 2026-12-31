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
#include "dof2_features_mod.h"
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
    // STRICT vtable guard: reject stub 0x010EF344 always; in live game require 0x010EFE14!
    return dof2_is_actual_cf_vt_strict(vt, g_orig_ir_mc_tick == nullptr);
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
// Binary-verified 1-Click Open Player Profile & Team/Training Navigation ('LINK' via 0x004C1150 -> active_scr->vt[3])
static constexpr uintptr_t VA_DOF_SCREEN_GOTO          = 0x00C816F0u; // SCREEN_MANAGER::goto_screen(SI_EVENT*)
static constexpr uintptr_t VA_DOF_BUILD_LINK_EVENT     = 0x004C1150u; // LINK_EVENT::ctor(obj_iface*, empty_var*, section_fourcc)
static constexpr uintptr_t VA_DOF_LINK_FROM_DBREF      = 0x004C10F0u; // LINK_EVENT::ctor(DB_REF*, section_fourcc)
static constexpr uintptr_t VA_DOF_EMPTY_VARIANT        = 0x014EF9CCu; // Global empty VARIANT passed to 0x004C1150
static constexpr uintptr_t VA_DOF_GAME_HANDLE_LINK     = 0x004C7F40u; // GAME_SCREEN_CLIENT::handle_link(SI_EVENT*)
static constexpr uintptr_t VA_DOF_VT_PERSON_SCREEN     = 0x00EAC244u; // PERSON_SCREEN vtable (+0x210 PERSON*)
static constexpr uintptr_t VA_DOF_VT_TRAINING_SCREEN   = 0x00EAF8BCu; // TRAINING_SCREEN vtable
static constexpr uintptr_t VA_DOF_ACTIVE_HUMAN_HANDLE  = 0x013228A8u; // Pointer to active human handle -> 0x00886840 -> PERSON*
static constexpr uintptr_t VA_DOF_RESOLVE_PERSON_HDL   = 0x00886840u; // PERSON* __thiscall(handle*)
static constexpr uintptr_t VA_DOF_SI_MSG_CTOR          = 0x00C66180u; // SI_MESSAGE::ctor(u8)
static constexpr uintptr_t VA_DOF_SI_MSG_SET_TYPE      = 0x00C659A0u; // SI_MESSAGE::set_type(u32 fourcc)
static constexpr uintptr_t VA_DOF_SI_MSG_SEND          = 0x00C65880u; // SI_MESSAGE::send()
static constexpr uintptr_t VA_DOF_SI_MSG_DTOR1         = 0x0040E590u; // SI_MESSAGE::~SI_MESSAGE() part 1
static constexpr uintptr_t VA_DOF_SI_MSG_DTOR2         = 0x00C59410u; // SI_STREAM::~SI_STREAM() part 2 (+0x68)
static constexpr uintptr_t VA_DOF_SCR_ATTACH_MSG       = 0x00C722A0u; // GAME_SCREEN_CLIENT::attach_msg(msg*, client_id)
static constexpr uintptr_t VA_DOF_CLIENT_ID_GLOB       = 0x012C0530u; // uint32_t active client session ID
static constexpr uintptr_t VA_DOF_STREAM_WRITE_U8      = 0x00C59740u; // SI_STREAM::write_u8(u8)
static constexpr uintptr_t VA_DOF_STREAM_WRITE_STR     = 0x00C59A00u; // SI_STREAM::write_fm_string(const FM_STRING*)
static constexpr uintptr_t VA_DOF_FM_STR_DTOR          = 0x00C50B30u; // FM_STRING::~FM_STRING()
static constexpr uintptr_t VA_DOF_SCOUT_MGR_GLOB       = 0x0132C298u; // g_SCOUT_MANAGER singleton
static constexpr uintptr_t VA_DOF_SCOUT_IS_SCOUTED     = 0x00782360u; // bool __thiscall(SCOUT_MGR*, PERSON* target, void* human_club_or_id)
static constexpr uintptr_t VA_DOF_SCOUT_PLAYER_FN      = 0x00782440u; // bool __thiscall(SCOUT_MGR*, PERSON* target, void* human_club_or_id, DATE* opt)
static constexpr uintptr_t VA_DOF_SERVER_SCOUT_PL      = 0x004E8360u; // void __cdecl(PERSON* target, PERSON* human_mgr)
static constexpr uintptr_t VA_DOF_SHORTLIST_MAN_GLOB   = 0x013304C0u; // g_SHORTLIST_MAN singleton
static constexpr uintptr_t VA_DOF_SHORTLIST_REM        = 0x0078A130u; // bool __thiscall(SHORTLIST_MAN*, PERSON* target, void* human_id, void* name, u32)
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
static constexpr uint32_t  DOF_FOURCC_LINK             = 0x4C494E4Bu; // 'LINK'
static constexpr uint32_t  DOF_FOURCC_PPLY             = 0x50706C79u; // 'Pply' (Player Profile)
static constexpr uint32_t  DOF_FOURCC_TTSP             = 0x74747370u; // 'ttsp' (Training Schedules Panel)
static constexpr uint32_t  DOF_FOURCC_TCIP             = 0x74636970u; // 'tcip' (Club Information Panel)
static constexpr uint32_t  DOF_FOURCC_SCP_Q            = 0x7363703Fu; // 'scp?' (Scout Player native Yes/No dialog)
static constexpr uint32_t  DOF_FOURCC_SCP_BANG         = 0x73637021u; // 'scp!' (Scout Player confirm -> sends 'sctp')
static constexpr uint32_t  DOF_FOURCC_SCTP             = 0x73637470u; // 'sctp' (Client->Server Scout Player packet)
static constexpr uint32_t  DOF_FOURCC_SLPR             = 0x736C7072u; // 'slpr' (Client->Server Add To Shortlist packet)
static constexpr uint32_t  DOF_FOURCC_SAVE             = 0x53415645u; // 'SAVE' (Native Save Game event)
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

// VirtualQuery-backed memory validation before any live native write or critical cross-DB pointer dereference
static inline bool dof_is_readable_mem(const void* ptr, size_t len) {
    if (!dof_is_heap_ptr(ptr) || len == 0u) return false;
    MEMORY_BASIC_INFORMATION mbi{};
    if (VirtualQuery(ptr, &mbi, sizeof(mbi)) == 0) return false;
    if (mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) != 0u) return false;
    DWORD p = mbi.Protect & 0xFFu;
    if (p != PAGE_READONLY && p != PAGE_READWRITE && p != PAGE_WRITECOPY &&
        p != PAGE_EXECUTE_READ && p != PAGE_EXECUTE_READWRITE && p != PAGE_EXECUTE_WRITECOPY) return false;
    uintptr_t end = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
    return (reinterpret_cast<uintptr_t>(ptr) + len <= end);
}

static inline bool dof_is_writable_mem(const void* ptr, size_t len) {
    if (!dof_is_heap_ptr(ptr) || len == 0u) return false;
    MEMORY_BASIC_INFORMATION mbi{};
    if (VirtualQuery(ptr, &mbi, sizeof(mbi)) == 0) return false;
    if (mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) != 0u) return false;
    DWORD p = mbi.Protect & 0xFFu;
    if (p != PAGE_READWRITE && p != PAGE_WRITECOPY &&
        p != PAGE_EXECUTE_READWRITE && p != PAGE_EXECUTE_WRITECOPY) return false;
    uintptr_t end = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
    return (reinterpret_cast<uintptr_t>(ptr) + len <= end);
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
            case DOF_PROFILE_SELLING_CLUB:  return "Клуб-продавец";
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
    bool         present;
    int32_t      person_uid;
    uint8_t      raw_job_role;             // Binary-verified job byte (e.g. 0x14) — READ-ONLY!
    void*        np_ptr;                   // ACTUAL_NON_PLAYER* (runtime only, never serialized)
    char         name[80];
    uint8_t      preferred_formation;
    uint8_t      attacking;                // 1..20 ([np_data+0x1C])
    uint8_t      directness;               // 1..20 ([np_data+0x1F])
    uint8_t      pressing;                 // 1..20 ([np_data+0x26])
    uint8_t      use_of_subs;              // 1..20 ([np_data+0x30])
    uint8_t      working_youngsters;       // 1..20 ([np_data+0x28])
    uint8_t      man_management;           // 1..20 (CA-scaled [np_data+0x3A])
    uint8_t      motivating;               // 1..20 (CA-scaled [np_data+0x3B])
    uint8_t      tactical_knowledge;       // 1..20 (CA-scaled [np_data+0x3D])
    int          warn_matches_left;        // 0 = none, 1..3 = formal warning probation
    bool         publicly_backed;          // true if DoF staked own reputation publicly
    Dof2CoachDna dna;                      // Full DoF 2.0 Tactical DNA Passport (4 formations + tendencies + stars)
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
    int16_t ca_est;                        // Internal ranking only — NEVER displayed raw in UI!
    bool    matches_wishlist;
    uint8_t pos_tier;                      // Dof2PosTier: Rotation / Prospect / Starter / Star
    Dof2ScoutFogReport scout_fog;          // Fog-of-war hidden risk & relationship tags!
    void*   person_sub_ptr;                // runtime only (re-verified by UID before profile open!)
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

    // DoF 2.0 (v0.5.5) Soft Influence, Board Requests & Anti-Arcade Sacking Cohesion Penalty
    int             sacking_penalty_matches;    // 4..6 matches temporary cohesion/morale drag after mid-season HC sack
    bool            prospect_promise_active;    // HC agreed to rotate prospect in
    int32_t         prospect_promise_uid;
    int             prospect_promise_matches_left;
    int             prospect_promise_poor_cnt;
    int32_t         last_prospect_req_day;      // 30-day cooldown
    int32_t         last_board_req_day;         // 45-day cooldown
    int32_t         last_persuade_day;          // 21-day cooldown
    bool            scouting_expanded;          // Approved by Board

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

// ---- Added rows in the native sidebar ---------------------------------------
// Rail tiles sit at x = 4; native rows start at y = 135 and are 20 px high.
static constexpr int DOF_NAV_X      = 13;
static constexpr int DOF_NAV_W      = 154;
static constexpr int DOF_NAV_HEAD   = 9;      // thin divider above the added rows
static constexpr int DOF_NAV_ACT_H  = 78;     // native three-line action box
static constexpr int DOF_NAV_ACT_BOTTOM = 75; // its distance from the bottom edge of the window
static constexpr int DOF_NAV_ACT_SIDE   = 3;  // it is this much wider than the rows on either side

struct DofNavPlace {
    int  y, h;                                // divider and rows, in game pixels
    int  head;                                // from y to the first row
    bool grouped;                             // folded into one [+] entry
    bool open;                                // ... which the user has opened
    bool grown;                               // the native frame is drawn longer to hold them
};

// The rows follow the last line of the native list. When both do not fit above `limit` they fold into one [+] entry,
// which always finds room under the frame the list scrolls in. An opened entry lies over the end of the list.
static inline DofNavPlace dof_nav_place_pure(const FmRect& list, const FmRect& box, int limit, int rows, bool open) {
    DofNavPlace p{};
    const int box_end = box.y + box.h;
    int end = list.y + list.h;
    if (end > box_end) end = box_end;                          // a longer list scrolls inside its frame
    if (end < box.y)   end = box.y;
    auto head = [&](int n) { const int h = limit - end - n * 20; return h > DOF_NAV_HEAD ? DOF_NAV_HEAD : h; };
    p.y = end;
    p.head = head(rows);
    p.h = p.head + rows * 20;
    if (p.head < 3) {
        p.grouped = true; p.open = open;
        p.head = head(1);
        if (p.head < 3) { p.head = 3; p.y = limit - 23; }
        p.h = p.head + 20;
        if (open) {
            p.head = DOF_NAV_HEAD; p.h = DOF_NAV_HEAD + 20 + rows * 20;
            int top = limit - p.h;
            top -= ((top - list.y) % 20 + 20) % 20;            // the native line above stays whole
            p.y = top < box.y ? box.y : top;
        }
    }
    p.grown = p.y + p.h > box_end;
    return p;
}

static inline bool dof_nav_same(const DofNavPlace& a, const DofNavPlace& b) {
    return a.y == b.y && a.h == b.h && a.head == b.head && a.grouped == b.grouped && a.open == b.open && a.grown == b.grown;
}

struct DofRuntime {
    std::atomic<bool>    hub_open{ false };
    std::atomic<uint8_t> active_tab{ 0u };        // 0=Coach, 1=Finance/Deals, 2=Projects/Wishlist, 3=Bosman/Loans/HoF
    std::atomic<uint8_t> match_mode{ DOF_MATCH_NONE };
    std::atomic<bool>    tactics_locked{ false };
    std::atomic<bool>    holiday_guard_flag{ false }; // Always MUST stay false!
    std::atomic<HWND>    ui_hwnd{ nullptr };
    uint8_t              ui_mode;                 // 0=hidden, 1=sidebar section, 3=Director's Box line, 4=main menu card
    int                  ui_x, ui_y;              // where ui_hwnd sits, in game pixels
    HWND                 hub_hwnd;                // Director of Football screen
    HWND                 dim_hwnd;                // one-row patch over the native active entry
    float                hub_hx, hub_hy;
    bool                 hub_hover;
    DofNavPlace          nav;                     // where the added rows stand now
    bool                 nav_open;                // the user has opened the folded entry
    bool                 nav_dark;                // a native dialog dims everything behind it
    bool                 nav_through;             // a native menu or dialog is in front: clicks are its own
    DWORD                nav_lost_ms;             // since when the game has no list on screen, 0 = it has
    int                  nav_list_h;              // height of the native list at the last poll
    int                  nav_guard_y;             // top of the coach's box in game pixels, 0 = none
    DWORD                nav_fold_ms;             // last click on the folded entry
    DWORD                hub_opened_ms;           // last time an added screen was opened
    bool                 hub_checked;             // ... and it has been compared with the game's screen since
    D2D1_RECT_F          rc_nav_group;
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
    Dof2BoardDossier     board_dossier;           // Live Chairman & Directors from CLUB+0xFC / +0x100
    Dof2FinanceSummary   fin_summary;             // Live 0x010EFE14 finance cockpit (retained %, wage/turnover %)
    uint8_t              best_scout_juda;         // Best club scout's CA-scaled Judging Ability (1..20)
    uint8_t              best_scout_judp;         // Best club scout's CA-scaled Judging Potential (1..20)
    char                 best_scout_name[64];
    int16_t              role_top1_ca[6];         // Per-role-group squad CA benchmarks for [Star]/[Starter] tagging
    int16_t              role_starter_avg_ca[6];
    int16_t              squad_avg_ca;
    char                 coach_opinion_line[220]; // Latest "Consult Head Coach" verdict
    int                  sidebar_item_count;
    Dof2SidebarItem      sidebar_items[DOF2_MAX_SIDEBAR_ITEMS];
    D2D1_RECT_F          rc_sidebar_rows[DOF2_MAX_SIDEBAR_ITEMS];
    bool                 coaching_guard_visible;  // True when bottom-left coaching micro buttons are covered in DoF save
    D2D1_RECT_F          rc_btn_prospect_req;
    D2D1_RECT_F          rc_btn_persuade_hc;
    D2D1_RECT_F          rc_btn_consult_hc;
    D2D1_RECT_F          rc_btn_board_req[3];     // 0=Budget, 1=Retained %, 2=Scouting
    D2D1_RECT_F          rc_bosman_ask_hc[8];     // Per-Bosman-row "Opinion" button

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
    D2D1_RECT_F rc_mm_sub[5];
    D2D1_RECT_F rc_mm_prof[3];
    D2D1_RECT_F rc_mm_era[ERA_MAX_PROFILES];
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
static void dof_note_hub_opened();
static bool dof_save_sidecar_state();
static bool dof_save_career_hof();
static void dof_apply_event_choice_live(int opt_idx);
static void dof_ensure_role_hooks_installed();
static bool dof_set_career_mode_live(bool enable_dof, uint8_t club_profile, bool persist_ini = true);
static bool dof_set_career_mode_v055_live(uint8_t new_career_mode, uint8_t club_profile, bool persist_ini = true);
static inline void eco_close_hub_from_outside_click();
static inline void eco_get_submodules_flags(bool* out_campus, bool* out_life, bool* out_merch, bool* out_tm = nullptr, bool* out_sc = nullptr);
static void eco_set_submodules_live(bool campus_en, bool pl_en, bool merch_en, bool persist_ini, bool tm_en = false, bool sc_en = false);
static void eco_set_submodules_internal(bool campus_en, bool pl_en, bool merch_en, bool persist_ini, bool tm_en = false, bool sc_en = false);
static bool eco_update_ini_all_sections_file(const wchar_t* ini_wpath,
                                             const char* mode_str, uint8_t club_profile,
                                             bool campus_en, bool pl_en, bool merch_en, bool tm_en = false, bool sc_en = false);
static void eco_open_hub_tab_live(uint8_t tab_idx);
static inline bool eco_is_club_bound();
static void eco_open_owner2_hub_live(uint8_t tab_idx);
static void eco_reset_runtime_for_save_switch();
static inline bool eco_is_any_enabled();
static void campus2_on_sidecar_load_w(const wchar_t* sidecar_w);
static bool campus2_on_sidecar_save_w(const wchar_t* sidecar_w, const Dof2SaveLockConfig& sc);
static bool campus2_is_hub_tab_open();
static bool owner2_is_hub_open();
static bool merch2_is_hub_tab_open();
static bool pl2_is_hub_tab_open();
static bool tm2_is_hub_tab_open();
static bool sc2_is_hub_tab_open();
static void eco_sync_standalone_ui(bool force_repaint);
static void dof_apply_native_board_shield_live();
static bool dof_open_person_profile_by_uid(int32_t person_uid, bool allow_from_eco = false);
static bool dof_open_native_training_screen(const void* team_ptr);
static bool dof_open_native_club_info_screen(const void* team_ptr);
static void* dof_get_active_human_person_iface_live();
static void dof_apply_save_lock_config_internal(const Dof2SaveLockConfig& cfg, const char* source_tag);
static void dof_finalize_save_entry_lock_if_needed();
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

// The same answer for the match drawing thread, which must not look into the game itself
static bool ana_ui_ru() {
    return g_dof_cfg.lang_mode == DOF_LANG_RU || (g_dof_cfg.lang_mode != DOF_LANG_EN && g_dof_rt.cached_is_ru);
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
    if (year < 1990 || year > 2200) { year = static_cast<int16_t>(era_start_year()); doy = 220; }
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
          is_3back ? "Defender for a back three"
                   : ((coach.attacking >= 13) ? "Quick full back who can cross" : "Reliable central defender"),
          is_3back ? "Защитник для игры в три центральных"
                   : ((coach.attacking >= 13) ? "Быстрый крайний защитник с хорошей подачей" : "Надёжный центральный защитник") },
        { 2, 0, "DM",
          is_4231 ? "Holding midfielder to play in a pair"
                  : (is_433 ? "Holding midfielder in front of the defence"
                            : ((coach.pressing >= 13) ? "Ball winner with a high work rate" : "Cover in defensive midfield")),
          is_4231 ? "Опорный полузащитник в пару"
                  : (is_433 ? "Опорный полузащитник перед обороной"
                            : ((coach.pressing >= 13) ? "Опорный полузащитник с хорошим отбором" : "Опорный полузащитник в состав")) },
        { 3, 0, "MC",
          is_3back ? "Central midfielder with stamina"
                   : ((coach.directness >= 13) ? "Central midfielder who can pass and run" : "Midfielder who keeps possession"),
          is_3back ? "Выносливый центральный полузащитник"
                   : ((coach.directness >= 13) ? "Центральный полузащитник с хорошим пасом" : "Полузащитник, умеющий держать мяч") },
        { 4, 0,
          is_433 ? "AM L/R" : (is_4231 ? "AMC" : "AM L/R/C"),
          is_433 ? "Quick wide forward"
                 : (is_4231 ? "Playmaker behind the striker"
                            : ((coach.attacking >= 13) ? "Skilful winger" : "Versatile attacking midfielder")),
          is_433 ? "Быстрый крайний нападающий"
                 : (is_4231 ? "Плеймейкер под нападающих"
                            : ((coach.attacking >= 13) ? "Техничный крайний полузащитник" : "Атакующий полузащитник в состав")) },
        { 5, 0, "ST",
          is_3back ? "Striker to play in a pair"
                   : (is_4231 ? "Complete centre forward"
                              : ((coach.directness >= 13) ? "Strong striker who scores goals" : "Mobile forward")),
          is_3back ? "Нападающий для игры в паре"
                   : (is_4231 ? "Универсальный центральный нападающий"
                              : ((coach.directness >= 13) ? "Мощный нападающий, хороший завершитель" : "Подвижный нападающий")) },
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

static bool dof_hub_left_by_game(DWORD now, int32_t* scid, const void** scr);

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
    int32_t            person_uid;
    char               name[64];
    uint8_t            age;
    uint8_t            role_group;
    char               pos_tag[16];
    int32_t            weekly_wage_gbp;
    int16_t            expiry_year;
    int16_t            expiry_day;
    int16_t            ca_est;
    int16_t            rep_world;
    uint8_t            pos_tier;
    Dof2ScoutFogReport scout_fog;
    void*              person_sub_ptr;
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

    auto run_pass = [&](int32_t eff_max_wage, int16_t eff_rep_slack, int16_t eff_min_ca, int32_t eff_max_days) {
        for (int i = 0; i < pool_cnt; ++i) {
            const auto& p = pool[i];
            int32_t exp_abs = static_cast<int32_t>(p.expiry_year) * 365 + static_cast<int32_t>(p.expiry_day);
            int32_t days_left = exp_abs - cur_abs_day;
            if (days_left < 0 || days_left > eff_max_days) continue;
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
                t.pos_tier         = p.pos_tier;
                t.scout_fog        = p.scout_fog;
                t.person_sub_ptr   = p.person_sub_ptr;
            }
        }
    };

    // Pass 1: Club-tier calibrated strict pass (<= 185d Bosman pre-contract window; hard <=15% wage cap!)
    int16_t min_ca_p1 = (club_rep > 0 && club_rep < 2500) ? 55 : ((club_rep > 0 && club_rep < 4500) ? 72 : 1);
    run_pass(max_weekly_wage_gbp, 2200, min_ca_p1, 185);

    // Pass 2: Small-club soft fallback (club_rep < 4500) relaxes CA & rep ONLY — NEVER breaches the 15% wage cap!
    if (allow_small_club_fallback && out_n < 5 && club_rep > 0 && club_rep < 4500) {
        run_pass(max_weekly_wage_gbp, 4500, 1, 185);
    }

    // Pass 3 (July-Dec Bosman Watchlist): when 0 players expire within <= 185d (early season), surface
    // end-of-season expiring contracts (<= 365d) under the exact same <=15% wage cap & club-tier filter!
    if (allow_small_club_fallback && out_n == 0) {
        run_pass(max_weekly_wage_gbp, 2200, min_ca_p1, 365);
        if (out_n < 5 && club_rep > 0 && club_rep < 4500) {
            run_pass(max_weekly_wage_gbp, 4500, 1, 365);
        }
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
    int boost = dof_project_player_priority_boost_pure(person_uid, condition_pct, injured, sent_off, g_dof_state.projects);
    if (g_dof_state.prospect_promise_active && g_dof_state.prospect_promise_uid == person_uid &&
        condition_pct >= 75u && !injured && !sent_off) {
        boost += 10; // Soft HC promise rotation priority!
    }
    return boost;
}

static inline bool dof_is_active() { return g_dof_cfg.active; }
static inline bool dof_is_hub_open() { return g_dof_cfg.active && g_dof_rt.hub_open.load(std::memory_order_acquire); }
static inline bool dof_is_watch_box_active() {
    return g_dof_cfg.active && (g_dof_rt.match_mode.load(std::memory_order_acquire) == DOF_MATCH_WATCH_BOX);
}
static inline bool dof_is_dof_coaching_locked() {
    return g_dof_cfg.active &&
           (g_dof_cfg.career_mode == DOF_CAREER_DOF || g_dof_cfg.career_mode == DOF_CAREER_OWNER) &&
           g_dof_state.coach.present &&
           !g_mbg_intro_active.load(std::memory_order_acquire);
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
        // Board Shield ("Щит спортдира") + Real Chairman Patience (+0x25) scaling on losing-streak pressure!
        int b_hit = (st.board_shield_matches > 0) ? -1 : -3;
        if (st.board_shield_matches == 0 && st.winless_streak >= 2 && g_dof_rt.board_dossier.patience > 0u) {
            float pmult = dof2_patience_pressure_mult_pure(g_dof_rt.board_dossier.patience);
            b_hit = -static_cast<int>(roundf(3.0f * pmult));
            if (b_hit > -1) b_hit = -1;
            if (b_hit < -6) b_hit = -6;
        }
        st.board_pressure = dof_clamp_0_100(st.board_pressure + b_hit);
        st.dressing_room  = dof_clamp_0_100(st.dressing_room - 2);
    } else {
        st.points_earned += 1;
        st.winless_streak++;
        st.win_streak = 0;
    }
    if (is_official && st.board_shield_matches > 0) st.board_shield_matches--;

    // Anti-Arcade Mid-Season Coach Sacking Cohesion Penalty (4..6 matches temporary morale/harmony drag)
    if (is_official && st.sacking_penalty_matches > 0) {
        st.sacking_penalty_matches--;
        if (user_goals <= opp_goals) {
            st.dressing_room = dof_clamp_0_100(st.dressing_room - 2);
        }
    }

    // Prospect Minutes Promise countdown & poor-form revocation check
    if (is_official && st.prospect_promise_active && st.prospect_promise_uid > 0) {
        bool played_p = false;
        for (int i = 0; i < n_played; ++i) {
            if (played_uids && played_uids[i] == st.prospect_promise_uid && played_mins && played_mins[i] >= 15) {
                played_p = true;
                break;
            }
        }
        if (played_p) {
            float est_rating = (user_goals > opp_goals) ? 7.0f : ((user_goals == opp_goals) ? 6.4f : 5.7f);
            dof2_check_prospect_promise_revoke_pure(
                st.prospect_promise_active, st.prospect_promise_matches_left,
                st.prospect_promise_poor_cnt, est_rating,
                st.coach.dna.discipline ? st.coach.dna.discipline : 11u);
        }
    }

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
        snprintf(lbl_buf, sizeof(lbl_buf), "Матч %d-%d", dg.user_goals, dg.opp_goals);
        snprintf(out_buf, sizeof(out_buf), "%s, замен: %d", res_c == 'W' ? "Победа" : (res_c == 'L' ? "Поражение" : "Ничья"), dg.hc_subs_made);
    } else {
        snprintf(lbl_buf, sizeof(lbl_buf), "Match %d-%d", dg.user_goals, dg.opp_goals);
        snprintf(out_buf, sizeof(out_buf), "%s, substitutions: %d", res_c == 'W' ? "Win" : (res_c == 'L' ? "Defeat" : "Draw"), dg.hc_subs_made);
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
    st.season_year      = static_cast<int16_t>(era_start_year());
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
             "  \"sacking_penalty_matches\": %d,\n"
             "  \"prospect_promise_active\": %d,\n"
             "  \"prospect_promise_uid\": %d,\n"
             "  \"prospect_promise_matches_left\": %d,\n"
             "  \"prospect_promise_poor_cnt\": %d,\n"
             "  \"last_prospect_req_day\": %d,\n"
             "  \"last_board_req_day\": %d,\n"
             "  \"last_persuade_day\": %d,\n"
             "  \"scouting_expanded\": %d,\n"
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
             st.board_shield_matches, st.sacking_penalty_matches,
             st.prospect_promise_active ? 1 : 0, st.prospect_promise_uid,
             st.prospect_promise_matches_left, st.prospect_promise_poor_cnt,
             st.last_prospect_req_day, st.last_board_req_day, st.last_persuade_day,
             st.scouting_expanded ? 1 : 0,
             st.last_window_audit_key, st.last_committed_match_id,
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
            else if (strcmp(key, "sacking_penalty_matches") == 0) tmp.sacking_penalty_matches = dof_clamp_i(static_cast<int>(iv), 0, 10);
            else if (strcmp(key, "prospect_promise_active") == 0) tmp.prospect_promise_active = (iv != 0);
            else if (strcmp(key, "prospect_promise_uid") == 0)    tmp.prospect_promise_uid    = static_cast<int32_t>(iv);
            else if (strcmp(key, "prospect_promise_matches_left") == 0) tmp.prospect_promise_matches_left = dof_clamp_i(static_cast<int>(iv), 0, 10);
            else if (strcmp(key, "prospect_promise_poor_cnt") == 0)     tmp.prospect_promise_poor_cnt     = dof_clamp_i(static_cast<int>(iv), 0, 10);
            else if (strcmp(key, "last_prospect_req_day") == 0)   tmp.last_prospect_req_day   = static_cast<int32_t>(iv);
            else if (strcmp(key, "last_board_req_day") == 0)      tmp.last_board_req_day      = static_cast<int32_t>(iv);
            else if (strcmp(key, "last_persuade_day") == 0)       tmp.last_persuade_day       = static_cast<int32_t>(iv);
            else if (strcmp(key, "scouting_expanded") == 0)       tmp.scouting_expanded       = (iv != 0);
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
    if (!dof_is_readable_mem(person_db, 8u) || person_uid <= 0) return nullptr;
    StepArray* parr = *reinterpret_cast<StepArray* const*>(reinterpret_cast<const uint8_t*>(person_db) + 0x04u);
    if (!dof_is_readable_mem(parr, sizeof(StepArray)) || parr->count <= 0 || parr->count > 950000) return nullptr;
    if (!dof_is_readable_mem(parr->data, 4u)) return nullptr;
    for (int32_t i = 0; i < parr->count; ++i) {
        const uint8_t* raw_obj = reinterpret_cast<const uint8_t*>(get_array_elem(parr, i));
        const uint8_t *iface = nullptr, *p = nullptr, *pl = nullptr, *np = nullptr;
        if (!dof_resolve_person_layout(raw_obj, &iface, &p, &pl, &np) || !dof_is_heap_ptr(iface)) continue;
        if (*reinterpret_cast<const int32_t*>(iface + 0x14u) == person_uid) {
            if (!dof_is_readable_mem(iface, 0x20u)) continue;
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

    // 2. Finances from ACTUAL_CLUB_FINANCE (CLUB + 0x118, STRICT vtable guard 0x010EFE14; reject stub 0x010EF344!)
    uint8_t* cf = *reinterpret_cast<uint8_t* const*>(human_club + 0x118u);
    if (dof_is_heap_ptr(cf) && dof2_read_finance_summary_pure(cf, g_orig_ir_mc_tick == nullptr, rt.fin_summary)) {
        rt.live_cf_ptr                = cf;
        st.balance_gbp                = rt.fin_summary.balance_gbp;
        st.rem_transfer_budget_gbp    = rt.fin_summary.rem_tb_gbp;
        st.season_transfer_budget_gbp = rt.fin_summary.season_tb_gbp;
        int32_t wb = rt.fin_summary.wage_budget_gbp;
        if (wb <= 0 && env.allow_sidecar_io && g_orig_ir_mc_tick != nullptr) {
            using AcfCalcWbudFn = int32_t (__thiscall*)(void*, uint8_t);
            int32_t calc_wb = reinterpret_cast<AcfCalcWbudFn>(VA_DOF_ACF_CALC_WAGE_BUDGET)(cf, 0u);
            if (calc_wb > 0 && calc_wb < 500000000) wb = calc_wb;
        }
        if (wb <= 0) wb = *reinterpret_cast<const int32_t*>(cf + 0x8Cu); // Legacy mock fallback
        st.wage_budget_gbp            = (wb > 0) ? wb : 0;
        rt.fin_summary.wage_budget_gbp = st.wage_budget_gbp;
        int32_t cw = rt.fin_summary.current_wages_gbp;
        if (cw <= 0 && env.allow_sidecar_io && g_orig_ir_mc_tick != nullptr) {
            using AcfCurWagesFn = int32_t (__thiscall*)(void*);
            int32_t calc_cw = reinterpret_cast<AcfCurWagesFn>(VA_DOF_ACF_GET_CUR_WAGES)(cf);
            if (calc_cw >= 0 && calc_cw < 500000000) cw = calc_cw;
        }
        st.current_wages_gbp            = (cw >= 0) ? cw : 0;
        rt.fin_summary.current_wages_gbp = st.current_wages_gbp;
    } else {
        rt.live_cf_ptr = nullptr;
        if (dof_is_heap_ptr(cf) && *reinterpret_cast<const uintptr_t*>(cf) == VA_DOF2_VT_STUB_CF) {
            st.balance_gbp = rt.fin_summary.balance_gbp;
        }
    }
    res.balance_gbp       = st.balance_gbp;
    res.rem_tb_gbp        = st.rem_transfer_budget_gbp;
    res.wage_budget_gbp   = st.wage_budget_gbp;
    res.current_wages_gbp = st.current_wages_gbp;
    res.rem_tb_disp       = static_cast<double>(st.rem_transfer_budget_gbp) * env.money_disp_rate;

    // 2B. Live Board & Chairman Dossier from CLUB+0xFC (Chairman*) & CLUB+0x100 (Directors*[], cnt +0x108 u8)
    memset(&rt.board_dossier, 0, sizeof(rt.board_dossier));
    rt.board_dossier.business = rt.board_dossier.interference = rt.board_dossier.patience = rt.board_dossier.resources = 10u;
    rt.board_dossier.ambition = rt.board_dossier.loyalty = rt.board_dossier.controversy = 10u;
    rt.board_dossier.sugar_daddy = rt.fin_summary.valid_actual_cf ? rt.fin_summary.sugar_daddy : 0u;
    {
        uint8_t dir_cnt = human_club[0x108u];
        if (dir_cnt > 32u) dir_cnt = 0u;
        rt.board_dossier.director_count = static_cast<int>(dir_cnt);

        const uint8_t* ch_raw = *reinterpret_cast<const uint8_t* const*>(human_club + 0xFCu);
        if (!dof_is_heap_ptr(ch_raw) && dir_cnt > 0u) {
            const uint8_t* const* d_arr = *reinterpret_cast<const uint8_t* const* const*>(human_club + 0x104u);
            if (dof_is_heap_ptr(d_arr) && dof_is_heap_ptr(d_arr[0])) ch_raw = d_arr[0];
        }
        const uint8_t *ch_if = nullptr, *ch_p = nullptr, *ch_np = nullptr;
        if (dof_is_heap_ptr(ch_raw) && dof_resolve_person_layout(ch_raw, &ch_if, &ch_p, nullptr, &ch_np) && dof_is_heap_ptr(ch_if)) {
            rt.board_dossier.has_chairman      = true;
            rt.board_dossier.chairman_uid      = *reinterpret_cast<const int32_t*>(ch_if + 0x14u);
            rt.board_dossier.chairman_job_role = dof_is_heap_ptr(ch_p - 0x88) ? *reinterpret_cast<const uint8_t*>(ch_p - 0x88) : 0x04u;
            dof_read_person_name_from_p_utf8(ch_p, rt.board_dossier.chairman_uid, rt.board_dossier.chairman_name, sizeof(rt.board_dossier.chairman_name));
            if (dof_is_heap_ptr(ch_np)) {
                const uint8_t* npd = *reinterpret_cast<const uint8_t* const*>(ch_np + 0x3Cu);
                if (dof_is_heap_ptr(npd)) {
                    auto c20 = [](uint8_t v) -> uint8_t { return (v >= 1u && v <= 20u) ? v : 10u; };
                    rt.board_dossier.business     = c20(npd[0x1Du]);
                    rt.board_dossier.interference = c20(npd[0x22u]);
                    rt.board_dossier.patience     = c20(npd[0x25u]);
                    rt.board_dossier.resources    = c20(npd[0x27u]);
                }
            }
            if (dof_is_heap_ptr(ch_p - 0x38)) {
                const uint8_t* pd = *reinterpret_cast<const uint8_t* const*>(ch_p - 0x38);
                if (dof_is_heap_ptr(pd)) {
                    auto c20 = [](uint8_t v) -> uint8_t { return (v >= 1u && v <= 20u) ? v : 10u; };
                    rt.board_dossier.ambition    = c20(pd[0x1Du]);
                    rt.board_dossier.loyalty     = c20(pd[0x1Eu]);
                    rt.board_dossier.controversy = c20(pd[0x23u]);
                }
            }
        }
    }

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

    // Compute per-role-group squad CA benchmarks for Smart Bosman [Star]/[Starter]/[Rotation]/[Prospect] tagging!
    memset(rt.role_top1_ca, 0, sizeof(rt.role_top1_ca));
    memset(rt.role_starter_avg_ca, 0, sizeof(rt.role_starter_avg_ca));
    rt.squad_avg_ca = 90;
    if (cur_sq_n > 0) {
        int sum_all = 0;
        int role_sum[6] = {}, role_cnt[6] = {};
        for (int si = 0; si < cur_sq_n; ++si) {
            sum_all += cur_sq_cas[si];
            uint8_t rg = cur_sq_rgs[si] < 6u ? cur_sq_rgs[si] : 3u;
            if (cur_sq_cas[si] > rt.role_top1_ca[rg]) rt.role_top1_ca[rg] = cur_sq_cas[si];
            role_sum[rg] += cur_sq_cas[si];
            role_cnt[rg]++;
        }
        rt.squad_avg_ca = static_cast<int16_t>(sum_all / cur_sq_n);
        for (int r = 0; r < 6; ++r) {
            rt.role_starter_avg_ca[r] = (role_cnt[r] > 0)
                ? static_cast<int16_t>((role_sum[r] / role_cnt[r] + rt.role_top1_ca[r]) / 2)
                : rt.squad_avg_ca;
        }
    }

    // 4. Single Fast Pass Over g_PERSON_DB (0x014EAA54 -> +0x04 StepArray!) for:
    //    (a) Club's Assistant Manager -> Head Coach (with full Deep Recon Tactical DNA!)
    //    (a2) Best Club Scout (0x0E) CA-scaled Judging Ability (+0x38) / Potential (+0x39) for Fog-of-War!
    //    (b) Fallback squad / U23 players + Loan Watch
    //    (c) Smart Bosman Radar with Positional Benchmark & Fog-of-War hidden risk / relationship tags!
    st.coach.present        = false;
    st.coach.np_ptr         = nullptr;
    rt.live_hc_person_ptr   = nullptr;
    rt.live_hc_contract_ptr = nullptr;
    rt.loan_count           = 0;
    rt.best_scout_juda      = 0u;
    rt.best_scout_judp      = 0u;
    rt.best_scout_name[0]   = '\0';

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
                //     + Exact Deep Recon NON_PLAYING_DATA (+0x1C..+0x43), CA-scaling (0x00A67E80), PERSON_DATA ([p-0x38])!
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
                        const uint8_t* pd_h = dof_is_heap_ptr(p - 0x38)
                            ? *reinterpret_cast<const uint8_t* const*>(p - 0x38) : nullptr;
                        dof2_fill_coach_dna_from_buffers_pure(
                            np,
                            dof_is_heap_ptr(npd) ? npd : nullptr,
                            dof_is_heap_ptr(pd_h) ? pd_h : nullptr,
                            st.coach.dna);
                        st.coach.attacking          = st.coach.dna.attacking;
                        st.coach.directness         = st.coach.dna.directness;
                        st.coach.pressing           = st.coach.dna.pressing;
                        st.coach.use_of_subs        = st.coach.dna.use_of_subs;
                        st.coach.working_youngsters = st.coach.dna.youngsters;
                        st.coach.man_management     = st.coach.dna.man_management;
                        st.coach.motivating         = st.coach.dna.motivating;
                        st.coach.tactical_knowledge = st.coach.dna.tactical_knowledge;
                    }
                }
                // (a2) Track Best Club Scout (0x0E) Judging Ability / Judging Potential for Fog-of-War!
                if (belongs_to_us && np) {
                    uint8_t eff_job = our_ct_job ? our_ct_job : pers_job;
                    if (eff_job == 0x0Eu || (eff_job & 0xFEu) == DOF_FM06_JOB_ASST_MGR) {
                        const uint8_t* npd = *reinterpret_cast<const uint8_t* const*>(np + 0x3Cu);
                        if (dof_is_heap_ptr(npd)) {
                            int16_t sca = *reinterpret_cast<const int16_t*>(np + 0x0Eu);
                            uint8_t ja  = dof2_scale_np_attr_pure(sca, npd[0x38u]);
                            uint8_t jp  = dof2_scale_np_attr_pure(sca, npd[0x39u]);
                            bool better = (eff_job == 0x0Eu)
                                ? (ja + jp > rt.best_scout_juda + rt.best_scout_judp || rt.best_scout_juda == 0u)
                                : (rt.best_scout_juda == 0u);
                            if (better) {
                                rt.best_scout_juda = ja;
                                rt.best_scout_judp = jp;
                                dof_read_person_name_from_p_utf8(p, puid, rt.best_scout_name, sizeof(rt.best_scout_name));
                            }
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
                // (c) Bosman Radar: expiring <= 185d (pre-contract) + <= 365d early-season watchlist!
                //     Binary-verified: CONTRACT+0x1C SI_DATE (+0x20 day, +0x22 year), +0x10 wage, pl+0x14 CA, pl+0x0E rep_world!
                else if (!belongs_to_us && pl && player_ct) {
                    int16_t exp_d  = *reinterpret_cast<const int16_t*>(player_ct + 0x20u);
                    int16_t exp_yr = *reinterpret_cast<const int16_t*>(player_ct + 0x22u);
                    if (exp_yr >= cur_yr && exp_yr <= cur_yr + 1 && exp_d >= 0 && exp_d <= 366) {
                        int32_t dleft = static_cast<int32_t>(exp_yr) * 365 + static_cast<int32_t>(exp_d) - abs_day;
                        if (dleft >= 0 && dleft <= 365) {
                            if (dleft <= 185) bdiag.exp_le_180++;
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
                                        uint8_t brg = bi.role_group < 6u ? bi.role_group : 3u;
                                        bi.pos_tier = static_cast<uint8_t>(dof2_classify_positional_tier_pure(
                                            ca16, bi.age, rt.role_top1_ca[brg], rt.role_starter_avg_ca[brg], rt.squad_avg_ca));
                                        // Read real hidden PLAYING_DATA (+0x5E/+0x61/+0x64/+0x65), Jadedness (+0x0C), RELATIONSHIPS ([p-0x34])!
                                        Dof2ScoutHiddenRaw hraw{};
                                        if (dof_is_heap_ptr(pd)) {
                                            hraw.dirtiness_20         = dof2_scale_pl_hidden_pure(pd[0x5Eu]);
                                            hraw.consistency_20       = dof2_scale_pl_hidden_pure(pd[0x61u]);
                                            hraw.important_matches_20 = dof2_scale_pl_hidden_pure(pd[0x64u]);
                                            hraw.injury_proneness_20  = dof2_scale_pl_hidden_pure(pd[0x65u]);
                                        }
                                        hraw.jadedness = *reinterpret_cast<const int16_t*>(pl + 0x0Cu);
                                        if (dof_is_heap_ptr(p - 0x34)) {
                                            const uint8_t* rels = *reinterpret_cast<const uint8_t* const*>(p - 0x34);
                                            if (dof_is_heap_ptr(rels)) {
                                                int8_t rcnt = *reinterpret_cast<const int8_t*>(rels + 8);
                                                const uint8_t* rdata = *reinterpret_cast<const uint8_t* const*>(rels + 4);
                                                if (rcnt > 0 && rcnt <= 24 && dof_is_heap_ptr(rdata)) {
                                                    for (int8_t ri = 0; ri < rcnt; ++ri) {
                                                        const uint8_t* ent = rdata + static_cast<size_t>(ri) * 8u;
                                                        const void* tgt = *reinterpret_cast<const void* const*>(ent);
                                                        uint8_t rtype = ent[5];
                                                        uint8_t rstr  = ent[6];
                                                        if (rstr > 100u) rstr = 100u;
                                                        if (tgt == human_club) {
                                                            if (rtype == 3u) hraw.club_rel_signed = static_cast<int8_t>(rstr);
                                                            else if (rtype == 4u) hraw.club_rel_signed = static_cast<int8_t>(-static_cast<int>(rstr));
                                                        } else if ((rt.live_hc_person_ptr && tgt == rt.live_hc_person_ptr) ||
                                                                   (rt.live_human_person_ptr && tgt == rt.live_human_person_ptr)) {
                                                            if (rtype == 1u) hraw.coach_rel_signed = static_cast<int8_t>(rstr);
                                                            else if (rtype == 2u) hraw.coach_rel_signed = static_cast<int8_t>(-static_cast<int>(rstr));
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                        uint8_t eff_ja = rt.best_scout_juda ? rt.best_scout_juda : (st.coach.present ? st.coach.dna.jud_ability : 8u);
                                        uint8_t eff_jp = rt.best_scout_judp ? rt.best_scout_judp : (st.coach.present ? st.coach.dna.jud_potential : 8u);
                                        bi.scout_fog = dof2_evaluate_scout_fog_tags_pure(hraw, eff_ja, eff_jp, puid);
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
                                 ru ? "%s: тренер доволен приобретением."
                                    : "%s: the head coach is pleased with the signing.",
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
                snprintf(jl_b, sizeof(jl_b), ru ? "Продан %s" : "%s sold", sold_name[0] ? sold_name : "Starter");
                snprintf(jo_b, sizeof(jo_b), ru ? "Замены нет, тренер недоволен" : "Not replaced, the head coach is unhappy");
                dof_utf8_copy_safe(je.choice_label, sizeof(je.choice_label), jl_b);
                dof_utf8_copy_safe(je.outcome_line, sizeof(je.outcome_line), jo_b);
                snprintf(rt.last_toast, sizeof(rt.last_toast), "%s. %s", jl_b, jo_b);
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
            // Apply Chairman Patience strictness adjustment to End-of-Season Verdict score!
            if (rt.board_dossier.patience > 0u) {
                int padj = dof2_patience_review_adj_pure(rt.board_dossier.patience);
                st.last_season_review.score_0_100 = dof_clamp_0_100(st.last_season_review.score_0_100 + padj);
            }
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
                     ru ? "Новое сообщение: %s"
                        : "New message: %s",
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
    if (g_orig_ir_mc_tick == nullptr) return; // Standalone x86 unit-test harness (fm2006_2024.exe not mapped)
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
    snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast), ru ? "%s" : "%s", out_line);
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
    st.sacking_penalty_matches = dof2_calc_sacking_cohesion_penalty_matches_pure(st.dressing_room, st.board_pressure);
    st.prospect_promise_active = false;
    st.prospect_promise_matches_left = 0;
    st.coach_trust             = 50;
    st.board_pressure          = dof_clamp_0_100(st.board_pressure + 4);
    st.dressing_room           = dof_clamp_0_100(st.dressing_room - 8);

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
             ru ? "%s уволен, компенсация %s. Команда привыкнет к переменам через %d матчей."
                : "%s has been dismissed, compensation %s. The squad needs %d matches to settle.",
             out.old_hc_name, s_comp, g_dof_state.sacking_penalty_matches);
    g_dof_rt.last_toast_ms = GetTickCount();

    log_newgame_diag("DOF_SACK_HC: old_hc=%s terminated_native=%d comp=%d board_shield=%d cohesion_pen=%d",
                     out.old_hc_name, out.terminated_native ? 1 : 0, out.comp_gbp,
                     out.board_shield_matches, g_dof_state.sacking_penalty_matches);

    dof_save_sidecar_state();
    // Immediately refresh FM 2006 Staff screen & DoF Hub!
    HWND parent = g_disp_hwnd.load(std::memory_order_acquire);
    if (parent && IsWindow(parent)) InvalidateRect(parent, nullptr, FALSE);
}

// -----------------------------------------------------------------------------
// 4C-2A. DoF 2.0 Live Interactive Actions: Board Requests & Coach Soft Influence
// -----------------------------------------------------------------------------
struct Dof2BoardApplyCtx {
    void*   cf_ptr;
    int32_t budget_delta;
    int     rev_pct_delta;
    bool    ok;
};

static void __cdecl dof2_apply_board_reward_inner(void* raw) {
    auto* c = reinterpret_cast<Dof2BoardApplyCtx*>(raw);
    c->ok = false;
    if (!dof_is_heap_ptr(c->cf_ptr)) return;
    uintptr_t vt = *reinterpret_cast<const uintptr_t*>(c->cf_ptr);
    if (!dof2_is_actual_cf_vt_strict(vt, g_orig_ir_mc_tick == nullptr)) return;
    uint8_t* cf = reinterpret_cast<uint8_t*>(c->cf_ptr);
    if (c->budget_delta > 0) {
        int32_t* p_rtb = reinterpret_cast<int32_t*>(cf + 0x1Cu);
        int32_t* p_stb = reinterpret_cast<int32_t*>(cf + 0x20u);
        *p_rtb = dof_clamp_money_gbp(static_cast<int64_t>(*p_rtb) + c->budget_delta);
        *p_stb = dof_clamp_money_gbp(static_cast<int64_t>(*p_stb) + c->budget_delta);
        g_dof_state.rem_transfer_budget_gbp    = *p_rtb;
        g_dof_state.season_transfer_budget_gbp = *p_stb;
        g_dof_rt.fin_summary.rem_tb_gbp        = *p_rtb;
        g_dof_rt.fin_summary.season_tb_gbp     = *p_stb;
        c->ok = true;
    }
    if (c->rev_pct_delta > 0) {
        int32_t* p_pct = reinterpret_cast<int32_t*>(cf + 0x24u);
        int32_t np = *p_pct + c->rev_pct_delta;
        if (np > 95) np = 95;
        if (np < 0)  np = 0;
        *p_pct = np;
        g_dof_rt.fin_summary.transfer_rev_pct = np;
        c->ok = true;
    }
}

static void dof_action_board_request(Dof2BoardReqKind kind) {
    bool ru = dof_is_ru_active();
    uint32_t gd = g_orig_ir_mc_tick ? *reinterpret_cast<const uint32_t*>(VA_DOF_GAME_DATE_U32) : 0u;
    int32_t abs_day = 2024 * 365 + 220;
    if (gd) dof_decode_fm_date(gd, nullptr, nullptr, nullptr, &abs_day);

    if (g_dof_state.last_board_req_day > 0 && (abs_day - g_dof_state.last_board_req_day) < 45) {
        int left = 45 - (abs_day - g_dof_state.last_board_req_day);
        snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast),
                 ru ? "Совет директоров рассмотрит новый запрос через %d дн." : "The board will consider another request in %d days.", left);
        g_dof_rt.last_toast_ms = GetTickCount();
        return;
    }
    g_dof_state.last_board_req_day = abs_day;
    uint32_t roll = (static_cast<uint32_t>(abs_day * 37 + g_dof_state.club_uid + static_cast<int>(kind) * 19)) % 100u;
    int32_t cur_pct = g_dof_rt.fin_summary.valid_actual_cf ? g_dof_rt.fin_summary.transfer_rev_pct : 50;
    Dof2BoardReqResult br = dof2_eval_board_request_pure(
        g_dof_rt.board_dossier, g_dof_state.board_confidence, g_dof_state.balance_gbp, cur_pct, kind, roll);

    if (br.approved) {
        if (kind == DOF2_BREQ_SCOUTING) {
            g_dof_state.scouting_expanded = true;
        } else {
            Dof2BoardApplyCtx actx{ g_dof_rt.live_cf_ptr, br.budget_delta_gbp, br.rev_pct_delta, false };
            run_guarded_call(&dof2_apply_board_reward_inner, &actx);
        }
    }
    g_dof_state.board_pressure = dof_clamp_0_100(g_dof_state.board_pressure + br.board_delta);
    snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast), "%s", ru ? br.reason_ru : br.reason_en);
    g_dof_rt.last_toast_ms = GetTickCount();
    dof_save_sidecar_state();
}

struct Dof2HcRelQuery {
    void* hc_iface;
    void* target_iface;
    int   signed_str;
};

static void __cdecl dof2_query_hc_player_rel_inner(void* raw) {
    auto* q = reinterpret_cast<Dof2HcRelQuery*>(raw);
    q->signed_str = 0;
    if (!dof_is_heap_ptr(q->hc_iface) || !dof_is_heap_ptr(q->target_iface)) return;
    const uint8_t *h_if = nullptr, *h_p = nullptr;
    if (!dof_resolve_person_layout(reinterpret_cast<const uint8_t*>(q->hc_iface), &h_if, &h_p, nullptr, nullptr)) return;
    if (!dof_is_heap_ptr(h_p - 0x34)) return;
    const uint8_t* rels = *reinterpret_cast<const uint8_t* const*>(h_p - 0x34);
    if (!dof_is_heap_ptr(rels)) return;
    int8_t cnt = *reinterpret_cast<const int8_t*>(rels + 8);
    const uint8_t* data = *reinterpret_cast<const uint8_t* const*>(rels + 4);
    if (cnt <= 0 || cnt > 24 || !dof_is_heap_ptr(data)) return;
    for (int8_t i = 0; i < cnt; ++i) {
        const uint8_t* ent = data + static_cast<size_t>(i) * 8u;
        if (*reinterpret_cast<const void* const*>(ent) == q->target_iface) {
            uint8_t rt = ent[5], st = ent[6];
            if (rt == 1u) { q->signed_str = static_cast<int>(st); return; }
            if (rt == 2u) { q->signed_str = -static_cast<int>(st); return; }
        }
    }
}

static void dof_action_request_prospect_minutes() {
    bool ru = dof_is_ru_active();
    if (!g_dof_state.coach.present) {
        snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast),
                 ru ? "Сначала наймите главного тренера." : "Hire a head coach first.");
        g_dof_rt.last_toast_ms = GetTickCount();
        return;
    }
    int32_t target_uid = 0; uint8_t target_age = 20u; const char* target_nm = nullptr; void* target_if = nullptr;
    for (int i = 0; i < DOF_MAX_PROJECTS; ++i) {
        if (g_dof_state.projects[i].active && g_dof_state.projects[i].person_uid > 0) {
            target_uid = g_dof_state.projects[i].person_uid;
            target_age = g_dof_state.projects[i].age;
            target_nm  = g_dof_state.projects[i].name;
            break;
        }
    }
    if (target_uid <= 0 && g_dof_rt.u23_cand_count > 0) {
        target_uid = g_dof_rt.u23_cands[0].person_uid;
        target_age = g_dof_rt.u23_cands[0].age;
        target_nm  = g_dof_rt.u23_cands[0].name;
        target_if  = g_dof_rt.u23_cands[0].person_sub_ptr;
    }
    if (target_uid <= 0) {
        snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast),
                 ru ? "В составе нет подходящих молодых игроков." : "There are no suitable young players.");
        g_dof_rt.last_toast_ms = GetTickCount();
        return;
    }
    if (!target_if) {
        for (int c = 0; c < g_dof_rt.u23_cand_count; ++c) {
            if (g_dof_rt.u23_cands[c].person_uid == target_uid) { target_if = g_dof_rt.u23_cands[c].person_sub_ptr; break; }
        }
    }

    uint32_t gd = g_orig_ir_mc_tick ? *reinterpret_cast<const uint32_t*>(VA_DOF_GAME_DATE_U32) : 0u;
    int32_t abs_day = 2024 * 365 + 220;
    if (gd) dof_decode_fm_date(gd, nullptr, nullptr, nullptr, &abs_day);
    if (g_dof_state.last_prospect_req_day > 0 && (abs_day - g_dof_state.last_prospect_req_day) < 30) {
        int left = 30 - (abs_day - g_dof_state.last_prospect_req_day);
        snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast),
                 ru ? "Вернуться к этому разговору можно через %d дн." : "You can raise this again in %d days.", left);
        g_dof_rt.last_toast_ms = GetTickCount();
        return;
    }
    g_dof_state.last_prospect_req_day = abs_day;

    Dof2HcRelQuery rq{ g_dof_rt.live_hc_person_ptr, target_if, 0 };
    if (target_if && g_dof_rt.live_hc_person_ptr) run_guarded_call(&dof2_query_hc_player_rel_inner, &rq);

    Dof2ProspectReqResult pr = dof2_eval_prospect_minutes_request_pure(
        g_dof_state.coach.dna, g_dof_state.coach_trust, rq.signed_str, target_age);
    if (pr.agreed) {
        g_dof_state.prospect_promise_active       = true;
        g_dof_state.prospect_promise_uid          = target_uid;
        g_dof_state.prospect_promise_matches_left = pr.promise_matches;
        g_dof_state.prospect_promise_poor_cnt     = 0;
    }
    g_dof_state.coach_trust = dof_clamp_0_100(g_dof_state.coach_trust + pr.trust_delta);
    snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast), "%s: %s",
             target_nm ? target_nm : "Prospect", ru ? pr.reason_ru : pr.reason_en);
    g_dof_rt.last_toast_ms = GetTickCount();
    dof_save_sidecar_state();
}

static void dof_action_persuade_coach() {
    bool ru = dof_is_ru_active();
    if (!g_dof_state.coach.present) return;
    uint32_t gd = g_orig_ir_mc_tick ? *reinterpret_cast<const uint32_t*>(VA_DOF_GAME_DATE_U32) : 0u;
    int32_t abs_day = 2024 * 365 + 220;
    if (gd) dof_decode_fm_date(gd, nullptr, nullptr, nullptr, &abs_day);
    if (g_dof_state.last_persuade_day > 0 && (abs_day - g_dof_state.last_persuade_day) < 21) {
        int left = 21 - (abs_day - g_dof_state.last_persuade_day);
        snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast),
                 ru ? "Вернуться к этому разговору можно через %d дн." : "You can raise this again in %d days.", left);
        g_dof_rt.last_toast_ms = GetTickCount();
        return;
    }
    g_dof_state.last_persuade_day = abs_day;
    uint32_t roll = (static_cast<uint32_t>(abs_day * 53 + g_dof_state.coach.person_uid)) % 100u;
    Dof2PersuadeResult r = dof2_eval_persuade_manager_pure(g_dof_state.coach.dna, g_dof_state.coach_trust, roll);
    g_dof_state.coach_trust   = dof_clamp_0_100(g_dof_state.coach_trust + r.trust_delta);
    g_dof_state.dressing_room = dof_clamp_0_100(g_dof_state.dressing_room + r.dressing_delta);
    if (r.succeeded) g_dof_state.star_sale_conflict_pending = false;
    snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast), "%s", ru ? r.msg_ru : r.msg_en);
    g_dof_rt.last_toast_ms = GetTickCount();
    dof_save_sidecar_state();
}

static void dof_action_consult_coach(int bosman_idx) {
    bool ru = dof_is_ru_active();
    if (!g_dof_state.coach.present) {
        snprintf(g_dof_rt.coach_opinion_line, sizeof(g_dof_rt.coach_opinion_line),
                 ru ? "Главного тренера нет." : "There is no head coach.");
        return;
    }
    if (bosman_idx >= 0 && bosman_idx < g_dof_rt.bosman_count) {
        const auto& bt = g_dof_rt.bosman[bosman_idx];
        Dof2CoachOpinion op = dof2_consult_coach_on_target_pure(
            g_dof_state.coach.dna, bt.role_group, bt.ca_est, g_dof_rt.squad_avg_ca, false, g_dof_state.dressing_room);
        snprintf(g_dof_rt.coach_opinion_line, sizeof(g_dof_rt.coach_opinion_line),
                 "%s (%s): %s", bt.name, bt.pos_tag, ru ? op.verdict_ru : op.verdict_en);
    } else if (g_dof_rt.known_squad_count > 0) {
        // Consult on top squad asset outgoing sale risk
        int best_i = 0;
        for (int i = 1; i < g_dof_rt.known_squad_count; ++i) {
            if (g_dof_rt.known_squad_cas[i] > g_dof_rt.known_squad_cas[best_i]) best_i = i;
        }
        Dof2CoachOpinion op = dof2_consult_coach_on_target_pure(
            g_dof_state.coach.dna, g_dof_rt.known_squad_rgs[best_i], g_dof_rt.known_squad_cas[best_i],
            g_dof_rt.squad_avg_ca, true, g_dof_state.dressing_room);
        snprintf(g_dof_rt.coach_opinion_line, sizeof(g_dof_rt.coach_opinion_line),
                 "%s (%s): %s", g_dof_rt.known_squad_names[best_i],
                 ru ? "продажа" : "sale", ru ? op.verdict_ru : op.verdict_en);
    } else {
        snprintf(g_dof_rt.coach_opinion_line, sizeof(g_dof_rt.coach_opinion_line),
                 ru ? "Спросите тренера об игроке на странице «Комплектование»."
                    : "Ask the coach about a player on the Recruitment page.");
    }
    snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast), "%s", g_dof_rt.coach_opinion_line);
    g_dof_rt.last_toast_ms = GetTickCount();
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
// 4D. Save-Scoped Career Lock + Main Menu Mode Switcher (ZERO Cross-Save Leak!)
// -----------------------------------------------------------------------------
static void dof_apply_save_lock_config_internal(const Dof2SaveLockConfig& cfg, const char* source_tag) {
    uint8_t cm = (cfg.career_mode <= DOF_CAREER_OWNER) ? cfg.career_mode : DOF_CAREER_MANAGER;
    uint8_t pr = (cfg.club_profile <= DOF_PROFILE_YOUTH_PROJECT) ? cfg.club_profile : DOF_PROFILE_STANDARD;
    bool enable_dof_or_owner = (cm != DOF_CAREER_MANAGER);

    g_dof_cfg.career_mode  = cm;
    g_dof_cfg.active       = enable_dof_or_owner;
    g_dof_cfg.club_profile = pr;
    snprintf(g_dof_cfg.mode_str, sizeof(g_dof_cfg.mode_str), "%s", dof2_mode_ini_token(cm));

    // Reset live runtime caches on save switch so ZERO state leaks between saves!
    g_dof_rt.hub_open.store(false, std::memory_order_release);
    g_dof_rt.match_mode.store(DOF_MATCH_NONE, std::memory_order_release);
    g_dof_rt.tactics_locked.store(false, std::memory_order_release);
    g_dof_rt.holiday_guard_flag.store(false, std::memory_order_release);
    g_dof_rt.live_bound_ok         = false;
    g_dof_rt.live_club_ptr         = nullptr;
    g_dof_rt.live_human_team_ptr   = nullptr;
    g_dof_rt.live_cf_ptr           = nullptr;
    g_dof_rt.live_hc_person_ptr    = nullptr;
    g_dof_rt.live_hc_contract_ptr  = nullptr;
    g_dof_rt.known_squad_count     = 0;
    g_dof_rt.known_squad_club_uid  = 0;
    g_dof_rt.bosman_count          = 0;
    g_dof_rt.loan_count            = 0;
    g_dof_rt.u23_cand_count        = 0;
    g_dof_rt.last_logged_bind_club = -1;
    g_dof_rt.last_logged_bind_hc   = -1;
    g_dof_rt.coach_opinion_line[0] = '\0';
    memset(&g_dof_rt.board_dossier, 0, sizeof(g_dof_rt.board_dossier));
    memset(&g_dof_rt.fin_summary, 0, sizeof(g_dof_rt.fin_summary));
    dof_init_default_state(g_dof_state, "active_dof_save");
    eco_reset_runtime_for_save_switch();

    if (enable_dof_or_owner) {
        if (!g_dof_evdb.loaded && g_dof_cfg.base_dir[0]) {
            wchar_t ev_p[MAX_PATH] = {}, hof_p[MAX_PATH] = {};
            _snwprintf(ev_p,  MAX_PATH - 1, L"%ls\\data\\dof_events.json", g_dof_cfg.base_dir);
            _snwprintf(hof_p, MAX_PATH - 1, L"%ls\\dof_career.json", g_dof_cfg.base_dir);
            dof_load_events_json_file(ev_p, g_dof_evdb);
            dof_load_career_hof_file_safe(hof_p, g_dof_hof);
        }
        dof_ensure_role_hooks_installed();
    }

    eco_set_submodules_internal(cfg.campus_enabled, cfg.personal_life_enabled, cfg.merch_enabled, false, cfg.train_med_enabled, cfg.scouting_enabled);
    g_mbg_dof_active_hint.store(g_dof_cfg.career_mode == DOF_CAREER_DOF, std::memory_order_release);

    if (g_dof_cfg.log_events) {
        log_newgame_diag("SAVE_LOCK_APPLY[%s]: locked=%d mode=%s profile=%s campus=%d life=%d merch=%d tm=%d sc=%d",
                         source_tag ? source_tag : "sync",
                         cfg.locked ? 1 : 0, g_dof_cfg.mode_str, dof_profile_ini_name(pr),
                         cfg.campus_enabled ? 1 : 0, cfg.personal_life_enabled ? 1 : 0,
                         cfg.merch_enabled ? 1 : 0, cfg.train_med_enabled ? 1 : 0, cfg.scouting_enabled ? 1 : 0);
    }
    HWND parent = g_disp_hwnd.load(std::memory_order_acquire);
    if (parent && IsWindow(parent)) InvalidateRect(parent, nullptr, FALSE);
    dof_sync_standalone_ui(true);
    eco_sync_standalone_ui(true);
}

static void dof_on_return_to_main_menu() {
    era_on_return_to_main_menu();
    nl_on_return_to_main_menu();
    bool was_in_save = g_dof2_lock.in_loaded_save.exchange(false, std::memory_order_acq_rel);
    g_dof2_lock.locked.store(false, std::memory_order_release);
    g_dof2_lock.active_fm_path[0] = L'\0';
    if (was_in_save) {
        // Only wipe pending_fm_path when actually exiting a loaded save back to Main Menu!
        // Never wipe pending_fm_path on a stray Main Menu 'shwn' during Load Game / Load Last Game!
        g_dof2_lock.pending_fm_path[0] = L'\0';
        // Restore user's Main Menu pre-selection cleanly with ZERO leakage from previous save!
        Dof2SaveLockConfig mcfg = g_dof2_lock.menu_cfg;
        mcfg.locked = false;
        g_dof2_lock.active_cfg = mcfg;
        dof_apply_save_lock_config_internal(mcfg, "return_to_menu");
    }
}

static void dof_on_start_new_game_menu() {
    // Explicitly clear any previously browsed/loaded pending save path when user clicks Start New Game ('NEW ')!
    g_dof2_lock.pending_fm_path[0] = L'\0';
    g_dof2_lock.active_fm_path[0]  = L'\0';
}

static void dof_on_fm_save_loaded_w(const wchar_t* fm_path) {
    if (!fm_path || !fm_path[0]) return;
    era_on_fm_save_loaded_w(fm_path);
    nl_on_fm_save_loaded_w(fm_path);
    // Clear live match substitution / VAR clock state on save switch (Save A -> Save B)!
    mr_reset_all_live_match_state();
    var_reset_match_state();
    wcsncpy(g_dof2_lock.pending_fm_path, fm_path, MAX_PATH - 1);
    g_dof2_lock.pending_fm_path[MAX_PATH - 1] = L'\0';
    g_dof2_lock.load_gen.fetch_add(1u, std::memory_order_acq_rel);
    if (g_dof_cfg.log_events) {
        const wchar_t* base = wcsrchr(fm_path, L'\\');
        const wchar_t* fn   = base ? (base + 1) : fm_path;
        char u8[128] = {};
        WideCharToMultiByte(CP_UTF8, 0, fn, -1, u8, sizeof(u8), nullptr, nullptr);
        log_newgame_diag("SAVE_LOCK_LOAD_DETECT: file='%s' in_save=%d",
                         u8, g_dof2_lock.in_loaded_save.load(std::memory_order_acquire) ? 1 : 0);
    }
    // If loading a DIFFERENT save directly from inside an already loaded game, apply immediately!
    if (g_dof2_lock.in_loaded_save.load(std::memory_order_acquire) &&
        !g_mbg_intro_active.load(std::memory_order_acquire) &&
        _wcsicmp(fm_path, g_dof2_lock.active_fm_path) != 0) {
        g_dof2_lock.applied_load_gen = 0u; // force re-apply on next poll tick!
    }
}

static void dof_on_fm_save_committed_w(const wchar_t* fm_path) {
    if (!fm_path || !fm_path[0]) return;
    if (dof_av_should_isolate_sidecar()) return;
    era_on_fm_save_committed_w(fm_path);
    nl_on_fm_save_committed_w(fm_path);
    wcsncpy(g_dof2_lock.active_fm_path, fm_path, MAX_PATH - 1);
    g_dof2_lock.active_fm_path[MAX_PATH - 1] = L'\0';

    // Lock current career config atomically into <save_name>.fm.ecosystem.json!
    Dof2SaveLockConfig sc = g_dof2_lock.active_cfg;
    sc.locked = true;
    sc.career_mode  = g_dof_cfg.career_mode;
    sc.club_profile = g_dof_cfg.club_profile;
    eco_get_submodules_flags(&sc.campus_enabled, &sc.personal_life_enabled, &sc.merch_enabled, &sc.train_med_enabled, &sc.scouting_enabled);
    g_dof2_lock.active_cfg = sc;
    g_dof2_lock.in_loaded_save.store(true, std::memory_order_release);
    g_dof2_lock.locked.store(true, std::memory_order_release);

    // Only create sidecar if non-vanilla OR sidecar already exists (keeps untouched vanilla saves clutter-free,
    // while writing explicit locked JSON + Campus 2.0 per-club DB UID state for every configured career save!)
    wchar_t sidecar_w[MAX_PATH] = {};
    dof2_build_ecosystem_sidecar_path_w(fm_path, sidecar_w, MAX_PATH);
    bool non_vanilla = (sc.career_mode != DOF_CAREER_MANAGER || sc.campus_enabled ||
                        sc.personal_life_enabled || sc.merch_enabled || sc.train_med_enabled || sc.scouting_enabled);
    if (non_vanilla || GetFileAttributesW(sidecar_w) != INVALID_FILE_ATTRIBUTES) {
        bool ok = campus2_on_sidecar_save_w(sidecar_w, sc);
        const wchar_t* base = wcsrchr(fm_path, L'\\');
        const wchar_t* fn   = base ? (base + 1) : fm_path;
        char u8[128] = {};
        WideCharToMultiByte(CP_UTF8, 0, fn, -1, u8, sizeof(u8), nullptr, nullptr);
        log_newgame_diag("SAVE_LOCK_WRITE: file='%s' mode=%s campus=%d life=%d merch=%d tm=%d sc=%d ok=%d",
                         u8, dof2_mode_ini_token(sc.career_mode), sc.campus_enabled ? 1 : 0,
                         sc.personal_life_enabled ? 1 : 0, sc.merch_enabled ? 1 : 0,
                         sc.train_med_enabled ? 1 : 0, sc.scouting_enabled ? 1 : 0, ok ? 1 : 0);
    }
    if (g_dof_cfg.active) dof_save_sidecar_state();
}

static void dof_finalize_save_entry_lock_if_needed() {
    if (g_mbg_intro_active.load(std::memory_order_acquire)) return;
    uint32_t cur_gen = g_dof2_lock.load_gen.load(std::memory_order_acquire);
    bool already_in  = g_dof2_lock.in_loaded_save.load(std::memory_order_acquire);
    if (already_in && cur_gen == g_dof2_lock.applied_load_gen) return;

    // Confirm a real game database is actually loaded (avoid locking during New Game setup dialogs!)
    if (g_orig_ir_mc_tick != nullptr) {
        void* cdb = *reinterpret_cast<void* const*>(VA_DOF_CLUB_DB_PTR);
        if (!dof_is_heap_ptr(cdb)) return;
        StepArray* carr = *reinterpret_cast<StepArray* const*>(reinterpret_cast<const uint8_t*>(cdb) + 0x04u);
        if (!dof_is_heap_ptr(carr) || carr->count < 100) return;
    }

    g_dof2_lock.applied_load_gen = cur_gen;
    g_dof2_lock.in_loaded_save.store(true, std::memory_order_release);
    g_dof2_lock.locked.store(true, std::memory_order_release);

    if (g_dof2_lock.pending_fm_path[0]) {
        wcsncpy(g_dof2_lock.active_fm_path, g_dof2_lock.pending_fm_path, MAX_PATH - 1);
        g_dof2_lock.active_fm_path[MAX_PATH - 1] = L'\0';
        wchar_t sidecar_w[MAX_PATH] = {};
        dof2_build_ecosystem_sidecar_path_w(g_dof2_lock.active_fm_path, sidecar_w, MAX_PATH);
        Dof2SaveLockConfig parsed{};
        bool has_sc = dof2_read_save_lock_safe_w(sidecar_w, parsed);
        Dof2SaveLockConfig resolved = dof2_resolve_loaded_save_lock_pure(
            has_sc, parsed, g_dof2_lock.has_env_test_override, g_dof2_lock.env_test_cfg);
        g_dof2_lock.active_cfg = resolved;
        dof_apply_save_lock_config_internal(resolved, has_sc ? "loaded_sidecar" : "loaded_vanilla");
        if (has_sc && (resolved.campus_enabled || resolved.personal_life_enabled ||
                       resolved.merch_enabled || resolved.train_med_enabled || resolved.scouting_enabled ||
                       resolved.career_mode == DOF_CAREER_OWNER)) {
            campus2_on_sidecar_load_w(sidecar_w);
        }
    } else {
        // Brand-new career started from Main Menu: lock the exact Main Menu selection for this save!
        Dof2SaveLockConfig ncfg = g_dof2_lock.menu_cfg;
        ncfg.locked = true;
        g_dof2_lock.active_cfg = ncfg;
        dof_apply_save_lock_config_internal(ncfg, "new_game_lock");
    }
}

static bool dof_set_career_mode_v055_live(uint8_t new_career_mode, uint8_t club_profile, bool persist_ini) {
    // SAVE-SCOPED LOCK: switching career mode or philosophy is STRICTLY forbidden inside a loaded save!
    if (dof2_is_mode_switch_locked()) {
        bool ru = dof_is_ru_active();
        snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast),
                 ru ? "Роль в этой карьере: %s. Её выбирают в главном меню перед новой игрой."
                    : "Role in this career: %s. It is chosen on the main menu before a new game.",
                 ru ? dof2_mode_str_ru(g_dof_cfg.career_mode) : dof2_mode_str_en(g_dof_cfg.career_mode));
        g_dof_rt.last_toast_ms = GetTickCount();
        log_newgame_diag("SAVE_LOCK_BLOCKED_SWITCH: active_mode=%s attempted=%u",
                         g_dof_cfg.mode_str, static_cast<unsigned>(new_career_mode));
        dof_sync_standalone_ui(true);
        return false;
    }

    if (new_career_mode > DOF_CAREER_OWNER) new_career_mode = DOF_CAREER_MANAGER;
    if (club_profile > DOF_PROFILE_YOUTH_PROJECT) club_profile = DOF_PROFILE_STANDARD;
    bool enable_dof_or_owner = (new_career_mode != DOF_CAREER_MANAGER);
    g_dof_cfg.career_mode  = new_career_mode;
    g_dof_cfg.active       = enable_dof_or_owner;
    g_dof_cfg.club_profile = club_profile;
    g_dof2_lock.menu_cfg.career_mode  = new_career_mode;
    g_dof2_lock.menu_cfg.club_profile = club_profile;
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
        bool sc = false, sp = false, sm = false, stm = false, ssc = false;
        eco_get_submodules_flags(&sc, &sp, &sm, &stm, &ssc);
        saved = eco_update_ini_all_sections_file(ini_w, mstr, club_profile, sc, sp, sm, stm, ssc);
    }

    bool ru = dof_is_ru_active();
    const char* mlbl = (new_career_mode == DOF_CAREER_OWNER) ? (ru ? "Владелец клуба" : "Club Owner")
                     : ((new_career_mode == DOF_CAREER_DOF)  ? (ru ? "Спортивный директор" : "Director of Football")
                                                             : (ru ? "Менеджер" : "Manager"));
    snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast),
             ru ? "Новая карьера: %s, %s"
                : "New career: %s, %s",
             mlbl, dof_profile_name(club_profile, ru));
    g_dof_rt.last_toast_ms = GetTickCount();

    log_newgame_diag("DOF_MODE_SWITCH: mode=%s profile=%s persisted=%d",
                     g_dof_cfg.mode_str, dof_profile_ini_name(club_profile), saved ? 1 : 0);

    g_mbg_dof_active_hint.store(g_dof_cfg.career_mode == DOF_CAREER_DOF, std::memory_order_release);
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

static void* dof_get_active_human_person_iface_live() {
    if (g_orig_ir_mc_tick == nullptr) return nullptr;
    void* hdl = *reinterpret_cast<void* const*>(VA_DOF_ACTIVE_HUMAN_HANDLE);
    if (!dof_is_readable_mem(hdl, 4u)) return nullptr;
    using ResolveFn = void* (__thiscall*)(void*);
    void* p = reinterpret_cast<ResolveFn>(VA_DOF_RESOLVE_PERSON_HDL)(hdl);
    return dof_is_readable_mem(p, 0x20u) ? p : nullptr;
}

struct DofOpenLinkCtx {
    void*    obj_iface;
    int32_t  person_uid;
    uint32_t section_fourcc;
    bool     ok;
};

// Binary-verified FM 2006 native 'LINK' event navigation (0x004C1150 -> active_scr->vt[3] @ 0x004C1E76)
static void __cdecl dof_dispatch_native_link_inner(void* raw) {
    auto* c = reinterpret_cast<DofOpenLinkCtx*>(raw);
    c->ok = false;
    if (!c || g_orig_ir_mc_tick == nullptr) return;

    void* obj_iface = c->obj_iface;
    if (!obj_iface && c->person_uid > 0) {
        // Always re-verify PERSON* from g_PERSON_DB by UID with VirtualQuery so stale pointers can NEVER crash!
        void* person_db = *reinterpret_cast<void* const*>(VA_DOF_PERSON_DB_PTR);
        obj_iface = dof_find_person_iface_by_uid_pure(person_db, c->person_uid);
    }
    if (!dof_is_readable_mem(obj_iface, 0x20u)) return;

    const uintptr_t* ovt = *reinterpret_cast<const uintptr_t* const*>(obj_iface);
    if (!is_plausible_ptr(ovt) || ovt[9] < 0x00401000u || ovt[9] >= 0x00E80000u) return;

    void* active_scr = *reinterpret_cast<void* const*>(VA_IR_ACTIVE_SCREEN);
    if (!dof_is_readable_mem(active_scr, 0x80u)) return;
    const uintptr_t* svt = *reinterpret_cast<const uintptr_t* const*>(active_scr);
    if (!is_plausible_ptr(svt) || svt[3] < 0x00401000u || svt[3] >= 0x00E80000u) return;

    using BuildLinkFn = void* (__thiscall*)(void*, const void*, const void*, uint32_t);
    using SendEvtFn   = uint8_t (__thiscall*)(void*, void*);
    using EvDtorFn    = void (__thiscall*)(void*);

    alignas(8) uint8_t ev[0x80] = {};
    reinterpret_cast<BuildLinkFn>(VA_DOF_BUILD_LINK_EVENT)(
        ev, obj_iface, reinterpret_cast<const void*>(VA_DOF_EMPTY_VARIANT), c->section_fourcc);
    reinterpret_cast<SendEvtFn>(svt[3])(active_scr, ev);
    reinterpret_cast<EvDtorFn>(VA_DOF_SI_EVT_DTOR)(ev);
    c->ok = true;
}

static bool dof_open_person_profile_by_uid(int32_t person_uid, bool allow_from_eco) {
    if ((!g_dof_cfg.active && !allow_from_eco) || person_uid <= 0) return false;
    DofOpenLinkCtx ctx{ nullptr, person_uid, DOF_FOURCC_PPLY, false };
    bool ok = run_guarded_call(&dof_dispatch_native_link_inner, &ctx) && ctx.ok;
    if (ok) {
        g_dof_rt.hub_open.store(false, std::memory_order_release);
        eco_close_hub_from_outside_click();
        g_dof_rt.sack_confirm_until_ms = 0u;
        dof_sync_standalone_ui(true);
        HWND parent = g_disp_hwnd.load(std::memory_order_acquire);
        if (parent && IsWindow(parent)) {
            SetFocus(parent);
            InvalidateRect(parent, nullptr, FALSE);
        }
        log_newgame_diag("DOF_OPEN_PROFILE: person_uid=%d link_Pply=1 ok=1", person_uid);
    } else {
        log_newgame_diag("DOF_OPEN_PROFILE: person_uid=%d link_Pply=0 ok=0", person_uid);
    }
    return ok;
}

static bool dof_open_native_training_screen(const void* team_ptr) {
    if (!dof_is_heap_ptr(team_ptr)) return false;
    DofOpenLinkCtx ctx{ const_cast<void*>(team_ptr), 0, DOF_FOURCC_TTSP, false };
    bool ok = run_guarded_call(&dof_dispatch_native_link_inner, &ctx) && ctx.ok;
    if (ok) {
        g_dof_rt.hub_open.store(false, std::memory_order_release);
        eco_close_hub_from_outside_click();
        dof_sync_standalone_ui(true);
        HWND parent = g_disp_hwnd.load(std::memory_order_acquire);
        if (parent && IsWindow(parent)) {
            SetFocus(parent);
            InvalidateRect(parent, nullptr, FALSE);
        }
        log_newgame_diag("TM2_OPEN_NATIVE_TRAINING: team=0x%08X link_ttsp=1 ok=1",
                         static_cast<unsigned>(reinterpret_cast<uintptr_t>(team_ptr)));
    }
    return ok;
}

static bool dof_open_native_club_info_screen(const void* team_ptr) {
    if (!dof_is_heap_ptr(team_ptr)) return false;
    DofOpenLinkCtx ctx{ const_cast<void*>(team_ptr), 0, DOF_FOURCC_TCIP, false };
    bool ok = run_guarded_call(&dof_dispatch_native_link_inner, &ctx) && ctx.ok;
    if (ok) {
        g_dof_rt.hub_open.store(false, std::memory_order_release);
        eco_close_hub_from_outside_click();
        dof_sync_standalone_ui(true);
        HWND parent = g_disp_hwnd.load(std::memory_order_acquire);
        if (parent && IsWindow(parent)) {
            SetFocus(parent);
            InvalidateRect(parent, nullptr, FALSE);
        }
        log_newgame_diag("M2_OPEN_NATIVE_CLUB_INFO: team=0x%08X link_tcip=1 ok=1",
                         static_cast<unsigned>(reinterpret_cast<uintptr_t>(team_ptr)));
    }
    return ok;
}

// -----------------------------------------------------------------------------
// 5. Direct2D surfaces: main menu card, sidebar section, Director's Box line and
//    the Director of Football screen. All of them are drawn with the native kit
//    (fm_native_ui_mod.h), so tiles, colours and type come from the active skin.
// -----------------------------------------------------------------------------
struct DofD2DTextCache {
    IDWriteTextFormat* f_hdr;
    IDWriteTextFormat* f_sub;
    IDWriteTextFormat* f_body;
    IDWriteTextFormat* f_body_wrap;
    IDWriteTextFormat* f_btn;
    IDWriteTextFormat* f_small;
    IDWriteTextFormat* f_small_l;
    FmUiRes            ui;                       // native kit: tiles + text formats
    void release() {
        ui.release();
        if (f_small_l)   { f_small_l->Release();   f_small_l   = nullptr; }
        if (f_small)     { f_small->Release();     f_small     = nullptr; }
        if (f_btn)       { f_btn->Release();       f_btn       = nullptr; }
        if (f_body_wrap) { f_body_wrap->Release(); f_body_wrap = nullptr; }
        if (f_body)      { f_body->Release();      f_body      = nullptr; }
        if (f_sub)       { f_sub->Release();       f_sub       = nullptr; }
        if (f_hdr)       { f_hdr->Release();       f_hdr       = nullptr; }
    }
    bool ensure(IDWriteFactory* dw) {
        if (!dw) return false;
        bool kit = ui.ensure_text(dw);
        if (f_hdr && f_sub && f_body && f_body_wrap && f_btn && f_small && f_small_l) return kit;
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
        mk(10.5f, DWRITE_FONT_WEIGHT_NORMAL,    DWRITE_TEXT_ALIGNMENT_LEADING, false, &f_small_l);
        return kit && (f_hdr && f_sub && f_body && f_body_wrap && f_btn && f_small && f_small_l);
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
        txt.ui.release_target();                 // tiles belong to the target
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

static DofUiD2DResources g_dof_d2d     = {};    // sidebar section, main menu card, Director's Box line
static DofUiD2DResources g_dof_hub_d2d = {};    // Director of Football screen

static inline bool dof_pt_in_rc(float x, float y, D2D1_RECT_F r) {
    return (x >= r.left && x <= r.right && y >= r.top && y <= r.bottom);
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

// Docked surfaces work in game pixels: at a display scale above 1.0 the whole picture is
// scaled with the game, so the text keeps the size of the text around it.
static inline float dof_ui_scale() {
    float s = display_get_active_scale();
    return (s > 1.001f) ? s : 1.0f;
}

// Drawing context for the central area (native content container: 176, 101, w - 180, h - 164).
static FmUi fmui_begin_docked(ID2D1RenderTarget* rt, ID2D1SolidColorBrush* br, DofD2DTextCache& tx, float fw, float fh, bool ru) {
    return fmui_begin(rt, br, tx.ui, fw, fh, ru, 176.f, 101.f, fw + 180.f, fh + 164.f);
}

// 1..20 attributes in the four colours of the native player profile.
static uint32_t dof_attr_rgb(const FmUi& u, int v) {
    if (v >= 16) return u.c->top;
    if (v >= 11) return u.c->good;
    return (v >= 6) ? u.c->text : u.c->low;
}

static void dof_attr_row(FmUi& u, float x0, float x1, float y, const char* label, int v) {
    fmui_row_bg(u, x0, x1, y);
    char n[8]; snprintf(n, sizeof(n), "%d", v);
    fmui_cell(u, x0, x1 - 34.f, y, label, u.c->text);
    fmui_cell(u, x1 - 34.f, x1, y, n, dof_attr_rgb(u, v), FA_R);
}

// Chairman interference is a risk: amber, then red. Never green.
static uint32_t dof_risk_rgb(const FmUi& u, int pct) { return (pct >= 65) ? u.c->alert : u.c->warn; }

static const char* dof_season_focus_text(int month, bool ru, const char** hint) {
    struct F { const char* n_ru; const char* n_en; const char* h_ru; const char* h_en; };
    static const F k[6] = {
        { "Летнее окно",           "Summer transfer window", "Комплектование состава и подготовка к сезону",       "Squad building and pre-season planning" },
        { "Итоги летнего окна",    "Summer signings review", "Оценка новичков и заявка на сезон",                  "Judge the new arrivals and settle registration" },
        { "Истекающие контракты",  "Expiring contracts",     "С 1 января можно договариваться с игроками, чей контракт истекает", "From 1 January players with expiring contracts can be approached" },
        { "Зимнее окно",           "Winter transfer window", "Запросы тренера и защита лидеров",                   "Meet the coach's requests and keep the key players" },
        { "Продления и аренды",    "Renewals and loans",     "Новые контракты лидерам и контроль арендованных",    "New deals for key players and a check on loans" },
        { "Итоги сезона",          "Season review",          "Оценка трансферов и работы тренера",                 "Assess the transfers and the head coach" },
    };
    int i = (month >= 6 && month <= 8) ? 0 : (month == 9 || month == 10) ? 1 : (month >= 11) ? 2 : (month == 1) ? 3 : (month <= 4) ? 4 : 5;
    if (hint) *hint = ru ? k[i].h_ru : k[i].h_en;
    return ru ? k[i].n_ru : k[i].n_en;
}

static const char* dof_role_text(uint8_t tier, bool ru) {
    switch (tier) {
        case DOF2_TIER_STAR:     return ru ? "Звезда"  : "Star";
        case DOF2_TIER_STARTER:  return ru ? "Основа"  : "First Team";
        case DOF2_TIER_PROSPECT: return ru ? "Талант"  : "Prospect";
        default:                 return ru ? "Ротация" : "Rotation";
    }
}

static const char* dof_deal_rating(uint8_t grade, bool ru) {
    switch (grade) {
        case DOF_GRADE_S: return ru ? "Отлично" : "Excellent";
        case DOF_GRADE_A: return ru ? "Очень хорошо" : "Very good";
        case DOF_GRADE_B: return ru ? "Хорошо" : "Good";
        case DOF_GRADE_C: return ru ? "Средне" : "Average";
        default:          return ru ? "Провал" : "Flop";
    }
}

// Club value lines for the Finances page (filled by the ownership module, read-only).
struct DofClubValueInfo {
    bool    valid;
    int64_t value_gbp, season_net_gbp, loan_gbp, forecast_gbp;
    int     sponsors;
};
static bool owner2_read_club_value_info(DofClubValueInfo& out);

// Pure localized era description line for the Main Menu card (supports all 6+ eras)
static inline const char* dof_era_menu_subtitle_pure(uint16_t start_year, bool ru) {
    if (start_year <= 1999u) {
        return ru ? "Июль 1999 · Евро-2000, ЧМ-2002, Кубок УЕФА, Серия А 7 сестёр"
                  : "July 1999 · Euro 2000, WC 2002, UEFA Cup, Classic 99/00";
    }
    if (start_year <= 2005u) {
        return ru ? "Июль 2005 · ЧМ-2006, Кубок УЕФА, Интертото, SCG->SRB+MNE"
                  : "July 2005 · WC 2006, UEFA Cup, Intertoto, SCG->SRB+MNE";
    }
    if (start_year <= 2008u) {
        return ru ? "Июль 2008 · ЧМ-2010, финал Кубка УЕФА, 3. Liga, MNE"
                  : "July 2008 · WC 2010, final UEFA Cup, 3. Liga, MNE";
    }
    if (start_year <= 2013u) {
        return ru ? "Июль 2013 · ЧМ-2014 (Бразилия), ЛЧ-32, ЛЕ, Гибралтар"
                  : "July 2013 · WC 2014 (Brazil), UCL-32, UEL, Gibraltar";
    }
    if (start_year >= 2026u) {
        return ru ? "Июль 2026 · ЛЧ/ЛЕ/ЛК-36 (Швейцарка), ЧМ-2030 (48), Лига наций"
                  : "July 2026 · UCL/UEL/UECL-36 Swiss, WC 2030 (48), Nations League";
    }
    return ru ? "Июль 2024 · ЛЧ/ЛЕ/ЛК-36 (Швейцарка), ЧМ-2026 (48), Лига наций"
              : "July 2024 · UCL/UEL/UECL-36 Swiss, WC 2026 (48), Nations League";
}

// ---- Main menu card ---------------------------------------------------------
static void dof_paint_menu_card(FmUi& u) {
    const bool ru = u.ru;
    fmui_backdrop(u);
    const D2D1_RECT_F c = fmui_panel(u, fmui_rc(0.f, 0.f, u.w, u.h), ru ? "Новая карьера" : "New Career");
    const float x0 = c.left, x1 = c.right, cw = floorf((x1 - x0) / 3.f);
    // One grid for the whole card: every option of every line starts at one of the same three places
    auto cell = [&](int col, float y) { return fmui_rc(x0 + 4.f + col * cw, y, x0 + (col + 1) * cw - 2.f, y + 24.f); };
    auto line = [&](float y) { fmui_row_bg(u, x0, x1, y, false, false, 25.f); };
    float y = c.top + 5.f;

    // Optional Season / Database profile pills right-aligned in panel title header (supports 5+ eras responsively!)
    for (int e = 0; e < ERA_MAX_PROFILES; ++e) g_dof_rt.rc_mm_era[e] = d2d_rc(0.f, 0.f, 0.f, 0.f);
    const int n_era = era_profile_count();
    if (n_era > 1) {
        const int show_n = (n_era > ERA_MAX_PROFILES) ? ERA_MAX_PROFILES : n_era;
        const float max_span = (x1 - x0) - 132.f; // preserve panel title on the left
        const float pill_gap = (show_n >= 5) ? 4.f : 6.f;
        float pill_w = (show_n >= 5) ? 58.f : 76.f;
        float need_w = show_n * pill_w + (show_n - 1) * pill_gap;
        if (max_span > 120.f && need_w > max_span) {
            pill_w = floorf((max_span - (show_n - 1) * pill_gap) / static_cast<float>(show_n));
            if (pill_w < 46.f) pill_w = 46.f;
        }
        float px = x1 - 6.f - show_n * pill_w - (show_n - 1) * pill_gap;
        const float py0 = 4.f, py1 = 24.f;
        for (int e = 0; e < show_n; ++e) {
            const EraConfig* ep = era_get_profile(e);
            D2D1_RECT_F pr = fmui_rc(px, py0, px + pill_w, py1);
            g_dof_rt.rc_mm_era[e] = pr;
            const bool sel = (era_active_profile_idx() == e);
            const bool hot = fmui_hot(u, pr);
            fmui_fill(u, pr, sel ? u.c->value : (hot ? 0x36669Au : 0x162230u), sel ? 0.24f : (hot ? 0.35f : 0.72f));
            fmui_text(u, ep->display_name, pr, FF_12, sel ? u.c->value : u.c->text, FA_C, sel ? 1.0f : 0.85f);
            fmui_hit(u, pr, ep->display_name);
            px += pill_w + pill_gap;
        }
    }

    // Role
    const char* roles[3] = { ru ? "Менеджер" : "Manager", ru ? "Спортивный директор" : "Director of Football", ru ? "Владелец клуба" : "Club Owner" };
    const uint8_t ids[3] = { DOF_CAREER_MANAGER, DOF_CAREER_DOF, DOF_CAREER_OWNER };
    D2D1_RECT_F* rr[3] = { &g_dof_rt.rc_mm_mode_mgr, &g_dof_rt.rc_mm_mode_dof, &g_dof_rt.rc_mm_mode_owner };
    line(y);
    for (int i = 0; i < 3; ++i) { *rr[i] = cell(i, y); fmui_choice(u, *rr[i], roles[i], g_dof_cfg.career_mode == ids[i], true, FF_13); }
    y += 25.f + 9.f;

    // Philosophy: a choice of the director of football; for the other roles the line stays where it is, greyed out
    const bool dof = g_dof_cfg.career_mode == DOF_CAREER_DOF;
    y = fmui_heading(u, x0, x1, y, ru ? "Философия клуба" : "Club Philosophy", dof ? 1.f : 0.45f);
    line(y);
    for (int p = 0; p < 3; ++p) {
        const D2D1_RECT_F r = cell(p, y);
        g_dof_rt.rc_mm_prof[p] = dof ? r : d2d_rc(0.f, 0.f, 0.f, 0.f);
        fmui_choice(u, r, dof_profile_name(static_cast<uint8_t>(p), ru), dof && g_dof_cfg.club_profile == p, true, FF_13, dof);
    }
    y += 25.f + 9.f;

    // Optional modules, 3 + 2
    y = fmui_heading(u, x0, x1, y, ru ? "Дополнительные модули" : "Optional Modules");
    bool on[5] = {};
    eco_get_submodules_flags(&on[0], &on[1], &on[2], &on[3], &on[4]);
    static const int kOrder[5] = { 0, 3, 4, 2, 1 };
    const char* names[5] = {
        ru ? "Кампус клуба" : "Club Campus", ru ? "Личная жизнь" : "Personal Life", ru ? "Мерч и спонсоры" : "Merch & Sponsors",
        ru ? "Тренировки, медицина" : "Training & Medical", ru ? "Скаутинг" : "Scouting Center"
    };
    for (int k = 0; k < 5; ++k) {
        const int m = kOrder[k];
        if (k % 3 == 0) line(y + (k / 3) * 25.f);
        g_dof_rt.rc_mm_sub[m] = cell(k % 3, y + (k / 3) * 25.f);
        fmui_choice(u, g_dof_rt.rc_mm_sub[m], names[m], on[m], false, FF_13);
    }
    y += 50.f + 5.f;
    const EraConfig* cur_ep = era_get_profile(era_active_profile_idx());
    char era_note[160] = {};
    snprintf(era_note, sizeof(era_note), "%s: %s",
             cur_ep ? cur_ep->display_name : g_era.display_name,
             dof_era_menu_subtitle_pure(cur_ep ? cur_ep->start_year : g_era.start_year, ru));
    fmui_text(u, era_note,
              fmui_rc(x0 + 4.f, y, x1 - 4.f, y + 20.f), FF_12, u.c->value, FA_L, 0.85f);
}

// ---- Sidebar section --------------------------------------------------------
static void dof_nav_rail(FmUi& u, float y0, float y1) {
    D2D1_RECT_F src = fmui_rc(u.win_x - 4.f, 0.f, u.win_x - 4.f + u.w, 1.f);
    D2D1_RECT_F dst = fmui_rc(0.f, y0, u.w, y1);
    if (u.res->tile[FT_TREE_M]) {
        fmui_tile(u, FT_TREE_M, dst, 1.f, &src);
        fmui_fill(u, dst, 0x000000u, 0.03f);                       // the game blends this tile a shade darker
    } else fmui_fill(u, dst, 0x1D2A39u);
}

// The lower end of the native frame, moved down so that it also holds the added rows. `y` is the end of the last row.
static void dof_nav_frame_end(FmUi& u, float y, float bottom) {
    if (!u.res->tile[FT_TREE_B] || bottom - y < 5.f) return;
    const float sx = u.win_x - 4.f;
    const D2D1_RECT_F src[2] = { fmui_rc(sx, 0.f, sx + u.w, 14.f), fmui_rc(sx, 14.f, sx + u.w, 44.f) };
    const D2D1_RECT_F dst[2] = { fmui_rc(0.f, y - 9.f, u.w, y + 5.f), fmui_rc(0.f, y + 5.f, u.w, bottom) };
    for (int i = 0; i < 2; ++i) fmui_tile(u, FT_TREE_B, dst[i], 1.f, &src[i]);
    fmui_fill(u, fmui_rc(0.f, y - 9.f, u.w, bottom), 0x000000u, 0.03f);
}

static void dof_nav_row(FmUi& u, const D2D1_RECT_F& r, const char* label, bool active, bool alert, float indent) {
    bool hot = fmui_hot(u, r);
    if (hot) {
        if (u.res->tile[FT_TREEO_M]) fmui_tile(u, FT_TREEO_M, r);
        else fmui_fill(u, r, 0x36669Au, 0.35f);
    } else fmui_fill(u, fmui_rc(r.left, r.bottom - 1.f, r.right, r.bottom), 0xBED4ECu, 16.f / 255.f);
    fmui_text(u, label, fmui_rc(indent, r.top - 1.f, r.right - (alert ? 12.f : 0.f), r.bottom - 1.f), FF_12, (active || hot) ? u.c->value : u.c->text);
    if (alert) {                                                  // same meaning as the unread marker on News
        D2D1_ELLIPSE e = d2d_el(r.right - 8.f, r.top + 9.5f, 3.f, 3.f);
        D2D1_COLOR_F g = fmui_rgb(u.c->value);
        u.br->SetColor(&g); u.rt->FillEllipse(&e, u.br);
    }
    fmui_hit(u, r, label);
}

// A native dialog halves the brightness of everything behind it.
static void dof_nav_shade(FmUi& u) {
    if (g_dof_rt.nav_dark) fmui_fill(u, fmui_rc(0.f, 0.f, u.w, u.h), 0x000000u, 0.5f);
}

static void dof_paint_sidebar(FmUi& u) {
    const bool ru = u.ru;
    const bool prematch = ir_is_prematch_team_selection_active();
    bool sc = false, sp = false, sm = false, stm = false, ssc = false;
    eco_get_submodules_flags(&sc, &sp, &sm, &stm, &ssc);
    g_dof_rt.sidebar_item_count = dof2_build_sidebar_menu_pure(
        g_dof_cfg.career_mode, sc, sp, sm, g_dof_state.active_event_idx >= 0, prematch, g_dof_rt.sidebar_items, stm, ssc);
    for (int i = 0; i < DOF2_MAX_SIDEBAR_ITEMS; ++i) g_dof_rt.rc_sidebar_rows[i] = d2d_rc(0.f, 0.f, 0.f, 0.f);
    g_dof_rt.rc_pill_hub = g_dof_rt.rc_pill_ir_hc = g_dof_rt.rc_pill_watch_box = d2d_rc(0.f, 0.f, 0.f, 0.f);
    g_dof_rt.rc_nav_group = d2d_rc(0.f, 0.f, 0.f, 0.f);

    // Rows span window x 13..167; with the coach's box the surface is wider, 10..170, with a longer frame 4..174
    const DofNavPlace& nav = g_dof_rt.nav;
    const float xl = static_cast<float>(DOF_NAV_X) - u.win_x, xr = xl + static_cast<float>(DOF_NAV_W);
    const float ay = g_dof_rt.nav_guard_y ? static_cast<float>(g_dof_rt.nav_guard_y) - u.win_y : u.h;
    dof_nav_rail(u, 0.f, u.h);
    if (nav.grown) dof_nav_frame_end(u, static_cast<float>(nav.h), ay < u.h ? ay : u.h);
    const float line_y = nav.head >= 8 ? 4.f : floorf(static_cast<float>(nav.head) * 0.5f);
    fmui_fill(u, fmui_rc(xl + 7.f, line_y, xr - 7.f, line_y + 1.f), 0xBED4ECu, 0.22f);

    float y = static_cast<float>(nav.head);
    const float text_x = xl + 21.f;                               // window x 34, like Home / News
    if (nav.grouped) {
        g_dof_rt.rc_nav_group = fmui_rc(xl, y, xr, y + 20.f);
        FmUiTile t = nav.open ? FT_TREE_COLLAPSE : FT_TREE_EXPAND;
        dof_nav_row(u, g_dof_rt.rc_nav_group, ru ? "Клуб" : "Club", !nav.open && (dof_is_hub_open() || eco_is_hub_open()), false, text_x);
        if (u.res->tile[t]) fmui_tile(u, t, fmui_rc(xl + 7.f, y + 5.f, xl + 16.f, y + 14.f));
        y += 20.f;
    }
    if (!nav.grouped || nav.open) {
        const bool cur[10] = { false, dof_is_hub_open(), owner2_is_hub_open(), campus2_is_hub_tab_open(), merch2_is_hub_tab_open(),
                               pl2_is_hub_tab_open(), false, false, tm2_is_hub_tab_open(), sc2_is_hub_tab_open() };
        for (int i = 0; i < g_dof_rt.sidebar_item_count; ++i) {
            const auto& it = g_dof_rt.sidebar_items[i];
            if (it.is_match_action) continue;
            D2D1_RECT_F r = fmui_rc(xl, y, xr, y + 20.f);
            g_dof_rt.rc_sidebar_rows[i] = r;
            if (it.action == DOF2_SB_DOF_HUB || it.action == DOF2_SB_OWNER_HUB) g_dof_rt.rc_pill_hub = r;
            dof_nav_row(u, r, ru ? it.label_ru : it.label_en, cur[it.action % 10], it.has_alert, text_x);
            y += 20.f;
        }
    }

    // Matchday work belongs to the head coach: his box covers the native selection actions.
    if (!g_dof_rt.nav_guard_y) { dof_nav_shade(u); return; }
    if (u.res->tile[FT_ACT_MID]) {
        fmui_tile(u, FT_ACT_TOP, fmui_rc(0.f, ay, u.w, ay + 20.f));
        fmui_tile(u, FT_ACT_MID, fmui_rc(0.f, ay + 20.f, u.w, ay + DOF_NAV_ACT_H - 12.f));
        fmui_tile(u, FT_ACT_BOT, fmui_rc(0.f, ay + DOF_NAV_ACT_H - 12.f, u.w, ay + DOF_NAV_ACT_H));
    } else fmui_fill(u, fmui_rc(0.f, ay, u.w, ay + DOF_NAV_ACT_H), 0x1A2735u);
    float ry = ay + 9.f;
    auto line = [&](const char* s, uint32_t rgb, float a, D2D1_RECT_F* hit) {
        D2D1_RECT_F r = fmui_rc(xl, ry, xr, ry + 20.f);
        bool hot = hit && fmui_hot(u, r);
        if (hot) fmui_fill(u, r, 0x365678u);
        fmui_text(u, s, fmui_rc(xl + 4.f, ry - 1.f, xr - 4.f, ry + 19.f), FF_12, hot ? u.c->value : rgb, FA_L, a, FX_DATA);
        if (hit) { *hit = r; fmui_hit(u, r, s); }
        ry += 20.f;
    };
    if (prematch) {
        line(g_dof_state.coach.name, u.c->value, 1.f, nullptr);
        line(ru ? "Мгновенный результат" : "Instant Result", u.c->menu, 1.f, &g_dof_rt.rc_pill_ir_hc);
        line(ru ? "Смотреть из ложи" : "Watch From Box", u.c->menu, 1.f, &g_dof_rt.rc_pill_watch_box);
    } else {
        line(ru ? "Состав выбирает" : "Team picked by", u.c->menu, 0.7f, nullptr);
        line(g_dof_state.coach.name, u.c->value, 1.f, nullptr);
        line(ru ? "Главный тренер" : "Head Coach", u.c->menu, 0.7f, nullptr);
    }
    dof_nav_shade(u);
}

// Formation and form in the language of the screen
static const char* dof_formation_words(uint8_t f, bool ru, char* out, size_t cap) {
    static const char* const kTail[5][2] = { { " Sweeper", " с либеро" }, { " Diamond", " ромб" }, { " Attacking", " атака" }, { " Defensive", " оборона" }, { " DM", " с опорным" } };
    const char* name = dof_formation_name(f);
    snprintf(out, cap, "%s", name);
    const char* sp = ru ? strchr(name, ' ') : nullptr;
    for (const auto& k : kTail) if (sp && strcmp(sp, k[0]) == 0) snprintf(out, cap, "%.*s%s", static_cast<int>(sp - name), name, k[1]);
    return out;
}

static const char* dof_form_words(const char* wdl, bool ru, char* out, size_t cap) {
    size_t at = 0;
    for (const char* p = wdl; *p && at + 3u < cap; ++p) {
        const char* s = !ru ? nullptr : (*p == 'W' ? "В" : (*p == 'D' ? "Н" : (*p == 'L' ? "П" : nullptr)));
        if (s) { out[at++] = s[0]; out[at++] = s[1]; } else out[at++] = *p;
    }
    out[at] = '\0';
    return out;
}

// ---- Decisions in plain words ----------------------------------------------
// The event file states a consequence as "Coach +10, Squad +4, Wage Budget -3%", and the journal of an older save
// keeps such lines. On screen they read as words, in the current language; the stored text stays as it is.
enum DofEffect : uint8_t {
    DE_BOARD, DE_COACH, DE_SQUAD, DE_FANS, DE_TRANSFER, DE_WAGES, DE_MORALE, DE_LOYALTY, DE_PROF, DE_PRESSURE, DE_TEMPER,
    DE_ATTACK, DE_PRESSING, DE_DIRECT, DE_SUBS, DE_COUNT
};

static void dof_capital(char* s) {
    uint8_t* b = reinterpret_cast<uint8_t*>(s);
    if (b[0] >= 'a' && b[0] <= 'z') b[0] = static_cast<uint8_t>(b[0] - 32);
    else if (b[0] == 0xD0u && b[1] >= 0xB0u) b[1] = static_cast<uint8_t>(b[1] - 0x20u);
    else if (b[0] == 0xD1u && b[1] >= 0x80u && b[1] <= 0x8Fu) { b[0] = 0xD0u; b[1] = static_cast<uint8_t>(b[1] + 0x20u); }
}

static void dof_effect_phrase(int id, int v, bool ru, char* out, size_t cap) {
    static const char* const kWho[2][4] = { { "board", "coach", "squad", "supporters" }, { "совет", "тренер", "команда", "болельщики" } };
    static const char* const kMoodEn[2][3] = { { "satisfied", "pleased", "delighted" }, { "uneasy", "unhappy", "furious" } };
    static const char* const kMoodRu[3][2][3] = {                 // he, she, they
        { { "одобряет", "доволен",  "в восторге" }, { "сомневается",  "недоволен",  "в ярости" } },
        { { "одобряет", "довольна", "в восторге" }, { "сомневается",  "недовольна", "в ярости" } },
        { { "одобряют", "довольны", "в восторге" }, { "сомневаются",  "недовольны", "в ярости" } }
    };
    static const char* const kOther[2][DE_COUNT - DE_MORALE][2] = {
        { { "better morale", "worse morale" }, { "player more loyal", "player less loyal" }, { "player more professional", "player less professional" },
          { "player copes better with pressure", "player copes worse with pressure" }, { "player calmer", "player more hot-headed" },
          { "more attacking football", "more cautious football" }, { "more pressing", "less pressing" },
          { "more direct football", "more short passing" }, { "more substitutions", "fewer substitutions" } },
        { { "настрой игрока лучше", "настрой игрока хуже" }, { "игрок преданнее клубу", "игрок менее предан клубу" }, { "игрок профессиональнее", "игрок менее профессионален" },
          { "игрок легче переносит давление", "игрок хуже переносит давление" }, { "игрок спокойнее", "игрок вспыльчивее" },
          { "более атакующая игра", "более осторожная игра" }, { "больше прессинга", "меньше прессинга" },
          { "больше длинных передач", "больше коротких передач" }, { "больше замен", "меньше замен" } }
    };
    const int size = abs(v) >= 6 ? 2 : (abs(v) >= 3 ? 1 : 0), bad = v < 0 ? 1 : 0;
    if (id <= DE_FANS) snprintf(out, cap, "%s %s", kWho[ru ? 1 : 0][id], ru ? kMoodRu[id == DE_SQUAD ? 1 : (id == DE_FANS ? 2 : 0)][bad][size] : kMoodEn[bad][size]);
    else if (id == DE_TRANSFER) snprintf(out, cap, ru ? "трансферный бюджет %+d%%" : "transfer budget %+d%%", v);
    else if (id == DE_WAGES)    snprintf(out, cap, ru ? "зарплатный бюджет %+d%%" : "wage budget %+d%%", v);
    else snprintf(out, cap, "%s", kOther[ru ? 1 : 0][id - DE_MORALE][bad]);
}

// Anything that is not a plain list of effects comes back unchanged.
static const char* dof_outcome_words(const char* raw, bool ru, char* out, size_t cap) {
    static const struct { const char* name; uint8_t id; } kName[] = {
        { "Board", DE_BOARD }, { "Board Conf", DE_BOARD }, { "Coach", DE_COACH }, { "Squad", DE_SQUAD }, { "Dressing Room", DE_SQUAD }, { "Fans", DE_FANS },
        { "Transfer Budget", DE_TRANSFER }, { "Wage Budget", DE_WAGES }, { "Morale", DE_MORALE }, { "Player Loyalty", DE_LOYALTY }, { "Player Prof", DE_PROF },
        { "Player Pressure", DE_PRESSURE }, { "Player Temp", DE_TEMPER }, { "Coach Attacking", DE_ATTACK }, { "Coach Pressing", DE_PRESSING },
        { "Coach Directness", DE_DIRECT }, { "Coach Use of Subs", DE_SUBS },
        { "Совет", DE_BOARD }, { "Доверие совета", DE_BOARD }, { "Тренер", DE_COACH }, { "Раздевалка", DE_SQUAD }, { "Фанаты", DE_FANS },
        { "Бюджет", DE_TRANSFER }, { "Трансферный бюджет", DE_TRANSFER }, { "ФОТ", DE_WAGES }, { "Зарплатный фонд", DE_WAGES }, { "Мораль", DE_MORALE },
        { "Лояльность", DE_LOYALTY }, { "Профессионализм", DE_PROF }, { "Стрессоустойчивость", DE_PRESSURE }, { "Темперамент", DE_TEMPER },
        { "Атака", DE_ATTACK }, { "Атака тренера", DE_ATTACK }, { "Прессинг", DE_PRESSING }, { "Прессинг тренера", DE_PRESSING },
        { "Прямолинейность", DE_DIRECT }, { "Замены", DE_SUBS }, { "Замены тренера", DE_SUBS }
    };
    int val[DE_COUNT] = {}, n = 0;
    uint8_t order[DE_COUNT] = {};
    bool seen[DE_COUNT] = {};
    for (const char* s = raw; s && *s;) {
        while (*s == ' ' || *s == ',') ++s;
        if (!*s) break;
        size_t len = 0; int id = -1;
        for (const auto& k : kName) {
            const size_t l = strlen(k.name);
            if (l > len && strncmp(s, k.name, l) == 0 && s[l] == ' ' && (s[l + 1] == '+' || s[l + 1] == '-')) { len = l; id = k.id; }
        }
        if (id < 0) return raw;
        s += len + 1;
        char* end = nullptr;
        const long v = strtol(s, &end, 10);
        if (end == s) return raw;
        s = end;
        if (*s == '%') ++s;
        if (*s && *s != ',' && *s != '.') return raw;
        if (*s == '.') ++s;
        val[id] += static_cast<int>(v);
        if (!seen[id]) { seen[id] = true; order[n++] = static_cast<uint8_t>(id); }
    }
    if (n == 0) return raw;
    size_t at = 0;
    out[0] = '\0';
    for (int i = 0; i < n; ++i) {
        if (val[order[i]] == 0) continue;
        char ph[96];
        dof_effect_phrase(order[i], val[order[i]], ru, ph, sizeof(ph));
        const size_t need = strlen(ph) + (at ? 2u : 0u);
        if (at + need + 1u > cap) break;
        at += static_cast<size_t>(snprintf(out + at, cap - at, at ? ", %s" : "%s", ph));
    }
    if (!at) snprintf(out, cap, "%s", ru ? "без последствий" : "no reaction");
    dof_capital(out);
    return out;
}

static int dof_number_after(const char* s, const char* const* marks, int n_marks) {
    for (int i = 0; i < n_marks; ++i) { const char* p = strstr(s, marks[i]); if (p) return atoi(p + strlen(marks[i])); }
    return -1;
}

// One line of the journal in the current language, whichever version of the game wrote it.
static void dof_journal_words(const DofJournalEntry& e, bool ru, char* label, size_t lcap, char* outcome, size_t ocap) {
    char buf[256];
    snprintf(label, lcap, "%s", e.choice_label);
    snprintf(outcome, ocap, "%s", dof_outcome_words(e.outcome_line, ru, buf, sizeof(buf)));
    if (strncmp(e.event_id, "match_ft_", 9) == 0) {
        static const char* const kSubs[4] = { "Замен ГТ: ", "замен: ", "HC Subs: ", "substitutions: " };
        for (const char* p = e.choice_label; *p; ++p) {
            int a = 0, b = 0, used = 0;
            if (*p < '0' || *p > '9' || sscanf(p, "%d-%d%n", &a, &b, &used) != 2 || used < 3) continue;
            const int subs = dof_number_after(e.outcome_line, kSubs, 4);
            snprintf(label, lcap, ru ? "Матч %d-%d" : "Match %d-%d", a, b);
            const char* res = a > b ? (ru ? "Победа" : "Win") : (a < b ? (ru ? "Поражение" : "Defeat") : (ru ? "Ничья" : "Draw"));
            if (subs >= 0) snprintf(outcome, ocap, ru ? "%s, замен: %d" : "%s, substitutions: %d", res, subs); else snprintf(outcome, ocap, "%s", res);
            break;
        }
        return;
    }
    if (strcmp(e.event_id, "star_sale_conflict") == 0) {
        static const char* const kSold[3] = { "Продажа лидера основы: ", "Key Starter Sold: ", "Продан " };
        char name[96] = {};
        for (const char* k : kSold) if (strncmp(e.choice_label, k, strlen(k)) == 0) snprintf(name, sizeof(name), "%s", e.choice_label + strlen(k));
        const size_t n = strlen(e.choice_label);
        if (!name[0] && n > 5 && strcmp(e.choice_label + n - 5, " sold") == 0) snprintf(name, sizeof(name), "%.*s", static_cast<int>(n - 5), e.choice_label);
        if (name[0]) snprintf(label, lcap, ru ? "Продан %s" : "%s sold", name);
        snprintf(outcome, ocap, "%s", ru ? "Замены нет, тренер недоволен" : "Not replaced, the head coach is unhappy");
        return;
    }
    // An answer to an event: the event file knows it in both languages
    for (int i = 0; i < g_dof_evdb.count; ++i) {
        const DofEventDef& ev = g_dof_evdb.events[i];
        if (strcmp(ev.id, e.event_id) != 0) continue;
        size_t n = strlen(e.choice_label);
        if (n > 3 && strcmp(e.choice_label + n - 3, "\xE2\x80\xA6") == 0) n -= 3;      // cut short when it was stored
        for (int pass = 0; pass < 2; ++pass) for (int o = 0; o < ev.option_count && n > 0; ++o) {
            const DofEventOption& op = ev.options[o];
            const bool same = pass ? (strcmp(op.summary, e.outcome_line) == 0 || strcmp(op.outcome_ru, e.outcome_line) == 0)       // reworded since
                                   : (strncmp(op.label, e.choice_label, n) == 0 || strncmp(op.label_ru, e.choice_label, n) == 0);
            if (!same) continue;
            snprintf(label, lcap, "%s", dof_opt_label(op, ru));
            snprintf(outcome, ocap, "%s", dof_outcome_words(dof_opt_summary(op, ru), ru, buf, sizeof(buf)));
            return;
        }
        return;
    }
}

// ---- Director of Football screen --------------------------------------------
static void dof_paint_news_item(FmUi& u, const D2D1_RECT_F& c, const DofEventDef& ev, int day, int mon, int year) {
    char date[24]; snprintf(date, sizeof(date), "%02d.%02d.%d", day, mon, year);
    float y = fmui_heading(u, c.left, c.right, c.top, dof_cat_name_loc(ev.category, u.ru));
    fmui_text(u, date, fmui_rc(c.right - 120.f, c.top + 1.f, c.right - 4.f, c.top + 21.f), FF_13, u.c->text, FA_R);
    fmui_text(u, dof_ev_title(ev, u.ru), fmui_rc(c.left + 4.f, y + 8.f, c.right - 4.f, y + 30.f), FF_16, u.c->value, FA_L, 1.f, FX_DATA);
    y += 40.f;
    float bh = fmui_text(u, dof_ev_body(ev, u.ru), fmui_rc(c.left + 4.f, y, c.right - 4.f, y + 150.f), FF_13W, u.c->text);
    y += (bh > 40.f ? bh : 40.f) + 14.f;
    y = fmui_heading(u, c.left, c.right, y, u.ru ? "Ваш ответ" : "Your Response");
    for (int o = 0; o < ev.option_count; ++o) {
        D2D1_RECT_F r = fmui_rc(c.left, y, c.right, y + 40.f);
        g_dof_rt.rc_btn_event_opt[o] = r;
        bool hot = fmui_hot(u, r);
        fmui_row_bg(u, r.left, r.right, y, false, hot, 40.f);
        fmui_text(u, dof_opt_label(ev.options[o], u.ru), fmui_rc(r.left + 4.f, y, r.right - 4.f, y + 20.f), FF_13, hot ? u.c->value : u.c->text, FA_L, 1.f, FX_DATA);
        char words[256];
        fmui_text(u, dof_outcome_words(dof_opt_summary(ev.options[o], u.ru), u.ru, words, sizeof(words)), fmui_rc(r.left + 4.f, y + 18.f, r.right - 4.f, y + 38.f), FF_12, u.c->text, FA_L, 0.65f, FX_DATA);
        fmui_hit(u, r, "option");
        y += 40.f;
    }
    fmui_fill_rows(u, c.left, c.right, y, c.bottom - FMUI_STATUS_H);
}

static void dof_paint_overview(FmUi& u, const D2D1_RECT_F& c, int month) {
    const bool ru = u.ru;
    const float bot = c.bottom - FMUI_STATUS_H;
    const float mid = c.left + floorf((c.right - c.left) * 0.62f), rx = mid + 4.f;
    char v[96];

    // Head coach
    float y = fmui_heading(u, c.left, mid, c.top, ru ? "Главный тренер" : "Head Coach");
    const auto& hc = g_dof_state.coach;
    if (!hc.present) {
        fmui_row_bg(u, c.left, mid, y);
        fmui_cell(u, c.left, mid, y, ru ? "Должность свободна. Наймите тренера на экране «Персонал»." : "The post is vacant. Hire a coach on the Staff screen.", u.c->alert);
        y += FMUI_ROW;
        if (g_dof_state.sacking_penalty_matches > 0) {
            snprintf(v, sizeof(v), ru ? "%d матчей" : "%d matches", g_dof_state.sacking_penalty_matches);
            y = fmui_prop(u, c.left, mid, y, ru ? "Команда привыкает к переменам" : "Squad still unsettled", v, u.c->warn);
        }
        if (g_dof_state.board_shield_matches > 0) {
            snprintf(v, sizeof(v), ru ? "%d матчей" : "%d matches", g_dof_state.board_shield_matches);
            y = fmui_prop(u, c.left, mid, y, ru ? "Поддержка совета директоров" : "Board patience after the change", v);
        }
        y = fmui_fill_rows(u, c.left, mid, y, c.top + 20.f + 15 * FMUI_ROW);
    } else {
        const auto& d = hc.dna;
        fmui_row_bg(u, c.left, mid, y);
        int hs = d.best_training_half_stars ? d.best_training_half_stars : 6;
        fmui_cell(u, c.left, mid - fmui_stars_width(hs) - 8.f, y, hc.name, u.c->value, FA_L, FX_DATA);
        fmui_stars(u, mid - fmui_stars_width(hs) - 4.f, y + 9.f, hs);
        y += FMUI_ROW;
        const char* fl[4] = { ru ? "Основная схема" : "Preferred Formation", ru ? "Запасная схема" : "Second Formation",
                              ru ? "Атакующая схема" : "Attacking Formation", ru ? "Оборонительная схема" : "Defensive Formation" };
        const uint8_t ff[4] = { d.form_pref ? d.form_pref : hc.preferred_formation, d.form_second, d.form_attacking, d.form_defensive };
        char words[64];
        for (int i = 0; i < 4; ++i) y = fmui_prop(u, c.left, mid, y, fl[i], dof_formation_words(ff[i], ru, words, sizeof(words)), 0xFFFFFFFFu, 0.36f);
        y = fmui_prop(u, c.left, mid, y, ru ? "Последние матчи" : "Recent Form", g_dof_state.form_len ? dof_form_words(g_dof_state.form_last10, ru, words, sizeof(words)) : "-", 0xFFFFFFFFu, 0.36f);

        y = fmui_heading(u, c.left, mid, y + FMUI_GAP, ru ? "Стиль работы" : "Coaching Style");
        const float xm = c.left + floorf((mid - c.left) * 0.5f);
        const char* al[7] = { ru ? "Атакующий футбол" : "Attacking", ru ? "Прессинг" : "Pressing", ru ? "Темп" : "Tempo", ru ? "Ширина" : "Width",
                              ru ? "Ротация состава" : "Squad Rotation", ru ? "Доверие молодым" : "Trust in Youth", ru ? "Дисциплина" : "Discipline" };
        const int av[7] = { d.attacking, d.pressing, d.tempo, d.width, d.squad_rotation, d.youngsters, d.discipline };
        const char* bl[4] = { ru ? "Преданность" : "Loyalty", ru ? "Амбиции" : "Ambition", ru ? "Темперамент" : "Temperament", ru ? "Строгость тренировок" : "Training Intensity" };
        const int bv[4] = { d.pd_loyalty, d.pd_ambition, d.pd_temperament, d.training_hardness };
        for (int i = 0; i < 7; ++i) {
            dof_attr_row(u, c.left, xm - 2.f, y, al[i], av[i]);
            if (i < 4) dof_attr_row(u, xm + 2.f, mid, y, bl[i], bv[i]);
            else       fmui_row_bg(u, xm + 2.f, mid, y);
            y += FMUI_ROW;
        }

        float bw = floorf((mid - c.left - 8.f) / 3.f);
        auto cell = [&](int i, float by) { return fmui_rc(c.left + i * (bw + 4.f), by, c.left + i * (bw + 4.f) + bw, by + 23.f); };
        y += 5.f;
        g_dof_rt.rc_btn_prospect_req = cell(0, y);
        g_dof_rt.rc_btn_consult_hc   = cell(1, y);
        g_dof_rt.rc_btn_persuade_hc  = cell(2, y);
        fmui_button(u, g_dof_rt.rc_btn_prospect_req, g_dof_state.prospect_promise_active ? (ru ? "Обещание в силе" : "Promise In Place") : (ru ? "Попросить за молодого" : "Ask to Play Prospect"));
        fmui_button(u, g_dof_rt.rc_btn_consult_hc, ru ? "Мнение о цели" : "Opinion on Target");
        fmui_button(u, g_dof_rt.rc_btn_persuade_hc, ru ? "Поговорить с тренером" : "Talk to Coach");
        y += 26.f;
        g_dof_rt.rc_btn_back_coach = cell(0, y);
        g_dof_rt.rc_btn_warn_coach = cell(1, y);
        g_dof_rt.rc_btn_sack_coach = cell(2, y);
        bool armed = (g_dof_rt.sack_confirm_until_ms != 0u && GetTickCount() < g_dof_rt.sack_confirm_until_ms);
        fmui_button(u, g_dof_rt.rc_btn_back_coach, ru ? "Поддержать публично" : "Back Publicly");
        fmui_button(u, g_dof_rt.rc_btn_warn_coach, ru ? "Вынести предупреждение" : "Issue Warning");
        fmui_button(u, g_dof_rt.rc_btn_sack_coach, armed ? (ru ? "Подтвердить увольнение" : "Confirm Dismissal") : (ru ? "Уволить" : "Dismiss"), true, armed ? u.c->alert : 0xFFFFFFFFu);
        y += 26.f;
    }

    // Decisions and matches
    y = fmui_heading(u, c.left, mid, y + 3.f, ru ? "Последние события" : "Recent Decisions");
    const auto& dg = g_dof_state.last_digest;
    if (dg.valid && y + FMUI_ROW <= bot) {
        snprintf(v, sizeof(v), ru ? "%d-%d, замен: %d" : "%d-%d, substitutions: %d", dg.user_goals, dg.opp_goals, dg.hc_subs_made);
        y = fmui_prop(u, c.left, mid, y, ru ? "Последний матч" : "Last Match", v, 0xFFFFFFFFu, 0.36f);
    }
    if (g_dof_state.journal_count == 0 && !dg.valid) {
        fmui_none(u, c.left, mid, y, ru ? "Пока ничего" : "None yet");
        y += FMUI_ROW;
    }
    int room = static_cast<int>((bot - y) / FMUI_ROW);
    int from = (g_dof_state.journal_count > room) ? g_dof_state.journal_count - room : 0;
    const float jx = c.left + floorf((mid - c.left) * 0.36f);
    for (int j = g_dof_state.journal_count - 1; j >= from && y + FMUI_ROW <= bot; --j) {
        char label[256], outcome[256];
        static char s_tip[256];
        dof_journal_words(g_dof_state.journal[j], ru, label, sizeof(label), outcome, sizeof(outcome));
        fmui_row_bg(u, c.left, mid, y);
        fmui_cell(u, c.left, jx, y, label, u.c->text, FA_L, FX_DATA);
        fmui_cell(u, jx, mid, y, outcome, u.c->value, FA_L, FX_DATA);
        const bool over_l = fmui_hot(u, fmui_rc(c.left, y, jx, y + FMUI_ROW)), over_r = fmui_hot(u, fmui_rc(jx, y, mid, y + FMUI_ROW));
        if (over_l || over_r) { snprintf(s_tip, sizeof(s_tip), "%s", over_l ? label : outcome); u.tip = s_tip; }
        y += FMUI_ROW;
    }
    fmui_fill_rows(u, c.left, mid, y, bot);

    // Board
    const auto& bd = g_dof_rt.board_dossier;
    y = fmui_heading(u, rx, c.right, c.top, ru ? "Совет директоров" : "Board of Directors");
    if (bd.has_chairman) y = fmui_prop(u, rx, c.right, y, ru ? "Президент" : "Chairman", bd.chairman_name);
    else { snprintf(v, sizeof(v), "%d", bd.director_count); y = fmui_prop(u, rx, c.right, y, ru ? "Директора" : "Directors", v); }
    const char* tl[3] = { ru ? "Терпение" : "Patience", ru ? "Ресурсы" : "Resources", ru ? "Вмешательство" : "Interference" };
    const uint8_t tv[3] = { bd.patience, bd.resources, bd.interference };
    for (int i = 0; i < 3; ++i) {
        const char* w = ru ? dof2_attr_tier_ru(tv[i], i == 1) : dof2_attr_tier_en(tv[i], i == 1);
        y = fmui_prop_bar(u, rx, c.right, y, tl[i], w, tv[i] / 20.f, i == 2 ? dof_risk_rgb(u, tv[i] * 5) : (tv[i] < 8 ? u.c->warn : u.c->bar), 0.34f, ru ? 104.f : 82.f);
    }
    dof_attr_row(u, rx, c.right, y, ru ? "Деловая хватка" : "Business", bd.business);       y += FMUI_ROW;
    dof_attr_row(u, rx, c.right, y, ru ? "Амбиции" : "Ambition", bd.ambition);               y += FMUI_ROW;
    dof_attr_row(u, rx, c.right, y, ru ? "Преданность" : "Loyalty", bd.loyalty);             y += FMUI_ROW;
    dof_attr_row(u, rx, c.right, y, ru ? "Конфликтность" : "Controversy", bd.controversy);   y += FMUI_ROW;
    if (bd.sugar_daddy) y = fmui_prop(u, rx, c.right, y, ru ? "Меценат" : "Benefactor", ru ? "Да" : "Yes");
    const char* bq[3] = { ru ? "Больше бюджет" : "Ask for Funds", ru ? "Доля продаж" : "Sale Revenue", ru ? "Больше скаутов" : "More Scouts" };
    float qw = floorf((c.right - rx - 8.f) / 3.f);
    y += 4.f;
    for (int i = 0; i < 3; ++i) {
        g_dof_rt.rc_btn_board_req[i] = fmui_rc(rx + i * (qw + 4.f), y, rx + i * (qw + 4.f) + qw, y + 23.f);
        fmui_button(u, g_dof_rt.rc_btn_board_req[i], bq[i]);
    }
    y += 26.f;

    // Confidence
    y = fmui_heading(u, rx, c.right, y, ru ? "Доверие" : "Confidence");
    const char* cl[3] = { ru ? "Совет директоров" : "Board", ru ? "Болельщики" : "Supporters", ru ? "Главный тренер" : "Head Coach" };
    const int cv[3] = { g_dof_state.board_confidence, g_dof_state.fan_confidence, g_dof_state.coach_trust };
    for (int i = 0; i < 3; ++i) {
        snprintf(v, sizeof(v), "%d%%", dof_clamp_0_100(cv[i]));
        y = fmui_prop_bar(u, rx, c.right, y, cl[i], v, cv[i] / 100.f, cv[i] < 40 ? u.c->warn : u.c->bar, 0.42f, 48.f);
    }

    // Club
    y = fmui_heading(u, rx, c.right, y + FMUI_GAP, ru ? "Клуб" : "Club");
    const char* tip = nullptr;
    const char* focus = dof_season_focus_text(month, ru, &tip);
    if (fmui_hot(u, fmui_rc(rx, y, c.right, y + FMUI_ROW))) u.tip = tip;
    y = fmui_prop(u, rx, c.right, y, ru ? "Сейчас важно" : "Season Focus", focus);
    y = fmui_prop(u, rx, c.right, y, ru ? "Философия" : "Philosophy", dof_profile_name(g_dof_cfg.club_profile, ru));
    if (g_dof_state.last_season_review.valid) {
        const auto& rv = g_dof_state.last_season_review;
        snprintf(v, sizeof(v), "%d/100", rv.score_0_100);
        y = fmui_prop(u, rx, c.right, y, ru ? "Оценка прошлого сезона" : "Last Season Rating", v);
    }
    fmui_fill_rows(u, rx, c.right, y, bot);
}

static void dof_paint_finances(FmUi& u, const D2D1_RECT_F& c, double rate, const char* sym) {
    const bool ru = u.ru;
    const float bot = c.bottom - FMUI_STATUS_H;
    const float mid = c.left + floorf((c.right - c.left) * 0.5f), rx = mid + 4.f;
    const auto& st = g_dof_state;
    char v[64];
    auto money = [&](int64_t g, uint32_t fl) -> const char* { fmui_money(g, rate, sym, fl, ru, v, sizeof(v)); return v; };
    auto loss  = [&](int64_t g) { return g < 0 ? u.c->bad : u.c->value; };

    float y = fmui_heading(u, c.left, mid, c.top, ru ? "Трансферы" : "Transfers");
    y = fmui_prop(u, c.left, mid, y, ru ? "Баланс клуба" : "Club Balance", money(st.balance_gbp, FM_LOSS), loss(st.balance_gbp));
    y = fmui_prop(u, c.left, mid, y, ru ? "Остаток бюджета" : "Remaining Budget", money(st.rem_transfer_budget_gbp, FM_SHORT));
    snprintf(v, sizeof(v), "%d%%", g_dof_rt.fin_summary.valid_actual_cf ? g_dof_rt.fin_summary.transfer_rev_pct : 50);
    y = fmui_prop(u, c.left, mid, y, ru ? "Доля продаж в бюджет" : "Transfer Revenue Available", v);
    int64_t net = st.season_sales_gbp - st.season_buys_gbp;
    y = fmui_prop(u, c.left, mid, y, ru ? "Сальдо сезона" : "Season Profit/(Loss)", money(net, FM_LOSS), loss(net));
    y = fmui_heading(u, c.left, mid, y + FMUI_GAP, ru ? "Зарплаты" : "Salary");
    y = fmui_prop(u, c.left, mid, y, ru ? "Зарплатный бюджет" : "Wage Budget", money(st.wage_budget_gbp, FM_WEEK));
    y = fmui_prop(u, c.left, mid, y, ru ? "Текущие зарплаты" : "Current Wage", money(st.current_wages_gbp, FM_WEEK));
    int64_t diff = static_cast<int64_t>(st.wage_budget_gbp) - st.current_wages_gbp;
    y = fmui_prop(u, c.left, mid, y, ru ? "Разница" : "Difference", money(diff, FM_WEEK), loss(diff));
    if (g_dof_rt.fin_summary.wage_to_turnover_pct > 0.5f) snprintf(v, sizeof(v), "%.0f%%", g_dof_rt.fin_summary.wage_to_turnover_pct);
    else snprintf(v, sizeof(v), "-");
    y = fmui_prop(u, c.left, mid, y, ru ? "Зарплаты к доходам" : "Wages to Turnover", v);

    // Philosophy target and club value
    float z = fmui_heading(u, rx, c.right, c.top, ru ? "Философия клуба" : "Club Philosophy");
    z = fmui_prop(u, rx, c.right, z, ru ? "Философия" : "Philosophy", dof_profile_name(g_dof_cfg.club_profile, ru));
    bool ok = true;
    const char* goal = ru ? "Доверие совета и болельщиков" : "Keep board and fans on side";
    if (g_dof_cfg.club_profile == DOF_PROFILE_SELLING_CLUB)       { goal = ru ? "Продавать дороже, чем покупать" : "Sell for more than you buy"; ok = net >= 0; }
    else if (g_dof_cfg.club_profile == DOF_PROFILE_YOUTH_PROJECT) { goal = ru ? "Средний возраст не выше 24" : "Average age of 24 or under";      ok = st.squad_avg_age <= 24.0f; }
    else                                                          ok = st.board_confidence >= 50 && st.fan_confidence >= 50;
    z = fmui_prop(u, rx, c.right, z, ru ? "Цель" : "Target", goal);
    z = fmui_prop(u, rx, c.right, z, ru ? "Ход выполнения" : "Progress", ok ? (ru ? "По плану" : "On target") : (ru ? "Отставание" : "Behind target"), ok ? u.c->value : u.c->alert);
    snprintf(v, sizeof(v), ru ? "%.1f (игроков: %d)" : "%.1f (%d players)", st.squad_avg_age, st.squad_count);
    z = fmui_prop(u, rx, c.right, z, ru ? "Средний возраст" : "Average Age", v);
    z = fmui_heading(u, rx, c.right, z + FMUI_GAP, ru ? "Стоимость клуба" : "Club Value");
    DofClubValueInfo ci{};
    if (owner2_read_club_value_info(ci)) {
        z = fmui_prop(u, rx, c.right, z, ru ? "Оценка" : "Valuation", money(ci.value_gbp, FM_SHORT));
        z = fmui_prop(u, rx, c.right, z, ru ? "Прибыль сезона" : "Profit/(Loss) This Season", money(ci.season_net_gbp, FM_LOSS), loss(ci.season_net_gbp));
        z = fmui_prop(u, rx, c.right, z, ru ? "Кредиты" : "Loans", money(ci.loan_gbp, FM_SHORT));
        z = fmui_prop(u, rx, c.right, z, ru ? "Баланс через год" : "Balance in 12 Months", money(ci.forecast_gbp, FM_LOSS), loss(ci.forecast_gbp));
    } else z = fmui_fill_rows(u, rx, c.right, z, z + 4 * FMUI_ROW);

    // Transfers of the season
    y = fmui_heading(u, c.left, c.right, (y > z ? y : z) + FMUI_GAP, nullptr);
    const float w = c.right - c.left, hy = y - 20.f;
    const float cx[9] = { c.left, c.left + w * 0.26f, c.left + w * 0.36f, c.left + w * 0.48f, c.left + w * 0.58f, c.left + w * 0.66f, c.left + w * 0.77f, c.left + w * 0.88f, c.right };
    const char* hd[8] = { ru ? "Игрок" : "Player", ru ? "Сделка" : "Deal", ru ? "Сумма" : "Fee", ru ? "Минуты" : "Minutes", ru ? "Ср. оц." : "Av R",
                          ru ? "Цена тогда" : "Value Then", ru ? "Цена сейчас" : "Value Now", ru ? "Оценка" : "Rating" };
    for (int i = 0; i < 8; ++i) fmui_text(u, hd[i], fmui_rc(cx[i] + 4.f, hy + 1.f, cx[i + 1] - 4.f, hy + 21.f), FF_13, u.c->text, i < 2 ? FA_L : FA_R);
    if (st.transfer_count == 0) { fmui_none(u, c.left, c.right, y, ru ? "В этом сезоне трансферов ещё не было" : "No transfers yet this season"); y += FMUI_ROW; }
    for (int i = 0; i < st.transfer_count && y + FMUI_ROW <= bot; ++i) {
        const auto& t = st.transfers[i];
        fmui_row_bg(u, c.left, c.right, y);
        fmui_cell(u, cx[0], cx[1], y, t.player_name, u.c->text, FA_L, FX_DATA);
        fmui_cell(u, cx[1], cx[2], y, t.is_sale ? (ru ? "Продажа" : "Sold") : (ru ? "Покупка" : "Bought"), u.c->text);
        fmui_cell(u, cx[2], cx[3], y, money(t.fee_gbp, FM_SHORT), u.c->value, FA_R);
        snprintf(v, sizeof(v), "%d", t.minutes_played);     fmui_cell(u, cx[3], cx[4], y, v, u.c->text, FA_R);
        snprintf(v, sizeof(v), "%.2f", t.avg_rating);       fmui_cell(u, cx[4], cx[5], y, t.avg_rating > 0.1f ? v : "-", u.c->text, FA_R);
        fmui_cell(u, cx[5], cx[6], y, money(t.value_at_deal_gbp, FM_SHORT), u.c->text, FA_R);
        fmui_cell(u, cx[6], cx[7], y, money(t.current_value_gbp, FM_SHORT), t.current_value_gbp >= t.value_at_deal_gbp ? u.c->good : u.c->alert, FA_R);
        fmui_cell(u, cx[7], cx[8], y, dof_deal_rating(t.grade, ru), t.grade == DOF_GRADE_FLOP ? u.c->alert : (t.grade <= DOF_GRADE_A ? u.c->top : u.c->text), FA_R);
        y += FMUI_ROW;
    }
    fmui_fill_rows(u, c.left, c.right, y, bot);
}

static void dof_paint_projects(FmUi& u, const D2D1_RECT_F& c, double rate, const char* sym) {
    const bool ru = u.ru;
    const float bot = c.bottom - FMUI_STATUS_H, w = c.right - c.left;
    char v[64];
    const float cx[6] = { c.left, c.left + w * 0.34f, c.left + w * 0.46f, c.left + w * 0.60f, c.left + w * 0.76f, c.right };
    auto head = [&](float y, const char* const* t, int n, int left_cols) {
        fmui_heading(u, c.left, c.right, y, nullptr);
        for (int i = 0; i < n; ++i) fmui_text(u, t[i], fmui_rc(cx[i] + 4.f, y + 1.f, cx[i + 1] - 4.f, y + 21.f), FF_13, u.c->text, i < left_cols ? FA_L : FA_R);
        return y + 20.f;
    };

    const char* h1[5] = { ru ? "Проектный игрок" : "Project Player", ru ? "Возраст" : "Age", ru ? "Минуты" : "Minutes", ru ? "Пропущено подряд" : "Left Out in a Row", ru ? "Статус" : "Status" };
    float y = head(c.top, h1, 5, 1);
    for (int i = 0; i < DOF_MAX_PROJECTS; ++i) {
        const auto& p = g_dof_state.projects[i];
        fmui_row_bg(u, c.left, c.right, y);
        if (p.active) {
            bool angry = p.ignored_streak >= 3;
            fmui_cell(u, cx[0], cx[1], y, p.name, u.c->value, FA_L, FX_DATA);
            snprintf(v, sizeof(v), "%u", p.age);              fmui_cell(u, cx[1], cx[2], y, v, u.c->text, FA_R);
            snprintf(v, sizeof(v), "%d", p.minutes_played);   fmui_cell(u, cx[2], cx[3], y, v, u.c->text, FA_R);
            snprintf(v, sizeof(v), "%d", p.ignored_streak);   fmui_cell(u, cx[3], cx[4], y, v, u.c->text, FA_R);
            fmui_cell(u, cx[4], cx[5], y, angry ? (ru ? "Недоволен" : "Unhappy") : (ru ? "Развивается" : "Developing"), angry ? u.c->alert : u.c->text, FA_R);
        } else fmui_cell(u, c.left, c.right, y, ru ? "Свободное место" : "Vacant", u.c->text, FA_L, FX_NONE, 0.45f);
        y += FMUI_ROW;
    }

    const char* h2[3] = { ru ? "Игроки до 23 лет" : "Under 23 Players", ru ? "Возраст" : "Age", ru ? "Стоимость" : "Value" };
    y = head(y + FMUI_GAP, h2, 3, 1);
    if (g_dof_rt.u23_cand_count == 0) { fmui_none(u, c.left, c.right, y, ru ? "В первой команде таких игроков нет" : "None in the first team"); y += FMUI_ROW; }
    for (int i = 0; i < 6; ++i) g_dof_rt.rc_btn_proj_toggle[i] = d2d_rc(0.f, 0.f, 0.f, 0.f);
    for (int i = 0; i < g_dof_rt.u23_cand_count && i < 6; ++i) {
        const auto& p = g_dof_rt.u23_cands[i];
        D2D1_RECT_F r = fmui_rc(c.left, y, c.right, y + 20.f);
        bool sel = false;
        for (int s = 0; s < DOF_MAX_PROJECTS; ++s) if (g_dof_state.projects[s].active && g_dof_state.projects[s].person_uid == p.person_uid) sel = true;
        g_dof_rt.rc_btn_proj_toggle[i] = r;
        fmui_row_bg(u, c.left, c.right, y, sel, fmui_hot(u, r));
        fmui_choice(u, fmui_rc(c.left + 4.f, y, cx[1] - 4.f, y + 19.f), p.name, sel, false, FF_13);
        snprintf(v, sizeof(v), "%u", p.age);                             fmui_cell(u, cx[1], cx[2], y, v, u.c->text, FA_R);
        fmui_money(p.value_gbp, rate, sym, FM_SHORT, ru, v, sizeof(v));  fmui_cell(u, cx[2], cx[3], y, v, u.c->value, FA_R);
        y += FMUI_ROW;
    }

    y = fmui_heading(u, c.left, c.right, y + FMUI_GAP, nullptr);
    const float qx[5] = { c.left, c.left + w * 0.12f, c.left + w * 0.72f, c.left + w * 0.86f, c.right };
    const char* h3[4] = { ru ? "Позиция" : "Position", ru ? "Запрос главного тренера" : "Head Coach Request", ru ? "Важность" : "Priority", ru ? "Статус" : "Status" };
    for (int i = 0; i < 4; ++i) fmui_text(u, h3[i], fmui_rc(qx[i] + 4.f, y - 19.f, qx[i + 1] - 4.f, y + 1.f), FF_13, u.c->text, i < 2 ? FA_L : FA_R);
    if (g_dof_state.wishlist_count == 0) { fmui_none(u, c.left, c.right, y, ru ? "Запросов нет" : "No requests"); y += FMUI_ROW; }
    for (int i = 0; i < g_dof_state.wishlist_count && y + FMUI_ROW <= bot; ++i) {
        const auto& q = g_dof_state.wishlist[i];
        fmui_row_bg(u, c.left, c.right, y);
        fmui_cell(u, qx[0], qx[1], y, fmui_pos(q.position_tag, ru), u.c->value, FA_L, FX_DATA);
        fmui_cell(u, qx[1], qx[2], y, (ru && q.description_ru[0]) ? q.description_ru : q.description, u.c->text, FA_L, FX_DATA);
        fmui_cell(u, qx[2], qx[3], y, q.urgency >= 3 ? (ru ? "Высокая" : "High") : (q.urgency == 2 ? (ru ? "Средняя" : "Medium") : (ru ? "Низкая" : "Low")), u.c->text, FA_R);
        fmui_cell(u, qx[3], qx[4], y, q.fulfilled ? (ru ? "Выполнен" : "Signed") : (ru ? "Открыт" : "Open"), q.fulfilled ? u.c->good : u.c->value, FA_R);
        y += FMUI_ROW;
    }
    fmui_fill_rows(u, c.left, c.right, y, bot);
}

static void dof_paint_recruitment(FmUi& u, const D2D1_RECT_F& c, double rate, const char* sym) {
    const bool ru = u.ru;
    const float bot = c.bottom - FMUI_STATUS_H, w = c.right - c.left;
    char v[96];
    for (int b = 0; b < 8; ++b) { g_dof_rt.rc_bosman_rows[b] = d2d_rc(0.f, 0.f, 0.f, 0.f); g_dof_rt.rc_bosman_ask_hc[b] = d2d_rc(0.f, 0.f, 0.f, 0.f); }
    for (int l = 0; l < 4; ++l) g_dof_rt.rc_loan_rows[l] = d2d_rc(0.f, 0.f, 0.f, 0.f);

    const char* ask = ru ? "Мнение тренера" : "Coach's View";
    const float aw = fmui_text_width(u, ask, FF_12) + 20.f;
    const float ex = c.right - aw;
    const float cx[8] = { c.left, c.left + w * 0.21f, c.left + w * 0.30f, c.left + w * 0.36f, c.left + w * 0.41f, c.left + w * 0.52f, c.left + w * 0.63f, ex };
    float y = fmui_heading(u, c.left, c.right, c.top, nullptr);
    const char* hd[7] = { ru ? "Истекающий контракт" : "Expiring Contract", ru ? "Роль" : "Role", ru ? "Поз." : "Pos", ru ? "Возр." : "Age",
                          ru ? "Зарплата" : "Wage", ru ? "Осталось" : "Expires In", ru ? "Отчёт скаута" : "Scout Report" };
    for (int i = 0; i < 7; ++i)
        fmui_text(u, hd[i], fmui_rc(cx[i] + 4.f, c.top + 1.f, cx[i + 1] - 4.f, c.top + 21.f), FF_13, u.c->text, (i >= 3 && i <= 5) ? FA_R : FA_L);
    g_dof_rt.rc_btn_refresh_radar = fmui_rc(ex, c.top, c.right, c.top + 19.f);
    fmui_flat(u, g_dof_rt.rc_btn_refresh_radar, ru ? "Обновить" : "Refresh", false);
    if (g_dof_rt.bosman_count == 0) { fmui_none(u, c.left, c.right, y, ru ? "Подходящих игроков сейчас нет" : "No suitable players at the moment"); y += FMUI_ROW; }
    for (int b = 0; b < g_dof_rt.bosman_count && b < 8; ++b) {
        const auto& t = g_dof_rt.bosman[b];
        D2D1_RECT_F r = fmui_rc(c.left, y, ex - 2.f, y + 20.f);
        g_dof_rt.rc_bosman_rows[b]   = r;
        g_dof_rt.rc_bosman_ask_hc[b] = fmui_rc(ex, y, c.right, y + 19.f);
        bool hot = fmui_hot(u, r);
        fmui_row_bg(u, c.left, c.right, y, false, hot);
        fmui_cell(u, cx[0], cx[1], y, t.name, (hot || t.matches_wishlist) ? u.c->value : u.c->text, FA_L, FX_DATA);
        fmui_cell(u, cx[1], cx[2], y, dof_role_text(t.pos_tier, ru), t.pos_tier == DOF2_TIER_STAR ? u.c->top : u.c->text);
        fmui_cell(u, cx[2], cx[3], y, fmui_pos(t.pos_tag, ru), u.c->text, FA_L, FX_DATA);
        snprintf(v, sizeof(v), "%u", t.age);                                               fmui_cell(u, cx[3], cx[4], y, v, u.c->text, FA_R);
        fmui_money(t.weekly_wage_gbp, rate, sym, FM_WEEK, ru, v, sizeof(v));               fmui_cell(u, cx[4], cx[5], y, v, u.c->value, FA_R);
        snprintf(v, sizeof(v), ru ? "%d дн." : "%d days", static_cast<int>(t.days_left));  fmui_cell(u, cx[5], cx[6], y, v, u.c->text, FA_R);
        const char* fog = ru ? t.scout_fog.tags_ru : t.scout_fog.tags_en;
        fmui_cell(u, cx[6], cx[7], y, fog[0] ? fog : (ru ? "Рисков не выявлено" : "No concerns"),
                  (t.scout_fog.flag_injury_prone || t.scout_fog.flag_dislikes_us) ? u.c->warn : u.c->text, FA_L, FX_DATA);
        fmui_hit(u, r, t.name);
        fmui_flat(u, g_dof_rt.rc_bosman_ask_hc[b], ask, false);
        y += FMUI_ROW;
    }

    // Players out on loan
    y = fmui_heading(u, c.left, c.right, y + FMUI_GAP, nullptr);
    const float lx[8] = { c.left, c.left + w * 0.24f, c.left + w * 0.48f, c.left + w * 0.56f, c.left + w * 0.65f, c.left + w * 0.73f, c.left + w * 0.81f, c.left + w * 0.89f };
    const char* lh[7] = { ru ? "Игрок в аренде" : "Player on Loan", ru ? "Клуб" : "Club", ru ? "Матчи" : "Apps", ru ? "Минуты" : "Minutes", ru ? "Ср. оц." : "Av R", ru ? "Голы" : "Goals", ru ? "Пасы" : "Assists" };
    for (int i = 0; i < 7; ++i) fmui_text(u, lh[i], fmui_rc(lx[i] + 4.f, y - 19.f, lx[i + 1] - 4.f, y + 1.f), FF_13, u.c->text, i < 2 ? FA_L : FA_R);
    if (g_dof_rt.loan_count == 0) { fmui_none(u, c.left, c.right, y, ru ? "Никто из игроков не отдан в аренду" : "No players are out on loan"); y += FMUI_ROW; }
    for (int l = 0; l < g_dof_rt.loan_count && l < 4 && y + FMUI_ROW <= bot; ++l) {
        const auto& p = g_dof_rt.loans[l];
        D2D1_RECT_F r = fmui_rc(c.left, y, c.right, y + 20.f);
        g_dof_rt.rc_loan_rows[l] = r;
        bool hot = fmui_hot(u, r);
        fmui_row_bg(u, c.left, c.right, y, false, hot);
        fmui_cell(u, lx[0], lx[1], y, p.name, hot ? u.c->value : u.c->text, FA_L, FX_DATA);
        fmui_cell(u, lx[1], lx[2], y, p.loan_club, u.c->text, FA_L, FX_DATA);
        snprintf(v, sizeof(v), "%d", p.apps);           fmui_cell(u, lx[2], lx[3], y, v, u.c->text, FA_R);
        snprintf(v, sizeof(v), "%d", p.minutes);        fmui_cell(u, lx[3], lx[4], y, v, p.low_minutes_alert ? u.c->warn : u.c->text, FA_R);
        snprintf(v, sizeof(v), "%.2f", p.avg_rating);   fmui_cell(u, lx[4], lx[5], y, p.avg_rating > 0.1f ? v : "-", u.c->text, FA_R);
        snprintf(v, sizeof(v), "%d", p.goals);          fmui_cell(u, lx[5], lx[6], y, v, u.c->text, FA_R);
        snprintf(v, sizeof(v), "%d", p.assists);        fmui_cell(u, lx[6], lx[7], y, v, u.c->text, FA_R);
        if (p.low_minutes_alert && hot) u.tip = ru ? "Мало играет, стоит подумать об отзыве" : "Not playing enough, consider recalling the player";
        fmui_hit(u, r, p.name);
        y += FMUI_ROW;
    }

    // Career record
    y = fmui_heading(u, c.left, c.right, y + FMUI_GAP, ru ? "Карьера" : "Career Record");
    const float mid = c.left + floorf(w * 0.5f);
    if (y + 2 * FMUI_ROW <= bot + 0.5f) {
        snprintf(v, sizeof(v), "%d", g_dof_hof.seasons_completed);
        fmui_prop(u, c.left, mid - 2.f, y, ru ? "Сезонов" : "Seasons", v);
        fmui_money(g_dof_hof.total_net_profit_gbp, rate, sym, FM_LOSS, ru, v, sizeof(v));
        fmui_prop(u, mid + 2.f, c.right, y, ru ? "Прибыль от трансферов" : "Transfer Profit", v, g_dof_hof.total_net_profit_gbp < 0 ? u.c->bad : u.c->value);
        y += FMUI_ROW;
        snprintf(v, sizeof(v), "%d", g_dof_hof.s_grade_signings);
        fmui_prop(u, c.left, mid - 2.f, y, ru ? "Лучшие покупки" : "Outstanding Signings", v);
        snprintf(v, sizeof(v), "%d", g_dof_hof.decisions_logged);
        fmui_prop(u, mid + 2.f, c.right, y, ru ? "Принято решений" : "Decisions Made", v);
        y += FMUI_ROW;
    }
    fmui_fill_rows(u, c.left, c.right, y, bot);
}

static void dof_paint_hub(FmUi& u) {
    const bool ru = u.ru;
    uint32_t gdate = 0u;
    int16_t yr = g_dof_state.season_year; int mon = 8, dom = 1; int32_t aday = 0;
    if (g_orig_ir_mc_tick) gdate = *reinterpret_cast<const uint32_t*>(VA_DOF_GAME_DATE_U32);
    if (gdate) dof_decode_fm_date(gdate, &yr, &mon, &dom, &aday);
    const double rate = dof_get_live_money_rate();
    const char*  sym  = dof_get_live_money_symbol();
    const uint8_t tab = g_dof_rt.active_tab.load(std::memory_order_acquire) & 3u;
    const bool news = g_dof_state.active_event_idx >= 0 && g_dof_state.active_event_idx < g_dof_evdb.count;

    const char* names[4] = { ru ? "Обзор" : "Overview", ru ? "Финансы" : "Finances", ru ? "Проекты" : "Projects", ru ? "Комплектование" : "Recruitment" };
    char title[96];
    snprintf(title, sizeof(title), "%s - %s", ru ? "Спортивный директор" : "Director of Football", news ? (ru ? "Новости" : "News") : names[tab]);
    D2D1_RECT_F c = fmui_screen(u, title);
    fmui_back(u, &g_dof_rt.rc_close);
    fmui_tabs(u, names, 4, news ? -1 : tab, g_dof_rt.rc_tabs);
    g_dof_rt.rc_hdr_mode_toggle = g_dof_rt.rc_hdr_profile_cycle = g_dof_rt.rc_hdr_lang_toggle = d2d_rc(0.f, 0.f, 0.f, 0.f);
    g_dof_rt.rc_btn_prospect_req = g_dof_rt.rc_btn_consult_hc = g_dof_rt.rc_btn_persuade_hc = d2d_rc(0.f, 0.f, 0.f, 0.f);
    g_dof_rt.rc_btn_back_coach = g_dof_rt.rc_btn_warn_coach = g_dof_rt.rc_btn_sack_coach = d2d_rc(0.f, 0.f, 0.f, 0.f);
    for (int i = 0; i < DOF_MAX_EVENT_OPTIONS; ++i) g_dof_rt.rc_btn_event_opt[i] = d2d_rc(0.f, 0.f, 0.f, 0.f);

    if (news)          dof_paint_news_item(u, c, g_dof_evdb.events[g_dof_state.active_event_idx], dom, mon, yr);
    else if (tab == 0) dof_paint_overview(u, c, mon);
    else if (tab == 1) dof_paint_finances(u, c, rate, sym);
    else if (tab == 2) dof_paint_projects(u, c, rate, sym);
    else               dof_paint_recruitment(u, c, rate, sym);
    char said[256];
    fmui_status(u, dof_outcome_words(g_dof_rt.last_toast, ru, said, sizeof(said)));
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
        const float s  = dof_ui_scale();
        const float fw = static_cast<float>(w) / s, fh = static_cast<float>(h) / s;
        const float lw = static_cast<float>(g_disp_log_w.load(std::memory_order_acquire));
        const float lh = static_cast<float>(g_disp_log_h.load(std::memory_order_acquire));
        rt->BeginDraw();
        rt->SetTransform(D2D1::Matrix3x2F::Scale(D2D1::SizeF(s, s), D2D1::Point2F(0.f, 0.f)));
        FmUi u = fmui_begin(rt, g_dof_d2d.br, g_dof_d2d.txt.ui, fw, fh, dof_is_ru_active(),
                            static_cast<float>(g_dof_rt.ui_x), static_cast<float>(g_dof_rt.ui_y), lw, lh);
        u.hover = g_dof_rt.hover_active; u.hx = g_dof_rt.hover_x; u.hy = g_dof_rt.hover_y;
        if (g_dof_rt.ui_mode == 4u)      dof_paint_menu_card(u);
        else if (g_dof_rt.ui_mode == 1u) dof_paint_sidebar(u);
        else if (g_dof_rt.ui_mode == 2u) dof_paint_hub(u);
        else if (g_dof_rt.ui_mode == 3u) {
            // Quiet line under the match header while the head coach runs the game
            char line[160];
            snprintf(line, sizeof(line), u.ru ? "Матч ведёт главный тренер: %s" : "Head coach in charge: %s",
                     g_dof_state.coach.present ? g_dof_state.coach.name : (u.ru ? "исполняющий обязанности" : "caretaker"));
            fmui_fill(u, fmui_rc(0.f, 0.f, fw, fh), 0x16222Fu);
            fmui_text(u, line, fmui_rc(6.f, 0.f, fw - 6.f, fh), FF_12, u.c->menu, FA_C, 1.f, FX_DATA);
        }
        fmui_end(u);
        rt->SetTransform(D2D1::Matrix3x2F::Identity());
        HRESULT hr = rt->EndDraw(nullptr, nullptr);
        if (hr == D2DERR_RECREATE_TARGET) g_dof_d2d.release_rt();
    }
    EndPaint(hwnd, &ps);
}

// ---- Window procedures ------------------------------------------------------
// Added surfaces live in three child windows: the sidebar section (also the main menu card and the
// Director's Box line), the Director of Football screen, and a one-row patch that keeps a single
// highlighted entry in the sidebar while an added screen is open.
static void dof_track_pointer(HWND hwnd, LPARAM lp, float* hx, float* hy, bool* active) {
    const float s = dof_ui_scale();
    float fx = static_cast<float>(static_cast<int16_t>(LOWORD(lp))) / s;
    float fy = static_cast<float>(static_cast<int16_t>(HIWORD(lp))) / s;
    if (!*active) {
        TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hwnd, 0 };
        TrackMouseEvent(&tme);
    }
    bool moved = (!*active || fabsf(fx - *hx) > 1.f || fabsf(fy - *hy) > 1.f);
    *hx = fx; *hy = fy; *active = true;
    if (moved) InvalidateRect(hwnd, nullptr, FALSE);
}

static LRESULT CALLBACK dof_standalone_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_ERASEBKGND:    return 1;
        case WM_NCHITTEST:     return (g_dof_rt.ui_mode == 1u && g_dof_rt.nav_through) ? HTTRANSPARENT : HTCLIENT;
        case WM_MOUSEACTIVATE: return MA_ACTIVATE;                // a click also brings the game to the front, like any click on it
        case WM_SETCURSOR:     SetCursor(LoadCursorA(nullptr, IDC_ARROW)); return TRUE;
        case WM_PAINT:         dof_paint_standalone_ui(hwnd); return 0;
        case WM_TIMER:                                            // follows the native list when it grows, shrinks, scrolls or comes back
            if (g_mbg_intro_active.load(std::memory_order_acquire)) menu_bg_resync_if_active();
            else if (g_dof_rt.ui_mode != 0u || g_dof_cfg.active || eco_is_any_enabled()) {
                if (hdb_is_processing_quiet_live(g_hd2d_pitch_visible.load(std::memory_order_acquire),
                                                 false, g_disp_hwnd.load(std::memory_order_acquire))) {
                    static DWORD s_last_quiet_tmr = 0u;
                    DWORD now_t = GetTickCount();
                    if ((now_t - s_last_quiet_tmr) < HDB_PROC_POLL_INTERVAL_MS) {
                        g_hdb_stats.ui_polls_throttled.fetch_add(1u, std::memory_order_relaxed);
                        return 0;
                    }
                    s_last_quiet_tmr = now_t;
                }
                if (dof_is_hub_open()) dof_poll_ui_from_wndproc(false);       // the game may change screens without a move of the mouse
                if (eco_is_hub_open()) eco_poll_ui_from_wndproc(false);
                dof_sync_standalone_ui(false);
            }
            return 0;
        case WM_MOUSEMOVE:
            dof_track_pointer(hwnd, lp, &g_dof_rt.hover_x, &g_dof_rt.hover_y, &g_dof_rt.hover_active);
            return 0;
        case WM_MOUSELEAVE:
            g_dof_rt.hover_active = false;
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        case WM_LBUTTONDOWN: {
            const float s = dof_ui_scale();
            float fx = static_cast<float>(static_cast<int16_t>(LOWORD(lp))) / s;
            float fy = static_cast<float>(static_cast<int16_t>(HIWORD(lp))) / s;

            if (g_dof_rt.ui_mode == 4u) {
                // Main menu: season profile, role, philosophy (Director of Football only) and optional modules
                bool handled_era = false;
                for (int e = 0; e < era_profile_count() && e < ERA_MAX_PROFILES; ++e) {
                    if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_mm_era[e])) {
                        era_select_profile_index(e, "main_menu");
                        InvalidateRect(hwnd, nullptr, FALSE);
                        handled_era = true;
                        break;
                    }
                }
                if (handled_era) return 0;
                if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_mm_mode_mgr)) {
                    dof_set_career_mode_v055_live(DOF_CAREER_MANAGER, g_dof_cfg.club_profile, true);
                } else if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_mm_mode_dof)) {
                    dof_set_career_mode_v055_live(DOF_CAREER_DOF, g_dof_cfg.club_profile, true);
                } else if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_mm_mode_owner)) {
                    dof_set_career_mode_v055_live(DOF_CAREER_OWNER, g_dof_cfg.club_profile, true);
                } else {
                    bool handled_sub = false;
                    bool sc = false, sp = false, sm = false, stm = false, ssc = false;
                    eco_get_submodules_flags(&sc, &sp, &sm, &stm, &ssc);
                    for (int k = 0; k < 5; ++k) {
                        if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_mm_sub[k])) {
                            if (k == 0) sc = !sc;
                            else if (k == 1) sp = !sp;
                            else if (k == 2) sm = !sm;
                            else if (k == 3) stm = !stm;
                            else ssc = !ssc;
                            eco_set_submodules_live(sc, sp, sm, true, stm, ssc);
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
                const DWORD now = GetTickCount();
                if (g_dof_rt.nav.grouped && dof_pt_in_rc(fx, fy, g_dof_rt.rc_nav_group)) {
                    g_dof_rt.nav_open = !g_dof_rt.nav_open;
                    g_dof_rt.nav_fold_ms = now;
                    dof_sync_standalone_ui(true);
                    return 0;
                }
                if (g_dof_rt.nav.open && now - g_dof_rt.nav_fold_ms < 350u) return 0;      // second half of a double click on [+]
                for (int i = 0; i < g_dof_rt.sidebar_item_count; ++i) {
                    if (g_dof_rt.sidebar_items[i].is_match_action) continue;
                    if (!dof_pt_in_rc(fx, fy, g_dof_rt.rc_sidebar_rows[i])) continue;
                    Dof2SidebarAction act = g_dof_rt.sidebar_items[i].action;
                    if (act == DOF2_SB_DOF_HUB) {
                        eco_close_hub_from_outside_click();
                        run_guarded_call(&dof_sync_live_club_inner, nullptr);
                        g_dof_rt.hub_opened_scid    = ir_get_active_scid();
                        g_dof_rt.hub_opened_scr_ptr = dof_get_active_screen_ptr_safe();
                        dof_note_hub_opened();
                        g_dof_rt.hub_open.store(true, std::memory_order_release);
                        g_dof_rt.sack_confirm_until_ms = 0u;
                        dof_sync_standalone_ui(true);
                    } else if (act == DOF2_SB_OWNER_HUB) {
                        eco_open_owner2_hub_live(0u);
                    } else if (act == DOF2_SB_CAMPUS) {
                        eco_open_hub_tab_live(0u);
                    } else if (act == DOF2_SB_MERCH) {
                        eco_open_hub_tab_live(1u);
                    } else if (act == DOF2_SB_LIFE) {
                        eco_open_hub_tab_live(3u);
                    } else if (act == DOF2_SB_TRAIN_MED) {
                        eco_open_hub_tab_live(4u);
                    } else if (act == DOF2_SB_SCOUTING) {
                        eco_open_hub_tab_live(5u);
                    }
                    return 0;
                }
                if (ir_is_prematch_team_selection_active() && dof_pt_in_rc(fx, fy, g_dof_rt.rc_pill_ir_hc)) {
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
            return 0;
        }
        case WM_DESTROY:
            g_dof_d2d.release_rt();
            return 0;
        default:
            return DefWindowProcW(hwnd, msg, wp, lp);
    }
}

static void dof_paint_hub_window(HWND hwnd) {
    PAINTSTRUCT ps{};
    BeginPaint(hwnd, &ps);
    RECT rc{};
    GetClientRect(hwnd, &rc);
    uint32_t w = static_cast<uint32_t>(rc.right - rc.left);
    uint32_t h = static_cast<uint32_t>(rc.bottom - rc.top);
    if (w >= 40u && h >= 16u && g_dof_hub_d2d.ensure(hwnd, w, h) && g_dof_hub_d2d.txt.ensure(g_dof_hub_d2d.dw)) {
        auto* rt = g_dof_hub_d2d.rt;
        const float s = dof_ui_scale();
        rt->BeginDraw();
        rt->SetTransform(D2D1::Matrix3x2F::Scale(D2D1::SizeF(s, s), D2D1::Point2F(0.f, 0.f)));
        FmUi u = fmui_begin_docked(rt, g_dof_hub_d2d.br, g_dof_hub_d2d.txt, static_cast<float>(w) / s, static_cast<float>(h) / s, dof_is_ru_active());
        u.hover = g_dof_rt.hub_hover; u.hx = g_dof_rt.hub_hx; u.hy = g_dof_rt.hub_hy;
        dof_paint_hub(u);
        fmui_end(u);
        rt->SetTransform(D2D1::Matrix3x2F::Identity());
        HRESULT hr = rt->EndDraw(nullptr, nullptr);
        if (hr == D2DERR_RECREATE_TARGET) g_dof_hub_d2d.release_rt();
    }
    EndPaint(hwnd, &ps);
}

static LRESULT CALLBACK dof_hub_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_ERASEBKGND:    return 1;
        case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
        case WM_SETCURSOR:     SetCursor(LoadCursorA(nullptr, IDC_ARROW)); return TRUE;
        case WM_PAINT:         dof_paint_hub_window(hwnd); return 0;
        case WM_MOUSEMOVE:
            dof_track_pointer(hwnd, lp, &g_dof_rt.hub_hx, &g_dof_rt.hub_hy, &g_dof_rt.hub_hover);
            return 0;
        case WM_MOUSELEAVE:
            g_dof_rt.hub_hover = false;
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        case WM_LBUTTONDOWN: {
            const float s = dof_ui_scale();
            float fx = static_cast<float>(static_cast<int16_t>(LOWORD(lp))) / s;
            float fy = static_cast<float>(static_cast<int16_t>(HIWORD(lp))) / s;
            bool ru = dof_is_ru_active();
            if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_close)) {
                g_dof_rt.hub_open.store(false, std::memory_order_release);
                g_dof_rt.sack_confirm_until_ms = 0u;
                dof_sync_standalone_ui(true);
                return 0;
            }
            g_dof_rt.last_toast[0] = '\0';                      // the bottom line only answers the last click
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
                        InvalidateRect(hwnd, nullptr, FALSE);
                        return 0;
                    }
                }
                return 0;
            }
            uint8_t tab = g_dof_rt.active_tab.load(std::memory_order_acquire);
            if (tab == 0u) {
                if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_btn_prospect_req)) {
                    dof_action_request_prospect_minutes();
                } else if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_btn_consult_hc)) {
                    dof_action_consult_coach(-1);
                } else if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_btn_persuade_hc)) {
                    dof_action_persuade_coach();
                } else if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_btn_board_req[0])) {
                    dof_action_board_request(DOF2_BREQ_BUDGET);
                } else if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_btn_board_req[1])) {
                    dof_action_board_request(DOF2_BREQ_REV_PCT);
                } else if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_btn_board_req[2])) {
                    dof_action_board_request(DOF2_BREQ_SCOUTING);
                } else if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_btn_back_coach)) {
                    g_dof_rt.sack_confirm_until_ms = 0u;
                    g_dof_state.coach.publicly_backed = true;
                    g_dof_state.coach_trust    = dof_clamp_0_100(g_dof_state.coach_trust + 10);
                    g_dof_state.dressing_room  = dof_clamp_0_100(g_dof_state.dressing_room + 4);
                    g_dof_state.board_pressure = dof_clamp_0_100(g_dof_state.board_pressure - 4);
                    snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast),
                             ru ? "Вы публично поддержали главного тренера." : "You have publicly backed the head coach.");
                    dof_save_sidecar_state();
                } else if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_btn_warn_coach)) {
                    g_dof_rt.sack_confirm_until_ms = 0u;
                    g_dof_state.coach.warn_matches_left = 3;
                    g_dof_state.board_pressure = dof_clamp_0_100(g_dof_state.board_pressure + 6);
                    g_dof_state.coach_trust    = dof_clamp_0_100(g_dof_state.coach_trust - 8);
                    snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast),
                             ru ? "Главный тренер получил предупреждение: три матча на исправление." : "The head coach has been warned and has three matches to improve.");
                    dof_save_sidecar_state();
                } else if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_btn_sack_coach)) {
                    DWORD now = GetTickCount();
                    if (g_dof_rt.sack_confirm_until_ms != 0u && now < g_dof_rt.sack_confirm_until_ms) {
                        dof_sack_coach_safe();
                    } else {
                        g_dof_rt.sack_confirm_until_ms = now + 4000u;
                        snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast),
                                 ru ? "Нажмите ещё раз, чтобы подтвердить увольнение." : "Click again to confirm the dismissal.");
                    }
                }
                InvalidateRect(hwnd, nullptr, FALSE);
            } else if (tab == 2u) {
                for (int c = 0; c < g_dof_rt.u23_cand_count && c < 6; ++c) {
                    if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_btn_proj_toggle[c])) {
                        int32_t uid = g_dof_rt.u23_cands[c].person_uid;
                        int free_slot = -1, exist_slot = -1;
                        for (int k = 0; k < DOF_MAX_PROJECTS; ++k) {
                            if (g_dof_state.projects[k].active && g_dof_state.projects[k].person_uid == uid) exist_slot = k;
                            else if (!g_dof_state.projects[k].active && free_slot < 0) free_slot = k;
                        }
                        if (exist_slot >= 0) {
                            g_dof_state.projects[exist_slot].active = false;
                            snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast),
                                     ru ? "%s больше не проектный игрок." : "%s is no longer a project player.",
                                     g_dof_rt.u23_cands[c].name);
                        } else {
                            int dst = (free_slot >= 0) ? free_slot : 1;
                            auto& pr = g_dof_state.projects[dst];
                            memset(&pr, 0, sizeof(pr));
                            pr.active = true; pr.person_uid = uid; pr.age = g_dof_rt.u23_cands[c].age;
                            snprintf(pr.name, sizeof(pr.name), "%s", g_dof_rt.u23_cands[c].name);
                            snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast),
                                     ru ? "%s теперь проектный игрок." : "%s is now a project player.", pr.name);
                        }
                        dof_save_sidecar_state();
                        break;
                    }
                }
                InvalidateRect(hwnd, nullptr, FALSE);
            } else if (tab == 3u) {
                if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_btn_refresh_radar)) {
                    g_dof_rt.force_bosman_diag_log = true;
                    run_guarded_call(&dof_sync_live_club_inner, nullptr);
                    snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast),
                             ru ? "Список обновлён: %d игроков, в аренде %d." : "List updated: %d players, %d out on loan.",
                             g_dof_rt.bosman_count, g_dof_rt.loan_count);
                } else {
                    for (int b = 0; b < g_dof_rt.bosman_count && b < 8; ++b) {
                        if (dof_pt_in_rc(fx, fy, g_dof_rt.rc_bosman_ask_hc[b])) {
                            dof_action_consult_coach(b);
                            InvalidateRect(hwnd, nullptr, FALSE);
                            return 0;
                        }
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
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_DESTROY:
            g_dof_hub_d2d.release_rt();
            return 0;
        default:
            return DefWindowProcW(hwnd, msg, wp, lp);
    }
}

// ---- Following the native sidebar -------------------------------------------
// The list, its frame, the native windows over it and the finished picture come from fm_engine_view_mod.h.
struct DofGdiFns {
    BOOL    (WINAPI* DeleteObject)(HGDIOBJ);
    int     (WINAPI* StretchDIBits)(HDC, int, int, int, int, int, int, int, int, const void*, const BITMAPINFO*, UINT, DWORD);
    int     (WINAPI* SetStretchBltMode)(HDC, int);
    HRGN    (WINAPI* CreateRectRgn)(int, int, int, int);
    int     (WINAPI* CombineRgn)(HRGN, HRGN, HRGN, int);
    bool ok;
};
static const DofGdiFns& dof_gdi() {
    static DofGdiFns f = {};
    static bool tried = false;
    if (!tried) {
        tried = true;
        HMODULE g = GetModuleHandleA("gdi32.dll");
        if (!g) g = LoadLibraryA("gdi32.dll");
        if (g) {
            f.DeleteObject      = reinterpret_cast<decltype(f.DeleteObject)>(GetProcAddress(g, "DeleteObject"));
            f.StretchDIBits     = reinterpret_cast<decltype(f.StretchDIBits)>(GetProcAddress(g, "StretchDIBits"));
            f.SetStretchBltMode = reinterpret_cast<decltype(f.SetStretchBltMode)>(GetProcAddress(g, "SetStretchBltMode"));
            f.CreateRectRgn     = reinterpret_cast<decltype(f.CreateRectRgn)>(GetProcAddress(g, "CreateRectRgn"));
            f.CombineRgn        = reinterpret_cast<decltype(f.CombineRgn)>(GetProcAddress(g, "CombineRgn"));
        }
        f.ok = f.DeleteObject && f.StretchDIBits && f.SetStretchBltMode && f.CreateRectRgn && f.CombineRgn;
    }
    return f;
}

static inline int dof_px_r(uint32_t v) { return static_cast<int>((v >> 16) & 0xFFu); }
static inline int dof_px_g(uint32_t v) { return static_cast<int>((v >> 8) & 0xFFu); }
static inline int dof_px_b(uint32_t v) { return static_cast<int>(v & 0xFFu); }

// One-row patch over the native active entry: the game's own pixels with the gold letters in the plain text colour.
struct DofNavDim {
    FmRect   at;                               // game pixels
    uint32_t px[2][DOF_NAV_W * 20];            // as it is, and under the pointer
};
static DofNavDim g_dof_nav_dim = {};
static bool      g_dof_nav_dim_shown = false, g_dof_nav_dim_hover = false;

static bool dof_nav_dim_build(const FmView& v, DofNavDim& d) {
    memset(&d, 0, sizeof(d));
    const int x = DOF_NAV_X, w = DOF_NAV_W;
    const int lo = v.list.y > v.box.y ? v.list.y : v.box.y;
    const int le = v.list.y + v.list.h, be = v.box.y + v.box.h, hi = le < be ? le : be;
    if (!v.px || v.list.h < 20 || x + w > v.px_w || lo < 0 || hi > v.px_h) return false;
    const int k = (v.dialog || v.busy) ? 2 : 1;                 // behind a dialog the picture has half the brightness
    auto is_gold = [k](uint32_t c) { return dof_px_r(c) * k > 185 && dof_px_g(c) * k > 140 && (dof_px_r(c) - dof_px_b(c)) * k > 90; };
    int best = -1, best_n = 0;
    uint32_t gold = 0u, plain = 0u;
    for (int top = v.list.y; top + 20 <= le; top += 20) {
        if (top + 3 < lo || top + 18 > hi) continue;            // scrolled out of the frame
        if (dof_px_g(v.px[(top + 10) * v.px_w + x + 1]) * k > 55) continue;      // the row under the pointer has gold letters too
        int n = 0;
        uint32_t g = 0u;
        for (int y = top + 3; y < top + 18; ++y) {
            const uint32_t* line = v.px + y * v.px_w + x;
            for (int i = 0; i < w; ++i) {
                const uint32_t c = line[i];
                if (is_gold(c)) { ++n; if (dof_px_r(c) + dof_px_g(c) > dof_px_r(g) + dof_px_g(g)) g = c; }
                else if (dof_px_b(c) * k > 150 && dof_px_g(c) + dof_px_b(c) > dof_px_g(plain) + dof_px_b(plain)) plain = c;
            }
        }
        if (n > best_n) { best_n = n; best = top; gold = g; }
    }
    if (best < 0 || best_n < 10) return false;
    if (!plain) plain = k == 2 ? ((fmui_colours().text >> 1) & 0x7F7F7Fu) : fmui_colours().text;
    const int y0 = best > lo ? best : lo, y1 = best + 20 < hi ? best + 20 : hi;
    d.at = { x, y0, w, y1 - y0 };
    const int cr = dof_px_r(gold);
    for (int yy = 0; yy < d.at.h; ++yy)
        for (int xx = 0; xx < w; ++xx) {
            const uint32_t c = v.px[(y0 + yy) * v.px_w + x + xx], bg = v.px[(best + 1) * v.px_w + x + xx];
            float a = (cr > dof_px_r(bg)) ? static_cast<float>(dof_px_r(c) - dof_px_r(bg)) / static_cast<float>(cr - dof_px_r(bg)) : 0.f;
            a = a < 0.f ? 0.f : (a > 1.f ? 1.f : a);
            if (y0 + yy >= best + 19) a = 0.f;                                     // keep the line under the row
            auto mix = [&](int from_c, int from, int to) { int r = static_cast<int>(from_c + a * (to - from) + 0.5f); return static_cast<uint32_t>(r < 0 ? 0 : (r > 255 ? 255 : r)); };
            const uint32_t out = 0xFF000000u | (mix(dof_px_r(c), dof_px_r(gold), dof_px_r(plain)) << 16) |
                                 (mix(dof_px_g(c), dof_px_g(gold), dof_px_g(plain)) << 8) | mix(dof_px_b(c), dof_px_b(gold), dof_px_b(plain));
            auto hov = [&](int from_c, int to) { return static_cast<uint32_t>(from_c + (1.f - a) * (to - from_c) * 0.353f); };
            d.px[0][yy * w + xx] = out;
            d.px[1][yy * w + xx] = 0xFF000000u | (hov(dof_px_r(c), 54) << 16) | (hov(dof_px_g(c), 102) << 8) | hov(dof_px_b(c), 154);
        }
    return true;
}

static LRESULT CALLBACK dof_nav_dim_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    const DofNavDim& d = g_dof_nav_dim;
    switch (msg) {
        case WM_ERASEBKGND:    return 1;
        case WM_NCHITTEST:     return g_dof_rt.nav_through ? HTTRANSPARENT : HTCLIENT;
        case WM_MOUSEACTIVATE: return MA_ACTIVATE;
        case WM_SETCURSOR:     SetCursor(LoadCursorA(nullptr, IDC_ARROW)); return TRUE;
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC dc = BeginPaint(hwnd, &ps);
            if (dc && d.at.h > 0 && dof_gdi().ok) {
                RECT rc{}; GetClientRect(hwnd, &rc);
                BITMAPINFO bi{};
                bi.bmiHeader.biSize = sizeof(bi.bmiHeader); bi.bmiHeader.biWidth = d.at.w; bi.bmiHeader.biHeight = -d.at.h;
                bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
                const float s = dof_ui_scale();                                 // the same filter the display module uses
                dof_gdi().SetStretchBltMode(dc, fabsf(s - floorf(s + 0.5f)) > 0.01f ? 4 /* HALFTONE */ : 3 /* COLORONCOLOR */);
                dof_gdi().StretchDIBits(dc, 0, 0, rc.right, rc.bottom, 0, 0, d.at.w, d.at.h, d.px[g_dof_nav_dim_hover ? 1 : 0], &bi, 0u, 0x00CC0020u);
            }
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_MOUSEMOVE:
            if (!g_dof_nav_dim_hover) {
                TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hwnd, 0 };
                TrackMouseEvent(&tme);
                g_dof_nav_dim_hover = true;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        case WM_MOUSELEAVE:
            g_dof_nav_dim_hover = false;
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        case WM_LBUTTONDOWN:                                   // back to the native screen underneath
            dof_close_hub_from_outside_click();
            eco_close_hub_from_outside_click();
            return 0;
        default:
            return DefWindowProcW(hwnd, msg, wp, lp);
    }
}

// The native Back arrows (header and footer) leave an added screen without also leaving the screen below it.
static bool dof_nav_back_click(int phys_x, int phys_y) {
    if (!dof_is_hub_open() && !eco_is_hub_open()) return false;
    const float s = dof_ui_scale();
    const float x = phys_x / s, y = phys_y / s;
    const float lw = static_cast<float>(g_disp_log_w.load(std::memory_order_acquire));
    const float lh = static_cast<float>(g_disp_log_h.load(std::memory_order_acquire));
    bool head = (x >= 385.f && x < 416.f && y >= 62.f && y < 92.f);
    bool foot = (x >= lw - 80.f && x < lw - 49.f && y >= lh - 37.f && y < lh - 6.f);
    if (!head && !foot) return false;
    dof_close_hub_from_outside_click();
    eco_close_hub_from_outside_click();
    return true;
}

static HWND dof_create_child(HWND parent, const wchar_t* cls, WNDPROC proc, UINT style) {
    HINSTANCE inst = GetModuleHandleW(nullptr);
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc); wc.style = style; wc.lpfnWndProc = proc; wc.hInstance = inst; wc.lpszClassName = cls;
    RegisterClassExW(&wc);                                     // a second registration simply fails, the class stays valid
    return CreateWindowExW(WS_EX_NOPARENTNOTIFY, cls, L"", WS_CHILD | WS_CLIPSIBLINGS, 0, 0, 100, 40, parent, nullptr, inst, nullptr);
}

// Every live drawing surface holds one USER object, and Direct2D gives it back only during some later picture. Both
// surfaces are therefore made once, together, and kept while their windows are hidden: the number never moves.
static void dof_make_surfaces(HWND sidebar, HWND screen) {
    const D2D1_COLOR_F black = { 0.f, 0.f, 0.f, 1.f };
    DofUiD2DResources* res[2] = { &g_dof_d2d, &g_dof_hub_d2d };
    const HWND wnd[2] = { sidebar, screen };
    for (int i = 0; i < 2; ++i) {
        if (!res[i]->ensure(wnd[i], 100u, 40u)) continue;
        res[i]->rt->BeginDraw();
        res[i]->rt->Clear(&black);
        if (res[i]->rt->EndDraw(nullptr, nullptr) == D2DERR_RECREATE_TARGET) res[i]->release_rt();
    }
}

// Moves a child window to a rectangle given in game pixels. Returns true when something changed.
static bool dof_place_child(HWND ch, HWND parent, int x, int y, int w, int h) {
    int px = x, py = y, pw = w, ph = h;
    display_map_overlay_rect(static_cast<int16_t>(x), static_cast<int16_t>(y), static_cast<int16_t>(w), static_cast<int16_t>(h), &px, &py, &pw, &ph);
    RECT cw{}; GetWindowRect(ch, &cw);
    MapWindowPoints(nullptr, parent, reinterpret_cast<LPPOINT>(&cw), 2);
    if (cw.left == px && cw.top == py && cw.right - cw.left == pw && cw.bottom - cw.top == ph) return false;
    SetWindowPos(ch, HWND_TOP, px, py, pw, ph, SWP_NOACTIVATE);
    return true;
}

// Shape of the sidebar surface: the added rows and the coach's box, without the native menus that lie over them.
static bool dof_nav_shape(HWND ch, const FmRect& win, const FmRect* part, int parts, const FmView& v) {
    static HWND   last_wnd = nullptr;
    static FmRect last[9] = {};
    static int    last_n = -1;
    FmRect now[9] = {};
    int n = 0;
    auto inside = [&](const FmRect& r) { return r.x < win.x + win.w && r.x + r.w > win.x && r.y < win.y + win.h && r.y + r.h > win.y; };
    if (parts > 1) for (int i = 0; i < parts; ++i) now[n++] = part[i];
    const int cuts_at = n;
    for (int i = 0; i < v.pops && n < 9; ++i) if (inside(v.pop[i])) now[n++] = v.pop[i];
    if (n == cuts_at && parts < 2) n = 0;
    for (int i = 0; i < n; ++i) { now[i].x -= win.x; now[i].y -= win.y; }
    if (ch == last_wnd && n == last_n && memcmp(now, last, sizeof(now)) == 0) return false;
    last_wnd = ch; last_n = n; memcpy(last, now, sizeof(now));
    HRGN rgn = nullptr;
    const DofGdiFns& g = dof_gdi();
    if (n > 0 && g.ok) {
        int ox = 0, oy = 0, ow = 0, oh = 0;
        display_map_overlay_rect(static_cast<int16_t>(win.x), static_cast<int16_t>(win.y), static_cast<int16_t>(win.w), static_cast<int16_t>(win.h), &ox, &oy, &ow, &oh);
        auto make = [&](const FmRect& r) {
            int px = 0, py = 0, pw = 0, ph = 0;
            display_map_overlay_rect(static_cast<int16_t>(r.x + win.x), static_cast<int16_t>(r.y + win.y), static_cast<int16_t>(r.w), static_cast<int16_t>(r.h), &px, &py, &pw, &ph);
            return g.CreateRectRgn(px - ox, py - oy, px - ox + pw, py - oy + ph);
        };
        rgn = cuts_at > 0 ? make(now[0]) : g.CreateRectRgn(0, 0, ow, oh);
        for (int i = cuts_at > 0 ? 1 : 0; i < n && rgn; ++i) {
            HRGN r = make(now[i]);
            if (!r) continue;
            g.CombineRgn(rgn, rgn, r, i < cuts_at ? 2 /* RGN_OR */ : 4 /* RGN_DIFF */);
            g.DeleteObject(r);
        }
    }
    SetWindowRgn(ch, rgn, FALSE);                            // the system owns the region from here on
    return true;
}

// Preferences, Network and Credits opened from the main menu have a section list of their own, but the added rows belong
// to a career: a loaded save, or a new game as soon as its manager has a club. It ends with the return to the main menu.
static bool dof_nav_career_running(bool at_menu) {
    static uint32_t closed_gen = 0u;                          // the last load whose career has been left
    static bool     running = false;
    if (g_orig_ir_mc_tick == nullptr) return true;            // unit tests run without the engine
    const uint32_t gen = g_dof2_lock.load_gen.load(std::memory_order_acquire);
    if (at_menu) {
        if (running) { running = false; closed_gen = gen; }
    } else if (!running) {
        const int32_t scid = ir_get_active_scid();
        running = gen != closed_gen || ((g_dof_rt.live_bound_ok || eco_is_club_bound()) && scid != 3 && scid != 17 && scid != 23);
    }
    return running;
}

static inline uint8_t dof_compute_standalone_mode_pure(bool intro_vis,
                                                       bool menu_clear,
                                                       bool hd2d_vis,
                                                       int32_t active_scid,
                                                       bool watch_box,
                                                       bool any_save_hub,
                                                       bool ir_busy,
                                                       bool career_running,
                                                       int nav_rows,
                                                       bool guard) {
    if (intro_vis && !hd2d_vis) return menu_clear ? 4u : 0u;
    if (!any_save_hub) return 0u;
    if (watch_box && hd2d_vis) return 3u;
    if (hd2d_vis || ir_busy || active_scid == IR_SCID_MATCH) return 0u;
    if (!career_running) return 0u;
    if (nav_rows <= 0 && !guard) return 0u;
    return 1u;
}

static void dof_sync_standalone_ui(bool force_repaint) {
    HWND parent = g_disp_hwnd.load(std::memory_order_acquire);
    if (!parent || !IsWindow(parent)) return;
    if (GetWindowThreadProcessId(parent, nullptr) != GetCurrentThreadId()) return;

    const bool intro_on = g_mbg_intro_active.load(std::memory_order_acquire);
    bool intro_vis = intro_on;
    bool hd2d_vis  = g_hd2d_pitch_visible.load(std::memory_order_acquire);
    bool watch_box = dof_is_watch_box_active();
    bool any_save_hub = g_dof_cfg.active || eco_is_any_enabled();
    bool ir_busy   = ir_is_simulating() || ir_is_modal_open();
    const int32_t cur_scid = ir_get_active_scid();
    bool idle      = !hd2d_vis && !ir_busy && (cur_scid != IR_SCID_MATCH);

    int nav_rows = 0;
    bool guard = false;
    if (any_save_hub && idle && !intro_vis) {
        bool sc = false, sp = false, sm = false, stm = false, ssc = false;
        eco_get_submodules_flags(&sc, &sp, &sm, &stm, &ssc);
        Dof2SidebarItem tmp_it[DOF2_MAX_SIDEBAR_ITEMS];
        int total_it = dof2_build_sidebar_menu_pure(g_dof_cfg.career_mode, sc, sp, sm, g_dof_state.active_event_idx >= 0,
                                                    ir_is_prematch_team_selection_active(), tmp_it, stm, ssc);
        for (int i = 0; i < total_it; ++i) if (!tmp_it[i].is_match_action) nav_rows++;
        guard = dof_is_dof_coaching_locked();
    }

    uint8_t want_mode = dof_compute_standalone_mode_pure(
        intro_vis, intro_vis ? menu_bg_is_clear() : false, hd2d_vis, cur_scid,
        watch_box, any_save_hub, ir_busy, dof_nav_career_running(intro_on), nav_rows, guard);

    int lw = g_disp_log_w.load(std::memory_order_acquire);
    int lh = g_disp_log_h.load(std::memory_order_acquire);
    if (lw < 800 || lh < 560) {
        RECT crc{}; GetClientRect(parent, &crc);
        lw = crc.right - crc.left; lh = crc.bottom - crc.top;
    }
    if (lw < 640 || lh < 420) return;

    // The added rows are on screen exactly while the native section list is. Only the game's own answer counts here:
    // pointing at a row, opening a branch or a repaint in progress change nothing.
    static FmView view = {};
    if (want_mode == 1u) {
        FmView now;
        fm_view_read(&now);
        if (now.rail) { view = now; g_dof_rt.nav_lost_ms = 0u; }
        else {
            // The game lays a new screen out in steps, and for some 60 ms the list has no room in its frame. The rows wait.
            const DWORD t = GetTickCount() | 1u;
            if (!g_dof_rt.nav_lost_ms) g_dof_rt.nav_lost_ms = t;
            view.px = nullptr; view.pops = 0;
            view.sheet = now.sheet; view.dialog = now.dialog; view.busy = now.busy;
            if (t - g_dof_rt.nav_lost_ms > (now.side ? 1000u : 150u)) view.rail = false;
        }
        if (!view.rail) want_mode = 0u;
        else if ((view.dialog || view.busy) && (dof_is_hub_open() || eco_is_hub_open())) {
            dof_close_hub_from_outside_click();                  // a native dialog never opens underneath an added screen
            eco_close_hub_from_outside_click();                  // both come back here with the screens closed
            return;
        }
    }
    const bool hub_open = g_dof_cfg.active && g_dof_rt.hub_open.load(std::memory_order_acquire) && !intro_vis && idle;

    // The child windows, their timer and their drawing surfaces all come into being here, once: changing screens
    // later never adds a USER object.
    HWND ch = g_dof_rt.ui_hwnd.load(std::memory_order_acquire);
    HWND hub = g_dof_rt.hub_hwnd, dim = g_dof_rt.dim_hwnd;
    if (want_mode != 0u || intro_on) {                           // the timer of the hidden card brings it back
        if (!ch || !IsWindow(ch)) {
            ch = dof_create_child(parent, L"FM2006_DoFHub_D2D", &dof_standalone_wndproc, CS_OWNDC);
            if (!ch) return;
            g_dof_rt.ui_hwnd.store(ch, std::memory_order_release);
            SetTimer(ch, 1u, 50u, nullptr);                      // idle unless the main menu or the sidebar section is on screen
        }
        if (!hub || !IsWindow(hub)) {
            hub = g_dof_rt.hub_hwnd = dof_create_child(parent, L"FM2006_DoFScreen_D2D", &dof_hub_wndproc, CS_OWNDC);
            if (hub && g_orig_ir_mc_tick != nullptr) dof_make_surfaces(ch, hub);      // in the game only: a test host never draws here
        }
        if (!dim || !IsWindow(dim)) dim = g_dof_rt.dim_hwnd = dof_create_child(parent, L"FM2006_NavPatch", &dof_nav_dim_wndproc, 0u);
    }
    if (want_mode == 0u) {
        g_dof_rt.ui_mode = 0u;
        if (ch && IsWindow(ch) && IsWindowVisible(ch)) {
            ShowWindow(ch, SW_HIDE);
            InvalidateRect(parent, nullptr, FALSE);
        }
    } else {
        FmRect win = {}, part[2] = {};
        int parts = 1;
        if (want_mode == 4u) {
            // Centred under the pitch, left of the menu column
            MainMenuStackLayout ml = menu_ui_compute_layout_pure(lw, lh);
            win = { ml.mode_x, ml.mode_y, ml.mode_w, ml.mode_h };
        } else if (want_mode == 1u) {
            g_dof_rt.coaching_guard_visible = guard;
            const int guard_top = lh - DOF_NAV_ACT_BOTTOM - DOF_NAV_ACT_H, frame_end = view.frame.y + view.frame.h;
            int limit = frame_end - 6;
            if (guard && limit > guard_top - 6) limit = guard_top - 6;
            if (view.list.h != g_dof_rt.nav_list_h) {            // another branch was opened: the native list needs the room
                g_dof_rt.nav_list_h = view.list.h;
                g_dof_rt.nav_open = false;
            }
            const DofNavPlace p = dof_nav_place_pure(view.list, view.box, limit, nav_rows, g_dof_rt.nav_open);
            const bool dark = view.dialog || view.busy, through = dark || view.sheet;
            if (!dof_nav_same(p, g_dof_rt.nav) || dark != g_dof_rt.nav_dark || (guard ? guard_top : 0) != g_dof_rt.nav_guard_y) force_repaint = true;
            g_dof_rt.nav = p; g_dof_rt.nav_dark = dark; g_dof_rt.nav_through = through;
            g_dof_rt.nav_guard_y = guard ? guard_top : 0;
            // the rail picture ends in a two pixel wide shadow, which stays the game's own
            part[0] = p.grown ? FmRect{ view.frame.x, p.y, view.frame.w - 2, frame_end - p.y } : FmRect{ DOF_NAV_X, p.y, DOF_NAV_W, p.h };
            win = part[0];
            if (guard) {
                part[1] = { DOF_NAV_X - DOF_NAV_ACT_SIDE, guard_top, DOF_NAV_W + 2 * DOF_NAV_ACT_SIDE, DOF_NAV_ACT_H };
                parts = 2;
                if (part[1].x < win.x) { win.w += win.x - part[1].x; win.x = part[1].x; }
                if (part[1].x + part[1].w > win.x + win.w) win.w = part[1].x + part[1].w - win.x;
                win.h = guard_top + DOF_NAV_ACT_H - win.y;
            }
        } else {
            win = { (lw - 480) / 2, 68, 480, 22 };
        }
        if (g_dof_rt.ui_mode != want_mode) force_repaint = true;
        g_dof_rt.ui_mode = want_mode;
        g_dof_rt.ui_x = win.x; g_dof_rt.ui_y = win.y;
        const bool shaped = dof_nav_shape(ch, win, part, parts, want_mode == 1u ? view : FmView{});
        if (dof_place_child(ch, parent, win.x, win.y, win.w, win.h) || shaped) {
            InvalidateRect(parent, nullptr, FALSE);
            force_repaint = true;
        }
        if (!IsWindowVisible(ch)) { ShowWindow(ch, SW_SHOWNA); force_repaint = true; }
        if (force_repaint) { InvalidateRect(ch, nullptr, FALSE); UpdateWindow(ch); }     // rows can be clicked as soon as they are seen
    }

    // Director of Football screen (native content area) and the sidebar patch
    const bool dof_screen = hub_open && want_mode == 1u;
    const bool any_screen = dof_screen || (want_mode == 1u && eco_is_hub_open());
    if (dim) {
        static DofNavDim next;
        if (any_screen && view.px && dof_nav_dim_build(view, next)) {
            if (!g_dof_nav_dim_shown || memcmp(&next, &g_dof_nav_dim, sizeof(next)) != 0) {
                g_dof_nav_dim = next;
                dof_place_child(dim, parent, next.at.x, next.at.y, next.at.w, next.at.h);
                if (!g_dof_nav_dim_shown) ShowWindow(dim, SW_SHOWNA);
                g_dof_nav_dim_shown = true;
                InvalidateRect(dim, nullptr, FALSE);
            }
        } else if (g_dof_nav_dim_shown && (!any_screen || view.px)) {
            ShowWindow(dim, SW_HIDE);
            g_dof_nav_dim_shown = g_dof_nav_dim_hover = false;
            InvalidateRect(parent, nullptr, FALSE);
        }
    }
    if (hub) {
        if (dof_screen) {
            DofDockedLayout L = dof_compute_docked_layout_pure(lw, lh, false);
            if (dof_place_child(hub, parent, L.hub_x, L.hub_y, L.hub_w, L.hub_h)) force_repaint = true;
            if (!IsWindowVisible(hub)) { ShowWindow(hub, SW_SHOWNA); force_repaint = true; }
            if (force_repaint) { InvalidateRect(hub, nullptr, FALSE); UpdateWindow(hub); }
        } else if (IsWindowVisible(hub)) {
            ShowWindow(hub, SW_HIDE);
            g_dof_rt.hub_hover = false;
            g_dof_rt.last_toast[0] = '\0';
            InvalidateRect(parent, nullptr, FALSE);
        }
    }
}

static bool dof_handle_keydown(WPARAM vk) {
    bool ctrl  = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
    bool shift = (GetKeyState(VK_SHIFT)   & 0x8000) != 0;
    bool in_pitch = g_hd2d_pitch_visible.load(std::memory_order_acquire);

    // Ctrl+Shift+M: cycles career mode ONLY in Main Menu; strictly read-only status inside a loaded save!
    if (ctrl && shift && vk == 'M') {
        if (dof2_is_mode_switch_locked()) {
            bool ru = dof_is_ru_active();
            snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast),
                     ru ? "Роль в этой карьере: %s" : "Role in this career: %s",
                     ru ? dof2_mode_str_ru(g_dof_cfg.career_mode) : dof2_mode_str_en(g_dof_cfg.career_mode));
            g_dof_rt.last_toast_ms = GetTickCount();
            log_newgame_diag("SAVE_LOCK_HOTKEY_READONLY: mode=%s", g_dof_cfg.mode_str);
            dof_sync_standalone_ui(true);
            return true;
        }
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
            dof_note_hub_opened();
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

// True when the game has moved on to another screen, so the added one has to go. A native click made just before ours
// may still be on its way when an added screen opens: the screen it brings up becomes the one underneath, and the added
// screen stays, because it was asked for last.
static bool dof_hub_left_by_game(DWORD now, int32_t* scid, const void** scr) {
    const int32_t cur_scid = ir_get_active_scid();
    const void*   cur_scr  = dof_get_active_screen_ptr_safe();
    const bool changed = dof_should_autodismiss_on_screen_change_pure(true, *scid, *scr, cur_scid, cur_scr);
    const bool fresh   = !g_dof_rt.hub_checked || now - g_dof_rt.hub_opened_ms <= 700u;
    g_dof_rt.hub_checked = true;
    if (!changed || !fresh) return changed;
    *scid = cur_scid; *scr = cur_scr;
    return false;
}

static void dof_note_hub_opened() {
    g_dof_rt.hub_opened_ms = GetTickCount();
    g_dof_rt.hub_checked   = false;
}

static void dof_poll_ui_from_wndproc(bool force) {
    bool intro_vis = g_mbg_intro_active.load(std::memory_order_acquire);
    if (!intro_vis) {
        // Enforce Save-Scoped Lock on first entry into any loaded or newly created save!
        dof_finalize_save_entry_lock_if_needed();
    }
    bool any_save_hub = g_dof_cfg.active || eco_is_any_enabled();
    // In pure vanilla Manager save outside Main Menu: zero polling cost (hide once if still visible)!
    if (!any_save_hub && !intro_vis) {
        if (g_dof_rt.ui_mode != 0u) dof_sync_standalone_ui(false);
        return;
    }
    DWORD now = GetTickCount();
    const bool quiet = !force && hdb_is_processing_quiet_live(
        g_hd2d_pitch_visible.load(std::memory_order_acquire), intro_vis,
        g_disp_hwnd.load(std::memory_order_acquire));
    const DWORD poll_iv = quiet ? HDB_PROC_POLL_INTERVAL_MS : 160u;
    if (!force && (now - g_dof_rt.last_poll_ms) < poll_iv) {
        if (quiet) g_hdb_stats.ui_polls_throttled.fetch_add(1u, std::memory_order_relaxed);
        return;
    }
    g_dof_rt.last_poll_ms = now;
    if (g_dof_cfg.active && !intro_vis && !g_hd2d_pitch_visible.load(std::memory_order_acquire)) {
        // Docked UI Auto-Dismiss: if FM 2006 changed active screen (Continue / hotkey / navigation), auto-close Hub!
        if (g_dof_rt.hub_open.load(std::memory_order_acquire)) {
            if (dof_hub_left_by_game(now, &g_dof_rt.hub_opened_scid, &g_dof_rt.hub_opened_scr_ptr)) {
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
    g_dof_hub_d2d.release_all();
    HWND ch = g_dof_rt.ui_hwnd.exchange(nullptr, std::memory_order_acq_rel);
    if (ch && IsWindow(ch)) DestroyWindow(ch);
    if (g_dof_rt.hub_hwnd && IsWindow(g_dof_rt.hub_hwnd)) DestroyWindow(g_dof_rt.hub_hwnd);
    if (g_dof_rt.dim_hwnd && IsWindow(g_dof_rt.dim_hwnd)) DestroyWindow(g_dof_rt.dim_hwnd);
    g_dof_rt.hub_hwnd = g_dof_rt.dim_hwnd = nullptr;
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
    bool env_forced = false;
    if (GetEnvironmentVariableA("FM2006_DOF_MODE", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        snprintf(g_dof_cfg.mode_str, sizeof(g_dof_cfg.mode_str), "dof");
        env_forced = true;
    }
    if (GetEnvironmentVariableA("FM2006_OWNER_MODE", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        snprintf(g_dof_cfg.mode_str, sizeof(g_dof_cfg.mode_str), "owner");
        env_forced = true;
    }
    if (GetEnvironmentVariableA("FM2006_NO_DOF", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        snprintf(g_dof_cfg.mode_str, sizeof(g_dof_cfg.mode_str), "manager");
        env_forced = false;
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

    // Initialize Save-Scoped Lock baseline (Main Menu selection & optional automated harness override)
    memset(&g_dof2_lock, 0, sizeof(g_dof2_lock));
    g_dof2_lock.menu_cfg.career_mode  = g_dof_cfg.career_mode;
    g_dof2_lock.menu_cfg.club_profile = g_dof_cfg.club_profile;
    g_dof2_lock.active_cfg            = g_dof2_lock.menu_cfg;
    if (env_forced) {
        g_dof2_lock.has_env_test_override = true;
        g_dof2_lock.env_test_cfg          = g_dof2_lock.menu_cfg;
        g_dof2_lock.env_test_cfg.locked   = true;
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
