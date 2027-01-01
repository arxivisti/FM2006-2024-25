#pragma once
// ============================================================================
// Module 21 (DLL v42): Competition Participant Integrity, Stale Holders Guard,
// Safe Russian Nation Name Normalization & Global Competition Audit
// Target: Football Manager 2006 v6.0.2f72973 (fm2006_2024.exe)
//
// Fixes binary-verified bugs in fm2006_2024.exe with ZERO .dat modifications:
//   21A. Youth / Olympic International Team-Type Enforcement & Nation Dedup:
//        - INTER_U19_EURO_CHAMP (UID 150786) @ 0x00C2B772 passes ebx==0 (Senior!)
//          to COMP::fill_teams (0x00ACDEF0) instead of 0x0B (U-19), populating
//          Euro U-19 groups with senior national teams AND duplicating host nation
//          (e.g. Germany Senior + Germany U-19) because 0x00ACC7A4 deduplicates by
//          raw TEAM* pointer instead of owner NATION*.
//        - INTER_OLYMPICS (UID 1301387) @ 0x00C30899 has the identical ebx==0 bug
//          instead of 0x09 (U-23).
//        - INTER_U21_EURO_CHAMP_QUAL (0x00C2B296) / U-19 Qual (0x00C2B9A9) rely on
//          every UEFA nation having an allocated U-21 (0x0A) / U-19 (0x0B) team.
//        Hook on COMP::fill_teams (0x00ACDEF0) + startup/load pre-ensurer via
//        TEAM_CONTAINER::get_team (0x009DDEE0) / create_team (0x009DFB70).
//
//   21B. Global Stale Holders UI Suppression (German League Cup 109135 & others):
//        - CLIENT_COMP::populate_from_comp @ 0x0069848A unconditionally copies
//          [comp+0x1C]->winner ([+0x24]) without checking [comp+0x1C]->year ([+0x20]).
//        - Abolished/historical competitions (DFB-Ligapokal 109135 last played 2007,
//          Coupe de la Ligue 1301408 last 2020, Confederations Cup 131306 last 2017,
//          Austrian/Danish Super Cups 2004, etc.) therefore display "Holders - ..." /
//          "Победитель прошлого сезона - Bayern München" 17+ years later!
//        Hook @ 0x0069848A..0x006984A7 hides stale Holders subtitle while keeping
//        History - Past Winners 100% intact and automatically showing any fresh 2024+
//        winner once a new season completes.
//
//   21C. Collision-Free Russian Nation Name Normalization (NATION DB only):
//        - FM 2006's LNC parser lacks a NATION-specific prefix; bare NAME_CHANGE
//          collides with CITY/COMP/STADIUM/TEAM sharing UIDs 784 and 47.
//        - Safe exact-match in-memory update ONLY on g_nation_db (0x014EAA4C):
//          784 "Голландия" -> "Нидерланды", 47 "Свазиленд" -> "Эсватини".
//
//   21D. Comprehensive [COMP_INTEGRITY_AUDIT] output to season_audit.log &
//        crash_newgame.log covering U-19/U-21/Olympics/U-20, German League Cup
//        & all stale-history competitions, plus active v42 LNC renames count.
//
// All memory accesses & engine calls are wrapped in run_guarded_call (VEH) and
// controlled via [CompAudit] flags in fm2006_speedup.ini.
// ============================================================================

static constexpr uintptr_t VA_COMP_FILL_TEAMS        = 0x00ACDEF0u; // __thiscall void(COMP*, TeamVec*, s16 target, s32 ttype) ret 0xC
static constexpr uintptr_t VA_TC_GET_TEAM            = 0x009DDEE0u; // __thiscall void*(TEAM_CONTAINER*, s32 ttype) ret 4
static constexpr uintptr_t VA_TC_CREATE_TEAM         = 0x009DFB70u; // __thiscall u8(TEAM_CONTAINER*, s32 ttype, u8 flg) ret 8
static constexpr uintptr_t VA_CLIENT_COMP_HOLDERS_VA = 0x0069848Au; // 29B block inside CLIENT_COMP::populate_from_comp
static constexpr uintptr_t VA_CLIENT_COMP_HOLDERS_RT = 0x006984A7u; // resume address after holders assignment
static constexpr uintptr_t VA_FM_STR_ASSIGN          = 0x00C4FFA0u; // __thiscall void*(FM_STRING* dst, const FM_STRING* src) ret 4
static constexpr uintptr_t VA_DB_ON_NAME_CHANGED     = 0x009E2580u; // __thiscall void(DATABASE*, void* rec) ret 4
static constexpr uintptr_t VA_DATABASE_INST          = 0x014EAA20u;
static constexpr uintptr_t VA_DB_MUST_KEEP_PERSON    = 0x009E5A90u; // 8B: 83 EC 18 56 8B 74 24 20 (__thiscall u8(db*, person*) ret 4)
static constexpr uintptr_t VA_PERSON_GET_NT_TEAM_THK = 0x00A46F00u; // PERSON vt[+0xE0]: get_nt_team() -> TEAM*
static constexpr uintptr_t VA_PERSON_GET_NT_JOB_THK  = 0x00A46F10u; // PERSON vt[+0xE4]: get_nt_job()  -> uint8_t
static constexpr uintptr_t VA_NT_SMALL_POOL_FILTER   = 0x00B1A360u; // 5B: 57 8B 7C 24 0C (__thiscall u8(nt_mgr*, player*, nat*) ret 8)
static constexpr uintptr_t VA_NT_MGR_INIT_SQUADS     = 0x00B21B50u; // 6B: 55 8B EC 83 E4 F8 (__thiscall void(nt_mgr*))
static constexpr uintptr_t VA_CUP_STAGE_BUILD_ROUNDS = 0x00B41AF0u; // 7B: 6A FF 68 48 ED DE 00 (__thiscall void(CUP_STAGE*))
static constexpr uintptr_t VA_CUP_STAGE_DO_DRAW      = 0x00B49C10u; // 6B: 64 A1 00 00 00 00 (__thiscall void(CUP_STAGE*, round*) ret 4)
static constexpr uintptr_t VA_CUP_STAGE_COLLECT_TEAMS= 0x00B3E6E0u; // 6B: 83 EC 10 53 55 56 (__thiscall u16(CUP_STAGE*, sel*, out*) ret 8)
static constexpr uintptr_t VA_MATCH_INFO_GET_TEAM_A  = 0x00B3BCE0u; // 6B: 8A 44 24 04 3C 02 (__thiscall void*(MATCH_INFO*, u8 side, stage*) ret 8)
static constexpr uintptr_t VA_MATCH_INFO_GET_TEAM_B  = 0x00B3BDB0u; // 6B: 8A 44 24 04 3C 02 (__thiscall void*(MATCH_INFO*, u8 side, stage*) ret 8)
static constexpr uintptr_t VA_COMP_GAME_NEW          = 0x00C4E070u; // __cdecl void*(size_t)
static constexpr uintptr_t VA_COMP_GAME_DELETE       = 0x00D7E088u; // __cdecl void(void*)
static constexpr uintptr_t VA_COMP_CLUB_DB_PTR       = 0x014EAA30u; // DB_TABLE<CLUB*>*
static constexpr uintptr_t VA_COMP_GAME_DATE_NOW     = 0x014EAB34u; // SI_DATE* current date
static constexpr uintptr_t VA_COMP_DATE_IS_LATER     = 0x00451F80u; // __thiscall u8(DATE* now, DATE* target) ret 4
static constexpr uintptr_t VA_COMP_NOOP_VT1CC        = 0x00CC10D0u; // default ACTUAL_COMP vt[0x1CC] (ret 8)

static constexpr int32_t FM_TEAM_TYPE_SENIOR = 0;
static constexpr int32_t FM_TEAM_TYPE_U23    = 9;
static constexpr int32_t FM_TEAM_TYPE_U21    = 10;
static constexpr int32_t FM_TEAM_TYPE_U19    = 11;
static constexpr int32_t FM_TEAM_TYPE_U20    = 18;

// Authoritative 55 UEFA Nation UIDs (includes MNE 68002127, KOS 68002128, GIB 68002129)
static constexpr int COMP_UEFA55_COUNT = 55;
static const int32_t kCompUefa55NatUids[COMP_UEFA55_COUNT] = {
    119, 752, 753, 754, 755, 756, 757, 758, 759, 760,
    761, 762, 763, 764, 765, 766, 767, 768, 769, 770,
    771, 772, 773, 774, 775, 776, 777, 778, 779, 780,
    781, 782, 783, 784, 785, 786, 787, 788, 789, 790,
    791, 792, 793, 794, 795, 796, 797, 798, 799, 800,
    801, 802, 68002127, 68002128, 68002129
};

static inline int comp_uefa55_nat_index_pure(int32_t nat_uid) {
    for (int i = 0; i < COMP_UEFA55_COUNT; ++i) {
        if (kCompUefa55NatUids[i] == nat_uid) return i;
    }
    return -1;
}

static inline bool comp_is_uefa55_nation_uid_pure(int32_t nat_uid) {
    return comp_uefa55_nat_index_pure(nat_uid) >= 0;
}

// Pure unit-testable UEFA-55 Senior + Youth (U-21 / U-19 / U-23) Small-DB retention policy:
// Prevents DATABASE::load_people (0x009E1870 nation_rep<5250 -> quota=0 on Small DB) from
// starving unplayable UEFA nations (MNE, KOS, GIB, SMR, AND, LIE, FRO, MLT, MDA, etc.) and
// their U-21/U-19 youth squads. Returns bucket: 0=no, 1=senior, 2=u21, 3=u19.
static inline uint8_t comp_should_keep_uefa55_player_pure(
    bool is_uefa55, bool is_playable_nat, int16_t nat_rep,
    uint8_t age, int16_t ca, int16_t pa,
    uint16_t kept_sen, uint16_t kept_u21, uint16_t kept_u19) {
    if (!is_uefa55 || is_playable_nat) return 0u;
    if (age < 15u || age > 39u) return 0u;

    if (nat_rep < 2500) {
        // Micro-nations (GIB, SMR, AND, LIE, MLT, FRO, MDA, etc.)
        if (age <= 18u) {
            if (kept_u19 < 35u && (ca >= 20 || pa >= 60 || pa <= -5 || kept_u19 < 25u)) return 3u;
        } else if (age <= 21u) {
            if (kept_u21 < 40u && (ca >= 30 || pa >= 70 || pa <= -5 || kept_u21 < 25u)) return 2u;
        } else {
            if (kept_sen < 65u && (ca >= 40 || (ca >= 1 && kept_sen < 28u))) return 1u;
        }
    } else if (nat_rep < 5800) {
        // Mid-tier unplayable UEFA nations (MNE 4550, KOS 3700, BIH 4700, MKD, ALB, BLR, BUL, ISL, etc.)
        if (age <= 18u) {
            if (kept_u19 < 35u && (ca >= 50 || pa >= 85 || pa <= -6 || (ca >= 35 && kept_u19 < 25u))) return 3u;
        } else if (age <= 21u) {
            if (kept_u21 < 40u && (ca >= 65 || pa >= 95 || pa <= -6 || (ca >= 50 && kept_u21 < 25u))) return 2u;
        } else {
            if (kept_sen < 65u && (ca >= 85 || (ca >= 65 && kept_sen < 35u))) return 1u;
        }
    } else {
        // Top unplayable UEFA nations when not selected as playable (preserves senior + U-21/U-19 stars)
        if (age <= 18u) {
            if (kept_u19 < 35u && (ca >= 70 || pa >= 110 || pa <= -7)) return 3u;
        } else if (age <= 21u) {
            if (kept_u21 < 40u && (ca >= 90 || pa >= 120 || pa <= -7)) return 2u;
        } else {
            if (kept_sen < 60u && ca >= 115) return 1u;
        }
    }
    return 0u;
}

// Pure policy for 0x00B1A360 (small_nation_pool_filter): bypass restrictive rep/CA gate for all 55 UEFA nations
// so Senior, U-21, U-19, and U-23 pools in [NATION + 0x1C0] NEVER drop real loaded players when count < 100.
static inline bool comp_small_nt_pool_filter_allow_pure(int32_t nat_uid, int32_t cont_uid) {
    return (cont_uid == 3 || comp_is_uefa55_nation_uid_pure(nat_uid));
}

// Pure detector for legacy ARGB color corruption on TEAM_NAT+0x4C/+0x50 (SRB/MNE/KOS/GIB):
// Healthy TEAM_NAT has +0x4C == 0x3FF00000 (high word of double 1.0) and +0x50 == 0x00000000.
// Earlier Balkan board-color writes put 0xFFRRGGBB into +0x4C/+0x50, setting bit 0 of +0x52
// (0xAF/0xA5/0x19) and blocking AI squad selection & pre-match call-ups (0x00B21C18 / 0x00B1AAFA).
static inline bool comp_is_corrupted_team_nat_colors_pure(uint32_t dw4c, uint32_t dw50) {
    if (dw50 == 0xFFAF1423u || dw50 == 0xFFA5141Eu ||
        dw50 == 0xFF194191u || dw50 == 0xFFB40F19u) {
        return true;
    }
    if ((dw4c & 0xFF000000u) == 0xFF000000u && (dw50 & 0xFF000000u) == 0xFF000000u) {
        return true;
    }
    return false;
}

// Pure policy for Day-1 post-NT_MGR::init squad backfill:
// Fixes partial/skipped Day-1 squads (e.g. Netherlands sq=2 when 0x00B1B1D0 sees 2 pre-flagged
// players with bit 0x800 and skips select_squad, or any youth team left at 0 with pool > 0).
static inline bool comp_needs_day1_squad_backfill_pure(int32_t team_type, int squad_cnt, int pool_cnt) {
    if (pool_cnt <= 0) return false;
    if (team_type == FM_TEAM_TYPE_SENIOR) {
        return (squad_cnt < 18 && pool_cnt >= 18) || (squad_cnt == 0);
    }
    if (team_type == FM_TEAM_TYPE_U21 || team_type == FM_TEAM_TYPE_U19) {
        return (squad_cnt == 0);
    }
    return false;
}

struct CompAuditConfig {
    bool enabled              = true;
    bool fix_youth_comp_teams = true;
    bool fix_stale_holders    = true;
    bool fix_nation_ru_names  = true;
    bool keep_nt_staff        = true; // v0.2.0-beta.3: prevent DB pruning of active national team staff (0x009E5A90)!
    bool comp_audit_log       = true;
};

static CompAuditConfig g_comp_cfg{};
static bool g_comp_hooks_installed   = false;
static bool g_comp_fill_hook_ok      = false;
static bool g_comp_holders_hook_ok   = false;
static bool g_comp_nt_staff_hook_ok  = false;
static bool g_comp_nt_pool_hook_ok   = false;
static bool g_comp_nt_init_hook_ok   = false;
static bool g_comp_cup_build_hook_ok   = false;
static bool g_comp_cup_draw_hook_ok    = false;
static bool g_comp_cup_collect_hook_ok = false;
static bool g_comp_mi_get_a_hook_ok    = false;
static bool g_comp_mi_get_b_hook_ok    = false;

// Live-engine diagnostic audit (strictly gated by FM2006_AUDIT_UEFA55_NT=1; 0 overhead when unset)
static bool g_audit_uefa55_nt_env = false;
static void (*g_comp_audit_nl_md1_cb)(FILE* f) = nullptr;

struct Uefa55AuditCounters {
    uint32_t keep_calls;
    uint32_t keep_orig1;
    uint32_t keep_veh_faults;
    uint32_t keep_staff_kept;
    uint32_t keep_no_pd;
    uint32_t keep_no_nat;
    uint32_t keep_playable_skip;
    uint32_t keep_not_uefa55;
    uint32_t keep_pd_vt_bad;
    uint32_t keep_policy_0;
    uint32_t keep_kept_sen;
    uint32_t keep_kept_u21;
    uint32_t keep_kept_u19;
    uint32_t pool_filter_calls;
    uint32_t pool_filter_bypasses;
    uint32_t nt_init_calls;
    uint32_t select_squad_calls;
    uint32_t day1_dumped;
    uint32_t sep02_dumped;
    uint32_t sep05_dumped;
};
static Uefa55AuditCounters g_u55_audit{};

// Early DB-ready branding callback wired by Module 46 (uefa_nations_league_mod.h)
static void (*g_comp_db_ready_nl_branding_cb)(const char* trigger) = nullptr;

// Per-nation Small-DB retention counters (reset on each DB load / New Game)
static uint16_t g_uefa55_kept_sen[COMP_UEFA55_COUNT] = {};
static uint16_t g_uefa55_kept_u21[COMP_UEFA55_COUNT] = {};
static uint16_t g_uefa55_kept_u19[COMP_UEFA55_COUNT] = {};

static inline void comp_reset_uefa55_retention_counters() {
    memset(g_uefa55_kept_sen, 0, sizeof(g_uefa55_kept_sen));
    memset(g_uefa55_kept_u21, 0, sizeof(g_uefa55_kept_u21));
    memset(g_uefa55_kept_u19, 0, sizeof(g_uefa55_kept_u19));
}

struct CompSuppressedHolderRec {
    uint32_t comp_uid;
    uint16_t hist_year;
    uint16_t cur_year;
    uint16_t max_gap;
    char     name[64];
};

struct CompIntegrityStats {
    uint32_t youth_fill_calls;
    uint32_t youth_type_overrides;
    uint32_t youth_senior_replaced;
    uint32_t youth_nat_dups_removed;
    uint32_t youth_nulls_removed;
    uint32_t youth_teams_created;
    uint32_t youth_fill_backfilled;
    uint32_t uefa_nations_checked;
    uint32_t uefa_u19_ready;
    uint32_t uefa_u21_ready;
    uint32_t uefa_u23_ready;
    uint32_t conmebol_u20_ready;
    uint32_t stale_holders_suppressed_calls;
    uint32_t nation_ru_renames_applied;
    uint32_t lnc_v42_entries_found;
    uint32_t nt_staff_kept_count;
    uint32_t nt_staff_job_none_cleared;
    uint32_t nt_staff_ghosts_scrubbed;
    uint32_t nt_staff_scout_removes_fixed;
    uint32_t uefa55_players_kept_sen;
    uint32_t uefa55_players_kept_u21;
    uint32_t uefa55_players_kept_u19;
    uint32_t uefa55_pool_filter_bypasses;
    uint32_t uefa55_nt_flags_repaired;
    uint32_t uefa55_nt_stadiums_repaired;
    uint32_t cup_underflow_prepend_fixes;
    uint32_t cup_underflow_append_rescues;
    uint32_t cup_underflow_teams_added;
    uint32_t cup_slot_oob_guards;
    uint32_t cup_collect_null_guards;
    uint32_t suppressed_unique_cnt;
    CompSuppressedHolderRec suppressed_list[48];
};

static CompIntegrityStats g_comp_stats{};

static constexpr uintptr_t VA_RETIRED_PERSON_VTBL = 0x010E2774u; // RETIRED_PERSON primary vtable (verified @ 0x00A96759)
static constexpr uintptr_t VA_NATION_REMOVE_STAFF = 0x00A4AC70u; // NATION::remove_staff (6B: 51 53 8B 5C 24 14)

static void (*g_comp_db_ready_mf_heal_cb)(const char* trigger) = nullptr;

// Pure unit-testable detector: active non-player holding a national team role MUST count as employed
// during post-load zombie veteran retirement (prevents retiring active NT staff like Josef Schmitt into ghosts!).
static inline bool comp_non_player_is_employed_pure(bool has_club_or_contract, bool has_nt_team) {
    return (has_club_or_contract || has_nt_team);
}

// Pure unit-testable National Team Staff retention policy (v0.2.0-beta.3):
// Any PERSON holding an active national-team role (nt_team != nullptr && nt_job > 0)
// MUST be kept during DATABASE::load_people_block1 so non-playable national teams
// (e.g. Croatia's Dino Ziska / Nikola Jerkan with nt_job=14) never get pruned into
// unclickable stub rows showing Job='-' & Nat='-'!
static inline bool comp_should_keep_nt_staff_pure(const void* nt_team, uint8_t nt_job) {
    return (nt_team != nullptr && nt_job > 0u);
}

// Pure detector for residual role-less National Team staff entries (nt_team != nullptr && nt_job == 0):
// e.g. stock FM06 2005/06 DB carries 34 staff with a stale nt_team ref but nt_job == JOB_NONE (0),
// rendering blank '-' job rows on national team staff screens.
static inline bool comp_is_roleless_nt_staff_pure(const void* nt_team, uint8_t nt_job) {
    return (nt_team != nullptr && nt_job == 0u);
}

// Pure detector for a ghost/blank row inside a TEAM_NAT staff slot (manager +0x70, physios +0x74, staff +0x90):
// catches RETIRED_PERSON ghosts (from pre-v0.7.5 saves or FM06's missing JOB_SCOUT=14 removal in 0x00A4AC70),
// missing nationality stubs, JOB_NONE (0), or stale pointers detached from expected_nt_team.
static inline bool comp_nt_staff_slot_is_ghost_pure(bool is_retired_vtable,
                                                    const void* person_nat,
                                                    const void* person_nt_team,
                                                    const void* expected_nt_team,
                                                    uint8_t person_nt_job) {
    if (is_retired_vtable) return true;
    if (person_nat == nullptr) return true;
    if (person_nt_team == nullptr || person_nt_team != expected_nt_team) return true;
    if (person_nt_job == 0u) return true;
    return false;
}

// Stock FM 2006 NATION::remove_staff (0x00A4AC70) omits FM06_JOB_SCOUT (14 / 0x0E) from all
// job predicates (0x00A24260 / 0x00A24320 / 0x00A24300 / 0x00A24390), leaving retired NT scouts
// inside TEAM_NAT+0x90 as RETIRED_PERSON ghosts!
static inline bool comp_nation_remove_staff_misses_job_pure(uint8_t job) {
    return ((job & 0xFEu) == 0x0Eu);
}

// Safely resolve a TEAM_NAT staff vector element (NON_PLAYER* or direct PERSON*/RETIRED_PERSON*) to PERSON*.
// Mirrors binary-verified vbtable thunk at 0x00A4ACF0..0x00A4ACF6 / 0x00A4AD65..0x00A4AD6D.
static inline void* comp_resolve_team_staff_person(void* elem) {
    if (!is_plausible_ptr(elem)) return nullptr;
    uintptr_t vt0 = *reinterpret_cast<const uintptr_t*>(elem);
    if (vt0 == VA_RETIRED_PERSON_VTBL) return elem;
    const uint8_t* eb = reinterpret_cast<const uint8_t*>(elem);
    const int32_t* vbptr = *reinterpret_cast<const int32_t* const*>(eb + 4);
    if (is_plausible_ptr(vbptr)) {
        int32_t delta = vbptr[1];
        if (delta >= -0x200 && delta <= 0x400) {
            void* cand = const_cast<uint8_t*>(eb + 4 + delta);
            if (is_plausible_ptr(cand)) {
                uintptr_t cvt = *reinterpret_cast<const uintptr_t*>(cand);
                if (cvt >= 0x01080000u && cvt <= 0x01180000u) return cand;
            }
        }
    }
    if (vt0 >= 0x01080000u && vt0 <= 0x01180000u) return elem;
    return nullptr;
}

static inline bool comp_is_team_nat_staff_ghost_live(void* elem, void* expected_nt_team) {
    void* p = comp_resolve_team_staff_person(elem);
    if (!is_plausible_ptr(p)) return true;
    uintptr_t vt_va = *reinterpret_cast<const uintptr_t*>(p);
    if (vt_va == VA_RETIRED_PERSON_VTBL) return true;
    void** vt = reinterpret_cast<void**>(vt_va);
    if (!is_plausible_ptr(vt)) return true;
    uintptr_t f_nat = reinterpret_cast<uintptr_t>(vt[0xB0 / 4]);
    uintptr_t f_tm  = reinterpret_cast<uintptr_t>(vt[0xE0 / 4]);
    uintptr_t f_job = reinterpret_cast<uintptr_t>(vt[0xE4 / 4]);
    if (f_nat < 0x00401000u || f_nat > 0x01000000u ||
        f_tm  < 0x00401000u || f_tm  > 0x01000000u ||
        f_job < 0x00401000u || f_job > 0x01000000u) {
        return true;
    }
    using GetPtrFn = void*   (__thiscall*)(void*);
    using GetU8Fn  = uint8_t (__thiscall*)(void*);
    void*   p_nat  = reinterpret_cast<GetPtrFn>(f_nat)(p);
    void*   nt_tm  = reinterpret_cast<GetPtrFn>(f_tm)(p);
    uint8_t nt_job = reinterpret_cast<GetU8Fn>(f_job)(p);
    return comp_nt_staff_slot_is_ghost_pure(false, p_nat, nt_tm, expected_nt_team, nt_job);
}

// Runtime sanitizer invoked on DB ready / save load:
//   Pass 1 (PERSON_DB): clears stale PERSON+0x64 nt_team pointer whenever nt_job == 0 (JOB_NONE).
//   Pass 2 (TEAM_DB):   scrubs ALL TEAM_NAT manager (+0x70), physios (+0x74), and staff (+0x90)
//                       slots holding RETIRED_PERSON / missing-nat / JOB_NONE / detached ghosts
//                       (instantly heals both fresh saves and existing pre-v0.7.5 saves to 0!).
// One record of the person table: the PERSON base whose national-team link (+0x64) has to be cleared, or nullptr.
static inline uint8_t* comp_roleless_staff_base(void* p) {
    using GetPtrFn = void*   (__thiscall*)(void*);
    using GetU8Fn  = uint8_t (__thiscall*)(void*);
    void** vt = *reinterpret_cast<void***>(p);
    if (!is_plausible_ptr(vt)) return nullptr;
    uintptr_t f_tm  = reinterpret_cast<uintptr_t>(vt[0xE0 / 4]);
    uintptr_t f_job = reinterpret_cast<uintptr_t>(vt[0xE4 / 4]);
    if (f_tm < 0x00401000u || f_tm > 0x01000000u || f_job < 0x00401000u || f_job > 0x01000000u) return nullptr;
    void*   nt_tm  = reinterpret_cast<GetPtrFn>(f_tm)(p);
    uint8_t nt_job = reinterpret_cast<GetU8Fn>(f_job)(p);
    if (!comp_is_roleless_nt_staff_pure(nt_tm, nt_job)) return nullptr;
    // Double-verify exact PERSON base offset before clearing (mirrors 0x00A46F00 thunk + 0x00A025E0!)
    int32_t adj = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(p) - 4);
    if (adj < -0x400 || adj > 0x400) return nullptr;
    uint8_t* base = reinterpret_cast<uint8_t*>(p) - adj;
    return (*reinterpret_cast<void**>(base + 0x64) == nt_tm && base[0x68] == 0u) ? base : nullptr;
}

// A virtual player has no record of his own: both questions above generate him from his seed first, and what comes back
// belongs to the generator's slot, never to a PERSON that could be cleared. A database holds some 56,000 of them, that
// is 0.7 s per clean-up, and while the U21 group stage is prepared the clean-up runs more than a hundred times in a row:
// the game stood still for 84 s. [Speedup] season_staff_scan=1 leaves them out.
static constexpr uintptr_t VA_COMP_VT_VIRTUAL_PL_PERS = 0x010F7524u; // VIRTUAL_PLAYER::PERSON

static inline bool comp_is_virtual_player(const void* p) {
    return *reinterpret_cast<const uintptr_t*>(p) == VA_COMP_VT_VIRTUAL_PL_PERS;
}

// Finds the records to clear without touching them (compare mode). Returns how many there are.
static uint32_t comp_list_roleless_staff(StepArray* parr, bool with_virtual, uint8_t** out, uint32_t cap, uint32_t* virtuals) {
    uint32_t n = 0u;
    for (int32_t rid = 0; rid < parr->count; ++rid) {
        void* p = get_array_elem(parr, rid);
        if (!is_plausible_ptr(p)) continue;
        if (comp_is_virtual_player(p)) {
            ++*virtuals;
            if (!with_virtual) continue;
        }
        uint8_t* base = comp_roleless_staff_base(p);
        if (!base) continue;
        if (n < cap) out[n] = base;
        ++n;
    }
    return n;
}

// Compare mode: both scans, then the records of the full one are cleared. Returns false if there were too many to list.
static bool comp_compare_staff_scan(StepArray* parr, uint32_t* cleaned) {
    static uint8_t* lists[2][4096];
    uint32_t n[2] = {}, virtuals[2] = {}, ms[2] = {};
    for (int k = 0; k < 2; ++k) { // the short scan first: it must not profit from what the long one generated
        const uint32_t t = GetTickCount();
        n[k]  = comp_list_roleless_staff(parr, k == 1, lists[k], 4096u, &virtuals[k]);
        ms[k] = GetTickCount() - t;
    }
    const bool same = n[0] == n[1] && n[0] <= 4096u && memcmp(lists[0], lists[1], n[0] * sizeof(uint8_t*)) == 0;
    season_compare(g_season_cmp_staff, same);
    log_newgame_diag("SEASON_COMPARE staff_scan: people=%d virtual=%u | all: %u records to clear, %u ms | without virtual: %u records, %u ms | %s",
                     parr->count, virtuals[1], n[1], ms[1], n[0], ms[0], same ? "same records" : "DIFFERENT");
    if (n[1] > 4096u) return false;
    for (uint32_t i = 0; i < n[1]; ++i) *reinterpret_cast<void**>(lists[1][i] + 0x64) = nullptr;
    *cleaned = n[1];
    return true;
}

static void __cdecl comp_sanitize_roleless_nt_staff_inner(void* /*unused*/) {
    uint8_t* db_base = reinterpret_cast<uint8_t*>(VA_DATABASE_INST);
    DbTable* pers_db = *reinterpret_cast<DbTable**>(db_base + 0x34);
    uint32_t cleaned_job_none = 0u;
    if (is_plausible_ptr(pers_db) && is_plausible_ptr(pers_db->arr) && is_plausible_ptr(pers_db->arr->data)) {
        StepArray* parr = pers_db->arr;
        int32_t p_cnt = parr->count;
        if (p_cnt > 0 && p_cnt <= 2000000) {
            const bool done = g_season_cfg.staff_scan == 2 && comp_compare_staff_scan(parr, &cleaned_job_none);
            for (int32_t rid = 0; rid < p_cnt && !done; ++rid) {
                void* p = get_array_elem(parr, rid);
                if (!is_plausible_ptr(p)) continue;
                if (g_season_cfg.staff_scan == 1 && comp_is_virtual_player(p)) continue;
                uint8_t* base = comp_roleless_staff_base(p);
                if (base) {
                    *reinterpret_cast<void**>(base + 0x64) = nullptr;
                    ++cleaned_job_none;
                }
            }
        }
    }

    // Pass 2: Scrub ALL TEAM_NAT (+0x70 manager, +0x74 physios, +0x90 staff) for RETIRED_PERSON / JOB_NONE ghosts!
    uint32_t scrubbed_ghosts = 0u;
    uint32_t remaining_blank = 0u;
    DbTable* team_db = *reinterpret_cast<DbTable**>(0x014EAA84u);
    if (is_plausible_ptr(team_db) && is_plausible_ptr(team_db->arr) && is_plausible_ptr(team_db->arr->data)) {
        StepArray* tarr = team_db->arr;
        int32_t t_cnt = tarr->count;
        using VecAtFn  = void* (__thiscall*)(void* vec, int32_t idx);
        using VecRemFn = void  (__thiscall*)(void* vec, int32_t idx, uint32_t cnt, uint32_t free_flag);
        auto scrub_vec = [&](uint8_t* tb, size_t vec_off, size_t cnt_off) {
            int8_t cnt = static_cast<int8_t>(tb[cnt_off]);
            if (cnt <= 0 || cnt > 120) return;
            void*  vec = tb + vec_off;
            void** vvt = *reinterpret_cast<void***>(vec);
            if (!is_plausible_ptr(vvt)) return;
            auto vat  = reinterpret_cast<VecAtFn>(vvt[0x28 / 4]);
            auto vrem = reinterpret_cast<VecRemFn>(vvt[0x0C / 4]);
            for (int32_t i = static_cast<int32_t>(cnt) - 1; i >= 0; --i) {
                void* elem = vat(vec, i);
                if (comp_is_team_nat_staff_ghost_live(elem, tb)) {
                    vrem(vec, i, 1u, 0u);
                    ++scrubbed_ghosts;
                }
            }
            int8_t after_cnt = static_cast<int8_t>(tb[cnt_off]);
            for (int32_t i = 0; i < static_cast<int32_t>(after_cnt) && i < 120; ++i) {
                if (comp_is_team_nat_staff_ghost_live(vat(vec, i), tb)) ++remaining_blank;
            }
        };
        for (int32_t tid = 0; tid < t_cnt && t_cnt <= 200000; ++tid) {
            void* tm = get_array_elem(tarr, tid);
            if (!is_plausible_ptr(tm)) continue;
            uint8_t* tb = reinterpret_cast<uint8_t*>(tm);
            if (tb[0x40] != 1u) continue; // TEAM_NAT only!
            void** pmgr = reinterpret_cast<void**>(tb + 0x70);
            if (*pmgr != nullptr && comp_is_team_nat_staff_ghost_live(*pmgr, tb)) {
                *pmgr = nullptr;
                ++scrubbed_ghosts;
            }
            scrub_vec(tb, 0x74u, 0x7Cu); // physios
            scrub_vec(tb, 0x90u, 0x98u); // staff (coaches/scouts)
        }
    }

    g_comp_stats.nt_staff_job_none_cleared += cleaned_job_none;
    g_comp_stats.nt_staff_ghosts_scrubbed  += scrubbed_ghosts;
    if (cleaned_job_none > 0u || scrubbed_ghosts > 0u || remaining_blank > 0u) {
        log_newgame_diag("COMP_NT_STAFF_SANITIZE: job_none_cleared=%u team_nat_ghosts_scrubbed=%u remaining_blank=%u",
                         cleaned_job_none, scrubbed_ghosts, remaining_blank);
    }
}

// Post-hook on NATION::remove_staff (0x00A4AC70): stock FM06 omits JOB_SCOUT (14 / 0x0E) when
// detaching retiring/resigning national staff from TEAM_NAT+0x90 (staff) & +0x74 (physios).
using NationRemoveStaffFn = uint8_t (__thiscall*)(void* nat, void* person, uint32_t job, void* nt_team, uint32_t f1, uint32_t f2);
static NationRemoveStaffFn g_orig_nation_remove_staff = nullptr;
static bool                g_comp_nt_remove_hook_ok   = false;

struct NtRemoveSweepCtx {
    void*   person;
    void*   nt_team;
    uint8_t job;
};

static void __cdecl comp_nation_remove_staff_sweep_inner(void* raw) {
    auto* c = reinterpret_cast<NtRemoveSweepCtx*>(raw);
    if (!is_plausible_ptr(c->person) || !is_plausible_ptr(c->nt_team)) return;
    uint8_t* tb = reinterpret_cast<uint8_t*>(c->nt_team);
    if (tb[0x40] != 1u) return;
    int32_t p_uid = call_get_uid(c->person);
    if (p_uid <= 0) return;

    using VecAtFn  = void* (__thiscall*)(void* vec, int32_t idx);
    using VecRemFn = void  (__thiscall*)(void* vec, int32_t idx, uint32_t cnt, uint32_t free_flag);
    uint32_t extra_removed = 0u;

    void** pmgr = reinterpret_cast<void**>(tb + 0x70);
    if (is_plausible_ptr(*pmgr)) {
        void* mp = comp_resolve_team_staff_person(*pmgr);
        if (is_plausible_ptr(mp) && call_get_uid(mp) == p_uid) {
            *pmgr = nullptr;
            ++extra_removed;
        }
    }
    auto sweep_vec = [&](size_t vec_off, size_t cnt_off) {
        int8_t cnt = static_cast<int8_t>(tb[cnt_off]);
        if (cnt <= 0 || cnt > 120) return;
        void*  vec = tb + vec_off;
        void** vvt = *reinterpret_cast<void***>(vec);
        if (!is_plausible_ptr(vvt)) return;
        auto vat  = reinterpret_cast<VecAtFn>(vvt[0x28 / 4]);
        auto vrem = reinterpret_cast<VecRemFn>(vvt[0x0C / 4]);
        for (int32_t i = static_cast<int32_t>(cnt) - 1; i >= 0; --i) {
            void* p = comp_resolve_team_staff_person(vat(vec, i));
            if (is_plausible_ptr(p) && call_get_uid(p) == p_uid) {
                vrem(vec, i, 1u, 0u);
                ++extra_removed;
            }
        }
    };
    sweep_vec(0x90u, 0x98u); // staff (catches JOB_SCOUT=14 omitted by stock 0x00A4AC70!)
    sweep_vec(0x74u, 0x7Cu); // physios
    if (extra_removed > 0u) {
        g_comp_stats.nt_staff_scout_removes_fixed += extra_removed;
    }
}

static uint8_t __fastcall hook_nation_remove_staff(void* nat, void* /*edx*/,
                                                   void* person, uint32_t job, void* nt_team,
                                                   uint32_t f1, uint32_t f2) {
    void* eff_nt_team = nt_team;
    if (!is_plausible_ptr(eff_nt_team) && is_plausible_ptr(person)) {
        void** vt = *reinterpret_cast<void***>(person);
        if (is_plausible_ptr(vt)) {
            uintptr_t f_tm = reinterpret_cast<uintptr_t>(vt[0xE0 / 4]);
            if (f_tm >= 0x00401000u && f_tm <= 0x01000000u) {
                eff_nt_team = reinterpret_cast<void* (__thiscall*)(void*)>(f_tm)(person);
            }
        }
    }
    uint8_t ret = g_orig_nation_remove_staff ? g_orig_nation_remove_staff(nat, person, job, nt_team, f1, f2) : 0u;
    if (is_plausible_ptr(person) && is_plausible_ptr(eff_nt_team)) {
        NtRemoveSweepCtx ctx{ person, eff_nt_team, static_cast<uint8_t>(job & 0xFFu) };
        run_guarded_call(&comp_nation_remove_staff_sweep_inner, &ctx);
    }
    return ret;
}

using DbMustKeepPersonFn = uint8_t (__thiscall*)(void* db, void* person);
static DbMustKeepPersonFn g_orig_db_must_keep_person = nullptr;

struct NtStaffKeepCtx {
    void*   person;
    uint8_t keep;
    uint8_t uefa_bucket; // 0=none, 1=sen, 2=u21, 3=u19
};

static void __cdecl comp_nt_staff_must_keep_inner(void* raw) {
    auto* c = reinterpret_cast<NtStaffKeepCtx*>(raw);
    c->keep = 0u;
    c->uefa_bucket = 0u;
    if (!is_plausible_ptr(c->person)) return;
    void** vt = *reinterpret_cast<void***>(c->person);
    if (!is_plausible_ptr(vt)) return;

    // 1. Active National Team Staff retention (prevents unclickable '-' rows)
    uintptr_t fn_tm  = reinterpret_cast<uintptr_t>(vt[0xE0 / 4]);
    uintptr_t fn_job = reinterpret_cast<uintptr_t>(vt[0xE4 / 4]);
    if (fn_tm >= 0x00401000u && fn_tm <= 0x01000000u && fn_job >= 0x00401000u && fn_job <= 0x01000000u) {
        using GetNtTeamFn = void*   (__thiscall*)(void*);
        using GetNtJobFn  = uint8_t (__thiscall*)(void*);
        void*   nt_team = reinterpret_cast<GetNtTeamFn>(fn_tm)(c->person);
        uint8_t nt_job  = reinterpret_cast<GetNtJobFn>(fn_job)(c->person);
        if (is_plausible_ptr(nt_team) && comp_should_keep_nt_staff_pure(nt_team, nt_job)) {
            c->keep = 1u;
            return;
        }
    }

    // 2. UEFA-55 Senior + Youth (U-21 / U-19 / U-23) Small-DB Player Retention
    // Verified PERSON vtable offsets from 0x009E5FA6 (nat), 0x009E653E (PLAYING_DATA), 0x009E63BC (age):
    uintptr_t fn_pd  = reinterpret_cast<uintptr_t>(vt[0x26C / 4]);
    uintptr_t fn_nat = reinterpret_cast<uintptr_t>(vt[0xB0 / 4]);
    uintptr_t fn_age = reinterpret_cast<uintptr_t>(vt[0x6C / 4]);
    if (fn_pd < 0x00401000u || fn_pd > 0x01000000u ||
        fn_nat < 0x00401000u || fn_nat > 0x01000000u ||
        fn_age < 0x00401000u || fn_age > 0x01000000u) {
        if (g_audit_uefa55_nt_env) ++g_u55_audit.keep_pd_vt_bad;
        return;
    }

    using GetPtrFn = void*   (__thiscall*)(void*);
    using GetAgeFn = uint8_t (__thiscall*)(void*, uint32_t);
    void* pd = reinterpret_cast<GetPtrFn>(fn_pd)(c->person);
    if (!is_plausible_ptr(pd)) {
        if (g_audit_uefa55_nt_env) ++g_u55_audit.keep_no_pd;
        return; // Not a player
    }
    void* nat = reinterpret_cast<GetPtrFn>(fn_nat)(c->person);
    if (!is_plausible_ptr(nat)) {
        if (g_audit_uefa55_nt_env) ++g_u55_audit.keep_no_nat;
        return;
    }

    const uint8_t* nb = reinterpret_cast<const uint8_t*>(nat);
    bool is_playable = (nb[0xFF] != 0u);
    if (is_playable) {
        if (g_audit_uefa55_nt_env) ++g_u55_audit.keep_playable_skip;
        return;
    }
    int32_t nat_uid = call_get_uid(nat);
    if (era_is_nation_dormant_live(nat_uid)) return;
    int nidx = comp_uefa55_nat_index_pure(nat_uid);
    if (nidx < 0) {
        if (g_audit_uefa55_nt_env) ++g_u55_audit.keep_not_uefa55;
        return;
    }

    void** pd_vt = *reinterpret_cast<void***>(pd);
    if (!is_plausible_ptr(pd_vt)) {
        if (g_audit_uefa55_nt_env) ++g_u55_audit.keep_pd_vt_bad;
        return;
    }
    uintptr_t fn_ca = reinterpret_cast<uintptr_t>(pd_vt[0x00 / 4]);
    uintptr_t fn_pa = reinterpret_cast<uintptr_t>(pd_vt[0x04 / 4]);
    if (fn_ca < 0x00401000u || fn_ca > 0x01000000u ||
        fn_pa < 0x00401000u || fn_pa > 0x01000000u) {
        if (g_audit_uefa55_nt_env) ++g_u55_audit.keep_pd_vt_bad;
        return;
    }

    using GetI16Fn = int16_t (__thiscall*)(void*);
    int16_t ca  = reinterpret_cast<GetI16Fn>(fn_ca)(pd);
    int16_t pa  = reinterpret_cast<GetI16Fn>(fn_pa)(pd);
    uint8_t age = reinterpret_cast<GetAgeFn>(fn_age)(c->person, 0u);
    int16_t nat_rep = *reinterpret_cast<const int16_t*>(nb + 0xFC);

    // Classic 2005/06 SCG -> MNE split readiness on Small DB: retain top Montenegrin-heritage
    // players (up to 80) so Montenegro immediately gets a full 23-man Senior + U-21 squad on July 1, 2006!
    if (g_era.start_year <= 2005u && nat_uid == 802) {
        int32_t puid = call_get_uid(c->person);
        if (era_timeline_is_mne_heritage_uid_live(puid) && (ca >= 85 || pa >= 120 || pa <= -7)) {
            static uint32_t s_mne_small_db_kept = 0u;
            if (s_mne_small_db_kept < 80u) {
                ++s_mne_small_db_kept;
                c->keep = 1u;
                c->uefa_bucket = (age <= 19u) ? 3u : ((age <= 21u) ? 2u : 1u);
                return;
            }
        }
    }

    uint8_t bkt = comp_should_keep_uefa55_player_pure(
        true, false, nat_rep, age, ca, pa,
        g_uefa55_kept_sen[nidx], g_uefa55_kept_u21[nidx], g_uefa55_kept_u19[nidx]);
    if (bkt != 0u) {
        if (bkt == 1u) ++g_uefa55_kept_sen[nidx];
        else if (bkt == 2u) ++g_uefa55_kept_u21[nidx];
        else if (bkt == 3u) ++g_uefa55_kept_u19[nidx];
        c->keep = 1u;
        c->uefa_bucket = bkt;
    } else if (g_audit_uefa55_nt_env) {
        ++g_u55_audit.keep_policy_0;
    }
}

static uint8_t __fastcall hook_db_must_keep_person(void* db, void* /*edx*/, void* person) {
    if (g_audit_uefa55_nt_env) ++g_u55_audit.keep_calls;
    uint8_t orig = g_orig_db_must_keep_person ? g_orig_db_must_keep_person(db, person) : 0u;
    if (orig) {
        if (g_audit_uefa55_nt_env) ++g_u55_audit.keep_orig1;
        return 1u;
    }
    if (g_comp_cfg.enabled && g_comp_cfg.keep_nt_staff && is_plausible_ptr(person)) {
        NtStaffKeepCtx ctx{ person, 0u, 0u };
        bool ok = run_guarded_call(&comp_nt_staff_must_keep_inner, &ctx);
        if (!ok) {
            if (g_audit_uefa55_nt_env) ++g_u55_audit.keep_veh_faults;
        } else if (ctx.keep) {
            if (ctx.uefa_bucket == 0u) {
                ++g_comp_stats.nt_staff_kept_count;
                if (g_audit_uefa55_nt_env) ++g_u55_audit.keep_staff_kept;
            } else if (ctx.uefa_bucket == 1u) {
                ++g_comp_stats.uefa55_players_kept_sen;
                if (g_audit_uefa55_nt_env) ++g_u55_audit.keep_kept_sen;
            } else if (ctx.uefa_bucket == 2u) {
                ++g_comp_stats.uefa55_players_kept_u21;
                if (g_audit_uefa55_nt_env) ++g_u55_audit.keep_kept_u21;
            } else if (ctx.uefa_bucket == 3u) {
                ++g_comp_stats.uefa55_players_kept_u19;
                if (g_audit_uefa55_nt_env) ++g_u55_audit.keep_kept_u19;
            }
            return 1u;
        }
    }
    return 0u;
}

// Hook for NATIONAL_TEAM_MGR::small_nation_pool_filter (0x00B1A360, __thiscall u8(mgr*, player*, nat*) ret 8)
// Allows ALL loaded UEFA-55 players (Senior, U-21, U-19, U-23) into [NATION + 0x1C0] even when loaded count < 100!
using NtSmallPoolFilterFn = uint8_t (__thiscall*)(void* nt_mgr, void* player, void* nat);
static NtSmallPoolFilterFn g_orig_nt_small_pool_filter = nullptr;

struct NtSmallPoolCtx { void* nat; uint8_t allow; };
static void __cdecl comp_nt_small_pool_check_inner(void* raw) {
    auto* c = reinterpret_cast<NtSmallPoolCtx*>(raw);
    c->allow = 0u;
    if (!is_plausible_ptr(c->nat)) return;
    const uint8_t* nb = reinterpret_cast<const uint8_t*>(c->nat);
    int32_t cont_uid = 0;
    void* cont = *reinterpret_cast<void* const*>(nb + 0xC8);
    if (is_plausible_ptr(cont)) cont_uid = call_get_uid(cont);
    int32_t nat_uid = call_get_uid(c->nat);
    if (era_is_nation_dormant_live(nat_uid)) return;
    if (comp_small_nt_pool_filter_allow_pure(nat_uid, cont_uid)) {
        c->allow = 1u;
    }
}

static uint8_t __fastcall hook_nt_small_pool_filter(void* nt_mgr, void* /*edx*/, void* player, void* nat) {
    era_timeline_capture_nt_mgr_live(nt_mgr);
    if (g_audit_uefa55_nt_env) ++g_u55_audit.pool_filter_calls;
    if (g_comp_cfg.enabled && is_plausible_ptr(nat)) {
        NtSmallPoolCtx ctx{ nat, 0u };
        if (run_guarded_call(&comp_nt_small_pool_check_inner, &ctx) && ctx.allow) {
            ++g_comp_stats.uefa55_pool_filter_bypasses;
            if (g_audit_uefa55_nt_env) ++g_u55_audit.pool_filter_bypasses;
            return 1u;
        }
    }
    return g_orig_nt_small_pool_filter ? g_orig_nt_small_pool_filter(nt_mgr, player, nat) : 1u;
}

// Forward declarations for pre-init NT hook & live audit dump
static void __cdecl comp_ensure_all_youth_teams_inner(void* arg);
static void __cdecl comp_audit_and_repair_uefa55_nt_inner(void* arg);
static void __cdecl comp_ensure_uefa55_day1_squads_inner(void* raw_nt_mgr);
static void comp_dump_uefa55_live_audit(const char* phase_tag, bool append_file);

using NtMgrInitSquadsFn = void (__thiscall*)(void* nt_mgr);
static NtMgrInitSquadsFn g_orig_nt_mgr_init_squads = nullptr;

// Hook for NATIONAL_TEAM_MGR::init (0x00B21B50): runs BEFORE rebuild_all_national_pools (0x00B1DBF0)
// and initial select_squad loop so ALL 55 UEFA nations (Senior + U-21/U-19/U-23) exist, have clean
// FIFA/call-up flags & valid home stadiums, and get full Day-1 squads!
static void __fastcall hook_nt_mgr_init_squads(void* nt_mgr, void* /*edx*/) {
    era_timeline_capture_nt_mgr_live(nt_mgr);
    era_timeline_enforce_dormant_nations_live();
    if (g_audit_uefa55_nt_env) ++g_u55_audit.nt_init_calls;
    if (g_comp_cfg.enabled) {
        if (g_comp_cfg.fix_youth_comp_teams) {
            run_guarded_call(&comp_ensure_all_youth_teams_inner, nullptr);
        }
        run_guarded_call(&comp_audit_and_repair_uefa55_nt_inner, nullptr);
    }
    if (g_orig_nt_mgr_init_squads) g_orig_nt_mgr_init_squads(nt_mgr);
    if (g_comp_cfg.enabled && is_plausible_ptr(nt_mgr)) {
        run_guarded_call(&comp_ensure_uefa55_day1_squads_inner, nt_mgr);
    }
    if (g_audit_uefa55_nt_env) {
        g_u55_audit.day1_dumped = 1u;
        g_u55_audit.sep02_dumped = 0u;
        g_u55_audit.sep05_dumped = 0u;
        comp_dump_uefa55_live_audit("DAY1_POST_NT_INIT", false);
    }
}

// ============================================================================
// Pure, deterministic, unit-testable policy functions (zero engine state!)
// ============================================================================

static int32_t comp_expected_team_type(uint32_t comp_uid, int32_t passed_type) {
    switch (comp_uid) {
        case 150786u:  // UEFA European Under-19 Championship (bug @ 0x00C2B772 passes 0!)
        case 150787u:  // UEFA European Under-19 Championship Qualifying
            return FM_TEAM_TYPE_U19;
        case 150783u:  // UEFA European Under-21 Championship
        case 150784u:  // UEFA European Under-21 Championship Qualifying
            return FM_TEAM_TYPE_U21;
        case 1301387u: // Olympic Games Football Tournament (bug @ 0x00C30899 passes 0!)
        case 5627758u: // Olympic Games Asian Qualifiers
        case 150918u:  // Olympic Games Oceanian Qualifiers
        case 8830803u: // Olympic Games South American Qualifiers
        case 150917u:  // CONCACAF Men's Olympic Qualifying
            return FM_TEAM_TYPE_U23;
        case 8830770u: // Campeonato Sudamericano Sub-20
        case 5626772u: // AFC U-20 Asian Cup
        case 5626828u: // AFC U-20 Asian Cup Qualifying
            return FM_TEAM_TYPE_U20;
        default:
            return passed_type;
    }
}

static bool comp_is_youth_national_type(int32_t ttype) {
    return ttype == FM_TEAM_TYPE_U23 ||
           ttype == FM_TEAM_TYPE_U21 ||
           ttype == FM_TEAM_TYPE_U19 ||
           ttype == FM_TEAM_TYPE_U20;
}

static uint16_t comp_holder_max_age_years(uint32_t comp_uid, uint8_t interval_years) {
    switch (comp_uid) {
        // Quadrennial major international tournaments: 5-year grace window
        // (in 2024: 2022 WC=2y OK, 2021 Euro/Copa=3y OK, 2020 Olympics=4y OK, 2019 Asian Cup=5y OK;
        //  abolished 2017 Confederations Cup=7y > 5 -> SUPPRESSED!)
        case 1301385u: // FIFA World Cup
        case 1301388u: // UEFA European Championship
        case 1301387u: // Olympic Games
        case 1301389u: // CONMEBOL Copa America
        case 102414u:  // AFC Asian Cup
        case 129986u:  // OFC Nations Cup
        case 131306u:  // FIFA Confederations Cup (abolished after 2017)
            return 5u;

        // Biennial international / youth tournaments: 4-year grace window
        case 1301390u: // Africa Cup of Nations
        case 145509u:  // CONCACAF Gold Cup
        case 150783u:  // UEFA Euro U-21
        case 8830770u: // Campeonato Sudamericano Sub-20
        case 5626772u: // AFC U-20 Asian Cup
        case 5626804u: // AFC U-17 Asian Cup
            return 4u;

        // Explicitly annual domestic/club competitions (even if interval field is 0 in DB)
        case 109135u:  // DFB-Ligapokal / German League Cup (abolished after 2007)
        case 1301408u: // Coupe de la Ligue (abolished after 2020)
        case 136545u:  // Austrian Super Cup (last 2004)
        case 930953u:  // Danish Super Cup (last 2004)
        case 1301393u: // Intercontinental Cup (last 2004)
        case 150927u:  // Royal League (last 2007)
        case 136409u:  // Korean League Cup (last 2011)
        case 136410u:  // South Korea Super Cup (last 2006)
        case 150786u:  // UEFA Euro U-19 (annual)
            return 2u;

        default:
            break;
    }
    // Guard against domestic/club COMP subclasses reusing +0xA9 for non-interval bytes (e.g. 18 -> bogus 19y!)
    if (interval_years == 4u) return 5u;
    if (interval_years >= 2u && interval_years <= 3u) return static_cast<uint16_t>(interval_years + 2u);
    return 2u; // Standard annual league / cup / supercup / continental club competition
}

static bool comp_is_holder_fresh(uint32_t comp_uid, uint16_t hist_year, uint16_t cur_year, uint8_t interval_years) {
    if (cur_year < 1900u || hist_year < 1850u) return true;
    if (hist_year > cur_year) return true;
    uint16_t max_gap = comp_holder_max_age_years(comp_uid, interval_years);
    return static_cast<uint16_t>(cur_year - hist_year) <= max_gap;
}

// ============================================================================
// Pure, testable Youth Team-List Sanitizer + Backfill Planner
// ============================================================================
struct YouthCand {
    void*    team;
    void*    nation;
    int16_t  rep;
    uint32_t nat_uid;
};

struct YouthSanitizeStats {
    uint32_t replaced_wrong;
    uint32_t dedup_nat;
    uint32_t removed_null;
    uint32_t backfilled;
};

struct YouthTeamOps {
    int32_t  (*get_team_type)(void* team);
    void*    (*get_team_nation)(void* team);
    void*    (*ensure_nat_youth)(void* nat, int32_t expected_type, void* ctx);
    void*    ctx;
};

// Set by Module 30 (modern_youth_mod.h) when Phase Y1 16-team UEFA Euro U-21 (150783) is active
static std::atomic<bool> g_youth_u21_16_active{false};

// Effective target team count for COMP::fill_teams (0x00ACDEF0):
//   1. Match vanilla COMP::fill_teams semantics: NEVER truncate valid incoming teams
//      when in_count > passed_target (e.g., 16 qualified U-21 teams calling vanilla
//      fill_teams(..., target=8, type=10) at 0x00C2AF33!).
//   2. When Phase Y1 16-team Euro U-21 (150783) is active, ALWAYS enforce >= 16 teams
//      so all 4 groups (A..D x 4) are guaranteed completely populated!
static inline int comp_effective_youth_target(uint32_t comp_uid, int in_count,
                                              int passed_target, bool u21_16_active) {
    int eff = passed_target;
    if (in_count > eff) eff = in_count;
    if (comp_uid == 150783u && u21_16_active && eff < 16) eff = 16;
    if (eff > 256) eff = 256;
    if (eff < 0)   eff = 0;
    return eff;
}

static int comp_plan_youth_team_list(
    void** in_teams, int in_count, int target_cnt, int32_t expected_type,
    const YouthCand* pool, int pool_count,
    const YouthTeamOps* ops,
    void** out_teams, int out_cap,
    YouthSanitizeStats* out_stats) {
    if (out_stats) memset(out_stats, 0, sizeof(*out_stats));
    if (!out_teams || out_cap <= 0 || target_cnt <= 0 || !ops) return 0;
    if (target_cnt > out_cap) target_cnt = out_cap;

    void* seen_nats[256] = {};
    int seen_cnt = 0;
    int out_cnt  = 0;

    auto nat_seen = [&](void* n) -> bool {
        for (int i = 0; i < seen_cnt; ++i) {
            if (seen_nats[i] == n) return true;
        }
        return false;
    };

    // Pass 1: sanitize existing entries (enforce expected_type + deduplicate by owner NATION*)
    for (int i = 0; i < in_count && out_cnt < target_cnt; ++i) {
        void* t = in_teams ? in_teams[i] : nullptr;
        if (!t) {
            if (out_stats) ++out_stats->removed_null;
            continue;
        }
        void* nat = ops->get_team_nation(t);
        if (!nat) {
            if (out_stats) ++out_stats->removed_null;
            continue;
        }
        if (nat_seen(nat)) {
            if (out_stats) ++out_stats->dedup_nat;
            continue;
        }
        int32_t cur_type = ops->get_team_type(t);
        void* use_team = t;
        if (cur_type != expected_type) {
            void* yt = ops->ensure_nat_youth(nat, expected_type, ops->ctx);
            if (!yt) {
                if (out_stats) ++out_stats->removed_null;
                continue;
            }
            use_team = yt;
            if (out_stats) ++out_stats->replaced_wrong;
        }
        out_teams[out_cnt++] = use_team;
        if (seen_cnt < 256) seen_nats[seen_cnt++] = nat;
    }

    // Pass 2: if still below target_cnt, sort eligible pool by rep DESC, nat_uid ASC and backfill distinct nations
    if (out_cnt < target_cnt && pool && pool_count > 0) {
        int n_cand = (pool_count > 256) ? 256 : pool_count;
        YouthCand sorted[256];
        for (int i = 0; i < n_cand; ++i) sorted[i] = pool[i];
        for (int i = 1; i < n_cand; ++i) {
            YouthCand key = sorted[i];
            int j = i - 1;
            while (j >= 0 && (sorted[j].rep < key.rep ||
                              (sorted[j].rep == key.rep && sorted[j].nat_uid > key.nat_uid))) {
                sorted[j + 1] = sorted[j];
                --j;
            }
            sorted[j + 1] = key;
        }
        for (int i = 0; i < n_cand && out_cnt < target_cnt; ++i) {
            if (!sorted[i].team || !sorted[i].nation) continue;
            if (nat_seen(sorted[i].nation)) continue;
            out_teams[out_cnt++] = sorted[i].team;
            if (seen_cnt < 256) seen_nats[seen_cnt++] = sorted[i].nation;
            if (out_stats) ++out_stats->backfilled;
        }
    }
    return out_cnt;
}

// ============================================================================
// Engine Typedefs & Trampoline / Hook State
// ============================================================================
using CompFillTeamsFn   = void (__thiscall*)(void* comp, void* team_vec, int32_t target_cnt, int32_t team_type);
using TcGetTeamFn       = void* (__thiscall*)(void* tc, int32_t team_type);
using TcCreateTeamFn    = uint8_t (__thiscall*)(void* tc, int32_t team_type, uint8_t flag);
using FmStrAssignFn     = void* (__thiscall*)(void* dst_fmstr, const void* src_fmstr);
using DbOnNameChangedFn = void (__thiscall*)(void* db, void* rec);
using CompTeamVecPushFn  = int16_t (__thiscall*)(void* vec, void* team);
using CompTeamVecEraseFn = void (__thiscall*)(void* vec, int32_t first, int32_t last, uint8_t free_el);

static CompFillTeamsFn g_orig_comp_fill_teams = nullptr;

// Helper: safely fetch or create a nation's youth team (returns TEAM* or nullptr)
static void* comp_ensure_nation_youth_team(void* nat, int32_t team_type, bool* out_created = nullptr) {
    if (out_created) *out_created = false;
    if (!is_plausible_ptr(nat)) return nullptr;
    auto get_fn = reinterpret_cast<TcGetTeamFn>(VA_TC_GET_TEAM);
    void* t = get_fn(nat, team_type);
    if (is_plausible_ptr(t)) return t;
    auto create_fn = reinterpret_cast<TcCreateTeamFn>(VA_TC_CREATE_TEAM);
    create_fn(nat, team_type, 1u);
    t = get_fn(nat, team_type);
    if (is_plausible_ptr(t)) {
        if (out_created) *out_created = true;
        ++g_comp_stats.youth_teams_created;
        return t;
    }
    return nullptr;
}

static int32_t comp_live_get_team_type(void* team) {
    if (!is_plausible_ptr(team)) return -1;
    return *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(team) + 0x3C);
}

static void* comp_live_get_team_nation(void* team) {
    if (!is_plausible_ptr(team)) return nullptr;
    const uint8_t* tb = reinterpret_cast<const uint8_t*>(team);
    if (tb[0x40] != 1u) return nullptr; // must be a national team (is_national == 1)
    void* nat = *reinterpret_cast<void* const*>(tb + 0x38);
    return is_plausible_ptr(nat) ? nat : nullptr;
}

static void* comp_live_ensure_nat_youth(void* nat, int32_t expected_type, void* /*ctx*/) {
    return comp_ensure_nation_youth_team(nat, expected_type, nullptr);
}

// ============================================================================
// 21A: Hook for COMP::fill_teams (0x00ACDEF0)
// ============================================================================
struct CompFillHookCtx {
    void*   comp;
    void*   team_vec;
    int16_t target_cnt;
    int32_t passed_type;
    bool    handled;
};

static void __cdecl comp_fill_teams_inner(void* raw_arg) {
    auto* c = reinterpret_cast<CompFillHookCtx*>(raw_arg);
    c->handled = false;
    if (!is_plausible_ptr(c->comp) || !is_plausible_ptr(c->team_vec) || c->target_cnt <= 0) return;

    const uint8_t* cb = reinterpret_cast<const uint8_t*>(c->comp);
    void* comp_nat    = *reinterpret_cast<void* const*>(cb + 0x58); // NULL for international competitions
    uint32_t comp_uid = static_cast<uint32_t>(call_get_uid(c->comp));
    int32_t  exp_type = comp_expected_team_type(comp_uid, c->passed_type);

    // Only intercept international youth/Olympic competitions (never touch domestic club leagues/cups or senior teams)
    if (!comp_is_youth_national_type(exp_type) || comp_nat != nullptr) {
        return;
    }

    ++g_comp_stats.youth_fill_calls;
    if (exp_type != c->passed_type) {
        ++g_comp_stats.youth_type_overrides;
    }

    uint8_t* vb = reinterpret_cast<uint8_t*>(c->team_vec);
    void** vtbl = *reinterpret_cast<void***>(vb);
    void** data = *reinterpret_cast<void***>(vb + 0x04);
    uint16_t cur_cnt = *reinterpret_cast<const uint16_t*>(vb + 0x08);
    if (!is_plausible_ptr(vtbl) || !is_plausible_ptr(vtbl[0]) || !is_plausible_ptr(vtbl[4])) return;

    // Snapshot current entries
    void* in_buf[256] = {};
    int in_n = (cur_cnt > 256u) ? 256 : static_cast<int>(cur_cnt);
    if (in_n > 0 && is_plausible_ptr(data)) {
        for (int i = 0; i < in_n; ++i) in_buf[i] = data[i];
    } else {
        in_n = 0;
    }

    // Build candidate pool from all nations matching competition continent (or worldwide if NULL)
    void* req_cont = *reinterpret_cast<void* const*>(cb + 0x54);
    YouthCand pool[256];
    int pool_cnt = 0;

    DbTable* nat_tbl = *reinterpret_cast<DbTable**>(VA_NATION_DB_TABLE);
    if (is_plausible_ptr(nat_tbl) && is_plausible_ptr(nat_tbl->arr)) {
        StepArray* sa = nat_tbl->arr;
        if (is_plausible_ptr(sa->data) && sa->count > 0 && sa->count < 2048) {
            auto get_fn = reinterpret_cast<TcGetTeamFn>(VA_TC_GET_TEAM);
            for (int32_t i = 0; i < sa->count && pool_cnt < 256; ++i) {
                void* nat = sa->data[i];
                if (!is_plausible_ptr(nat)) continue;
                const uint8_t* nb = reinterpret_cast<const uint8_t*>(nat);
                void* ncont = *reinterpret_cast<void* const*>(nb + 0xC8);
                if (is_plausible_ptr(req_cont) && ncont != req_cont) continue;

                void* yt = comp_ensure_nation_youth_team(nat, exp_type, nullptr);
                if (!is_plausible_ptr(yt)) continue;

                // Prefer youth team rep; fall back to senior team rep if youth team rep is 0/default
                int16_t yrep = *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(yt) + 0x6C);
                int16_t rep  = yrep;
                if (rep <= 0) {
                    void* st = get_fn(nat, FM_TEAM_TYPE_SENIOR);
                    if (is_plausible_ptr(st)) {
                        rep = *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(st) + 0x6C);
                    }
                }
                pool[pool_cnt].team    = yt;
                pool[pool_cnt].nation  = nat;
                pool[pool_cnt].rep     = rep;
                pool[pool_cnt].nat_uid = static_cast<uint32_t>(call_get_uid(nat));
                ++pool_cnt;
            }
        }
    }

    void* out_buf[256] = {};
    YouthSanitizeStats st{};
    YouthTeamOps ops{ &comp_live_get_team_type, &comp_live_get_team_nation, &comp_live_ensure_nat_youth, nullptr };
    const int eff_target = comp_effective_youth_target(
        comp_uid, in_n, static_cast<int>(c->target_cnt),
        g_youth_u21_16_active.load(std::memory_order_relaxed));
    int out_n = comp_plan_youth_team_list(
        in_buf, in_n, eff_target, exp_type,
        pool, pool_cnt, &ops, out_buf, 256, &st);

    if (out_n <= 0) return; // safety fallback to original if anything looked unexpected

    // Replace vector contents cleanly via engine's own erase + push_back vtable methods
    if (cur_cnt > 0u) {
        reinterpret_cast<CompTeamVecEraseFn>(vtbl[4])(c->team_vec, 0, static_cast<int32_t>(cur_cnt) - 1, 1u);
    }
    auto push_fn = reinterpret_cast<CompTeamVecPushFn>(vtbl[0]);
    for (int i = 0; i < out_n; ++i) {
        push_fn(c->team_vec, out_buf[i]);
    }

    g_comp_stats.youth_senior_replaced  += st.replaced_wrong;
    g_comp_stats.youth_nat_dups_removed += st.dedup_nat;
    g_comp_stats.youth_nulls_removed    += st.removed_null;
    g_comp_stats.youth_fill_backfilled  += st.backfilled;
    c->handled = true;

    log_newgame_diag(
        "COMP_YOUTH_FILL: comp_uid=%u passed_type=%d -> enforced_type=%d in=%d target=%d(passed=%d) out=%d "
        "(replaced_wrong=%u dedup_nat=%u backfilled=%u pool=%d)",
        comp_uid, static_cast<int>(c->passed_type), static_cast<int>(exp_type),
        in_n, eff_target, static_cast<int>(c->target_cnt), out_n,
        st.replaced_wrong, st.dedup_nat, st.backfilled, pool_cnt);
}

static void __fastcall hook_comp_fill_teams(void* comp, void* /*edx*/,
                                            void* team_vec, int32_t target_cnt_arg, int32_t team_type) {
    if (g_comp_cfg.enabled && g_comp_cfg.fix_youth_comp_teams) {
        CompFillHookCtx ctx{ comp, team_vec, static_cast<int16_t>(target_cnt_arg & 0xFFFF), team_type, false };
        if (run_guarded_call(&comp_fill_teams_inner, &ctx) && ctx.handled) {
            return;
        }
    }
    if (g_orig_comp_fill_teams) {
        g_orig_comp_fill_teams(comp, team_vec, target_cnt_arg, team_type);
    }
}

// ============================================================================
// 21A-ext: Pre-ensure all UEFA U-19/U-21/U-23 and CONMEBOL U-20 teams exist
// (prevents NULL pointers in INTER_U21_EURO_CHAMP_QUAL @ 0x00C2B296 and
//  missing nations in INTER_U19_EURO_CHAMP_QUAL @ 0x00C2B9A9!)
// ============================================================================
static void __cdecl comp_ensure_all_youth_teams_inner(void* /*arg*/) {
    DbTable* nat_tbl = *reinterpret_cast<DbTable**>(VA_NATION_DB_TABLE);
    if (!is_plausible_ptr(nat_tbl) || !is_plausible_ptr(nat_tbl->arr)) return;
    StepArray* sa = nat_tbl->arr;
    if (!is_plausible_ptr(sa->data) || sa->count <= 0 || sa->count >= 2048) return;

    uint32_t uefa_n = 0, u19_ok = 0, u21_ok = 0, u23_ok = 0, sa_u20_ok = 0, global_u20_ok = 0, global_u23_ok = 0, created = 0;
    for (int32_t i = 0; i < sa->count; ++i) {
        void* nat = sa->data[i];
        if (!is_plausible_ptr(nat)) continue;
        const uint8_t* nb = reinterpret_cast<const uint8_t*>(nat);
        if (era_is_nation_dormant_live(call_get_uid(nat))) continue;
        void* cont = *reinterpret_cast<void* const*>(nb + 0xC8);
        if (!is_plausible_ptr(cont)) continue;
        int32_t cont_uid = call_get_uid(cont);
        // Block 5 Phase Y1: Global 6-confederation youth pre-ensure (CAF=1, AFC=2, UEFA=3, CONCACAF=4, OFC=5, CONMEBOL=6!)
        if (cont_uid == 3) {
            ++uefa_n;
            bool c1 = false, c2 = false, c3 = false;
            if (comp_ensure_nation_youth_team(nat, FM_TEAM_TYPE_U19, &c1)) ++u19_ok;
            if (comp_ensure_nation_youth_team(nat, FM_TEAM_TYPE_U21, &c2)) ++u21_ok;
            if (comp_ensure_nation_youth_team(nat, FM_TEAM_TYPE_U23, &c3)) ++u23_ok;
            if (c1) ++created;
            if (c2) ++created;
            if (c3) ++created;
        } else if (cont_uid == 6) {
            bool c1 = false, c2 = false;
            if (comp_ensure_nation_youth_team(nat, FM_TEAM_TYPE_U20, &c1)) ++sa_u20_ok;
            if (comp_ensure_nation_youth_team(nat, FM_TEAM_TYPE_U23, &c2)) ++global_u23_ok;
            if (c1) ++created;
            if (c2) ++created;
        } else if (cont_uid == 1 || cont_uid == 2 || cont_uid == 4 || cont_uid == 5) {
            // CAF, AFC, CONCACAF, OFC: pre-ensure U-20 and U-23 national youth teams!
            bool c1 = false, c2 = false;
            if (comp_ensure_nation_youth_team(nat, FM_TEAM_TYPE_U20, &c1)) ++global_u20_ok;
            if (comp_ensure_nation_youth_team(nat, FM_TEAM_TYPE_U23, &c2)) ++global_u23_ok;
            if (c1) ++created;
            if (c2) ++created;
        }
    }
    g_comp_stats.uefa_nations_checked = uefa_n;
    g_comp_stats.uefa_u19_ready       = u19_ok;
    g_comp_stats.uefa_u21_ready       = u21_ok;
    g_comp_stats.uefa_u23_ready       = u23_ok;
    g_comp_stats.conmebol_u20_ready   = sa_u20_ok;

    static bool s_logged_once = false;
    if (!s_logged_once || created > 0u) {
        s_logged_once = true;
        log_newgame_diag(
            "COMP_YOUTH_PRECHECK (6-confed): uefa=%u (u19=%u u21=%u u23=%u) conmebol_u20=%u caf_afc_concacaf_ofc(u20=%u u23=%u) newly_created=%u",
            uefa_n, u19_ok, u21_ok, u23_ok, sa_u20_ok, global_u20_ok, global_u23_ok, created);
    }
}

// ============================================================================
// 21B: Stale Holders UI Suppression (CLIENT_COMP::populate_from_comp @ 0x0069848A)
// ============================================================================
struct HoldersResolveCtx {
    void*    comp;
    uint16_t cur_year_override; // 0 = read live VA_GAME_YEAR_U16
    void*    out_team;
};

static void record_suppressed_holder_once(uint32_t uid, uint16_t hist_yr, uint16_t cur_yr, uint16_t max_gap, void* comp) {
    ++g_comp_stats.stale_holders_suppressed_calls;
    for (uint32_t i = 0; i < g_comp_stats.suppressed_unique_cnt; ++i) {
        if (g_comp_stats.suppressed_list[i].comp_uid == uid) return;
    }
    if (g_comp_stats.suppressed_unique_cnt >= 48u) return;
    CompSuppressedHolderRec& r = g_comp_stats.suppressed_list[g_comp_stats.suppressed_unique_cnt++];
    r.comp_uid  = uid;
    r.hist_year = hist_yr;
    r.cur_year  = cur_yr;
    r.max_gap   = max_gap;
    r.name[0]   = '\0';
    read_comp_best_name(comp, r.name, sizeof(r.name));
    if (!r.name[0]) snprintf(r.name, sizeof(r.name), "comp_%u", uid);
    log_newgame_diag(
        "COMP_HOLDER_SUPPRESSED: uid=%u (%s) latest_hist_yr=%u cur_yr=%u gap=%u > max_gap=%u",
        uid, r.name, static_cast<unsigned>(hist_yr), static_cast<unsigned>(cur_yr),
        static_cast<unsigned>(cur_yr - hist_yr), static_cast<unsigned>(max_gap));
}

static void __cdecl comp_resolve_holder_inner(void* raw_arg) {
    auto* c = reinterpret_cast<HoldersResolveCtx*>(raw_arg);
    c->out_team = nullptr;
    if (!is_plausible_ptr(c->comp)) return;

    const uint8_t* cb = reinterpret_cast<const uint8_t*>(c->comp);
    void* latest_hist = *reinterpret_cast<void* const*>(cb + 0x1C);
    if (!is_plausible_ptr(latest_hist)) return;

    const uint8_t* hb = reinterpret_cast<const uint8_t*>(latest_hist);
    void* winner_team = *reinterpret_cast<void* const*>(hb + 0x24);
    if (!is_plausible_ptr(winner_team)) return;

    if (!g_comp_cfg.enabled || !g_comp_cfg.fix_stale_holders) {
        c->out_team = winner_team;
        return;
    }

    uint16_t hist_yr  = *reinterpret_cast<const uint16_t*>(hb + 0x20);
    uint16_t cur_yr   = c->cur_year_override ? c->cur_year_override
                                             : *reinterpret_cast<const volatile uint16_t*>(VA_GAME_YEAR_U16);
    void*    comp_nat = *reinterpret_cast<void* const*>(cb + 0x58);
    uint8_t  interval = (comp_nat == nullptr && cb[0xA9] <= 4u) ? cb[0xA9] : 1u;
    uint32_t comp_uid = static_cast<uint32_t>(call_get_uid(c->comp));

    if (!comp_is_holder_fresh(comp_uid, hist_yr, cur_yr, interval)) {
        uint16_t max_gap = comp_holder_max_age_years(comp_uid, interval);
        record_suppressed_holder_once(comp_uid, hist_yr, cur_yr, max_gap, c->comp);
        c->out_team = nullptr; // cleanly hides "Holders - ..." / "Победитель прошлого сезона - ..."
        return;
    }
    c->out_team = winner_team;
}

static void* __stdcall comp_resolve_holder_team_safe(void* comp) {
    HoldersResolveCtx ctx{ comp, 0u, nullptr };
    if (!run_guarded_call(&comp_resolve_holder_inner, &ctx)) {
        return nullptr;
    }
    return ctx.out_team;
}

// ============================================================================
// 21C: Collision-Free Russian Nation Name Normalization (NATION table only!)
//   784: "Голландия" -> "Нидерланды"
//    47: "Свазиленд" -> "Эсватини"
// ============================================================================
alignas(4) static StaticSiString     g_nat_ru_str[2]   = {};
alignas(4) static StaticSiStringData g_nat_ru_sdata[2] = {};
static bool                          g_nat_ru_init     = false;

alignas(4) static const wchar_t kRuNetherlands[] = L"\u041D\u0438\u0434\u0435\u0440\u043B\u0430\u043D\u0434\u044B"; // Нидерланды
alignas(4) static const wchar_t kRuHolland[]     = L"\u0413\u043E\u043B\u043B\u0430\u043D\u0434\u0438\u044F";     // Голландия
alignas(4) static const wchar_t kRuEswatini[]    = L"\u042D\u0441\u0432\u0430\u0442\u0438\u043D\u0438";           // Эсватини
alignas(4) static const wchar_t kRuSwaziland[]   = L"\u0421\u0432\u0430\u0437\u0438\u043B\u0435\u043D\u0434";     // Свазиленд

static inline bool is_plausible_wptr(const void* p) {
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    return v >= 0x00010000u && v < 0xFFFE0000u && (v & 1u) == 0u;
}

static void init_immortal_ru_nation_strings() {
    if (g_nat_ru_init) return;
    const wchar_t* ws[2] = { kRuNetherlands, kRuEswatini };
    for (int i = 0; i < 2; ++i) {
        uint16_t len = static_cast<uint16_t>(wcslen(ws[i]));
        g_nat_ru_sdata[i].ref_cnt  = 0xFFFFu; // immortal literal (verified @ 0x00C4FFDF)
        g_nat_ru_sdata[i].pool_idx = 0u;
        g_nat_ru_sdata[i].len      = len;
        g_nat_ru_sdata[i].cap      = static_cast<uint16_t>(len + 1u);
        g_nat_ru_sdata[i].wbuf     = ws[i];
        g_nat_ru_str[i].vtbl0      = static_cast<uint32_t>(VA_SI_STR_VTBL0);
        g_nat_ru_str[i].vtbl4      = static_cast<uint32_t>(VA_SI_STR_VTBL4);
        g_nat_ru_str[i].data       = &g_nat_ru_sdata[i];
        g_nat_ru_str[i].pad        = 0u;
    }
    g_nat_ru_init = true;
}

static bool fm_str_equals_wstr(const void* fm_str_ptr, const wchar_t* target) {
    if (!is_plausible_ptr(fm_str_ptr) || !target) return false;
    const StaticSiString* s = reinterpret_cast<const StaticSiString*>(fm_str_ptr);
    if (!is_plausible_ptr(s->data)) return false;
    const wchar_t* w = s->data->wbuf;
    if (!is_plausible_wptr(w)) return false;
    size_t tlen = wcslen(target);
    if (s->data->len != tlen) return false;
    return wcsncmp(w, target, tlen) == 0;
}

static void __cdecl comp_fix_ru_nation_names_inner(void* /*arg*/) {
    if (!era_is_modern_formats() || !g_comp_cfg.enabled || !g_comp_cfg.fix_nation_ru_names) return;
    init_immortal_ru_nation_strings();

    struct { uint32_t uid; const wchar_t* old_w; int str_idx; const char* label; } kFixes[2] = {
        { 784u, kRuHolland,   0, "NED(784): Голландия -> Нидерланды" },
        {  47u, kRuSwaziland, 1, "SWZ(47): Свазиленд -> Эсватини"    },
    };
    auto assign_fn  = reinterpret_cast<FmStrAssignFn>(VA_FM_STR_ASSIGN);
    auto changed_fn = reinterpret_cast<DbOnNameChangedFn>(VA_DB_ON_NAME_CHANGED);
    uint32_t applied = 0;
    for (int i = 0; i < 2; ++i) {
        void* nat = find_nation_by_uid(kFixes[i].uid);
        if (!is_plausible_ptr(nat)) continue;
        uint8_t* nb = reinterpret_cast<uint8_t*>(nat);
        bool mod = false;
        if (fm_str_equals_wstr(nb + 0x20, kFixes[i].old_w)) {
            assign_fn(nb + 0x20, &g_nat_ru_str[kFixes[i].str_idx]);
            mod = true;
        }
        if (fm_str_equals_wstr(nb + 0x30, kFixes[i].old_w)) {
            assign_fn(nb + 0x30, &g_nat_ru_str[kFixes[i].str_idx]);
            mod = true;
        }
        if (mod) {
            changed_fn(reinterpret_cast<void*>(VA_DATABASE_INST), nat);
            ++applied;
            log_newgame_diag("COMP_NAT_RU_RENAME: %s", kFixes[i].label);
        }
    }
    if (applied > 0u) g_comp_stats.nation_ru_renames_applied += applied;
}

// ============================================================================
// 21C-v58: Collision-Free Ukraine Druha Liha Name & 3-Letter Code Normalization
//   Applies strictly to COMP table (VA_COMP_DB_PTR) on BOTH New Game & Load Game,
//   zero .dat edits, 0 UID drift, consistent with Persha Liha (5314302):
//     149216  -> long="Druha Liha",           short="Druha Liha",   3let="UDL"
//     5314303 -> long="Druha Liha - Group A", short="Druha Liha A", 3let="DLA"
//     5314304 -> long="Druha Liha - Group B", short="Druha Liha B", 3let="DLB"
// ============================================================================
alignas(4) static StaticSiString     g_ukr_comp_str[8]   = {};
alignas(4) static StaticSiStringData g_ukr_comp_sdata[8] = {};
static bool                          g_ukr_comp_str_init = false;

alignas(4) static const wchar_t kUkrDruhaLong[]  = L"Druha Liha";
alignas(4) static const wchar_t kUkrDruhaCode[]  = L"UDL";
alignas(4) static const wchar_t kUkrGrpALong[]   = L"Druha Liha - Group A";
alignas(4) static const wchar_t kUkrGrpAShort[]  = L"Druha Liha A";
alignas(4) static const wchar_t kUkrGrpACode[]   = L"DLA";
alignas(4) static const wchar_t kUkrGrpBLong[]   = L"Druha Liha - Group B";
alignas(4) static const wchar_t kUkrGrpBShort[]  = L"Druha Liha B";
alignas(4) static const wchar_t kUkrGrpBCode[]   = L"DLB";

static void init_immortal_ukr_comp_strings() {
    if (g_ukr_comp_str_init) return;
    const wchar_t* ws[8] = {
        kUkrDruhaLong, kUkrDruhaCode,
        kUkrGrpALong,  kUkrGrpAShort, kUkrGrpACode,
        kUkrGrpBLong,  kUkrGrpBShort, kUkrGrpBCode
    };
    for (int i = 0; i < 8; ++i) {
        uint16_t len = static_cast<uint16_t>(wcslen(ws[i]));
        g_ukr_comp_sdata[i].ref_cnt  = 0xFFFFu;
        g_ukr_comp_sdata[i].pool_idx = 0u;
        g_ukr_comp_sdata[i].len      = len;
        g_ukr_comp_sdata[i].cap      = static_cast<uint16_t>(len + 1u);
        g_ukr_comp_sdata[i].wbuf     = ws[i];
        g_ukr_comp_str[i].vtbl0      = static_cast<uint32_t>(VA_SI_STR_VTBL0);
        g_ukr_comp_str[i].vtbl4      = static_cast<uint32_t>(VA_SI_STR_VTBL4);
        g_ukr_comp_str[i].data       = &g_ukr_comp_sdata[i];
        g_ukr_comp_str[i].pad        = 0u;
    }
    g_ukr_comp_str_init = true;
}

static void __cdecl comp_fix_ukr_druha_names_inner(void* /*arg*/) {
    init_immortal_ukr_comp_strings();
    DbTable* comp_db = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
    if (!is_plausible_ptr(comp_db)) return;

    struct UkrCompRenameSpec {
        int32_t uid;
        int     long_idx;
        int     short_idx;
        int     code3_idx;
        const wchar_t* w_long;
        const wchar_t* w_short;
        const wchar_t* w_code3;
        const char* label;
    };
    static const UkrCompRenameSpec kSpecs[3] = {
        { 149216,  0, 0, 1, kUkrDruhaLong, kUkrDruhaLong, kUkrDruhaCode, "149216: Druha Liha [UDL]" },
        { 5314303, 2, 3, 4, kUkrGrpALong,  kUkrGrpAShort, kUkrGrpACode,  "5314303: Druha Liha - Group A / Druha Liha A [DLA]" },
        { 5314304, 5, 6, 7, kUkrGrpBLong,  kUkrGrpBShort, kUkrGrpBCode,  "5314304: Druha Liha - Group B / Druha Liha B [DLB]" },
    };

    auto assign_fn  = reinterpret_cast<FmStrAssignFn>(VA_FM_STR_ASSIGN);
    auto changed_fn = reinterpret_cast<DbOnNameChangedFn>(VA_DB_ON_NAME_CHANGED);
    for (int i = 0; i < 3; ++i) {
        void* comp = hook_find_by_uid(comp_db, nullptr, kSpecs[i].uid);
        if (!is_plausible_ptr(comp)) continue;
        uint8_t* cb = reinterpret_cast<uint8_t*>(comp);
        bool mod = false;
        // Verified in COMP::load (0x00A8C254..0x00A8C272) & COMP::save (0x00A8B301..0x00A8B325):
        //   +0x24 = short_name, +0x34 = long_name, +0x44 = three_letter
        if (!fm_str_equals_wstr(cb + 0x34, kSpecs[i].w_long)) {
            assign_fn(cb + 0x34, &g_ukr_comp_str[kSpecs[i].long_idx]);
            mod = true;
        }
        if (!fm_str_equals_wstr(cb + 0x24, kSpecs[i].w_short)) {
            assign_fn(cb + 0x24, &g_ukr_comp_str[kSpecs[i].short_idx]);
            mod = true;
        }
        if (!fm_str_equals_wstr(cb + 0x44, kSpecs[i].w_code3)) {
            assign_fn(cb + 0x44, &g_ukr_comp_str[kSpecs[i].code3_idx]);
            mod = true;
        }
        if (mod) {
            changed_fn(reinterpret_cast<void*>(VA_DATABASE_INST), comp);
            log_newgame_diag("COMP_UKR_DRUHA_RENAME: %s", kSpecs[i].label);
        }
    }
}

// Count active entries in data\db\lnc\all\fm2024_v42_comp_real_names.lnc (for audit summary)
static uint32_t count_v42_lnc_rules_on_disk() {
    init_exe_dir_only();
    char path[MAX_PATH * 2];
    if (g_exe_dir[0]) {
        snprintf(path, sizeof(path), "%s\\data\\db\\lnc\\all\\fm2024_v42_comp_real_names.lnc", g_exe_dir);
    } else {
        snprintf(path, sizeof(path), "data\\db\\lnc\\all\\fm2024_v42_comp_real_names.lnc");
    }
    HANDLE h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return 0u;
    DWORD sz = GetFileSize(h, nullptr);
    if (sz < 4u || sz > 262144u) { CloseHandle(h); return 0u; }
    uint8_t* buf = reinterpret_cast<uint8_t*>(HeapAlloc(GetProcessHeap(), 0, sz + 2u));
    if (!buf) { CloseHandle(h); return 0u; }
    DWORD rd = 0;
    BOOL ok = ReadFile(h, buf, sz, &rd, nullptr);
    CloseHandle(h);
    uint32_t cnt = 0;
    if (ok && rd >= 4u && buf[0] == 0xFFu && buf[1] == 0xFEu) {
        const wchar_t* ws = reinterpret_cast<const wchar_t*>(buf + 2u);
        size_t wlen = (rd - 2u) / 2u;
        size_t pos = 0;
        while (pos < wlen) {
            while (pos < wlen && (ws[pos] == L'\r' || ws[pos] == L'\n' || ws[pos] == L' ' || ws[pos] == L'\t')) ++pos;
            if (pos < wlen && ws[pos] == L'"') ++cnt;
            while (pos < wlen && ws[pos] != L'\n') ++pos;
        }
    }
    HeapFree(GetProcessHeap(), 0, buf);
    return cnt;
}

// Audit & repair all 55 UEFA nations at runtime (ZERO .dat edits):
//   - Clear any bogus FAKE_NATIONAL_TEAM bit (NATION+0x16A &= ~0x02) that blocks real call-ups at 0x00B2196E
//   - Ensure FIFA full-member byte (NATION+0xE8 == 1)
//   - Ensure valid non-NULL home stadium on NATION+0x100 and on Senior/U-21/U-19/U-23 TEAM_NAT+0x68
static void __cdecl comp_audit_and_repair_uefa55_nt_inner(void* /*arg*/) {
    DbTable* nat_tbl = *reinterpret_cast<DbTable**>(VA_NATION_DB_TABLE);
    if (!is_plausible_ptr(nat_tbl) || !is_plausible_ptr(nat_tbl->arr)) return;
    StepArray* sa = nat_tbl->arr;
    if (!is_plausible_ptr(sa->data) || sa->count <= 0 || sa->count >= 2048) return;

    auto get_fn = reinterpret_cast<TcGetTeamFn>(VA_TC_GET_TEAM);
    uint32_t flags_fixed = 0u, stad_fixed = 0u;
    for (int32_t i = 0; i < sa->count; ++i) {
        void* nat = sa->data[i];
        if (!is_plausible_ptr(nat)) continue;
        int32_t nuid = call_get_uid(nat);
        if (!comp_is_uefa55_nation_uid_pure(nuid)) continue;
        if (era_is_nation_dormant_live(nuid)) continue;
        uint8_t* nb = reinterpret_cast<uint8_t*>(nat);
        if (nb[0x16A] & 0x02u) {
            nb[0x16A] &= static_cast<uint8_t>(~0x02u);
            ++flags_fixed;
        }
        if (nb[0xE8] == 0u) {
            nb[0xE8] = 1u;
            ++flags_fixed;
        }
        // Resolve nation home stadium: prefer NATION+0x100, else Senior TEAM_NAT+0x68
        void* nat_stad = *reinterpret_cast<void**>(nb + 0x100);
        void* sen_tm   = get_fn(nat, FM_TEAM_TYPE_SENIOR);
        if (!is_plausible_ptr(nat_stad) && is_plausible_ptr(sen_tm)) {
            void* s = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(sen_tm) + 0x68);
            if (is_plausible_ptr(s)) {
                *reinterpret_cast<void**>(nb + 0x100) = s;
                nat_stad = s;
                ++stad_fixed;
            }
        }
        if (is_plausible_ptr(nat_stad) || is_plausible_ptr(sen_tm)) {
            static const int32_t kTypes[4] = {
                FM_TEAM_TYPE_SENIOR, FM_TEAM_TYPE_U21, FM_TEAM_TYPE_U19, FM_TEAM_TYPE_U23
            };
            for (int32_t tt : kTypes) {
                void* tm = get_fn(nat, tt);
                if (!is_plausible_ptr(tm)) continue;
                uint8_t* tb = reinterpret_cast<uint8_t*>(tm);
                // Save-compatible self-heal for legacy ARGB corruption on TEAM_NAT+0x4C/+0x50
                // (fixes SRB 0xAF, MNE 0xA5, KOS 0x19, GIB 0xB4 in both New Games and existing saves!)
                uint32_t dw4c = *reinterpret_cast<const uint32_t*>(tb + 0x4C);
                uint32_t dw50 = *reinterpret_cast<const uint32_t*>(tb + 0x50);
                if (comp_is_corrupted_team_nat_colors_pure(dw4c, dw50)) {
                    *reinterpret_cast<uint32_t*>(tb + 0x4C) = 0x3FF00000u; // native double 1.0 high word
                    *reinterpret_cast<uint32_t*>(tb + 0x50) = 0x00000000u; // clean TEAM_NAT flags (+0x52 = 0x00)
                    ++flags_fixed;
                }
                void** p_stad = reinterpret_cast<void**>(tb + 0x68);
                if (is_plausible_ptr(nat_stad) && !is_plausible_ptr(*p_stad)) {
                    *p_stad = nat_stad;
                    ++stad_fixed;
                }
            }
        }
    }
    if (flags_fixed > 0u) g_comp_stats.uefa55_nt_flags_repaired    += flags_fixed;
    if (stad_fixed  > 0u) g_comp_stats.uefa55_nt_stadiums_repaired += stad_fixed;
    static bool s_logged_nt_repair = false;
    if (!s_logged_nt_repair || flags_fixed > 0u || stad_fixed > 0u) {
        s_logged_nt_repair = true;
        log_newgame_diag(
            "UEFA55_NT_AUDIT: flags_fixed=%u stad_fixed=%u | kept_small_db(sen=%u u21=%u u19=%u) pool_bypasses=%u",
            flags_fixed, stad_fixed,
            g_comp_stats.uefa55_players_kept_sen,
            g_comp_stats.uefa55_players_kept_u21,
            g_comp_stats.uefa55_players_kept_u19,
            g_comp_stats.uefa55_pool_filter_bypasses);
    }
}

// Entry called on New Game DB init, Save Load, and before U-21 group stage setup
static void comp_integrity_on_db_ready(const char* trigger) {
    if (!g_comp_cfg.enabled || !g_in_fm2006_host) return;
    if (g_comp_cfg.fix_youth_comp_teams) {
        if (!run_guarded_call(&comp_ensure_all_youth_teams_inner, nullptr)) {
            log_newgame_diag("COMP_YOUTH_PRECHECK: VEH caught fault (%s)", trigger ? trigger : "?");
        }
    }
    if (!run_guarded_call(&comp_audit_and_repair_uefa55_nt_inner, nullptr)) {
        log_newgame_diag("UEFA55_NT_AUDIT: VEH caught fault (%s)", trigger ? trigger : "?");
    }
    if (!run_guarded_call(&comp_sanitize_roleless_nt_staff_inner, nullptr)) {
        log_newgame_diag("COMP_NT_STAFF_SANITIZE: VEH caught fault (%s)", trigger ? trigger : "?");
    }
    if (g_comp_db_ready_mf_heal_cb) {
        g_comp_db_ready_mf_heal_cb(trigger ? trigger : "DB_READY");
    }
    if (g_comp_cfg.fix_nation_ru_names) {
        if (!run_guarded_call(&comp_fix_ru_nation_names_inner, nullptr)) {
            log_newgame_diag("COMP_NAT_RU_RENAME: VEH caught fault (%s)", trigger ? trigger : "?");
        }
    }
    if (!run_guarded_call(&comp_fix_ukr_druha_names_inner, nullptr)) {
        log_newgame_diag("COMP_UKR_DRUHA_RENAME: VEH caught fault (%s)", trigger ? trigger : "?");
    }
    if (g_comp_db_ready_nl_branding_cb) {
        g_comp_db_ready_nl_branding_cb(trigger ? trigger : "DB_READY");
    }
    if (era_start_year() < 2024u) {
        era_timeline_maybe_apply_renames_live();
    }
    if (g_comp_stats.lnc_v42_entries_found == 0u) {
        g_comp_stats.lnc_v42_entries_found = count_v42_lnc_rules_on_disk();
    }
}

// ============================================================================
// 21D: Structured [COMP_INTEGRITY_AUDIT] formatter for season_audit.log
// ============================================================================
struct CompAuditScanCtx {
    char*    out_buf;
    size_t   out_cap;
    char*    diag_buf;
    size_t   diag_cap;
    uint16_t cur_year;
};

static void __cdecl comp_integrity_format_audit_inner(void* raw_arg) {
    auto* a = reinterpret_cast<CompAuditScanCtx*>(raw_arg);
    if (!a || !a->out_buf || a->out_cap < 128u) return;
    a->out_buf[0] = '\0';
    if (a->diag_buf && a->diag_cap > 0u) a->diag_buf[0] = '\0';

    if (!g_comp_cfg.enabled || !g_comp_cfg.comp_audit_log) return;

    uint16_t yr = a->cur_year;
    if (yr < 1900u) yr = *reinterpret_cast<const volatile uint16_t*>(VA_GAME_YEAR_U16);
    if (yr < 1900u) yr = 2024u;

    // Scan live COMP table for all stale-history competitions (and specifically German League Cup 109135 + key youth comps)
    uint32_t total_comps = 0;
    uint32_t stale_comps = 0;
    uint16_t glc_latest_yr = 0;
    char     glc_name[64]  = "German League Cup";

    struct StaleSample { uint32_t uid; uint16_t hist_yr; uint16_t max_gap; char name[48]; };
    StaleSample samples[20];
    uint32_t sample_cnt = 0;

    DbTable* comp_tbl = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
    if (is_plausible_ptr(comp_tbl) && is_plausible_ptr(comp_tbl->arr)) {
        StepArray* sa = comp_tbl->arr;
        if (is_plausible_ptr(sa->data) && sa->count > 0 && sa->count < 16384) {
            total_comps = static_cast<uint32_t>(sa->count);
            for (int32_t i = 0; i < sa->count; ++i) {
                void* comp = sa->data[i];
                if (!is_plausible_ptr(comp)) continue;
                const uint8_t* cb = reinterpret_cast<const uint8_t*>(comp);
                uint32_t uid = static_cast<uint32_t>(call_get_uid(comp));
                void* lh = *reinterpret_cast<void* const*>(cb + 0x1C);
                if (!is_plausible_ptr(lh)) continue;
                uint16_t hy = *reinterpret_cast<const uint16_t*>(reinterpret_cast<const uint8_t*>(lh) + 0x20);
                void* comp_nat = *reinterpret_cast<void* const*>(cb + 0x58);
                uint8_t itv = (comp_nat == nullptr && cb[0xA9] <= 4u) ? cb[0xA9] : 1u;
                if (uid == 109135u) {
                    glc_latest_yr = hy;
                    read_comp_best_name(comp, glc_name, sizeof(glc_name));
                }
                if (!comp_is_holder_fresh(uid, hy, yr, itv)) {
                    ++stale_comps;
                    if (sample_cnt < 20u) {
                        samples[sample_cnt].uid     = uid;
                        samples[sample_cnt].hist_yr = hy;
                        samples[sample_cnt].max_gap = comp_holder_max_age_years(uid, itv);
                        samples[sample_cnt].name[0] = '\0';
                        read_comp_best_name(comp, samples[sample_cnt].name, sizeof(samples[sample_cnt].name));
                        if (!samples[sample_cnt].name[0]) snprintf(samples[sample_cnt].name, sizeof(samples[sample_cnt].name), "comp_%u", uid);
                        ++sample_cnt;
                    }
                }
            }
        }
    }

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

    app("  [COMP_INTEGRITY_AUDIT v43] year=%u total_comps=%u | hooks: youth_fill=%d stale_holders=%d\r\n",
        static_cast<unsigned>(yr), total_comps,
        g_comp_fill_hook_ok ? 1 : 0, g_comp_holders_hook_ok ? 1 : 0);
    app("    [U19/U21/YOUTH] uefa_nations=%u (u19=%u u21=%u u23=%u) conmebol_u20=%u | "
        "fill_calls=%u type_overrides=%u senior_fixed=%u nat_dups_removed=%u backfilled=%u yt_created=%u\r\n",
        g_comp_stats.uefa_nations_checked, g_comp_stats.uefa_u19_ready,
        g_comp_stats.uefa_u21_ready, g_comp_stats.uefa_u23_ready, g_comp_stats.conmebol_u20_ready,
        g_comp_stats.youth_fill_calls, g_comp_stats.youth_type_overrides,
        g_comp_stats.youth_senior_replaced, g_comp_stats.youth_nat_dups_removed,
        g_comp_stats.youth_fill_backfilled, g_comp_stats.youth_teams_created);
    app("    [STALE_HOLDERS] total_stale_comps=%u | glc_109135='%s' latest_hist=%u holder_suppressed=%d | "
        "ui_suppressed_calls=%u unique_ui_suppressed=%u\r\n",
        stale_comps, glc_name, static_cast<unsigned>(glc_latest_yr),
        (glc_latest_yr > 0u && !comp_is_holder_fresh(109135u, glc_latest_yr, yr, 1u)) ? 1 : 0,
        g_comp_stats.stale_holders_suppressed_calls, g_comp_stats.suppressed_unique_cnt);
    for (uint32_t i = 0; i < sample_cnt; ++i) {
        app("      stale_comp uid=%u '%s' last_win=%u (max_gap=%uy -> holder hidden)\r\n",
            samples[i].uid, samples[i].name,
            static_cast<unsigned>(samples[i].hist_yr),
            static_cast<unsigned>(samples[i].max_gap));
    }
    app("    [RENAMES] lnc_v42_rules=%u | ru_nation_renames=%u (NED 784, SWZ 47)\r\n",
        g_comp_stats.lnc_v42_entries_found, g_comp_stats.nation_ru_renames_applied);

    // [NT_STAFF_AUDIT] Verify loaded national team staff across ALL ~230 nations + JOB_NONE & TEAM_NAT ghost scan!
    {
        uint32_t nt_staff_loaded = 0u, nt_staff_bad_nat = 0u, nt_staff_job_none = 0u;
        uint32_t nt_team_ghost_rows = 0u, cro_staff_loaded = 0u, cro_job14_loaded = 0u;
        uint32_t nt_nations_seen = 0u;
        int32_t  seen_nids[320] = {};
        uint8_t* db_base = reinterpret_cast<uint8_t*>(VA_DATABASE_INST);
        DbTable* pers_db = *reinterpret_cast<DbTable**>(db_base + 0x34);
        if (is_plausible_ptr(pers_db) && is_plausible_ptr(pers_db->arr) && is_plausible_ptr(pers_db->arr->data)) {
            StepArray* parr = pers_db->arr;
            int32_t p_cnt = parr->count;
            using GetPtrFn = void*   (__thiscall*)(void*);
            using GetU8Fn  = uint8_t (__thiscall*)(void*);
            using GetNatFn = void*   (__thiscall*)(void*);
            for (int32_t rid = 0; rid < p_cnt && p_cnt <= 2000000; ++rid) {
                void* p = get_array_elem(parr, rid);
                if (!is_plausible_ptr(p)) continue;
                void** vt = *reinterpret_cast<void***>(p);
                if (!is_plausible_ptr(vt)) continue;
                uintptr_t f_tm  = reinterpret_cast<uintptr_t>(vt[0xE0 / 4]);
                uintptr_t f_job = reinterpret_cast<uintptr_t>(vt[0xE4 / 4]);
                if (f_tm < 0x00401000u || f_tm > 0x01000000u || f_job < 0x00401000u || f_job > 0x01000000u) continue;
                void*   nt_tm  = reinterpret_cast<GetPtrFn>(f_tm)(p);
                uint8_t nt_job = reinterpret_cast<GetU8Fn>(f_job)(p);
                if (!is_plausible_ptr(nt_tm)) continue;
                if (nt_job == 0u) { ++nt_staff_job_none; continue; }
                ++nt_staff_loaded;
                void* pnat = reinterpret_cast<GetPtrFn>(vt[0xB4 / 4])(p);
                if (!is_plausible_ptr(pnat)) ++nt_staff_bad_nat;
                void* tnat = reinterpret_cast<GetNatFn>(VA_TEAM_GET_NATION)(nt_tm);
                int32_t tnuid = is_plausible_ptr(tnat) ? safe_get_uid(tnat) : 0;
                if (tnuid > 0) {
                    bool found = false;
                    for (uint32_t k = 0; k < nt_nations_seen; ++k) if (seen_nids[k] == tnuid) { found = true; break; }
                    if (!found && nt_nations_seen < 320u) seen_nids[nt_nations_seen++] = tnuid;
                    if (tnuid == 761) {
                        ++cro_staff_loaded;
                        if (nt_job == 14u) ++cro_job14_loaded;
                    }
                }
            }
        }
        DbTable* team_db = *reinterpret_cast<DbTable**>(0x014EAA84u);
        if (is_plausible_ptr(team_db) && is_plausible_ptr(team_db->arr) && is_plausible_ptr(team_db->arr->data)) {
            StepArray* tarr = team_db->arr;
            int32_t t_cnt = tarr->count;
            using VecAtFn = void* (__thiscall*)(void* vec, int32_t idx);
            auto cnt_vec_ghosts = [&](uint8_t* tb, size_t vec_off, size_t cnt_off) {
                int8_t cnt = static_cast<int8_t>(tb[cnt_off]);
                if (cnt <= 0 || cnt > 120) return;
                void*  vec = tb + vec_off;
                void** vvt = *reinterpret_cast<void***>(vec);
                if (!is_plausible_ptr(vvt)) return;
                auto vat = reinterpret_cast<VecAtFn>(vvt[0x28 / 4]);
                for (int32_t i = 0; i < static_cast<int32_t>(cnt); ++i) {
                    if (comp_is_team_nat_staff_ghost_live(vat(vec, i), tb)) ++nt_team_ghost_rows;
                }
            };
            for (int32_t tid = 0; tid < t_cnt && t_cnt <= 200000; ++tid) {
                void* tm = get_array_elem(tarr, tid);
                if (!is_plausible_ptr(tm)) continue;
                uint8_t* tb = reinterpret_cast<uint8_t*>(tm);
                if (tb[0x40] != 1u) continue;
                void* mgr = *reinterpret_cast<void* const*>(tb + 0x70);
                if (mgr != nullptr && comp_is_team_nat_staff_ghost_live(mgr, tb)) ++nt_team_ghost_rows;
                cnt_vec_ghosts(tb, 0x74u, 0x7Cu);
                cnt_vec_ghosts(tb, 0x90u, 0x98u);
            }
        }
        app("    [NT_STAFF_AUDIT] hook_009E5A90=%d rm_hook=%d | kept_by_hook=%u | loaded_nt_staff=%u across %u nations | job_none=%u | ghost_rows=%u (scrubbed=%u, job_none_clr=%u, scout_rm=%u) | missing_nat=%u | CRO(761)_staff=%u (job14=%u)\r\n",
            g_comp_nt_staff_hook_ok ? 1 : 0, g_comp_nt_remove_hook_ok ? 1 : 0,
            g_comp_stats.nt_staff_kept_count,
            nt_staff_loaded, nt_nations_seen, nt_staff_job_none,
            nt_team_ghost_rows, g_comp_stats.nt_staff_ghosts_scrubbed,
            g_comp_stats.nt_staff_job_none_cleared, g_comp_stats.nt_staff_scout_removes_fixed,
            nt_staff_bad_nat, cro_staff_loaded, cro_job14_loaded);
    }

    if (a->diag_buf && a->diag_cap > 0u) {
        snprintf(a->diag_buf, a->diag_cap,
                 "COMP_INTEGRITY_AUDIT: yr=%u uefa_youth=%u/%u/%u fill_overrides=%u senior_fixed=%u dups=%u "
                 "stale_comps=%u glc109135_yr=%u ui_suppressed=%u lnc_v42=%u nat_ru=%u",
                 static_cast<unsigned>(yr), g_comp_stats.uefa_u19_ready, g_comp_stats.uefa_u21_ready,
                 g_comp_stats.uefa_u23_ready, g_comp_stats.youth_type_overrides,
                 g_comp_stats.youth_senior_replaced, g_comp_stats.youth_nat_dups_removed,
                 stale_comps, static_cast<unsigned>(glc_latest_yr),
                 g_comp_stats.stale_holders_suppressed_calls,
                 g_comp_stats.lnc_v42_entries_found, g_comp_stats.nation_ru_renames_applied);
    }
}

static void comp_integrity_format_audit(char* out_buf, size_t out_cap, char* diag_buf, size_t diag_cap, uint16_t cur_year) {
    if (out_buf && out_cap > 0u) out_buf[0] = '\0';
    if (diag_buf && diag_cap > 0u) diag_buf[0] = '\0';
    CompAuditScanCtx ctx{ out_buf, out_cap, diag_buf, diag_cap, cur_year };
    run_guarded_call(&comp_integrity_format_audit_inner, &ctx);
}

// ============================================================================
// INI Loader & Hook Installer
// ============================================================================
static void comp_integrity_load_config() {
    g_comp_cfg = CompAuditConfig{};
    if (env_flag_enabled("FM2006_NO_COMP_INTEGRITY")) {
        g_comp_cfg.enabled = false;
        return;
    }
    init_exe_dir_only();
    char ini[MAX_PATH * 2];
    if (g_exe_dir[0]) snprintf(ini, sizeof(ini), "%s\\fm2006_speedup.ini", g_exe_dir);
    else              snprintf(ini, sizeof(ini), "fm2006_speedup.ini");

    g_comp_cfg.enabled              = (GetPrivateProfileIntA("CompAudit", "enabled",              1, ini) != 0);
    g_comp_cfg.fix_youth_comp_teams = (GetPrivateProfileIntA("CompAudit", "fix_youth_comp_teams", 1, ini) != 0);
    g_comp_cfg.fix_stale_holders    = (GetPrivateProfileIntA("CompAudit", "fix_stale_holders",    1, ini) != 0);
    g_comp_cfg.fix_nation_ru_names  = (GetPrivateProfileIntA("CompAudit", "fix_nation_ru_names",  1, ini) != 0);
    g_comp_cfg.keep_nt_staff        = (GetPrivateProfileIntA("CompAudit", "keep_nt_staff",        1, ini) != 0)
                                      && !env_flag_enabled("FM2006_NO_KEEP_NT_STAFF");
    g_comp_cfg.comp_audit_log       = (GetPrivateProfileIntA("CompAudit", "comp_audit_log",       1, ini) != 0);
}

static bool install_client_comp_holders_hook() {
    // Verified 29-byte sequence at 0x0069848A..0x006984A6 inside CLIENT_COMP::populate_from_comp:
    //   0x0069848A: 8B 46 1C                 mov eax, [esi+0x1C]
    //   0x0069848D: 85 C0                    test eax, eax
    //   0x0069848F: C6 44 24 44 04           mov byte ptr [esp+0x44], 4
    //   0x00698494: 74 09                    je 0x0069849F
    //   0x00698496: 8B 40 24                 mov eax, [eax+0x24]
    //   0x00698499: 89 44 24 14              mov [esp+0x14], eax
    //   0x0069849D: EB 08                    jmp 0x006984A7
    //   0x0069849F: C7 44 24 14 00 00 00 00  mov dword ptr [esp+0x14], 0
    static const uint8_t kExpected[29] = {
        0x8B, 0x46, 0x1C, 0x85, 0xC0, 0xC6, 0x44, 0x24, 0x44, 0x04,
        0x74, 0x09, 0x8B, 0x40, 0x24, 0x89, 0x44, 0x24, 0x14, 0xEB,
        0x08, 0xC7, 0x44, 0x24, 0x14, 0x00, 0x00, 0x00, 0x00
    };
    if (!verify_bytes(VA_CLIENT_COMP_HOLDERS_VA, kExpected, sizeof(kExpected))) {
        log_newgame_diag("CompAudit: 0x0069848A signature mismatch; skipping stale-holders hook");
        return false;
    }

    // Emit a compact 23-byte machine-code stub in g_tramp_page (ZERO inline-asm %P!):
    //   C6 44 24 44 04       mov byte ptr [esp+0x44], 4
    //   51                   push ecx
    //   52                   push edx
    //   56                   push esi                        ; arg1 = COMP*
    //   E8 <rel32>           call comp_resolve_holder_team_safe (__stdcall, cleans 4B, returns TEAM* in eax)
    //   5A                   pop edx
    //   59                   pop ecx
    //   89 44 24 14          mov [esp+0x14], eax
    //   E9 <rel32>           jmp 0x006984A7
    if (!g_tramp_page) {
        g_tramp_page = reinterpret_cast<uint8_t*>(
            VirtualAlloc(nullptr, TRAMP_PAGE_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!g_tramp_page) return false;
    }
    if (g_tramp_used + 32u > TRAMP_PAGE_SIZE) return false;
    uint8_t* stub = g_tramp_page + g_tramp_used;
    g_tramp_used  = (g_tramp_used + 32u + 15u) & ~size_t(15);

    size_t k = 0;
    stub[k++] = 0xC6; stub[k++] = 0x44; stub[k++] = 0x24; stub[k++] = 0x44; stub[k++] = 0x04;
    stub[k++] = 0x51; // push ecx
    stub[k++] = 0x52; // push edx
    stub[k++] = 0x56; // push esi
    stub[k++] = 0xE8; // call rel32
    int32_t call_rel = static_cast<int32_t>(
        reinterpret_cast<intptr_t>(&comp_resolve_holder_team_safe) -
        reinterpret_cast<intptr_t>(stub + k + 4));
    memcpy(stub + k, &call_rel, 4); k += 4;
    stub[k++] = 0x5A; // pop edx
    stub[k++] = 0x59; // pop ecx
    stub[k++] = 0x89; stub[k++] = 0x44; stub[k++] = 0x24; stub[k++] = 0x14;
    stub[k++] = 0xE9; // jmp rel32 to 0x006984A7
    int32_t jmp_rel = static_cast<int32_t>(
        static_cast<intptr_t>(VA_CLIENT_COMP_HOLDERS_RT) -
        reinterpret_cast<intptr_t>(stub + k + 4));
    memcpy(stub + k, &jmp_rel, 4); k += 4;
    FlushInstructionCache(GetCurrentProcess(), stub, k);

    DWORD old_prot = 0;
    uint8_t* dst = reinterpret_cast<uint8_t*>(VA_CLIENT_COMP_HOLDERS_VA);
    if (!VirtualProtect(dst, sizeof(kExpected), PAGE_EXECUTE_READWRITE, &old_prot)) {
        return false;
    }
    dst[0] = 0xE9;
    int32_t entry_rel = static_cast<int32_t>(
        reinterpret_cast<intptr_t>(stub) - reinterpret_cast<intptr_t>(dst + 5));
    memcpy(dst + 1, &entry_rel, 4);
    for (size_t i = 5; i < sizeof(kExpected); ++i) dst[i] = 0x90;
    FlushInstructionCache(GetCurrentProcess(), dst, sizeof(kExpected));
    VirtualProtect(dst, sizeof(kExpected), old_prot, &old_prot);
    return true;
}

// ============================================================================
// 21E: Universal Domestic Cup Stage Underflow & OOB Crash Guard
//      (Fixes 0x00B3BD9C / 0x00B3BE7A NULL deref when a domestic cup such as
//       Cupa Romaniei collects fewer unique clubs than sum(round.new_teams)
//       due to reserve/B-team dedup or extinct clubs: e.g. Romania 78 < 80.)
//   Layer 1 (0x00B41AF0 CUP_STAGE::build_rounds): prepend deficit lower-div
//       domestic clubs before Round 0 so top-flight later-round byes stay at
//       their intended tail slots (e.g. Romania Liga I at slots 64..79).
//   Layer 2 (0x00B49C10 CUP_STAGE::do_draw): save-compatible rescue for
//       already-created saves by appending deficit clubs at [actual_n..req-1]
//       without shifting already-played Round 0/1 slot indices.
//   Layer 3 (0x00B3BCE0 & 0x00B3BDB0 MATCH_INFO::get_team): defensive OOB
//       NULL guard returning nullptr instead of dereferencing NULL slot ptr.
// ============================================================================
#pragma pack(push, 1)
struct CupStageTeamSlot {
    void*   team;
    uint8_t seed_a;
    uint8_t seed_b;
    uint8_t status;
    uint8_t pad;
};
#pragma pack(pop)
static_assert(sizeof(CupStageTeamSlot) == 8, "CupStageTeamSlot must be 8 bytes");

static inline int32_t comp_cup_stage_required_teams_pure(const int16_t* round_new_teams, int round_count) {
    if (!round_new_teams || round_count <= 0) return 0;
    if (round_count > 64) round_count = 64;
    int32_t total = 0;
    for (int i = 0; i < round_count; ++i) {
        if (round_new_teams[i] > 0) total += static_cast<int32_t>(round_new_teams[i]);
    }
    return total;
}

static inline bool comp_cup_stage_match_slot_oob_pure(
    uint8_t side, int16_t slot_idx, int16_t stage_num_teams, bool has_teams_ptr) {
    if (side != 0u && side != 1u) return false;
    if (slot_idx < 0) return false; // negative = reference to earlier-round match winner
    if (!has_teams_ptr || stage_num_teams <= 0) return true;
    return slot_idx >= stage_num_teams;
}

static inline int comp_cup_stage_plan_topup_pure(
    const CupStageTeamSlot* old_slots, int actual_n,
    void* const* extra_teams, int extra_n,
    int target_n, bool prepend_mode,
    CupStageTeamSlot* out_slots, int out_cap) {
    if (!old_slots || !out_slots || actual_n <= 0 || out_cap < actual_n) return 0;
    int deficit = target_n - actual_n;
    if (deficit <= 0 || !extra_teams || extra_n <= 0) {
        memcpy(out_slots, old_slots, static_cast<size_t>(actual_n) * sizeof(CupStageTeamSlot));
        return actual_n;
    }
    int add_n = (deficit < extra_n) ? deficit : extra_n;
    if (actual_n + add_n > out_cap) add_n = out_cap - actual_n;
    if (add_n <= 0) {
        memcpy(out_slots, old_slots, static_cast<size_t>(actual_n) * sizeof(CupStageTeamSlot));
        return actual_n;
    }
    if (prepend_mode) {
        const uint8_t sa = old_slots[0].seed_a;
        const uint8_t sb = old_slots[0].seed_b;
        for (int i = 0; i < add_n; ++i) {
            out_slots[i].team   = extra_teams[i];
            out_slots[i].seed_a = sa;
            out_slots[i].seed_b = sb;
            out_slots[i].status = 0xFFu;
            out_slots[i].pad    = 0x00u;
        }
        memcpy(out_slots + add_n, old_slots, static_cast<size_t>(actual_n) * sizeof(CupStageTeamSlot));
    } else {
        const uint8_t sa = old_slots[actual_n - 1].seed_a;
        const uint8_t sb = old_slots[actual_n - 1].seed_b;
        memcpy(out_slots, old_slots, static_cast<size_t>(actual_n) * sizeof(CupStageTeamSlot));
        for (int i = 0; i < add_n; ++i) {
            out_slots[actual_n + i].team   = extra_teams[i];
            out_slots[actual_n + i].seed_a = sa;
            out_slots[actual_n + i].seed_b = sb;
            out_slots[actual_n + i].status = 0xFFu;
            out_slots[actual_n + i].pad    = 0x00u;
        }
    }
    return actual_n + add_n;
}

static int32_t comp_cup_stage_sum_css_rounds(void* css) {
    if (!is_plausible_ptr(css)) return 0;
    uint8_t* cb = reinterpret_cast<uint8_t*>(css);
    int8_t rc = *reinterpret_cast<const int8_t*>(cb + 0x14);
    if (rc <= 0 || rc > 64) return 0;
    void* list_obj = cb + 0x0C;
    void** list_vt = *reinterpret_cast<void***>(list_obj);
    if (!is_plausible_ptr(list_vt) || !is_plausible_ptr(list_vt[0x28 / 4])) return 0;
    using GetRoundFn = void* (__thiscall*)(void*, int32_t);
    auto get_rnd = reinterpret_cast<GetRoundFn>(list_vt[0x28 / 4]);
    int16_t r_new[64] = {};
    for (int i = 0; i < static_cast<int>(rc); ++i) {
        void* rnd = get_rnd(list_obj, i);
        if (!is_plausible_ptr(rnd)) return 0;
        r_new[i] = *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(rnd) + 0x2A);
    }
    return comp_cup_stage_required_teams_pure(r_new, static_cast<int>(rc));
}

struct CupTopupCand {
    void*   team;
    uint8_t has_div;
    int16_t rep;
    int32_t club_uid;
};

static int comp_cup_stage_apply_topup(void* stage, int32_t target_n, bool prepend_mode, const char* trigger) {
    if (!is_plausible_ptr(stage) || target_n <= 0 || target_n > 512) return 0;
    uint8_t* sb = reinterpret_cast<uint8_t*>(stage);
    void* comp = *reinterpret_cast<void**>(sb + 0x18);
    CupStageTeamSlot* old_slots = *reinterpret_cast<CupStageTeamSlot**>(sb + 0x20);
    int16_t actual_n = *reinterpret_cast<const int16_t*>(sb + 0x24);
    if (!is_plausible_ptr(comp) || !is_plausible_ptr(old_slots)) return 0;
    if (actual_n < 4 || actual_n >= target_n) return 0;

    // Strictly domestic non-league cups only
    const uint8_t* comp_b = reinterpret_cast<const uint8_t*>(comp);
    void* comp_nat = *reinterpret_cast<void* const*>(comp_b + 0x58);
    if (!is_plausible_ptr(comp_nat)) return 0;
    if (comp_b[0x73] == 0u) return 0; // never touch domestic league stages

    // Collect existing clubs to guarantee zero duplicate clubs (and verify club cup)
    void* used_clubs[512] = {};
    int used_cnt = 0;
    bool has_club_team = false;
    for (int i = 0; i < static_cast<int>(actual_n) && i < 512; ++i) {
        void* tm = old_slots[i].team;
        if (!is_plausible_ptr(tm)) continue;
        const uint8_t* tb = reinterpret_cast<const uint8_t*>(tm);
        if (tb[0x40] != 0u) return 0; // national team stage -> never touch
        void* cl = *reinterpret_cast<void* const*>(tb + 0x38);
        if (is_plausible_ptr(cl)) {
            has_club_team = true;
            if (used_cnt < 512) used_clubs[used_cnt++] = cl;
        }
    }
    if (!has_club_team) return 0;

    DbTable* club_tbl = *reinterpret_cast<DbTable**>(VA_COMP_CLUB_DB_PTR);
    if (!is_plausible_ptr(club_tbl) || !is_plausible_ptr(club_tbl->arr)) return 0;
    StepArray* ca = club_tbl->arr;
    if (!is_plausible_ptr(ca->data) || ca->count <= 0 || ca->count > 200000) return 0;

    auto tc_get_team = reinterpret_cast<TcGetTeamFn>(VA_TC_GET_TEAM);
    using GetParentTmFn = void* (__thiscall*)(void*);
    auto get_parent_tm = reinterpret_cast<GetParentTmFn>(0x00A1E0B0u);

    CupTopupCand cands[256];
    int cand_cnt = 0;
    for (int32_t i = 0; i < ca->count && cand_cnt < 256; ++i) {
        void* cl = ca->data[i];
        if (!is_plausible_ptr(cl)) continue;
        const uint8_t* clb = reinterpret_cast<const uint8_t*>(cl);
        if (*reinterpret_cast<void* const*>(clb + 0xDC) != comp_nat) continue;
        if ((clb[0xEC] & 0x20u) != 0u) continue; // skip extinct clubs
        bool dup = false;
        for (int j = 0; j < used_cnt; ++j) {
            if (used_clubs[j] == cl) { dup = true; break; }
        }
        if (dup) continue;

        void* tm = tc_get_team(cl, FM_TEAM_TYPE_SENIOR);
        if (!is_plausible_ptr(tm)) continue;
        const uint8_t* tb = reinterpret_cast<const uint8_t*>(tm);
        if (tb[0x40] != 0u) continue;
        if (*reinterpret_cast<const int32_t*>(tb + 0x3C) != 0) continue;
        if (*reinterpret_cast<void* const*>(tb + 0x38) != cl) continue;
        if (is_plausible_ptr(get_parent_tm(tm))) continue; // skip B/reserve teams

        void* div = *reinterpret_cast<void* const*>(tb + 0x54);
        cands[cand_cnt].team     = tm;
        cands[cand_cnt].has_div  = is_plausible_ptr(div) ? 1u : 0u;
        cands[cand_cnt].rep      = *reinterpret_cast<const int16_t*>(tb + 0x6C);
        cands[cand_cnt].club_uid = call_get_uid(cl);
        ++cand_cnt;
    }
    if (cand_cnt <= 0) return 0;

    // Sort deterministically: active-division clubs first, then reputation DESC, UID ASC
    for (int i = 1; i < cand_cnt; ++i) {
        CupTopupCand key = cands[i];
        int j = i - 1;
        while (j >= 0 && (cands[j].has_div < key.has_div ||
                          (cands[j].has_div == key.has_div &&
                           (cands[j].rep < key.rep ||
                            (cands[j].rep == key.rep && cands[j].club_uid > key.club_uid))))) {
            cands[j + 1] = cands[j];
            --j;
        }
        cands[j + 1] = key;
    }

    const int deficit = static_cast<int>(target_n) - static_cast<int>(actual_n);
    const int add_n   = (deficit < cand_cnt) ? deficit : cand_cnt;
    const int new_n   = static_cast<int>(actual_n) + add_n;
    void* extra_tms[256] = {};
    for (int i = 0; i < add_n; ++i) extra_tms[i] = cands[i].team;

    using GameNewFn    = void* (__cdecl*)(size_t);
    using GameDeleteFn = void  (__cdecl*)(void*);
    auto* new_slots = reinterpret_cast<CupStageTeamSlot*>(
        reinterpret_cast<GameNewFn>(VA_COMP_GAME_NEW)(static_cast<size_t>(new_n) * sizeof(CupStageTeamSlot)));
    if (!new_slots) return 0;

    int filled = comp_cup_stage_plan_topup_pure(
        old_slots, static_cast<int>(actual_n), extra_tms, add_n, target_n, prepend_mode, new_slots, new_n);
    if (filled != new_n) {
        reinterpret_cast<GameDeleteFn>(VA_COMP_GAME_DELETE)(new_slots);
        return 0;
    }

    *reinterpret_cast<CupStageTeamSlot**>(sb + 0x20) = new_slots;
    *reinterpret_cast<int16_t*>(sb + 0x24)           = static_cast<int16_t>(new_n);
    reinterpret_cast<GameDeleteFn>(VA_COMP_GAME_DELETE)(old_slots);

    if (prepend_mode) ++g_comp_stats.cup_underflow_prepend_fixes;
    else              ++g_comp_stats.cup_underflow_append_rescues;
    g_comp_stats.cup_underflow_teams_added += static_cast<uint32_t>(add_n);

    log_newgame_diag(
        "CUP_STAGE_UNDERFLOW_TOPUP [%s]: comp_uid=%d stage=%d mode=%s old=%d req=%d new=%d added=%d (cands=%d)",
        trigger ? trigger : "?", call_get_uid(comp), static_cast<int>(*reinterpret_cast<const int8_t*>(sb + 0x08)),
        prepend_mode ? "prepend" : "append", static_cast<int>(actual_n), static_cast<int>(target_n),
        new_n, add_n, cand_cnt);
    return add_n;
}

using CupStageBuildRoundsFn  = void     (__thiscall*)(void* stage);
using CupStageDoDrawFn       = void     (__thiscall*)(void* stage, void* round_settings);
using CupStageCollectTeamsFn = uint16_t (__thiscall*)(void* stage, void* sel, void* out_list);
using MatchInfoGetTeamFn     = void*    (__thiscall*)(void* match_info, uint32_t side_arg, void* stage);

static CupStageBuildRoundsFn  g_orig_cup_stage_build_rounds  = nullptr;
static CupStageDoDrawFn       g_orig_cup_stage_do_draw       = nullptr;
static CupStageCollectTeamsFn g_orig_cup_stage_collect_teams = nullptr;
static MatchInfoGetTeamFn     g_orig_match_info_get_team_a   = nullptr;
static MatchInfoGetTeamFn     g_orig_match_info_get_team_b   = nullptr;

// Pure unit-testable safety predicate for CUP_STAGE::collect_teams (0x00B3E6E0):
// Guards all 29 unchecked call sites against NULL CUP_STAGE* (EIP=0x00B3E6E8 [esi+0x1C]) or NULL settings*.
static inline bool comp_cup_stage_collect_should_guard_pure(bool stage_ok, bool settings_ok) {
    return (!stage_ok || !settings_ok);
}

static uint16_t __fastcall hook_cup_stage_collect_teams(void* stage, void* /*edx*/, void* sel, void* out_list) {
    bool stage_ok = is_plausible_ptr(stage);
    void* settings = stage_ok ? *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(stage) + 0x1Cu) : nullptr;
    bool settings_ok = is_plausible_ptr(settings);
    if (comp_cup_stage_collect_should_guard_pure(stage_ok, settings_ok)) {
        uint32_t hits = ++g_comp_stats.cup_collect_null_guards;
        if (hits <= 32u) {
            uintptr_t caller = reinterpret_cast<uintptr_t>(__builtin_return_address(0));
            log_newgame_diag(
                "CUP_STAGE_COLLECT_NULL_GUARD #%u (0x00B3E6E0): stage=%p settings=%p caller=0x%08X -> returning 0",
                hits, stage, settings, static_cast<unsigned>(caller));
        }
        return 0u;
    }
    return g_orig_cup_stage_collect_teams ? g_orig_cup_stage_collect_teams(stage, sel, out_list) : 0u;
}

static void __cdecl comp_cup_build_rounds_inner(void* raw) {
    void* stage = raw;
    if (!is_plausible_ptr(stage)) return;
    uint8_t* sb = reinterpret_cast<uint8_t*>(stage);
    if (*reinterpret_cast<const int8_t*>(sb + 0x08) != 0) return; // Stage 0 only
    void* comp = *reinterpret_cast<void**>(sb + 0x18);
    void* css  = *reinterpret_cast<void**>(sb + 0x1C);
    int16_t actual_n = *reinterpret_cast<const int16_t*>(sb + 0x24);
    if (!is_plausible_ptr(comp) || !is_plausible_ptr(css) || actual_n < 4) return;
    void** comp_vt = *reinterpret_cast<void***>(comp);
    if (!is_plausible_ptr(comp_vt) || reinterpret_cast<uintptr_t>(comp_vt[0x1CC / 4]) != VA_COMP_NOOP_VT1CC) return;
    int32_t total_req = comp_cup_stage_sum_css_rounds(css);
    if (total_req <= actual_n || total_req > 512) return;
    if (static_cast<int32_t>(actual_n) * 2 < total_req) return; // require near-full cup (not dynamic multi-phase)
    comp_cup_stage_apply_topup(stage, total_req, true, "build_rounds");
}

static void __fastcall hook_cup_stage_build_rounds(void* stage, void* /*edx*/) {
    if (is_plausible_ptr(stage)) {
        run_guarded_call(&comp_cup_build_rounds_inner, stage);
    }
    if (g_orig_cup_stage_build_rounds) g_orig_cup_stage_build_rounds(stage);
}

struct CupDoDrawGuardCtx {
    void* stage;
    void* round_settings;
};

static void __cdecl comp_cup_do_draw_inner(void* raw) {
    auto* c = reinterpret_cast<CupDoDrawGuardCtx*>(raw);
    if (!is_plausible_ptr(c->stage) || !is_plausible_ptr(c->round_settings)) return;
    const uint8_t* rb = reinterpret_cast<const uint8_t*>(c->round_settings);
    const uint8_t flg = rb[0x4C];
    if ((flg & 0x01u) == 0u) return; // draw inactive / already completed
    const int16_t new_teams = *reinterpret_cast<const int16_t*>(rb + 0x2A);
    if (new_teams <= 0) return;
    const int16_t first_slot = *reinterpret_cast<const int16_t*>(rb + 0x2C);
    const int32_t needed_end = static_cast<int32_t>(first_slot) + static_cast<int32_t>(new_teams);
    uint8_t* sb = reinterpret_cast<uint8_t*>(c->stage);
    const int16_t actual_n = *reinterpret_cast<const int16_t*>(sb + 0x24);
    if (actual_n < 4 || actual_n >= needed_end || needed_end > 512) return;

    // Verify draw date is actually due right now
    using DateIsLaterFn = uint8_t (__thiscall*)(const void* now_date, const void* target_date);
    bool draw_due = ((flg & 0x08u) != 0u) ||
                    (reinterpret_cast<DateIsLaterFn>(VA_COMP_DATE_IS_LATER)(
                        reinterpret_cast<const void*>(VA_COMP_GAME_DATE_NOW), rb + 4) == 0u);
    if (!draw_due) return;

    void* comp = *reinterpret_cast<void**>(sb + 0x18);
    if (!is_plausible_ptr(comp)) return;
    void** comp_vt = *reinterpret_cast<void***>(comp);
    if (!is_plausible_ptr(comp_vt)) return;
    if (reinterpret_cast<uintptr_t>(comp_vt[0x1CC / 4]) != VA_COMP_NOOP_VT1CC && (flg & 0x08u) == 0u) return;

    int32_t target_n = needed_end;
    int32_t total_req = comp_cup_stage_sum_css_rounds(*reinterpret_cast<void**>(sb + 0x1C));
    if (total_req > target_n && total_req <= 512) target_n = total_req;
    comp_cup_stage_apply_topup(c->stage, target_n, false, "do_draw_save_rescue");
}

static void __fastcall hook_cup_stage_do_draw(void* stage, void* /*edx*/, void* round_settings) {
    if (is_plausible_ptr(stage) && is_plausible_ptr(round_settings)) {
        const uint8_t* rb = reinterpret_cast<const uint8_t*>(round_settings);
        if ((rb[0x4C] & 0x01u) != 0u && *reinterpret_cast<const int16_t*>(rb + 0x2A) > 0) {
            const int32_t needed_end = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(rb + 0x2C))
                                     + static_cast<int32_t>(*reinterpret_cast<const int16_t*>(rb + 0x2A));
            const int16_t actual_n = *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(stage) + 0x24);
            if (actual_n > 0 && actual_n < needed_end) {
                CupDoDrawGuardCtx ctx{ stage, round_settings };
                run_guarded_call(&comp_cup_do_draw_inner, &ctx);
            }
        }
    }
    if (g_orig_cup_stage_do_draw) g_orig_cup_stage_do_draw(stage, round_settings);
}

static inline bool comp_match_info_check_oob_live(void* match_info, uint32_t side_arg, void* stage, const char* tag) {
    const uint8_t side = static_cast<uint8_t>(side_arg & 0xFFu);
    if ((side != 0u && side != 1u) || !is_plausible_ptr(match_info)) return false;
    const int16_t idx = *reinterpret_cast<const int16_t*>(
        reinterpret_cast<const uint8_t*>(match_info) + static_cast<size_t>(side) * 8u);
    if (idx < 0) return false;
    bool has_ptr = false;
    int16_t n_teams = 0;
    if (is_plausible_ptr(stage)) {
        const uint8_t* sb = reinterpret_cast<const uint8_t*>(stage);
        has_ptr = is_plausible_ptr(*reinterpret_cast<void* const*>(sb + 0x20));
        n_teams = *reinterpret_cast<const int16_t*>(sb + 0x24);
    }
    if (comp_cup_stage_match_slot_oob_pure(side, idx, n_teams, has_ptr)) {
        uint32_t hits = ++g_comp_stats.cup_slot_oob_guards;
        if (hits <= 16u) {
            log_newgame_diag(
                "CUP_MATCH_SLOT_OOB_GUARD #%u (%s): side=%u slot=%d >= num_teams=%d (has_ptr=%d) -> returning NULL",
                hits, tag, static_cast<unsigned>(side),
                static_cast<int>(idx), static_cast<int>(n_teams), has_ptr ? 1 : 0);
        }
        return true;
    }
    return false;
}

static void* __fastcall hook_match_info_get_team_a(void* match_info, void* /*edx*/, uint32_t side_arg, void* stage) {
    if (comp_match_info_check_oob_live(match_info, side_arg, stage, "0x00B3BCE0")) return nullptr;
    return g_orig_match_info_get_team_a ? g_orig_match_info_get_team_a(match_info, side_arg, stage) : nullptr;
}

static void* __fastcall hook_match_info_get_team_b(void* match_info, void* /*edx*/, uint32_t side_arg, void* stage) {
    if (comp_match_info_check_oob_live(match_info, side_arg, stage, "0x00B3BDB0")) return nullptr;
    return g_orig_match_info_get_team_b ? g_orig_match_info_get_team_b(match_info, side_arg, stage) : nullptr;
}

static void install_comp_cup_underflow_crash_guards() {
    static const uint8_t exp_build[7] = { 0x6A, 0xFF, 0x68, 0x48, 0xED, 0xDE, 0x00 };
    g_orig_cup_stage_build_rounds = reinterpret_cast<CupStageBuildRoundsFn>(
        install_hook(VA_CUP_STAGE_BUILD_ROUNDS, exp_build, sizeof(exp_build),
                     reinterpret_cast<void*>(&hook_cup_stage_build_rounds), true));
    g_comp_cup_build_hook_ok = (g_orig_cup_stage_build_rounds != nullptr);

    static const uint8_t exp_draw[6] = { 0x64, 0xA1, 0x00, 0x00, 0x00, 0x00 };
    g_orig_cup_stage_do_draw = reinterpret_cast<CupStageDoDrawFn>(
        install_hook(VA_CUP_STAGE_DO_DRAW, exp_draw, sizeof(exp_draw),
                     reinterpret_cast<void*>(&hook_cup_stage_do_draw), true));
    g_comp_cup_draw_hook_ok = (g_orig_cup_stage_do_draw != nullptr);

    static const uint8_t exp_collect[6] = { 0x83, 0xEC, 0x10, 0x53, 0x55, 0x56 };
    g_orig_cup_stage_collect_teams = reinterpret_cast<CupStageCollectTeamsFn>(
        install_hook(VA_CUP_STAGE_COLLECT_TEAMS, exp_collect, sizeof(exp_collect),
                     reinterpret_cast<void*>(&hook_cup_stage_collect_teams), true));
    g_comp_cup_collect_hook_ok = (g_orig_cup_stage_collect_teams != nullptr);

    static const uint8_t exp_mi[6] = { 0x8A, 0x44, 0x24, 0x04, 0x3C, 0x02 };
    g_orig_match_info_get_team_a = reinterpret_cast<MatchInfoGetTeamFn>(
        install_hook(VA_MATCH_INFO_GET_TEAM_A, exp_mi, sizeof(exp_mi),
                     reinterpret_cast<void*>(&hook_match_info_get_team_a), true));
    g_comp_mi_get_a_hook_ok = (g_orig_match_info_get_team_a != nullptr);

    g_orig_match_info_get_team_b = reinterpret_cast<MatchInfoGetTeamFn>(
        install_hook(VA_MATCH_INFO_GET_TEAM_B, exp_mi, sizeof(exp_mi),
                     reinterpret_cast<void*>(&hook_match_info_get_team_b), true));
    g_comp_mi_get_b_hook_ok = (g_orig_match_info_get_team_b != nullptr);
}

// ============================================================================
// 21F: Gated Live-Engine UEFA-55 National Squad Forensic Auditor
//      Active ONLY when FM2006_AUDIT_UEFA55_NT=1 (0 overhead/files when unset).
// ============================================================================
using NtSelectSquadFn = void (__thiscall*)(void* nt_mgr, void* team, void* a2, void* a3, uint32_t a4);
static NtSelectSquadFn g_orig_nt_select_squad = nullptr;

static bool comp_is_key_audit_nat(int32_t uid) {
    return uid == 802 || uid == 68002127 || uid == 68002128 || uid == 68002129 || uid == 794 || uid == 757;
}

static int comp_sum_nat_pool_tier(const uint8_t* nb, int tier) {
    // Verified from 0x00B1DC9B..0x00B1DEF7: 3 tiers (0=Senior,1=U21,2=U19), 4 pos buckets x 0x14 bytes, count at +0x08
    int sum = 0;
    for (int pos = 0; pos < 4; ++pos) {
        int8_t c = *reinterpret_cast<const int8_t*>(nb + 0x1C0 + tier * 0x50 + pos * 0x14 + 8);
        if (c > 0) sum += static_cast<int>(c);
    }
    return sum;
}

static void __cdecl comp_ensure_uefa55_day1_squads_inner(void* raw_nt_mgr) {
    if (!is_plausible_ptr(raw_nt_mgr)) return;
    auto get_fn = reinterpret_cast<TcGetTeamFn>(VA_TC_GET_TEAM);
    NtSelectSquadFn sel_fn = g_orig_nt_select_squad
        ? g_orig_nt_select_squad
        : reinterpret_cast<NtSelectSquadFn>(0x00B21410u);

    uint32_t backfilled = 0u;
    static const struct { int32_t ttype; int pool_tier; } kTiers[3] = {
        { FM_TEAM_TYPE_SENIOR, 0 },
        { FM_TEAM_TYPE_U21,    1 },
        { FM_TEAM_TYPE_U19,    2 },
    };
    for (int i = 0; i < COMP_UEFA55_COUNT; ++i) {
        if (era_is_nation_dormant_live(kCompUefa55NatUids[i])) continue;
        void* nat = find_nation_by_uid(static_cast<uint32_t>(kCompUefa55NatUids[i]));
        if (!is_plausible_ptr(nat)) continue;
        const uint8_t* nb = reinterpret_cast<const uint8_t*>(nat);
        if (nb[0xE8] == 0u || !is_plausible_ptr(*reinterpret_cast<void* const*>(nb + 0xC8))) continue; // skip dormant non-FIFA nations
        for (int t = 0; t < 3; ++t) {
            void* tm = get_fn(nat, kTiers[t].ttype);
            if (!is_plausible_ptr(tm)) continue;
            uint8_t* tb = reinterpret_cast<uint8_t*>(tm);
            if ((tb[0x52] & 0x01u) != 0u) continue; // respect genuine user-locked/inactive flag
            int sq = static_cast<int>(*reinterpret_cast<const int16_t*>(tb + 0x88));
            int pl = comp_sum_nat_pool_tier(nb, kTiers[t].pool_tier);
            if (comp_needs_day1_squad_backfill_pure(kTiers[t].ttype, sq, pl)) {
                sel_fn(raw_nt_mgr, tm, nullptr, nullptr, 0u);
                int sq_after = static_cast<int>(*reinterpret_cast<const int16_t*>(tb + 0x88));
                ++backfilled;
                log_newgame_diag("UEFA55_DAY1_SQUAD_BACKFILL: nat=%d ttype=%d pool=%d sq:%d->%d",
                                 kCompUefa55NatUids[i], kTiers[t].ttype, pl, sq, sq_after);
            }
        }
    }
    if (backfilled > 0u) {
        log_newgame_diag("UEFA55_DAY1_SQUAD_BACKFILL_TOTAL: %u teams populated on Day 1", backfilled);
    }
}

struct SelectSquadLogCtx {
    void*   team;
    int32_t nat_uid;
    int32_t team_type;
    int16_t sq_cnt;
    uint8_t f52;
    uint8_t sel150;
    uint8_t f16a;
    int32_t n10c;
    int     pool_s;
    int     pool_21;
    int     pool_19;
    bool    interesting;
};

static void __cdecl comp_read_select_squad_ctx_inner(void* raw) {
    auto* c = reinterpret_cast<SelectSquadLogCtx*>(raw);
    c->interesting = false;
    if (!is_plausible_ptr(c->team)) return;
    const uint8_t* tb = reinterpret_cast<const uint8_t*>(c->team);
    if (tb[0x40] != 1u) return;
    void* nat = *reinterpret_cast<void* const*>(tb + 0x38);
    if (!is_plausible_ptr(nat)) return;
    c->nat_uid = call_get_uid(nat);
    if (!comp_is_key_audit_nat(c->nat_uid)) return;
    c->interesting = true;
    c->team_type = *reinterpret_cast<const int32_t*>(tb + 0x3C);
    c->sq_cnt    = *reinterpret_cast<const int16_t*>(tb + 0x88);
    c->f52       = tb[0x52];
    c->sel150    = tb[0x150];
    const uint8_t* nb = reinterpret_cast<const uint8_t*>(nat);
    c->f16a    = nb[0x16A];
    c->n10c    = *reinterpret_cast<const int32_t*>(nb + 0x10C);
    c->pool_s  = comp_sum_nat_pool_tier(nb, 0);
    c->pool_21 = comp_sum_nat_pool_tier(nb, 1);
    c->pool_19 = comp_sum_nat_pool_tier(nb, 2);
}

static void __fastcall hook_audit_nt_select_squad(void* nt_mgr, void* /*edx*/,
                                                  void* team, void* a2, void* a3, uint32_t a4) {
    era_timeline_capture_nt_mgr_live(nt_mgr);
    ++g_u55_audit.select_squad_calls;
    SelectSquadLogCtx pre{};
    pre.team = team;
    run_guarded_call(&comp_read_select_squad_ctx_inner, &pre);
    if (g_orig_nt_select_squad) g_orig_nt_select_squad(nt_mgr, team, a2, a3, a4);
    if (pre.interesting) {
        SelectSquadLogCtx post{};
        post.team = team;
        run_guarded_call(&comp_read_select_squad_ctx_inner, &post);
        uint16_t yr  = *reinterpret_cast<const volatile uint16_t*>(VA_GAME_YEAR_U16);
        uint16_t doy = *reinterpret_cast<const volatile uint16_t*>(0x014EAB38u);
        log_newgame_diag(
            "U55_SELECT_SQUAD: yr=%u doy=%u nat=%d ttype=%d | sq:%d->%d | f52:0x%02X->0x%02X | sel150:%u->%u | f16a=0x%02X n10c=%d pool=%d/%d/%d | a2=%p a3=%p a4=%u",
            static_cast<unsigned>(yr), static_cast<unsigned>(doy),
            pre.nat_uid, pre.team_type,
            static_cast<int>(pre.sq_cnt), static_cast<int>(post.sq_cnt),
            static_cast<unsigned>(pre.f52), static_cast<unsigned>(post.f52),
            static_cast<unsigned>(pre.sel150), static_cast<unsigned>(post.sel150),
            static_cast<unsigned>(pre.f16a), pre.n10c,
            pre.pool_s, pre.pool_21, pre.pool_19, a2, a3, a4);
    }
}

struct Uefa55DumpArg {
    const char* phase_tag;
    bool        append_file;
};

static void __cdecl comp_dump_uefa55_live_audit_inner(void* raw) {
    auto* arg = reinterpret_cast<Uefa55DumpArg*>(raw);
    init_exe_dir_only();
    char path[MAX_PATH * 2];
    if (g_exe_dir[0]) snprintf(path, sizeof(path), "%s\\uefa55_nt_audit.log", g_exe_dir);
    else              snprintf(path, sizeof(path), "uefa55_nt_audit.log");

    FILE* f = fopen(path, arg->append_file ? "ab" : "wb");
    if (!f) return;

    const uint16_t yr  = *reinterpret_cast<const volatile uint16_t*>(VA_GAME_YEAR_U16);
    const uint16_t doy = *reinterpret_cast<const volatile uint16_t*>(0x014EAB38u);
    const uint32_t veh = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0));

    fprintf(f, "========================================================================\n");
    fprintf(f, "UEFA55 LIVE NT AUDIT [%s] yr=%u doy=%u VEH_FAULTS=%u\n",
            arg->phase_tag ? arg->phase_tag : "?", static_cast<unsigned>(yr), static_cast<unsigned>(doy), veh);
    fprintf(f, "HOOKS: keep_calls=%u orig1=%u staff=%u kept_u55(sen=%u u21=%u u19=%u) veh=%u | "
               "early(no_pd=%u no_nat=%u play=%u not55=%u vtbad=%u pol0=%u)\n",
            g_u55_audit.keep_calls, g_u55_audit.keep_orig1, g_u55_audit.keep_staff_kept,
            g_u55_audit.keep_kept_sen, g_u55_audit.keep_kept_u21, g_u55_audit.keep_kept_u19,
            g_u55_audit.keep_veh_faults,
            g_u55_audit.keep_no_pd, g_u55_audit.keep_no_nat, g_u55_audit.keep_playable_skip,
            g_u55_audit.keep_not_uefa55, g_u55_audit.keep_pd_vt_bad, g_u55_audit.keep_policy_0);
    fprintf(f, "HOOKS: pool_filter_calls=%u bypasses=%u | nt_init_calls=%u | select_squad_calls=%u\n",
            g_u55_audit.pool_filter_calls, g_u55_audit.pool_filter_bypasses,
            g_u55_audit.nt_init_calls, g_u55_audit.select_squad_calls);

    // Check live comp 131306 branding & continent UID
    DbTable* comp_db = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
    if (is_plausible_ptr(comp_db)) {
        void* c131306 = hook_find_by_uid(comp_db, nullptr, 131306);
        if (is_plausible_ptr(c131306)) {
            char cname[96] = {};
            read_comp_best_name(c131306, cname, sizeof(cname));
            void* cont = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(c131306) + 0x54);
            int32_t cont_uid = is_plausible_ptr(cont) ? call_get_uid(cont) : 0;
            fprintf(f, "COMP_131306: name='%s' cont_uid=%d (3=UEFA)\n", cname, cont_uid);
        }
    }

    // Single pass over g_PERSON_DB (0x014EAA54) to count loaded players per UEFA-55 nation (Total, Sen, U21, U19)
    uint32_t ppl_tot[COMP_UEFA55_COUNT] = {};
    uint32_t ppl_sen[COMP_UEFA55_COUNT] = {};
    uint32_t ppl_u21[COMP_UEFA55_COUNT] = {};
    uint32_t ppl_u19[COMP_UEFA55_COUNT] = {};
    uint8_t* db_base = reinterpret_cast<uint8_t*>(VA_DATABASE_INST);
    DbTable* pers_db = *reinterpret_cast<DbTable**>(db_base + 0x34);
    if (is_plausible_ptr(pers_db) && is_plausible_ptr(pers_db->arr) && is_plausible_ptr(pers_db->arr->data)) {
        StepArray* parr = pers_db->arr;
        int32_t p_cnt = parr->count;
        using GetPtrFn = void*   (__thiscall*)(void*);
        using GetAgeFn = uint8_t (__thiscall*)(void*, uint32_t);
        for (int32_t rid = 0; rid < p_cnt && p_cnt <= 2000000; ++rid) {
            void* p = get_array_elem(parr, rid);
            if (!is_plausible_ptr(p)) continue;
            void** vt = *reinterpret_cast<void***>(p);
            if (!is_plausible_ptr(vt)) continue;
            uintptr_t f_pd  = reinterpret_cast<uintptr_t>(vt[0x26C / 4]);
            uintptr_t f_nat = reinterpret_cast<uintptr_t>(vt[0xB0 / 4]);
            uintptr_t f_age = reinterpret_cast<uintptr_t>(vt[0x6C / 4]);
            if (f_pd < 0x00401000u || f_pd > 0x01000000u ||
                f_nat < 0x00401000u || f_nat > 0x01000000u ||
                f_age < 0x00401000u || f_age > 0x01000000u) continue;
            void* pd = reinterpret_cast<GetPtrFn>(f_pd)(p);
            if (!is_plausible_ptr(pd)) continue;
            void* pnat = reinterpret_cast<GetPtrFn>(f_nat)(p);
            if (!is_plausible_ptr(pnat)) continue;
            int nidx = comp_uefa55_nat_index_pure(call_get_uid(pnat));
            if (nidx < 0) continue;
            uint8_t age = reinterpret_cast<GetAgeFn>(f_age)(p, 0u);
            ++ppl_tot[nidx];
            if (age <= 19u)      ++ppl_u19[nidx];
            if (age <= 21u)      ++ppl_u21[nidx];
            if (age >= 16u && age <= 40u) ++ppl_sen[nidx];
        }
    }

    auto get_fn = reinterpret_cast<TcGetTeamFn>(VA_TC_GET_TEAM);
    using GetMgrFn = void* (__thiscall*)(void*, uint8_t);
    auto get_mgr = reinterpret_cast<GetMgrFn>(0x00A1E1D0u);

    int sen_nonempty = 0, u21_nonempty = 0, u19_nonempty = 0;
    fprintf(f, "UID      | NAME                 | REP  | P | E8 | 16A  | N10C  | PPL(T/S/21/19)      | POOL(S/21/19) | SEN(sq/f52/s150/mgr/stad)      | U21(sq/f52/mgr) | U19(sq/f52/mgr)\n");

    // Save pointers for the 6 comparison nations: SVK(794), BIH(757), SRB(802), MNE(68002127), KOS(68002128), GIB(68002129)
    static const int32_t kCmpUids[6] = { 794, 757, 802, 68002127, 68002128, 68002129 };
    static const char*   kCmpTags[6] = { "SVK", "BIH", "SRB", "MNE", "KOS", "GIB" };
    void* cmp_nats[6] = {};
    void* cmp_stms[6] = {};

    for (int i = 0; i < COMP_UEFA55_COUNT; ++i) {
        int32_t uid = kCompUefa55NatUids[i];
        void* nat = find_nation_by_uid(static_cast<uint32_t>(uid));
        if (!is_plausible_ptr(nat)) {
            fprintf(f, "%-8d | MISSING\n", uid);
            continue;
        }
        const uint8_t* nb = reinterpret_cast<const uint8_t*>(nat);
        char nname[64] = {};
        read_nation_best_name(nat, nname, sizeof(nname));
        int16_t rep   = *reinterpret_cast<const int16_t*>(nb + 0xFC);
        uint8_t play  = nb[0xFF];
        uint8_t e8    = nb[0xE8];
        uint8_t f16a  = nb[0x16A];
        int32_t n10c  = *reinterpret_cast<const int32_t*>(nb + 0x10C);
        int ps        = comp_sum_nat_pool_tier(nb, 0);
        int p21       = comp_sum_nat_pool_tier(nb, 1);
        int p19       = comp_sum_nat_pool_tier(nb, 2);

        void* ts  = get_fn(nat, FM_TEAM_TYPE_SENIOR);
        void* t21 = get_fn(nat, FM_TEAM_TYPE_U21);
        void* t19 = get_fn(nat, FM_TEAM_TYPE_U19);

        auto read_tm = [&](void* tm, int& sq, uint8_t& f52, uint8_t& s150, int& mgr, int32_t& suid) {
            sq = -1; f52 = 0; s150 = 0; mgr = 0; suid = 0;
            if (!is_plausible_ptr(tm)) return;
            const uint8_t* tb = reinterpret_cast<const uint8_t*>(tm);
            sq   = static_cast<int>(*reinterpret_cast<const int16_t*>(tb + 0x88));
            f52  = tb[0x52];
            s150 = tb[0x150];
            mgr  = is_plausible_ptr(get_mgr(tm, 1u)) ? 1 : 0;
            void* st = *reinterpret_cast<void* const*>(tb + 0x68);
            suid = is_plausible_ptr(st) ? call_get_uid(st) : 0;
        };

        int s_sq, u21_sq, u19_sq, s_mgr, u21_mgr, u19_mgr;
        uint8_t s_52, u21_52, u19_52, s_150, u21_150, u19_150;
        int32_t s_st, u21_st, u19_st;
        read_tm(ts,  s_sq,   s_52,   s_150,   s_mgr,   s_st);
        read_tm(t21, u21_sq, u21_52, u21_150, u21_mgr, u21_st);
        read_tm(t19, u19_sq, u19_52, u19_150, u19_mgr, u19_st);

        if (s_sq > 0)   ++sen_nonempty;
        if (u21_sq > 0) ++u21_nonempty;
        if (u19_sq > 0) ++u19_nonempty;

        fprintf(f, "%-8d | %-20.20s | %4d | %u | %2u | 0x%02X | %5d | %4u/%4u/%3u/%3u | %3d/%3d/%3d   | %2d/0x%02X/%2u/m%d/st%-7d | %2d/0x%02X/m%d      | %2d/0x%02X/m%d\n",
                uid, nname, static_cast<int>(rep), static_cast<unsigned>(play),
                static_cast<unsigned>(e8), static_cast<unsigned>(f16a), n10c,
                ppl_tot[i], ppl_sen[i], ppl_u21[i], ppl_u19[i],
                ps, p21, p19,
                s_sq, static_cast<unsigned>(s_52), static_cast<unsigned>(s_150), s_mgr, s_st,
                u21_sq, static_cast<unsigned>(u21_52), u21_mgr,
                u19_sq, static_cast<unsigned>(u19_52), u19_mgr);

        for (int k = 0; k < 6; ++k) {
            if (uid == kCmpUids[k]) {
                cmp_nats[k] = nat;
                cmp_stms[k] = ts;
            }
        }
    }
    fprintf(f, "SUMMARY [%s]: Senior non-empty=%d/55 | U-21 non-empty=%d/55 | U-19 non-empty=%d/55\n",
            arg->phase_tag ? arg->phase_tag : "?", sen_nonempty, u21_nonempty, u19_nonempty);

    // Side-by-side raw memory diff: NATION (+0x40..+0x1C0) & Senior TEAM_NAT (+0x30..+0x160)
    fprintf(f, "--- SIDE-BY-SIDE NATION MEM DIFF (SVK, BIH vs SRB, MNE, KOS, GIB) ---\n");
    for (int off = 0x40; off < 0x1C0; off += 4) {
        uint32_t v[6] = {};
        for (int k = 0; k < 6; ++k) {
            if (is_plausible_ptr(cmp_nats[k]))
                v[k] = *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(cmp_nats[k]) + off);
        }
        // Print offset if any scalar field differs in pattern between working(0,1) and broken(2..5)
        bool all_same = true;
        for (int k = 1; k < 6; ++k) if (v[k] != v[0]) all_same = false;
        // Skip obvious distinct heap pointers (> 0x01000000 and < 0x7FFF0000) unless one is NULL and another is non-NULL
        bool all_ptr = true;
        for (int k = 0; k < 6; ++k) if (!(v[k] >= 0x01000000u && v[k] < 0x7FFF0000u)) all_ptr = false;
        if (!all_same && !all_ptr) {
            fprintf(f, "  NAT+0x%03X: SVK=%08X BIH=%08X | SRB=%08X MNE=%08X KOS=%08X GIB=%08X\n",
                    off, v[0], v[1], v[2], v[3], v[4], v[5]);
        }
    }
    fprintf(f, "--- SIDE-BY-SIDE SENIOR TEAM_NAT MEM DIFF (SVK, BIH vs SRB, MNE, KOS, GIB) ---\n");
    for (int off = 0x30; off < 0x160; off += 4) {
        uint32_t v[6] = {};
        for (int k = 0; k < 6; ++k) {
            if (is_plausible_ptr(cmp_stms[k]))
                v[k] = *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(cmp_stms[k]) + off);
        }
        bool all_same = true;
        for (int k = 1; k < 6; ++k) if (v[k] != v[0]) all_same = false;
        bool all_ptr = true;
        for (int k = 0; k < 6; ++k) if (!(v[k] >= 0x01000000u && v[k] < 0x7FFF0000u)) all_ptr = false;
        if (!all_same && !all_ptr) {
            fprintf(f, "  TM +0x%03X: SVK=%08X BIH=%08X | SRB=%08X MNE=%08X KOS=%08X GIB=%08X\n",
                    off, v[0], v[1], v[2], v[3], v[4], v[5]);
        }
    }
    (void)kCmpTags;

    if (arg->phase_tag && strcmp(arg->phase_tag, "SEP05_POST_MD1") == 0) {
        if (g_comp_audit_nl_md1_cb) g_comp_audit_nl_md1_cb(f);
        fprintf(f, "UEFA55_NT_AUDIT_SEP04_COMPLETE\n");
    }
    fflush(f);
    fclose(f);
}

static void comp_dump_uefa55_live_audit(const char* phase_tag, bool append_file) {
    Uefa55DumpArg arg{ phase_tag, append_file };
    run_guarded_call(&comp_dump_uefa55_live_audit_inner, &arg);
}

static void comp_uefa55_audit_on_day_tick() {
    if (!g_audit_uefa55_nt_env || !g_u55_audit.day1_dumped) return;
    const uint16_t yr  = *reinterpret_cast<const volatile uint16_t*>(VA_GAME_YEAR_U16);
    const uint16_t doy = *reinterpret_cast<const volatile uint16_t*>(0x014EAB38u);
    if (yr < 2024u) return;
    const bool leap = ((yr % 4u) == 0u && ((yr % 100u) != 0u || (yr % 400u) == 0u));
    const uint16_t sep02 = leap ? 245u : 244u;
    const uint16_t sep05 = leap ? 248u : 247u;
    if (!g_u55_audit.sep02_dumped && doy >= sep02 && doy < sep05) {
        g_u55_audit.sep02_dumped = 1u;
        comp_dump_uefa55_live_audit("SEP02_PRE_MD1", true);
    }
    if (!g_u55_audit.sep05_dumped && doy >= sep05) {
        g_u55_audit.sep05_dumped = 1u;
        comp_dump_uefa55_live_audit("SEP05_POST_MD1", true);
    }
}

static void install_comp_integrity_hooks() {
    if (g_comp_hooks_installed) return;
    g_comp_hooks_installed = true;
    comp_integrity_load_config();
    g_comp_stats.lnc_v42_entries_found = count_v42_lnc_rules_on_disk();

    {
        char ev[8] = {};
        if (GetEnvironmentVariableA("FM2006_AUDIT_UEFA55_NT", ev, sizeof(ev)) > 0 && ev[0] == '1') {
            g_audit_uefa55_nt_env = true;
            g_hook_comp_day_tick_cb = &comp_uefa55_audit_on_day_tick;
            static const uint8_t exp_sel[7] = { 0x6A, 0xFF, 0x68, 0x12, 0xD6, 0xDE, 0x00 };
            g_orig_nt_select_squad = reinterpret_cast<NtSelectSquadFn>(
                install_hook(0x00B21410u, exp_sel, sizeof(exp_sel),
                             reinterpret_cast<void*>(&hook_audit_nt_select_squad), true));
            log_newgame_diag("FM2006_AUDIT_UEFA55_NT=1 ENABLED (select_squad_hook=%d)",
                             g_orig_nt_select_squad ? 1 : 0);
        }
    }

    // Always install universal domestic cup underflow & OOB crash guards (crash bugfix, never opt-in)
    install_comp_cup_underflow_crash_guards();

    if (!g_comp_cfg.enabled) {
        log_newgame_diag("CompAudit (v42): disabled via [CompAudit] enabled=0 / env (cup_guard=%d/%d/%d/%d active)",
                         g_comp_cup_build_hook_ok ? 1 : 0, g_comp_cup_draw_hook_ok ? 1 : 0,
                         g_comp_mi_get_a_hook_ok ? 1 : 0, g_comp_mi_get_b_hook_ok ? 1 : 0);
        return;
    }

    if (g_comp_cfg.fix_youth_comp_teams) {
        // Verified 9-byte prologue at COMP::fill_teams (0x00ACDEF0):
        //   53 8B 5C 24 08 66 8B 43 08
        static const uint8_t exp_fill[9] = { 0x53, 0x8B, 0x5C, 0x24, 0x08, 0x66, 0x8B, 0x43, 0x08 };
        g_orig_comp_fill_teams = reinterpret_cast<CompFillTeamsFn>(
            install_hook(VA_COMP_FILL_TEAMS, exp_fill, sizeof(exp_fill),
                         reinterpret_cast<void*>(&hook_comp_fill_teams), true));
        g_comp_fill_hook_ok = (g_orig_comp_fill_teams != nullptr);
    }

    if (g_comp_cfg.fix_stale_holders) {
        g_comp_holders_hook_ok = install_client_comp_holders_hook();
    }

    if (g_comp_cfg.keep_nt_staff) {
        // Verified 8-byte prologue at DATABASE::must_keep_person (0x009E5A90):
        //   83 EC 18 56 8B 74 24 20
        static const uint8_t exp_keep[8] = { 0x83, 0xEC, 0x18, 0x56, 0x8B, 0x74, 0x24, 0x20 };
        g_orig_db_must_keep_person = reinterpret_cast<DbMustKeepPersonFn>(
            install_hook(VA_DB_MUST_KEEP_PERSON, exp_keep, sizeof(exp_keep),
                         reinterpret_cast<void*>(&hook_db_must_keep_person), true));
        g_comp_nt_staff_hook_ok = (g_orig_db_must_keep_person != nullptr);

        // Verified 6-byte prologue at NATION::remove_staff (0x00A4AC70):
        //   51 53 8B 5C 24 14 (fixes missing JOB_SCOUT=14 detach from TEAM_NAT+0x90)
        static const uint8_t exp_nrm[6] = { 0x51, 0x53, 0x8B, 0x5C, 0x24, 0x14 };
        g_orig_nation_remove_staff = reinterpret_cast<NationRemoveStaffFn>(
            install_hook(VA_NATION_REMOVE_STAFF, exp_nrm, sizeof(exp_nrm),
                         reinterpret_cast<void*>(&hook_nation_remove_staff), true));
        g_comp_nt_remove_hook_ok = (g_orig_nation_remove_staff != nullptr);
    }

    // UEFA-55 National Team Pool Filter (0x00B1A360, 5B: 57 8B 7C 24 0C) & Pre-Init Youth/Flag/Stadium Hook (0x00B21B50, 6B: 55 8B EC 83 E4 F8)
    {
        static const uint8_t exp_pool[5] = { 0x57, 0x8B, 0x7C, 0x24, 0x0C };
        g_orig_nt_small_pool_filter = reinterpret_cast<NtSmallPoolFilterFn>(
            install_hook(VA_NT_SMALL_POOL_FILTER, exp_pool, sizeof(exp_pool),
                         reinterpret_cast<void*>(&hook_nt_small_pool_filter), true));
        g_comp_nt_pool_hook_ok = (g_orig_nt_small_pool_filter != nullptr);

        static const uint8_t exp_ntinit[6] = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
        g_orig_nt_mgr_init_squads = reinterpret_cast<NtMgrInitSquadsFn>(
            install_hook(VA_NT_MGR_INIT_SQUADS, exp_ntinit, sizeof(exp_ntinit),
                         reinterpret_cast<void*>(&hook_nt_mgr_init_squads), true));
        g_comp_nt_init_hook_ok = (g_orig_nt_mgr_init_squads != nullptr);
    }

    log_newgame_diag(
        "CompAudit (Module 21 v42+v073) installed: youth_fill=%d stale_holders=%d keep_nt_staff=%d nt_pool=%d nt_init=%d cup_guard=%d/%d/%d/%d/%d nat_ru=%d audit=%d lnc_v42=%u",
        g_comp_fill_hook_ok ? 1 : 0,
        g_comp_holders_hook_ok ? 1 : 0,
        g_comp_nt_staff_hook_ok ? 1 : 0,
        g_comp_nt_pool_hook_ok ? 1 : 0,
        g_comp_nt_init_hook_ok ? 1 : 0,
        g_comp_cup_build_hook_ok ? 1 : 0,
        g_comp_cup_draw_hook_ok ? 1 : 0,
        g_comp_cup_collect_hook_ok ? 1 : 0,
        g_comp_mi_get_a_hook_ok ? 1 : 0,
        g_comp_mi_get_b_hook_ok ? 1 : 0,
        g_comp_cfg.fix_nation_ru_names ? 1 : 0,
        g_comp_cfg.comp_audit_log ? 1 : 0,
        g_comp_stats.lnc_v42_entries_found);
}
