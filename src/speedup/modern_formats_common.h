// =============================================================================
// Modern Formats Shared Foundation — Experimental v0.2 (Downloads branch ONLY)
// =============================================================================
// Shared configuration ([ModernFormats] + FM2006_NO_* kill-switches),
// universal Multi-Host Manager (2..5+ co-host nations with zero new C++ engine
// classes & sidecar persistence), and universal Best-3rd-Placed group ranker
// reused across Phase 1 (Euro-24) and Phase 2 (World Cup 48).
//
// Zero edits to .dat files or fm2006_2024.exe (0 UID drift, 100% fm data editor
// compatible). All engine memory reads/writes run under VEH guard.
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <atomic>

// Verified FM 2006 v6.0.2f72973 competition UIDs
static constexpr int32_t MF_UID_WORLD_CUP        = 1301385; // 0x13DB89 WC_WORLD_CUP
static constexpr int32_t MF_UID_EURO_CHAMP       = 1301388; // 0x13DB8C INTER_EURO_CHAMP
static constexpr int32_t MF_UID_EURO_QUAL        = 100109;  // 0x01870D INTER_EURO_CHAMP_QUAL
static constexpr int32_t MF_UID_CONFED_NL        = 131306;  // 0x0200EA FIFA Confed Cup / UEFA Nations League
static constexpr int32_t MF_UID_COPA_AMERICA     = 1301389; // 0x13DB8D CONMEBOL Copa America
static constexpr int32_t MF_UID_AFCON            = 1301390; // 0x13DB8E CAF Africa Cup of Nations
static constexpr int32_t MF_UID_ASIAN_CUP        = 102414;  // 0x01900E AFC Asian Cup
static constexpr int32_t MF_UID_GOLD_CUP         = 145509;  // 0x023865 CONCACAF Gold Cup
static constexpr int32_t MF_UID_OFC_NATIONS      = 129986;  // 0x01FBC2 OFC Nations Cup
static constexpr int32_t MF_UID_EURO_U21         = 150783;  // 0x024CFF UEFA Euro U-21
static constexpr int32_t MF_UID_EURO_U19         = 150786;  // 0x024D02 UEFA Euro U-19
static constexpr int32_t MF_UID_EURO_U17         = 5781023; // 0x58361F UEFA Euro U-17
static constexpr int32_t MF_UID_UCL              = 1301394; // 0x13DB92 EUR_CHAMPIONS_LEAGUE
static constexpr int32_t MF_UID_UEL              = 1301396; // 0x13DB94 EUR_UEFA_CUP
static constexpr int32_t MF_UID_SUPER_CUP        = 1301397; // 0x13DB95 EUR_SUPER_CUP
static constexpr int32_t MF_UID_UECL             = 1301398; // 0x13DB96 EUR_INTERTOTO_CUP -> UECL
static constexpr int32_t MF_UID_GER_SUPERCUP     = 109135;  // 0x01AA4F DFB-Ligapokal (<=2007) -> DFL-Supercup (>=2010)

// Verified DB Nation UIDs (audited directly from data\db)
static constexpr int32_t MF_NAT_EGY = 16;
static constexpr int32_t MF_NAT_MAR = 34;
static constexpr int32_t MF_NAT_RSA = 45;
static constexpr int32_t MF_NAT_JPN = 116;
static constexpr int32_t MF_NAT_KSA = 133;
static constexpr int32_t MF_NAT_KOR = 135;
static constexpr int32_t MF_NAT_CAN = 364;
static constexpr int32_t MF_NAT_MEX = 379;
static constexpr int32_t MF_NAT_USA = 390;
static constexpr int32_t MF_NAT_ARM = 754;
static constexpr int32_t MF_NAT_AUT = 755;
static constexpr int32_t MF_NAT_AZE = 756;
static constexpr int32_t MF_NAT_BEL = 757;
static constexpr int32_t MF_NAT_BLR = 758;
static constexpr int32_t MF_NAT_BIH = 759;
static constexpr int32_t MF_NAT_CRO = 761;
static constexpr int32_t MF_NAT_CZE = 763;
static constexpr int32_t MF_NAT_DEN = 764;
static constexpr int32_t MF_NAT_ENG = 765;
static constexpr int32_t MF_NAT_FIN = 768;
static constexpr int32_t MF_NAT_FRA = 769;
static constexpr int32_t MF_NAT_GER = 771;
static constexpr int32_t MF_NAT_GRE = 772;
static constexpr int32_t MF_NAT_HUN = 773;
static constexpr int32_t MF_NAT_ITA = 776;
static constexpr int32_t MF_NAT_LIE = 778;
static constexpr int32_t MF_NAT_NED = 784;
static constexpr int32_t MF_NAT_NIR = 785;
static constexpr int32_t MF_NAT_NOR = 786;
static constexpr int32_t MF_NAT_POL = 787;
static constexpr int32_t MF_NAT_POR = 788;
static constexpr int32_t MF_NAT_IRL = 789;
static constexpr int32_t MF_NAT_ROU = 790;
static constexpr int32_t MF_NAT_RUS = 791;
static constexpr int32_t MF_NAT_SCO = 793;
static constexpr int32_t MF_NAT_SVK = 794;
static constexpr int32_t MF_NAT_ESP = 796;
static constexpr int32_t MF_NAT_SWE = 797;
static constexpr int32_t MF_NAT_SUI = 798;
static constexpr int32_t MF_NAT_TUR = 799;
static constexpr int32_t MF_NAT_UKR = 800;
static constexpr int32_t MF_NAT_WAL = 801;
static constexpr int32_t MF_NAT_SRB = 802;
static constexpr int32_t MF_NAT_KOS = 68002128;
static constexpr int32_t MF_NAT_GIB = 68002129;
static constexpr int32_t MF_NAT_AUS = 1435;
static constexpr int32_t MF_NAT_NZL = 1438;
static constexpr int32_t MF_NAT_ARG = 1649;
static constexpr int32_t MF_NAT_BRA = 1651;
static constexpr int32_t MF_NAT_COL = 1653;
static constexpr int32_t MF_NAT_ECU = 1654;
static constexpr int32_t MF_NAT_PAR = 1655;
static constexpr int32_t MF_NAT_PER = 1656;
static constexpr int32_t MF_NAT_URU = 1657;

// Verified FM 2006 Continent UIDs
static constexpr int32_t MF_CONT_CAF      = 1;
static constexpr int32_t MF_CONT_AFC      = 2;
static constexpr int32_t MF_CONT_UEFA     = 3;
static constexpr int32_t MF_CONT_CONCACAF = 4;
static constexpr int32_t MF_CONT_OFC      = 5;
static constexpr int32_t MF_CONT_CONMEBOL = 6;

// Verified FM 2006 engine hook/helper addresses
static constexpr uintptr_t VA_MF_EURO_WC_SLOT68     = 0x00C294E0u; // EURO_CH & WC :: slot[68] add hosts
static constexpr uintptr_t VA_MF_ADD_HOST_FOR_YEAR  = 0x00B50C70u; // HOST_COMP_INFO::add_host_for_year(u16 yr, HOST_COMP_CHOICE*)
static constexpr uintptr_t VA_MF_FIND_NATION_UID    = 0x00582440u; // DB_TABLE::find_by_uid
static constexpr uintptr_t VA_MF_HOSTS_CONTAINS     = 0x00C3E570u; // bool __thiscall(comp, TEAM*)
static constexpr uintptr_t VA_MF_STADIUM_PICK_DB60  = 0x00B4DB60u; // void __thiscall(sched, FIXTURE*, NATION*, u32 rank)
static constexpr uintptr_t VA_MF_ASSIGN_STADIUM     = 0x00B4E730u; // void __thiscall(sched, FIXTURE*, u32 venue_type)
static constexpr uintptr_t VA_MF_STADIUM_DB_TABLE   = 0x014EAA78u; // DbTable** STADIUM table
static constexpr uintptr_t VA_MF_STADIUM_VT         = 0x01108EFCu; // STADIUM primary vtable
static constexpr uintptr_t VA_MF_CITY_VT            = 0x010E1794u; // CITY primary vtable
static constexpr uintptr_t VA_MF_EURO_HOSTS_COUNT   = 0x00C23530u; // u8 __thiscall(euro_ch*)
static constexpr uintptr_t VA_MF_WC_COUNT_HOSTS_CONT= 0x00C3E440u; // u8 __thiscall(wc*, i32 cont_uid, i32 region_uid) ret 8
static constexpr uintptr_t VA_MF_CUP_CREATE_FIX     = 0x00B44BF0u; // u8 __thiscall(cs*, rnd*, i32 m_idx) ret 8
static constexpr uintptr_t VA_MF_FIXTURE_WATCHED    = 0x00B007C0u; // u8 __thiscall(fd*, a1, a2, fx*, a4) ret 0x10
static constexpr uintptr_t VA_MF_CUP_STAGE_SLOT98   = 0x00B429F0u; // u16 __thiscall(cs*, tie_side*, out_list*, p_obj*, p_flg*) ret 0x10
static constexpr uintptr_t VA_MF_CUP_SEND_DRAW_NEWS = 0x00B45150u; // void __thiscall(cs*, rnd*, tie*) ret 8
static constexpr uintptr_t VA_MF_NEWS_SEND_TO_TEAM  = 0x00753C10u; // u8 __thiscall(nm*, item*, team*, u32, u32) ret 0x10
static constexpr uintptr_t VA_MF_TEAM_GET_HUMAN_MGR = 0x00A1E1D0u; // void* __thiscall(team*, u8) ret 4
static constexpr uintptr_t VA_MF_DB_WRITE_TEAM      = 0x009E8BF0u; // u8 __thiscall(db*, team*, stream*, u8 flg) ret 0xC
static constexpr uintptr_t VA_MF_COMP_GET_STAGE_RAW = 0x00AC7280u; // void* __thiscall(comp*, u8 stg, i32 sub, u8 prev_yr) ret 0xC
static constexpr uintptr_t VA_MF_COMP_REC_HIST      = 0x00AC7590u; // void  __thiscall(comp*) — COMP::record_season_history (6B: 83 EC 14 53 55 56)
static constexpr uintptr_t VA_MF_COMP_HIST_MGR_PTR  = 0x014EB678u; // COMP_HISTORY_MGR**
static constexpr uintptr_t VA_MF_COMP_HIST_RECORD   = 0x00AF9D90u; // void __thiscall(mgr*, comp*, u32 yr, w*, ru*, 3rd*, a5, a6, a7) ret 0x20
static constexpr uintptr_t VA_MF_GS_EVAL_BEST_PLACED= 0x00B5A2E0u; // void __thiscall(GROUP_STAGE*) — best-3rd evaluator (7B: 6A FF 68 68 01 DF 00)
static constexpr uintptr_t VA_MF_SIOS_WARNING       = 0x00C61F60u; // void __cdecl(int sev, const char* msg, int flag) (7B: 6A FF 68 28 D5 DF 00)
static constexpr uintptr_t VA_MF_SIOS_WARNING_FMSTR = 0x00C61DF0u; // void __cdecl(int sev, const FM_STRING* msg, int flag) (7B: 6A FF 68 10 D5 DF 00)
static constexpr uintptr_t VA_MF_GROUP_STAGE_VT     = 0x011228C4u; // GROUP_STAGE primary vtable (verified via vt[+0x80]=0x00B5B900)
static constexpr uintptr_t VA_MF_TEAM_BASE_VT       = 0x010E16DCu; // TEAM_BASE primary vtable
static constexpr uintptr_t VA_MF_CLUB_VT            = 0x010EFFCCu; // CLUB primary vtable
static constexpr uintptr_t VA_MF_LEAGUE_BODY_CLUB_VT= 0x0110C764u; // LEAGUE_BODY_CLUB primary vtable
static constexpr uintptr_t VA_MF_NATION_VT          = 0x010F1934u; // NATION primary vtable
static constexpr uintptr_t VA_MF_GS_SETTINGS_CTOR   = 0x00B5BF30u; // GROUP_STAGE_SETTINGS::ctor (0x24B)
static constexpr uintptr_t VA_MF_GS_SET_STAGE_NAME  = 0x00B4BE40u; // STAGE_SETTINGS::set_name(u8 id)
static constexpr uintptr_t VA_MF_GS_ADD_BEST_PLACED = 0x00B5D4A0u; // (count, -1, 0, -1, 1)
static constexpr uintptr_t VA_MF_GS_ADD_GROUP       = 0x00B557B0u; // (grp_idx, LSS*)
static constexpr uintptr_t VA_MF_GS_CTOR            = 0x00B5ADC0u; // GROUP_STAGE::ctor(stg_idx, TeamVec*, u8* pots)
static constexpr uintptr_t VA_MF_LS_SET_RULE_ARR    = 0x00B08C00u; // LSS::set_disc_rules(a,b,c)
static constexpr uintptr_t VA_MF_LS_ADD_RULE_COND   = 0x00B0FF00u; // LSS::add_qual_cond(slot, cond*)
static constexpr uintptr_t VA_MF_LS_SET_QUAL_DEST   = 0x00B100C0u; // LSS::set_qual_dest(rank, comp_uid, stg_idx)
static constexpr uintptr_t VA_MF_LS_SET_DRAW_RULE   = 0x00B086E0u; // LS_BUILDER::set_default_kickoff(venue, hhmm, dow)
static constexpr uintptr_t VA_MF_LS_ADD_MATCH_DATE  = 0x00B0F650u; // LS_BUILDER::add_date(day, mon0, yr, hhmm, md, venue)
static constexpr uintptr_t VA_MF_LS_ADD_FIXTURE     = 0x00B117A0u; // LEAGUE_STAGE::add_fixture(...)
static constexpr uintptr_t VA_MF_CS_SET_DRAW_DATE   = 0x00B3B6F0u; // CS_BUILDER::set_draw_date(DATE_TIME*)
static constexpr uintptr_t VA_MF_CS_SET_EXTRA_TIME  = 0x00B3BAD0u; // CS_BUILDER::set_extra_time(leg, type, a3, a4)
static constexpr uintptr_t VA_MF_CS_SET_ROUND_FLAG  = 0x00B3BAA0u; // CS_BUILDER::set_round_meta(...)
static constexpr uintptr_t VA_MF_TEAM_VEC_PUSH      = 0x005583D0u; // STEP_ARRAY<TEAM*>::push_back(TEAM*)
static constexpr uintptr_t VA_MF_TEAM_VEC_DTOR      = 0x00558550u; // STEP_ARRAY<TEAM*>::dtor()
static constexpr uintptr_t VA_MF_COMP_POST_STAGE1_A = 0x00ACD4B0u;
static constexpr uintptr_t VA_MF_COMP_POST_STAGE1_B = 0x00ACD7B0u;
static constexpr uintptr_t VA_MF_COMP_POST_STAGE1_C = 0x00AC7EF0u;
static constexpr uintptr_t VA_CSS_SET_FLAGS         = 0x00B40280u; // (u8 f1, u8 f2) ret 8
static constexpr uintptr_t VA_CSS_ADD_OUTCOME       = 0x00B455E0u; // (rid, is_loser, dest_comp, dest_rnd) ret 0x10
static constexpr uint8_t   MF_STAGE_ID_R16          = 0xA5u; // 165 (legacy UEFA Cup 2nd KO Rnd -> "1/8 финала" / "Round of 16")
static constexpr uint8_t   MF_STAGE_ID_KO_PLAYOFFS  = 0xA8u; // 168 (unused Fifth Period -> "Стыковой раунд" / "Knockout Play-offs")
static constexpr uint8_t   MF_STAGE_ID_LEAGUE_PHASE = 0xA9u; // 169 (unused Sixth Period -> "Общий этап" / "League Phase")

// =============================================================================
// 1. Unified [ModernFormats] Configuration & Per-Phase Kill-Switches
// =============================================================================
struct ModernFormatsConfig {
    bool enabled;             // Master switch ([ModernFormats] enabled=1 / FM2006_NO_MODERN_FORMATS=1)
    bool euro24;              // Phase 1: Euro-24 (6x4 + 4 best 3rd -> R16) / FM2006_NO_EURO24=1
    bool multihost;           // Phase 1/2: Universal Multi-Host (2..5+ nations) / FM2006_NO_MULTIHOST=1
    int  euro2028_auto_hosts; // Euro 2028 (ENG/IRL/SCO/WAL/NIR): auto-qualified hosts (0..5, default 2)
    bool wc48;                // Phase 2: World Cup 48 (12x4 + 8 best 3rd -> R32) / FM2006_NO_WC48=1
    bool ucl_uel_36;               // Phase 3: UCL-36 & UEL-36 Swiss League Phase / FM2006_NO_UCL_UEL_36=1
    bool uecl_36;                  // Phase 4: UECL-36 on 1301398 + 3-tier UEFA / FM2006_NO_UECL_36=1
    bool suspend_russian_clubs_uefa; // [ModernFormats] SuspendRussianClubsUEFA=1 (overridden to 0 when [Speedup] include_russia_in_europe=1)
    bool include_russia_in_europe;   // [Speedup] include_russia_in_europe=0 (default 0; opt-in 1 restores Russian clubs to UCL/UEL/UECL)
    bool log_events;                 // Diagnostic logging into crash_newgame.log / season_audit.log
};

static ModernFormatsConfig g_mf_cfg = { true, true, true, 2, true, true, true, true, false, true };
static bool g_mf_cfg_loaded = false;

static inline bool mf_env_disabled(const char* name) {
    char buf[16];
    return (GetEnvironmentVariableA(name, buf, sizeof(buf)) > 0 && buf[0] == '1');
}

// Pure config resolver for [Speedup] include_russia_in_europe (default 0) vs [ModernFormats] SuspendRussianClubsUEFA (default 1):
//   * include_russia_in_europe == 1 -> suspend_rus = false (Russian clubs cleanly included in UCL/UEL/UECL)
//   * include_russia_in_europe == 0 -> preserve SuspendRussianClubsUEFA (default true = suspended)
static inline bool mf_resolve_suspend_russian_clubs_pure(bool ini_suspend_rus, bool ini_include_rus_in_europe) {
    if (ini_include_rus_in_europe) return false;
    return ini_suspend_rus;
}

static void mf_load_ini_config() {
    if (g_mf_cfg_loaded) return;
    g_mf_cfg_loaded = true;
    g_mf_cfg = { true, true, true, 2, true, true, true, true, false, true };

    if (mf_env_disabled("FM2006_NO_MODERN_FORMATS")) {
        g_mf_cfg.enabled    = false;
        g_mf_cfg.euro24     = false;
        g_mf_cfg.multihost  = false;
        g_mf_cfg.wc48       = false;
        g_mf_cfg.ucl_uel_36 = false;
        g_mf_cfg.uecl_36    = false;
        return;
    }

    char ini_path[MAX_PATH];
    HMODULE hm = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&mf_load_ini_config), &hm) && hm) {
        DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 24) {
            char* slash = strrchr(ini_path, '\\');
            if (slash) {
                strcpy(slash + 1, "fm2006_speedup.ini");
                g_mf_cfg.enabled                  = (GetPrivateProfileIntA("ModernFormats", "enabled",                 1, ini_path) != 0u);
                g_mf_cfg.euro24                   = (GetPrivateProfileIntA("ModernFormats", "euro24",                  1, ini_path) != 0u);
                g_mf_cfg.multihost                = (GetPrivateProfileIntA("ModernFormats", "multihost",               1, ini_path) != 0u);
                g_mf_cfg.euro2028_auto_hosts      = static_cast<int>(GetPrivateProfileIntA("ModernFormats", "euro2028_auto_hosts", 2, ini_path));
                g_mf_cfg.wc48                     = (GetPrivateProfileIntA("ModernFormats", "wc48",                    1, ini_path) != 0u);
                g_mf_cfg.ucl_uel_36               = (GetPrivateProfileIntA("ModernFormats", "ucl_uel_36",              1, ini_path) != 0u);
                g_mf_cfg.uecl_36                  = (GetPrivateProfileIntA("ModernFormats", "uecl_36",                 1, ini_path) != 0u);
                bool ini_sus_rus = (GetPrivateProfileIntA("ModernFormats", "SuspendRussianClubsUEFA", 1, ini_path) != 0u);
                bool ini_inc_rus = (GetPrivateProfileIntA("Speedup", "include_russia_in_europe", 0, ini_path) != 0u);
                if (mf_env_disabled("FM2006_INCLUDE_RUSSIA_IN_EUROPE")) ini_inc_rus = true;
                g_mf_cfg.include_russia_in_europe   = ini_inc_rus;
                g_mf_cfg.suspend_russian_clubs_uefa = mf_resolve_suspend_russian_clubs_pure(ini_sus_rus, ini_inc_rus);
                g_mf_cfg.log_events                 = (GetPrivateProfileIntA("ModernFormats", "log_events",              1, ini_path) != 0u);
            }
        }
    }

    if (g_mf_cfg.euro2028_auto_hosts < 0) g_mf_cfg.euro2028_auto_hosts = 0;
    if (g_mf_cfg.euro2028_auto_hosts > 5) g_mf_cfg.euro2028_auto_hosts = 5;

    if (!g_mf_cfg.enabled) {
        g_mf_cfg.euro24 = g_mf_cfg.multihost = g_mf_cfg.wc48 = g_mf_cfg.ucl_uel_36 = g_mf_cfg.uecl_36 = false;
    }
    if (mf_env_disabled("FM2006_NO_EURO24"))     g_mf_cfg.euro24     = false;
    if (mf_env_disabled("FM2006_NO_MULTIHOST"))  g_mf_cfg.multihost  = false;
    if (mf_env_disabled("FM2006_NO_WC48"))       g_mf_cfg.wc48       = false;
    if (mf_env_disabled("FM2006_NO_UCL_UEL_36")) g_mf_cfg.ucl_uel_36 = false;
    if (mf_env_disabled("FM2006_NO_UECL_36"))    g_mf_cfg.uecl_36    = false;
}

static inline bool mf_multihost_active()  { return era_is_modern_formats() && g_mf_cfg.enabled && g_mf_cfg.multihost; }
static inline bool mf_euro24_active()     { return era_is_modern_formats() && g_mf_cfg.enabled && g_mf_cfg.euro24; }
static inline bool mf_wc48_active()       { return era_is_modern_formats() && g_mf_cfg.enabled && g_mf_cfg.wc48; }
static inline bool mf_ucl_uel_36_active() { return era_is_modern_formats() && g_mf_cfg.enabled && g_mf_cfg.ucl_uel_36; }
static inline bool mf_uecl_36_active()    { return era_is_modern_formats() && g_mf_cfg.enabled && g_mf_cfg.uecl_36; }

// Pure cycle/season-boundary-exact format evolution predicates (used for long retro saves
// 1999/00, 2005/06, 2008/09, 2013/14 — 100% invariant for 2024/25 & 2026/27!).
//   * Euro-24 (16 -> 24)           : Euro-2016 cycle onward (qualifiers + finals >= 2016)
//   * UECL pre-Swiss (32-team 8x4) : European club seasons 2021/22 .. 2023/24
//   * UCL/UEL/UECL Swiss-36        : European club seasons >= 2024/25
//   * World Cup 48 (32 -> 48)      : WC-2026 cycle onward (all 6 confed qualifiers + finals >= 2026)
static inline uint16_t mf_calc_euro_season_year_pure(uint16_t cur_year, uint8_t cur_month) {
    if (cur_month >= 6u) return cur_year;
    return (cur_year > 0u) ? static_cast<uint16_t>(cur_year - 1u) : 0u;
}

static inline uint16_t mf_live_euro_season_year() {
    if (g_in_fm2006_host) {
        uint16_t gyr  = *reinterpret_cast<const volatile uint16_t*>(0x014EAB3Au);
        uint16_t gdoy = *reinterpret_cast<const volatile uint16_t*>(0x014EAB38u);
        if (gyr >= 1990u && gyr <= 2150u && gdoy <= 366u) {
            bool leap = ((gyr % 4u == 0u) && (gyr % 100u != 0u)) || (gyr % 400u == 0u);
            uint16_t jun1_doy = leap ? 152u : 151u; // 0-based DOY of June 1
            return (gdoy >= jun1_doy) ? gyr : static_cast<uint16_t>(gyr - 1u);
        }
    }
    return era_start_year();
}

static inline bool mf_euro24_active_for_year_pure(bool era_mod, bool dyn_en, bool cfg_en,
                                                  bool cfg_e24, uint16_t euro_finals_yr) {
    if (!cfg_en || !cfg_e24) return false;
    if (era_mod) return true;
    return dyn_en && (euro_finals_yr >= 2016u);
}

static inline bool mf_wc48_active_for_cycle_pure(bool era_mod, bool dyn_en, bool cfg_en,
                                                 bool cfg_wc48, uint16_t wc_cycle_yr) {
    if (!cfg_en || !cfg_wc48) return false;
    if (era_mod) return true;
    return dyn_en && (wc_cycle_yr >= 2026u);
}

static inline bool mf_ucl_uel_36_active_for_season_pure(bool era_mod, bool dyn_en, bool cfg_en,
                                                        bool cfg_36, uint16_t season_yr) {
    if (!cfg_en || !cfg_36) return false;
    if (era_mod) return true;
    return dyn_en && (season_yr >= 2024u);
}

static inline bool mf_uecl_active_for_season_pure(bool era_mod, bool dyn_en, bool cfg_en,
                                                  bool cfg_uecl, uint16_t season_yr) {
    if (!cfg_en || !cfg_uecl) return false;
    if (era_mod) return true;
    return dyn_en && (season_yr >= 2021u);
}

static inline bool mf_uecl_swiss36_active_for_season_pure(bool era_mod, bool dyn_en, bool cfg_en,
                                                          bool cfg_uecl, uint16_t season_yr) {
    if (!cfg_en || !cfg_uecl) return false;
    if (era_mod) return true;
    return dyn_en && (season_yr >= 2024u);
}

static inline bool mf_uecl_pre_swiss32_active_for_season_pure(bool era_mod, bool dyn_en, bool cfg_en,
                                                              bool cfg_uecl, uint16_t season_yr) {
    if (era_mod || !dyn_en || !cfg_en || !cfg_uecl) return false;
    return (season_yr >= 2021u && season_yr <= 2023u);
}

static inline bool mf_multihost_active_for_comp_year_pure(bool era_mod, bool dyn_en, bool cfg_en,
                                                          bool cfg_mh, bool cfg_e24, bool cfg_wc48,
                                                          int32_t comp_uid, uint16_t yr) {
    if (!cfg_en || !cfg_mh) return false;
    if (comp_uid == MF_UID_EURO_CHAMP) {
        if (!cfg_e24) return false;
        if (era_mod) return (yr >= 2024u);
        return dyn_en && (yr >= 2016u);
    }
    if (comp_uid == MF_UID_WORLD_CUP) {
        if (!cfg_wc48) return false;
        if (era_mod) return (yr >= 2026u);
        return dyn_en && (yr >= 2026u);
    }
    return false;
}

static inline bool mf_euro24_active_for_year(uint16_t euro_finals_yr) {
    return mf_euro24_active_for_year_pure(
        era_is_modern_formats(), era_dynamic_format_evolution_enabled(),
        g_mf_cfg.enabled, g_mf_cfg.euro24, euro_finals_yr);
}

static inline bool mf_wc48_active_for_cycle(uint16_t wc_cycle_yr) {
    return mf_wc48_active_for_cycle_pure(
        era_is_modern_formats(), era_dynamic_format_evolution_enabled(),
        g_mf_cfg.enabled, g_mf_cfg.wc48, wc_cycle_yr);
}

static inline bool mf_ucl_uel_36_active_for_season(uint16_t season_yr) {
    return mf_ucl_uel_36_active_for_season_pure(
        era_is_modern_formats(), era_dynamic_format_evolution_enabled(),
        g_mf_cfg.enabled, g_mf_cfg.ucl_uel_36, season_yr);
}

static inline bool mf_uecl_active_for_season(uint16_t season_yr) {
    return mf_uecl_active_for_season_pure(
        era_is_modern_formats(), era_dynamic_format_evolution_enabled(),
        g_mf_cfg.enabled, g_mf_cfg.uecl_36, season_yr);
}

static inline bool mf_uecl_swiss36_active_for_season(uint16_t season_yr) {
    return mf_uecl_swiss36_active_for_season_pure(
        era_is_modern_formats(), era_dynamic_format_evolution_enabled(),
        g_mf_cfg.enabled, g_mf_cfg.uecl_36, season_yr);
}

static inline bool mf_uecl_pre_swiss32_active_for_season(uint16_t season_yr) {
    return mf_uecl_pre_swiss32_active_for_season_pure(
        era_is_modern_formats(), era_dynamic_format_evolution_enabled(),
        g_mf_cfg.enabled, g_mf_cfg.uecl_36, season_yr);
}

static inline bool mf_multihost_active_for_comp_year(int32_t comp_uid, uint16_t yr) {
    return mf_multihost_active_for_comp_year_pure(
        era_is_modern_formats(), era_dynamic_format_evolution_enabled(),
        g_mf_cfg.enabled, g_mf_cfg.multihost, g_mf_cfg.euro24, g_mf_cfg.wc48,
        comp_uid, yr);
}

static inline bool mf_suspend_russia_for_year(uint16_t yr) {
    if (!era_is_modern_formats() && yr > 0u && yr < 2022u) return false;
    return g_mf_cfg.suspend_russian_clubs_uefa;
}

// Pure UEFA club suspension filter (Russian clubs suspended by default under 2024/25+ UEFA regulation)
static inline bool mf_is_uefa_nat_suspended(int32_t nat_uid, bool suspend_rus = g_mf_cfg.suspend_russian_clubs_uefa) {
    return suspend_rus && (nat_uid == MF_NAT_RUS);
}

// Pure UNCONDITIONAL UEFA geopolitical draw separation (enforced in ALL qualifying Q1..PO & League Phase draws,
// regardless of SuspendRussianClubsUEFA!):
//   UKR <-> RUS, UKR <-> BLR, ARM <-> AZE, ESP <-> GIB, SRB <-> KOS, BIH <-> KOS
static inline bool mf_is_uefa_geopolitical_conflict(int32_t nat_a, int32_t nat_b) {
    if (nat_a <= 0 || nat_b <= 0 || nat_a == nat_b) return false;
    auto pair_is = [&](int32_t x, int32_t y) -> bool {
        return (nat_a == x && nat_b == y) || (nat_a == y && nat_b == x);
    };
    return pair_is(MF_NAT_UKR, MF_NAT_RUS) ||
           pair_is(MF_NAT_UKR, MF_NAT_BLR) ||
           pair_is(MF_NAT_ARM, MF_NAT_AZE) ||
           pair_is(MF_NAT_ESP, MF_NAT_GIB) ||
           pair_is(MF_NAT_SRB, MF_NAT_KOS) ||
           pair_is(MF_NAT_BIH, MF_NAT_KOS);
}

// =============================================================================
// 1b. Configurable 3-Tier UEFA Prize & TV Pool Model ([EuroPrizes] in .ini)
//     Calibrated directly in internal GBP (harmonized with CurrencyScale x2.80
//     where 1 GBP int ~= EUR 4.06 display, and FinanceSync wealth ceiling).
//     Strictly maintains UCL > UEL > UECL hierarchy with zero int32 overflow!
// =============================================================================
struct EuroPrizesConfig {
    bool   enabled;           // [EuroPrizes] enabled=1 / FM2006_NO_EURO_PRIZES=1
    double ucl_mult;          // [EuroPrizes] ucl_mult=1.00  (clamped 0.0..3.0)
    double uel_mult;          // [EuroPrizes] uel_mult=1.00  (clamped 0.0..3.0)
    double uecl_mult;         // [EuroPrizes] uecl_mult=1.00 (clamped 0.0..3.0)
    bool   league_rank_bonus; // [EuroPrizes] league_rank_bonus=1 (1..36 LP rank payout)
    bool   tv_pool_enabled;   // [EuroPrizes] tv_pool_enabled=1 (replaces broken 0x00B61090!)
    double tv_pool_mult;      // [EuroPrizes] tv_pool_mult=1.00 (clamped 0.0..3.0)
    bool   log_payouts;       // [EuroPrizes] log_payouts=1
};

static EuroPrizesConfig g_euro_prizes_cfg = { true, 1.00, 1.00, 1.00, true, true, 1.00, true };
static bool g_euro_prizes_cfg_loaded = false;

static inline double euro_prize_parse_double_ini(const char* section, const char* key,
                                                 double def_val, const char* ini_path) {
    char buf[64] = {};
    DWORD n = GetPrivateProfileStringA(section, key, "", buf, sizeof(buf), ini_path);
    if (n == 0 || !buf[0]) return def_val;
    char* endp = nullptr;
    double v = strtod(buf, &endp);
    if (endp == buf) return def_val;
    return v;
}

static inline double euro_prize_clamp_mult(double m) {
    if (m < 0.0) return 0.0;
    if (m > 3.0) return 3.0;
    return m;
}

static void euro_prizes_load_ini_config() {
    if (g_euro_prizes_cfg_loaded) return;
    g_euro_prizes_cfg_loaded = true;
    g_euro_prizes_cfg = { true, 1.00, 1.00, 1.00, true, true, 1.00, true };

    if (mf_env_disabled("FM2006_NO_EURO_PRIZES") || mf_env_disabled("FM2006_NO_MODERN_FORMATS")) {
        g_euro_prizes_cfg.enabled = false;
        g_euro_prizes_cfg.league_rank_bonus = false;
        g_euro_prizes_cfg.tv_pool_enabled = false;
        return;
    }

    char ini_path[MAX_PATH];
    HMODULE hm = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&euro_prizes_load_ini_config), &hm) && hm) {
        DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 24) {
            char* slash = strrchr(ini_path, '\\');
            if (slash) {
                strcpy(slash + 1, "fm2006_speedup.ini");
                g_euro_prizes_cfg.enabled           = (GetPrivateProfileIntA("EuroPrizes", "enabled",           1, ini_path) != 0u);
                g_euro_prizes_cfg.ucl_mult          = euro_prize_clamp_mult(euro_prize_parse_double_ini("EuroPrizes", "ucl_mult",     1.00, ini_path));
                g_euro_prizes_cfg.uel_mult          = euro_prize_clamp_mult(euro_prize_parse_double_ini("EuroPrizes", "uel_mult",     1.00, ini_path));
                g_euro_prizes_cfg.uecl_mult         = euro_prize_clamp_mult(euro_prize_parse_double_ini("EuroPrizes", "uecl_mult",    1.00, ini_path));
                g_euro_prizes_cfg.league_rank_bonus = (GetPrivateProfileIntA("EuroPrizes", "league_rank_bonus", 1, ini_path) != 0u);
                g_euro_prizes_cfg.tv_pool_enabled   = (GetPrivateProfileIntA("EuroPrizes", "tv_pool_enabled",   1, ini_path) != 0u);
                g_euro_prizes_cfg.tv_pool_mult      = euro_prize_clamp_mult(euro_prize_parse_double_ini("EuroPrizes", "tv_pool_mult", 1.00, ini_path));
                g_euro_prizes_cfg.log_payouts       = (GetPrivateProfileIntA("EuroPrizes", "log_payouts",       1, ini_path) != 0u);
            }
        }
    }
    if (!g_euro_prizes_cfg.enabled) {
        g_euro_prizes_cfg.league_rank_bonus = false;
        g_euro_prizes_cfg.tv_pool_enabled   = false;
    }
}

static inline uint32_t euro_prize_scale_gbp(uint32_t base_gbp, int tier, const EuroPrizesConfig& cfg) {
    if (base_gbp == 0u) return 0u;
    double mult = 1.0;
    if (!cfg.enabled) {
        // Conservative legacy/stock-equivalent scale (~0.45x of modern 2024/25) when [EuroPrizes] enabled=0
        mult = 0.45;
    } else {
        mult = (tier == 0) ? cfg.ucl_mult : ((tier == 1) ? cfg.uel_mult : cfg.uecl_mult);
        mult = euro_prize_clamp_mult(mult);
    }
    double val = static_cast<double>(base_gbp) * mult;
    if (val < 0.0) val = 0.0;
    if (val > 50000000.0) val = 50000000.0; // hard anti-overflow cap (£50M int ~= €203M disp per single payout)
    return static_cast<uint32_t>(val + 0.5);
}

// Pure unit-testable Eurocup payout calculators (internal GBP; at CurrencyScale x2.80: 1 GBP int ~= €4.06 EUR):
static inline uint32_t euro_prize_stage1_part_gbp(int tier, const EuroPrizesConfig& cfg = g_euro_prizes_cfg) {
    // UCL: £3.60M (~€14.6M) | UEL: £1.05M (~€4.26M) | UECL: £0.68M (~€2.76M)
    uint32_t b = (tier == 0) ? 3600000u : ((tier == 1) ? 1050000u : 680000u);
    return euro_prize_scale_gbp(b, tier, cfg);
}

static inline uint32_t euro_prize_stage1_win_gbp(int tier, const EuroPrizesConfig& cfg = g_euro_prizes_cfg) {
    // UCL: £460k (~€1.87M) | UEL: £110k (~€0.45M) | UECL: £95k (~€0.39M)
    uint32_t b = (tier == 0) ? 460000u : ((tier == 1) ? 110000u : 95000u);
    return euro_prize_scale_gbp(b, tier, cfg);
}

static inline uint32_t euro_prize_stage1_draw_gbp(int tier, const EuroPrizesConfig& cfg = g_euro_prizes_cfg) {
    // UCL: £155k (~€0.63M) | UEL: £37k (~€0.15M) | UECL: £32k (~€0.13M)
    uint32_t b = (tier == 0) ? 155000u : ((tier == 1) ? 37000u : 32000u);
    return euro_prize_scale_gbp(b, tier, cfg);
}

static inline uint32_t euro_prize_stage1_rank_gbp(int tier, int rank_1based, const EuroPrizesConfig& cfg = g_euro_prizes_cfg) {
    if (!cfg.enabled || !cfg.league_rank_bonus || rank_1based < 1 || rank_1based > 36) return 0u;
    uint32_t shares = static_cast<uint32_t>(37 - rank_1based); // 36 for 1st .. 1 for 36th
    uint32_t per_share = (tier == 0) ? 60000u : ((tier == 1) ? 18000u : 8000u);
    uint32_t top_bonus = 0u;
    if (rank_1based <= 8) {
        top_bonus = (tier == 0) ? 350000u : ((tier == 1) ? 120000u : 80000u);
    } else if (rank_1based <= 16) {
        top_bonus = (tier == 0) ? 175000u : ((tier == 1) ? 60000u : 40000u);
    }
    return euro_prize_scale_gbp(shares * per_share + top_bonus, tier, cfg);
}

// KO round reach prize (arg3 of VA_CS_SET_PRIZE = play/reach prize for rounds 0..3: PO, R16, QF, SF)
static inline uint32_t euro_prize_ko_reach_gbp(int tier, int round_idx, const EuroPrizesConfig& cfg = g_euro_prizes_cfg) {
    static const uint32_t kReach[3][4] = {
        { 250000u, 2200000u, 2500000u, 3000000u }, // UCL: PO £0.25M, R16 £2.2M, QF £2.5M, SF £3.0M
        {  75000u,  420000u,  580000u,  950000u }, // UEL: PO £75k,  R16 £0.42M, QF £0.58M, SF £0.95M
        {  50000u,  190000u,  310000u,  550000u }, // UECL:PO £50k,  R16 £0.19M, QF £0.31M, SF £0.55M
    };
    if (tier < 0 || tier > 2 || round_idx < 0 || round_idx > 3) return 0u;
    return euro_prize_scale_gbp(kReach[tier][round_idx], tier, cfg);
}

static inline uint32_t euro_prize_final_win_gbp(int tier, const EuroPrizesConfig& cfg = g_euro_prizes_cfg) {
    // UCL: £5.50M (~€22.3M) | UEL: £1.90M (~€7.7M) | UECL: £1.10M (~€4.5M)
    uint32_t b = (tier == 0) ? 5500000u : ((tier == 1) ? 1900000u : 1100000u);
    return euro_prize_scale_gbp(b, tier, cfg);
}

static inline uint32_t euro_prize_final_lose_gbp(int tier, const EuroPrizesConfig& cfg = g_euro_prizes_cfg) {
    // UCL: £3.60M (~€14.6M) | UEL: £1.10M (~€4.5M) | UECL: £0.65M (~€2.6M)
    uint32_t b = (tier == 0) ? 3600000u : ((tier == 1) ? 1100000u : 650000u);
    return euro_prize_scale_gbp(b, tier, cfg);
}

static inline uint32_t euro_prize_uel_qual_gbp(int q_round_idx, const EuroPrizesConfig& cfg = g_euro_prizes_cfg) {
    static const uint32_t kQual[4] = { 55000u, 80000u, 110000u, 145000u }; // Q1, Q2, Q3, PO
    if (q_round_idx < 0 || q_round_idx > 3) return 0u;
    return euro_prize_scale_gbp(kQual[q_round_idx], 1, cfg);
}

static inline uint32_t euro_prize_uecl_qual_gbp(int q_round_idx, const EuroPrizesConfig& cfg = g_euro_prizes_cfg) {
    static const uint32_t kQual[4] = { 40000u, 60000u, 80000u, 105000u }; // Q1, Q2, Q3, PO
    if (q_round_idx < 0 || q_round_idx > 3) return 0u;
    return euro_prize_scale_gbp(kQual[q_round_idx], 2, cfg);
}

// Controlled UEFA Value-Pillar / TV Pool share per League Phase club (replaces broken 0x00B61090!)
// nat_rank_1based in [1..55]: Top-5 markets get full share, ranks 6..15 get mid share, 16..55 get base share.
static inline uint32_t euro_prize_tv_share_gbp(int tier, int nat_rank_1based, const EuroPrizesConfig& cfg = g_euro_prizes_cfg) {
    if (!cfg.enabled || !cfg.tv_pool_enabled || tier < 0 || tier > 2) return 0u;
    uint32_t base = 0u;
    if (tier == 0) {
        base = (nat_rank_1based <= 5) ? 2800000u : ((nat_rank_1based <= 15) ? 1700000u : 1100000u);
    } else if (tier == 1) {
        base = (nat_rank_1based <= 5) ?  850000u : ((nat_rank_1based <= 15) ?  500000u :  300000u);
    } else {
        base = (nat_rank_1based <= 5) ?  320000u : ((nat_rank_1based <= 15) ?  200000u :  120000u);
    }
    uint32_t scaled = euro_prize_scale_gbp(base, tier, cfg);
    double tv = static_cast<double>(scaled) * euro_prize_clamp_mult(cfg.tv_pool_mult);
    if (tv > 25000000.0) tv = 25000000.0;
    return static_cast<uint32_t>(tv + 0.5);
}

// =============================================================================
// 2. Universal Multi-Host Manager (2..5+ Host Nations — Zero New C++ Classes!)
// =============================================================================
static constexpr int MF_MAX_HOSTS = 6;

struct MultiHostCycle {
    uint16_t year;
    int32_t  comp_uid;
    uint8_t  total_hosts;               // All stadium co-hosts (1..6)
    uint8_t  auto_qual_count;           // Hosts that bypass qualification (0..total_hosts)
    int32_t  host_uids[MF_MAX_HOSTS];   // [0]=primary host, [1..total_hosts-1]=co-hosts
    int32_t  host_conts[MF_MAX_HOSTS];  // Confederation UID (1..6) of each host
};

static inline MultiHostCycle mh_make_cycle(uint16_t yr, int32_t comp_uid, uint8_t auto_cnt,
                                           int n, const int32_t* uids, const int32_t* conts) {
    MultiHostCycle c{};
    c.year = yr;
    c.comp_uid = comp_uid;
    c.total_hosts = static_cast<uint8_t>((n > MF_MAX_HOSTS) ? MF_MAX_HOSTS : n);
    c.auto_qual_count = (auto_cnt > c.total_hosts) ? c.total_hosts : auto_cnt;
    for (int i = 0; i < c.total_hosts; ++i) {
        c.host_uids[i]  = uids[i];
        c.host_conts[i] = conts[i];
    }
    return c;
}

// Pure deterministic host-cycle resolver covering real 2024–2034 cycles plus
// realistic rotating 1..4-nation co-host bids for 2036+ (100% unit-testable!).
static inline MultiHostCycle mh_resolve_cycle(int32_t comp_uid, uint16_t year, int euro28_auto_cfg = -1) {
    int e28_auto = (euro28_auto_cfg >= 0) ? euro28_auto_cfg : g_mf_cfg.euro2028_auto_hosts;
    if (e28_auto < 0) e28_auto = 0;
    if (e28_auto > 5) e28_auto = 5;

    if (comp_uid == MF_UID_EURO_CHAMP) {
        if (year <= 2016u) {
            // Euro 2016: France (1 auto-host; 20 direct + 3 PO winners + 1 host = 24!)
            const int32_t u[] = { MF_NAT_FRA };
            const int32_t k[] = { MF_CONT_UEFA };
            return mh_make_cycle(2016u, comp_uid, 1, 1, u, k);
        }
        if (year <= 2020u) {
            // Euro 2020: Pan-European (0 auto-hosts -> 20 direct + 4 PO winners = 24; Wembley Final!)
            const int32_t u[] = { MF_NAT_ENG, MF_NAT_ITA, MF_NAT_GER, MF_NAT_ESP, MF_NAT_NED };
            const int32_t k[] = { MF_CONT_UEFA, MF_CONT_UEFA, MF_CONT_UEFA, MF_CONT_UEFA, MF_CONT_UEFA };
            return mh_make_cycle(2020u, comp_uid, 0, 5, u, k);
        }
        if (year <= 2024u) {
            const int32_t u[] = { MF_NAT_GER };
            const int32_t k[] = { MF_CONT_UEFA };
            return mh_make_cycle(year, comp_uid, 1, 1, u, k);
        }
        if (year <= 2028u) {
            // Euro 2028: UK & Ireland (5 co-host nations; default 2 auto-qualified, all 5 host stadiums!)
            const int32_t u[] = { MF_NAT_ENG, MF_NAT_IRL, MF_NAT_SCO, MF_NAT_WAL, MF_NAT_NIR };
            const int32_t k[] = { MF_CONT_UEFA, MF_CONT_UEFA, MF_CONT_UEFA, MF_CONT_UEFA, MF_CONT_UEFA };
            return mh_make_cycle(2028u, comp_uid, static_cast<uint8_t>(e28_auto), 5, u, k);
        }
        if (year <= 2032u) {
            // Euro 2032: Italy & Türkiye (2 co-hosts, both auto-qualified)
            const int32_t u[] = { MF_NAT_ITA, MF_NAT_TUR };
            const int32_t k[] = { MF_CONT_UEFA, MF_CONT_UEFA };
            return mh_make_cycle(2032u, comp_uid, 2, 2, u, k);
        }
        // Future Euro cycles (2036, 2040, ...): deterministic regional multi-host bids
        struct EuroBid { uint8_t cnt; uint8_t auto_c; int32_t u[4]; };
        static const EuroBid kEuroBids[8] = {
            { 2, 2, { MF_NAT_ESP, MF_NAT_POR, 0, 0 } },                         // 2036 Iberia
            { 4, 2, { MF_NAT_SWE, MF_NAT_NOR, MF_NAT_DEN, MF_NAT_FIN } },       // 2040 Nordic 4
            { 3, 3, { MF_NAT_FRA, MF_NAT_BEL, MF_NAT_NED, 0 } },                // 2044 Benelux-France
            { 2, 2, { MF_NAT_POL, MF_NAT_UKR, 0, 0 } },                         // 2048 Poland-Ukraine
            { 1, 1, { MF_NAT_GER, 0, 0, 0 } },                                  // 2052 Germany
            { 2, 2, { MF_NAT_AUT, MF_NAT_SUI, 0, 0 } },                         // 2056 Alpine
            { 3, 3, { MF_NAT_CRO, MF_NAT_SRB, MF_NAT_GRE, 0 } },                // 2060 Balkans
            { 3, 3, { MF_NAT_CZE, MF_NAT_SVK, MF_NAT_HUN, 0 } },                // 2064 Central Europe
        };
        uint32_t slot = ((year - 2036u) / 4u) % 8u;
        const auto& b = kEuroBids[slot];
        const int32_t k[4] = { MF_CONT_UEFA, MF_CONT_UEFA, MF_CONT_UEFA, MF_CONT_UEFA };
        return mh_make_cycle(year, comp_uid, b.auto_c, b.cnt, b.u, k);
    }

    if (comp_uid == MF_UID_WORLD_CUP) {
        if (year <= 2026u) {
            // World Cup 2026: USA / Mexico / Canada (3 CONCACAF auto-hosts!)
            const int32_t u[] = { MF_NAT_USA, MF_NAT_MEX, MF_NAT_CAN };
            const int32_t k[] = { MF_CONT_CONCACAF, MF_CONT_CONCACAF, MF_CONT_CONCACAF };
            return mh_make_cycle(2026u, comp_uid, 3, 3, u, k);
        }
        if (year <= 2030u) {
            // World Cup 2030: Spain / Portugal / Morocco (2 UEFA + 1 CAF auto-hosts!)
            const int32_t u[] = { MF_NAT_ESP, MF_NAT_POR, MF_NAT_MAR };
            const int32_t k[] = { MF_CONT_UEFA, MF_CONT_UEFA, MF_CONT_CAF };
            return mh_make_cycle(2030u, comp_uid, 3, 3, u, k);
        }
        if (year <= 2034u) {
            // World Cup 2034: Saudi Arabia (1 AFC auto-host)
            const int32_t u[] = { MF_NAT_KSA };
            const int32_t k[] = { MF_CONT_AFC };
            return mh_make_cycle(2034u, comp_uid, 1, 1, u, k);
        }
        // Future World Cup cycles (2038+): rotating cross-confederation multi-host bids
        struct WcBid { uint8_t cnt; uint8_t auto_c; int32_t u[3]; int32_t c[3]; };
        static const WcBid kWcBids[8] = {
            { 3, 3, { MF_NAT_ARG, MF_NAT_URU, MF_NAT_PAR }, { MF_CONT_CONMEBOL, MF_CONT_CONMEBOL, MF_CONT_CONMEBOL } }, // 2038
            { 3, 3, { MF_NAT_ENG, MF_NAT_SCO, MF_NAT_WAL }, { MF_CONT_UEFA, MF_CONT_UEFA, MF_CONT_UEFA } },             // 2042
            { 2, 2, { MF_NAT_AUS, MF_NAT_NZL, 0          }, { MF_CONT_AFC, MF_CONT_OFC, 0 } },                          // 2046
            { 2, 2, { MF_NAT_EGY, MF_NAT_RSA, 0          }, { MF_CONT_CAF, MF_CONT_CAF, 0 } },                          // 2050
            { 3, 3, { MF_NAT_GER, MF_NAT_NED, MF_NAT_BEL }, { MF_CONT_UEFA, MF_CONT_UEFA, MF_CONT_UEFA } },             // 2054
            { 2, 2, { MF_NAT_JPN, MF_NAT_KOR, 0          }, { MF_CONT_AFC, MF_CONT_AFC, 0 } },                          // 2058
            { 3, 3, { MF_NAT_COL, MF_NAT_ECU, MF_NAT_PER }, { MF_CONT_CONMEBOL, MF_CONT_CONMEBOL, MF_CONT_CONMEBOL } }, // 2062
            { 1, 1, { MF_NAT_BRA, 0,          0          }, { MF_CONT_CONMEBOL, 0, 0 } },                               // 2066
        };
        uint32_t slot = ((year - 2038u) / 4u) % 8u;
        const auto& b = kWcBids[slot];
        return mh_make_cycle(year, comp_uid, b.auto_c, b.cnt, b.u, b.c);
    }

    MultiHostCycle empty{};
    return empty;
}

// =============================================================================
// 2B. Unified Historical, Confirmed & Future Tournament Host Authority + Guard
//     Prevents impossible hosts (Nepal 128, Senegal 41 for WC 2010, microstates)
//     across BOTH main (2024/25) and exp/multi-era (1999..2026+) for ALL cycles!
// =============================================================================
struct MfVerifiedHostEntry {
    uint32_t comp_uid;
    uint16_t year;
    int32_t  host1_uid;
    int32_t  host2_uid;
};

static const MfVerifiedHostEntry kMfVerifiedHosts[] = {
    // --- FIFA World Cup (1301385) ---
    { 1301385u, 2002u,  116,  135 }, // Japan / South Korea
    { 1301385u, 2006u,  771,   -1 }, // Germany
    { 1301385u, 2010u,   45,   -1 }, // South Africa (NEVER Senegal 41!)
    { 1301385u, 2014u, 1651,   -1 }, // Brazil
    { 1301385u, 2018u,  791,   -1 }, // Russia
    { 1301385u, 2022u,  132,   -1 }, // Qatar (NEVER Nepal 128!)
    { 1301385u, 2026u,  390,   -1 }, // USA (+ MEX/CAN via MultiHost)
    { 1301385u, 2030u,  796,  788 }, // Spain / Portugal (+ MAR via MultiHost)
    { 1301385u, 2034u,  133,   -1 }, // Saudi Arabia

    // --- UEFA European Championship (1301388) ---
    { 1301388u, 2000u,  757,  784 }, // Belgium / Netherlands
    { 1301388u, 2004u,  788,   -1 }, // Portugal
    { 1301388u, 2008u,  755,  798 }, // Austria / Switzerland (NEVER Sweden 797!)
    { 1301388u, 2012u,  787,  800 }, // Poland / Ukraine
    { 1301388u, 2016u,  769,   -1 }, // France
    { 1301388u, 2020u,  765,   -1 }, // England (Pan-European, Wembley final)
    { 1301388u, 2024u,  771,   -1 }, // Germany
    { 1301388u, 2028u,  765,  789 }, // UK & Ireland
    { 1301388u, 2032u,  776,  799 }, // Italy / Turkiye

    // --- FIFA Confederations Cup (131306, retired after 2017) ---
    { 131306u,  2001u,  135,  116 }, // South Korea / Japan
    { 131306u,  2003u,  769,   -1 }, // France
    { 131306u,  2005u,  771,   -1 }, // Germany
    { 131306u,  2009u,   45,   -1 }, // South Africa
    { 131306u,  2013u, 1651,   -1 }, // Brazil
    { 131306u,  2017u,  791,   -1 }, // Russia

    // --- CONMEBOL Copa America (1301389) ---
    { 1301389u, 2001u, 1653,   -1 }, // Colombia
    { 1301389u, 2004u, 1656,   -1 }, // Peru
    { 1301389u, 2007u, 1658,   -1 }, // Venezuela
    { 1301389u, 2011u, 1649,   -1 }, // Argentina
    { 1301389u, 2015u, 1652,   -1 }, // Chile
    { 1301389u, 2016u,  390,   -1 }, // USA (Centenario)
    { 1301389u, 2019u, 1651,   -1 }, // Brazil
    { 1301389u, 2021u, 1651,   -1 }, // Brazil
    { 1301389u, 2024u,  390,   -1 }, // USA

    // --- CAF Africa Cup of Nations (1301390) ---
    { 1301390u, 2000u,   21,   38 }, // Ghana / Nigeria
    { 1301390u, 2002u,   31,   -1 }, // Mali
    { 1301390u, 2004u,   51,   -1 }, // Tunisia
    { 1301390u, 2006u,   16,   -1 }, // Egypt
    { 1301390u, 2008u,   21,   -1 }, // Ghana
    { 1301390u, 2010u,    6,   -1 }, // Angola
    { 1301390u, 2012u,   19,   17 }, // Gabon / Equatorial Guinea
    { 1301390u, 2013u,   45,   -1 }, // South Africa
    { 1301390u, 2015u,   17,   -1 }, // Equatorial Guinea
    { 1301390u, 2017u,   19,   -1 }, // Gabon
    { 1301390u, 2019u,   16,   -1 }, // Egypt
    { 1301390u, 2021u,   11,   -1 }, // Cameroon
    { 1301390u, 2023u,   24,   -1 }, // Ivory Coast
    { 1301390u, 2025u,   34,   -1 }, // Morocco
    { 1301390u, 2027u,   25,   48 }, // Kenya / Tanzania (+ Uganda)

    // --- AFC Asian Cup (102414) ---
    { 102414u,  2000u,  123,   -1 }, // Lebanon (UID 123; 122 is Laos!)
    { 102414u,  2004u,  110,   -1 }, // China PR
    { 102414u,  2007u,  113,  125 }, // Indonesia / Malaysia (4-host 2007)
    { 102414u,  2011u,  132,   -1 }, // Qatar
    { 102414u,  2015u, 1435,   -1 }, // Australia
    { 102414u,  2019u,  143,   -1 }, // United Arab Emirates
    { 102414u,  2023u,  132,   -1 }, // Qatar
    { 102414u,  2024u,  132,   -1 }, // Qatar (played Jan-Feb 2024)
    { 102414u,  2027u,  133,   -1 }, // Saudi Arabia

    // --- Summer Olympics Football (1301387) ---
    { 1301387u, 2000u, 1435,   -1 }, // Australia
    { 1301387u, 2004u,  772,   -1 }, // Greece
    { 1301387u, 2008u,  110,   -1 }, // China PR
    { 1301387u, 2012u,  765,   -1 }, // Great Britain (England)
    { 1301387u, 2016u, 1651,   -1 }, // Brazil
    { 1301387u, 2020u,  116,   -1 }, // Japan
    { 1301387u, 2024u,  769,   -1 }, // France
    { 1301387u, 2028u,  390,   -1 }, // USA
    { 1301387u, 2032u, 1435,   -1 }, // Australia

    // --- CONCACAF Gold Cup (145509) ---
    { 145509u,  2000u,  390,   -1 }, // USA
    { 145509u,  2002u,  390,   -1 }, // USA
    { 145509u,  2003u,  390,  379 }, // USA / Mexico
    { 145509u,  2005u,  390,   -1 }, // USA
    { 145509u,  2007u,  390,   -1 }, // USA
    { 145509u,  2009u,  390,   -1 }, // USA
    { 145509u,  2011u,  390,   -1 }, // USA
    { 145509u,  2013u,  390,   -1 }, // USA
    { 145509u,  2015u,  390,  364 }, // USA / Canada
    { 145509u,  2017u,  390,   -1 }, // USA
    { 145509u,  2019u,  390,  366 }, // USA / Costa Rica
    { 145509u,  2021u,  390,   -1 }, // USA
    { 145509u,  2023u,  390,  364 }, // USA / Canada
    { 145509u,  2025u,  390,  364 }, // USA / Canada

    // --- OFC Nations Cup (129986) ---
    { 129986u,  2000u, 1441,   -1 }, // Tahiti
    { 129986u,  2002u, 1438,   -1 }, // New Zealand
    { 129986u,  2004u, 1435,   -1 }, // Australia
    { 129986u,  2008u, 1438,   -1 }, // New Zealand
    { 129986u,  2012u, 1440,   -1 }, // Solomon Islands
    { 129986u,  2016u, 1439,   -1 }, // Papua New Guinea
    { 129986u,  2024u, 1437, 1443 }, // Fiji / Vanuatu

    // --- UEFA Euro U-21 (150783) ---
    { 150783u,  2000u,  794,   -1 }, // Slovakia
    { 150783u,  2002u,  798,   -1 }, // Switzerland
    { 150783u,  2004u,  771,   -1 }, // Germany
    { 150783u,  2006u,  788,   -1 }, // Portugal
    { 150783u,  2007u,  784,   -1 }, // Netherlands
    { 150783u,  2009u,  797,   -1 }, // Sweden
    { 150783u,  2011u,  764,   -1 }, // Denmark
    { 150783u,  2013u,  775,   -1 }, // Israel
    { 150783u,  2015u,  763,   -1 }, // Czechia
    { 150783u,  2017u,  787,   -1 }, // Poland
    { 150783u,  2019u,  776,  792 }, // Italy / San Marino
    { 150783u,  2021u,  773,  795 }, // Hungary / Slovenia
    { 150783u,  2023u,  790,  770 }, // Romania / Georgia
    { 150783u,  2025u,  794,   -1 }, // Slovakia
    { 150783u,  2027u,  752,  802 }, // Albania / Serbia

    // --- UEFA Euro U-19 (150786) ---
    { 150786u,  2000u,  771,   -1 }, { 150786u,  2001u,  768,   -1 },
    { 150786u,  2002u,  786,   -1 }, { 150786u,  2003u,  778,   -1 },
    { 150786u,  2004u,  798,   -1 }, { 150786u,  2005u,  785,   -1 },
    { 150786u,  2006u,  787,   -1 }, { 150786u,  2007u,  755,   -1 },
    { 150786u,  2008u,  763,   -1 }, { 150786u,  2009u,  800,   -1 },
    { 150786u,  2010u,  769,   -1 }, { 150786u,  2011u,  790,   -1 },
    { 150786u,  2012u,  766,   -1 }, { 150786u,  2013u,  779,   -1 },
    { 150786u,  2014u,  773,   -1 }, { 150786u,  2015u,  772,   -1 },
    { 150786u,  2016u,  771,   -1 }, { 150786u,  2017u,  770,   -1 },
    { 150786u,  2018u,  768,   -1 }, { 150786u,  2019u,  754,   -1 },
    { 150786u,  2022u,  794,   -1 }, { 150786u,  2023u,  782,   -1 },
    { 150786u,  2024u,  785,   -1 }, { 150786u,  2025u,  790,   -1 },
    { 150786u,  2026u,  801,   -1 }, { 150786u,  2027u,  763,   -1 },
};
static constexpr int MF_VERIFIED_HOST_COUNT =
    static_cast<int>(sizeof(kMfVerifiedHosts) / sizeof(kMfVerifiedHosts[0]));

// Strict confederation & infrastructure host-eligibility guard:
// Blocks impossible hosts (Nepal 128, microstates, wrong confederation, invalid <=0 UIDs)
// from ever being accepted as hosts for World Cup, Euro, Copa America, AFCON, or Asian Cup!
static inline bool mf_is_valid_major_host_nation_pure(uint32_t comp_uid, int32_t nat_uid) {
    if (nat_uid <= 0) return false;
    auto in_list = [](int32_t u, const int32_t* arr, int n) -> bool {
        for (int i = 0; i < n; ++i) if (arr[i] == u) return true;
        return false;
    };
    if (comp_uid == 1301385u) { // FIFA World Cup: major football infrastructure nations ONLY (0 Nepal, 0 microstates!)
        static const int32_t kWcValid[] = {
            765, 796, 771, 769, 776, 788, 784, 757, 791, 797, 787, 800, 798, 755, 799, 793, 801, 789,
            390, 379, 364,
            1651, 1649, 1657, 1655, 1652, 1653, 1656, 1654,
            116, 135, 1435, 133, 132, 110, 143,
            45, 34, 16, 38, 5, 51,
            1438
        };
        return in_list(nat_uid, kWcValid, static_cast<int>(sizeof(kWcValid) / sizeof(kWcValid[0])));
    }
    if (comp_uid == 1301388u) { // UEFA Euro: infrastructure-ready UEFA associations only
        static const int32_t kEuroValid[] = {
            765, 796, 771, 769, 776, 788, 784, 757, 791, 797, 786, 764, 768,
            787, 800, 798, 755, 799, 793, 801, 789, 785, 761, 802, 772, 763,
            794, 773, 790, 760
        };
        return in_list(nat_uid, kEuroValid, static_cast<int>(sizeof(kEuroValid) / sizeof(kEuroValid[0])));
    }
    if (comp_uid == 1301389u) { // Copa America: CONMEBOL + invited USA/MEX/CAN
        static const int32_t kCopaValid[] = { 1649, 1650, 1651, 1652, 1653, 1654, 1655, 1656, 1657, 1658, 390, 379, 364 };
        return in_list(nat_uid, kCopaValid, static_cast<int>(sizeof(kCopaValid) / sizeof(kCopaValid[0])));
    }
    if (comp_uid == 1301390u) { // AFCON: infrastructure-ready CAF associations
        static const int32_t kAfconValid[] = {
            16, 34, 45, 51, 5, 38, 21, 11, 24, 41, 31, 6, 19, 17, 25, 48, 52, 54, 55, 9, 53
        };
        return in_list(nat_uid, kAfconValid, static_cast<int>(sizeof(kAfconValid) / sizeof(kAfconValid[0])));
    }
    if (comp_uid == 102414u) { // AFC Asian Cup: infrastructure-ready AFC associations (0 Nepal 128!)
        static const int32_t kAsianValid[] = {
            116, 135, 1435, 133, 132, 143, 110, 114, 115, 144, 117, 113, 125, 140, 145, 123
        };
        return in_list(nat_uid, kAsianValid, static_cast<int>(sizeof(kAsianValid) / sizeof(kAsianValid[0])));
    }
    if (comp_uid == 145509u) { // CONCACAF Gold Cup
        static const int32_t kGoldValid[] = { 390, 379, 364, 366, 377, 382, 376 };
        return in_list(nat_uid, kGoldValid, static_cast<int>(sizeof(kGoldValid) / sizeof(kGoldValid[0])));
    }
    if (comp_uid == 129986u) { // OFC Nations Cup
        static const int32_t kOfcValid[] = { 1438, 1435, 1437, 1443, 1440, 1439, 1441 };
        return in_list(nat_uid, kOfcValid, static_cast<int>(sizeof(kOfcValid) / sizeof(kOfcValid[0])));
    }
    if (comp_uid == 1301387u) { // Summer Olympics
        static const int32_t kOlyValid[] = { 1435, 772, 110, 765, 1651, 116, 769, 390, 771, 796, 776, 135, 364, 132, 133 };
        return in_list(nat_uid, kOlyValid, static_cast<int>(sizeof(kOlyValid) / sizeof(kOlyValid[0])));
    }
    return true;
}

// Unified verified host resolver for historical, confirmed (2000..2034), AND future (2035+) cycles!
static inline bool mf_resolve_verified_tournament_host_pure(uint32_t comp_uid,
                                                            uint16_t year,
                                                            bool     comp_allows_cohost,
                                                            int32_t* out_h1,
                                                            int32_t* out_h2,
                                                            bool     include_future_rotation = true) {
    if (out_h1) *out_h1 = -1;
    if (out_h2) *out_h2 = -1;

    // 1. Exact historical & confirmed table (2000..2034)
    for (int i = 0; i < MF_VERIFIED_HOST_COUNT; ++i) {
        if (kMfVerifiedHosts[i].comp_uid == comp_uid && kMfVerifiedHosts[i].year == year) {
            int32_t h1 = kMfVerifiedHosts[i].host1_uid;
            int32_t h2 = kMfVerifiedHosts[i].host2_uid;
            if (!comp_allows_cohost || h2 <= 0 || h2 == h1) h2 = -1;
            if (out_h1) *out_h1 = h1;
            if (out_h2) *out_h2 = h2;
            return (h1 > 0);
        }
    }
    if (!include_future_rotation) return false;

    // 2. Future cycles (>= 2035 for WC/Euro/Olympics, >= 2028 for regional cups):
    //    Deterministic realistic rotating hosts -> ZERO impossible hosts (Nepal/microstates) EVER!
    if ((comp_uid == 1301385u && year >= 2035u) || (comp_uid == 1301388u && year >= 2035u)) {
        MultiHostCycle cyc = mh_resolve_cycle(static_cast<int32_t>(comp_uid), year);
        if (cyc.total_hosts >= 1u && cyc.host_uids[0] > 0) {
            int32_t h1 = cyc.host_uids[0];
            int32_t h2 = (comp_allows_cohost && cyc.total_hosts >= 2u && cyc.host_uids[1] != h1) ? cyc.host_uids[1] : -1;
            if (out_h1) *out_h1 = h1;
            if (out_h2) *out_h2 = h2;
            return true;
        }
    }
    if (comp_uid == 1301389u && year >= 2028u) { // Copa America rotating CONMEBOL + USA
        static const int32_t kCopaRot[8] = { 1654, 1653, 1649, 1651, 1657, 1652, 1656, 390 };
        int32_t h1 = kCopaRot[((year - 2028u) / 4u) % 8u];
        if (out_h1) *out_h1 = h1;
        return true;
    }
    if (comp_uid == 1301390u && year >= 2028u) { // AFCON rotating viable CAF hosts
        static const int32_t kAfconRot[8] = { 16, 45, 38, 5, 41, 34, 21, 51 };
        int32_t h1 = kAfconRot[((year - 2028u) / 2u) % 8u];
        if (out_h1) *out_h1 = h1;
        return true;
    }
    if (comp_uid == 102414u && year >= 2028u) { // AFC Asian Cup rotating major AFC hosts
        static const int32_t kAsianRot[8] = { 135, 1435, 116, 143, 144, 110, 132, 133 };
        int32_t h1 = kAsianRot[((year - 2028u) / 4u) % 8u];
        if (out_h1) *out_h1 = h1;
        return true;
    }
    if (comp_uid == 145509u && year >= 2027u) { // CONCACAF Gold Cup
        int32_t h1 = 390;
        int32_t h2 = (comp_allows_cohost && (((year - 2027u) / 2u) % 2u == 0u)) ? 364 : -1;
        if (out_h1) *out_h1 = h1;
        if (out_h2) *out_h2 = h2;
        return true;
    }
    if (comp_uid == 1301387u && year >= 2036u) { // Summer Olympics rotating major hosts
        static const int32_t kOlyRot[6] = { 771, 796, 135, 776, 364, 132 };
        int32_t h1 = kOlyRot[((year - 2036u) / 4u) % 6u];
        if (out_h1) *out_h1 = h1;
        return true;
    }
    if (comp_uid == 150783u && year >= 2029u) { // UEFA Euro U-21
        static const int32_t kU21Rot[8] = { 788, 784, 764, 787, 797, 763, 755, 757 };
        int32_t h1 = kU21Rot[((year - 2029u) / 2u) % 8u];
        if (out_h1) *out_h1 = h1;
        return true;
    }
    return false;
}

static inline bool mh_is_auto_host_uid(const MultiHostCycle& c, int32_t nat_uid) {
    if (nat_uid <= 0) return false;
    for (int i = 0; i < c.auto_qual_count; ++i) {
        if (c.host_uids[i] == nat_uid) return true;
    }
    return false;
}

static inline bool mh_is_any_stadium_host_uid(const MultiHostCycle& c, int32_t nat_uid) {
    if (nat_uid <= 0) return false;
    for (int i = 0; i < c.total_hosts; ++i) {
        if (c.host_uids[i] == nat_uid) return true;
    }
    return false;
}

static inline int mh_count_auto_hosts_in_cont(const MultiHostCycle& c, int32_t cont_uid) {
    int n = 0;
    for (int i = 0; i < c.auto_qual_count; ++i) {
        if (c.host_conts[i] == cont_uid) ++n;
    }
    return n;
}

// Pure Gregorian day-of-week (Sakamoto): 0=Sunday, 1=Monday .. 6=Saturday
static inline int mf_gregorian_dow_sun0(int y, int m1, int d) {
    static const int kT[12] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    if (m1 < 3) --y;
    return (y + y / 4 - y / 100 + y / 400 + kT[m1 - 1] + d) % 7;
}

static inline bool mf_is_leap_year(int y) {
    return ((y % 4 == 0) && (y % 100 != 0)) || (y % 400 == 0);
}

// 0-based day-of-year (matching FM 2006 SI_DATE +0x00: Jan 1 == 0)
static inline uint16_t mf_gregorian_doy0(int y, int m1, int d) {
    static const int kCum[12] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
    int doy = kCum[(m1 >= 1 && m1 <= 12) ? (m1 - 1) : 0] + (d - 1);
    if (m1 > 2 && mf_is_leap_year(y)) ++doy;
    return static_cast<uint16_t>(doy);
}

// Unique Sunday in July 16..22 for FIFA World Cup Final (2026->Sun Jul 19, 2030->Sun Jul 21, 2034->Sun Jul 16, 2038->Sun Jul 18)
static inline uint8_t mf_wc48_final_jul_day(uint16_t yr) {
    for (int d = 16; d <= 22; ++d) {
        if (mf_gregorian_dow_sun0(static_cast<int>(yr), 7, d) == 0) {
            return static_cast<uint8_t>(d);
        }
    }
    return 19u;
}

// Unique Sunday in July 9..15 for UEFA Euro Final (2024->Sun Jul 14, 2028->Sun Jul 9, 2032->Sun Jul 11)
static inline uint8_t mf_euro24_final_jul_day(uint16_t yr) {
    for (int d = 9; d <= 15; ++d) {
        if (mf_gregorian_dow_sun0(static_cast<int>(yr), 7, d) == 0) {
            return static_cast<uint8_t>(d);
        }
    }
    return 14u;
}

enum MhFixtureRoundTier : uint8_t {
    MH_RND_GROUP = 0u,
    MH_RND_R32   = 1u,
    MH_RND_R16   = 2u,
    MH_RND_QF    = 3u,
    MH_RND_SF    = 4u,
    MH_RND_3RD   = 5u,
    MH_RND_FINAL = 6u,
};

// Pure fixture round classifier: uses STAGE_NAME ID ([fx + 0x5C]) FIRST, then exact Gregorian date ([fx + 0x3C]/[fx + 0x3E])!
static inline MhFixtureRoundTier mh_classify_fixture_round_pure(int32_t  cuid,
                                                                uint16_t yr,
                                                                uint16_t f_doy,
                                                                uint32_t stage_name_id) {
    if (stage_name_id == 0x14u) return MH_RND_FINAL;
    if (stage_name_id == 0x13u) return MH_RND_3RD;
    if (stage_name_id == 0x12u) return MH_RND_SF;
    if (stage_name_id == 0x11u) return MH_RND_QF;
    if (stage_name_id == 0xA5u || stage_name_id == 0x07u) return MH_RND_R16;
    if (stage_name_id == 0x06u) return MH_RND_R32;

    if (cuid == MF_UID_WORLD_CUP && f_doy > 0u) {
        uint16_t fin_doy = mf_gregorian_doy0(static_cast<int>(yr), 7, static_cast<int>(mf_wc48_final_jul_day(yr)));
        if (f_doy == fin_doy)           return MH_RND_FINAL;
        if (f_doy + 1u == fin_doy)      return MH_RND_3RD;
        if (f_doy + 5u >= fin_doy && f_doy + 3u <= fin_doy) return MH_RND_SF;
        if (f_doy + 10u >= fin_doy && f_doy + 7u <= fin_doy) return MH_RND_QF;
        if (f_doy + 15u >= fin_doy && f_doy + 12u <= fin_doy) return MH_RND_R16;
        if (f_doy + 22u >= fin_doy && f_doy + 17u <= fin_doy) return MH_RND_R32;
    } else if (cuid == MF_UID_EURO_CHAMP && f_doy > 0u) {
        uint16_t fin_doy = mf_gregorian_doy0(static_cast<int>(yr), 7, static_cast<int>(mf_euro24_final_jul_day(yr)));
        if (f_doy == fin_doy)           return MH_RND_FINAL;
        if (f_doy + 5u >= fin_doy && f_doy + 3u <= fin_doy) return MH_RND_SF;
        if (f_doy + 9u >= fin_doy && f_doy + 7u <= fin_doy) return MH_RND_QF;
        if (f_doy + 15u >= fin_doy && f_doy + 11u <= fin_doy) return MH_RND_R16;
    }
    return MH_RND_GROUP;
}

// Round-tiered minimum stadium capacity floor (eliminates tiny arenas like Tolka Park 9,680 in EURO 2028
// and guarantees 70k+ US mega-arenas for WC 2026 SF/Final & 55k+ mega-arenas for EURO 2028 SF/Final!).
static inline int32_t mh_min_capacity_for_round_pure(int32_t comp_uid, MhFixtureRoundTier rtier) {
    if (comp_uid == MF_UID_WORLD_CUP) {
        if (rtier == MH_RND_FINAL || rtier == MH_RND_SF) return 70000;
        if (rtier == MH_RND_QF || rtier == MH_RND_R16 || rtier == MH_RND_R32 || rtier == MH_RND_3RD) return 50000;
        return 40000;
    }
    if (comp_uid == MF_UID_EURO_CHAMP) {
        if (rtier == MH_RND_FINAL || rtier == MH_RND_SF) return 55000;
        if (rtier == MH_RND_QF || rtier == MH_RND_R16) return 40000;
        return 30000;
    }
    return 25000;
}

// Pure stadium host selector for any match in a multi-host finals tournament:
//   - Final match -> always primary host (host_uids[0])
//   - WC 2026 (USA+MEX+CAN): 100% USA from Quarter-Finals onward (QF/SF/3rd/Final),
//     and realistic ~75% USA / 12.5% MEX / 12.5% CAN neutral weighting in GS/R32/R16!
//   - EURO 2028 (ENG+SCO+WAL+IRL+NIR): SF & Final locked to England (Wembley / 55k+ arenas)!
//   - Match involving a co-host nation -> played on THAT host nation's soil (GS/early KO)
static inline int32_t mh_pick_stadium_host_uid(const MultiHostCycle& c,
                                               int32_t home_nat_uid,
                                               int32_t away_nat_uid,
                                               bool is_final,
                                               uint32_t fixture_hash,
                                               bool is_3rd_place = false,
                                               MhFixtureRoundTier rtier = MH_RND_GROUP) {
    if (c.total_hosts == 0u) return 0;
    if (is_final || rtier == MH_RND_FINAL || c.total_hosts == 1u) return c.host_uids[0];
    if (c.comp_uid == MF_UID_WORLD_CUP && c.year == 2026u && c.total_hosts == 3u) {
        // Real FIFA 2026 schedule: ALL matches from Quarter-Finals onward (QF, SF, 3rd, Final) are in the USA!
        if (is_3rd_place || rtier >= MH_RND_QF) return c.host_uids[0]; // USA (390)
        if (mh_is_any_stadium_host_uid(c, home_nat_uid)) return home_nat_uid;
        if (mh_is_any_stadium_host_uid(c, away_nat_uid)) return away_nat_uid;
        uint32_t w = (fixture_hash ^ (fixture_hash >> 13) ^ (fixture_hash >> 21)) & 7u; // 6/8 USA (75%), 1/8 MEX (12.5%), 1/8 CAN (12.5%)
        return (w < 6u) ? c.host_uids[0] : ((w == 6u) ? c.host_uids[1] : c.host_uids[2]);
    }
    if (c.comp_uid == MF_UID_EURO_CHAMP && c.year == 2028u && rtier >= MH_RND_SF) {
        return c.host_uids[0]; // England (Wembley / 55k+ venues for SF & Final)
    }
    if (is_3rd_place || rtier == MH_RND_3RD) return (c.total_hosts >= 2u) ? c.host_uids[1] : c.host_uids[0];
    if (mh_is_any_stadium_host_uid(c, home_nat_uid)) return home_nat_uid;
    if (mh_is_any_stadium_host_uid(c, away_nat_uid)) return away_nat_uid;
    return c.host_uids[fixture_hash % c.total_hosts];
}

// Verified server_db.dat World Cup Final stadium UIDs (100% deterministic per cycle!):
//   - 2026 (USA):          uid=103144 -> Rose Bowl (Pasadena, cap 92,542 — verified >= 70k US mega-arena!)
//   - 2030 (Spain):        uid=1056   -> Santiago Bernabeu (Madrid, cap 81,044)
//   - 2034 (Saudi Arabia): uid=136608 -> King Fahd International Stadium (Riyadh, cap 68,752)
//   - 2038+:               0 -> largest-capacity stadium (rank 0) in primary host nation!
static constexpr int32_t MF_STAD_WC2026_FINAL = 103144;
static constexpr int32_t MF_STAD_WC2030_FINAL = 1056;
static constexpr int32_t MF_STAD_WC2034_FINAL = 136608;

static inline int32_t mh_locked_wc_final_stadium_uid_pure(uint16_t year) {
    if (year <= 2026u) return MF_STAD_WC2026_FINAL;
    if (year <= 2030u) return MF_STAD_WC2030_FINAL;
    if (year <= 2034u) return MF_STAD_WC2034_FINAL;
    return 0;
}

// Verified European UEFA Super Cup rotating stadiums (present in ALL 1999..2026 FM 2006 DBs, cap >= 18.5k..98k):
//   - year <= 2012: returns 0 -> authentic Monaco (Stade Louis II, uid=926)
//   - year >= 2013: authentic 2013..2025 Super Cup arenas where present + premier European stadiums (0 consecutive repeats!)
static inline int32_t mh_pick_super_cup_stadium_uid_pure(uint16_t year) {
    if (year < 2013u) return 0; // Historically played at Stade Louis II, Monaco (1998..2012)
    static const int32_t kSuperCup2013_2025[13] = {
        102962,  // 2013: Ernst-Happel-Stadion (Vienna, 62k)
        102984,  // 2014: Millennium Stadium (Cardiff, 74.5k - host city!)
        1300401, // 2015: Boris Paichadze Dinamo Arena (Tbilisi, 54-74k - exact real venue!)
        1300450, // 2016: Lerkendal Stadion (Trondheim, 21k - exact real venue!)
        102971,  // 2017: Tose Proeski National Arena (Skopje - exact real venue!)
        1417,    // 2018: Johan Cruijff ArenA / Amsterdam ArenA (55k)
        1078,    // 2019: Mestalla (Valencia, 50-55k)
        741564,  // 2020: Estadio da Luz (Lisbon, 65k)
        1300842, // 2021: Windsor Park (Belfast - exact real venue!)
        102640,  // 2022: Hampden Park (Glasgow, 52k)
        1300548, // 2023: Georgios Karaiskakis (Piraeus, 33k - exact real venue!)
        102981,  // 2024: Arena Nationala / Lia Manoliu (Bucharest, 55-60k)
        1273     // 2025: Stadio Friuli (Udine, 25-41k - exact real venue!)
    };
    if (year <= 2025u) return kSuperCup2013_2025[year - 2013u];

    static const int32_t kSuperCupRotation[16] = {
        1317,    // Olympiastadion Berlin (74k)
        1205,    // San Siro (Milan, 75-85k)
        1211,    // Stadio Olimpico (Rome, 69-81k)
        1431,    // De Kuip (Rotterdam, 51k)
        741565,  // Estadio Jose Alvalade (Lisbon, 52k)
        102969,  // Wembley (London, 78-90k)
        400123,  // Stade de France (Paris, 80k)
        1293,    // Westfalenstadion / Signal Iduna Park (Dortmund, 81k)
        838,     // Parken (Copenhagen, 38-42k)
        115044,  // Lansdowne Road / Aviva (Dublin, 50k)
        102618,  // Celtic Park (Glasgow, 60k)
        1040,    // Camp Nou (Barcelona, 98k)
        102962,  // Ernst-Happel-Stadion (Vienna, 62k)
        102984,  // Millennium Stadium (Cardiff, 74.5k)
        1417,    // Johan Cruijff ArenA (Amsterdam, 55k)
        1300548  // Georgios Karaiskakis (Piraeus, 33k)
    };
    return kSuperCupRotation[(year - 2026u) % 16u];
}

struct MhFixtureVenueDecision {
    int32_t            host_nat_uid;
    uint8_t            forced_venue_type; // Always in [6..15] so 0x00B4E730 bypasses home-stadium branch!
    uint32_t           stadium_rank;      // 0 for Final, 0/1 for 3rd Place, 0..N-1 deterministic spread for others
    bool               force_neutral;     // Always true (fx[0x14]=1) across ALL WC-48 & Euro-24 stages!
    int32_t            locked_stadium_uid;// Non-zero for WC 2026/2030/2034 Final -> unconditionally enforced!
    int32_t            min_capacity;      // Round-tiered capacity floor (WC 40k/50k/70k, EURO 30k/40k/55k!)
    MhFixtureRoundTier round_tier;
};

static inline uint32_t mh_host_stadium_pool_size_pure(int32_t host_nat_uid) {
    switch (host_nat_uid) {
        case MF_NAT_USA: return 10u;
        case MF_NAT_MEX: return 3u;
        case MF_NAT_CAN: return 2u;
        case MF_NAT_ENG: case MF_NAT_GER: case MF_NAT_ESP: case MF_NAT_ITA: case MF_NAT_FRA: case MF_NAT_BRA: return 8u;
        default:         return 4u;
    }
}

static inline MhFixtureVenueDecision mh_resolve_fixture_venue_pure(const MultiHostCycle& c,
                                                                   int32_t home_nat_uid,
                                                                   int32_t away_nat_uid,
                                                                   bool is_final,
                                                                   bool is_3rd_place,
                                                                   uint32_t fixture_hash,
                                                                   MhFixtureRoundTier rtier = MH_RND_GROUP) {
    if (is_final) rtier = MH_RND_FINAL;
    else if (is_3rd_place) rtier = MH_RND_3RD;
    MhFixtureVenueDecision d{};
    d.round_tier         = rtier;
    d.host_nat_uid       = mh_pick_stadium_host_uid(c, home_nat_uid, away_nat_uid, is_final, fixture_hash, is_3rd_place, rtier);
    d.force_neutral      = true;
    d.locked_stadium_uid = 0;
    d.min_capacity       = mh_min_capacity_for_round_pure(c.comp_uid, rtier);
    uint32_t pool_sz     = mh_host_stadium_pool_size_pure(d.host_nat_uid);
    if (rtier == MH_RND_SF && pool_sz > 4u) pool_sz = 4u;
    uint32_t rank_hash   = ((fixture_hash >> 7) ^ (fixture_hash * 2246822519u) ^ 0x9E3779B1u);
    if (is_final || rtier == MH_RND_FINAL) {
        d.forced_venue_type  = 6u;
        d.stadium_rank       = 0u; // Biggest stadium in primary host nation (or locked Final arena!)
        if (c.comp_uid == MF_UID_WORLD_CUP) {
            d.locked_stadium_uid = mh_locked_wc_final_stadium_uid_pure(c.year);
        }
    } else if (is_3rd_place || rtier == MH_RND_3RD) {
        d.forced_venue_type = 7u;
        d.stadium_rank      = (c.total_hosts >= 2u && d.host_nat_uid != c.host_uids[0]) ? 0u : 1u;
    } else {
        d.forced_venue_type = static_cast<uint8_t>(6u + (rank_hash % 10u));
        d.stadium_rank      = (pool_sz > 1u) ? (rank_hash % pool_sz) : 0u;
    }
    return d;
}

// =============================================================================
// 3. Universal Best-3rd-Placed Group Ranker (Pure, 100% Unit-Testable!)
// =============================================================================
struct RankedGroupTeam {
    void*   team;
    int32_t team_uid;
    int     group_idx;      // 0..11 (A..L)
    int     rank_in_group;  // 0=1st, 1=2nd, 2=3rd, 3=4th
    int     played;
    int     won;
    int     gf;
    int     ga;
    int     pts;
    int     rep;            // FIFA/team reputation tiebreaker
};

// Standard UEFA / FIFA ranking comparator (descending).
// When normalize_by_played == true (e.g. Euro Qualifiers mixing 5- and 6-team groups),
// compares PPG (pts * 1000 / played) -> GD/G -> GF/G -> W/G for 100% mathematical fairness!
static inline bool mf_ranked_team_better(const RankedGroupTeam& a, const RankedGroupTeam& b,
                                         bool normalize_by_played = false) {
    if (normalize_by_played && a.played > 0 && b.played > 0 && a.played != b.played) {
        int a_ppg = (a.pts * 1000) / a.played;
        int b_ppg = (b.pts * 1000) / b.played;
        if (a_ppg != b_ppg) return a_ppg > b_ppg;
        int a_gdg = ((a.gf - a.ga) * 1000) / a.played;
        int b_gdg = ((b.gf - b.ga) * 1000) / b.played;
        if (a_gdg != b_gdg) return a_gdg > b_gdg;
        int a_gfg = (a.gf * 1000) / a.played;
        int b_gfg = (b.gf * 1000) / b.played;
        if (a_gfg != b_gfg) return a_gfg > b_gfg;
    } else {
        if (a.pts != b.pts) return a.pts > b.pts;
        int agd = a.gf - a.ga;
        int bgd = b.gf - b.ga;
        if (agd != bgd) return agd > bgd;
        if (a.gf != b.gf) return a.gf > b.gf;
    }
    if (a.won != b.won) return a.won > b.won;
    if (a.rep != b.rep) return a.rep > b.rep;
    return a.team_uid < b.team_uid;
}

static inline void mf_sort_ranked_teams(RankedGroupTeam* arr, int n, bool normalize_by_played = false) {
    for (int i = 1; i < n; ++i) {
        RankedGroupTeam key = arr[i];
        int j = i - 1;
        while (j >= 0 && mf_ranked_team_better(key, arr[j], normalize_by_played)) {
            arr[j + 1] = arr[j];
            --j;
        }
        arr[j + 1] = key;
    }
}

// =============================================================================
// 4. Shared Runtime Helpers (VEH-Guarded) & Multi-Host Engine Hooks
// =============================================================================
static inline void* mf_find_nation_by_uid(int32_t nat_uid) {
    if (nat_uid <= 0) return nullptr;
    DbTable* nat_db = *reinterpret_cast<DbTable**>(VA_NATION_DB_TABLE);
    if (!is_plausible_ptr(nat_db)) return nullptr;
    return hook_find_by_uid(nat_db, nullptr, nat_uid);
}

static inline void* mf_get_senior_team_of_nation(void* nat) {
    if (!is_plausible_ptr(nat)) return nullptr;
    uint8_t* nb = reinterpret_cast<uint8_t*>(nat);
    if (static_cast<int8_t>(nb[0x6C]) <= 0) return nullptr;
    void* arr = nb + 0x64;
    void** vt = *reinterpret_cast<void***>(arr);
    if (!is_plausible_ptr(vt)) return nullptr;
    using Get0Fn = void* (__thiscall*)(void* arr, int idx);
    auto fn = reinterpret_cast<Get0Fn>(vt[10]); // +0x28
    if (!is_plausible_ptr(reinterpret_cast<void*>(fn))) return nullptr;
    void* tm = fn(arr, 0);
    return is_plausible_ptr(tm) ? tm : nullptr;
}

static inline int32_t mf_get_team_nation_uid(void* team) {
    if (!is_plausible_ptr(team)) return 0;
    using GetNatFn = void* (__thiscall*)(void* tm);
    void* nat = reinterpret_cast<GetNatFn>(VA_TEAM_GET_NATION)(team);
    if (!is_plausible_ptr(nat)) return 0;
    return safe_get_uid(nat);
}

static inline bool mf_comp_uses_multihost(int32_t comp_uid) {
    if (!mf_multihost_active()) return false;
    if (comp_uid == MF_UID_EURO_CHAMP && mf_euro24_active()) return true;
    if (comp_uid == MF_UID_WORLD_CUP  && mf_wc48_active())   return true;
    return false;
}

static inline uint16_t mf_comp_year(const void* comp) {
    if (!is_plausible_ptr(comp)) return 0u;
    return *reinterpret_cast<const uint16_t*>(reinterpret_cast<const uint8_t*>(comp) + 0x9C);
}

// Binary-verified safe stage lookup for ANY STAGE subtype (CUP_STAGE*, LEAGUE_STAGE*, GROUP_STAGE*)!
// CRITICAL: 0x00AC5550 performs __RTDynamicCast<GROUP_STAGE*> and ALWAYS returns NULL for LEAGUE_STAGE & CUP_STAGE!
// Calling 0x00AC7280(comp, stg_idx, -1, 0) after verifying active-comp +0x90/+0x98 returns the raw STAGE* cleanly!
static inline void* mf_comp_get_stage_safe(void* comp, uint8_t stg_idx) {
    if (!is_plausible_ptr(comp)) return nullptr;
    const uintptr_t vt = *reinterpret_cast<const uintptr_t*>(comp);
    if (vt < 0x00E00000u || vt > 0x01380000u) return nullptr;
    const uint8_t* cb = reinterpret_cast<const uint8_t*>(comp);
    const uintptr_t arr_vt = *reinterpret_cast<const uintptr_t*>(cb + 0x90);
    const int8_t stg_cnt = *reinterpret_cast<const int8_t*>(cb + 0x98);
    if (arr_vt < 0x00E00000u || arr_vt > 0x01380000u) return nullptr;
    if (stg_cnt <= 0 || stg_cnt > 32 || static_cast<int8_t>(stg_idx) >= stg_cnt) return nullptr;
    using GetStageRawFn = void* (__thiscall*)(void*, uint8_t, int32_t, uint8_t);
    void* stg = reinterpret_cast<GetStageRawFn>(VA_MF_COMP_GET_STAGE_RAW)(comp, stg_idx, -1, 0u);
    return is_plausible_ptr(stg) ? stg : nullptr;
}

// Read sorted LEAGUE_STAGE table row [rank] from a GROUP_STAGE's group [g_idx]
static bool mf_read_group_row(void* grp_stage, int g_idx, int rank, RankedGroupTeam* out) {
    if (!is_plausible_ptr(grp_stage) || !out || g_idx < 0 || rank < 0) return false;
    uint8_t* gs = reinterpret_cast<uint8_t*>(grp_stage);
    int8_t ng = static_cast<int8_t>(gs[0x30]);
    if (g_idx >= ng) return false;
    void* grp_vec = gs + 0x28;
    void** gvt = *reinterpret_cast<void***>(grp_vec);
    if (!is_plausible_ptr(gvt)) return false;
    using VecGetFn = void* (__thiscall*)(void* v, int idx);
    uint8_t* grp = reinterpret_cast<uint8_t*>(reinterpret_cast<VecGetFn>(gvt[10])(grp_vec, g_idx));
    if (!is_plausible_ptr(grp)) return false;
    uint8_t* lss = *reinterpret_cast<uint8_t**>(grp + 0x24);
    if (!is_plausible_ptr(lss)) return false;
    if (lss[0x0D] & 1u) {
        reinterpret_cast<void (__thiscall*)(void*)>(VA_LEAGUE_STG_SORT)(grp);
    }
    int8_t nt = static_cast<int8_t>(lss[0x0B]);
    if (rank >= nt) return false;
    uint8_t* rows = *reinterpret_cast<uint8_t**>(grp + 0x1C);
    if (!is_plausible_ptr(rows)) return false;
    uint8_t* row = rows + static_cast<size_t>(rank) * 0x4Cu;
    void* tm = *reinterpret_cast<void**>(row + 0x00);
    if (!is_plausible_ptr(tm)) return false;

    out->team          = tm;
    out->team_uid      = safe_get_uid(tm);
    out->group_idx     = g_idx;
    out->rank_in_group = rank;
    out->played        = static_cast<int>(row[0x14]);
    out->won           = static_cast<int>(row[0x15]);
    out->gf            = static_cast<int>(*reinterpret_cast<const int16_t*>(row + 0x1A));
    out->ga            = static_cast<int>(*reinterpret_cast<const int16_t*>(row + 0x1C));
    out->pts           = static_cast<int>(*reinterpret_cast<const int16_t*>(row + 0x1E));
    // Read TEAM reputation safely ([TEAM + 0x6C], binary-verified; +0x54 is COMP* division!)
    int16_t trep = *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(tm) + 0x6C);
    out->rep = (trep >= 0 && trep <= 10000) ? static_cast<int>(trep) : 0;
    return true;
}

// --- Multi-Host Engine Detours ---
using MhSlot68Fn        = void    (__thiscall*)(void* comp);
using MhHostsHasFn      = uint8_t (__thiscall*)(void* comp, void* team);
using MhStadiumPickFn   = void    (__thiscall*)(void* sched, void* fixture, void* nation, uint32_t rank);
using MhAssignStadiumFn = void    (__thiscall*)(void* sched, void* fixture, uint32_t venue_type);
using MhEuroHcntFn      = uint8_t (__thiscall*)(void* comp);
using MhWcCountContFn   = uint8_t (__thiscall*)(void* comp, int32_t cont_uid, int32_t region_uid);

static MhSlot68Fn        g_orig_mh_slot68         = nullptr;
static MhHostsHasFn      g_orig_mh_hosts_has      = nullptr;
static MhStadiumPickFn   g_orig_mh_stadium        = nullptr;
static MhAssignStadiumFn g_orig_mh_assign_stadium = nullptr;
static MhEuroHcntFn      g_orig_mh_euro_hcnt      = nullptr;
static MhWcCountContFn   g_orig_mh_wc_cont_cnt    = nullptr;
static volatile uint32_t g_mh_assign_forced_cnt   = 0u;
static volatile uint32_t g_mh_foreign_repaired_cnt= 0u;

struct MhSlot68Ctx {
    void* comp;
    bool  handled;
};

static void __cdecl mh_slot68_inner(void* raw) {
    auto* c = reinterpret_cast<MhSlot68Ctx*>(raw);
    c->handled = false;
    if (!is_plausible_ptr(c->comp)) return;
    int32_t uid = safe_get_uid(c->comp);
    uint16_t yr = mf_comp_year(c->comp);
    if (!mf_multihost_active_for_comp_year(uid, yr)) return;

    MultiHostCycle cyc = mh_resolve_cycle(uid, yr);
    if (cyc.total_hosts == 0u) return;

    // Sync native HOST_RECORD (+0x08 primary, +0x0C secondary) so native UI shows hosts cleanly
    using GetHostsFn = void* (__thiscall*)(void* comp, uint8_t flag);
    void* hrec = reinterpret_cast<GetHostsFn>(VA_COMP_GET_HOSTS)(c->comp, 0u);
    if (is_plausible_ptr(hrec)) {
        void* n0 = mf_find_nation_by_uid(cyc.host_uids[0]);
        void* n1 = (cyc.total_hosts >= 2u) ? mf_find_nation_by_uid(cyc.host_uids[1]) : nullptr;
        if (n0) *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(hrec) + 0x08) = n0;
        *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(hrec) + 0x0C) = n1;
    }

    // Register ALL auto_qual_count host teams directly via COMP::add_team (0x00AC4D20)
    using AddTeamFn = void (__thiscall*)(void* comp, void* team, uint8_t seed, uint8_t flag, uint8_t force_dup);
    auto add_tm = reinterpret_cast<AddTeamFn>(VA_COMP_ADD_QUAL_TEAM);
    int added = 0;
    for (int i = 0; i < cyc.auto_qual_count; ++i) {
        void* nat = mf_find_nation_by_uid(cyc.host_uids[i]);
        void* tm  = mf_get_senior_team_of_nation(nat);
        if (tm) {
            add_tm(c->comp, tm, 0u, 1u, 0u);
            ++added;
        }
    }
    if (g_mf_cfg.log_events) {
        log_newgame_diag("MULTIHOST_SLOT68: comp=%d yr=%u total_hosts=%u auto_qual=%u added=%d primary=%d",
                         uid, static_cast<unsigned>(yr), static_cast<unsigned>(cyc.total_hosts),
                         static_cast<unsigned>(cyc.auto_qual_count), added, cyc.host_uids[0]);
    }
    c->handled = true;
}

static void __fastcall hook_mh_slot68_add_hosts(void* comp, void* /*edx*/) {
    if (g_mf_cfg.enabled && g_mf_cfg.multihost && is_plausible_ptr(comp)) {
        MhSlot68Ctx ctx{ comp, false };
        if (run_guarded_call(&mh_slot68_inner, &ctx) && ctx.handled) {
            return;
        }
    }
    if (g_orig_mh_slot68) g_orig_mh_slot68(comp);
}

struct MhHostsHasCtx {
    void*   comp;
    void*   team;
    bool    handled;
    uint8_t result;
};

static void __cdecl mh_hosts_contains_inner(void* raw) {
    auto* c = reinterpret_cast<MhHostsHasCtx*>(raw);
    c->handled = false;
    c->result  = 0u;
    if (!is_plausible_ptr(c->comp) || !is_plausible_ptr(c->team)) return;
    int32_t uid = safe_get_uid(c->comp);
    uint16_t yr = mf_comp_year(c->comp);
    if (uid == MF_UID_EURO_QUAL) {
        // Guard against any direct Euro-Qual host check reading stale Euro-2008 SUI/AUT HOST_RECORD!
        void* parent = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(c->comp) + 0xD4);
        yr = is_plausible_ptr(parent) ? mf_comp_year(parent) : (yr + 2u);
        uid = MF_UID_EURO_CHAMP;
    }
    if (!mf_multihost_active_for_comp_year(uid, yr)) return;

    MultiHostCycle cyc = mh_resolve_cycle(uid, yr);
    if (cyc.total_hosts == 0u) return;
    int32_t nat_uid = mf_get_team_nation_uid(c->team);
    c->handled = true;
    c->result  = mh_is_auto_host_uid(cyc, nat_uid) ? 1u : 0u;
}

static uint8_t __fastcall hook_mh_hosts_contains(void* comp, void* /*edx*/, void* team) {
    if (g_mf_cfg.enabled && g_mf_cfg.multihost && is_plausible_ptr(comp) && is_plausible_ptr(team)) {
        MhHostsHasCtx ctx{ comp, team, false, 0u };
        if (run_guarded_call(&mh_hosts_contains_inner, &ctx) && ctx.handled) {
            return ctx.result;
        }
    }
    return g_orig_mh_hosts_has ? g_orig_mh_hosts_has(comp, team) : 0u;
}

// Binary-verified via STADIUM::get_nation (0x00A93830):
//   STADIUM + 0x2C = CITY* (NOT +0x48 which is owner_club!), CITY + 0x2C = NATION*!
// Fixing +0x48 -> +0x2C eliminates the v0.4.1.5 WC-2026 Rose Bowl single-stadium bug!
static inline int32_t mf_get_stadium_nation_uid(const void* stadium) {
    if (!is_plausible_ptr(stadium)) return 0;
    if (*reinterpret_cast<const uintptr_t*>(stadium) != VA_MF_STADIUM_VT) return 0;
    const void* city = *reinterpret_cast<const void* const*>(reinterpret_cast<const uint8_t*>(stadium) + 0x2Cu);
    if (!is_plausible_ptr(city)) return 0;
    if (*reinterpret_cast<const uintptr_t*>(city) != VA_MF_CITY_VT) return 0;
    const void* nat = *reinterpret_cast<const void* const*>(reinterpret_cast<const uint8_t*>(city) + 0x2Cu);
    if (!is_plausible_ptr(nat)) return 0;
    if (*reinterpret_cast<const uintptr_t*>(nat) != VA_MF_NATION_VT) return 0;
    return *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(nat) + 0x14u);
}

static inline void* mf_find_stadium_by_uid(int32_t stad_uid) {
    if (stad_uid <= 0) return nullptr;
    DbTable* st_db = *reinterpret_cast<DbTable**>(VA_MF_STADIUM_DB_TABLE);
    if (!is_plausible_ptr(st_db)) return nullptr;
    void* st = hook_find_by_uid(st_db, nullptr, stad_uid);
    if (!is_plausible_ptr(st)) return nullptr;
    if (*reinterpret_cast<const uintptr_t*>(st) != VA_MF_STADIUM_VT) return nullptr;
    if (safe_get_uid(st) != stad_uid) return nullptr;
    return st;
}

// Direct STADIUM DB scanner enforcing round-tiered minimum capacity floors + combined co-host fallback:
//   1. First scans target_nat_uid stadiums with cap >= min_cap (top-12 descending).
//   2. If target_nat_uid lacks arenas >= min_cap (e.g. NIR/IRL in EURO 2028 SF/Final or small co-hosts),
//      falls back to the combined pool of ALL co-hosts in cyc with cap >= min_cap!
//   3. Only relaxes min_cap -> 15000 if no co-host has any arena >= min_cap (never picks < 15k tiny grounds!).
static void* mf_find_host_stadium_in_db_ex(const MultiHostCycle* cyc, int32_t target_nat_uid,
                                           uint32_t rank, int32_t min_cap) {
    if (target_nat_uid <= 0 && (!cyc || cyc->total_hosts == 0u)) return nullptr;
    DbTable* st_db = *reinterpret_cast<DbTable**>(VA_MF_STADIUM_DB_TABLE);
    if (!is_plausible_ptr(st_db) || !is_plausible_ptr(st_db->arr)) return nullptr;
    int32_t total = st_db->arr->count;
    if (total <= 0 || total > 65536) return nullptr;
    void** arr_vt = st_db->arr->vtable;
    if (!is_plausible_ptr(arr_vt)) return nullptr;
    using GetIdxFn = void* (__thiscall*)(void*, int32_t);
    auto arr_at = reinterpret_cast<GetIdxFn>(arr_vt[10]);

    struct Cand { void* st; int32_t cap; };
    auto scan_pool = [&](bool combined_cohosts, int32_t floor_cap) -> void* {
        Cand top[12]{};
        int nt = 0;
        for (int32_t i = 0; i < total; ++i) {
            void* st = arr_at(st_db->arr, i);
            if (!is_plausible_ptr(st)) continue;
            if (*reinterpret_cast<const uintptr_t*>(st) != VA_MF_STADIUM_VT) continue;
            int32_t snat = mf_get_stadium_nation_uid(st);
            if (!combined_cohosts) {
                if (snat != target_nat_uid) continue;
            } else {
                if (!cyc || !mh_is_any_stadium_host_uid(*cyc, snat)) continue;
            }
            int32_t cap = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(st) + 0x34u);
            if (cap < floor_cap || cap > 250000) continue;
            int pos = nt;
            if (nt < 12) {
                ++nt;
            } else if (cap <= top[11].cap) {
                continue;
            } else {
                pos = 11;
            }
            while (pos > 0 && cap > top[pos - 1].cap) {
                top[pos] = top[pos - 1];
                --pos;
            }
            top[pos] = { st, cap };
        }
        return (nt > 0) ? top[rank % static_cast<uint32_t>(nt)].st : nullptr;
    };

    int32_t eff_floor = (min_cap > 5000) ? min_cap : 5000;
    if (void* st = scan_pool(false, eff_floor)) return st;
    if (cyc && cyc->total_hosts > 1u) {
        if (void* st = scan_pool(true, eff_floor)) return st;
    }
    if (eff_floor > 15000) {
        if (void* st = scan_pool(false, 15000)) return st;
        if (cyc && cyc->total_hosts > 1u) {
            if (void* st = scan_pool(true, 15000)) return st;
        }
    }
    return scan_pool(false, 5000);
}

static void* mf_find_host_stadium_in_db(int32_t target_nat_uid, uint32_t rank) {
    return mf_find_host_stadium_in_db_ex(nullptr, target_nat_uid, rank, 5000);
}

static inline uint32_t mf_read_fixture_stage_name_id(const uint8_t* fx) {
    if (!is_plausible_ptr(fx)) return 0u;
    void* stg_nm = *reinterpret_cast<void* const*>(fx + 0x5Cu);
    if (!is_plausible_ptr(stg_nm)) return 0u;
    int32_t id = safe_get_uid(stg_nm);
    return (id > 0) ? static_cast<uint32_t>(id) : 0u;
}

static inline int32_t mf_get_stadium_capacity(const void* st) {
    if (!is_plausible_ptr(st)) return 0;
    if (*reinterpret_cast<const uintptr_t*>(st) != VA_MF_STADIUM_VT) return 0;
    return *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(st) + 0x34u);
}

static inline void mh_classify_finals_date(int32_t cuid, uint16_t yr, uint16_t f_doy,
                                           bool& out_is_final, bool& out_is_3rd) {
    out_is_final = false;
    out_is_3rd   = false;
    MhFixtureRoundTier rt = mh_classify_fixture_round_pure(cuid, yr, f_doy, 0u);
    if (rt == MH_RND_FINAL) out_is_final = true;
    else if (rt == MH_RND_3RD) out_is_3rd = true;
}

struct MhStadiumCtx {
    void*    fixture;
    void*    orig_nation;
    uint32_t orig_rank;
    void*    new_nation;
    uint32_t new_rank;
};

static void __cdecl mh_stadium_pick_inner(void* raw) {
    auto* c = reinterpret_cast<MhStadiumCtx*>(raw);
    c->new_nation = c->orig_nation;
    c->new_rank   = c->orig_rank;
    if (!is_plausible_ptr(c->fixture)) return;
    uint8_t* fx = reinterpret_cast<uint8_t*>(c->fixture);
    void* comp = *reinterpret_cast<void* const*>(fx + 0x08);
    if (!is_plausible_ptr(comp)) return;
    int32_t cuid = safe_get_uid(comp);
    uint16_t yr = mf_comp_year(comp);
    if (!mf_multihost_active_for_comp_year(cuid, yr)) return;

    MultiHostCycle cyc = mh_resolve_cycle(cuid, yr);
    if (cyc.total_hosts < 1u) return;

    void* home_tm = *reinterpret_cast<void* const*>(fx + 0x1C);
    void* away_tm = *reinterpret_cast<void* const*>(fx + 0x28); // binary-verified via FIXTURE::get_team (0x00AD6240)
    int32_t h_nat = mf_get_team_nation_uid(home_tm);
    int32_t a_nat = mf_get_team_nation_uid(away_tm);
    // Binary-verified FIXTURE_CORE offsets: +0x38 is SI_DATE_TIME vtable; +0x3C = doy, +0x3E = year, +0x5C = STAGE_NAME*!
    uint16_t f_doy = *reinterpret_cast<const uint16_t*>(fx + 0x3Cu);
    uint16_t f_yr  = *reinterpret_cast<const uint16_t*>(fx + 0x3Eu);
    uint16_t eff_yr = (f_yr >= 2016u && f_yr <= 2200u) ? f_yr : yr;
    uint32_t stg_nm_id = mf_read_fixture_stage_name_id(fx);
    MhFixtureRoundTier rtier = mh_classify_fixture_round_pure(cuid, eff_yr, f_doy, stg_nm_id);
    bool is_final = (rtier == MH_RND_FINAL);
    bool is_3rd   = (rtier == MH_RND_3RD);

    uint32_t fhash = static_cast<uint32_t>(h_nat * 2654435761u) ^
                     static_cast<uint32_t>(a_nat * 2246822519u) ^
                     static_cast<uint32_t>(f_doy * 40503u) ^
                     static_cast<uint32_t>(c->orig_rank * 7919u);

    MhFixtureVenueDecision dec = mh_resolve_fixture_venue_pure(cyc, h_nat, a_nat, is_final, is_3rd, fhash, rtier);
    void* picked_nat = mf_find_nation_by_uid(dec.host_nat_uid);
    if (picked_nat) {
        c->new_nation = picked_nat;
        fx[0x14] = 1u;
        c->new_rank = dec.stadium_rank;
    }
}

static void __fastcall hook_mh_stadium_select(void* sched, void* /*edx*/,
                                              void* fixture, void* nation, uint32_t rank) {
    void* eff_nat = nation;
    uint32_t eff_rank = rank;
    if (g_mf_cfg.enabled && g_mf_cfg.multihost && is_plausible_ptr(fixture)) {
        MhStadiumCtx ctx{ fixture, nation, rank, nation, rank };
        if (run_guarded_call(&mh_stadium_pick_inner, &ctx)) {
            eff_nat  = ctx.new_nation;
            eff_rank = ctx.new_rank;
        }
    }
    if (g_orig_mh_stadium) g_orig_mh_stadium(sched, fixture, eff_nat, eff_rank);
}

// Hook FIXTURE_SCHEDULER::assign_stadium (0x00B4E730) directly!
struct MhAssignPreCtx {
    void*    fixture;
    uint32_t orig_vtype;
    uint32_t new_vtype;
    bool     is_target;
    bool     is_final;
    int32_t  locked_stadium_uid;
    int32_t  picked_nat_uid;
    uint32_t picked_rank;
    int32_t  min_capacity;
    MultiHostCycle cyc;
};

// UEFA Nations League Stage 5 (Final Four) single-host venue bridge (populated by uefa_nations_league_mod.h)
static int32_t  g_nl_finals_host_nat_uid  = 0;
static uint16_t g_nl_finals_host_cycle_yr = 0u;
static uint32_t g_nl_finals_host_sf_seq   = 0u;

// Pure deterministic Stage 5 Final Four stadium-slot selector (ALL 4 matches in ONE chosen host nation!)
static inline bool nl_stage5_host_venue_spec_pure(int32_t host_nat_uid, uint32_t stg_nm_id, uint32_t sf_seq,
                                                  int32_t* out_nat_uid, uint32_t* out_rank,
                                                  int32_t* out_min_cap, bool* out_is_final) {
    if (host_nat_uid <= 0) return false;
    if (stg_nm_id != 0x12u && stg_nm_id != 0x13u && stg_nm_id != 0x14u) return false;
    if (out_nat_uid)  *out_nat_uid  = host_nat_uid;
    if (out_is_final) *out_is_final = (stg_nm_id == 0x14u);
    if (stg_nm_id == 0x14u) {
        if (out_rank)    *out_rank    = 0u;      // Final: host's flagship #1 stadium
        if (out_min_cap) *out_min_cap = 35000;
    } else if (stg_nm_id == 0x13u) {
        if (out_rank)    *out_rank    = 1u;      // 3rd Place: host's #2 large stadium (graceful fallback to #1)
        if (out_min_cap) *out_min_cap = 22000;
    } else {
        if (out_rank)    *out_rank    = (sf_seq & 1u); // SF1 -> #1 stadium, SF2 -> #2 stadium (same host country!)
        if (out_min_cap) *out_min_cap = 25000;
    }
    return true;
}

static void __cdecl mh_assign_pre_inner(void* raw) {
    auto* c = reinterpret_cast<MhAssignPreCtx*>(raw);
    c->new_vtype          = c->orig_vtype;
    c->is_target          = false;
    c->is_final           = false;
    c->locked_stadium_uid = 0;
    c->min_capacity       = 5000;
    if (!is_plausible_ptr(c->fixture)) return;
    uint8_t* fx = reinterpret_cast<uint8_t*>(c->fixture);
    void* comp = *reinterpret_cast<void* const*>(fx + 0x08);
    if (!is_plausible_ptr(comp)) return;
    int32_t cuid = safe_get_uid(comp);
    uint16_t yr = mf_comp_year(comp);
    uint16_t f_doy = *reinterpret_cast<const uint16_t*>(fx + 0x3Cu);
    uint16_t f_yr  = *reinterpret_cast<const uint16_t*>(fx + 0x3Eu);

    // UEFA Nations League Stage 5 (Final Four: Semi-Finals 0x12, 3rd Place 0x13, Final 0x14):
    // Route ALL 4 matches to verified top stadium(s) of the ONE selected finalist host nation!
    if (cuid == 131306 && g_nl_finals_host_nat_uid > 0) {
        uint32_t nl_stg_nm = mf_read_fixture_stage_name_id(fx);
        int32_t nl_nat = 0, nl_cap = 25000;
        uint32_t nl_rank = 0u;
        bool nl_is_fin = false;
        if (nl_stage5_host_venue_spec_pure(g_nl_finals_host_nat_uid, nl_stg_nm, g_nl_finals_host_sf_seq,
                                           &nl_nat, &nl_rank, &nl_cap, &nl_is_fin)) {
            if (nl_stg_nm == 0x12u) ++g_nl_finals_host_sf_seq;
            c->is_target          = true;
            c->is_final           = nl_is_fin;
            c->locked_stadium_uid = 0;
            c->new_vtype          = 6u;
            c->picked_nat_uid     = nl_nat;
            c->picked_rank        = nl_rank;
            c->min_capacity       = nl_cap;
            c->cyc.comp_uid       = 131306;
            c->cyc.year           = (g_nl_finals_host_cycle_yr >= 2018u) ? g_nl_finals_host_cycle_yr : yr;
            c->cyc.total_hosts    = 1u;
            c->cyc.host_uids[0]   = nl_nat;
            fx[0x14]              = 1u;
            return;
        }
    }

    // UEFA Super Cup (1301397): historic Monaco (Stade Louis II) through 2012;
    // rotating top European stadiums from 2013/14 onward across ALL eras!
    if (cuid == MF_UID_SUPER_CUP) {
        uint16_t sc_yr = (f_yr >= 1995u && f_yr <= 2200u) ? f_yr : yr;
        int32_t sc_stad_uid = mh_pick_super_cup_stadium_uid_pure(sc_yr);
        if (sc_stad_uid > 0) {
            c->is_target          = true;
            c->is_final           = true;
            c->locked_stadium_uid = sc_stad_uid;
            c->new_vtype          = 6u;
            c->min_capacity       = 18000;
            c->cyc.comp_uid       = MF_UID_SUPER_CUP;
            c->cyc.year           = sc_yr;
            c->cyc.total_hosts    = 0u;
            fx[0x14]              = 1u;
        }
        return;
    }

    if (!mf_multihost_active_for_comp_year(cuid, yr)) return;

    MultiHostCycle cyc = mh_resolve_cycle(cuid, yr);
    if (cyc.total_hosts < 1u) return;

    void* home_tm = *reinterpret_cast<void* const*>(fx + 0x1C);
    void* away_tm = *reinterpret_cast<void* const*>(fx + 0x28);
    int32_t h_nat = mf_get_team_nation_uid(home_tm);
    int32_t a_nat = mf_get_team_nation_uid(away_tm);
    // Binary-verified FIXTURE_CORE offsets: +0x3C = doy, +0x3E = year, +0x5C = STAGE_NAME*!
    uint16_t eff_yr = (f_yr >= 2016u && f_yr <= 2200u) ? f_yr : yr;
    uint32_t stg_nm_id = mf_read_fixture_stage_name_id(fx);
    MhFixtureRoundTier rtier = mh_classify_fixture_round_pure(cuid, eff_yr, f_doy, stg_nm_id);
    bool is_final = (rtier == MH_RND_FINAL);
    bool is_3rd   = (rtier == MH_RND_3RD);

    uint32_t seq_salt = g_mh_assign_forced_cnt;
    uint32_t fhash = static_cast<uint32_t>(h_nat * 2654435761u) ^
                     static_cast<uint32_t>(a_nat * 2246822519u) ^
                     static_cast<uint32_t>(f_doy * 40503u) ^
                     static_cast<uint32_t>(seq_salt * 2654435761u) ^
                     static_cast<uint32_t>(c->orig_vtype * 131u);
    MhFixtureVenueDecision dec = mh_resolve_fixture_venue_pure(cyc, h_nat, a_nat, is_final, is_3rd, fhash, rtier);

    c->is_target          = true;
    c->is_final           = is_final;
    c->locked_stadium_uid = dec.locked_stadium_uid;
    c->new_vtype          = dec.forced_venue_type;
    c->picked_nat_uid     = dec.host_nat_uid;
    c->picked_rank        = dec.stadium_rank;
    c->min_capacity       = dec.min_capacity;
    c->cyc                = cyc;
    fx[0x14]              = 1u;
    ++g_mh_assign_forced_cnt;
}

struct MhAssignPostCtx {
    void*          sched;
    void*          fixture;
    bool           is_final;
    int32_t        locked_stadium_uid;
    int32_t        picked_nat_uid;
    uint32_t       picked_rank;
    int32_t        min_capacity;
    MultiHostCycle cyc;
};

static void __cdecl mh_assign_post_inner(void* raw) {
    auto* c = reinterpret_cast<MhAssignPostCtx*>(raw);
    if (!is_plausible_ptr(c->fixture)) return;
    uint8_t* fx = reinterpret_cast<uint8_t*>(c->fixture);
    fx[0x14] = 1u;
    if (c->is_final) {
        void* fin_st = (c->locked_stadium_uid > 0) ? mf_find_stadium_by_uid(c->locked_stadium_uid) : nullptr;
        if (!fin_st && c->cyc.total_hosts > 0u) {
            fin_st = mf_find_host_stadium_in_db_ex(&c->cyc, c->cyc.host_uids[0], 0u, c->min_capacity);
            if (!fin_st) fin_st = mf_find_host_stadium_in_db_ex(&c->cyc, c->cyc.host_uids[0], 0u, 5000);
        }
        if (fin_st) {
            *reinterpret_cast<void**>(fx + 0x10) = fin_st;
            fx[0x14] = 1u;
            if (g_mf_cfg.log_events) {
                log_newgame_diag("WC_FINAL_STADIUM_LOCKED: comp=%d yr=%u stadium_uid=%d cap=%d (wanted_uid=%d host=%d)",
                                 c->cyc.comp_uid, static_cast<unsigned>(c->cyc.year),
                                 safe_get_uid(fin_st), mf_get_stadium_capacity(fin_st), c->locked_stadium_uid,
                                 (c->cyc.total_hosts > 0u) ? c->cyc.host_uids[0] : 0);
            }
            return;
        }
    }
    void* cur_st = *reinterpret_cast<void* const*>(fx + 0x10);
    int32_t cur_snat = mf_get_stadium_nation_uid(cur_st);
    int32_t cur_cap  = mf_get_stadium_capacity(cur_st);
    // Reject foreign venues, under-capacity venues (e.g. Tolka Park 9,680 in EURO 2028!), or rank-0 monopoly!
    bool want_pool_override = (cur_snat != c->picked_nat_uid) || (cur_cap < c->min_capacity);
    if (!want_pool_override && c->picked_rank > 0u && is_plausible_ptr(cur_st)) {
        void* rank0_st = mf_find_host_stadium_in_db_ex(&c->cyc, c->picked_nat_uid, 0u, c->min_capacity);
        if (rank0_st && cur_st == rank0_st) want_pool_override = true;
    }
    if (is_plausible_ptr(cur_st) && mh_is_any_stadium_host_uid(c->cyc, cur_snat) && !want_pool_override) {
        return; // Valid host-nation stadium meeting round capacity floor!
    }
    void* db_st = mf_find_host_stadium_in_db_ex(&c->cyc, c->picked_nat_uid, c->picked_rank, c->min_capacity);
    if (!db_st && c->picked_rank > 0u) {
        db_st = mf_find_host_stadium_in_db_ex(&c->cyc, c->picked_nat_uid, 0u, c->min_capacity);
    }
    if (!db_st && c->min_capacity > 5000) {
        db_st = mf_find_host_stadium_in_db_ex(&c->cyc, c->picked_nat_uid, 0u, 5000);
    }
    if (!db_st && c->cyc.total_hosts > 0u) {
        db_st = mf_find_host_stadium_in_db_ex(&c->cyc, c->cyc.host_uids[0], c->picked_rank, c->min_capacity);
    }
    if (db_st) {
        *reinterpret_cast<void**>(fx + 0x10) = db_st;
        fx[0x14] = 1u;
        ++g_mh_foreign_repaired_cnt;
        return;
    }
    if (g_orig_mh_stadium && is_plausible_ptr(c->sched)) {
        void* pnat = mf_find_nation_by_uid(c->picked_nat_uid);
        if (pnat) g_orig_mh_stadium(c->sched, c->fixture, pnat, c->picked_rank);
    }
    fx[0x14] = 1u;
    ++g_mh_foreign_repaired_cnt;
}

static void __fastcall hook_mh_assign_stadium(void* sched, void* /*edx*/,
                                              void* fixture, uint32_t venue_type) {
    uint32_t eff_vtype = venue_type;
    MhAssignPreCtx pre{ fixture, venue_type, venue_type, false, false, 0, 0, 0u, 5000, {} };
    if (is_plausible_ptr(fixture)) {
        if (run_guarded_call(&mh_assign_pre_inner, &pre) && pre.is_target) {
            eff_vtype = pre.new_vtype;
        }
    }
    if (g_orig_mh_assign_stadium) {
        g_orig_mh_assign_stadium(sched, fixture, eff_vtype);
    }
    if (pre.is_target) {
        MhAssignPostCtx post{ sched, fixture, pre.is_final, pre.locked_stadium_uid, pre.picked_nat_uid, pre.picked_rank, pre.min_capacity, pre.cyc };
        run_guarded_call(&mh_assign_post_inner, &post);
    }
}

struct MhEuroHcntCtx {
    void*   comp;
    bool    handled;
    uint8_t cnt;
};

static void __cdecl mh_euro_hcnt_inner(void* raw) {
    auto* c = reinterpret_cast<MhEuroHcntCtx*>(raw);
    c->handled = false;
    c->cnt = 1u;
    if (!is_plausible_ptr(c->comp)) return;
    int32_t uid = safe_get_uid(c->comp);
    if (uid != MF_UID_EURO_CHAMP) return;
    uint16_t yr = mf_comp_year(c->comp);
    if (!mf_multihost_active_for_comp_year(uid, yr)) return;
    MultiHostCycle cyc = mh_resolve_cycle(uid, yr);
    c->cnt = cyc.auto_qual_count;
    c->handled = true;
}

static uint8_t __fastcall hook_mh_euro_hosts_count(void* comp, void* /*edx*/) {
    if (g_mf_cfg.enabled && g_mf_cfg.multihost && g_mf_cfg.euro24 && is_plausible_ptr(comp)) {
        MhEuroHcntCtx ctx{ comp, false, 1u };
        if (run_guarded_call(&mh_euro_hcnt_inner, &ctx) && ctx.handled) {
            return ctx.cnt;
        }
    }
    return g_orig_mh_euro_hcnt ? g_orig_mh_euro_hcnt(comp) : 1u;
}

struct MhWcContCntCtx {
    void*   comp;
    int32_t cont_uid;
    int32_t region_uid;
    bool    handled;
    uint8_t cnt;
};

static void __cdecl mh_wc_cont_cnt_inner(void* raw) {
    auto* c = reinterpret_cast<MhWcContCntCtx*>(raw);
    c->handled = false;
    c->cnt = 0u;
    if (!is_plausible_ptr(c->comp)) return;
    if (c->region_uid != -1) return; // preserve native sub-region filtering if ever queried
    int32_t uid = safe_get_uid(c->comp);
    uint16_t yr = mf_comp_year(c->comp);
    if (!mf_multihost_active_for_comp_year(uid, yr)) return;
    MultiHostCycle cyc = mh_resolve_cycle(uid, yr);
    if (cyc.total_hosts == 0u) return;
    c->cnt = static_cast<uint8_t>(mh_count_auto_hosts_in_cont(cyc, c->cont_uid));
    c->handled = true;
}

static uint8_t __fastcall hook_mh_wc_count_hosts_cont(void* comp, void* /*edx*/,
                                                      int32_t cont_uid, int32_t region_uid) {
    if (g_mf_cfg.enabled && g_mf_cfg.multihost && region_uid == -1 && is_plausible_ptr(comp)) {
        MhWcContCntCtx ctx{ comp, cont_uid, region_uid, false, 0u };
        if (run_guarded_call(&mh_wc_cont_cnt_inner, &ctx) && ctx.handled) {
            return ctx.cnt;
        }
    }
    return g_orig_mh_wc_cont_cnt ? g_orig_mh_wc_cont_cnt(comp, cont_uid, region_uid) : 0u;
}

// --- Block 0A + Block 1D Crash Shields:
//   * CUP_STAGE::create_single_fixture (0x00B44BF0) & FIXTURE_DETAIL::is_watched (0x00B007C0)
//   * CUP_STAGE::slot[0x98] (0x00B429F0) & DATABASE::write_team_to_msg (0x009E8BF0)
// Prevents BOTH 0x00B0096A AV AND 0x0050C941 -> EIP=0xE5DAE856 (Jan-Feb 2025 crash when a
// freed/reused non-TEAM object like PLAYER_BOOKING_COUNT@+0x38=0x0110D2BC leaks into CUP_STAGE/UI)! ---
using CupCreateFixFn     = uint8_t  (__thiscall*)(void* cs, void* rnd, int32_t m_idx);
using FixtureWatchFn     = uint8_t  (__thiscall*)(void* fd, void* a1, void* a2, void* fx, void* a4);
using CupSlot98Fn        = uint16_t (__thiscall*)(void* cs, void* tie_side, void* out_list, void* p_obj, void* p_flg);
using CupSendDrawNewsFn  = void     (__thiscall*)(void* cs, void* rnd, void* tie);
using NewsSendToTeamFn   = uint8_t  (__thiscall*)(void* nm, void* item, void* tm, uint32_t a3, uint32_t a4);
using TeamGetHumanMgrFn  = void*    (__thiscall*)(void* tm, uint8_t flag);
using DbWriteTeamFn      = uint8_t  (__thiscall*)(void* db, void* tm, void* stream, uint8_t flag);

static CupCreateFixFn    g_orig_cup_create_fix     = nullptr;
static FixtureWatchFn    g_orig_fixture_watch      = nullptr;
static CupSlot98Fn       g_orig_cup_slot98         = nullptr;
static CupSendDrawNewsFn g_orig_cup_send_draw_news = nullptr;
static NewsSendToTeamFn  g_orig_news_send_to_team  = nullptr;
static TeamGetHumanMgrFn g_orig_team_get_human_mgr = nullptr;
static DbWriteTeamFn     g_orig_db_write_team      = nullptr;
static uint32_t          g_cup_bad_team_cnt        = 0u;
static uint32_t          g_fx_watch_guard_cnt      = 0u;
static uint32_t          g_cup_slot98_guard_cnt    = 0u;
static uint32_t          g_cup_draw_news_guard_cnt = 0u;
static uint32_t          g_news_send_team_guard_cnt = 0u;
static uint32_t          g_team_hmgr_guard_cnt     = 0u;
static uint32_t          g_db_wt_guard_cnt         = 0u;

static inline bool mf_team_ptr_valid_for_fixture(void* tm) {
    if (!tm) return true; // NULL is handled cleanly by native code
    if (!is_plausible_ptr(tm)) return false;
    uintptr_t vt = team_vtable_or_zero(tm);
    // Strict binary-verified TEAM_BASE hierarchy check (ONLY 3 valid vtables in fm2006_2024.exe!):
    // Rejects freed/reused mimalloc objects (e.g. PLAYER_BOOKING_COUNT 0x0110D2BC, STEP_ARRAY 0x00EB4ECC)!
    if (vt != VA_TEAM_VT_EARLY && vt != VA_NATTEAM_VT && vt != VA_MF_TEAM_BASE_VT) return false;
    const uint8_t* tb = reinterpret_cast<const uint8_t*>(tm);
    void* owner = *reinterpret_cast<void* const*>(tb + 0x38);
    if (!is_plausible_ptr(owner)) return false;
    uintptr_t ovt = team_vtable_or_zero(owner);
    // Validate owner strictly by primary object vtable vt (NOT tb[0x40], which can be non-zero on
    // valid club Reserve / Youth teams in FM 2006 — eliminates TEAM_HUMAN_MGR_GUARD false positives!).
    if (vt == VA_TEAM_VT_EARLY) {
        if (ovt == VA_MF_CLUB_VT) {
            void* nat = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(owner) + 0xDC);
            if (nat != nullptr && (!is_plausible_ptr(nat) || team_vtable_or_zero(nat) != VA_MF_NATION_VT)) return false;
            return true;
        }
        return (ovt == VA_MF_LEAGUE_BODY_CLUB_VT);
    }
    if (vt == VA_NATTEAM_VT) {
        return (ovt == VA_MF_NATION_VT);
    }
    // Base TEAM_BASE (0x010E16DC)
    return (ovt == VA_MF_CLUB_VT || ovt == VA_MF_NATION_VT || ovt == VA_MF_LEAGUE_BODY_CLUB_VT);
}

// =============================================================================
// 4b. Reliable CUP_STAGE Champion/Runner-Up Extractor & COMP_HISTORY Recorder
//     ROOT CAUSE FIX for "Победитель прошлого сезона" staying stuck on Real Madrid
//     / Olympiacos in Season 2025/26:
//       Stage 1 LEAGUE_STAGE (36-club Swiss) writes League Phase ranks 0..35 into
//       comp->+0xA4 (COMP_FATES), then Stage 2 CUP_STAGE Final writes ANOTHER
//       pos=0 (Final Winner) and pos=1 (Final Runner-Up). Vanilla 0x00AB7E00 aborts
//       when it sees two entries with pos==0 -> 0x00AC7590 NEVER calls 0x00AF9D90!
//     This module extracts the true knockout podium directly from the Final CUP_STAGE
//     and records it once per year into COMP_HISTORY (0x00AF9D90) with 0 duplicates!
// =============================================================================
struct MfCupPodium {
    void* winner;
    void* runner_up;
    void* third;
};

struct MfCupTeamRow {
    void*   team;
    uint8_t status; // 0 = Champion, 1 = Final Runner-Up, 2 = 3rd Place (or SF loser if 2 teams)
};

// Pure unit-testable podium resolver matching FM 2006 CUP_STAGE & 0x00AB7E00 semantics.
// v0.4.1.4 Hardening: When Final match participants [fin_h, fin_a] are provided, Winner & Runner-Up
// MUST come strictly from {fin_h, fin_a} so a 3rd-place playoff team can NEVER overwrite Champion!
static inline MfCupPodium mf_extract_cup_podium_pure(const MfCupTeamRow* rows, int n_rows,
                                                     void* final_home_fallback = nullptr,
                                                     void* final_away_fallback = nullptr,
                                                     void* third_home_fallback = nullptr,
                                                     void* third_away_fallback = nullptr) {
    MfCupPodium p{ nullptr, nullptr, nullptr };
    bool have_final_pair = (final_home_fallback != nullptr && final_away_fallback != nullptr &&
                            final_home_fallback != final_away_fallback);
    auto in_final_pair = [&](void* tm) -> bool {
        return tm && (tm == final_home_fallback || tm == final_away_fallback);
    };
    bool have_third_pair = (third_home_fallback != nullptr && third_away_fallback != nullptr &&
                            third_home_fallback != third_away_fallback);
    auto in_third_pair = [&](void* tm) -> bool {
        return tm && (tm == third_home_fallback || tm == third_away_fallback);
    };

    int third_cnt = 0;
    for (int i = 0; i < n_rows; ++i) {
        void* tm = rows[i].team;
        if (!tm) continue;
        if (rows[i].status == 0u) {
            if (!have_final_pair || in_final_pair(tm)) {
                if (!p.winner) p.winner = tm;
            } else if (have_third_pair && in_third_pair(tm) && !p.third) {
                // Legacy pre-v0.4.1.4 save safety: 3rd-place winner had status==0!
                p.third = tm;
                third_cnt = 1;
            }
        } else if (rows[i].status == 1u) {
            if (!have_final_pair || in_final_pair(tm)) {
                if (!p.runner_up) p.runner_up = tm;
            }
        } else if (rows[i].status == 2u) {
            if (!have_final_pair || !in_final_pair(tm)) {
                if (have_third_pair) {
                    if (in_third_pair(tm) && !p.third) { p.third = tm; third_cnt = 1; }
                } else {
                    if (third_cnt == 0) p.third = tm;
                    else p.third = nullptr; // >1 team with status==2 (SF losers, no 3rd-place playoff) -> clear 3rd!
                    ++third_cnt;
                }
            }
        }
    }
    // Derive missing runner-up (or winner) cleanly from the Final pair if one side is known
    if (have_final_pair) {
        if (p.winner && !p.runner_up) {
            p.runner_up = (final_home_fallback == p.winner) ? final_away_fallback : final_home_fallback;
        } else if (!p.winner && p.runner_up) {
            p.winner = (final_home_fallback == p.runner_up) ? final_away_fallback : final_home_fallback;
        }
        // Ensure 3rd place can never equal Winner or Runner-Up
        if (p.third && (p.third == p.winner || p.third == p.runner_up)) p.third = nullptr;
    }
    return p;
}

static bool g_nl_modern_history_active = false;

static inline bool mf_comp_uses_modern_history(int32_t uid, uint16_t comp_yr = 0u) {
    if (uid == MF_UID_UCL || uid == MF_UID_UEL) {
        return (comp_yr > 0u) ? mf_ucl_uel_36_active_for_season(comp_yr) : mf_ucl_uel_36_active();
    }
    if (uid == MF_UID_UECL) {
        return (comp_yr > 0u) ? mf_uecl_active_for_season(comp_yr) : mf_uecl_36_active();
    }
    if (uid == MF_UID_WORLD_CUP) {
        return (comp_yr > 0u) ? mf_wc48_active_for_cycle(comp_yr) : mf_wc48_active();
    }
    if (uid == MF_UID_EURO_CHAMP) {
        return (comp_yr > 0u) ? mf_euro24_active_for_year(comp_yr) : mf_euro24_active();
    }
    if (uid == 131306) return g_nl_modern_history_active;
    return false;
}

static inline uint8_t mf_comp_final_ko_stage_idx(int32_t uid) {
    if (uid == MF_UID_UCL || uid == MF_UID_UEL || uid == MF_UID_UECL) return 2u;
    if (uid == 131306)                                                return 5u; // UEFA Nations League Stage 5 Finals!
    return 1u; // World Cup 48 & Euro 24: Stage 0 = Groups, Stage 1 = Knockout!
}

// Checks if COMP_HISTORY ([comp + 0x1C]) already recorded this exact year (prevents duplicates!)
static inline bool mf_comp_history_has_year(void* comp, uint16_t yr) {
    if (!is_plausible_ptr(comp) || yr == 0u) return false;
    void* cur_h = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(comp) + 0x1C);
    if (!is_plausible_ptr(cur_h)) return false;
    uint16_t hyr = *reinterpret_cast<const uint16_t*>(reinterpret_cast<const uint8_t*>(cur_h) + 0x20);
    return (hyr == yr);
}

// Records (winner, runner_up, third) from a finished Knockout CUP_STAGE directly via native 0x00AF9D90!
static inline bool mf_record_cup_stage_winner_once(void* comp, void* cup_stage) {
    if (!is_plausible_ptr(comp) || !is_plausible_ptr(cup_stage)) return false;
    if (*reinterpret_cast<const uintptr_t*>(cup_stage) != VA_CUP_STAGE_VT) return false;

    uint16_t cur_yr = *reinterpret_cast<const volatile uint16_t*>(VA_GAME_YEAR_U16);
    if (cur_yr < 1998u) cur_yr = mf_comp_year(comp);
    if (cur_yr < 2016u) return false;
    if (mf_comp_history_has_year(comp, cur_yr)) return true; // already recorded for this year!

    void** svt = *reinterpret_cast<void***>(cup_stage);
    if (!is_plausible_ptr(svt)) return false;
    using CntFn = int16_t (__thiscall*)(void*);
    using RowFn = void*   (__thiscall*)(void*, int32_t);
    int16_t n = reinterpret_cast<CntFn>(svt[0xA0 / 4])(cup_stage);
    if (n <= 1 || n > 128) return false;

    MfCupTeamRow rows[128]{};
    int nr = 0;
    for (int16_t i = 0; i < n && nr < 128; ++i) {
        uint8_t* rec = reinterpret_cast<uint8_t*>(reinterpret_cast<RowFn>(svt[0xA4 / 4])(cup_stage, i));
        if (!is_plausible_ptr(rec)) continue;
        void* tm = *reinterpret_cast<void* const*>(rec + 0);
        if (!is_plausible_ptr(tm)) continue;
        rows[nr++] = { tm, rec[6] };
    }

    // Inspect Final round (nrnds - 1) & optional 3rd-place round (nrnds - 2 if 1 match!)
    void* fin_h = nullptr;
    void* fin_a = nullptr;
    void* p3_h  = nullptr;
    void* p3_a  = nullptr;
    const uint8_t* csb = reinterpret_cast<const uint8_t*>(cup_stage);
    const uint8_t* css = *reinterpret_cast<const uint8_t* const*>(csb + 0x1C);
    void* const* rnd_arr = *reinterpret_cast<void* const* const*>(csb + 0x28);
    const uint8_t* entries = *reinterpret_cast<const uint8_t* const*>(csb + 0x20);
    int16_t num_entries = *reinterpret_cast<const int16_t*>(csb + 0x24);
    if (is_plausible_ptr(css) && is_plausible_ptr(rnd_arr) && is_plausible_ptr(entries)) {
        int8_t nrnds = static_cast<int8_t>(css[0x14]);
        if (nrnds > 0 && nrnds <= 16) {
            const uint8_t* last_m = reinterpret_cast<const uint8_t*>(rnd_arr[nrnds - 1]);
            if (is_plausible_ptr(last_m)) {
                int16_t hi = *reinterpret_cast<const int16_t*>(last_m + 0);
                int16_t ai = *reinterpret_cast<const int16_t*>(last_m + 8);
                if (hi >= 0 && hi < num_entries) fin_h = *reinterpret_cast<void* const*>(entries + static_cast<size_t>(hi) * 8u);
                if (ai >= 0 && ai < num_entries) fin_a = *reinterpret_cast<void* const*>(entries + static_cast<size_t>(ai) * 8u);
            }
            // If this tournament has a 3rd-place playoff (WC-48: 6 rounds, r4=0x13; Nations League Stage 5: 3 rounds, r1=0x13), read its pair too!
            int32_t cuid_p3 = safe_get_uid(comp);
            if (nrnds >= 2 && (cuid_p3 == MF_UID_WORLD_CUP || cuid_p3 == 131306)) {
                const uint8_t* p3_m = reinterpret_cast<const uint8_t*>(rnd_arr[nrnds - 2]);
                if (is_plausible_ptr(p3_m)) {
                    int16_t hi3 = *reinterpret_cast<const int16_t*>(p3_m + 0);
                    int16_t ai3 = *reinterpret_cast<const int16_t*>(p3_m + 8);
                    if (hi3 >= 0 && hi3 < num_entries) p3_h = *reinterpret_cast<void* const*>(entries + static_cast<size_t>(hi3) * 8u);
                    if (ai3 >= 0 && ai3 < num_entries) p3_a = *reinterpret_cast<void* const*>(entries + static_cast<size_t>(ai3) * 8u);
                }
            }
        }
    }

    MfCupPodium pod = mf_extract_cup_podium_pure(rows, nr, fin_h, fin_a, p3_h, p3_a);
    if (!is_plausible_ptr(pod.winner) || !is_plausible_ptr(pod.runner_up)) return false;

    void* hist_mgr = *reinterpret_cast<void* const*>(VA_MF_COMP_HIST_MGR_PTR);
    if (!is_plausible_ptr(hist_mgr)) return false;

    using RecHistFn = void (__thiscall*)(void* mgr, void* comp, uint32_t yr,
                                         void* winner, void* runner_up, void* third,
                                         void* host_tm, void* top_scorer, void* extra);
    reinterpret_cast<RecHistFn>(VA_MF_COMP_HIST_RECORD)(
        hist_mgr, comp, static_cast<uint32_t>(cur_yr),
        pod.winner, pod.runner_up, pod.third,
        nullptr, nullptr, nullptr);

    if (g_mf_cfg.log_events) {
        log_newgame_diag("MF_COMP_HISTORY: comp=%d yr=%u recorded winner_uid=%d runner_up_uid=%d third_uid=%d -> [comp+0x1C] updated!",
                         safe_get_uid(comp), static_cast<unsigned>(cur_yr),
                         safe_get_uid(pod.winner), safe_get_uid(pod.runner_up),
                         is_plausible_ptr(pod.third) ? safe_get_uid(pod.third) : 0);
    }
    return true;
}

using CompRecSeasonHistFn = void (__thiscall*)(void* comp);
static CompRecSeasonHistFn g_orig_comp_rec_season_hist = nullptr;

struct CompRecHistCtx { void* comp; bool handled; };
static void __cdecl mf_comp_rec_hist_inner(void* raw) {
    auto* c = reinterpret_cast<CompRecHistCtx*>(raw);
    c->handled = false;
    if (!is_plausible_ptr(c->comp)) return;
    int32_t uid = safe_get_uid(c->comp);
    uint16_t cyr = mf_comp_year(c->comp);
    if (!mf_comp_uses_modern_history(uid, cyr)) return;

    uint16_t cur_yr = *reinterpret_cast<const volatile uint16_t*>(VA_GAME_YEAR_U16);
    if (cur_yr >= 2016u && mf_comp_history_has_year(c->comp, cur_yr)) {
        // Already recorded cleanly when Final finished — skip native 0x00AC7590 to avoid duplicates!
        c->handled = true;
        return;
    }
    void* fin_stg = mf_comp_get_stage_safe(c->comp, mf_comp_final_ko_stage_idx(uid));
    if (is_plausible_ptr(fin_stg) && mf_record_cup_stage_winner_once(c->comp, fin_stg)) {
        c->handled = true;
    }
}

static void __fastcall hook_mf_comp_rec_season_hist(void* comp, void* /*edx*/) {
    if (g_mf_cfg.enabled && is_plausible_ptr(comp)) {
        CompRecHistCtx ctx{ comp, false };
        if (run_guarded_call(&mf_comp_rec_hist_inner, &ctx) && ctx.handled) return;
    }
    if (g_orig_comp_rec_season_hist) g_orig_comp_rec_season_hist(comp);
}

// Pure unit-testable Crash #1 helpers for CUP_STAGE::create_single_fixture (0x00B44BF0):
// Vanilla caller 0x00B48DB3 pushes 16-bit DX (`mov dx, word ptr [ebx]; push edx`), leaving garbage
// in upper 16 bits while 0x00B44C47 executes `movsx ecx, word ptr [esp + 0xB0]`.
static inline int16_t mf_cup_create_fix_decode_idx_pure(uint32_t m_idx_raw) {
    return static_cast<int16_t>(m_idx_raw & 0xFFFFu);
}
static inline bool mf_cup_create_fix_bounds_ok_pure(
    int8_t r_idx, int8_t n_rounds, int16_t m_idx, int16_t rnd_matches,
    int16_t team_idx, int16_t num_teams)
{
    if (r_idx < 0 || (n_rounds > 0 && r_idx >= n_rounds)) return false;
    if (m_idx < 0 || m_idx >= 2048 || (rnd_matches > 0 && m_idx >= rnd_matches)) return false;
    if (team_idx < 0) return true; // -1 means bye / unassigned slot (not dereferenced)
    if (num_teams <= 0 || team_idx >= num_teams) return false;
    return true;
}

struct CupCreateChkCtx { void* cs; void* rnd; uint32_t m_idx_raw; bool bad; };
static void __cdecl cup_create_fix_chk_inner(void* raw) {
    auto* c = reinterpret_cast<CupCreateChkCtx*>(raw);
    c->bad = false;
    const int16_t m_idx = mf_cup_create_fix_decode_idx_pure(c->m_idx_raw);
    if (!is_plausible_ptr(c->cs) || !is_plausible_ptr(c->rnd) || m_idx < 0 || m_idx >= 2048) return;
    const uint8_t* csb = reinterpret_cast<const uint8_t*>(c->cs);
    const int8_t r_idx = *reinterpret_cast<const int8_t*>(c->rnd);
    const void* css = *reinterpret_cast<void* const*>(csb + 0x1C);
    const int8_t n_rounds = is_plausible_ptr(css)
        ? *reinterpret_cast<const int8_t*>(reinterpret_cast<const uint8_t*>(css) + 0x14) : 0;
    const int16_t num_teams = *reinterpret_cast<const int16_t*>(csb + 0x24);
    const int16_t rnd_matches = *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(c->rnd) + 0x28);
    if (r_idx < 0 || (n_rounds > 0 && r_idx >= n_rounds)) return;
    if (rnd_matches > 0 && m_idx >= rnd_matches) return;

    void* const* rnd_arr = *reinterpret_cast<void* const* const*>(csb + 0x28);
    uint8_t* team_entries = *reinterpret_cast<uint8_t* const*>(csb + 0x20);
    if (!is_plausible_ptr(rnd_arr) || !is_plausible_ptr(team_entries)) return;
    const uint8_t* r_matches = reinterpret_cast<const uint8_t*>(rnd_arr[r_idx]);
    if (!is_plausible_ptr(r_matches)) return;
    const uint8_t* mrec = r_matches + static_cast<size_t>(m_idx) * 70u;
    const int16_t h_idx = *reinterpret_cast<const int16_t*>(mrec + 0);
    const int16_t a_idx = *reinterpret_cast<const int16_t*>(mrec + 8);
    if (h_idx >= 0) {
        if (!mf_cup_create_fix_bounds_ok_pure(r_idx, n_rounds, m_idx, rnd_matches, h_idx, num_teams)) {
            c->bad = true;
            if (++g_cup_bad_team_cnt <= 30u) {
                log_newgame_diag("CUP_BAD_TEAM_GUARD #%u (0x00B44BF0): cs=%p r=%d m=%d OOB home_idx=%d (n_teams=%d) -> skipped without write",
                                 static_cast<unsigned>(g_cup_bad_team_cnt), c->cs, static_cast<int>(r_idx),
                                 static_cast<int>(m_idx), static_cast<int>(h_idx), static_cast<int>(num_teams));
            }
            return;
        }
        void** slot = reinterpret_cast<void**>(team_entries + static_cast<size_t>(h_idx) * 8u);
        if (*slot != nullptr && !mf_team_ptr_valid_for_fixture(*slot)) {
            void* badp = *slot;
            *slot = nullptr;
            c->bad = true;
            if (++g_cup_bad_team_cnt <= 30u) {
                log_newgame_diag("CUP_BAD_TEAM_GUARD #%u (0x00B44BF0): cs=%p r=%d m=%d bad home=%p -> nulled & skipped",
                                 static_cast<unsigned>(g_cup_bad_team_cnt), c->cs, static_cast<int>(r_idx), static_cast<int>(m_idx), badp);
            }
        }
    }
    if (a_idx >= 0) {
        if (!mf_cup_create_fix_bounds_ok_pure(r_idx, n_rounds, m_idx, rnd_matches, a_idx, num_teams)) {
            c->bad = true;
            if (++g_cup_bad_team_cnt <= 30u) {
                log_newgame_diag("CUP_BAD_TEAM_GUARD #%u (0x00B44BF0): cs=%p r=%d m=%d OOB away_idx=%d (n_teams=%d) -> skipped without write",
                                 static_cast<unsigned>(g_cup_bad_team_cnt), c->cs, static_cast<int>(r_idx),
                                 static_cast<int>(m_idx), static_cast<int>(a_idx), static_cast<int>(num_teams));
            }
            return;
        }
        void** slot = reinterpret_cast<void**>(team_entries + static_cast<size_t>(a_idx) * 8u);
        if (*slot != nullptr && !mf_team_ptr_valid_for_fixture(*slot)) {
            void* badp = *slot;
            *slot = nullptr;
            c->bad = true;
            if (++g_cup_bad_team_cnt <= 30u) {
                log_newgame_diag("CUP_BAD_TEAM_GUARD #%u (0x00B44BF0): cs=%p r=%d m=%d bad away=%p -> nulled & skipped",
                                 static_cast<unsigned>(g_cup_bad_team_cnt), c->cs, static_cast<int>(r_idx), static_cast<int>(m_idx), badp);
            }
        }
    }
}

static uint8_t __fastcall hook_cup_create_single_fixture(void* cs, void* /*edx*/, void* rnd, int32_t m_idx_raw) {
    if (is_plausible_ptr(cs) && is_plausible_ptr(rnd)) {
        CupCreateChkCtx ctx{ cs, rnd, static_cast<uint32_t>(m_idx_raw), false };
        if (run_guarded_call(&cup_create_fix_chk_inner, &ctx) && ctx.bad) {
            return 0u;
        }
    }
    return g_orig_cup_create_fix ? g_orig_cup_create_fix(cs, rnd, m_idx_raw) : 0u;
}

// =============================================================================
// UEFA Super Cup (1301397, EUR_SUPER_CUP): Straight to Penalties (NO Extra Time) from 2023+
// Verified in fm2006_2024.exe:
//   * EUR_SUPER_CUP::get_stage_settings (vtable 0x01123004 slot 71 = 0x00B678C0) sets
//     CUP_ROUND_SETTINGS+0x22 = 0x0003 (bit 0 = Extra Time | bit 1 = Penalties).
//   * FRA_TDC (0x00BD6D40), UKR_SUPER_CUP (0x00B89360), BEL_SUPER_CUP (0x00BFDE20) set
//     CUP_ROUND_SETTINGS+0x22 = 0x0002 (Penalties directly after 90 min, NO Extra Time).
// =============================================================================
static constexpr uintptr_t VA_MF_EUR_SUPER_CUP_VT_SLOT71 = 0x01123120u; // 0x01123004 + 71*4
static constexpr uintptr_t VA_MF_EUR_SUPER_CUP_GET_SS    = 0x00B678C0u;
static constexpr uint16_t  MF_TIEBREAK_PENALTIES_ONLY    = 0x0002u;
static constexpr uint16_t  MF_TIEBREAK_ET_AND_PENALTIES  = 0x0003u;

using EurSuperCupGetSsFn = void* (__thiscall*)(void* comp, uint32_t stage_idx, int16_t* out_teams);
static EurSuperCupGetSsFn g_orig_eur_super_cup_get_ss = nullptr;
static std::atomic<uint32_t> g_eur_super_cup_no_et_applied{ 0u };

static inline uint16_t mf_super_cup_tiebreak_for_year_pure(int year) {
    return (year >= 2023) ? MF_TIEBREAK_PENALTIES_ONLY : MF_TIEBREAK_ET_AND_PENALTIES;
}

static inline bool mf_is_inactive_base_comp_vt_pure(uint32_t vt) {
    return vt == 0x010E19A4u; // Base COMP (0x80B in DB_POOL, no stage array / no regional fields)
}

struct SuperCupPatchCtx { void* css; int year; bool patched; };
static void __cdecl mf_super_cup_patch_ss_inner(void* raw) {
    auto* c = reinterpret_cast<SuperCupPatchCtx*>(raw);
    c->patched = false;
    if (!is_plausible_ptr(c->css)) return;
    const uint8_t* cb = reinterpret_cast<const uint8_t*>(c->css);
    const uint8_t n_rounds = cb[0x14]; // Verified via CUP_STAGE_SETTINGS::ctor (0x00B480E0): 1-byte count!
    uint8_t* const* rounds = *reinterpret_cast<uint8_t* const* const*>(cb + 0x10);
    if (n_rounds == 0u || n_rounds > 8u || !is_plausible_ptr(rounds)) return;
    uint8_t* r0 = rounds[0];
    if (!is_plausible_ptr(r0)) return;
    const uint16_t want = mf_super_cup_tiebreak_for_year_pure(c->year);
    uint16_t* tb_ptr = reinterpret_cast<uint16_t*>(r0 + 0x22);
    if (*tb_ptr == MF_TIEBREAK_ET_AND_PENALTIES && want == MF_TIEBREAK_PENALTIES_ONLY) {
        *tb_ptr = MF_TIEBREAK_PENALTIES_ONLY;
        c->patched = true;
    }
}

static void* __fastcall hook_mf_eur_super_cup_get_stage_settings(
    void* comp, void* /*edx*/, uint32_t stage_idx, int16_t* out_teams)
{
    void* css = g_orig_eur_super_cup_get_ss ? g_orig_eur_super_cup_get_ss(comp, stage_idx, out_teams) : nullptr;
    if (css && (stage_idx & 0xFFu) == 0u) {
        int yr = g_in_fm2006_host ? static_cast<int>(*reinterpret_cast<const volatile uint16_t*>(0x014EAB3Au)) : 2024;
        if (yr < 1900) yr = 2024;
        if (mf_super_cup_tiebreak_for_year_pure(yr) == MF_TIEBREAK_PENALTIES_ONLY) {
            SuperCupPatchCtx ctx{ css, yr, false };
            if (run_guarded_call(&mf_super_cup_patch_ss_inner, &ctx) && ctx.patched) {
                uint32_t n = g_eur_super_cup_no_et_applied.fetch_add(1u, std::memory_order_relaxed) + 1u;
                if (n <= 8u) {
                    log_newgame_diag("UEFA_SUPER_CUP_RULE #%u: year=%d -> tiebreak 0x0003 (ET+Pens) -> 0x0002 (Penalties only, NO Extra Time)",
                                     n, yr);
                }
            }
        }
    }
    return css;
}

// =============================================================================
// RESERVE_CHILD_COMP Empty-Dates Fallback Shield (vtable 0x011257EC)
// Root Cause of Italy (Serie C U20: 19 != 20) & Belgium (D2 Reserves: 12 != 16) New Game Crash:
//   * RESERVE_CHILD_COMP::get_stage_settings (slot 71 = 0x00B704C0) mirrors its parent
//     senior division's LEAGUE_DATE_ARRAY via 0x00B6FA20, which strictly requires
//     reserve_teams == senior_teams (0x00B6FA5C: cmp ax, di; jne).
//   * When native B-teams of D1 clubs play in D2/D3 (Juventus Next Gen, Milan Futuro,
//     Atalanta U23 in Serie C; Club NXT, Jong Genk, RSCA Futures, SL16 FC in Belgium D2),
//     the child reserve/youth league has fewer teams than the senior division.
//   * 0x00B6FA20 skips every parent stage and 0x00B704C0 returns a LEAGUE_STAGE_SETTINGS
//     with LEAGUE_DATE_ARRAY.count (ss+0x64) == 0 -> OOB at 0x00B196D2 -> NULL -> crash at 0x00C6653C!
//   * Fix: if stage 0 returns date_count == 0 for a parent-linked reserve comp, re-invoke
//     0x00B704C0 with cfg->parent_comp_uid = -1 (its own built-in independent schedule path
//     at 0x00B7071D) & valid fallback schedule fields, restore cfg, and suppress mismatched
//     fixture-mirroring (cfg[0x3B] = 0 during slot 69 0x00B701BD..0x00B701DC, restored on exit).
// =============================================================================
static constexpr uintptr_t VA_MF_RESERVE_CHILD_VT_SLOT69 = 0x01125900u; // 0x011257EC + 69*4
static constexpr uintptr_t VA_MF_RESERVE_CHILD_SETUP_STG = 0x00B70130u;
static constexpr uintptr_t VA_MF_RESERVE_CHILD_VT_SLOT71 = 0x01125908u; // 0x011257EC + 71*4
static constexpr uintptr_t VA_MF_RESERVE_CHILD_GET_SS    = 0x00B704C0u;

using ReserveChildSetupStgFn = void (__thiscall*)(void* self, uint32_t arg0);
using ReserveChildGetSsFn    = void* (__thiscall*)(void* self, uint32_t stage_idx, int16_t* team_cnt_ptr);
using LeagueStageSettingsDtorFn = void* (__thiscall*)(void* self, uint32_t flags);

static ReserveChildSetupStgFn g_orig_reserve_child_setup_stg = nullptr;
static ReserveChildGetSsFn    g_orig_reserve_child_get_ss    = nullptr;
static std::atomic<uint32_t>  g_reserve_empty_dates_fb_cnt{ 0u };
static thread_local int       g_reserve_setup_depth = 0;
static thread_local bool      g_in_reserve_fallback = false;

struct MfReserveFallbackCfg {
    int8_t   num_games;
    int8_t   dow;
    uint16_t time_hhmm;
    int8_t   start_day;
    uint8_t  start_month;
    int8_t   end_day;
    uint8_t  end_month;
    bool     patched_dates;
};

static inline bool mf_reserve_needs_fallback_pure(uint32_t stage_idx,
                                                  uint8_t  date_count,
                                                  int32_t  parent_comp_uid,
                                                  int16_t  actual_teams) {
    if ((stage_idx & 0xFFu) != 0u) return false;
    if (date_count != 0u) return false;
    if (parent_comp_uid == -1) return false;
    if (actual_teams < 2) return false;
    return true;
}

static inline MfReserveFallbackCfg mf_reserve_compute_fallback_cfg_pure(
    int16_t  actual_teams,
    int8_t   cur_dow,
    uint16_t cur_time_hhmm,
    int8_t   cur_sday,
    uint8_t  cur_smon,
    int8_t   cur_eday,
    uint8_t  cur_emon)
{
    MfReserveFallbackCfg out{};
    int games = 30;
    if (actual_teams >= 2 && actual_teams <= 22) {
        games = 2 * (static_cast<int>(actual_teams) - 1); // exact double round-robin (2..42)
    } else if (actual_teams > 22) {
        games = static_cast<int>(actual_teams) - 1;       // single round-robin for very large groups
        if (games > 60) games = 60;
    }
    out.num_games = static_cast<int8_t>(games);
    out.dow       = (cur_dow >= 1 && cur_dow <= 7) ? cur_dow : 7; // Saturday fallback
    out.time_hhmm = (cur_time_hhmm >= 900u && cur_time_hhmm <= 2200u) ? cur_time_hhmm : 1500u;

    const bool dates_valid = (cur_sday >= 1 && cur_sday <= 28 &&
                              cur_eday >= 1 && cur_eday <= 28 &&
                              cur_smon <= 11u && cur_emon <= 11u &&
                              cur_smon != cur_emon);
    if (dates_valid) {
        out.start_day     = cur_sday;
        out.start_month   = cur_smon;
        out.end_day       = cur_eday;
        out.end_month     = cur_emon;
        out.patched_dates = false;
    } else {
        out.start_day     = 20;
        out.start_month   = 7u; // August (0-based)
        out.end_day       = 15;
        out.end_month     = 4u; // May (0-based)
        out.patched_dates = true;
    }
    return out;
}

struct ReserveProbeCtx {
    void*    self;
    void*    ss;
    int16_t* team_cnt_ptr;
    uint8_t* cfg;
    uint8_t  date_cnt;
    int32_t  parent_uid;
    int16_t  actual_teams;
    int32_t  comp_uid;
    bool     ok;
};

static void __cdecl mf_reserve_probe_inner(void* raw) {
    auto* c = reinterpret_cast<ReserveProbeCtx*>(raw);
    c->ok = false;
    if (!is_plausible_ptr(c->self) || !is_plausible_ptr(c->ss) || !is_plausible_ptr(c->team_cnt_ptr)) return;
    uint8_t* cfg = *reinterpret_cast<uint8_t* const*>(reinterpret_cast<const uint8_t*>(c->self) + 0x1A4u);
    if (!is_plausible_ptr(cfg)) return;
    c->cfg          = cfg;
    c->date_cnt     = *reinterpret_cast<const uint8_t*>(reinterpret_cast<const uint8_t*>(c->ss) + 0x64u);
    c->parent_uid   = *reinterpret_cast<const int32_t*>(cfg + 0x1Cu);
    c->actual_teams = *c->team_cnt_ptr;
    c->comp_uid     = safe_get_uid(c->self);
    c->ok = true;
}

static void __cdecl mf_reserve_free_lss_inner(void* raw) {
    void* ss = raw;
    if (!is_plausible_ptr(ss)) return;
    auto* vt = *reinterpret_cast<uintptr_t* const*>(ss);
    if (!is_plausible_ptr(vt) || !is_plausible_ptr(reinterpret_cast<void*>(vt[0]))) return;
    auto dtor = reinterpret_cast<LeagueStageSettingsDtorFn>(vt[0]);
    dtor(ss, 1u);
}

struct ReserveCfgSaveCtx {
    void*    self;
    uint8_t* cfg;
    uint8_t  saved_3b;
    bool     has_cfg;
};

static void __cdecl mf_reserve_read_cfg3b_inner(void* raw) {
    auto* c = reinterpret_cast<ReserveCfgSaveCtx*>(raw);
    c->has_cfg = false;
    if (!is_plausible_ptr(c->self)) return;
    uint8_t* cfg = *reinterpret_cast<uint8_t* const*>(reinterpret_cast<const uint8_t*>(c->self) + 0x1A4u);
    if (!is_plausible_ptr(cfg)) return;
    c->cfg = cfg;
    c->saved_3b = cfg[0x3Bu];
    c->has_cfg = true;
}

static void __fastcall hook_mf_reserve_child_setup_stages(void* self, void* /*edx*/, uint32_t arg0) {
    ReserveCfgSaveCtx sctx{ self, nullptr, 0u, false };
    run_guarded_call(&mf_reserve_read_cfg3b_inner, &sctx);
    ++g_reserve_setup_depth;
    if (g_orig_reserve_child_setup_stg) {
        g_orig_reserve_child_setup_stg(self, arg0);
    }
    --g_reserve_setup_depth;
    if (sctx.has_cfg && is_plausible_ptr(sctx.cfg)) {
        sctx.cfg[0x3Bu] = sctx.saved_3b;
    }
}

static void* __fastcall hook_mf_reserve_child_get_stage_settings(
    void* self, void* /*edx*/, uint32_t stage_idx, int16_t* team_cnt_ptr)
{
    if (g_in_reserve_fallback) {
        return g_orig_reserve_child_get_ss ? g_orig_reserve_child_get_ss(self, stage_idx, team_cnt_ptr) : nullptr;
    }

    void* ss = g_orig_reserve_child_get_ss ? g_orig_reserve_child_get_ss(self, stage_idx, team_cnt_ptr) : nullptr;
    if (!ss) return nullptr;

    ReserveProbeCtx pctx{ self, ss, team_cnt_ptr, nullptr, 1u, -1, 0, -1, false };
    if (!run_guarded_call(&mf_reserve_probe_inner, &pctx) || !pctx.ok) return ss;

    if (!mf_reserve_needs_fallback_pure(stage_idx, pctx.date_cnt, pctx.parent_uid, pctx.actual_teams)) {
        return ss;
    }

    uint8_t* cfg = pctx.cfg;
    const uint8_t  saved_01 = cfg[0x01u];
    const uint8_t  saved_10 = cfg[0x10u];
    const uint16_t saved_12 = *reinterpret_cast<const uint16_t*>(cfg + 0x12u);
    const uint8_t  saved_15 = cfg[0x15u];
    const uint8_t  saved_16 = cfg[0x16u];
    const uint8_t  saved_17 = cfg[0x17u];
    const uint8_t  saved_18 = cfg[0x18u];
    const int32_t  saved_1c = *reinterpret_cast<const int32_t*>(cfg + 0x1Cu);
    const uint8_t  saved_39 = cfg[0x39u];

    const MfReserveFallbackCfg fb = mf_reserve_compute_fallback_cfg_pure(
        pctx.actual_teams,
        static_cast<int8_t>(saved_10),
        saved_12,
        static_cast<int8_t>(saved_15),
        saved_16,
        static_cast<int8_t>(saved_17),
        saved_18);

    cfg[0x01u] = static_cast<uint8_t>(fb.num_games);
    cfg[0x10u] = static_cast<uint8_t>(fb.dow);
    *reinterpret_cast<uint16_t*>(cfg + 0x12u) = fb.time_hhmm;
    cfg[0x15u] = static_cast<uint8_t>(fb.start_day);
    cfg[0x16u] = fb.start_month;
    cfg[0x17u] = static_cast<uint8_t>(fb.end_day);
    cfg[0x18u] = fb.end_month;
    *reinterpret_cast<int32_t*>(cfg + 0x1Cu) = -1;
    cfg[0x39u] = 0u;

    g_in_reserve_fallback = true;
    void* fb_ss = g_orig_reserve_child_get_ss ? g_orig_reserve_child_get_ss(self, stage_idx, team_cnt_ptr) : nullptr;
    g_in_reserve_fallback = false;

    // Restore original shared RESERVE_LEAGUE_CONFIG fields immediately
    cfg[0x01u] = saved_01;
    cfg[0x10u] = saved_10;
    *reinterpret_cast<uint16_t*>(cfg + 0x12u) = saved_12;
    cfg[0x15u] = saved_15;
    cfg[0x16u] = saved_16;
    cfg[0x17u] = saved_17;
    cfg[0x18u] = saved_18;
    *reinterpret_cast<int32_t*>(cfg + 0x1Cu) = saved_1c;
    cfg[0x39u] = saved_39;

    uint8_t fb_dates = 0u;
    if (is_plausible_ptr(fb_ss)) {
        fb_dates = *reinterpret_cast<const uint8_t*>(reinterpret_cast<const uint8_t*>(fb_ss) + 0x64u);
    }

    if (fb_ss && fb_dates > 0u) {
        // Suppress mismatched parent fixture-mirroring at 0x00B701C9 (slot 69 restores cfg[0x3B] on exit)
        if (g_reserve_setup_depth > 0) {
            cfg[0x3Bu] = 0u;
        }
        run_guarded_call(&mf_reserve_free_lss_inner, ss);
        uint32_t n = g_reserve_empty_dates_fb_cnt.fetch_add(1u, std::memory_order_relaxed) + 1u;
        if (n <= 30u) {
            log_newgame_diag(
                "RESERVE_COMP_EMPTY_DATES_FALLBACK #%u: comp_uid=%d parent_uid=%d teams=%d -> generated %u independent matchdates (games=%d patched_dates=%d)",
                n, pctx.comp_uid, pctx.parent_uid, static_cast<int>(pctx.actual_teams),
                static_cast<unsigned>(fb_dates), static_cast<int>(fb.num_games), fb.patched_dates ? 1 : 0);
        }
        return fb_ss;
    }

    if (fb_ss) {
        run_guarded_call(&mf_reserve_free_lss_inner, fb_ss);
    }
    return ss;
}

struct FxWatchChkCtx { void* fx; void* a2; bool bad; };
static void __cdecl fx_watch_chk_inner(void* raw) {
    auto* c = reinterpret_cast<FxWatchChkCtx*>(raw);
    c->bad = false;
    if (c->a2 != nullptr && !mf_team_ptr_valid_for_fixture(c->a2)) {
        c->bad = true;
        return;
    }
    if (is_plausible_ptr(c->fx)) {
        const uint8_t* fxb = reinterpret_cast<const uint8_t*>(c->fx);
        void* h_tm = *reinterpret_cast<void* const*>(fxb + 0x1C);
        void* a_tm = *reinterpret_cast<void* const*>(fxb + 0x28);
        if (!mf_team_ptr_valid_for_fixture(h_tm) || !mf_team_ptr_valid_for_fixture(a_tm)) {
            c->bad = true;
            if (++g_fx_watch_guard_cnt <= 30u) {
                log_newgame_diag("FX_WATCH_GUARD #%u (0x00B007C0): fx=%p bad team ptr (h=%p a=%p) -> safe false (prevented 0x00B0096A AV)",
                                 static_cast<unsigned>(g_fx_watch_guard_cnt), c->fx, h_tm, a_tm);
            }
        }
    }
}

static uint8_t __fastcall hook_fixture_watched_guard(void* fd, void* /*edx*/,
                                                     void* a1, void* a2, void* fx, void* a4) {
    if (fx != nullptr || a2 != nullptr) {
        FxWatchChkCtx ctx{ fx, a2, false };
        if (!run_guarded_call(&fx_watch_chk_inner, &ctx) || ctx.bad) {
            return 0u;
        }
    }
    return g_orig_fixture_watch ? g_orig_fixture_watch(fd, a1, a2, fx, a4) : 0u;
}

// Block 1D Guard A: CUP_STAGE::slot[0x98] (0x00B429F0) — bounds-check team_idx & sanitize bad TEAM* before UI list push!
struct CupSlot98ChkCtx { void* cs; void* tie_side; bool abort_oob; };
static void __cdecl cup_slot98_chk_inner(void* raw) {
    auto* c = reinterpret_cast<CupSlot98ChkCtx*>(raw);
    c->abort_oob = false;
    if (!is_plausible_ptr(c->cs) || !is_plausible_ptr(c->tie_side)) return;
    int16_t tidx = *reinterpret_cast<const int16_t*>(c->tie_side);
    if (tidx == -1) return; // chains recursively to previous round; leaf call will check
    const uint8_t* csb = reinterpret_cast<const uint8_t*>(c->cs);
    int16_t num_teams  = *reinterpret_cast<const int16_t*>(csb + 0x24);
    uint8_t* entries   = *reinterpret_cast<uint8_t* const*>(csb + 0x20);
    if (tidx < 0 || tidx >= num_teams || !is_plausible_ptr(entries)) {
        c->abort_oob = true;
        if (++g_cup_slot98_guard_cnt <= 30u) {
            log_newgame_diag("CUP_SLOT98_GUARD #%u (0x00B429F0): cs=%p tidx=%d OOB (num_teams=%d) -> safe skip",
                             static_cast<unsigned>(g_cup_slot98_guard_cnt), c->cs, static_cast<int>(tidx), static_cast<int>(num_teams));
        }
        return;
    }
    void** slot = reinterpret_cast<void**>(entries + static_cast<size_t>(tidx) * 8u);
    if (*slot != nullptr && !mf_team_ptr_valid_for_fixture(*slot)) {
        void* badp = *slot;
        *slot = nullptr;
        if (++g_cup_slot98_guard_cnt <= 30u) {
            log_newgame_diag("CUP_SLOT98_GUARD #%u (0x00B429F0): cs=%p tidx=%d bad TEAM*=%p -> nulled (prevented 0x0050C941 crash)",
                             static_cast<unsigned>(g_cup_slot98_guard_cnt), c->cs, static_cast<int>(tidx), badp);
        }
    }
}

static uint16_t __fastcall hook_cup_stage_slot98(void* cs, void* /*edx*/,
                                                 void* tie_side, void* out_list, void* p_obj, void* p_flg) {
    if (is_plausible_ptr(cs) && is_plausible_ptr(tie_side)) {
        CupSlot98ChkCtx ctx{ cs, tie_side, false };
        if (!run_guarded_call(&cup_slot98_chk_inner, &ctx) || ctx.abort_oob) {
            if (is_plausible_ptr(p_obj)) *reinterpret_cast<void**>(p_obj) = nullptr;
            if (is_plausible_ptr(p_flg)) *reinterpret_cast<uint8_t*>(p_flg) = 0xFFu;
            return 0u;
        }
    }
    return g_orig_cup_slot98 ? g_orig_cup_slot98(cs, tie_side, out_list, p_obj, p_flg) : 0u;
}

// Block 1D Guard B: DATABASE::write_team_to_msg (0x009E8BF0) — last-line UI serialization shield!
// If ANY subsystem passes a dangling/non-TEAM pointer (like 0x43FEE718 -> owner=0x0110D2BC PLAYER_BOOKING_COUNT),
// substitute nullptr so native 0x009E8BF0 writes -1 cleanly instead of crashing at 0x0050C941 -> EIP=0xE5DAE856!
struct DbWtChkCtx { void* tm; bool bad; };
static void __cdecl db_wt_chk_inner(void* raw) {
    auto* c = reinterpret_cast<DbWtChkCtx*>(raw);
    c->bad = !mf_team_ptr_valid_for_fixture(c->tm);
}

static uint8_t __fastcall hook_db_write_team_guard(void* db, void* /*edx*/,
                                                   void* tm, void* stream, uint8_t flag) {
    if (tm != nullptr) {
        DbWtChkCtx ctx{ tm, false };
        if (!run_guarded_call(&db_wt_chk_inner, &ctx) || ctx.bad) {
            if (++g_db_wt_guard_cnt <= 30u) {
                log_newgame_diag("DB_WRITE_TEAM_GUARD #%u (0x009E8BF0): bad TEAM*=%p -> serialized as NULL (-1, prevented EIP=0xE5DAE856 crash)",
                                 static_cast<unsigned>(g_db_wt_guard_cnt), tm);
            }
            tm = nullptr;
        }
    }
    return g_orig_db_write_team ? g_orig_db_write_team(db, tm, stream, flag) : 0u;
}

// Pure unit-testable bounds & TEAM* validator for CUP_STAGE::send_draw_news_for_tbd_tie (0x00B45150):
// Prevents OOB reads from empty/uninitialized cs->team_entries (e.g. cs=0x27FDFB30 num_teams=0 -> garbage TEAM*!)
static inline bool mf_cup_stage_tie_safe_for_news(int16_t num_teams, const void* entries_ptr,
                                                  int16_t h_idx, int16_t a_idx) {
    if (num_teams <= 0 || num_teams > 1024 || !is_plausible_ptr(entries_ptr)) return false;
    const uint8_t* entries = reinterpret_cast<const uint8_t*>(entries_ptr);
    if (h_idx != -1) {
        if (h_idx < 0 || h_idx >= num_teams) return false;
        void* htm = *reinterpret_cast<void* const*>(entries + static_cast<size_t>(h_idx) * 8u);
        if (htm != nullptr && !mf_team_ptr_valid_for_fixture(htm)) return false;
    }
    if (a_idx != -1) {
        if (a_idx < 0 || a_idx >= num_teams) return false;
        void* atm = *reinterpret_cast<void* const*>(entries + static_cast<size_t>(a_idx) * 8u);
        if (atm != nullptr && !mf_team_ptr_valid_for_fixture(atm)) return false;
    }
    return true;
}

// Guard C: CUP_STAGE::send_draw_news_for_tbd_tie (0x00B45150) — blocks OOB team_entries reads when num_teams==0!
struct CupDrawNewsChkCtx { void* cs; void* tie; bool bad; int16_t num_teams; int16_t h_idx; int16_t a_idx; };
static void __cdecl cup_draw_news_chk_inner(void* raw) {
    auto* c = reinterpret_cast<CupDrawNewsChkCtx*>(raw);
    c->bad = false;
    if (!is_plausible_ptr(c->cs) || !is_plausible_ptr(c->tie)) { c->bad = true; return; }
    const uint8_t* csb = reinterpret_cast<const uint8_t*>(c->cs);
    c->num_teams = *reinterpret_cast<const int16_t*>(csb + 0x24);
    const void* entries = *reinterpret_cast<void* const*>(csb + 0x20);
    c->h_idx = *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(c->tie) + 0);
    c->a_idx = *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(c->tie) + 8);
    if (!mf_cup_stage_tie_safe_for_news(c->num_teams, entries, c->h_idx, c->a_idx)) {
        c->bad = true;
    }
}

static void __fastcall hook_cup_send_draw_news(void* cs, void* /*edx*/, void* rnd, void* tie) {
    if (is_plausible_ptr(cs) && is_plausible_ptr(tie)) {
        CupDrawNewsChkCtx ctx{ cs, tie, false, 0, -1, -1 };
        if (!run_guarded_call(&cup_draw_news_chk_inner, &ctx) || ctx.bad) {
            if (++g_cup_draw_news_guard_cnt <= 30u) {
                log_newgame_diag("CUP_DRAW_NEWS_GUARD #%u (0x00B45150): cs=%p num_teams=%d tie=(%d,%d) invalid/OOB -> safe skip",
                                 static_cast<unsigned>(g_cup_draw_news_guard_cnt), cs,
                                 static_cast<int>(ctx.num_teams), static_cast<int>(ctx.h_idx), static_cast<int>(ctx.a_idx));
            }
            return;
        }
    }
    if (g_orig_cup_send_draw_news) g_orig_cup_send_draw_news(cs, rnd, tie);
}

// Guard D: NEWS::send_to_team (0x00753C10) — rejects invalid/dangling TEAM* before serialization & get_human_manager!
static uint8_t __fastcall hook_news_send_to_team(void* nm, void* /*edx*/,
                                                 void* item, void* tm, uint32_t a3, uint32_t a4) {
    if (tm != nullptr) {
        DbWtChkCtx ctx{ tm, false };
        if (!run_guarded_call(&db_wt_chk_inner, &ctx) || ctx.bad) {
            if (++g_news_send_team_guard_cnt <= 30u) {
                log_newgame_diag("NEWS_SEND_TEAM_GUARD #%u (0x00753C10): bad TEAM*=%p -> safe skip (prevented 0x00A1E1F0 crash)",
                                 static_cast<unsigned>(g_news_send_team_guard_cnt), tm);
            }
            return 0u;
        }
    }
    return g_orig_news_send_to_team ? g_orig_news_send_to_team(nm, item, tm, a3, a4) : 0u;
}

// Guard E: TEAM::get_human_manager (0x00A1E1D0) — direct fast-path & VEH shield against EIP=0x00A1E1F0!
static void* __fastcall hook_team_get_human_mgr(void* tm, void* /*edx*/, uint8_t flag) {
    if (!tm) return nullptr;
    if (!is_plausible_ptr(tm)) {
        if (++g_team_hmgr_guard_cnt <= 30u) {
            log_newgame_diag("TEAM_HUMAN_MGR_GUARD #%u (0x00A1E1D0): non-plausible TEAM*=%p -> nullptr",
                             static_cast<unsigned>(g_team_hmgr_guard_cnt), tm);
        }
        return nullptr;
    }
    // Fast inline vtable check (4 loads, zero VEH overhead on valid TEAM* objects!)
    // Matches primary object vtable vt (NOT tb[0x40]!) so Reserve/Youth club teams pass with 0 false positives!
    uintptr_t vt = *reinterpret_cast<const uintptr_t*>(tm);
    bool fast_ok = false;
    if (vt == VA_TEAM_VT_EARLY || vt == VA_NATTEAM_VT || vt == VA_MF_TEAM_BASE_VT) {
        void* owner = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(tm) + 0x38);
        if (is_plausible_ptr(owner)) {
            uintptr_t ovt = *reinterpret_cast<const uintptr_t*>(owner);
            if (vt == VA_TEAM_VT_EARLY) {
                fast_ok = (ovt == VA_MF_CLUB_VT || ovt == VA_MF_LEAGUE_BODY_CLUB_VT);
            } else if (vt == VA_NATTEAM_VT) {
                fast_ok = (ovt == VA_MF_NATION_VT);
            } else {
                fast_ok = (ovt == VA_MF_CLUB_VT || ovt == VA_MF_NATION_VT || ovt == VA_MF_LEAGUE_BODY_CLUB_VT);
            }
        }
    }
    if (!fast_ok) {
        DbWtChkCtx ctx{ tm, false };
        if (!run_guarded_call(&db_wt_chk_inner, &ctx) || ctx.bad) {
            if (++g_team_hmgr_guard_cnt <= 30u) {
                log_newgame_diag("TEAM_HUMAN_MGR_GUARD #%u (0x00A1E1D0): bad TEAM*=%p -> nullptr (prevented EIP=0x00A1E1F0 crash)",
                                 static_cast<unsigned>(g_team_hmgr_guard_cnt), tm);
            }
            return nullptr;
        }
    }
    return g_orig_team_get_human_mgr ? g_orig_team_get_human_mgr(tm, flag) : nullptr;
}

// Guard F: CLUB_FINANCE_BASE::calc_wage_budget (0x008AB710 -> 0x008ABF9E..0x008ABFAC)
// Vanilla FM 2006 NULL-dereference fix (crash 2026.12.23 07:51:41, July 1, 2028):
//   Prologue at 0x008AB745..0x008AB76D loads club's domestic division COMP* into [esp+0x10] (may be NULL for
//   Liechtenstein/lower/unassigned clubs). Four earlier checks (0x8AB792/7CE/AA4/DA6) NULL-check it, but at
//   0x008ABF9E (after verifying club has current/last continental comp via 0x00A2A0C0/0x00A2A090), vanilla code
//   does `mov eax, [esp+0x10]; cmp word ptr [eax+0x70], 0x0E; jle 0x008AC040` without checking eax != NULL!
static constexpr uintptr_t VA_CF_NULL_DIV_SITE = 0x008ABF9Eu; // 15B: 8B 44 24 10 66 83 78 70 0E 0F 8E 93 00 00 00
static constexpr uintptr_t VA_CF_NULL_DIV_CONT = 0x008ABFADu; // normal continue (div->rep > 14)
static constexpr uintptr_t VA_CF_NULL_DIV_SKIP = 0x008AC040u; // skip continental bonus (div == NULL or rep <= 14)
static uint32_t g_cf_null_div_guard_cnt = 0u;

static size_t mf_emit_cf_null_div_guard_stub(uint8_t* stub, uintptr_t cont_va, uintptr_t skip_va, uint32_t* counter_ptr) {
    size_t k = 0;
    // 00: mov eax, dword ptr [esp + 0x10]
    stub[k++] = 0x8B; stub[k++] = 0x44; stub[k++] = 0x24; stub[k++] = 0x10;
    // 04: cmp eax, 0x00010000 (unsigned check: catches NULL and low bogus addresses)
    stub[k++] = 0x3D; stub[k++] = 0x00; stub[k++] = 0x00; stub[k++] = 0x01; stub[k++] = 0x00;
    // 09: jb +0x0C (-> 0x17 null_skip)
    stub[k++] = 0x72; stub[k++] = 0x0C;
    // 0B: cmp word ptr [eax + 0x70], 0x0E
    stub[k++] = 0x66; stub[k++] = 0x83; stub[k++] = 0x78; stub[k++] = 0x70; stub[k++] = 0x0E;
    // 10: jle +0x0B (-> 0x1D normal_skip)
    stub[k++] = 0x7E; stub[k++] = 0x0B;
    // 12: jmp rel32 cont_va (0x008ABFAD)
    stub[k++] = 0xE9;
    int32_t cont_rel = static_cast<int32_t>(
        static_cast<intptr_t>(cont_va) - reinterpret_cast<intptr_t>(stub + k + 4));
    memcpy(stub + k, &cont_rel, 4); k += 4;
    // 17 (null_skip): inc dword ptr [counter_ptr] (6B)
    stub[k++] = 0xFF; stub[k++] = 0x05;
    uint32_t cnt_va = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(counter_ptr));
    memcpy(stub + k, &cnt_va, 4); k += 4;
    // 1D (normal_skip): jmp rel32 skip_va (0x008AC040)
    stub[k++] = 0xE9;
    int32_t skip_rel = static_cast<int32_t>(
        static_cast<intptr_t>(skip_va) - reinterpret_cast<intptr_t>(stub + k + 4));
    memcpy(stub + k, &skip_rel, 4); k += 4;
    return k; // 34 bytes
}

static bool install_cf_null_div_guard_008ABFA2() {
    static const uint8_t kExpected[15] = {
        0x8B, 0x44, 0x24, 0x10,
        0x66, 0x83, 0x78, 0x70, 0x0E,
        0x0F, 0x8E, 0x93, 0x00, 0x00, 0x00
    };
    if (!verify_bytes(VA_CF_NULL_DIV_SITE, kExpected, sizeof(kExpected))) return false;
    if (!g_tramp_page) {
        g_tramp_page = reinterpret_cast<uint8_t*>(
            VirtualAlloc(nullptr, TRAMP_PAGE_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!g_tramp_page) return false;
    }
    if (g_tramp_used + 48u > TRAMP_PAGE_SIZE) return false;
    uint8_t* stub = g_tramp_page + g_tramp_used;
    size_t stub_len = mf_emit_cf_null_div_guard_stub(stub, VA_CF_NULL_DIV_CONT, VA_CF_NULL_DIV_SKIP, &g_cf_null_div_guard_cnt);
    g_tramp_used = (g_tramp_used + stub_len + 15u) & ~size_t(15);
    FlushInstructionCache(GetCurrentProcess(), stub, stub_len);

    DWORD old_prot = 0;
    uint8_t* dst = reinterpret_cast<uint8_t*>(VA_CF_NULL_DIV_SITE);
    if (!VirtualProtect(dst, sizeof(kExpected), PAGE_EXECUTE_READWRITE, &old_prot)) return false;
    dst[0] = 0xE9;
    int32_t rel = static_cast<int32_t>(
        reinterpret_cast<intptr_t>(stub) - reinterpret_cast<intptr_t>(dst + 5));
    memcpy(dst + 1, &rel, 4);
    for (size_t i = 5; i < sizeof(kExpected); ++i) dst[i] = 0x90;
    FlushInstructionCache(GetCurrentProcess(), dst, sizeof(kExpected));
    VirtualProtect(dst, sizeof(kExpected), old_prot, &old_prot);
    return true;
}

// Guard G: POPUP_BUTTON::update_layout (0x00CF2270 -> 0x00CF2290)
// Vanilla FM 2006 NULL-dereference fix during screen transitions (e.g. Half-Time -> Team Talk):
//   0x00CF2282 calls 0x00C6DDB0 (`mov eax,[0x014EF828]; mov eax,[eax+0x138]; ret`) and immediately
//   dereferences `mov eax,[edi]` at 0x00CF2290 with zero NULL check when active_screen->window is NULL.
static constexpr uintptr_t VA_MF_POPUP_BTN_LAYOUT = 0x00CF2270u;
using PopupBtnLayoutFn = void (__thiscall*)(void* self);
static PopupBtnLayoutFn g_orig_popup_btn_layout = nullptr;
static volatile uint32_t g_popup_btn_layout_guard_cnt = 0u;

static void __fastcall hook_popup_btn_layout_guard(void* self, void* /*edx*/) {
    if (!is_plausible_ptr(self)) { ++g_popup_btn_layout_guard_cnt; return; }
    void* scr = *reinterpret_cast<void* const*>(0x014EF828u);
    if (!is_plausible_ptr(scr)) { ++g_popup_btn_layout_guard_cnt; return; }
    void* win = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(scr) + 0x138u);
    if (!is_plausible_ptr(win)) {
        if (++g_popup_btn_layout_guard_cnt <= 20u) {
            log_newgame_diag("POPUP_BTN_LAYOUT_GUARD #%u (0x00CF2270): active_screen=%p has NULL window (prevented EIP=0x00CF2290 crash)",
                             static_cast<unsigned>(g_popup_btn_layout_guard_cnt), scr);
        }
        return;
    }
    if (g_orig_popup_btn_layout) g_orig_popup_btn_layout(self);
}

// =============================================================================
// 6. Idempotent GROUP_STAGE::evaluate_best_placed (0x00B5A2E0) OOB Shield,
//    Old-Save Load-Time Self-Heal (lss[0x11] clamp) & Dual SIOS::warning Logger
// =============================================================================
// Root Cause of Even-Year Late-June "Warning: array access out of bounds":
//   1) GROUP_STAGE::vt[+0x80] (0x00B5B900) calls evaluate_best_placed (0x00B5A2E0)
//      repeatedly without an idempotency guard -> increments lss[0x11] (2->3->4->5).
//   2) On OLD saves created before v0.7.4, corrupted lss[0x11] (>= 4 on 4-team groups)
//      was ALREADY serialized inside the .fm file, causing downstream get_table_row(lss11)
//      or vec[bl] (when collect_best_placed returns < rule->num_to_pick) to fire OOB!
static inline uint8_t mf_heal_group_lss11_pure(uint8_t n_teams, uint8_t lss11) {
    if (n_teams == 4u && lss11 > 3u) return 3u;
    if (n_teams > 1u && lss11 >= n_teams) return static_cast<uint8_t>(n_teams - 1u);
    return lss11;
}

static inline bool mf_best_placed_rule_safe_pure(int eligible_candidates, uint8_t num_to_pick) {
    return (eligible_candidates >= static_cast<int>(num_to_pick));
}

static inline bool mf_group_stage_best_placed_can_run_pure(bool already_done_ptr,
                                                           int  num_groups,
                                                           const uint8_t* group_n_teams,
                                                           const uint8_t* group_n_qual) {
    if (already_done_ptr) return false;
    if (num_groups <= 0 || !group_n_teams || !group_n_qual) return true;
    for (int g = 0; g < num_groups; ++g) {
        // Any 4-team group that ALREADY has lss[0x11] >= 3 (or any group with n_qual >= n_teams)
        // proves evaluate_best_placed already ran (works seamlessly across save/load too!).
        if (group_n_teams[g] > 0u && group_n_qual[g] >= group_n_teams[g]) return false;
        if (group_n_teams[g] == 4u && group_n_qual[g] >= 3u) return false;
    }
    return true;
}

using MfGsEvalBestPlacedFn = void (__thiscall*)(void* gs);
using MfSiosWarningFn      = void (__cdecl*)(int32_t sev, const char* msg, int32_t flag);
using MfSiosWarningFmStrFn = void (__cdecl*)(int32_t sev, const void* fm_str, int32_t flag);
static MfGsEvalBestPlacedFn g_orig_mf_gs_eval_bp       = nullptr;
static MfSiosWarningFn      g_orig_mf_sios_warn        = nullptr;
static MfSiosWarningFmStrFn g_orig_mf_sios_warn_fmstr  = nullptr;

static constexpr int        MF_BP_DONE_CAP = 64;
static void*                g_mf_bp_done_ptrs[MF_BP_DONE_CAP] = {};
static int                  g_mf_bp_done_head = 0;
static std::atomic<uint32_t> g_mf_bp_blocked_cnt{ 0u };
static std::atomic<uint32_t> g_mf_bp_healed_cnt{ 0u };
static std::atomic<uint32_t> g_mf_sios_warn_log_cnt{ 0u };
static std::atomic<uint32_t> g_mf_sios_fmstr_log_cnt{ 0u };
static thread_local int      g_mf_in_sios_char_warn = 0;
// Module 49 sets this: keeps warnings raised inside a pool match until the main thread can report them. true = taken.
static bool (__cdecl* g_mf_sios_match_filter)(int32_t sev, const char* msg, const void* fm_str, int32_t flag, uintptr_t ra) = nullptr;

static inline bool mf_bp_ptr_seen(void* gs) {
    for (int i = 0; i < MF_BP_DONE_CAP; ++i) {
        if (g_mf_bp_done_ptrs[i] == gs) return true;
    }
    return false;
}

static inline void mf_bp_ptr_record(void* gs) {
    if (!gs || mf_bp_ptr_seen(gs)) return;
    g_mf_bp_done_ptrs[g_mf_bp_done_head % MF_BP_DONE_CAP] = gs;
    g_mf_bp_done_head = (g_mf_bp_done_head + 1) % MF_BP_DONE_CAP;
}

struct MfBpCheckCtx {
    void*   gs;
    bool    allow;
    int     n_groups;
    uint8_t max_q;
    uint8_t healed;
    uint8_t rule_shortfall;
};

static void __cdecl mf_gs_eval_bp_check_inner(void* raw) {
    auto* c = reinterpret_cast<MfBpCheckCtx*>(raw);
    c->allow = true;
    c->n_groups = 0;
    c->max_q = 0u;
    c->healed = 0u;
    c->rule_shortfall = 0u;
    if (!is_plausible_ptr(c->gs)) { c->allow = false; return; }

    bool ptr_seen = mf_bp_ptr_seen(c->gs);
    uint8_t* gsb = reinterpret_cast<uint8_t*>(c->gs);
    int ng = static_cast<int>(static_cast<int8_t>(gsb[0x30]));
    if (ng < 0) ng = 0;
    if (ng > 32) ng = 32;
    uint8_t nt_arr[32]  = {};
    uint8_t nq_arr[32]  = {};
    uint8_t npo_arr[32] = {};
    int valid_g = 0;

    if (ng > 0) {
        void* grp_vec = gsb + 0x28;
        void** gvt = *reinterpret_cast<void***>(grp_vec);
        if (is_plausible_ptr(gvt)) {
            using VecGetFn = void* (__thiscall*)(void* v, int idx);
            auto vget = reinterpret_cast<VecGetFn>(gvt[10]);
            for (int g = 0; g < ng; ++g) {
                uint8_t* grp = reinterpret_cast<uint8_t*>(vget(grp_vec, g));
                if (!is_plausible_ptr(grp)) continue;
                uint8_t* lss = *reinterpret_cast<uint8_t**>(grp + 0x24);
                if (!is_plausible_ptr(lss)) continue;
                // Heal any pre-v0.7.4 corrupted lss[0x11] immediately so downstream table reads never OOB!
                uint8_t fixed_q = mf_heal_group_lss11_pure(lss[0x0B], lss[0x11]);
                if (fixed_q != lss[0x11]) {
                    lss[0x11] = fixed_q;
                    ++c->healed;
                }
                nt_arr[valid_g]  = lss[0x0B];
                nq_arr[valid_g]  = lss[0x11];
                npo_arr[valid_g] = lss[0x12];
                if (lss[0x11] > c->max_q) c->max_q = lss[0x11];
                ++valid_g;
            }
        }
    }
    c->n_groups = valid_g;
    if (c->healed > 0u) {
        mf_bp_ptr_record(c->gs);
        c->allow = false;
        return;
    }
    c->allow = mf_group_stage_best_placed_can_run_pure(ptr_seen, valid_g, nt_arr, nq_arr);
    if (!c->allow) return;

    // Bounds check every best_placed rule against actual collectable candidates before entering 0x00B5A2E0:
    // prevents 0x00B5A3BD vec[bl] OOB when eligible groups < rule->num_to_pick ([rule+8])!
    uint8_t* gss = *reinterpret_cast<uint8_t**>(gsb + 0x1C);
    if (is_plausible_ptr(gss)) {
        uint8_t* bp_vec = *reinterpret_cast<uint8_t**>(gss + 0x20);
        if (is_plausible_ptr(bp_vec)) {
            int8_t n_rules = static_cast<int8_t>(bp_vec[0x08]);
            void** bvt = *reinterpret_cast<void***>(bp_vec);
            if (n_rules > 0 && n_rules <= 16 && is_plausible_ptr(bvt)) {
                using VecGetFn = void* (__thiscall*)(void* v, int idx);
                auto bget = reinterpret_cast<VecGetFn>(bvt[0x28 / 4]);
                for (int8_t r = 0; r < n_rules; ++r) {
                    const uint8_t* rule = reinterpret_cast<const uint8_t*>(bget(bp_vec, r));
                    if (!is_plausible_ptr(rule)) continue;
                    uint8_t need = rule[0x08];
                    uint8_t mode = rule[0x09];
                    int8_t  sz_f = static_cast<int8_t>(rule[0x0B]);
                    int eligible = 0;
                    for (int g = 0; g < valid_g; ++g) {
                        if (sz_f > 0 && nt_arr[g] != static_cast<uint8_t>(sz_f)) continue;
                        if (mode == 0xFFu) {
                            uint8_t start_rk = static_cast<uint8_t>(npo_arr[g] + nq_arr[g]);
                            if (start_rk < nt_arr[g]) ++eligible;
                        } else if (mode == 0u) {
                            if (nq_arr[g] > 0u) ++eligible;
                        } else if (mode == 1u) {
                            if (npo_arr[g] > 0u && static_cast<uint8_t>(nq_arr[g] + npo_arr[g]) <= nt_arr[g]) ++eligible;
                        }
                    }
                    if (!mf_best_placed_rule_safe_pure(eligible, need)) {
                        c->allow = false;
                        c->rule_shortfall = 1u;
                        return;
                    }
                }
            }
        }
    }
}

static void __fastcall hook_mf_gs_eval_best_placed(void* gs, void* /*edx*/) {
    if (!is_plausible_ptr(gs)) return;
    MfBpCheckCtx ctx{ gs, true, 0, 0u, 0u, 0u };
    if (run_guarded_call(&mf_gs_eval_bp_check_inner, &ctx) && !ctx.allow) {
        if (ctx.healed > 0u) g_mf_bp_healed_cnt.fetch_add(ctx.healed, std::memory_order_relaxed);
        uint32_t cnt = g_mf_bp_blocked_cnt.fetch_add(1u, std::memory_order_relaxed) + 1u;
        if (cnt <= 8u || (cnt % 50u) == 0u) {
            log_newgame_diag("MF_BEST_PLACED_OOB_GUARD: blocked evaluate_best_placed #%u (gs=%p groups=%d max_lss11=%u healed=%u shortfall=%u)",
                             cnt, gs, ctx.n_groups, static_cast<unsigned>(ctx.max_q),
                             static_cast<unsigned>(ctx.healed), static_cast<unsigned>(ctx.rule_shortfall));
        }
        return;
    }
    mf_bp_ptr_record(gs);
    if (g_orig_mf_gs_eval_bp) g_orig_mf_gs_eval_bp(gs);
}

// Old-Save Load-Time Self-Heal: scans ALL loaded competitions' GROUP_STAGE objects on RGM_load,
// repairing any already-corrupted lss[0x11] (>= n_teams or > 3 on 4-team groups) baked into pre-v0.7.4 .fm saves!
static void __cdecl mf_heal_corrupted_group_stages_on_load_inner(void* /*unused*/) {
    void* comp_mgr = *reinterpret_cast<void* const*>(0x014EAA34u);
    if (!is_plausible_ptr(comp_mgr)) return;
    void* arr = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(comp_mgr) + 4);
    if (!is_plausible_ptr(arr)) return;
    int32_t cnt = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(arr) + 8);
    void* const* data = *reinterpret_cast<void* const* const*>(reinterpret_cast<const uint8_t*>(arr) + 4);
    if (cnt <= 0 || cnt > 16384 || !is_plausible_ptr(data)) return;

    uint32_t healed_groups = 0u, marked_done = 0u;
    for (int32_t i = 0; i < cnt; ++i) {
        void* comp = data[i];
        if (!is_plausible_ptr(comp)) continue;
        // Skip inactive 0x80B base COMP objects (vtable 0x010E19A4) — prevents spurious VEH_GUARDED at 0x00AC7308!
        if (mf_is_inactive_base_comp_vt_pure(*reinterpret_cast<const uint32_t*>(comp))) continue;
        for (uint8_t s = 0u; s < 6u; ++s) {
            void* stg = mf_comp_get_stage_safe(comp, s);
            if (!is_plausible_ptr(stg)) continue;
            if (*reinterpret_cast<const uintptr_t*>(stg) != VA_MF_GROUP_STAGE_VT) continue;
            uint8_t* gsb = reinterpret_cast<uint8_t*>(stg);
            int ng = static_cast<int>(static_cast<int8_t>(gsb[0x30]));
            if (ng <= 0 || ng > 32) continue;
            void* grp_vec = gsb + 0x28;
            void** gvt = *reinterpret_cast<void***>(grp_vec);
            if (!is_plausible_ptr(gvt)) continue;
            using VecGetFn = void* (__thiscall*)(void* v, int idx);
            auto vget = reinterpret_cast<VecGetFn>(gvt[10]);
            bool any_bp_done = false;
            for (int g = 0; g < ng; ++g) {
                uint8_t* grp = reinterpret_cast<uint8_t*>(vget(grp_vec, g));
                if (!is_plausible_ptr(grp)) continue;
                uint8_t* lss = *reinterpret_cast<uint8_t**>(grp + 0x24);
                if (!is_plausible_ptr(lss)) continue;
                uint8_t fixed = mf_heal_group_lss11_pure(lss[0x0B], lss[0x11]);
                if (fixed != lss[0x11]) {
                    lss[0x11] = fixed;
                    ++healed_groups;
                    any_bp_done = true;
                } else if (lss[0x0B] == 4u && lss[0x11] >= 3u) {
                    any_bp_done = true;
                }
            }
            if (any_bp_done) {
                mf_bp_ptr_record(stg);
                ++marked_done;
            }
        }
    }
    if (healed_groups > 0u || marked_done > 0u) {
        g_mf_bp_healed_cnt.fetch_add(healed_groups, std::memory_order_relaxed);
        log_newgame_diag("MF_GROUP_STAGE_LOAD_HEAL: healed_corrupt_lss11=%u marked_bp_done=%u",
                         healed_groups, marked_done);
    }
}

static void mf_on_db_ready_heal_group_stages(const char* trigger) {
    if (!g_in_fm2006_host) return;
    if (trigger && strcmp(trigger, "RGM_LOAD") == 0) {
        // Reset volatile pointer set across save loads before re-populating live healed stages
        memset(g_mf_bp_done_ptrs, 0, sizeof(g_mf_bp_done_ptrs));
        g_mf_bp_done_head = 0;
        run_guarded_call(&mf_heal_corrupted_group_stages_on_load_inner, nullptr);
    }
}

struct MfSiosWarnCtx {
    int32_t          sev;
    const char*      msg;
    const void*      fm_str;
    int32_t          flag;
    uintptr_t        ra0;
    uintptr_t        ebp_hint;
    uintptr_t        entry_ecx;
    uintptr_t        entry_eax;
    const uintptr_t* raw_esp; // points to [0]=ra0, [1]=sev, [2]=msg, [3]=flag, [4]=caller_ret (for FPO wrappers), [5]=idx
};

static inline bool mf_is_fpo_array_oob_ra_pure(uintptr_t ra) {
    return (ra == 0x006ACBC4u || ra == 0x006ACB64u || ra == 0x006ACB94u);
}

static inline bool mf_is_call_ret_site_pure(const uint8_t prev7[7]) {
    if (!prev7) return false;
    if (prev7[2] == 0xE8u) return true; // CALL rel32 (5B)
    if (prev7[5] == 0xFFu && (prev7[6] & 0x38u) == 0x10u) return true; // CALL reg / [reg] (2B)
    if (prev7[4] == 0xFFu && (prev7[5] & 0x38u) == 0x10u) return true; // CALL [reg+disp8] / [sib] (3B)
    if (prev7[3] == 0xFFu && (prev7[4] & 0x38u) == 0x10u) return true; // CALL [sib+disp8] (4B)
    if (prev7[1] == 0xFFu && (prev7[2] & 0x38u) == 0x10u) return true; // CALL [reg+disp32] / [abs32] (6B)
    if (prev7[0] == 0xFFu && (prev7[1] & 0x38u) == 0x10u) return true; // CALL [sib+disp32] (7B)
    return false;
}

using MfReadPrev7Fn = bool (*)(uintptr_t va, uint8_t out_prev7[7]);

static inline int mf_scan_raw_esp_ret_addrs_pure(const uintptr_t* slots, int n_slots,
                                                 uintptr_t exe_lo, uintptr_t exe_hi,
                                                 uintptr_t dll_lo, uintptr_t dll_hi,
                                                 MfReadPrev7Fn read_prev7,
                                                 uintptr_t out_ret[8]) {
    if (!out_ret) return 0;
    for (int i = 0; i < 8; ++i) out_ret[i] = 0u;
    if (!slots || n_slots <= 0 || !read_prev7) return 0;
    int found = 0;
    for (int i = 0; i < n_slots && found < 8; ++i) {
        uintptr_t v = slots[i];
        bool in_exe = (v >= exe_lo && v < exe_hi);
        bool in_dll = (dll_lo != 0u && v >= dll_lo && v < dll_hi);
        if (!in_exe && !in_dll) continue;
        uint8_t prev7[7] = {};
        if (!read_prev7(v, prev7)) continue;
        if (!mf_is_call_ret_site_pure(prev7)) continue;
        out_ret[found++] = v;
    }
    return found;
}

static uintptr_t g_mf_self_dll_lo = 0u;
static uintptr_t g_mf_self_dll_hi = 0u;

static void mf_init_self_dll_bounds_once() {
    if (g_mf_self_dll_lo != 0u) return;
    HMODULE hm = nullptr;
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&mf_init_self_dll_bounds_once), &hm) && hm) {
        uintptr_t base = reinterpret_cast<uintptr_t>(hm);
        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
        if (dos->e_magic == IMAGE_DOS_SIGNATURE && dos->e_lfanew > 0 && dos->e_lfanew < 0x1000) {
            const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + static_cast<size_t>(dos->e_lfanew));
            if (nt->Signature == IMAGE_NT_SIGNATURE && nt->OptionalHeader.SizeOfImage > 0x1000u) {
                g_mf_self_dll_lo = base + 0x1000u;
                g_mf_self_dll_hi = base + nt->OptionalHeader.SizeOfImage;
            }
        }
    }
}

static void __cdecl mf_live_read_prev7_inner(void* raw) {
    struct Arg { uintptr_t va; uint8_t* dst; bool ok; };
    auto* a = reinterpret_cast<Arg*>(raw);
    const uint8_t* p = reinterpret_cast<const uint8_t*>(a->va - 7u);
    for (int i = 0; i < 7; ++i) a->dst[i] = p[i];
    a->ok = true;
}

static bool mf_live_read_prev7(uintptr_t va, uint8_t out_prev7[7]) {
    if (va < 0x00401007u || !out_prev7) return false;
    struct Arg { uintptr_t va; uint8_t* dst; bool ok; } arg{ va, out_prev7, false };
    return run_guarded_call(&mf_live_read_prev7_inner, &arg) && arg.ok;
}

static void mf_try_read_msvc_rtti(uintptr_t vt_va, char* out_buf, size_t out_sz);

static void __cdecl mf_probe_oob_array_inner(void* raw) {
    struct Arg { uintptr_t arr_ptr; uintptr_t vt; int32_t cnt; int32_t cap; char rtti[96]; };
    auto* a = reinterpret_cast<Arg*>(raw);
    a->vt  = *reinterpret_cast<const uintptr_t*>(a->arr_ptr + 0u);
    a->cnt = *reinterpret_cast<const int32_t*>(a->arr_ptr + 8u);
    a->cap = *reinterpret_cast<const int32_t*>(a->arr_ptr + 12u);
    mf_try_read_msvc_rtti(a->vt, a->rtti, sizeof(a->rtti));
}

static void mf_try_read_msvc_rtti(uintptr_t vt_va, char* out_buf, size_t out_sz) {
    if (!out_buf || out_sz < 8) return;
    out_buf[0] = '\0';
    if (vt_va < 0x00E00000u || vt_va >= 0x01350000u || (vt_va & 3u) != 0u) return;
    uintptr_t col_va = *reinterpret_cast<const uintptr_t*>(vt_va - 4u);
    if (col_va < 0x00E00000u || col_va >= 0x01350000u || (col_va & 3u) != 0u) return;
    uintptr_t td_va = *reinterpret_cast<const uintptr_t*>(col_va + 12u);
    if (td_va < 0x00E00000u || td_va >= 0x01550000u) return;
    const char* s = reinterpret_cast<const char*>(td_va + 8u);
    size_t i = 0;
    for (; i + 1 < out_sz && s[i]; ++i) {
        char ch = s[i];
        if (ch < 32 || ch >= 127) break;
        out_buf[i] = ch;
    }
    out_buf[i] = '\0';
}

static void __cdecl mf_sios_warn_log_inner(void* raw) {
    auto* c = reinterpret_cast<MfSiosWarnCtx*>(raw);
    mf_init_self_dll_bounds_once();
    char safe_msg[192] = "<null>";
    if (is_plausible_ptr(c->msg)) {
        size_t i = 0;
        for (; i + 1 < sizeof(safe_msg) && c->msg[i]; ++i) {
            char ch = c->msg[i];
            safe_msg[i] = (ch >= 32 && ch < 127) ? ch : '?';
        }
        safe_msg[i] = '\0';
    } else if (is_plausible_ptr(c->fm_str)) {
        extract_fm_str_utf8(c->fm_str, safe_msg, sizeof(safe_msg));
        if (!safe_msg[0]) strcpy(safe_msg, "<empty_fm_str>");
    }
    uint16_t yr  = g_in_fm2006_host ? *reinterpret_cast<const volatile uint16_t*>(0x014EAB3Au) : 0u;
    uint16_t doy = g_in_fm2006_host ? *reinterpret_cast<const volatile uint16_t*>(0x014EAB38u) : 0u;
    uintptr_t bt[4] = { c->ra0, 0u, 0u, 0u };
    uintptr_t fp = c->ebp_hint;
    for (int k = 1; k < 4 && fp >= 0x00010000u && fp < 0x7FFF0000u; ++k) {
        uintptr_t next_fp = *reinterpret_cast<const uintptr_t*>(fp);
        uintptr_t ret_va  = *reinterpret_cast<const uintptr_t*>(fp + 4u);
        if (ret_va >= 0x00401000u && ret_va < 0x7FFF0000u) bt[k] = ret_va;
        if (next_fp <= fp || next_fp - fp > 0x10000u) break;
        fp = next_fp;
    }
    log_newgame_diag("%s: sev=%d flag=%d yr=%u doy=%u msg='%s' bt=[0x%08X, 0x%08X, 0x%08X, 0x%08X]",
                     c->fm_str ? "SIOS_WARNING_FMSTR_FORENSIC" : "SIOS_WARNING_FORENSIC",
                     c->sev, c->flag, static_cast<unsigned>(yr), static_cast<unsigned>(doy), safe_msg,
                     static_cast<unsigned>(bt[0]), static_cast<unsigned>(bt[1]),
                     static_cast<unsigned>(bt[2]), static_cast<unsigned>(bt[3]));

    // FPO-immune raw ESP scan + cold OOB ARRAY<T*, long> state (caller_ret, idx, count, cap, vtable & MSVC RTTI!)
    bool is_fpo_arr = mf_is_fpo_array_oob_ra_pure(c->ra0);
    bool is_oob_msg = (strstr(safe_msg, "out of bounds") != nullptr);
    uintptr_t caller_ret = 0u;
    int32_t   stack_idx  = 0;
    uintptr_t arr_ptr    = c->entry_ecx;
    uintptr_t arr_vt     = 0u;
    int32_t   arr_cnt    = -1;
    int32_t   arr_cap    = -1;
    char      rtti[96]   = "-";
    uintptr_t esp_ret[8] = {};

    if (is_plausible_ptr(c->raw_esp)) {
        if (is_fpo_arr) {
            caller_ret = c->raw_esp[4];
            stack_idx  = static_cast<int32_t>(c->raw_esp[5]);
        }
        mf_scan_raw_esp_ret_addrs_pure(c->raw_esp + 4, 64,
                                       0x00401000u, 0x00DF0000u,
                                       g_mf_self_dll_lo, g_mf_self_dll_hi,
                                       &mf_live_read_prev7, esp_ret);
    }
    if ((is_fpo_arr || is_oob_msg) && is_plausible_ptr(reinterpret_cast<const void*>(arr_ptr))) {
        struct Arg { uintptr_t arr_ptr; uintptr_t vt; int32_t cnt; int32_t cap; char rtti[96]; } pa{ arr_ptr, 0u, -1, -1, "" };
        if (run_guarded_call(&mf_probe_oob_array_inner, &pa)) {
            arr_vt  = pa.vt;
            arr_cnt = pa.cnt;
            arr_cap = pa.cap;
            if (pa.rtti[0]) { strncpy(rtti, pa.rtti, sizeof(rtti) - 1); rtti[sizeof(rtti) - 1] = '\0'; }
            else strcpy(rtti, "?");
        }
    }
    uintptr_t dll_base = (g_mf_self_dll_lo >= 0x1000u) ? (g_mf_self_dll_lo - 0x1000u) : 0u;
    log_newgame_diag("  SIOS_OOB_ESP: fpo=%d caller=0x%08X idx=%d eax=%d arr=0x%08X vt=0x%08X cnt=%d cap=%d rtti='%s' dll=0x%08X esp_ret=[0x%08X, 0x%08X, 0x%08X, 0x%08X, 0x%08X, 0x%08X, 0x%08X, 0x%08X]",
                     is_fpo_arr ? 1 : 0,
                     static_cast<unsigned>(caller_ret),
                     stack_idx,
                     static_cast<int32_t>(c->entry_eax),
                     static_cast<unsigned>(arr_ptr),
                     static_cast<unsigned>(arr_vt),
                     arr_cnt, arr_cap, rtti,
                     static_cast<unsigned>(dll_base),
                     static_cast<unsigned>(esp_ret[0]), static_cast<unsigned>(esp_ret[1]),
                     static_cast<unsigned>(esp_ret[2]), static_cast<unsigned>(esp_ret[3]),
                     static_cast<unsigned>(esp_ret[4]), static_cast<unsigned>(esp_ret[5]),
                     static_cast<unsigned>(esp_ret[6]), static_cast<unsigned>(esp_ret[7]));
}

extern "C" void __cdecl mf_sios_warn_cdecl_entry(uintptr_t entry_ecx, uintptr_t entry_eax, const uintptr_t* entry_esp) {
    int32_t     sev  = entry_esp ? static_cast<int32_t>(entry_esp[1]) : 0;
    const char* msg  = entry_esp ? reinterpret_cast<const char*>(entry_esp[2]) : nullptr;
    int32_t     flag = entry_esp ? static_cast<int32_t>(entry_esp[3]) : 0;
    if (g_mf_sios_match_filter && g_mf_sios_match_filter(sev, msg, nullptr, flag, entry_esp ? entry_esp[0] : 0u)) return;
    uint32_t n = g_mf_sios_warn_log_cnt.fetch_add(1u, std::memory_order_relaxed) + 1u;
    if (n <= 16u && entry_esp) {
        uintptr_t ra = entry_esp[0];
        uintptr_t fp = reinterpret_cast<uintptr_t>(__builtin_frame_address(0));
        MfSiosWarnCtx ctx{ sev, msg, nullptr, flag, ra, fp, entry_ecx, entry_eax, entry_esp };
        run_guarded_call(&mf_sios_warn_log_inner, &ctx);
    }
    ++g_mf_in_sios_char_warn;
    if (g_orig_mf_sios_warn) g_orig_mf_sios_warn(sev, msg, flag);
    --g_mf_in_sios_char_warn;
}

__attribute__((naked)) static void hook_mf_sios_warning() {
    __asm__ volatile(
        "pushl %%ebp\n\t"
        "movl %%esp, %%ebp\n\t"
        "leal 4(%%ebp), %%edx\n\t"
        "pushl %%edx\n\t"
        "pushl %%eax\n\t"
        "pushl %%ecx\n\t"
        "call _mf_sios_warn_cdecl_entry\n\t"
        "addl $12, %%esp\n\t"
        "popl %%ebp\n\t"
        "ret\n\t"
        ::: "memory"
    );
}

static void __cdecl hook_mf_sios_warning_fmstr(int32_t sev, const void* fm_str, int32_t flag) {
    if (g_mf_sios_match_filter &&
        g_mf_sios_match_filter(sev, nullptr, fm_str, flag, reinterpret_cast<uintptr_t>(__builtin_return_address(0)))) return;
    if (g_mf_in_sios_char_warn == 0) {
        uint32_t n = g_mf_sios_fmstr_log_cnt.fetch_add(1u, std::memory_order_relaxed) + 1u;
        if (n <= 16u) {
            uintptr_t ra = reinterpret_cast<uintptr_t>(__builtin_return_address(0));
            uintptr_t fp = reinterpret_cast<uintptr_t>(__builtin_frame_address(0));
            const uintptr_t* raw_sp = reinterpret_cast<const uintptr_t*>(&sev) - 1;
            MfSiosWarnCtx ctx{ sev, nullptr, fm_str, flag, ra, fp, 0u, 0u, raw_sp };
            run_guarded_call(&mf_sios_warn_log_inner, &ctx);
        }
    }
    if (g_orig_mf_sios_warn_fmstr) g_orig_mf_sios_warn_fmstr(sev, fm_str, flag);
}

using MfAddHostYearFn = void (__thiscall*)(void* host_comp_info, uint16_t year, void* host_choice);
static MfAddHostYearFn g_orig_mf_add_host_year = nullptr;
static uint32_t        g_mf_pre2004_seeded_mask = 0u;
static std::atomic<uint32_t> g_mf_host_overrides{ 0u };
static std::atomic<uint32_t> g_mf_invalid_hosts_blocked{ 0u };

static inline uint32_t mf_pre2004_host_comp_bit(uint32_t comp_uid) {
    switch (comp_uid) {
        case 1301388u: return 1u << 0;
        case 1301390u: return 1u << 1;
        case 102414u:  return 1u << 2;
        case 1301389u: return 1u << 3;
        case 131306u:  return 1u << 4;
        case 1301387u: return 1u << 5;
        case 145509u:  return 1u << 6;
        case 129986u:  return 1u << 7;
        case 150783u:  return 1u << 8;
        case 150786u:  return 1u << 9;
        default:       return 0u;
    }
}

struct MfAddHostCtx {
    void*    host_comp_info;
    uint16_t year;
    void*    host_choice;
};

static void __cdecl mf_add_host_pre_inner(void* raw) {
    auto* c = reinterpret_cast<MfAddHostCtx*>(raw);
    if (!is_plausible_ptr(c->host_comp_info) || !is_plausible_ptr(c->host_choice)) return;
    uint8_t* hci = reinterpret_cast<uint8_t*>(c->host_comp_info);
    void* comp = *reinterpret_cast<void**>(hci + 0x14);
    if (!is_plausible_ptr(comp)) return;
    uint32_t comp_uid = static_cast<uint32_t>(safe_get_uid(comp));
    bool allows_cohost = (hci[0x1F] != 0u);
    void* nat_db = *reinterpret_cast<void**>(0x014EAA4Cu);
    if (!is_plausible_ptr(nat_db)) return;
    using FindUidFn = void* (__thiscall*)(void*, int32_t);
    auto find_nat = reinterpret_cast<FindUidFn>(VA_MF_FIND_NATION_UID);

    // Prepend missing 2000..2003 hosts for pre-2004 starts (e.g. 1999/00) strictly BEFORE first stock 2003/2004 entry
    if (era_start_year() < 2004u && g_orig_mf_add_host_year) {
        uint32_t bit = mf_pre2004_host_comp_bit(comp_uid);
        if (bit != 0u && (g_mf_pre2004_seeded_mask & bit) == 0u) {
            g_mf_pre2004_seeded_mask |= bit;
            for (int i = 0; i < MF_VERIFIED_HOST_COUNT; ++i) {
                const auto& e = kMfVerifiedHosts[i];
                if (e.comp_uid != comp_uid) continue;
                if (e.year <= era_start_year() || e.year >= c->year) continue;
                void* n1 = find_nat(nat_db, e.host1_uid);
                if (!is_plausible_ptr(n1)) continue;
                void* n2 = (allows_cohost && e.host2_uid > 0) ? find_nat(nat_db, e.host2_uid) : nullptr;
                if (n2 == n1) n2 = nullptr;
                uint8_t local_ch[0x24];
                memcpy(local_ch, c->host_choice, sizeof(local_ch));
                *reinterpret_cast<void**>(local_ch + 0x08) = n1;
                *reinterpret_cast<void**>(local_ch + 0x0C) = is_plausible_ptr(n2) ? n2 : nullptr;
                *reinterpret_cast<void**>(local_ch + 0x10) = nullptr;
                g_orig_mf_add_host_year(c->host_comp_info, e.year, local_ch);
                g_mf_host_overrides.fetch_add(1u, std::memory_order_relaxed);
            }
        }
    }

    // 1. Apply verified historical / confirmed / rotating future host table (2000..2150)
    int32_t h1_uid = -1, h2_uid = -1;
    uint8_t* ch = reinterpret_cast<uint8_t*>(c->host_choice);
    if (mf_resolve_verified_tournament_host_pure(comp_uid, c->year, allows_cohost, &h1_uid, &h2_uid)) {
        void* n1 = find_nat(nat_db, h1_uid);
        if (is_plausible_ptr(n1)) {
            void* n2 = (h2_uid > 0) ? find_nat(nat_db, h2_uid) : nullptr;
            if (n2 == n1) n2 = nullptr;
            *reinterpret_cast<void**>(ch + 0x08) = n1;
            *reinterpret_cast<void**>(ch + 0x0C) = is_plausible_ptr(n2) ? n2 : nullptr;
            *reinterpret_cast<void**>(ch + 0x10) = nullptr;
            g_mf_host_overrides.fetch_add(1u, std::memory_order_relaxed);
            return;
        }
    }

    // 2. Hard infrastructure/confederation guard against ANY invalid vanilla fallback host (e.g. Nepal 128!)
    void* cur_n1 = *reinterpret_cast<void**>(ch + 0x08);
    int32_t cur_uid1 = is_plausible_ptr(cur_n1) ? safe_get_uid(cur_n1) : -1;
    if (!mf_is_valid_major_host_nation_pure(comp_uid, cur_uid1)) {
        int32_t fb_uid = (comp_uid == 1301385u) ? 796 :
                         (comp_uid == 1301388u) ? 771 :
                         (comp_uid == 1301389u) ? 1651 :
                         (comp_uid == 1301390u) ? 34 :
                         (comp_uid == 102414u)  ? 116 :
                         (comp_uid == 145509u)  ? 390 :
                         (comp_uid == 129986u)  ? 1438 : 765;
        void* fb_nat = find_nat(nat_db, fb_uid);
        if (is_plausible_ptr(fb_nat)) {
            *reinterpret_cast<void**>(ch + 0x08) = fb_nat;
            *reinterpret_cast<void**>(ch + 0x0C) = nullptr;
            *reinterpret_cast<void**>(ch + 0x10) = nullptr;
            g_mf_invalid_hosts_blocked.fetch_add(1u, std::memory_order_relaxed);
            log_newgame_diag("MF_HOST_GUARD: blocked invalid host uid=%d for comp=%u yr=%u -> replaced with uid=%d",
                             cur_uid1, static_cast<unsigned>(comp_uid), static_cast<unsigned>(c->year), fb_uid);
        }
    }
}

static void __fastcall hook_mf_add_host_for_year(void* host_comp_info, void* /*edx*/,
                                                 uint16_t year, void* host_choice) {
    if (g_in_fm2006_host && is_plausible_ptr(host_comp_info) && is_plausible_ptr(host_choice)) {
        MfAddHostCtx ctx{ host_comp_info, year, host_choice };
        run_guarded_call(&mf_add_host_pre_inner, &ctx);
    }
    if (g_orig_mf_add_host_year) g_orig_mf_add_host_year(host_comp_info, year, host_choice);
}

static void install_modern_formats_common_hooks() {
    mf_load_ini_config();
    euro_prizes_load_ini_config();

    // Always install crash shields, verified tournament host guard (0x00B50C70), COMP_HISTORY hook, evaluate_best_placed OOB guard & SIOS::warning forensic logger!
    static const uint8_t exp_host[5] = { 0x56, 0x6A, 0x24, 0x8B, 0xF1 };
    g_orig_mf_add_host_year = reinterpret_cast<MfAddHostYearFn>(
        install_hook(VA_MF_ADD_HOST_FOR_YEAR, exp_host, sizeof(exp_host),
                     reinterpret_cast<void*>(&hook_mf_add_host_for_year), true));
    static const uint8_t exp_cfix[7] = { 0x6A, 0xFF, 0x68, 0x9E, 0xEE, 0xDE, 0x00 };
    static const uint8_t exp_fwat[8] = { 0x83, 0xEC, 0x14, 0x56, 0x8B, 0x74, 0x24, 0x24 };
    static const uint8_t exp_cs98[6] = { 0x53, 0x55, 0x8B, 0x6C, 0x24, 0x14 };
    static const uint8_t exp_dbwt[6] = { 0x53, 0x56, 0x8B, 0x74, 0x24, 0x0C };
    static const uint8_t exp_cdn[7]  = { 0x6A, 0xFF, 0x68, 0xC8, 0xEE, 0xDE, 0x00 };
    static const uint8_t exp_nst[7]  = { 0x6A, 0xFF, 0x68, 0x9B, 0x4E, 0xDC, 0x00 };
    static const uint8_t exp_thm[7]  = { 0x83, 0xEC, 0x0C, 0x53, 0x56, 0x8B, 0xF1 };
    static const uint8_t exp_pbl[6]  = { 0x83, 0xEC, 0x08, 0x56, 0x8B, 0xF1 };
    static const uint8_t exp_hist[6] = { 0x83, 0xEC, 0x14, 0x53, 0x55, 0x56 };
    static const uint8_t exp_bp[7]     = { 0x6A, 0xFF, 0x68, 0x68, 0x01, 0xDF, 0x00 };
    static const uint8_t exp_swrn[7]   = { 0x6A, 0xFF, 0x68, 0x28, 0xD5, 0xDF, 0x00 };
    static const uint8_t exp_swfm[7]   = { 0x6A, 0xFF, 0x68, 0x10, 0xD5, 0xDF, 0x00 };
    g_orig_mf_gs_eval_bp = reinterpret_cast<MfGsEvalBestPlacedFn>(
        install_hook(VA_MF_GS_EVAL_BEST_PLACED, exp_bp, sizeof(exp_bp),
                     reinterpret_cast<void*>(&hook_mf_gs_eval_best_placed), true));
    g_orig_mf_sios_warn = reinterpret_cast<MfSiosWarningFn>(
        install_hook(VA_MF_SIOS_WARNING, exp_swrn, sizeof(exp_swrn),
                     reinterpret_cast<void*>(&hook_mf_sios_warning), true));
    g_orig_mf_sios_warn_fmstr = reinterpret_cast<MfSiosWarningFmStrFn>(
        install_hook(VA_MF_SIOS_WARNING_FMSTR, exp_swfm, sizeof(exp_swfm),
                     reinterpret_cast<void*>(&hook_mf_sios_warning_fmstr), true));
    g_comp_db_ready_mf_heal_cb = &mf_on_db_ready_heal_group_stages;
    g_orig_comp_rec_season_hist = reinterpret_cast<CompRecSeasonHistFn>(
        install_hook(VA_MF_COMP_REC_HIST, exp_hist, sizeof(exp_hist),
                     reinterpret_cast<void*>(&hook_mf_comp_rec_season_hist), true));
    g_orig_cup_create_fix = reinterpret_cast<CupCreateFixFn>(
        install_hook(VA_MF_CUP_CREATE_FIX, exp_cfix, sizeof(exp_cfix),
                     reinterpret_cast<void*>(&hook_cup_create_single_fixture), true));
    g_orig_fixture_watch = reinterpret_cast<FixtureWatchFn>(
        install_hook(VA_MF_FIXTURE_WATCHED, exp_fwat, sizeof(exp_fwat),
                     reinterpret_cast<void*>(&hook_fixture_watched_guard), true));
    g_orig_cup_slot98 = reinterpret_cast<CupSlot98Fn>(
        install_hook(VA_MF_CUP_STAGE_SLOT98, exp_cs98, sizeof(exp_cs98),
                     reinterpret_cast<void*>(&hook_cup_stage_slot98), true));
    g_orig_db_write_team = reinterpret_cast<DbWriteTeamFn>(
        install_hook(VA_MF_DB_WRITE_TEAM, exp_dbwt, sizeof(exp_dbwt),
                     reinterpret_cast<void*>(&hook_db_write_team_guard), true));
    g_orig_cup_send_draw_news = reinterpret_cast<CupSendDrawNewsFn>(
        install_hook(VA_MF_CUP_SEND_DRAW_NEWS, exp_cdn, sizeof(exp_cdn),
                     reinterpret_cast<void*>(&hook_cup_send_draw_news), true));
    g_orig_news_send_to_team = reinterpret_cast<NewsSendToTeamFn>(
        install_hook(VA_MF_NEWS_SEND_TO_TEAM, exp_nst, sizeof(exp_nst),
                     reinterpret_cast<void*>(&hook_news_send_to_team), true));
    g_orig_team_get_human_mgr = reinterpret_cast<TeamGetHumanMgrFn>(
        install_hook(VA_MF_TEAM_GET_HUMAN_MGR, exp_thm, sizeof(exp_thm),
                     reinterpret_cast<void*>(&hook_team_get_human_mgr), true));
    g_orig_popup_btn_layout = reinterpret_cast<PopupBtnLayoutFn>(
        install_hook(VA_MF_POPUP_BTN_LAYOUT, exp_pbl, sizeof(exp_pbl),
                     reinterpret_cast<void*>(&hook_popup_btn_layout_guard), true));
    const bool cf_nulldiv_ok = install_cf_null_div_guard_008ABFA2();
    // Install UEFA Super Cup (1301397) no-Extra-Time (straight to penalties from 2023+) vtable slot 71 hook
    bool super_cup_hook_ok = false;
    {
        auto* slot71 = reinterpret_cast<uintptr_t*>(VA_MF_EUR_SUPER_CUP_VT_SLOT71);
        if (*slot71 == VA_MF_EUR_SUPER_CUP_GET_SS) {
            DWORD oldp = 0;
            if (VirtualProtect(slot71, sizeof(uintptr_t), PAGE_READWRITE, &oldp)) {
                g_orig_eur_super_cup_get_ss = reinterpret_cast<EurSuperCupGetSsFn>(*slot71);
                *slot71 = reinterpret_cast<uintptr_t>(&hook_mf_eur_super_cup_get_stage_settings);
                VirtualProtect(slot71, sizeof(uintptr_t), oldp, &oldp);
                super_cup_hook_ok = true;
            }
        }
    }
    log_newgame_diag("UEFA_SUPER_CUP_NO_ET_HOOK: slot71_installed=%d (year>=2023 -> 0x0002 penalties only)",
                     super_cup_hook_ok ? 1 : 0);

    // Install RESERVE_CHILD_COMP (0x011257EC) empty-dates fallback shield (slots 69 + 71)
    bool res_s69_ok = false, res_s71_ok = false;
    {
        auto* slot69 = reinterpret_cast<uintptr_t*>(VA_MF_RESERVE_CHILD_VT_SLOT69);
        if (*slot69 == VA_MF_RESERVE_CHILD_SETUP_STG) {
            DWORD oldp = 0;
            if (VirtualProtect(slot69, sizeof(uintptr_t), PAGE_READWRITE, &oldp)) {
                g_orig_reserve_child_setup_stg = reinterpret_cast<ReserveChildSetupStgFn>(*slot69);
                *slot69 = reinterpret_cast<uintptr_t>(&hook_mf_reserve_child_setup_stages);
                VirtualProtect(slot69, sizeof(uintptr_t), oldp, &oldp);
                res_s69_ok = true;
            }
        }
        auto* slot71 = reinterpret_cast<uintptr_t*>(VA_MF_RESERVE_CHILD_VT_SLOT71);
        if (*slot71 == VA_MF_RESERVE_CHILD_GET_SS) {
            DWORD oldp = 0;
            if (VirtualProtect(slot71, sizeof(uintptr_t), PAGE_READWRITE, &oldp)) {
                g_orig_reserve_child_get_ss = reinterpret_cast<ReserveChildGetSsFn>(*slot71);
                *slot71 = reinterpret_cast<uintptr_t>(&hook_mf_reserve_child_get_stage_settings);
                VirtualProtect(slot71, sizeof(uintptr_t), oldp, &oldp);
                res_s71_ok = true;
            }
        }
    }
    log_newgame_diag("RESERVE_COMP_EMPTY_DATES_HOOK: slot69=%d slot71=%d (prevents Italy/Belgium 0x00C6653C crash on B-team count mismatch)",
                     res_s69_ok ? 1 : 0, res_s71_ok ? 1 : 0);

    if (!g_mf_cfg.enabled || !g_mf_cfg.multihost ||
        (!era_is_modern_formats() && !era_dynamic_format_evolution_enabled())) {
        log_newgame_diag("ModernFormats Common (Multi-Host): disabled via INI / env (crash_shields=%d/%d/%d/%d/%d/%d/%d/%d/%d)",
                         g_orig_cup_create_fix ? 1 : 0, g_orig_fixture_watch ? 1 : 0,
                         g_orig_cup_slot98 ? 1 : 0, g_orig_db_write_team ? 1 : 0,
                         g_orig_cup_send_draw_news ? 1 : 0, g_orig_news_send_to_team ? 1 : 0,
                         g_orig_team_get_human_mgr ? 1 : 0, cf_nulldiv_ok ? 1 : 0,
                         g_orig_popup_btn_layout ? 1 : 0);
        return;
    }

    static const uint8_t exp_s68[5]  = { 0x56, 0x6A, 0x00, 0x8B, 0xF1 };
    static const uint8_t exp_hc[6]   = { 0x56, 0x57, 0x6A, 0x00, 0x8B, 0xF1 };
    static const uint8_t exp_stad[7] = { 0x6A, 0xFF, 0x68, 0xA8, 0xF6, 0xDE, 0x00 };
    static const uint8_t exp_asgn[9] = { 0x83, 0xEC, 0x0C, 0x55, 0x56, 0x8B, 0x74, 0x24, 0x18 };
    static const uint8_t exp_ecnt[6] = { 0x53, 0x56, 0x6A, 0x00, 0x8B, 0xF1 };
    static const uint8_t exp_ccnt[6] = { 0x53, 0x56, 0x6A, 0x00, 0x8B, 0xF1 };

    g_orig_mh_slot68 = reinterpret_cast<MhSlot68Fn>(
        install_hook(VA_MF_EURO_WC_SLOT68, exp_s68, sizeof(exp_s68),
                     reinterpret_cast<void*>(&hook_mh_slot68_add_hosts), true));
    g_orig_mh_hosts_has = reinterpret_cast<MhHostsHasFn>(
        install_hook(VA_MF_HOSTS_CONTAINS, exp_hc, sizeof(exp_hc),
                     reinterpret_cast<void*>(&hook_mh_hosts_contains), true));
    g_orig_mh_stadium = reinterpret_cast<MhStadiumPickFn>(
        install_hook(VA_MF_STADIUM_PICK_DB60, exp_stad, sizeof(exp_stad),
                     reinterpret_cast<void*>(&hook_mh_stadium_select), true));
    g_orig_mh_assign_stadium = reinterpret_cast<MhAssignStadiumFn>(
        install_hook(VA_MF_ASSIGN_STADIUM, exp_asgn, sizeof(exp_asgn),
                     reinterpret_cast<void*>(&hook_mh_assign_stadium), true));
    g_orig_mh_euro_hcnt = reinterpret_cast<MhEuroHcntFn>(
        install_hook(VA_MF_EURO_HOSTS_COUNT, exp_ecnt, sizeof(exp_ecnt),
                     reinterpret_cast<void*>(&hook_mh_euro_hosts_count), true));
    g_orig_mh_wc_cont_cnt = reinterpret_cast<MhWcCountContFn>(
        install_hook(VA_MF_WC_COUNT_HOSTS_CONT, exp_ccnt, sizeof(exp_ccnt),
                     reinterpret_cast<void*>(&hook_mh_wc_count_hosts_cont), true));

    log_newgame_diag("ModernFormats Common (Multi-Host + CrashShields + HistFix): installed (s68=%d contains=%d stad=%d asgn=%d hcnt=%d ccnt=%d cfix=%d fwat=%d cs98=%d dbwt=%d cdn=%d nst=%d thm=%d cfnd=%d pbl=%d hist=%d euro28_auto=%d | EuroPrizes: en=%d ucl=%.2f uel=%.2f uecl=%.2f rank=%d tv=%d/%.2f)",
                     g_orig_mh_slot68 ? 1 : 0, g_orig_mh_hosts_has ? 1 : 0,
                     g_orig_mh_stadium ? 1 : 0, g_orig_mh_assign_stadium ? 1 : 0,
                     g_orig_mh_euro_hcnt ? 1 : 0,
                     g_orig_mh_wc_cont_cnt ? 1 : 0,
                     g_orig_cup_create_fix ? 1 : 0, g_orig_fixture_watch ? 1 : 0,
                     g_orig_cup_slot98 ? 1 : 0, g_orig_db_write_team ? 1 : 0,
                     g_orig_cup_send_draw_news ? 1 : 0, g_orig_news_send_to_team ? 1 : 0,
                     g_orig_team_get_human_mgr ? 1 : 0, cf_nulldiv_ok ? 1 : 0,
                     g_orig_popup_btn_layout ? 1 : 0,
                     g_orig_comp_rec_season_hist ? 1 : 0,
                     g_mf_cfg.euro2028_auto_hosts,
                     g_euro_prizes_cfg.enabled ? 1 : 0, g_euro_prizes_cfg.ucl_mult,
                     g_euro_prizes_cfg.uel_mult, g_euro_prizes_cfg.uecl_mult,
                     g_euro_prizes_cfg.league_rank_bonus ? 1 : 0,
                     g_euro_prizes_cfg.tv_pool_enabled ? 1 : 0, g_euro_prizes_cfg.tv_pool_mult);
}
