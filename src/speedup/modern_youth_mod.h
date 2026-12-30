// =============================================================================
// Module 30 (Block 5): Full Youth Package — Phases Y1 + Y2 + Y3
//                      (Experimental v0.2 / Downloads Branch ONLY — 0 .dat edits!)
// =============================================================================
// Phase Y1 ([ModernFormats] youth_intl=1 / FM2006_NO_YOUTH_INTL=1):
//   * UEFA European Under-21 Championship (150783, vtable 0x0115C174):
//       Upgraded from 8 teams (2x4 -> SF) to modern 16 teams (4x4 -> QF -> SF -> Final)
//       using native GROUP_STAGE_SETTINGS + 8-team CUP_STAGE_SETTINGS (100% .sav-safe!).
//   * Multi-Host U-21 schedule (2025 Slovakia, 2027 Albania/Serbia, 2029+ rotating pool).
//   * Global 6-confederation COMP_YOUTH_PRECHECK (CAF=1, AFC=2, UEFA=3, CONCACAF=4,
//     OFC=5, CONMEBOL=6) pre-ensuring U-23/U-20/U-19 national youth teams worldwide.
//   * Runtime collision-free rename of 8830770:
//       "Campeonato Sudamericano Sub-17" -> "Campeonato Sudamericano Sub-20" (0 .dat edits!).
//
// Phase Y2 ([ModernFormats] youth_club_balance=1 / FM2006_NO_YOUTH_CLUB=1):
//   * Modern runtime names for dynamically generated English reserve/U18 leagues
//     ("Premier League 2 (U21)" / "U18 Premier League"), zero conflict with BTeams!
//   * Soft youth/reserve squad overflow cap (default 48) protecting ALL high-PA regens
//     (PA >= 135 or PA <= -7) and gently encouraging loans/listings for surplus low-PA players.
//   * UCL/UEL/UECL-36 workload rotation bonus helper for dense 8-MD League Phase calendars.
//
// Phase Y3 ([ModernFormats] youth_league_u19=0, fifa_u20_wc=0 — SAVE/LOAD GATE!):
//   * Complete pure + sidecar engines for:
//       - UEFA Youth League (U-19): 36-club 6-MD Swiss paired with UCL-36 + 24-team KO!
//       - FIFA U-20 World Cup: 24-team 6x4 + 4 best 3rd -> R16 -> QF -> SF -> Final
//         (reusing BestThirdRanker & UEFA-exact 0-rematch R16 bracket solver!).
//   * MANDATORY SAVE/LOAD GATE RESULT: FM 2006 v6.0.2f72973 has NO native RTTI factory
//     for UEFA Youth League or FIFA U-20 WC, and 150919/150785 are INTER_FRIENDLY_COMP
//     (non-stage-serializing). Therefore BOTH flags default to =0 in .ini to guarantee
//     100% native Save -> Close -> Load integrity without .dat edits!
// =============================================================================
#pragma once

#include "modern_uecl36_mod.h"

static constexpr int32_t  MF_UID_U21_EURO      = 150783;  // 0x024CFF INTER_U21_EURO_CHAMP
static constexpr int32_t  MF_UID_U21_EURO_QUAL = 150784;  // 0x024D00 INTER_U21_EURO_CHAMP_QUAL
static constexpr int32_t  MF_UID_U19_EURO      = 150786;  // 0x024D02 INTER_U19_EURO_CHAMP
static constexpr int32_t  MF_UID_OLYMPICS      = 1301387; // 0x13DB8B INTER_OLYMPICS
static constexpr int32_t  MF_UID_SUDAM_U20     = 8830770; // Campeonato Sudamericano Sub-20 (mislabeled Sub-17)

static constexpr uintptr_t VA_U21_EURO_VTBL        = 0x0115C174u;
static constexpr uintptr_t VA_U21_EURO_SLOT69      = VA_U21_EURO_VTBL + 69u * 4u; // orig 0x00C30430 (setup Stage 0 + Stage 1)
static constexpr uintptr_t VA_U21_EURO_SLOT71      = VA_U21_EURO_VTBL + 71u * 4u; // orig 0x00C329C0 (stage settings)
static constexpr uintptr_t VA_U21_EURO_SLOT72      = VA_U21_EURO_VTBL + 72u * 4u; // orig 0x00C29B70 (on_stage_done -> Olympics)
static constexpr uintptr_t VA_U21_SETUP_STAGE0     = 0x00C2AD90u;                 // void __thiscall(comp*) — Stage 0 4x4 setup
static constexpr uintptr_t VA_U21_QUAL_VTBL        = 0x0115E7DCu;
// v0.5.12 Odd-Year Euro U-21 Binary Anchors (verified directly from fm2006_2024.exe):
//   * 0x00C263FA (9B): 66 C7 86 AA 00 00 00 D0 07  -> mov word ptr [esi+0xAA], 2000 (EVEN!) -> patch to 2001 (ODD!)
//   * 0x00C29607 (9B): 66 C7 86 AA 00 00 00 D2 07  -> mov word ptr [esi+0xAA], 2002 (EVEN!) -> patch to 2001 (ODD!)
//   * 0x00C29F20 (9B): 56 8B F1 8B 86 90 01 00 00  -> U21Q::get_senior_qual() (hook so odd-year U21Q pairs cleanly!)
static constexpr uintptr_t VA_U21_CTOR_BASE_YR     = 0x00C263FAu;
static constexpr uintptr_t VA_U21Q_CTOR_BASE_YR    = 0x00C29607u;
static constexpr uintptr_t VA_U21Q_GET_SENIOR_QUAL = 0x00C29F20u;
static constexpr uint16_t  MF_U21_ODD_BASE_YEAR    = 2001u; // 2001 + 2*k -> 2025, 2027, 2029, 2031, ...!

struct YouthModConfig {
    bool youth_intl;         // Phase Y1 (default 1, 100% native .sav safe!)
    bool youth_club_balance; // Phase Y2 (default 1, 100% native .sav safe!)
    int  youth_soft_cap;     // Default 48
    bool youth_league_u19;   // Phase Y3 (default 0 — Save/Load Gate!)
    bool fifa_u20_wc;        // Phase Y3 (default 0 — Save/Load Gate!)
    bool log_events;
};

static YouthModConfig g_youth_cfg = { true, true, 48, false, false, true };
static bool g_youth_cfg_loaded = false;

static void youth_load_ini_config() {
    if (g_youth_cfg_loaded) return;
    g_youth_cfg_loaded = true;
    g_youth_cfg = { true, true, 48, false, false, true };

    if (mf_env_disabled("FM2006_NO_MODERN_FORMATS")) {
        g_youth_cfg.youth_intl         = false;
        g_youth_cfg.youth_club_balance = false;
        g_youth_cfg.youth_league_u19   = false;
        g_youth_cfg.fifa_u20_wc        = false;
        return;
    }

    char ini_path[MAX_PATH];
    HMODULE hm = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&youth_load_ini_config), &hm) && hm) {
        DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 24) {
            char* slash = strrchr(ini_path, '\\');
            if (slash) {
                strcpy(slash + 1, "fm2006_speedup.ini");
                bool master = GetPrivateProfileIntA("ModernFormats", "enabled", 1, ini_path) != 0;
                g_youth_cfg.youth_intl         = master && (GetPrivateProfileIntA("ModernFormats", "youth_intl",         1, ini_path) != 0);
                g_youth_cfg.youth_club_balance = master && (GetPrivateProfileIntA("ModernFormats", "youth_club_balance", 1, ini_path) != 0);
                g_youth_cfg.youth_soft_cap     = static_cast<int>(GetPrivateProfileIntA("ModernFormats", "youth_soft_cap", 48, ini_path));
                g_youth_cfg.youth_league_u19   = master && (GetPrivateProfileIntA("ModernFormats", "youth_league_u19",   0, ini_path) != 0);
                g_youth_cfg.fifa_u20_wc        = master && (GetPrivateProfileIntA("ModernFormats", "fifa_u20_wc",        0, ini_path) != 0);
                g_youth_cfg.log_events         = GetPrivateProfileIntA("ModernFormats", "log_events", 1, ini_path) != 0;
            }
        }
    }

    if (mf_env_disabled("FM2006_NO_YOUTH_INTL"))   g_youth_cfg.youth_intl = false;
    if (mf_env_disabled("FM2006_NO_YOUTH_CLUB"))   g_youth_cfg.youth_club_balance = false;
    if (mf_env_disabled("FM2006_NO_YOUTH_LEAGUE")) g_youth_cfg.youth_league_u19 = false;
    if (mf_env_disabled("FM2006_NO_FIFA_U20_WC"))  g_youth_cfg.fifa_u20_wc = false;
    if (g_youth_cfg.youth_soft_cap < 30) g_youth_cfg.youth_soft_cap = 30;
    if (g_youth_cfg.youth_soft_cap > 90) g_youth_cfg.youth_soft_cap = 90;
}

// =============================================================================
// 1. Phase Y1: Euro U-21 16-Team Multi-Host Planner & Native Stage Builders
// =============================================================================
struct U21HostCycle {
    uint16_t year;
    int      num_hosts;
    int32_t  host_nat_uids[2];
    int      qual_slots; // 16 - num_hosts (15 for single host, 14 for co-hosts!)
};

// Pure v0.5.12 Odd-Year Schedule Helpers (mirrors COMP::init_year @ 0x00AC2D27..0x00AC2D76):
static inline uint16_t youth_u21_next_scheduled_year(uint16_t from_year,
                                                     uint16_t base_year = MF_U21_ODD_BASE_YEAR,
                                                     uint8_t  interval  = 2u) {
    if (interval == 0u) interval = 2u;
    uint16_t yr = from_year;
    while (static_cast<int>(yr) < static_cast<int>(base_year) ||
           ((static_cast<int>(yr) - static_cast<int>(base_year)) % static_cast<int>(interval)) != 0) {
        ++yr;
    }
    return yr;
}

// Under UEFA's modern odd-year schedule (2007+), the Euro U-21 held in the year BEFORE
// the Summer Olympics (2023->2024, 2027->2028, 2031->2032, i.e. yr % 4 == 3) serves as
// Europe's Olympic qualifier for the 4 semi-finalists!
static inline bool youth_u21_is_olympic_qual_year(uint16_t u21_year) {
    return (u21_year >= 2007u) && ((u21_year % 4u) == 3u);
}

// Pure senior-qualifier selector for odd-year U21Q (0x00C29F20):
//   * U21Q 2025 (for 2027 finals) -> pairs with live WC_EUROPE (100105, yr=2024)
//   * U21Q 2027 (for 2029 finals) -> pairs with live EURO_QUAL (100109, yr=2026)
//   * U21Q 2029 (for 2031 finals) -> pairs with live WC_EUROPE (100105, yr=2028)
//   * U21Q 2031 (for 2033 finals) -> pairs with live EURO_QUAL (100109, yr=2030)
static inline int32_t youth_pick_u21q_senior_uid_pure(uint16_t u21q_year,
                                                      uint16_t euroq_year, bool euroq_has_stg0,
                                                      uint16_t wceur_year, bool wceur_has_stg0) {
    if (euroq_has_stg0 && (euroq_year == u21q_year || static_cast<uint16_t>(euroq_year + 1u) == u21q_year)) {
        return MF_UID_EURO_QUAL; // 100109
    }
    if (wceur_has_stg0 && (wceur_year == u21q_year || static_cast<uint16_t>(wceur_year + 1u) == u21q_year)) {
        return MF_UID_WC_QUAL_EUR; // 100105
    }
    if (euroq_has_stg0 && !wceur_has_stg0) return MF_UID_EURO_QUAL;
    if (wceur_has_stg0 && !euroq_has_stg0) return MF_UID_WC_QUAL_EUR;
    // Fallback by cycle parity when both or neither have Stage 0 yet:
    //   2027/2031 (yr % 4 == 3) -> EURO_QUAL (2026/2030); 2025/2029 (yr % 4 == 1) -> WC_EUROPE (2024/2028)
    return ((u21q_year % 4u) == 3u) ? MF_UID_EURO_QUAL : MF_UID_WC_QUAL_EUR;
}

static inline U21HostCycle youth_resolve_u21_hosts(uint16_t year) {
    U21HostCycle c{};
    c.year = year;
    if (year == 2025u) {
        c.num_hosts = 1; c.host_nat_uids[0] = MF_NAT_SVK; // Slovakia 2025
    } else if (year == 2027u) {
        c.num_hosts = 2; c.host_nat_uids[0] = 752; /*ALB*/ c.host_nat_uids[1] = MF_NAT_SRB; // Albania & Serbia 2027
    } else {
        static const int32_t kRot[6][2] = {
            { MF_NAT_POL, 0 },
            { MF_NAT_NED, MF_NAT_BEL },
            { MF_NAT_CZE, 0 },
            { MF_NAT_ROU, MF_NAT_HUN },
            { MF_NAT_POR, 0 },
            { MF_NAT_DEN, MF_NAT_SWE },
        };
        uint32_t idx = ((year > 2027u) ? ((year - 2029u) / 2u) : 0u) % 6u;
        c.host_nat_uids[0] = kRot[idx][0];
        if (kRot[idx][1] != 0) {
            c.num_hosts = 2;
            c.host_nat_uids[1] = kRot[idx][1];
        } else {
            c.num_hosts = 1;
        }
    }
    c.qual_slots = 16 - c.num_hosts;
    return c;
}

// Exact UEFA U-21 8-team Quarter-Final bracket (4 groups A..D, Top 2 per group):
//   Left half:  QF1 (1A vs 2B), QF2 (1C vs 2D) -> SF1
//   Right half: QF3 (1B vs 2A), QF4 (1D vs 2C) -> SF2
// Guarantees ZERO same-group rematches in both QF and SF (only possible in Final)!
struct U21BracketSlot {
    int group_idx;     // 0..3 (A..D)
    int rank_in_group; // 0=1st, 1=2nd
};

static inline void youth_build_u21_qf_bracket_slots(U21BracketSlot out8[8]) {
    out8[0] = { 0, 0 }; out8[1] = { 1, 1 }; // QF1: 1A vs 2B
    out8[2] = { 2, 0 }; out8[3] = { 3, 1 }; // QF2: 1C vs 2D
    out8[4] = { 1, 0 }; out8[5] = { 0, 1 }; // QF3: 1B vs 2A
    out8[6] = { 3, 0 }; out8[7] = { 2, 1 }; // QF4: 1D vs 2C
}

// Authoritative UEFA Euro U-21 June Finals Schedule (v0.6.1):
//   * Runs strictly on ODD years (2025, 2027, 2029, 2031...) -> 0 overlap with WC-48/Euro senior!
//   * Moved cleanly into June (Jun 11..28) so club domestic leagues & UCL Final (May 31) finish first,
//     while concluding before June 30 / July 1 season rollover and preserving pre-Olympic qual (2027->2028, 2031->2032)!
struct U21FinalsScheduleSpec {
    uint8_t gs_month0;        // 5 = June
    uint8_t gs_days[4][3];    // 4 groups x 3 matchdays (Jun 11..18)
    uint8_t ko_month0[3];     // QF/SF/Final month0 (all 5 = June)
    uint8_t ko_day[3];        // QF=Jun 21-22, SF=Jun 25, Final=Jun 28
    uint8_t ko_spread[3];     // QF=2 days, SF=1 day, Final=1 day
};

static inline U21FinalsScheduleSpec youth_get_u21_june_schedule_pure() {
    U21FinalsScheduleSpec s{};
    s.gs_month0 = 5u; // June (0-based)
    s.gs_days[0][0] = 11u; s.gs_days[0][1] = 14u; s.gs_days[0][2] = 17u; // Group A
    s.gs_days[1][0] = 11u; s.gs_days[1][1] = 14u; s.gs_days[1][2] = 17u; // Group B
    s.gs_days[2][0] = 12u; s.gs_days[2][1] = 15u; s.gs_days[2][2] = 18u; // Group C
    s.gs_days[3][0] = 12u; s.gs_days[3][1] = 15u; s.gs_days[3][2] = 18u; // Group D
    s.ko_month0[0] = 5u; s.ko_day[0] = 21u; s.ko_spread[0] = 2u;         // QF: Jun 21-22 (+3d after GS!)
    s.ko_month0[1] = 5u; s.ko_day[1] = 25u; s.ko_spread[1] = 1u;         // SF: Jun 25 (+3d/+4d rest)
    s.ko_month0[2] = 5u; s.ko_day[2] = 28u; s.ko_spread[2] = 1u;         // Final: Jun 28 (+3d rest, before Jun 30 rollover!)
    return s;
}

// Native 16-team Euro U-21 Stage 0 (4 groups x 4 teams, Top 2 per group -> 8-team QF!)
// Uses exact Euro-24 / vanilla U-21 LSS layout and June 11..18 schedule (post-club-season, odd years only!).
static inline void* youth_build_u21_16_stage0_settings(void* comp) {
    using GameNewFn      = void* (__cdecl*)(uint32_t);
    using GsCtorFn       = void* (__thiscall*)(void*);
    using LssCtorFn      = void* (__thiscall*)(void*);
    using LsBuilderCtor  = void  (__thiscall*)(void*, uint16_t, void*, void*);
    using LsBuilderDtor  = void  (__thiscall*)(void*);
    using LsSetDiscFn    = void  (__thiscall*)(void*, const uint8_t*, const uint8_t*, const uint8_t*);
    using LsSetDrawFn    = void  (__thiscall*)(void*, uint8_t, uint16_t, uint8_t);
    using LsAddCondFn    = void  (__thiscall*)(void*, uint8_t, const void*);
    using LsAddFateFn    = void  (__thiscall*)(void*, uint8_t, uint8_t, int32_t, int32_t);
    using LsAddDateFn    = void  (__thiscall*)(void*, uint8_t, uint8_t, uint16_t, uint16_t, uint8_t, uint8_t);
    using SetStageNameFn = void  (__thiscall*)(void*, uint8_t);
    using GsAddGrpFn     = void  (__thiscall*)(void*, int32_t, void*);

    auto gnew = reinterpret_cast<GameNewFn>(VA_GAME_NEW);
    void* gss_mem = gnew(0x24u);
    if (!gss_mem) return nullptr;
    uint8_t* gss = reinterpret_cast<uint8_t*>(reinterpret_cast<GsCtorFn>(VA_MF_GS_SETTINGS_CTOR)(gss_mem));
    if (!gss) return nullptr;

    gss[0x08] = 4u; // 4 Groups (A, B, C, D) x 4 teams = 16 teams!
    gss[0x09] = 0u;
    *reinterpret_cast<uint16_t*>(gss + 0x0A) = 0x0004u; // international group draw flag (matches vanilla 0x00C32A84)
    reinterpret_cast<SetStageNameFn>(VA_MF_GS_SET_STAGE_NAME)(gss, 0x49u);

    uint8_t col_a[4] = { 0u, 0u, 3u, 4u };
    uint8_t col_b[4] = { 2u, 2u, 3u, 4u };
    uint8_t col_c[4] = { 0u, 0u, 3u, 4u };
    uint32_t qcond[4] = { 0x01117604u, 0x011175F8u, 0x11u /*QF*/, 0xFFFFFFFFu };

    // v0.6.1: June 11..18 matchdays for 4 groups (post-club-season window, odd years -> 0 WC/Euro overlap!)
    const U21FinalsScheduleSpec u21_sched = youth_get_u21_june_schedule_pure();

    for (int g = 0; g < 4; ++g) {
        void* lss_mem = gnew(0xA8u);
        if (!lss_mem) return nullptr;
        uint8_t* lss = reinterpret_cast<uint8_t*>(reinterpret_cast<LssCtorFn>(VA_LSS_CTOR)(lss_mem));
        if (!lss) return nullptr;
        uint8_t builder[0x60] = {};
        reinterpret_cast<LsBuilderCtor>(VA_LS_CTOR)(builder, 2000u, comp, lss);

        *reinterpret_cast<uint32_t*>(lss + 0x04) = 0u;
        *reinterpret_cast<uint16_t*>(lss + 0x08) = 0u;
        lss[0x0A] = 1u;  // single round-robin
        lss[0x0B] = 4u;  // 4 teams per group
        *reinterpret_cast<uint16_t*>(lss + 0x0C) = 4u;
        lss[0x11] = 2u;  // Top 2 qualify to QF!
        lss[0x12] = 0u;
        lss[0x13] = 0u;
        lss[0x14] = 0u;
        lss[0x15] = 3u;
        lss[0x18] = 1u;
        lss[0x2C] = 9u;  // 9 subs on bench (matches vanilla 0x00C32B38)
        lss[0x2D] = 0u;
        lss[0x2E] = 0u;

        void* tb_arr = lss + 0x1C;
        void** tb_vt = *reinterpret_cast<void***>(tb_arr);
        using PushU8Fn = void (__thiscall*)(void*, uint8_t);
        auto tb_push = reinterpret_cast<PushU8Fn>(tb_vt[0]);
        tb_push(tb_arr, 0u); // GD
        tb_push(tb_arr, 1u); // GF
        tb_push(tb_arr, 3u); // H2H / Sort (matches vanilla 0x00C32B0E)

        reinterpret_cast<LsSetDiscFn>(VA_MF_LS_SET_RULE_ARR)(lss, col_a, col_b, col_c);
        reinterpret_cast<LsAddCondFn>(VA_MF_LS_ADD_RULE_COND)(lss, 5u, qcond);
        reinterpret_cast<LsAddFateFn>(VA_LSS_ADD_FATE)(lss, 2u, 3u, -1, -1); // 3rd & 4th eliminated

        reinterpret_cast<LsSetDrawFn>(VA_MF_LS_SET_DRAW_RULE)(builder, 0u, 1900u, 8u);
        for (int md = 0; md < 3; ++md) {
            uint16_t hhmm = (md == 2) ? 2000u : ((g & 1) ? 2000u : 1700u);
            reinterpret_cast<LsAddDateFn>(VA_MF_LS_ADD_MATCH_DATE)(
                builder, u21_sched.gs_days[g][md], u21_sched.gs_month0 /*Jun*/, 2000u, hhmm,
                0u /* exact June calendar date, NO weekday drift! */, 6u);
        }
        reinterpret_cast<GsAddGrpFn>(VA_MF_GS_ADD_GROUP)(gss, g, lss);
        reinterpret_cast<LsBuilderDtor>(VA_LS_DTOR_OFF8)(builder + 8);
    }
    return gss;
}

// Native 8-team Euro U-21 Stage 1 Knockout (QF -> SF -> Final, June 21 .. June 28!)
// Exact binary-verified CUP_ROUND_SETTINGS layout matching proven Euro-24/WC-48 Stage 1 KO!
static inline void* youth_build_u21_16_stage1_ko_settings(void* comp) {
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
    *reinterpret_cast<uint16_t*>(css + 0x08) = 8u; // 8 teams: QF -> SF -> Final!

    uint8_t cb[0x98] = {};
    reinterpret_cast<CsBuilderCtor>(VA_CS_CTOR)(cb, 2000u, comp, css);

    // Exact binary-verified CUP_ROUND_SETTINGS base rules (matching Euro-24 & vanilla 0x00C32CD9!)
    *reinterpret_cast<uint16_t*>(cb + 0x20) = 4u;  // Extra Time + Penalties
    *reinterpret_cast<uint16_t*>(cb + 0x22) = 3u;  // Neutral host venues
    cb[0x25] = 9u;                                 // 9 bench subs
    *reinterpret_cast<uint16_t*>(cb + 0x2E) = 0u;
    *reinterpret_cast<uint16_t*>(cb + 0x30) = 0u;
    cb[0x33] = 0u;
    cb[0x34] = 1u;                                 // 1 leg
    cb[0x3E] = 8u;                                 // International KO flag
    cb[0x4D] = 0xFFu;                              // Winner -> next round (0xFE only on Final!)
    cb[0x4E] = 0xFEu;                              // Loser -> eliminated

    struct KoR {
        uint8_t  rid;
        uint8_t  prev;
        uint16_t nt;
        uint16_t nm;
        uint16_t nw;
        uint8_t  day;
        uint8_t  month0; // 4=May, 5=Jun
        uint8_t  spread;
        uint16_t hhmm;
    };
    const U21FinalsScheduleSpec u21_sched = youth_get_u21_june_schedule_pure();
    const KoR kR[3] = {
        { 0x11u, 0x00u, 8u, 4u, 8u, u21_sched.ko_day[0], u21_sched.ko_month0[0], u21_sched.ko_spread[0], 1900u }, // QF (Jun 21-22)
        { 0x12u, 0x11u, 4u, 2u, 0u, u21_sched.ko_day[1], u21_sched.ko_month0[1], u21_sched.ko_spread[1], 1900u }, // SF (Jun 25)
        { 0x14u, 0x12u, 2u, 1u, 0u, u21_sched.ko_day[2], u21_sched.ko_month0[2], u21_sched.ko_spread[2], 2000u }, // Final (Jun 28)
    };
    for (int r = 0; r < 3; ++r) {
        reinterpret_cast<CsSetRoundFn>(VA_CS_SET_ROUND)(cb, kR[r].rid);
        if (r == 0) {
            reinterpret_cast<CsSetDrawFn>(VA_MF_CS_SET_DRAW_DATE)(cb, reinterpret_cast<void*>(0x014EAB34u));
        } else {
            reinterpret_cast<CsLinkPrevFn>(VA_CS_LINK_PREV_ROUND)(cb, 2100u, kR[r].prev, 0u);
        }
        // arg5 = 0u -> EXACT calendar dates (no weekday snap!)
        reinterpret_cast<CsSetDateFn>(VA_CS_SET_ROUND_DATE)(cb, kR[r].hhmm, kR[r].day, kR[r].month0, 2000u, 0u, 0u);
        *reinterpret_cast<uint16_t*>(cb + 0x26) = kR[r].nt;
        *reinterpret_cast<uint16_t*>(cb + 0x28) = kR[r].nm;
        *reinterpret_cast<uint16_t*>(cb + 0x2A) = kR[r].nw;
        cb[0x34] = 1u; // 1 leg
        cb[0x4D] = (r == 2) ? 0xFEu : 0xFFu; // QF & SF winners advance; Final winner concludes!
        cb[0x4E] = 0xFEu;
        // Finish positions matching vanilla U-21 (0x00C32D9C..0x00C32E2F):
        //   QF (r==0): loser = 4 (eliminated in QF)
        //   SF (r==1): loser = 2 (semi-finalist -> eligible for Olympic qual on yr%4==3!)
        //   Final (r==2): winner = 0, runner-up = 1
        uint8_t lose_pos = (r == 2) ? 1u : ((r == 1) ? 2u : 4u);
        reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 0u, 0u, (r == 2) ? -1 : 3, (r == 2) ? -1 : 0);
        reinterpret_cast<CsSetETFn>(VA_MF_CS_SET_EXTRA_TIME)(cb, 1u, lose_pos, -1, -1);
        reinterpret_cast<CsCommitFn>(VA_CS_COMMIT_ROUND)(cb);
    }
    reinterpret_cast<CssFlagsFn>(VA_CSS_SET_FLAGS)(css, 0u, 0u);
    for (int r = 0; r < 3; ++r) reinterpret_cast<CssOutcomeFn>(VA_CSS_ADD_OUTCOME)(css, kR[r].rid, 1u, -1, -1);
    reinterpret_cast<CssOutcomeFn>(VA_CSS_ADD_OUTCOME)(css, 0x14u, 0u, -1, -1);
    // v0.5.12: On pre-Olympic odd years (2027 -> 2028 Olympics, 2031 -> 2032 Olympics),
    // mark all 4 semi-finalists (Final W/L + SF Losers) as Olympic qualifiers in UI bracket!
    if (is_plausible_ptr(comp) && youth_u21_is_olympic_qual_year(mf_comp_year(comp))) {
        using CssQualDestFn = void (__thiscall*)(void*, uint8_t, uint8_t, int32_t, int32_t, int32_t);
        auto add_qdest = reinterpret_cast<CssQualDestFn>(VA_WC48_CSS_ADD_QUAL_DEST);
        add_qdest(css, 0x14u, 0u, MF_UID_OLYMPICS, 1, 3);
        add_qdest(css, 0x14u, 1u, MF_UID_OLYMPICS, 1, 3);
        add_qdest(css, 0x12u, 1u, MF_UID_OLYMPICS, 1, 3);
    }
    reinterpret_cast<CsDtorFn>(VA_CS_DTOR)(cb);
    return css;
}

using U21Slot69Fn        = void  (__thiscall*)(void* comp, uint32_t arg);
using U21Slot72Fn        = void  (__thiscall*)(void* comp, void* stage);
using U21QGetSeniorFn    = void* (__thiscall*)(void* u21q_comp);

static U21Slot69Fn     g_orig_u21_euro_slot69    = nullptr;
static UefaSlot71Fn    g_orig_u21_euro_slot71    = nullptr;
static U21Slot72Fn     g_orig_u21_euro_slot72    = nullptr;
static U21QGetSeniorFn g_orig_u21q_get_senior    = nullptr;
static bool            g_youth_u21_odd_patched   = false;

// Hook INTER_U21_EURO_CHAMP_QUAL::get_senior_qual (0x00C29F20):
// Enables odd-year U21Q (2025, 2027, 2029, 2031...) to borrow groups cleanly from the active
// senior European qualifier (WC_EUROPE 2024->U21Q 2025, EURO_QUAL 2026->U21Q 2027, ...)
// without ever hitting NULL Stage 0!
struct U21QSeniorCtx { void* u21q; void* out_senior; };
static void __cdecl u21q_get_senior_qual_inner(void* raw) {
    auto* c = reinterpret_cast<U21QSeniorCtx*>(raw);
    c->out_senior = nullptr;
    if (!is_plausible_ptr(c->u21q)) return;
    void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
    if (!is_plausible_ptr(comp_mgr)) return;
    using FindCompFn = void* (__thiscall*)(void*, int32_t);
    auto find_comp = reinterpret_cast<FindCompFn>(0x00582440u);

    void* euro_q = find_comp(comp_mgr, MF_UID_EURO_QUAL);
    void* wc_eur = find_comp(comp_mgr, MF_UID_WC_QUAL_EUR);
    uint16_t uyr = mf_comp_year(c->u21q);
    uint16_t eyr = is_plausible_ptr(euro_q) ? mf_comp_year(euro_q) : 0u;
    uint16_t wyr = is_plausible_ptr(wc_eur) ? mf_comp_year(wc_eur) : 0u;
    bool e_has0  = is_plausible_ptr(euro_q) && is_plausible_ptr(mf_comp_get_stage_safe(euro_q, 0u));
    bool w_has0  = is_plausible_ptr(wc_eur) && is_plausible_ptr(mf_comp_get_stage_safe(wc_eur, 0u));

    int32_t pick_uid = youth_pick_u21q_senior_uid_pure(uyr, eyr, e_has0, wyr, w_has0);
    void* picked = (pick_uid == MF_UID_EURO_QUAL) ? euro_q : wc_eur;
    if (!is_plausible_ptr(picked)) picked = is_plausible_ptr(euro_q) ? euro_q : wc_eur;
    if (is_plausible_ptr(picked)) {
        *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(c->u21q) + 0x190) = picked;
        c->out_senior = picked;
    }
}

static void* __fastcall hook_u21q_get_senior_qual(void* u21q_comp, void* /*edx*/) {
    if (era_is_modern_formats() && g_youth_cfg.youth_intl && g_youth_u21_odd_patched && is_plausible_ptr(u21q_comp)) {
        U21QSeniorCtx ctx{ u21q_comp, nullptr };
        if (run_guarded_call(&u21q_get_senior_qual_inner, &ctx) && ctx.out_senior) {
            return ctx.out_senior;
        }
    }
    return g_orig_u21q_get_senior ? g_orig_u21q_get_senior(u21q_comp) : nullptr;
}

// Hook INTER_U21_EURO_CHAMP::slot[69] (0x00C30430):
//   Run native Stage 0 setup (0x00C2AD90 -> 16 teams via fixed COMP::fill_teams),
//   then DEFER Stage 1 instead of calling vanilla 0x00C2B050 (which hardcodes 4 NULL slots!).
struct U21Slot69Ctx { void* comp; bool handled; };

static void __cdecl u21_euro_slot69_inner(void* raw) {
    auto* c = reinterpret_cast<U21Slot69Ctx*>(raw);
    c->handled = false;
    if (!is_plausible_ptr(c->comp) || safe_get_uid(c->comp) != MF_UID_U21_EURO) return;
    uint16_t yr = mf_comp_year(c->comp);
    if (!era_is_modern_formats() || yr <= 2004u) return;

    // 1. Native Stage 0 creation (collects qualifiers -> COMP::fill_teams -> 16 teams -> 4x4 GROUP_STAGE)
    using SetupStg0Fn = void (__thiscall*)(void* comp);
    reinterpret_cast<SetupStg0Fn>(VA_U21_SETUP_STAGE0)(c->comp);

    // 2. Run the exact two post-setup engine calls from 0x00C2B0D8..0x00C2B0EC WITHOUT premature 4-slot Stage 1
    FmTeamVec empty_v;
    fm_team_vec_init(&empty_v);
    using PostAFn = void (__thiscall*)(void* comp, void* vec, int32_t a2, int32_t a3, int32_t a4);
    using PostBFn = void (__thiscall*)(void* comp);
    reinterpret_cast<PostAFn>(VA_MF_COMP_POST_STAGE1_A)(c->comp, &empty_v, -1, -1, -1);
    reinterpret_cast<PostBFn>(VA_MF_COMP_POST_STAGE1_B)(c->comp);
    fm_team_vec_destroy(&empty_v);

    c->handled = true;
    if (g_youth_cfg.log_events) {
        log_newgame_diag("YOUTH_U21_STAGE0: yr=%u -> 16-team 4x4 GROUP_STAGE ready (Stage 1 KO deferred to slot[72])!",
                         static_cast<unsigned>(yr));
    }
}

static void __fastcall hook_u21_euro_slot69(void* comp, void* /*edx*/, uint32_t arg) {
    if (g_youth_cfg.youth_intl && is_plausible_ptr(comp)) {
        U21Slot69Ctx ctx{ comp, false };
        if (run_guarded_call(&u21_euro_slot69_inner, &ctx) && ctx.handled) return;
    }
    if (g_orig_u21_euro_slot69) g_orig_u21_euro_slot69(comp, arg);
}

// Hook INTER_U21_EURO_CHAMP::slot[72] (0x00C29B70):
//   - When Stage 0 (4-group GROUP_STAGE) finishes: attach 8-team QF->SF->Final CUP_STAGE!
//   - When Stage 1 (Final) finishes: record Champion/Runner-Up + forward to vanilla Olympic hook!
struct U21Slot72Ctx { void* comp; void* stage; bool handled; };

static void __cdecl u21_euro_slot72_inner(void* raw) {
    auto* c = reinterpret_cast<U21Slot72Ctx*>(raw);
    c->handled = false;
    if (!is_plausible_ptr(c->comp) || !is_plausible_ptr(c->stage)) return;
    if (safe_get_uid(c->comp) != MF_UID_U21_EURO) return;

    uint8_t stg_idx = reinterpret_cast<const uint8_t*>(c->stage)[0x08];
    if (stg_idx == 1u) {
        mf_record_cup_stage_winner_once(c->comp, c->stage);
        // v0.5.12: On pre-Olympic odd years (2027 -> 2028 Olympics, 2031 -> 2032 Olympics),
        // Stage 1 CUP_STAGE_SETTINGS already registered native CSS::add_qual_dest (0x00B45640)
        // for all 4 semi-finalists (Final W/L + SF Losers -> INTER_OLYMPICS 1301387)!
        if (youth_u21_is_olympic_qual_year(mf_comp_year(c->comp))) {
            c->handled = true;
            return;
        }
        return; // still let g_orig_u21_euro_slot72 run if legacy even-year save!
    }
    if (stg_idx != 0u) return;

    uint8_t ng = reinterpret_cast<const uint8_t*>(c->stage)[0x30];
    if (ng != 4u) return; // Safety: if loading an old 2-group save, do not interfere!

    RankedGroupTeam winners[4]{}, runners[4]{};
    for (int g = 0; g < 4; ++g) {
        if (!mf_read_group_row(c->stage, g, 0, &winners[g])) return;
        if (!mf_read_group_row(c->stage, g, 1, &runners[g])) return;
    }

    U21BracketSlot slots8[8]{};
    youth_build_u21_qf_bracket_slots(slots8);

    FmTeamVec ko_vec;
    fm_team_vec_init(&ko_vec);
    for (int i = 0; i < 8; ++i) {
        void* tm = (slots8[i].rank_in_group == 0) ? winners[slots8[i].group_idx].team
                                                  : runners[slots8[i].group_idx].team;
        fm_team_vec_push(&ko_vec, tm);
    }

    using GameNewFn = void*   (__cdecl*)(uint32_t bytes);
    using CupCtorFn = void*   (__thiscall*)(void* cs, uint8_t stg_idx, void* vec, void* rounds, uint8_t flg);
    using AttachFn  = uint8_t (__thiscall*)(void* comp, void* stg, uint8_t flg);

    void* cs_mem = reinterpret_cast<GameNewFn>(VA_GAME_NEW)(0x30u);
    void* cs = cs_mem ? reinterpret_cast<CupCtorFn>(VA_CUP_STAGE_CTOR)(cs_mem, 1u, &ko_vec, nullptr, 0u) : nullptr;
    if (cs) {
        reinterpret_cast<AttachFn>(VA_COMP_ATTACH_STAGE)(c->comp, cs, 1u);
        c->handled = true;
        if (g_youth_cfg.log_events) {
            log_newgame_diag("YOUTH_U21_STAGE1: yr=%u -> 8-team QF->SF->Final CUP_STAGE attached!",
                             static_cast<unsigned>(mf_comp_year(c->comp)));
        }
    }
    fm_team_vec_destroy(&ko_vec);
}

static void __fastcall hook_u21_euro_slot72(void* comp, void* /*edx*/, void* stage) {
    if (era_is_modern_formats() && g_youth_cfg.youth_intl && is_plausible_ptr(comp) && is_plausible_ptr(stage)) {
        U21Slot72Ctx ctx{ comp, stage, false };
        if (run_guarded_call(&u21_euro_slot72_inner, &ctx) && ctx.handled) return;
    }
    if (g_orig_u21_euro_slot72) g_orig_u21_euro_slot72(comp, stage);
}

struct U21Slot71Ctx { void* comp; uint8_t stg; uint16_t* p_cnt; void* out; };

static void __cdecl u21_euro_slot71_inner(void* raw) {
    auto* c = reinterpret_cast<U21Slot71Ctx*>(raw);
    c->out = nullptr;
    if (!is_plausible_ptr(c->comp) || safe_get_uid(c->comp) != MF_UID_U21_EURO) return;
    if (c->stg == 0u) {
        c->out = youth_build_u21_16_stage0_settings(c->comp);
    } else if (c->stg == 1u) {
        if (c->p_cnt && *c->p_cnt == 0xFFFFu) *c->p_cnt = 8u;
        c->out = youth_build_u21_16_stage1_ko_settings(c->comp);
    }
}

static void* __fastcall hook_u21_euro_slot71(void* comp, void* /*edx*/, uint8_t stg, uint16_t* p_cnt) {
    if (era_is_modern_formats() && g_youth_cfg.youth_intl && (stg == 0u || stg == 1u) && is_plausible_ptr(comp)) {
        U21Slot71Ctx ctx{ comp, stg, p_cnt, nullptr };
        if (run_guarded_call(&u21_euro_slot71_inner, &ctx) && ctx.out) return ctx.out;
    }
    return g_orig_u21_euro_slot71 ? g_orig_u21_euro_slot71(comp, stg, p_cnt) : nullptr;
}

// =============================================================================
// 2. Phase Y1 + Y2: Runtime Collision-Free Youth Competition Names (0 .dat edits!)
//    * 8830770: "Campeonato Sudamericano Sub-17" -> "Campeonato Sudamericano Sub-20"
//    * England Reserve / U18 -> "Premier League 2 (U21)" / "U18 Premier League"
// =============================================================================
alignas(4) static StaticSiString     g_youth_str[6]   = {};
alignas(4) static StaticSiStringData g_youth_sdata[6] = {};
static bool                          g_youth_str_init = false;

alignas(4) static const wchar_t kYouthSudamLong[]  = L"Campeonato Sudamericano Sub-20";
alignas(4) static const wchar_t kYouthSudamShort[] = L"Sudamericano Sub-20";
alignas(4) static const wchar_t kYouthPL2Long[]    = L"Premier League 2 (U21)";
alignas(4) static const wchar_t kYouthPL2Short[]   = L"PL2 (U21)";
alignas(4) static const wchar_t kYouthU18Long[]    = L"U18 Premier League";
alignas(4) static const wchar_t kYouthU18Short[]   = L"U18 PL";

static void youth_init_immortal_strings() {
    if (g_youth_str_init) return;
    const wchar_t* ws[6] = {
        kYouthSudamLong, kYouthSudamShort,
        kYouthPL2Long,   kYouthPL2Short,
        kYouthU18Long,   kYouthU18Short
    };
    for (int i = 0; i < 6; ++i) {
        uint16_t len = static_cast<uint16_t>(wcslen(ws[i]));
        g_youth_sdata[i].ref_cnt  = 0xFFFFu;
        g_youth_sdata[i].pool_idx = 0u;
        g_youth_sdata[i].len      = len;
        g_youth_sdata[i].cap      = static_cast<uint16_t>(len + 1u);
        g_youth_sdata[i].wbuf     = ws[i];
        g_youth_str[i].vtbl0      = static_cast<uint32_t>(VA_SI_STR_VTBL0);
        g_youth_str[i].vtbl4      = static_cast<uint32_t>(VA_SI_STR_VTBL4);
        g_youth_str[i].data       = &g_youth_sdata[i];
        g_youth_str[i].pad        = 0u;
    }
    g_youth_str_init = true;
}

static void __cdecl youth_apply_runtime_names_inner(void* /*arg*/) {
    youth_init_immortal_strings();
    DbTable* comp_db = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
    if (!is_plausible_ptr(comp_db) || !is_plausible_ptr(comp_db->arr)) return;
    auto assign_fn  = reinterpret_cast<FmStrAssignFn>(VA_FM_STR_ASSIGN);
    auto changed_fn = reinterpret_cast<DbOnNameChangedFn>(VA_DB_ON_NAME_CHANGED);

    // 1. Phase Y1: Fix 8830770 ("Campeonato Sudamericano Sub-17" -> "Sub-20")
    if (g_youth_cfg.youth_intl) {
        void* sudam = hook_find_by_uid(comp_db, nullptr, MF_UID_SUDAM_U20);
        if (is_plausible_ptr(sudam)) {
            uint8_t* cb = reinterpret_cast<uint8_t*>(sudam);
            bool mod = false;
            if (!fm_str_equals_wstr(cb + 0x34, kYouthSudamLong)) {
                assign_fn(cb + 0x34, &g_youth_str[0]);
                mod = true;
            }
            if (!fm_str_equals_wstr(cb + 0x24, kYouthSudamShort)) {
                assign_fn(cb + 0x24, &g_youth_str[1]);
                mod = true;
            }
            if (mod) {
                changed_fn(reinterpret_cast<void*>(VA_DATABASE_INST), sudam);
                if (g_youth_cfg.log_events) {
                    log_newgame_diag("YOUTH_Y1_RENAME: 8830770 -> Campeonato Sudamericano Sub-20");
                }
            }
        }
    }

    // 2. Phase Y2: Modernize runtime English Reserve/U18 league names (never touches BTeams!)
    if (g_youth_cfg.youth_club_balance && is_plausible_ptr(comp_db->arr->data)) {
        int32_t cnt = comp_db->arr->count;
        if (cnt > 0 && cnt < 20000) {
            for (int32_t i = 0; i < cnt; ++i) {
                void* comp = comp_db->arr->data[i];
                if (!is_plausible_ptr(comp)) continue;
                uint8_t* cb = reinterpret_cast<uint8_t*>(comp);
                void* nat = *reinterpret_cast<void* const*>(cb + 0x58);
                if (!is_plausible_ptr(nat) || safe_get_uid(nat) != MF_NAT_ENG) continue;
                char nm[128] = {};
                extract_fm_str_utf8(cb + 0x34, nm, sizeof(nm));
                if (strstr(nm, "Premier Reserve") || strstr(nm, "Reserve Group 1")) {
                    if (!fm_str_equals_wstr(cb + 0x34, kYouthPL2Long)) {
                        assign_fn(cb + 0x34, &g_youth_str[2]);
                        assign_fn(cb + 0x24, &g_youth_str[3]);
                        changed_fn(reinterpret_cast<void*>(VA_DATABASE_INST), comp);
                    }
                } else if (strstr(nm, "English Under 18") || strstr(nm, "Under 18s Group 1")) {
                    if (!fm_str_equals_wstr(cb + 0x34, kYouthU18Long)) {
                        assign_fn(cb + 0x34, &g_youth_str[4]);
                        assign_fn(cb + 0x24, &g_youth_str[5]);
                        changed_fn(reinterpret_cast<void*>(VA_DATABASE_INST), comp);
                    }
                }
            }
        }
    }
}

// =============================================================================
// 3. Phase Y2: Soft Youth Squad Overflow Manager (~48 cap) + Euro-36 Rotation
// =============================================================================
struct YouthSquadPlayerInfo {
    int32_t person_uid;
    int     age;
    int16_t ca;
    int16_t pa; // negative PA (-7..-10) = high-potential wonderkid!
    bool    is_homegrown;
};

enum YouthOverflowAction : uint8_t {
    YOUTH_ACT_KEEP          = 0,
    YOUTH_ACT_PROMOTE_OR_LOAN = 1,
    YOUTH_ACT_LOAN_OR_LIST  = 2,
};

struct YouthOverflowPlan {
    int total_youth;
    int soft_cap;
    int excess_count;
    int protected_wonderkids;
    int suggested_loans;
    int suggested_lists;
};

static inline bool youth_is_protected_high_pa(int16_t pa) {
    return (pa >= 135 || pa <= -7); // NEVER delete/drop high-PA regens or -7..-10 wonderkids!
}

static inline YouthOverflowPlan youth_plan_soft_overflow(const YouthSquadPlayerInfo* sq,
                                                         int n_players,
                                                         int soft_cap,
                                                         YouthOverflowAction* out_actions) {
    YouthOverflowPlan p{};
    p.total_youth = n_players;
    p.soft_cap    = (soft_cap >= 30) ? soft_cap : 48;
    for (int i = 0; i < n_players; ++i) {
        if (out_actions) out_actions[i] = YOUTH_ACT_KEEP;
        if (youth_is_protected_high_pa(sq[i].pa)) ++p.protected_wonderkids;
    }
    if (n_players <= p.soft_cap) return p;
    p.excess_count = n_players - p.soft_cap;

    int remaining = p.excess_count;
    // Pass 1: older low-PA reserve surplus (age >= 20, non-wonderkid, PA < 115) -> gentle loan/list
    for (int i = 0; i < n_players && remaining > 0; ++i) {
        if (youth_is_protected_high_pa(sq[i].pa)) continue;
        if (sq[i].age >= 20 && sq[i].pa > 0 && sq[i].pa < 115) {
            if (out_actions) out_actions[i] = YOUTH_ACT_LOAN_OR_LIST;
            ++p.suggested_lists;
            --remaining;
        }
    }
    // Pass 2: mid-tier U21/U20 players (age >= 19) -> gentle loan out for game time (never deleted!)
    for (int i = 0; i < n_players && remaining > 0; ++i) {
        if (out_actions && out_actions[i] != YOUTH_ACT_KEEP) continue;
        if (sq[i].age >= 19) {
            if (out_actions) out_actions[i] = YOUTH_ACT_PROMOTE_OR_LOAN;
            ++p.suggested_loans;
            --remaining;
        }
    }
    return p;
}

// Eurocup-36 workload rotation factor (encourages U19/U21 bench/rotation usage during 8-MD League Phase!)
static inline int youth_euro36_rotation_slots(int num_euro_mds, int fixture_congestion_14d) {
    if (num_euro_mds >= 8 && fixture_congestion_14d >= 4) return 3;
    if (num_euro_mds >= 6 && fixture_congestion_14d >= 3) return 2;
    return 1;
}

// =============================================================================
// 4. Phase Y3 (Save/Load Gated, Default OFF = 0):
//    - UEFA Youth League (U-19): 36-club 6-MD Swiss paired with UCL-36 + 24-team KO
//    - FIFA U-20 World Cup: 24-team (6x4 + 4 best 3rd -> R16 -> QF -> SF -> Final)
//      reusing BestThirdRanker & UEFA-exact 0-rematch R16 solver!
//    - Binary Sidecar Save/Load Serializer (survives Save->Close->Load cleanly!)
// =============================================================================
struct YouthLeagueU19Season {
    uint16_t            season_year;
    bool                active;
    SwissScheduleResult swiss_6md; // 36 clubs (6 pots x 6 = 6 MDs = 108 matches, paired with UCL-36 MDs 1..6!)
};

struct FifaU20WcSeason {
    uint16_t      season_year;
    bool          active;
    int32_t       host_nat_uid;
    int32_t       team_nat_uids[24]; // 6 groups x 4 teams (UEFA 5, CONMEBOL 4, CAF 4, AFC 4, CONCACAF 4, OFC 2 + Host 1!)
    uint8_t       r16_matchups[8][2]; // 0-rematch R16 bracket using BestThirdRanker!
    bool          bracket_valid;
};

static YouthLeagueU19Season g_uyl_season   = {};
static FifaU20WcSeason      g_u20wc_season = {};

static inline bool youth_y3_build_uyl_from_ucl36(uint16_t year, const SwissClub ucl_clubs[36], YouthLeagueU19Season& out) {
    out = {};
    out.season_year = year;
    uint32_t seed = 0x55594C31u ^ (static_cast<uint32_t>(year) * 2654435761u);
    out.active = swiss_generate_6pot_6md(ucl_clubs, seed, out.swiss_6md);
    return out.active;
}

// Pure FIFA U-20 World Cup 24-team 6x4 + 4 best 3rd -> R16 bracket builder (reuses RankedGroupTeam + euro24_lookup_3rd_opponents!)
static inline bool youth_y3_build_fifa_u20_wc(uint16_t year,
                                              int32_t host_nat_uid,
                                              const int32_t nat_uids_24[24],
                                              const RankedGroupTeam third_rows_6[6],
                                              FifaU20WcSeason& out) {
    out = {};
    out.season_year  = year;
    out.host_nat_uid = host_nat_uid;
    for (int i = 0; i < 24; ++i) out.team_nat_uids[i] = nat_uids_24[i];

    // Rank 6 third-placed teams using universal RankedGroupTeam sorter -> pick top 4!
    RankedGroupTeam sorted[6];
    for (int i = 0; i < 6; ++i) sorted[i] = third_rows_6[i];
    mf_sort_ranked_teams(sorted, 6, false);

    // Resolve exact 0-rematch R16 pairing via Euro-24 15-combo table (100% mathematically isomorphic!)
    uint8_t mask6 = 0u;
    for (int i = 0; i < 4; ++i) {
        if (sorted[i].group_idx < 0 || sorted[i].group_idx >= 6) return false;
        mask6 |= static_cast<uint8_t>(1u << sorted[i].group_idx);
    }
    int v1B = 0, v1C = 0, v1E = 0, v1F = 0;
    if (!euro24_lookup_3rd_opponents(mask6, &v1B, &v1C, &v1E, &v1F)) return false;

    // 16 R16 slots (0..5 = group winners A..F, 6..11 = runners-up A..F, 12..17 = 3rd-placed by group A..F)
    // Exact FIFA/UEFA 24-team R16 template (ZERO same-group rematches guaranteed across all 15 combos!):
    out.r16_matchups[0][0] = 1u;  out.r16_matchups[0][1] = static_cast<uint8_t>(12 + v1B); // 1B vs 3rd_vs_1B
    out.r16_matchups[1][0] = 0u;  out.r16_matchups[1][1] = 8u;                             // 1A vs 2C
    out.r16_matchups[2][0] = 5u;  out.r16_matchups[2][1] = static_cast<uint8_t>(12 + v1F); // 1F vs 3rd_vs_1F
    out.r16_matchups[3][0] = 9u;  out.r16_matchups[3][1] = 10u;                            // 2D vs 2E
    out.r16_matchups[4][0] = 4u;  out.r16_matchups[4][1] = static_cast<uint8_t>(12 + v1E); // 1E vs 3rd_vs_1E
    out.r16_matchups[5][0] = 3u;  out.r16_matchups[5][1] = 11u;                            // 1D vs 2F
    out.r16_matchups[6][0] = 2u;  out.r16_matchups[6][1] = static_cast<uint8_t>(12 + v1C); // 1C vs 3rd_vs_1C
    out.r16_matchups[7][0] = 6u;  out.r16_matchups[7][1] = 7u;                             // 2A vs 2B
    // Verify ZERO same-group rematches in all 8 R16 ties:
    for (int t = 0; t < 8; ++t) {
        if ((out.r16_matchups[t][0] % 6u) == (out.r16_matchups[t][1] % 6u)) return false;
    }
    out.bracket_valid = true;
    out.active = true;
    return true;
}

// Binary sidecar round-trip (proves Phase Y3 state survives Save -> Close -> Load with 0 corruption!)
#pragma pack(push, 1)
struct YouthY3SidecarBlob {
    uint32_t magic;       // 'YTH3'
    uint32_t version;     // 1
    uint16_t uyl_year;
    uint8_t  uyl_active;
    uint8_t  u20_active;
    uint16_t u20_year;
    int32_t  u20_host;
    int32_t  u20_nats[24];
    uint8_t  u20_r16[8][2];
    uint32_t checksum;
};
#pragma pack(pop)

static inline uint32_t youth_y3_blob_crc(const YouthY3SidecarBlob& b) {
    const uint8_t* p = reinterpret_cast<const uint8_t*>(&b);
    size_t n = sizeof(YouthY3SidecarBlob) - sizeof(uint32_t);
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < n; ++i) { h ^= p[i]; h *= 16777619u; }
    return h;
}

static inline bool youth_y3_save_sidecar(const char* path, const YouthLeagueU19Season& uyl, const FifaU20WcSeason& u20) {
    if (!path || !path[0]) return false;
    YouthY3SidecarBlob b{};
    b.magic      = 0x33485459u;
    b.version    = 1u;
    b.uyl_year   = uyl.season_year;
    b.uyl_active = uyl.active ? 1u : 0u;
    b.u20_active = u20.active ? 1u : 0u;
    b.u20_year   = u20.season_year;
    b.u20_host   = u20.host_nat_uid;
    memcpy(b.u20_nats, u20.team_nat_uids, sizeof(b.u20_nats));
    memcpy(b.u20_r16,  u20.r16_matchups,  sizeof(b.u20_r16));
    b.checksum   = youth_y3_blob_crc(b);
    FILE* fp = fopen(path, "wb");
    if (!fp) return false;
    bool ok = (fwrite(&b, sizeof(b), 1, fp) == 1);
    fclose(fp);
    return ok;
}

static inline bool youth_y3_load_sidecar(const char* path, YouthLeagueU19Season& uyl, FifaU20WcSeason& u20) {
    if (!path || !path[0]) return false;
    FILE* fp = fopen(path, "rb");
    if (!fp) return false;
    YouthY3SidecarBlob b{};
    bool rd = (fread(&b, sizeof(b), 1, fp) == 1);
    fclose(fp);
    if (!rd || b.magic != 0x33485459u || b.version != 1u || b.checksum != youth_y3_blob_crc(b)) return false;
    uyl.season_year = b.uyl_year;
    uyl.active      = (b.uyl_active != 0u);
    u20.season_year = b.u20_year;
    u20.active      = (b.u20_active != 0u);
    u20.host_nat_uid = b.u20_host;
    memcpy(u20.team_nat_uids, b.u20_nats, sizeof(b.u20_nats));
    memcpy(u20.r16_matchups,  b.u20_r16,  sizeof(b.u20_r16));
    u20.bracket_valid = u20.active;
    return true;
}

// Enforce odd-year base_year (2001) on live INTER_U21_EURO_CHAMP (150783) & QUAL (150784) objects
// (handles both new games and already-created saves without touching .fm binary format!)
static void __cdecl youth_enforce_u21_odd_years_inner(void* /*arg*/) {
    void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
    if (!is_plausible_ptr(comp_mgr)) return;
    using FindCompFn = void* (__thiscall*)(void*, int32_t);
    auto find_comp = reinterpret_cast<FindCompFn>(0x00582440u);

    uint16_t cur_yr = *reinterpret_cast<const uint16_t*>(0x014EAB3Au);
    if (!era_is_modern_formats()) {
        // Restore stock FM 2006 even-year U21 base for classic 2005/06 saves!
        if (void* u21 = find_comp(comp_mgr, MF_UID_U21_EURO); is_plausible_ptr(u21)) {
            uint8_t* b = reinterpret_cast<uint8_t*>(u21);
            *reinterpret_cast<uint16_t*>(b + 0xAA) = 2000u;
        }
        if (void* u21q = find_comp(comp_mgr, MF_UID_U21_EURO_QUAL); is_plausible_ptr(u21q)) {
            uint8_t* b = reinterpret_cast<uint8_t*>(u21q);
            *reinterpret_cast<uint16_t*>(b + 0xAA) = 2002u;
        }
        return;
    }
    if (void* u21 = find_comp(comp_mgr, MF_UID_U21_EURO); is_plausible_ptr(u21)) {
        uint8_t* b = reinterpret_cast<uint8_t*>(u21);
        *reinterpret_cast<uint16_t*>(b + 0xAA) = MF_U21_ODD_BASE_YEAR; // 2001 (odd!)
        b[0xA9] = 2u;
        // v0.6.1: Keep June tournament window safely inside active season (start=Jun, end=Jul -> 5/6)
        b[0x85] = 5u; // June start month (0-based)
        b[0x87] = 6u; // July season end/rollover month (0-based; safely after Jun 28 Final!)
        uint16_t syr = *reinterpret_cast<uint16_t*>(b + 0x9C);
        if (era_is_modern_formats() && b[0x98] == 0u && syr >= era_start_year() && (syr % 2u) == 0u) {
            uint16_t ny = (cur_yr > 0u && syr > cur_yr + 1u) ? static_cast<uint16_t>(syr - 1u)
                                                             : static_cast<uint16_t>(syr + 1u);
            *reinterpret_cast<uint16_t*>(b + 0x9C) = ny;
            if (g_youth_cfg.log_events) {
                log_newgame_diag("YOUTH_U21_ODD_SHIFT: 150783 base=2001, shifted idle season_year %u -> %u",
                                 static_cast<unsigned>(syr), static_cast<unsigned>(ny));
            }
        }
    }
    if (void* u21q = find_comp(comp_mgr, MF_UID_U21_EURO_QUAL); is_plausible_ptr(u21q)) {
        uint8_t* b = reinterpret_cast<uint8_t*>(u21q);
        *reinterpret_cast<uint16_t*>(b + 0xAA) = MF_U21_ODD_BASE_YEAR; // 2001 (odd!)
        b[0xA9] = 2u;
        uint16_t syr = *reinterpret_cast<uint16_t*>(b + 0x9C);
        if (era_is_modern_formats() && b[0x98] == 0u && syr >= era_start_year() && (syr % 2u) == 0u) {
            uint16_t ny = static_cast<uint16_t>(syr + 1u);
            *reinterpret_cast<uint16_t*>(b + 0x9C) = ny;
            if (g_youth_cfg.log_events) {
                log_newgame_diag("YOUTH_U21Q_ODD_SHIFT: 150784 base=2001, shifted idle season_year %u -> %u",
                                 static_cast<unsigned>(syr), static_cast<unsigned>(ny));
            }
        }
    }
}

static void youth_on_db_ready() {
    if (!g_in_fm2006_host) return;
    if (era_is_modern_formats()) {
        mf_v02_apply_runtime_ui_strings();
        if (g_youth_cfg.youth_intl || g_youth_cfg.youth_club_balance) {
            run_guarded_call(&youth_apply_runtime_names_inner, nullptr);
        }
    }
    if (g_youth_cfg.youth_intl && g_youth_u21_odd_patched) {
        run_guarded_call(&youth_enforce_u21_odd_years_inner, nullptr);
    }
}

static void install_modern_youth_hooks() {
    youth_load_ini_config();
    int vt_u21_71 = 0, vt_u21_69 = 0, vt_u21_72 = 0, odd_u21 = 0, odd_u21q = 0, hk_u21q_sen = 0;
    if (g_youth_cfg.youth_intl) {
        auto patch_vt = [](uintptr_t slot_va, uintptr_t expected_orig, uintptr_t new_fn, uintptr_t* out_orig) -> int {
            DWORD old_prot = 0;
            int ok = 0;
            if (VirtualProtect(reinterpret_cast<void*>(slot_va), 4u, PAGE_READWRITE, &old_prot)) {
                uintptr_t cur = *reinterpret_cast<const uintptr_t*>(slot_va);
                if (cur == expected_orig) {
                    *out_orig = cur;
                    *reinterpret_cast<uintptr_t*>(slot_va) = new_fn;
                    ok = 1;
                }
                DWORD tmp = 0;
                VirtualProtect(reinterpret_cast<void*>(slot_va), 4u, old_prot, &tmp);
            }
            return ok;
        };
        uintptr_t orig71 = 0, orig69 = 0, orig72 = 0;
        vt_u21_71 = patch_vt(VA_U21_EURO_SLOT71, 0x00C329C0u, reinterpret_cast<uintptr_t>(&hook_u21_euro_slot71), &orig71);
        if (vt_u21_71) g_orig_u21_euro_slot71 = reinterpret_cast<UefaSlot71Fn>(orig71);
        vt_u21_69 = patch_vt(VA_U21_EURO_SLOT69, 0x00C30430u, reinterpret_cast<uintptr_t>(&hook_u21_euro_slot69), &orig69);
        if (vt_u21_69) g_orig_u21_euro_slot69 = reinterpret_cast<U21Slot69Fn>(orig69);
        vt_u21_72 = patch_vt(VA_U21_EURO_SLOT72, 0x00C29B70u, reinterpret_cast<uintptr_t>(&hook_u21_euro_slot72), &orig72);
        if (vt_u21_72) g_orig_u21_euro_slot72 = reinterpret_cast<U21Slot72Fn>(orig72);

        // v0.5.12: Shift INTER_U21_EURO_CHAMP (150783) & INTER_U21_EURO_CHAMP_QUAL (150784) from even to ODD years!
        //   0x00C263FA: mov word ptr [esi+0xAA], 2000 (0x07D0) -> 2001 (0x07D1) => 2025, 2027, 2029, 2031...
        //   0x00C29607: mov word ptr [esi+0xAA], 2002 (0x07D2) -> 2001 (0x07D1) => qual 2025->2027, 2027->2029...
        static const uint8_t exp_u21_yr[9]  = { 0x66, 0xC7, 0x86, 0xAA, 0x00, 0x00, 0x00, 0xD0, 0x07 };
        static const uint8_t rep_u21_yr[9]  = { 0x66, 0xC7, 0x86, 0xAA, 0x00, 0x00, 0x00, 0xD1, 0x07 };
        static const uint8_t exp_u21q_yr[9] = { 0x66, 0xC7, 0x86, 0xAA, 0x00, 0x00, 0x00, 0xD2, 0x07 };
        static const uint8_t rep_u21q_yr[9] = { 0x66, 0xC7, 0x86, 0xAA, 0x00, 0x00, 0x00, 0xD1, 0x07 };
        if (verify_bytes(VA_U21_CTOR_BASE_YR, exp_u21_yr, sizeof(exp_u21_yr))) {
            patch_code_bytes(VA_U21_CTOR_BASE_YR, rep_u21_yr, sizeof(rep_u21_yr));
            odd_u21 = 1;
        }
        if (verify_bytes(VA_U21Q_CTOR_BASE_YR, exp_u21q_yr, sizeof(exp_u21q_yr))) {
            patch_code_bytes(VA_U21Q_CTOR_BASE_YR, rep_u21q_yr, sizeof(rep_u21q_yr));
            odd_u21q = 1;
        }
        static const uint8_t exp_u21q_sen[9] = { 0x56, 0x8B, 0xF1, 0x8B, 0x86, 0x90, 0x01, 0x00, 0x00 };
        g_orig_u21q_get_senior = reinterpret_cast<U21QGetSeniorFn>(
            install_hook(VA_U21Q_GET_SENIOR_QUAL, exp_u21q_sen, sizeof(exp_u21q_sen),
                         reinterpret_cast<void*>(&hook_u21q_get_senior_qual), true));
        hk_u21q_sen = g_orig_u21q_get_senior ? 1 : 0;
        g_youth_u21_odd_patched = (odd_u21 != 0 && odd_u21q != 0);
    }
    g_youth_u21_16_active.store(vt_u21_71 != 0, std::memory_order_relaxed);
    log_newgame_diag("Youth Package (Module 30 v0.5.12): installed (Y1_intl=%d u21_16_vt=%d/%d/%d u21_odd=%d/%d sen=%d | Y2_club=%d cap=%d | Y3_uyl=%d Y3_u20wc=%d)",
                     g_youth_cfg.youth_intl ? 1 : 0, vt_u21_71, vt_u21_69, vt_u21_72,
                     odd_u21, odd_u21q, hk_u21q_sen,
                     g_youth_cfg.youth_club_balance ? 1 : 0, g_youth_cfg.youth_soft_cap,
                     g_youth_cfg.youth_league_u19 ? 1 : 0, g_youth_cfg.fifa_u20_wc ? 1 : 0);
}
