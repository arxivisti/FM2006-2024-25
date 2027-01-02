// =============================================================================
// Module 47: Isolated Multi-Era Profile, 60-Site Year Switcher, Save-Scoped
// Era Lock & Optional Per-Season Graphics Delta Overlay (v0.8.0 / CC0 1.0)
// =============================================================================
// Zero-regression architecture allowing 2026/27 (and future 2004/05, 2005/06,
// 2007/08, etc.) profiles to coexist alongside the untouched 2024/25 default
// data\db\ installation and existing 2024/25 .fm saves using ONE single EXE.
//
// Key invariants:
//   1. Default profile is ALWAYS "2024_25" (start_year=2024, modern_formats=1,
//      db_dir="", gfx_overlay=""). When active, ZERO DB redirection, ZERO
//      .text year writes, and ZERO graphics overlay overhead execute.
//   2. Loading ANY .fm save without <save>.fm.profile.json unconditionally
//      restores "2024_25" (start_year=2024) + all 60 .text sites -> 2024.
//   3. Zero changes to the binary .fm save format.
//   4. Zero writes to data\db\ (2024/25) or any immutable anchor.
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <wctype.h>
#include <atomic>

static constexpr int      ERA_MAX_PROFILES      = 8;
static constexpr int      ERA_MAX_UEFA_SLOTS    = 64;
static constexpr int      ERA_MAX_CLUB_COEFFS   = 768;
static constexpr int      ERA_MAX_FIFA_NATIONS  = 256;
static constexpr uint16_t ERA_DEFAULT_START_YR  = 2024u;

// Forward hooks implemented in other headers / fm2006_speedup.cpp
static void hdb_stat_cache_invalidate_all();
static void hdb_gfx_invalidate_overlay_slot();
static bool hdb_gfx_overlay_probe_file(const wchar_t* overlay_full_path, DWORD* out_attrs, DWORD* out_err);
static void era_invalidate_all_db_caches(const char* reason);
static void era_timeline_reset_runtime_state();
static void era_regens_load_sidecar_w(const wchar_t* fm_path);
static void era_regens_save_sidecar_w(const wchar_t* fm_path);
static bool era_is_nation_dormant_live(int32_t nat_uid);
static void era_timeline_enforce_dormant_nations_live();
static void era_timeline_capture_nt_mgr_live(void* nt_mgr);
static bool era_timeline_is_mne_heritage_uid_live(int32_t puid);
static void era_timeline_on_date_tick_live(uint16_t cur_year, uint8_t cur_month, uint8_t cur_day, uint16_t cur_doy);
static void era_timeline_on_day_tick_live();
static void era_timeline_maybe_apply_renames_live();
static void era_timeline_sync_match_rules_live(const char* reason);
static bool era_is_modern_subs_live();
static bool era_is_et_bonus_sub_live();
static void era_economy_on_profile_changed_live();
static void wl_reset_nonstock_3let_cache();
static void nl_timeline_check_2018_transition_live(uint16_t cur_year, uint8_t cur_month, uint8_t cur_day);

// Dynamic Format Evolution kill-switch (default ON for retro saves: Euro-24 >=2016, NL >=2018,
// UECL >=2021, Swiss-36 >=2024, WC-48 >=2026; disable via FM2006_NO_DYNAMIC_FORMAT_EVOLUTION=1
// or [Era]/[MultiEra] DynamicFormatEvolution=0). Never alters 2024/25 or 2026/27 profiles!
static std::atomic<bool> g_era_dynamic_format_evolution{ true };
static bool              g_era_dyn_fmt_cfg_loaded = false;

static inline bool era_dynamic_format_evolution_enabled_pure(bool ini_val, bool env_disable) {
    if (env_disable) return false;
    return ini_val;
}

static inline bool era_dynamic_format_evolution_enabled() {
    char env_buf[16] = {};
    if (GetEnvironmentVariableA("FM2006_NO_DYNAMIC_FORMAT_EVOLUTION", env_buf, sizeof(env_buf)) > 0 &&
        env_buf[0] == '1') {
        return false;
    }
    return g_era_dynamic_format_evolution.load(std::memory_order_acquire);
}

struct EraConfig {
    char     profile_id[32];         // "2024_25", "2026_27", "2005_06", ...
    char     display_name[48];       // "2024/25", "2026/27", ...
    uint16_t start_year;             // 2024, 2026, 2005, ...
    bool     modern_formats;         // UCL/UEL/UECL-36, WC-48, Euro-24/28, Odd U-21
    bool     modern_subs_5in3;       // 5-in-3 subs + 6th ET sub vs classic 3-of-5/7
    bool     var_enabled;            // VAR active for this era
    bool     nations_league_enabled; // UEFA Nations League eligible for this era (>= 2018)
    uint32_t var_2y_start_yyyymmdd;  // IFAB 2nd-yellow VAR activation date (20260701)
    bool     wc2026_skip_spring;     // Optional: skip WC 2026 on Jan-May 2026 start
    float    currency_mult;          // 2.80f modern, 1.00f classic
    wchar_t  db_dir_w[MAX_PATH];     // L"" = untouched default data\db\, else data\db_profiles\<id>
    char     gfx_overlay[64];        // "" = base data\graphics\ only, else e.g. "2026_27"
    wchar_t  gfx_overlay_dir_w[MAX_PATH]; // Resolved "<exe_dir>\data\graphics_eras\<id>" if present
    bool     gfx_overlay_present;    // True ONLY if gfx_overlay_dir_w exists on disk
};

struct EraUefaClubCoeffEntry {
    int32_t club_uid;
    int32_t coeff_x1000;
};

struct EraUefaS1Table {
    bool    loaded;
    uint16_t season_year;
    int32_t ucl_direct[40];   int n_ucl_direct;
    int32_t ucl_po_cp[16];    int n_ucl_po_cp;
    int32_t ucl_q3_lp[16];    int n_ucl_q3_lp;
    int32_t ucl_q2_cp[24];    int n_ucl_q2_cp;
    int32_t ucl_q2_lp[16];    int n_ucl_q2_lp;
    int32_t ucl_q1_cp[40];    int n_ucl_q1_cp;
    int32_t uel_direct[20];   int n_uel_direct;
    int32_t uel_po_dir[20];   int n_uel_po_dir;
    int32_t uel_q3_dir[16];   int n_uel_q3_dir;
    int32_t uel_q2_dir[20];   int n_uel_q2_dir;
    int32_t uel_q1_dir[20];   int n_uel_q1_dir;
    int32_t nat_rank_uids[64]; int n_nat_ranks;
    int32_t eps_uids[2];
    EraUefaClubCoeffEntry club_coeffs[ERA_MAX_CLUB_COEFFS];
    int n_club_coeffs;
};

struct EraFifaEntry {
    int32_t nat_uid;
    int16_t fm06_pts;
};

struct EraFifaInitTable {
    bool    loaded;
    EraFifaEntry nations[ERA_MAX_FIFA_NATIONS];
    int     n_nations;
    bool    has_nl_tiers;
    int32_t nl_tier_a[16]; int n_nl_a;
    int32_t nl_tier_b[16]; int n_nl_b;
    int32_t nl_tier_c[16]; int n_nl_c;
    int32_t nl_tier_d[8];  int n_nl_d;
};

static EraConfig g_era = {
    "2024_25", "2024/25", 2024u,
    true, true, true, true, 20260701u, false, 2.80f,
    L"", "", L"", false
};

static EraConfig          g_era_profiles[ERA_MAX_PROFILES] = {};
static int                g_era_profile_count              = 0;
static int                g_era_active_idx                 = 0;
static bool               g_era_initialized                = false;
static std::atomic<bool>  g_era_save_locked{ false };
static std::atomic<uint16_t> g_era_applied_exe_year{ 2024u };
static wchar_t            g_era_exe_dir_w[MAX_PATH]        = {};
static size_t             g_era_exe_dir_len                = 0u;
static wchar_t            g_era_base_db_norm_w[MAX_PATH]   = {};
static size_t             g_era_base_db_norm_len           = 0u;
static wchar_t            g_era_base_data_norm_w[MAX_PATH] = {};
static size_t             g_era_base_data_norm_len         = 0u;
static wchar_t            g_era_base_gfx_norm_w[MAX_PATH]  = {};
static size_t             g_era_base_gfx_norm_len          = 0u;
static EraUefaS1Table     g_era_uefa_s1                    = {};
static EraFifaInitTable   g_era_fifa_init                  = {};
static SRWLOCK            g_era_srw                        = SRWLOCK_INIT;
static char               g_era_loaded_srv_profile[32]     = {};
static char               g_era_loaded_cli_profile[32]     = {};
static std::atomic<uint32_t> g_era_profile_gen{ 1u };
static std::atomic<uint32_t> g_era_db_reloads{ 0u };

// Per-profile-generation deduplicated logging for ERA_DB_REDIR (prevents log flood on pl_hist seeks)
static constexpr int ERA_REDIR_LOG_CAP = 32;
static wchar_t       g_era_redir_logged[ERA_REDIR_LOG_CAP][96] = {};
static uint32_t      g_era_redir_logged_gen = 0u;
static int           g_era_redir_logged_cnt = 0;
static SRWLOCK       g_era_redir_log_srw    = SRWLOCK_INIT;

static inline void era_note_db_loaded(bool is_client, const char* profile_id) {
    if (!profile_id || !profile_id[0]) return;
    AcquireSRWLockExclusive(&g_era_srw);
    char* dst = is_client ? g_era_loaded_cli_profile : g_era_loaded_srv_profile;
    strncpy(dst, profile_id, 31);
    dst[31] = '\0';
    ReleaseSRWLockExclusive(&g_era_srw);
}

static inline bool era_get_active_db_dir_a(char* out, size_t cap) {
    if (!out || cap < 4u) return false;
    out[0] = '\0';
    AcquireSRWLockShared(&g_era_srw);
    if (!g_era.db_dir_w[0]) {
        ReleaseSRWLockShared(&g_era_srw);
        return false;
    }
    int n = WideCharToMultiByte(CP_ACP, 0, g_era.db_dir_w, -1, out, static_cast<int>(cap), nullptr, nullptr);
    ReleaseSRWLockShared(&g_era_srw);
    return (n > 1 && out[0] != '\0');
}

static inline bool era_get_active_db_dir_w(wchar_t* out, size_t cap) {
    if (!out || cap < 4u) return false;
    out[0] = L'\0';
    AcquireSRWLockShared(&g_era_srw);
    if (!g_era.db_dir_w[0]) {
        ReleaseSRWLockShared(&g_era_srw);
        return false;
    }
    wcsncpy(out, g_era.db_dir_w, cap - 1u);
    out[cap - 1u] = L'\0';
    ReleaseSRWLockShared(&g_era_srw);
    return out[0] != L'\0';
}

// Telemetry counters for automated verification & diagnostics
static std::atomic<uint32_t> g_era_db_redirects{ 0u };
static std::atomic<uint32_t> g_era_gfx_redirects{ 0u };
static std::atomic<uint32_t> g_era_gfx_virtual_scans{ 0u };
static std::atomic<uint32_t> g_era_face_overrides{ 0u };
static std::atomic<uint32_t> g_era_year_switches{ 0u };
static std::atomic<uint32_t> g_era_save_locks_written{ 0u };
static std::atomic<uint32_t> g_era_save_locks_loaded{ 0u };
static std::atomic<uint32_t> g_era_legacy_2024_restores{ 0u };

static void era_face_index_invalidate();

// =============================================================================
// 1. Inline Era Accessors (Zero-Overhead Fast Getters for All Modules)
// =============================================================================
static inline uint16_t era_start_year()              { return g_era.start_year ? g_era.start_year : 2024u; }
static inline uint16_t era_season2_year()            { return static_cast<uint16_t>(era_start_year() + 1u); }
static inline uint16_t era_prev_year()               { return static_cast<uint16_t>(era_start_year() - 1u); }
static inline uint16_t era_stale_age_birth_cutoff()  { return static_cast<uint16_t>(era_start_year() - 43u); }
static inline uint16_t era_list_b_birth_cutoff()     { return static_cast<uint16_t>(era_start_year() - 21u); }
static inline bool     era_is_modern_formats()       { return g_era.modern_formats; }
static inline bool     era_is_modern_subs()          { return era_is_modern_subs_live(); }
static inline bool     era_is_et_bonus_sub_enabled() { return era_is_et_bonus_sub_live(); }
static inline bool     era_is_var_enabled()          { return g_era.var_enabled; }
static inline bool     era_is_nations_league_enabled(){ return g_era.nations_league_enabled; }
static inline bool     era_is_default_2024() {
    return (g_era.start_year == 2024u &&
            g_era.db_dir_w[0] == L'\0' &&
            _stricmp(g_era.profile_id, "2024_25") == 0);
}
static inline int      era_profile_count()           { return g_era_profile_count; }
static inline int      era_active_profile_idx()      { return g_era_active_idx; }
static inline bool     era_is_save_locked()          { return g_era_save_locked.load(std::memory_order_acquire); }
static inline const EraConfig* era_get_profile(int idx) {
    return (idx >= 0 && idx < g_era_profile_count) ? &g_era_profiles[idx] : &g_era;
}

static inline bool era_uefa_s1_has_ucl_uid(int32_t cuid) {
    if (!g_era_uefa_s1.loaded || cuid <= 0) return false;
    for (int i = 0; i < g_era_uefa_s1.n_ucl_direct; ++i) if (g_era_uefa_s1.ucl_direct[i] == cuid) return true;
    for (int i = 0; i < g_era_uefa_s1.n_ucl_po_cp;  ++i) if (g_era_uefa_s1.ucl_po_cp[i]  == cuid) return true;
    for (int i = 0; i < g_era_uefa_s1.n_ucl_q3_lp;  ++i) if (g_era_uefa_s1.ucl_q3_lp[i]  == cuid) return true;
    for (int i = 0; i < g_era_uefa_s1.n_ucl_q2_cp;  ++i) if (g_era_uefa_s1.ucl_q2_cp[i]  == cuid) return true;
    for (int i = 0; i < g_era_uefa_s1.n_ucl_q2_lp;  ++i) if (g_era_uefa_s1.ucl_q2_lp[i]  == cuid) return true;
    for (int i = 0; i < g_era_uefa_s1.n_ucl_q1_cp;  ++i) if (g_era_uefa_s1.ucl_q1_cp[i]  == cuid) return true;
    return false;
}

static inline bool era_uefa_s1_has_uel_uid(int32_t cuid) {
    if (!g_era_uefa_s1.loaded || cuid <= 0) return false;
    for (int i = 0; i < g_era_uefa_s1.n_uel_direct; ++i) if (g_era_uefa_s1.uel_direct[i] == cuid) return true;
    for (int i = 0; i < g_era_uefa_s1.n_uel_po_dir; ++i) if (g_era_uefa_s1.uel_po_dir[i] == cuid) return true;
    for (int i = 0; i < g_era_uefa_s1.n_uel_q3_dir; ++i) if (g_era_uefa_s1.uel_q3_dir[i] == cuid) return true;
    for (int i = 0; i < g_era_uefa_s1.n_uel_q2_dir; ++i) if (g_era_uefa_s1.uel_q2_dir[i] == cuid) return true;
    for (int i = 0; i < g_era_uefa_s1.n_uel_q1_dir; ++i) if (g_era_uefa_s1.uel_q1_dir[i] == cuid) return true;
    return false;
}

static inline int era_uefa_s1_lookup_nat_rank(int32_t nat_uid) {
    if (!g_era_uefa_s1.loaded || g_era_uefa_s1.n_nat_ranks <= 0) return 0;
    for (int i = 0; i < g_era_uefa_s1.n_nat_ranks; ++i) {
        if (g_era_uefa_s1.nat_rank_uids[i] == nat_uid) return i + 1;
    }
    return 0;
}

static inline int32_t era_uefa_s1_lookup_club_coeff_x1000(int32_t club_uid) {
    if (!g_era_uefa_s1.loaded || g_era_uefa_s1.n_club_coeffs <= 0 || club_uid <= 0) return -1;
    for (int i = 0; i < g_era_uefa_s1.n_club_coeffs; ++i) {
        if (g_era_uefa_s1.club_coeffs[i].club_uid == club_uid) {
            return g_era_uefa_s1.club_coeffs[i].coeff_x1000;
        }
    }
    return -1;
}

static inline int16_t era_fifa_lookup_pts(int32_t nat_uid) {
    if (!g_era_fifa_init.loaded || g_era_fifa_init.n_nations <= 0) return -1;
    for (int i = 0; i < g_era_fifa_init.n_nations; ++i) {
        if (g_era_fifa_init.nations[i].nat_uid == nat_uid) {
            return g_era_fifa_init.nations[i].fm06_pts;
        }
    }
    return -1;
}

// =============================================================================
// 2. Exact 60-Site Runtime .text Year Switcher + 0x0132A6EC Static Date Refresh
// =============================================================================
// Binary-verified against fm.exe (6.0.2f72973) & fm2006_2024.exe:
//   53x (y0 + 0), 5x (y0 + 1), 1x (y0 + 2), 1x (y0 - 1).
//   Intentionally EXCLUDES the 3 stock Liverpool 2005 UCL QR1 sites
//   (0x00B6528E, 0x00B6561C, 0x00B659CC) so Season 1 skips the 2005 hack.
struct EraExeYearSite {
    uintptr_t va;
    uint8_t   size_bytes; // 2 or 4
    int8_t    year_off;   // -1, 0, +1, +2
};

static constexpr int ERA_EXE_YEAR_SITE_COUNT = 63;
static constexpr EraExeYearSite kEraExeYearSites[ERA_EXE_YEAR_SITE_COUNT] = {
    { 0x00464299u, 4u, +0 },
    { 0x0082E9E8u, 4u, +1 },
    { 0x0082EA4Cu, 4u, +0 },
    { 0x0082F75Du, 2u, +0 },
    { 0x008316D7u, 2u, +0 },
    { 0x00AD012Fu, 4u, +1 },
    { 0x00AD0136u, 4u, +0 },
    { 0x00AD017Bu, 2u, +1 },
    { 0x00AD019Au, 2u, +0 },
    { 0x00AD08D1u, 4u, +0 },
    { 0x00AD0C42u, 2u, +0 },
    { 0x00ACF818u, 2u, +0 },
    { 0x00AE357Au, 4u, +0 },
    { 0x00AC2F6Du, 2u, +0 },
    { 0x00AC3027u, 4u, +0 },
    { 0x006B48DDu, 4u, +0 },
    { 0x00B01F81u, 2u, +0 },
    { 0x00B01F87u, 4u, +0 },
    { 0x00AF3696u, 4u, +0 },
    { 0x00AF45D1u, 2u, +0 },
    { 0x00AF4DC5u, 2u, -1 },
    { 0x00AF4E1Eu, 4u, +0 },
    { 0x00AF501Au, 2u, +0 },
    { 0x0069FB7Cu, 2u, +0 },
    { 0x004045D7u, 4u, +0 },
    { 0x0040461Bu, 2u, +0 },
    { 0x00404624u, 2u, +0 },
    { 0x0040462Bu, 2u, +1 },
    { 0x00A3A5A3u, 4u, +0 },
    { 0x00A3A5D5u, 4u, +0 },
    { 0x00A3ACD5u, 4u, +0 },
    { 0x00A3ACF5u, 4u, +0 },
    { 0x007C9745u, 4u, +0 },
    { 0x006A3055u, 4u, +0 },
    { 0x00589E87u, 2u, +0 },
    { 0x00408A2Eu, 4u, +0 },
    { 0x00408D06u, 4u, +0 },
    { 0x006B746Cu, 4u, +0 },
    { 0x006EA77Eu, 4u, +0 },
    { 0x006EA7D2u, 4u, +0 },
    { 0x006F84AEu, 4u, +0 },
    { 0x007C3987u, 4u, +0 },
    { 0x007C3A32u, 4u, +0 },
    { 0x00B64F8Au, 4u, +0 },
    { 0x00B64FE5u, 4u, +0 },
    { 0x00B65038u, 4u, +0 },
    { 0x00B6508Bu, 4u, +0 },
    { 0x00B68F49u, 2u, +0 },
    { 0x00B691DAu, 2u, +0 },
    { 0x00B6AF2Fu, 2u, +0 },
    { 0x00B600F7u, 2u, +0 },
    { 0x00B63AB5u, 2u, +0 },
    { 0x00B66442u, 2u, +0 },
    { 0x00B69002u, 2u, +0 },
    { 0x00B6EBF1u, 2u, +0 },
    { 0x00C1F565u, 2u, +0 },
    { 0x00AD3B57u, 2u, +0 },
    { 0x00774B00u, 2u, +0 },
    { 0x00774B0Du, 2u, +1 },
    { 0x00774B2Fu, 2u, +2 },
    // Transfers -> History season dropdown floor ("tctp" 0x00529967 push 2005 + 0x006B4885/0x006B4897):
    // eliminates phantom empty Season 2005/06..pre-start dropdown entries in ALL eras (1999..2026+)!
    { 0x00529968u, 4u, +0 },
    { 0x006B488Du, 2u, -1 },
    { 0x006B489Eu, 4u, +0 },
};

static constexpr uintptr_t VA_ERA_REF_DATE_OBJ   = 0x0132A6ECu; // SI_DATE(Jun 1, y0)
static constexpr uintptr_t VA_ERA_REF_DATE_GUARD = 0x0132A6F8u; // bit 1 = initialized flag at 0x006F849B

// Binary-verified International Tournament Cycle Floor Sites (delta < 0 eras, e.g. 1999/00 delta = -6!):
// Stock fm.exe (6.0.2f72973) embeds hardcoded 2002..2005 year floors in international comp vtbl[+0x150]
// and constructors. When start_year < 2005 (e.g. 1999/00), lowering ONLY these floors unlocks real
// Euro 2000, WC 2002, AFCON 2000/2002, Asian Cup 2000, Gold Cup 2000/2002, Confed 2001/2003,
// Olympics 2000, OFC Nations 2000, Euro U-21 2000, and Euro U-19 2000!
// For ALL start_year >= 2005 (2005/06..2026/27), stock values are preserved 100% verbatim (ZERO regression)!
struct EraIntlCycleYearSite {
    uintptr_t va;
    uint8_t   size_bytes;   // 2 or 4
    uint16_t  stock_val;    // Stock fm.exe value (used for start_year >= 2005)
    int8_t    pre05_off;    // Value for start_year < 2005: target_y0 + pre05_off (capped <= stock_val)
    const char* label;
};

static constexpr int ERA_INTL_CYCLE_SITE_COUNT = 18;
static constexpr EraIntlCycleYearSite kEraIntlCycleYearSites[ERA_INTL_CYCLE_SITE_COUNT] = {
    // General international vtbl[+0x150] activation & constructor cycle floors (5 sites)
    { 0x00C04C42u, 2u, 2005u,  +0, "vtbl[+0x150] WC/Euro/AFCON/Confed/EuroU19 (yr > floor)" },
    { 0x00C276C7u, 2u, 2004u,  -1, "vtbl[+0x150] OFC/Intertoto/OlyQ (yr >= floor)" },
    { 0x00C20617u, 2u, 2005u,  +0, "vtbl[+0x150] OlySAQ/OFCClub (yr >= floor)" },
    { 0x00C27741u, 2u, 2003u,  +1, "CONCACAF Gold Cup (145509) ctor base_year (2000)" },
    { 0x00C26E62u, 2u, 2002u,  +1, "OFC Nations Cup (129986) ctor base_year (2000)" },

    // WC_ASIA (100102, vt=0x0115FB14) — ALL 6 >2003 format-branch sites strictly paired!
    // Prevents split-brain where s69 (0x00C429AE) took the <=2003 mid-campaign stub (no Stage 0)
    // while setup_stage2 (0x00C4079B) took the >2003 branch (calling 0x00AC73D0 -> NULL -> 0x00B3E6E8 crash)!
    { 0x00C429B5u, 2u, 2003u,  -1, "WC_ASIA:s69 setup_comp (0x00C429AE cmp [esi+9C], 2003)" },
    { 0x00C4079Du, 2u, 2003u,  -1, "WC_ASIA::setup_stage2 (0x00C4079B cmp ax, 2003)" },
    { 0x00C4094Fu, 2u, 2003u,  -1, "WC_ASIA::stage_helper (0x00C40948 cmp [ebp+9C], 2003)" },
    { 0x00C38D3Eu, 2u, 2003u,  -1, "WC_ASIA:s108 get_stage_settings #1 (0x00C38D3C)" },
    { 0x00C38DD7u, 2u, 2003u,  -1, "WC_ASIA:s108 get_stage_settings #2 (0x00C38DD0)" },
    { 0x00C43865u, 2u, 2003u,  -1, "WC_ASIA:s71 stage_finished (0x00C43863)" },
    // Stock FM 2006 hardcoded 2003-2005 in-progress fixture injector (disable via unreachable 1990 for start_year < 2005)
    { 0x00C38F4Au, 2u, 2003u, -10, "WC_ASIA:s85 stock-2005 fixture inject (disable <2005)" },

    // WC_AFRICA (100101, vt=0x0115FDCC) — ALL 4 >2003 format-branch sites strictly paired!
    { 0x00C4293Du, 2u, 2003u,  -1, "WC_AFRICA:s69 setup_comp (0x00C42936 cmp [esi+9C], 2003)" },
    { 0x00C38487u, 2u, 2003u,  -1, "WC_AFRICA::get_team_cnt (0x00C38480 cmp [ecx+9C], 2003)" },
    { 0x00C3FFB7u, 2u, 2003u,  -1, "WC_AFRICA::setup_fresh (0x00C3FFB0 cmp [esi+9C], 2003)" },
    { 0x00C45BB4u, 2u, 2003u,  -1, "WC_AFRICA:s71 stage_finished (0x00C45BB2 cmp ax, 2003)" },
    { 0x00C37277u, 2u, 2003u, -10, "WC_AFRICA:s85 stock-2005 fixture inject (disable <2005)" },

    // WC_SOUTH_AMERICA (100103, vt=0x0115F5A4) — stock-2005 fixture injector (disable <2005)
    { 0x00C3D5C7u, 2u, 2003u, -10, "WC_SOUTH_AMERICA:s85 stock-2005 fixture inject (disable <2005)" },
};

// Pure invariant verifier: confirms ALL WC_ASIA (6/6) and WC_AFRICA (4/4) >floor sites share the exact
// same threshold (zero split-brain between setup_comp s69 and stage2/s71/s108), and that all 3 s85
// stock-2005 fixture injectors are unreachable (< target_y0) for pre-2005 eras or exact 2003 for >=2005.
static inline int era_verify_wc_intl_year_symmetry_pure(const uint8_t* img, size_t img_size,
                                                        uintptr_t base_va, uint16_t target_y0) {
    if (!img) return -1;
    auto rd16 = [&](uintptr_t va, uint16_t& out) -> bool {
        if (va < base_va || static_cast<size_t>(va - base_va) + 2u > img_size) return false;
        memcpy(&out, img + static_cast<size_t>(va - base_va), 2u);
        return true;
    };
    static const uintptr_t kAsiaBranch[6] = {
        0x00C429B5u, 0x00C4079Du, 0x00C4094Fu, 0x00C38D3Eu, 0x00C38DD7u, 0x00C43865u
    };
    static const uintptr_t kAfricaBranch[4] = {
        0x00C4293Du, 0x00C38487u, 0x00C3FFB7u, 0x00C45BB4u
    };
    static const uintptr_t kStockInject[3] = {
        0x00C38F4Au, 0x00C37277u, 0x00C3D5C7u
    };
    uint16_t a0 = 0u, f0 = 0u;
    if (!rd16(kAsiaBranch[0], a0) || !rd16(kAfricaBranch[0], f0)) return -2;
    for (int i = 1; i < 6; ++i) {
        uint16_t v = 0u;
        if (!rd16(kAsiaBranch[i], v) || v != a0) return -10 - i;
    }
    for (int i = 1; i < 4; ++i) {
        uint16_t v = 0u;
        if (!rd16(kAfricaBranch[i], v) || v != f0) return -20 - i;
    }
    if (target_y0 < 2005u) {
        if (a0 >= target_y0 || f0 >= target_y0) return -30;
        for (int i = 0; i < 3; ++i) {
            uint16_t v = 0u;
            if (!rd16(kStockInject[i], v) || v >= target_y0) return -40 - i;
        }
    } else {
        if (a0 != 2003u || f0 != 2003u) return -50;
        for (int i = 0; i < 3; ++i) {
            uint16_t v = 0u;
            if (!rd16(kStockInject[i], v) || v != 2003u) return -60 - i;
        }
    }
    return 0;
}

static inline uint16_t era_compute_intl_cycle_site_val_pure(const EraIntlCycleYearSite& s, uint16_t target_y0) {
    if (target_y0 >= 2005u) return s.stock_val;
    int32_t v = static_cast<int32_t>(target_y0) + static_cast<int32_t>(s.pre05_off);
    if (v > static_cast<int32_t>(s.stock_val)) v = static_cast<int32_t>(s.stock_val);
    if (v < 1990) v = 1990;
    return static_cast<uint16_t>(v);
}

static inline int era_apply_intl_cycle_table_to_buf_pure(uint8_t* img, size_t img_size,
                                                         uintptr_t base_va, uint16_t target_y0) {
    if (!img || target_y0 < 1990u || target_y0 > 2150u) return -1;
    int patched = 0;
    for (int i = 0; i < ERA_INTL_CYCLE_SITE_COUNT; ++i) {
        const auto& s = kEraIntlCycleYearSites[i];
        if (s.va < base_va) return -2;
        size_t off = static_cast<size_t>(s.va - base_va);
        if (off + s.size_bytes > img_size) return -3;
        uint32_t cur = 0u;
        if (s.size_bytes == 4u) memcpy(&cur, img + off, 4u);
        else { uint16_t v16 = 0u; memcpy(&v16, img + off, 2u); cur = v16; }
        if (cur < 1990u || cur > 2155u) return -4;
        uint16_t nv = era_compute_intl_cycle_site_val_pure(s, target_y0);
        if (s.size_bytes == 4u) { uint32_t nv32 = nv; memcpy(img + off, &nv32, 4u); }
        else memcpy(img + off, &nv, 2u);
        ++patched;
    }
    return patched;
}

static inline int era_apply_intl_cycle_sites_live(uint16_t target_y0) {
    if (!g_in_fm2006_host || target_y0 < 1990u || target_y0 > 2150u) return 0;
    int patched = 0;
    HANDLE hProc = GetCurrentProcess();
    for (int i = 0; i < ERA_INTL_CYCLE_SITE_COUNT; ++i) {
        const auto& s = kEraIntlCycleYearSites[i];
        uint16_t cur = *reinterpret_cast<const uint16_t*>(s.va);
        if (cur < 1990u || cur > 2155u) continue;
        uint16_t want = era_compute_intl_cycle_site_val_pure(s, target_y0);
        if (cur == want) { ++patched; continue; }
        void* addr = reinterpret_cast<void*>(s.va);
        DWORD old_prot = 0u;
        if (VirtualProtect(addr, 2u, PAGE_EXECUTE_READWRITE, &old_prot)) {
            *reinterpret_cast<uint16_t*>(s.va) = want;
            VirtualProtect(addr, 2u, old_prot, &old_prot);
            FlushInstructionCache(hProc, addr, 2u);
            ++patched;
        }
    }
    // Keep HOST_SELECTOR 131306 (0x00B53076) synced: 2001 (odd Confed Cup) for classic eras (<2024), 2000 for NL (>=2024)!
    uint32_t cur_hs = *reinterpret_cast<const uint32_t*>(0x00B53076u);
    if (cur_hs == 2000u || cur_hs == 2001u) {
        uint32_t want_hs = (target_y0 < 2024u) ? 2001u : (g_era.nations_league_enabled ? 2000u : 2001u);
        if (cur_hs != want_hs) {
            void* addr = reinterpret_cast<void*>(0x00B53076u);
            DWORD old_prot = 0u;
            if (VirtualProtect(addr, 4u, PAGE_EXECUTE_READWRITE, &old_prot)) {
                *reinterpret_cast<uint32_t*>(0x00B53076u) = want_hs;
                VirtualProtect(addr, 4u, old_prot, &old_prot);
                FlushInstructionCache(hProc, addr, 4u);
            }
        }
    }
    return patched;
}

// Pure unit-testable helper: applies all 60 year immediates to an arbitrary image buffer
static inline int era_apply_year_table_to_buf_pure(uint8_t* img, size_t img_size,
                                                   uintptr_t base_va, uint16_t target_y0) {
    if (!img || target_y0 < 1990u || target_y0 > 2150u) return -1;
    int patched = 0;
    for (int i = 0; i < ERA_EXE_YEAR_SITE_COUNT; ++i) {
        const auto& s = kEraExeYearSites[i];
        if (s.va < base_va) return -2;
        size_t off = static_cast<size_t>(s.va - base_va);
        if (off + s.size_bytes > img_size) return -3;
        uint32_t cur = 0u;
        if (s.size_bytes == 4u) memcpy(&cur, img + off, 4u);
        else { uint16_t v16 = 0u; memcpy(&v16, img + off, 2u); cur = v16; }
        if (cur < 1990u || cur > 2155u) return -4; // safety guard: unexpected instruction bytes
        uint32_t nv = static_cast<uint32_t>(static_cast<int32_t>(target_y0) + static_cast<int32_t>(s.year_off));
        if (s.size_bytes == 4u) memcpy(img + off, &nv, 4u);
        else { uint16_t nv16 = static_cast<uint16_t>(nv); memcpy(img + off, &nv16, 2u); }
        ++patched;
    }
    return patched;
}

// Live process 63-site switcher: always ensures the 3 Transfers->History sites match target_y0 even on default 2024 boot!
static inline int era_apply_exe_year_table(uint16_t target_y0) {
    if (target_y0 < 1990u || target_y0 > 2150u) return 0;
    if (g_in_fm2006_host && g_era_applied_exe_year.load(std::memory_order_acquire) == target_y0) {
        // Still verify the 3 Transfers->History season-floor sites (indices 60..62) on default 2024 boot!
        uint32_t cur_th = *reinterpret_cast<const uint32_t*>(0x00529968u);
        if (cur_th == static_cast<uint32_t>(target_y0)) return 0;
    } else if (!g_in_fm2006_host && g_era_applied_exe_year.load(std::memory_order_acquire) == target_y0) {
        return 0;
    }
    if (!g_in_fm2006_host) {
        g_era_applied_exe_year.store(target_y0, std::memory_order_release);
        g_era_year_switches.fetch_add(1u, std::memory_order_relaxed);
        return ERA_EXE_YEAR_SITE_COUNT;
    }

    // Pre-validate all 60 sites before mutating a single byte
    for (int i = 0; i < ERA_EXE_YEAR_SITE_COUNT; ++i) {
        const auto& s = kEraExeYearSites[i];
        uint32_t cur = 0u;
        if (s.size_bytes == 4u) cur = *reinterpret_cast<const uint32_t*>(s.va);
        else cur = *reinterpret_cast<const uint16_t*>(s.va);
        if (cur < 1990u || cur > 2155u) {
            log_newgame_diag("ERA_YEAR_SWITCH ABORT: site #%d VA=0x%08X unexpected val=%u",
                             i, static_cast<unsigned>(s.va), static_cast<unsigned>(cur));
            return -1;
        }
    }

    int patched = 0;
    HANDLE hProc = GetCurrentProcess();
    for (int i = 0; i < ERA_EXE_YEAR_SITE_COUNT; ++i) {
        const auto& s = kEraExeYearSites[i];
        void* addr = reinterpret_cast<void*>(s.va);
        DWORD old_prot = 0u;
        if (!VirtualProtect(addr, s.size_bytes, PAGE_EXECUTE_READWRITE, &old_prot)) continue;
        uint32_t nv = static_cast<uint32_t>(static_cast<int32_t>(target_y0) + static_cast<int32_t>(s.year_off));
        if (s.size_bytes == 4u) *reinterpret_cast<uint32_t*>(s.va) = nv;
        else *reinterpret_cast<uint16_t*>(s.va) = static_cast<uint16_t>(nv);
        VirtualProtect(addr, s.size_bytes, old_prot, &old_prot);
        FlushInstructionCache(hProc, addr, s.size_bytes);
        ++patched;
    }

    // Clear the static once-guard bit 1 at 0x0132A6F8 so 0x006F849B re-initializes
    // SI_DATE at 0x0132A6EC with Jun 1, target_y0 on next reference-date query!
    MEMORY_BASIC_INFORMATION mbi{};
    if (VirtualQuery(reinterpret_cast<const void*>(VA_ERA_REF_DATE_GUARD), &mbi, sizeof(mbi)) &&
        mbi.State == MEM_COMMIT && (mbi.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE))) {
        volatile uint32_t* gptr = reinterpret_cast<volatile uint32_t*>(VA_ERA_REF_DATE_GUARD);
        *gptr = (*gptr) & ~2u;
    }

    g_era_applied_exe_year.store(target_y0, std::memory_order_release);
    g_era_year_switches.fetch_add(1u, std::memory_order_relaxed);
    int intl_patched = era_apply_intl_cycle_sites_live(target_y0);
    log_newgame_diag("ERA_YEAR_SWITCH: applied %d/%d .text sites + %d/%d intl-cycle sites -> start_year=%u (0x0132A6F8 guard refreshed)",
                     patched, ERA_EXE_YEAR_SITE_COUNT, intl_patched, ERA_INTL_CYCLE_SITE_COUNT, static_cast<unsigned>(target_y0));
    return patched;
}

// =============================================================================
// 3. Profile INI / External Data Loaders (uefa_s1_entrants.ini, fifa_ranking_init.ini)
// =============================================================================
static inline void era_norm_wpath_lower(const wchar_t* src, wchar_t* dst, size_t cap) {
    if (!src || !dst || cap == 0u) return;
    size_t i = 0u;
    for (; src[i] && i + 1u < cap; ++i) {
        wchar_t c = src[i];
        if (c == L'/') c = L'\\';
        else if (c >= L'A' && c <= L'Z') c = static_cast<wchar_t>(c + (L'a' - L'A'));
        else if (c >= 0x80u) c = static_cast<wchar_t>(towlower(c));
        dst[i] = c;
    }
    while (i > 0u && dst[i - 1u] == L'\\') --i;
    dst[i] = L'\0';
}

static inline int era_parse_csv_i32(const char* s, int32_t* dst, int max_n) {
    if (!s || !dst || max_n <= 0) return 0;
    int n = 0;
    const char* p = s;
    while (*p && n < max_n) {
        while (*p == ' ' || *p == '\t' || *p == ',' || *p == ';' || *p == '\r' || *p == '\n') ++p;
        if (!*p) break;
        char* endp = nullptr;
        long v = strtol(p, &endp, 10);
        if (endp == p) break;
        if (v > 0) dst[n++] = static_cast<int32_t>(v);
        p = endp;
    }
    return n;
}

static inline uint32_t era_parse_yyyymmdd(const char* s, uint32_t fallback) {
    if (!s || !s[0]) return fallback;
    int y = 0, m = 0, d = 0;
    if (sscanf(s, "%d-%d-%d", &y, &m, &d) == 3 && y >= 1990 && y <= 2150 && m >= 1 && m <= 12 && d >= 1 && d <= 31) {
        return static_cast<uint32_t>(y * 10000 + m * 100 + d);
    }
    return fallback;
}

static void era_load_profile_side_tables(const EraConfig& cfg) {
    memset(&g_era_uefa_s1, 0, sizeof(g_era_uefa_s1));
    memset(&g_era_fifa_init, 0, sizeof(g_era_fifa_init));
    if (!cfg.db_dir_w[0]) return; // default 2024_25 uses compiled-in tables

    // 1. Optional uefa_s1_entrants.ini
    wchar_t uefa_ini_w[MAX_PATH] = {};
    _snwprintf(uefa_ini_w, MAX_PATH - 1, L"%ls\\uefa_s1_entrants.ini", cfg.db_dir_w);
    if (GetFileAttributesW(uefa_ini_w) != INVALID_FILE_ATTRIBUTES) {
        char uefa_ini_a[MAX_PATH] = {};
        WideCharToMultiByte(CP_ACP, 0, uefa_ini_w, -1, uefa_ini_a, MAX_PATH, nullptr, nullptr);
        char buf[4096] = {};
        g_era_uefa_s1.season_year = static_cast<uint16_t>(GetPrivateProfileIntA("Meta", "season_year", cfg.start_year, uefa_ini_a));
        if (GetPrivateProfileStringA("UCL", "direct", "", buf, sizeof(buf), uefa_ini_a) > 0)
            g_era_uefa_s1.n_ucl_direct = era_parse_csv_i32(buf, g_era_uefa_s1.ucl_direct, 40);
        if (GetPrivateProfileStringA("UCL", "po_cp", "", buf, sizeof(buf), uefa_ini_a) > 0)
            g_era_uefa_s1.n_ucl_po_cp = era_parse_csv_i32(buf, g_era_uefa_s1.ucl_po_cp, 16);
        if (GetPrivateProfileStringA("UCL", "q3_lp", "", buf, sizeof(buf), uefa_ini_a) > 0)
            g_era_uefa_s1.n_ucl_q3_lp = era_parse_csv_i32(buf, g_era_uefa_s1.ucl_q3_lp, 16);
        if (GetPrivateProfileStringA("UCL", "q2_cp", "", buf, sizeof(buf), uefa_ini_a) > 0)
            g_era_uefa_s1.n_ucl_q2_cp = era_parse_csv_i32(buf, g_era_uefa_s1.ucl_q2_cp, 24);
        if (GetPrivateProfileStringA("UCL", "q2_lp", "", buf, sizeof(buf), uefa_ini_a) > 0)
            g_era_uefa_s1.n_ucl_q2_lp = era_parse_csv_i32(buf, g_era_uefa_s1.ucl_q2_lp, 16);
        if (GetPrivateProfileStringA("UCL", "q1_cp", "", buf, sizeof(buf), uefa_ini_a) > 0)
            g_era_uefa_s1.n_ucl_q1_cp = era_parse_csv_i32(buf, g_era_uefa_s1.ucl_q1_cp, 40);
        if (GetPrivateProfileStringA("UEL", "direct", "", buf, sizeof(buf), uefa_ini_a) > 0)
            g_era_uefa_s1.n_uel_direct = era_parse_csv_i32(buf, g_era_uefa_s1.uel_direct, 20);
        if (GetPrivateProfileStringA("UEL", "po_dir", "", buf, sizeof(buf), uefa_ini_a) > 0)
            g_era_uefa_s1.n_uel_po_dir = era_parse_csv_i32(buf, g_era_uefa_s1.uel_po_dir, 20);
        if (GetPrivateProfileStringA("UEL", "q3_dir", "", buf, sizeof(buf), uefa_ini_a) > 0)
            g_era_uefa_s1.n_uel_q3_dir = era_parse_csv_i32(buf, g_era_uefa_s1.uel_q3_dir, 16);
        if (GetPrivateProfileStringA("UEL", "q2_dir", "", buf, sizeof(buf), uefa_ini_a) > 0)
            g_era_uefa_s1.n_uel_q2_dir = era_parse_csv_i32(buf, g_era_uefa_s1.uel_q2_dir, 20);
        if (GetPrivateProfileStringA("UEL", "q1_dir", "", buf, sizeof(buf), uefa_ini_a) > 0)
            g_era_uefa_s1.n_uel_q1_dir = era_parse_csv_i32(buf, g_era_uefa_s1.uel_q1_dir, 20);
        if (GetPrivateProfileStringA("NatRank", "order", "", buf, sizeof(buf), uefa_ini_a) > 0)
            g_era_uefa_s1.n_nat_ranks = era_parse_csv_i32(buf, g_era_uefa_s1.nat_rank_uids, 64);
        if (GetPrivateProfileStringA("NatRank", "eps", "", buf, sizeof(buf), uefa_ini_a) > 0) {
            int32_t tmp[4] = {};
            if (era_parse_csv_i32(buf, tmp, 4) >= 2) {
                g_era_uefa_s1.eps_uids[0] = tmp[0];
                g_era_uefa_s1.eps_uids[1] = tmp[1];
            }
        }
        // Parse [ClubCoeff] key=val pairs (e.g. 1736=143500)
        static char cc_sec[24576];
        DWORD cc_len = GetPrivateProfileSectionA("ClubCoeff", cc_sec, sizeof(cc_sec), uefa_ini_a);
        const char* cp = cc_sec;
        while (cc_len > 0 && *cp && g_era_uefa_s1.n_club_coeffs < ERA_MAX_CLUB_COEFFS) {
            const char* eq = strchr(cp, '=');
            if (eq) {
                int32_t cuid = static_cast<int32_t>(strtol(cp, nullptr, 10));
                int32_t val  = static_cast<int32_t>(strtol(eq + 1, nullptr, 10));
                if (cuid > 0 && val >= 0) {
                    g_era_uefa_s1.club_coeffs[g_era_uefa_s1.n_club_coeffs++] = { cuid, val };
                }
            }
            cp += strlen(cp) + 1;
        }
        g_era_uefa_s1.loaded = (g_era_uefa_s1.n_ucl_direct > 0 || g_era_uefa_s1.n_nat_ranks > 0 || g_era_uefa_s1.n_club_coeffs > 0);
        log_newgame_diag("ERA_PROFILE: loaded uefa_s1_entrants.ini (ucl_dir=%d uel_dir=%d nat_ranks=%d club_coeffs=%d)",
                         g_era_uefa_s1.n_ucl_direct, g_era_uefa_s1.n_uel_direct,
                         g_era_uefa_s1.n_nat_ranks, g_era_uefa_s1.n_club_coeffs);
    }

    // 2. Optional fifa_ranking_init.ini
    wchar_t fifa_ini_w[MAX_PATH] = {};
    _snwprintf(fifa_ini_w, MAX_PATH - 1, L"%ls\\fifa_ranking_init.ini", cfg.db_dir_w);
    if (GetFileAttributesW(fifa_ini_w) != INVALID_FILE_ATTRIBUTES) {
        char fifa_ini_a[MAX_PATH] = {};
        WideCharToMultiByte(CP_ACP, 0, fifa_ini_w, -1, fifa_ini_a, MAX_PATH, nullptr, nullptr);
        static char f_sec[16384];
        DWORD flen = GetPrivateProfileSectionA("FifaPoints", f_sec, sizeof(f_sec), fifa_ini_a);
        const char* fp = f_sec;
        while (flen > 0 && *fp && g_era_fifa_init.n_nations < ERA_MAX_FIFA_NATIONS) {
            const char* eq = strchr(fp, '=');
            if (eq) {
                int32_t nuid = static_cast<int32_t>(strtol(fp, nullptr, 10));
                int32_t pts  = static_cast<int32_t>(strtol(eq + 1, nullptr, 10));
                if (nuid > 0 && pts >= 50 && pts <= 1000) {
                    g_era_fifa_init.nations[g_era_fifa_init.n_nations++] = { nuid, static_cast<int16_t>(pts) };
                }
            }
            fp += strlen(fp) + 1;
        }
        char buf[2048] = {};
        if (GetPrivateProfileStringA("NationsLeague", "tier_a", "", buf, sizeof(buf), fifa_ini_a) > 0)
            g_era_fifa_init.n_nl_a = era_parse_csv_i32(buf, g_era_fifa_init.nl_tier_a, 16);
        if (GetPrivateProfileStringA("NationsLeague", "tier_b", "", buf, sizeof(buf), fifa_ini_a) > 0)
            g_era_fifa_init.n_nl_b = era_parse_csv_i32(buf, g_era_fifa_init.nl_tier_b, 16);
        if (GetPrivateProfileStringA("NationsLeague", "tier_c", "", buf, sizeof(buf), fifa_ini_a) > 0)
            g_era_fifa_init.n_nl_c = era_parse_csv_i32(buf, g_era_fifa_init.nl_tier_c, 16);
        if (GetPrivateProfileStringA("NationsLeague", "tier_d", "", buf, sizeof(buf), fifa_ini_a) > 0)
            g_era_fifa_init.n_nl_d = era_parse_csv_i32(buf, g_era_fifa_init.nl_tier_d, 8);
        g_era_fifa_init.has_nl_tiers = (g_era_fifa_init.n_nl_a == 16 && g_era_fifa_init.n_nl_b == 16 &&
                                        g_era_fifa_init.n_nl_c == 16 && g_era_fifa_init.n_nl_d >= 6);
        g_era_fifa_init.loaded = (g_era_fifa_init.n_nations > 0 || g_era_fifa_init.has_nl_tiers);
        log_newgame_diag("ERA_PROFILE: loaded fifa_ranking_init.ini (nations=%d nl_tiers=%d)",
                         g_era_fifa_init.n_nations, g_era_fifa_init.has_nl_tiers ? 1 : 0);
    }
}

// =============================================================================
// 4. Profile Discovery (data\db_profiles\*\db_profile.ini) & Active Selection
// =============================================================================
static bool era_parse_profile_ini(const wchar_t* ini_w, const wchar_t* dir_w, EraConfig& out) {
    memset(&out, 0, sizeof(out));
    char ini_a[MAX_PATH] = {};
    WideCharToMultiByte(CP_ACP, 0, ini_w, -1, ini_a, MAX_PATH, nullptr, nullptr);
    GetPrivateProfileStringA("Profile", "id", "", out.profile_id, sizeof(out.profile_id), ini_a);
    if (!out.profile_id[0]) return false;
    GetPrivateProfileStringA("Profile", "display_name", "", out.display_name, sizeof(out.display_name), ini_a);
    if (!out.display_name[0]) {
        strncpy(out.display_name, out.profile_id, sizeof(out.display_name) - 1);
        out.display_name[sizeof(out.display_name) - 1] = '\0';
        if (strlen(out.display_name) == 7u && out.display_name[4] == '_') {
            out.display_name[4] = '/';
        }
    }
    int sy = GetPrivateProfileIntA("Profile", "start_year", 2024, ini_a);
    if (sy < 1990 || sy > 2150) return false;
    out.start_year          = static_cast<uint16_t>(sy);
    out.modern_formats      = (GetPrivateProfileIntA("Profile", "modern_formats", (sy >= 2024 ? 1 : 0), ini_a) != 0);
    out.modern_subs_5in3    = (GetPrivateProfileIntA("Profile", "modern_subs_5in3", (sy >= 2020 ? 1 : 0), ini_a) != 0);
    out.var_enabled         = (GetPrivateProfileIntA("Profile", "var_enabled", (sy >= 2019 ? 1 : 0), ini_a) != 0);
    out.nations_league_enabled = (GetPrivateProfileIntA("Profile", "nations_league_enabled", (sy >= 2018 ? 1 : 0), ini_a) != 0);
    out.wc2026_skip_spring  = (GetPrivateProfileIntA("Profile", "wc2026_skip_if_spring_start", 0, ini_a) != 0);
    char sbuf[64] = {};
    GetPrivateProfileStringA("Profile", "var_2y_start_date", "2026-07-01", sbuf, sizeof(sbuf), ini_a);
    out.var_2y_start_yyyymmdd = era_parse_yyyymmdd(sbuf, 20260701u);
    GetPrivateProfileStringA("Profile", "currency_mult", (sy >= 2020 ? "2.80" : "1.00"), sbuf, sizeof(sbuf), ini_a);
    float cm = static_cast<float>(atof(sbuf));
    out.currency_mult = (cm >= 0.25f && cm <= 20.0f) ? cm : 2.80f;
    GetPrivateProfileStringA("Profile", "graphics_overlay", "", out.gfx_overlay, sizeof(out.gfx_overlay), ini_a);

    wcsncpy(out.db_dir_w, dir_w, MAX_PATH - 1);
    out.db_dir_w[MAX_PATH - 1] = L'\0';

    if (out.gfx_overlay[0] && g_era_exe_dir_w[0]) {
        wchar_t ov_name_w[64] = {};
        MultiByteToWideChar(CP_UTF8, 0, out.gfx_overlay, -1, ov_name_w, 64);
        _snwprintf(out.gfx_overlay_dir_w, MAX_PATH - 1, L"%ls\\data\\graphics_eras\\%ls", g_era_exe_dir_w, ov_name_w);
        DWORD attr = GetFileAttributesW(out.gfx_overlay_dir_w);
        out.gfx_overlay_present = (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) != 0u);
    } else {
        out.gfx_overlay_dir_w[0] = L'\0';
        out.gfx_overlay_present  = false;
    }
    return true;
}

static void era_refresh_overlay_presence(EraConfig& cfg) {
    if (cfg.gfx_overlay[0] && g_era_exe_dir_w[0]) {
        wchar_t ov_name_w[64] = {};
        MultiByteToWideChar(CP_UTF8, 0, cfg.gfx_overlay, -1, ov_name_w, 64);
        _snwprintf(cfg.gfx_overlay_dir_w, MAX_PATH - 1, L"%ls\\data\\graphics_eras\\%ls", g_era_exe_dir_w, ov_name_w);
        DWORD attr = GetFileAttributesW(cfg.gfx_overlay_dir_w);
        cfg.gfx_overlay_present = (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) != 0u);
    } else {
        cfg.gfx_overlay_dir_w[0] = L'\0';
        cfg.gfx_overlay_present  = false;
    }
}

static inline int era_default_2024_idx() {
    for (int i = 0; i < g_era_profile_count; ++i) {
        if (_stricmp(g_era_profiles[i].profile_id, "2024_25") == 0) return i;
    }
    return 0;
}

static inline void era_sort_profiles_chronological_pure(EraConfig* arr, int count) {
    if (!arr || count <= 1) return;
    for (int i = 1; i < count; ++i) {
        EraConfig key = arr[i];
        int j = i - 1;
        while (j >= 0) {
            bool after = (arr[j].start_year > key.start_year) ||
                         (arr[j].start_year == key.start_year && _stricmp(arr[j].profile_id, key.profile_id) > 0);
            if (!after) break;
            arr[j + 1] = arr[j];
            --j;
        }
        arr[j + 1] = key;
    }
}

static bool era_select_profile_index(int idx, const char* reason = "manual") {
    if (idx < 0 || idx >= g_era_profile_count) return false;
    bool profile_changed = false;
    AcquireSRWLockExclusive(&g_era_srw);
    profile_changed = (_stricmp(g_era.profile_id, g_era_profiles[idx].profile_id) != 0);
    g_era_active_idx = idx;
    g_era = g_era_profiles[idx];
    era_refresh_overlay_presence(g_era);
    ReleaseSRWLockExclusive(&g_era_srw);

    if (profile_changed) {
        g_era_profile_gen.fetch_add(1u, std::memory_order_acq_rel);
        era_face_index_invalidate();
    }

    era_load_profile_side_tables(g_era);
    era_apply_exe_year_table(g_era.start_year);
    era_invalidate_all_db_caches(reason ? reason : "era_select");
    era_economy_on_profile_changed_live();
    era_timeline_sync_match_rules_live(reason ? reason : "era_select");

    log_newgame_diag("ERA_PROFILE_ACTIVE (%s): id=%s display=%s start_year=%u modern=%d subs=%d var=%d gfx_ov=%s(present=%d) changed=%d",
                     reason ? reason : "?", g_era.profile_id, g_era.display_name,
                     static_cast<unsigned>(g_era.start_year),
                     g_era.modern_formats ? 1 : 0, g_era.modern_subs_5in3 ? 1 : 0,
                     g_era.var_enabled ? 1 : 0,
                     g_era.gfx_overlay[0] ? g_era.gfx_overlay : "none",
                     g_era.gfx_overlay_present ? 1 : 0,
                     profile_changed ? 1 : 0);
    return true;
}

static bool era_select_profile_by_id(const char* profile_id, const char* reason = "by_id") {
    if (!profile_id || !profile_id[0]) return era_select_profile_index(era_default_2024_idx(), reason);
    for (int i = 0; i < g_era_profile_count; ++i) {
        if (_stricmp(g_era_profiles[i].profile_id, profile_id) == 0) {
            return era_select_profile_index(i, reason);
        }
    }
    return false;
}

static void era_scan_profiles_in_dir(const wchar_t* exe_dir_w) {
    AcquireSRWLockExclusive(&g_era_srw);
    g_era_profile_count = 0;
    // Slot 0 is ALWAYS built-in untouched 2024/25 default
    EraConfig def{};
    strcpy(def.profile_id, "2024_25");
    strcpy(def.display_name, "2024/25");
    def.start_year            = 2024u;
    def.modern_formats        = true;
    def.modern_subs_5in3      = true;
    def.var_enabled           = true;
    def.nations_league_enabled= true;
    def.var_2y_start_yyyymmdd = 20260701u;
    def.currency_mult         = 2.80f;
    def.db_dir_w[0]           = L'\0';
    def.gfx_overlay[0]        = '\0';
    def.gfx_overlay_dir_w[0]  = L'\0';
    def.gfx_overlay_present   = false;
    g_era_profiles[g_era_profile_count++] = def;

    if (exe_dir_w && exe_dir_w[0]) {
        wcsncpy(g_era_exe_dir_w, exe_dir_w, MAX_PATH - 1);
        g_era_exe_dir_w[MAX_PATH - 1] = L'\0';
        g_era_exe_dir_len = wcslen(g_era_exe_dir_w);

        wchar_t tmp[MAX_PATH] = {};
        _snwprintf(tmp, MAX_PATH - 1, L"%ls\\data", g_era_exe_dir_w);
        era_norm_wpath_lower(tmp, g_era_base_data_norm_w, MAX_PATH);
        g_era_base_data_norm_len = wcslen(g_era_base_data_norm_w);

        _snwprintf(tmp, MAX_PATH - 1, L"%ls\\data\\db", g_era_exe_dir_w);
        era_norm_wpath_lower(tmp, g_era_base_db_norm_w, MAX_PATH);
        g_era_base_db_norm_len = wcslen(g_era_base_db_norm_w);

        _snwprintf(tmp, MAX_PATH - 1, L"%ls\\data\\graphics", g_era_exe_dir_w);
        era_norm_wpath_lower(tmp, g_era_base_gfx_norm_w, MAX_PATH);
        g_era_base_gfx_norm_len = wcslen(g_era_base_gfx_norm_w);

        wchar_t pattern[MAX_PATH] = {};
        _snwprintf(pattern, MAX_PATH - 1, L"%ls\\data\\db_profiles\\*", g_era_exe_dir_w);
        WIN32_FIND_DATAW fd{};
        HANDLE hFind = FindFirstFileW(pattern, &fd);
        if (hFind != INVALID_HANDLE_VALUE) {
            do {
                if (g_era_profile_count >= ERA_MAX_PROFILES) break;
                if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
                if (fd.cFileName[0] == L'.') continue;
                wchar_t sub_dir[MAX_PATH] = {};
                wchar_t ini_p[MAX_PATH]   = {};
                _snwprintf(sub_dir, MAX_PATH - 1, L"%ls\\data\\db_profiles\\%ls", g_era_exe_dir_w, fd.cFileName);
                _snwprintf(ini_p,   MAX_PATH - 1, L"%ls\\db_profile.ini", sub_dir);
                if (GetFileAttributesW(ini_p) == INVALID_FILE_ATTRIBUTES) continue;
                EraConfig parsed{};
                if (era_parse_profile_ini(ini_p, sub_dir, parsed)) {
                    // Avoid duplicating 2024_25 built-in slot
                    bool dup = false;
                    for (int k = 0; k < g_era_profile_count; ++k) {
                        if (_stricmp(g_era_profiles[k].profile_id, parsed.profile_id) == 0) {
                            dup = true;
                            break;
                        }
                    }
                    if (!dup) {
                        g_era_profiles[g_era_profile_count++] = parsed;
                    }
                }
            } while (FindNextFileW(hFind, &fd));
            FindClose(hFind);
        }
    }
    // Sort all discovered Season Profiles strictly chronologically by start_year ascending
    // (e.g. 2005/06 -> 2024/25 -> 2026/27), while keeping 2024/25 as the default active profile!
    era_sort_profiles_chronological_pure(g_era_profiles, g_era_profile_count);
    int synced_idx = era_default_2024_idx();
    for (int i = 0; i < g_era_profile_count; ++i) {
        if (_stricmp(g_era_profiles[i].profile_id, g_era.profile_id) == 0) {
            synced_idx = i;
            break;
        }
    }
    g_era_active_idx = synced_idx;
    ReleaseSRWLockExclusive(&g_era_srw);
}

static void init_era_profile_mod() {
    if (g_era_initialized) return;
    g_era_initialized = true;

    wchar_t dll_path[MAX_PATH] = {};
    HMODULE hm = nullptr;
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&init_era_profile_mod), &hm) && hm) {
        GetModuleFileNameW(hm, dll_path, MAX_PATH);
        wchar_t* slash = wcsrchr(dll_path, L'\\');
        if (slash) *slash = L'\0';
    }

    era_scan_profiles_in_dir(dll_path);

    // Load DynamicFormatEvolution toggle (default ON; override via [Era] / [MultiEra] or env kill-switch)
    if (!g_era_dyn_fmt_cfg_loaded) {
        g_era_dyn_fmt_cfg_loaded = true;
        char kenv[16] = {};
        bool env_dis = (GetEnvironmentVariableA("FM2006_NO_DYNAMIC_FORMAT_EVOLUTION", kenv, sizeof(kenv)) > 0 &&
                        kenv[0] == '1');
        bool ini_en = true;
        if (!env_dis && dll_path[0]) {
            wchar_t ini_w2[MAX_PATH] = {};
            _snwprintf(ini_w2, MAX_PATH - 1, L"%ls\\fm2006_speedup.ini", dll_path);
            char ini_a2[MAX_PATH] = {};
            WideCharToMultiByte(CP_ACP, 0, ini_w2, -1, ini_a2, MAX_PATH, nullptr, nullptr);
            int v_era   = static_cast<int>(GetPrivateProfileIntA("Era", "DynamicFormatEvolution", -1, ini_a2));
            int v_multi = static_cast<int>(GetPrivateProfileIntA("MultiEra", "DynamicFormatEvolution", -1, ini_a2));
            if (v_era >= 0)        ini_en = (v_era != 0);
            else if (v_multi >= 0) ini_en = (v_multi != 0);
        }
        g_era_dynamic_format_evolution.store(
            era_dynamic_format_evolution_enabled_pure(ini_en, env_dis), std::memory_order_release);
    }

    // Boot-time selection priority:
    //   1. Env FM2006_DB_PROFILE
    //   2. fm2006_speedup.ini [Era] Profile=
    //   3. Default "2024_25"
    char wanted[64] = "2024_25";
    char env_buf[64] = {};
    if (GetEnvironmentVariableA("FM2006_DB_PROFILE", env_buf, sizeof(env_buf)) > 0 && env_buf[0]) {
        strncpy(wanted, env_buf, sizeof(wanted) - 1);
        wanted[sizeof(wanted) - 1] = '\0';
    } else if (dll_path[0]) {
        wchar_t ini_w[MAX_PATH] = {};
        _snwprintf(ini_w, MAX_PATH - 1, L"%ls\\fm2006_speedup.ini", dll_path);
        char ini_a[MAX_PATH] = {};
        WideCharToMultiByte(CP_ACP, 0, ini_w, -1, ini_a, MAX_PATH, nullptr, nullptr);
        GetPrivateProfileStringA("Era", "Profile", "2024_25", wanted, sizeof(wanted), ini_a);
    }

    if (!era_select_profile_by_id(wanted, "boot")) {
        era_select_profile_index(era_default_2024_idx(), "boot_default");
    }
    log_newgame_diag("EraProfile (Module 47): discovered %d profile(s), active=%s (start_year=%u)",
                     g_era_profile_count, g_era.profile_id, static_cast<unsigned>(g_era.start_year));
}

// =============================================================================
// 5. Save-Scoped Era Lock (<save>.fm.profile.json) + Fail-Safe 2024_25 Default
// =============================================================================
static inline void era_build_profile_sidecar_path_w(const wchar_t* fm_path, wchar_t* out, size_t cap) {
    if (!fm_path || !out || cap == 0u) return;
    _snwprintf(out, cap - 1, L"%ls.profile.json", fm_path);
    out[cap - 1] = L'\0';
}

static bool era_write_profile_sidecar_atomic_w(const wchar_t* fm_path, const EraConfig& cfg) {
    if (!fm_path || !fm_path[0]) return false;
    wchar_t sc[MAX_PATH] = {};
    era_build_profile_sidecar_path_w(fm_path, sc, MAX_PATH);
    // Keep legacy 2024/25 saves 100% clean: remove stale .profile.json if overwriting with default 2024_25
    if (cfg.start_year == 2024u && cfg.db_dir_w[0] == L'\0' && _stricmp(cfg.profile_id, "2024_25") == 0) {
        if (GetFileAttributesW(sc) != INVALID_FILE_ATTRIBUTES) {
            DeleteFileW(sc);
        }
        return true;
    }

    char json[1024] = {};
    int len = snprintf(json, sizeof(json),
        "{\n"
        "  \"schema\": 1,\n"
        "  \"profile_id\": \"%s\",\n"
        "  \"display_name\": \"%s\",\n"
        "  \"start_year\": %u,\n"
        "  \"modern_formats\": %s,\n"
        "  \"modern_subs_5in3\": %s,\n"
        "  \"var_enabled\": %s,\n"
        "  \"nations_league_enabled\": %s,\n"
        "  \"var_2y_start_yyyymmdd\": %u,\n"
        "  \"graphics_overlay\": \"%s\",\n"
        "  \"locked\": true\n"
        "}\n",
        cfg.profile_id, cfg.display_name, static_cast<unsigned>(cfg.start_year),
        cfg.modern_formats ? "true" : "false",
        cfg.modern_subs_5in3 ? "true" : "false",
        cfg.var_enabled ? "true" : "false",
        cfg.nations_league_enabled ? "true" : "false",
        static_cast<unsigned>(cfg.var_2y_start_yyyymmdd),
        cfg.gfx_overlay);
    if (len <= 0 || len >= static_cast<int>(sizeof(json))) return false;

    wchar_t tmp[MAX_PATH] = {};
    _snwprintf(tmp, MAX_PATH - 1, L"%ls.tmp", sc);
    HANDLE hf = CreateFileW(tmp, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return false;
    DWORD wr = 0;
    BOOL ok = WriteFile(hf, json, static_cast<DWORD>(len), &wr, nullptr) && (wr == static_cast<DWORD>(len));
    FlushFileBuffers(hf);
    CloseHandle(hf);
    if (!ok) {
        DeleteFileW(tmp);
        return false;
    }
    if (!MoveFileExW(tmp, sc, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(tmp);
        return false;
    }
    g_era_save_locks_written.fetch_add(1u, std::memory_order_relaxed);
    return true;
}

static bool era_parse_profile_sidecar_json(const char* buf, char* out_id, size_t id_cap, uint16_t* out_yr) {
    if (!buf || !out_id || id_cap < 4u) return false;
    out_id[0] = '\0';
    if (out_yr) *out_yr = 0u;
    const char* kp = strstr(buf, "\"profile_id\"");
    if (kp) {
        const char* col = strchr(kp + 12, ':');
        if (col) {
            const char* q1 = strchr(col + 1, '"');
            if (q1) {
                const char* q2 = strchr(q1 + 1, '"');
                if (q2 && q2 > q1 + 1) {
                    size_t n = static_cast<size_t>(q2 - (q1 + 1));
                    if (n >= id_cap) n = id_cap - 1u;
                    memcpy(out_id, q1 + 1, n);
                    out_id[n] = '\0';
                }
            }
        }
    }
    const char* yp = strstr(buf, "\"start_year\"");
    if (yp && out_yr) {
        const char* col = strchr(yp + 12, ':');
        if (col) {
            long v = strtol(col + 1, nullptr, 10);
            if (v >= 1990 && v <= 2150) *out_yr = static_cast<uint16_t>(v);
        }
    }
    return out_id[0] != '\0';
}

static void era_on_fm_save_loaded_w(const wchar_t* fm_path) {
    if (!fm_path || !fm_path[0]) return;
    if (!g_era_initialized) init_era_profile_mod();

    wchar_t sc[MAX_PATH] = {};
    era_build_profile_sidecar_path_w(fm_path, sc, MAX_PATH);
    HANDLE hf = CreateFileW(sc, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                            OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf != INVALID_HANDLE_VALUE) {
        char buf[2048] = {};
        DWORD rd = 0;
        BOOL ok = ReadFile(hf, buf, sizeof(buf) - 1, &rd, nullptr);
        CloseHandle(hf);
        if (ok && rd > 0) {
            buf[rd] = '\0';
            char pid[32] = {};
            uint16_t syr = 0u;
            if (era_parse_profile_sidecar_json(buf, pid, sizeof(pid), &syr)) {
                if (!era_select_profile_by_id(pid, "save_load_sidecar")) {
                    // Fallback: profile folder removed after save creation -> still lock exact start_year!
                    AcquireSRWLockExclusive(&g_era_srw);
                    strncpy(g_era.profile_id, pid, sizeof(g_era.profile_id) - 1);
                    if (syr >= 1990u && syr <= 2150u) g_era.start_year = syr;
                    g_era.db_dir_w[0] = L'\0';
                    g_era.gfx_overlay[0] = '\0';
                    g_era.gfx_overlay_dir_w[0] = L'\0';
                    g_era.gfx_overlay_present = false;
                    ReleaseSRWLockExclusive(&g_era_srw);
                    era_apply_exe_year_table(g_era.start_year);
                    era_face_index_invalidate();
                    hdb_gfx_invalidate_overlay_slot();
                    hdb_stat_cache_invalidate_all();
                }
                g_era_save_locked.store(true, std::memory_order_release);
                g_era_save_locks_loaded.fetch_add(1u, std::memory_order_relaxed);
                era_regens_load_sidecar_w(fm_path);
                return;
            }
        }
    }

    // FAIL-SAFE DEFAULT: No .profile.json (ALL existing 2024/25 saves!) ->
    // Unconditionally restore 2024_25 (start_year=2024) + restore 60 .text sites -> 2024 + clear overlay!
    era_select_profile_index(era_default_2024_idx(), "save_load_legacy_2024_failsafe");
    g_era_save_locked.store(true, std::memory_order_release);
    g_era_legacy_2024_restores.fetch_add(1u, std::memory_order_relaxed);
}

static void era_on_fm_save_committed_w(const wchar_t* fm_path) {
    if (!fm_path || !fm_path[0]) return;
    era_write_profile_sidecar_atomic_w(fm_path, g_era);
    era_regens_save_sidecar_w(fm_path);
}

static void era_on_return_to_main_menu() {
    g_era_save_locked.store(false, std::memory_order_release);
}

// =============================================================================
// 6. New-Game-Only DB Path Redirection (Zero-Cost Fast Path for 2024_25)
//    Handles absolute (<exe>\data\db\...), relative (data\db\..., .\data/db/...),
//    extended (\\?\...), forward slashes, mixed case, and legacy data\db_2024\.
// =============================================================================
static inline void era_norm_db_query_lower(const wchar_t* src, wchar_t* dst, size_t cap) {
    if (!src || !dst || cap == 0u) return;
    const wchar_t* p = src;
    // Strip extended Win32 prefix "\\?\" if present
    if (p[0] == L'\\' && p[1] == L'\\' && p[2] == L'?' && p[3] == L'\\') p += 4;
    // Collapse slashes and lowercase
    size_t o = 0u;
    bool prev_sl = false;
    for (; *p && o + 1u < cap; ++p) {
        wchar_t c = *p;
        if (c == L'/') c = L'\\';
        else if (c >= L'A' && c <= L'Z') c = static_cast<wchar_t>(c + (L'a' - L'A'));
        else if (c >= 0x80u) c = static_cast<wchar_t>(towlower(c));
        if (c == L'\\') {
            if (prev_sl && o > 0u) continue;
            prev_sl = true;
        } else {
            prev_sl = false;
        }
        dst[o++] = c;
    }
    while (o > 0u && dst[o - 1u] == L'\\') --o;
    dst[o] = L'\0';
    // Strip leading ".\" repeats (e.g. ".\data\db\server_db.dat" -> "data\db\server_db.dat")
    size_t lead = 0u;
    while (dst[lead] == L'.' && dst[lead + 1u] == L'\\') lead += 2u;
    if (lead > 0u) {
        memmove(dst, dst + lead, (o - lead + 1u) * sizeof(wchar_t));
    }
}

static void era_log_db_redirect_once(const wchar_t* rel_w, const char* profile_id) {
    if (!rel_w || !rel_w[0] || !profile_id || !profile_id[0]) return;
    const uint32_t cur_gen = g_era_profile_gen.load(std::memory_order_acquire);
    bool should_log = false;
    AcquireSRWLockExclusive(&g_era_redir_log_srw);
    if (g_era_redir_logged_gen != cur_gen) {
        g_era_redir_logged_gen = cur_gen;
        g_era_redir_logged_cnt = 0;
    }
    bool seen = false;
    for (int i = 0; i < g_era_redir_logged_cnt; ++i) {
        if (_wcsicmp(g_era_redir_logged[i], rel_w) == 0) {
            seen = true;
            break;
        }
    }
    if (!seen && g_era_redir_logged_cnt < ERA_REDIR_LOG_CAP) {
        wcsncpy(g_era_redir_logged[g_era_redir_logged_cnt], rel_w, 95);
        g_era_redir_logged[g_era_redir_logged_cnt][95] = L'\0';
        ++g_era_redir_logged_cnt;
        should_log = true;
    }
    ReleaseSRWLockExclusive(&g_era_redir_log_srw);
    if (should_log) {
        char rel_a[160] = {};
        WideCharToMultiByte(CP_UTF8, 0, rel_w, -1, rel_a, sizeof(rel_a) - 1, nullptr, nullptr);
        log_newgame_diag("ERA_DB_REDIR: %s -> data\\db_profiles\\%s\\%s", rel_a, profile_id, rel_a);
    }
}

static bool era_try_redirect_db_read_w(const wchar_t* full_path, wchar_t* out_path, size_t out_cap, bool log_redir = true) {
    if (!full_path || !full_path[0] || !out_path || out_cap < 32u) return false;
    if (g_era.db_dir_w[0] == L'\0') return false;

    static thread_local bool tl_in_era_db_redir = false;
    if (tl_in_era_db_redir) return false;

    wchar_t norm[MAX_PATH * 2] = {};
    era_norm_db_query_lower(full_path, norm, MAX_PATH * 2);

    // Never re-redirect paths already pointing inside data\db_profiles\.
    if (wcsstr(norm, L"data\\db_profiles\\") != nullptr) return false;

    const wchar_t* m = nullptr;
    if (g_era_base_db_norm_len > 0u &&
        _wcsnicmp(norm, g_era_base_db_norm_w, g_era_base_db_norm_len) == 0 &&
        norm[g_era_base_db_norm_len] == L'\\') {
        m = norm + g_era_base_db_norm_len + 1u;
    } else if (_wcsnicmp(norm, L"data\\db\\", 8u) == 0) {
        m = norm + 8u;
    } else if (_wcsnicmp(norm, L"data\\db_2024\\", 13u) == 0) {
        m = norm + 13u;
    } else {
        // Fallback: any absolute path ending in "\data\db\<rel>" or "\data\db_2024\<rel>"
        const wchar_t* p1 = wcsstr(norm, L"\\data\\db\\");
        if (p1) {
            m = p1 + 9u;
        } else {
            const wchar_t* p2 = wcsstr(norm, L"\\data\\db_2024\\");
            if (p2) m = p2 + 14u;
        }
    }
    if (!m || !m[0]) return false;

    // Only redirect database payload files (.dat, .lnc, .edt, .ddt, .dbc, .xml, .cfg, .ini)
    const wchar_t* dot = wcsrchr(m, L'.');
    if (!dot) return false;
    if (_wcsicmp(dot, L".dat") != 0 && _wcsicmp(dot, L".lnc") != 0 &&
        _wcsicmp(dot, L".edt") != 0 && _wcsicmp(dot, L".ddt") != 0 &&
        _wcsicmp(dot, L".dbc") != 0 && _wcsicmp(dot, L".xml") != 0 &&
        _wcsicmp(dot, L".cfg") != 0 && _wcsicmp(dot, L".ini") != 0) {
        return false;
    }

    char active_pid[32] = {};
    AcquireSRWLockShared(&g_era_srw);
    if (!g_era.db_dir_w[0]) {
        ReleaseSRWLockShared(&g_era_srw);
        return false;
    }
    _snwprintf(out_path, out_cap - 1, L"%ls\\%ls", g_era.db_dir_w, m);
    out_path[out_cap - 1] = L'\0';
    strncpy(active_pid, g_era.profile_id, sizeof(active_pid) - 1);
    ReleaseSRWLockShared(&g_era_srw);

    tl_in_era_db_redir = true;
    DWORD attr = GetFileAttributesW(out_path);
    tl_in_era_db_redir = false;
    if (attr == INVALID_FILE_ATTRIBUTES || (attr & FILE_ATTRIBUTE_DIRECTORY) != 0u) {
        return false;
    }
    g_era_db_redirects.fetch_add(1u, std::memory_order_relaxed);
    if (log_redir) {
        era_log_db_redirect_once(m, active_pid);
    }
    return true;
}

static bool era_try_redirect_db_read_a(const char* full_path, char* out_path, size_t out_cap, bool log_redir = true) {
    if (!full_path || !full_path[0] || !out_path || out_cap < 32u) return false;
    if (g_era.db_dir_w[0] == L'\0') return false;
    wchar_t w_in[MAX_PATH * 2]  = {};
    wchar_t w_out[MAX_PATH * 2] = {};
    if (MultiByteToWideChar(CP_ACP, 0, full_path, -1, w_in, MAX_PATH * 2) <= 0) return false;
    if (!era_try_redirect_db_read_w(w_in, w_out, MAX_PATH * 2, log_redir)) return false;
    int n = WideCharToMultiByte(CP_ACP, 0, w_out, -1, out_path, static_cast<int>(out_cap), nullptr, nullptr);
    return (n > 1 && out_path[0] != '\0');
}

// Pure unit-testable guard: prevents 2024/25 modern LNC files (fm2024_*.lnc) in base data\db\lnc\
// from leaking into classic (<2024) isolated profiles (2005_06, 2008_09, ...).
// Strictly NO-OP for 2024_25 and 2026_27 (start_year >= 2024).
static inline bool era_should_block_legacy_lnc_pure(const wchar_t* full_path, uint16_t start_year, bool has_profile_dir) {
    if (!full_path || !full_path[0] || start_year >= 2024u || !has_profile_dir) return false;
    wchar_t norm[MAX_PATH * 2] = {};
    era_norm_db_query_lower(full_path, norm, MAX_PATH * 2);
    if (wcsstr(norm, L"data\\db_profiles\\") != nullptr) return false;
    const wchar_t* lnc = wcsstr(norm, L"data\\db\\lnc\\");
    if (!lnc) lnc = wcsstr(norm, L"data\\db_2024\\lnc\\");
    if (!lnc) return false;
    const wchar_t* base = wcsrchr(norm, L'\\');
    base = base ? (base + 1u) : norm;
    return (_wcsnicmp(base, L"fm2024_", 7u) == 0);
}

static inline bool era_should_block_legacy_lnc_w(const wchar_t* full_path) {
    if (g_era.start_year >= 2024u || g_era.db_dir_w[0] == L'\0') return false;
    return era_should_block_legacy_lnc_pure(full_path, g_era.start_year, true);
}

// Redirects directory enumeration wildcards (FindFirstFileW / FindFirstFileExW) for
// data\db\lnc\* and data\db\edt\* into g_era.db_dir_w\lnc\* when that profile owns its own
// lnc/ or edt/ folder (prevents 2024/25 fm2024_*.lnc from ever being enumerated in 2005_06 / 2008_09,
// while leaving 2024_25 and 2026_27 100% untouched!).
static bool era_try_redirect_db_dir_scan_w(const wchar_t* pat, wchar_t* out, size_t cap) {
    if (!pat || !pat[0] || !out || cap < 32u || g_era.db_dir_w[0] == L'\0') return false;
    static thread_local bool tl_in_dir_scan = false;
    if (tl_in_dir_scan) return false;

    wchar_t norm[MAX_PATH * 2] = {};
    era_norm_db_query_lower(pat, norm, MAX_PATH * 2);
    if (wcsstr(norm, L"data\\db_profiles\\") != nullptr) return false;

    const wchar_t* m = nullptr;
    if (g_era_base_db_norm_len > 0u &&
        _wcsnicmp(norm, g_era_base_db_norm_w, g_era_base_db_norm_len) == 0 &&
        norm[g_era_base_db_norm_len] == L'\\') {
        m = norm + g_era_base_db_norm_len + 1u;
    } else if (_wcsnicmp(norm, L"data\\db\\", 8u) == 0) {
        m = norm + 8u;
    } else if (_wcsnicmp(norm, L"data\\db_2024\\", 13u) == 0) {
        m = norm + 13u;
    } else {
        const wchar_t* p1 = wcsstr(norm, L"\\data\\db\\");
        if (p1) m = p1 + 9u;
        else {
            const wchar_t* p2 = wcsstr(norm, L"\\data\\db_2024\\");
            if (p2) m = p2 + 14u;
        }
    }
    if (!m || !m[0]) return false;

    // Only redirect lnc/ and edt/ directory scans
    bool is_lnc = (_wcsnicmp(m, L"lnc\\", 4u) == 0 || _wcsicmp(m, L"lnc") == 0);
    bool is_edt = (_wcsnicmp(m, L"edt\\", 4u) == 0 || _wcsicmp(m, L"edt") == 0);
    if (!is_lnc && !is_edt) return false;

    wchar_t db_dir_copy[MAX_PATH] = {};
    AcquireSRWLockShared(&g_era_srw);
    if (!g_era.db_dir_w[0]) {
        ReleaseSRWLockShared(&g_era_srw);
        return false;
    }
    wcsncpy(db_dir_copy, g_era.db_dir_w, MAX_PATH - 1u);
    db_dir_copy[MAX_PATH - 1u] = L'\0';
    ReleaseSRWLockShared(&g_era_srw);

    _snwprintf(out, cap - 1u, L"%ls\\%ls", db_dir_copy, m);
    out[cap - 1u] = L'\0';

    // Check parent directory exists inside active profile (if profile has no local lnc/, e.g. 2026_27, leave untouched)
    wchar_t check_dir[MAX_PATH * 2] = {};
    wcsncpy(check_dir, out, MAX_PATH * 2 - 1u);
    if (wcschr(check_dir, L'*') != nullptr || wcschr(check_dir, L'?') != nullptr) {
        wchar_t* sl = wcsrchr(check_dir, L'\\');
        if (sl) *sl = L'\0';
    }
    tl_in_dir_scan = true;
    DWORD attr = GetFileAttributesW(check_dir);
    tl_in_dir_scan = false;
    if (attr == INVALID_FILE_ATTRIBUTES || (attr & FILE_ATTRIBUTE_DIRECTORY) == 0u) {
        return false;
    }
    g_era_db_redirects.fetch_add(1u, std::memory_order_relaxed);
    return true;
}

// =============================================================================
// 7. Phase 3: Optional Per-Season Graphics Delta Overlay (Slot 1 + Virtual Mount)
// =============================================================================
// Priority order when gfx_overlay_present == true:
//   1. data\graphics_eras\<active_profile>\  (HIGHEST)
//   2. Documents\...\graphics\               (User custom pack)
//   3. data\graphics\                        (Shared 696k+ base megapack fallback)
//
// Supports BOTH:
//   A) Virtual subfolder "<exe>\data\graphics\_era_overlay\<rest>" ->
//      "<exe>\data\graphics_eras\<id>\<rest>" so delta config.xml files with
//      brand-new 2008-2010 UIDs & remapped FM 27 UIDs are discovered natively
//      WITHOUT hiding base data\graphics\...\config.xml!
//   B) Direct file override "<exe>\data\graphics\<rel>" (and user Docs graphics) ->
//      probed in O(1) via GfxDirIdx Slot 1 against "<exe>\data\graphics_eras\<id>\<rel>"!
static constexpr wchar_t kEraGfxVirtualSubdirW[] = L"_era_overlay";
static constexpr size_t  kEraGfxVirtualSubdirLen  = 12u;

static inline bool era_is_known_overlay_pid_w(const wchar_t* seg, size_t len) {
    if (!seg || len < 4u || len > 24u) return false;
    static const wchar_t* const kKnownPids[6] = {
        L"1999_00", L"2005_06", L"2008_09", L"2013_14", L"2024_25", L"2026_27"
    };
    for (const wchar_t* kp : kKnownPids) {
        if (wcslen(kp) == len && _wcsnicmp(seg, kp, len) == 0) return true;
    }
    return false;
}

static bool era_extract_gfx_rel_w(const wchar_t* full_path, wchar_t* out_rel, size_t rel_cap,
                                  bool* out_is_virtual, wchar_t* out_explicit_pid = nullptr,
                                  size_t pid_cap = 0u) {
    if (out_is_virtual) *out_is_virtual = false;
    if (out_explicit_pid && pid_cap > 0u) out_explicit_pid[0] = L'\0';
    if (!full_path || !full_path[0] || !out_rel || rel_cap < 8u) return false;
    wchar_t norm[512] = {};
    era_norm_wpath_lower(full_path, norm, 512);

    const wchar_t* rel_start = nullptr;
    if (g_era_base_gfx_norm_len > 0u &&
        _wcsnicmp(norm, g_era_base_gfx_norm_w, g_era_base_gfx_norm_len) == 0 &&
        (norm[g_era_base_gfx_norm_len] == L'\\' || norm[g_era_base_gfx_norm_len] == L'\0')) {
        rel_start = (norm[g_era_base_gfx_norm_len] == L'\\') ? (norm + g_era_base_gfx_norm_len + 1u) : L"";
    } else {
        // Also allow overriding user Documents\Sports Interactive\Football Manager 2006\graphics\<rel>
        // so data\graphics_eras\<profile>\ holds STRICTLY HIGHEST priority!
        const wchar_t* m = wcsstr(norm, L"\\football manager 2006\\graphics");
        if (m) {
            const wchar_t* end = m + 31; // len("\football manager 2006\graphics")
            if (*end == L'\\' || *end == L'\0') {
                rel_start = (*end == L'\\') ? (end + 1u) : L"";
            }
        }
    }
    if (!rel_start) return false;

    // Check virtual "_era_overlay" prefix (plus optional "<profile_id>\" scope segment
    // so FM 2006's resource tree keeps distinct '.img' cache keys per era AND supports
    // cross-era legend portrait lookup e.g. "_era_overlay/2005_06/faces/part_015/735216"!)
    if (_wcsnicmp(rel_start, kEraGfxVirtualSubdirW, kEraGfxVirtualSubdirLen) == 0 &&
        (rel_start[kEraGfxVirtualSubdirLen] == L'\\' || rel_start[kEraGfxVirtualSubdirLen] == L'\0')) {
        if (out_is_virtual) *out_is_virtual = true;
        rel_start += kEraGfxVirtualSubdirLen;
        if (*rel_start == L'\\') ++rel_start;

        // First check active profile_id, then any known era profile folder (for cross-era legend portraits)
        const wchar_t* slash = wcschr(rel_start, L'\\');
        size_t seg_len = slash ? static_cast<size_t>(slash - rel_start) : wcslen(rel_start);
        bool matched_pid = false;
        if (g_era.profile_id[0]) {
            wchar_t pid_w[32] = {};
            size_t pid_len = 0u;
            while (pid_len < 31u && g_era.profile_id[pid_len]) {
                char ch = g_era.profile_id[pid_len];
                pid_w[pid_len] = static_cast<wchar_t>((ch >= 'A' && ch <= 'Z') ? (ch + ('a' - 'A')) : ch);
                ++pid_len;
            }
            if (pid_len > 0u && seg_len == pid_len && _wcsnicmp(rel_start, pid_w, pid_len) == 0) {
                matched_pid = true;
            }
        }
        if (!matched_pid && era_is_known_overlay_pid_w(rel_start, seg_len)) {
            matched_pid = true;
            if (out_explicit_pid && seg_len + 1u <= pid_cap) {
                memcpy(out_explicit_pid, rel_start, seg_len * sizeof(wchar_t));
                out_explicit_pid[seg_len] = L'\0';
            }
        }
        if (matched_pid) {
            rel_start += seg_len;
            if (*rel_start == L'\\') ++rel_start;
        }
    }

    size_t rlen = wcslen(rel_start);
    if (rlen >= rel_cap) return false;
    memcpy(out_rel, rel_start, (rlen + 1u) * sizeof(wchar_t));
    return true;
}

// Pure unit-testable cross-era virtual overlay disk path builder
static inline bool era_build_explicit_overlay_disk_path_pure(const wchar_t* exe_dir_w,
                                                             const wchar_t* explicit_pid_w,
                                                             const wchar_t* active_ov_dir_w,
                                                             const wchar_t* rel_w,
                                                             wchar_t* out_path,
                                                             size_t out_cap) {
    if (!out_path || out_cap < 32u) return false;
    if (explicit_pid_w && explicit_pid_w[0] && exe_dir_w && exe_dir_w[0]) {
        if (rel_w && rel_w[0]) {
            _snwprintf(out_path, out_cap - 1u, L"%ls\\data\\graphics_eras\\%ls\\%ls",
                       exe_dir_w, explicit_pid_w, rel_w);
        } else {
            _snwprintf(out_path, out_cap - 1u, L"%ls\\data\\graphics_eras\\%ls",
                       exe_dir_w, explicit_pid_w);
        }
        out_path[out_cap - 1u] = L'\0';
        return true;
    }
    if (!active_ov_dir_w || !active_ov_dir_w[0]) return false;
    if (rel_w && rel_w[0]) _snwprintf(out_path, out_cap - 1u, L"%ls\\%ls", active_ov_dir_w, rel_w);
    else                   wcsncpy(out_path, active_ov_dir_w, out_cap - 1u);
    out_path[out_cap - 1u] = L'\0';
    return true;
}

static bool era_try_redirect_gfx_read_w(const wchar_t* full_path, wchar_t* out_path, size_t out_cap) {
    if (!full_path || !full_path[0] || !out_path || out_cap < 32u) return false;
    wchar_t rel[384] = {};
    wchar_t explicit_pid[32] = {};
    bool is_virt = false;
    if (!era_extract_gfx_rel_w(full_path, rel, 384, &is_virt, explicit_pid, 32)) return false;

    if (!is_virt && !g_era.gfx_overlay_present) return false;

    AcquireSRWLockShared(&g_era_srw);
    bool ok_path = era_build_explicit_overlay_disk_path_pure(
        g_era_exe_dir_w,
        is_virt ? explicit_pid : nullptr,
        g_era.gfx_overlay_present ? g_era.gfx_overlay_dir_w : nullptr,
        rel, out_path, out_cap);
    ReleaseSRWLockShared(&g_era_srw);
    if (!ok_path) return false;

    if (is_virt) {
        g_era_gfx_redirects.fetch_add(1u, std::memory_order_relaxed);
        return true;
    }
    if (!rel[0]) return false;
    // Never redirect base config.xml directly via same-path mask; config.xml in overlay is
    // loaded cleanly via _era_overlay so all 696k+ base mappings remain intact!
    const wchar_t* base_fn = wcsrchr(rel, L'\\');
    base_fn = base_fn ? (base_fn + 1u) : rel;
    if (_wcsicmp(base_fn, L"config.xml") == 0) return false;

    // Fast O(1) probe via GfxDirIdx Slot 1 (falls back to GetFileAttributesW if unindexed)
    DWORD attrs = INVALID_FILE_ATTRIBUTES;
    DWORD err   = NO_ERROR;
    if (hdb_gfx_overlay_probe_file(out_path, &attrs, &err)) {
        if (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) == 0u) {
            g_era_gfx_redirects.fetch_add(1u, std::memory_order_relaxed);
            return true;
        }
        return false;
    }
    attrs = GetFileAttributesW(out_path);
    if (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) == 0u) {
        g_era_gfx_redirects.fetch_add(1u, std::memory_order_relaxed);
        return true;
    }
    return false;
}

// =============================================================================
// 8. Virtual FindFirstFileW / FindNextFileW / FindClose Hooks for _era_overlay
// =============================================================================
// Binary-verified pointers in fm2006_2024.exe:
//   0x0131F0BC = FindFirstFileW (stub 0x00D90F5A)
//   0x0131F0C0 = FindNextFileW  (stub 0x00D90F35)
//   0x00E31160 = IAT KERNEL32!FindClose
static constexpr uintptr_t VA_ERA_DYN_FINDFIRSTW = 0x0131F0BCu;
static constexpr uintptr_t VA_ERA_DYN_FINDNEXTW  = 0x0131F0C0u;
static constexpr uintptr_t VA_ERA_IAT_FINDCLOSE  = 0x00E31160u;

using EraFindFirstWFn = HANDLE (WINAPI*)(LPCWSTR, LPWIN32_FIND_DATAW);
using EraFindNextWFn  = BOOL   (WINAPI*)(HANDLE, LPWIN32_FIND_DATAW);
using EraFindCloseFn  = BOOL   (WINAPI*)(HANDLE);

static EraFindFirstWFn g_orig_era_find_first_w = nullptr;
static EraFindNextWFn  g_orig_era_find_next_w  = nullptr;
static EraFindCloseFn  g_orig_era_find_close   = nullptr;

// Tiny fixed pool (no heap allocations, 0 handle leaks) for root "data\*" & "data\graphics\*" scans
// that inject the virtual "_era_overlay" directory entry after real entries finish AND
// hide "era_overrides" / "graphics_eras" from FM 2006's startup config.xml walker
// (prevents 187k retro 1999_00 entries polluting modern 'maps' and skin cache .dat!).
static constexpr int ERA_FIND_POOL_CAP = 32;
struct EraFindSlot {
    HANDLE real_h;
    bool   pending_virtual_dir;
    bool   hide_era_overrides;
    bool   hide_graphics_eras;
};
static EraFindSlot g_era_find_pool[ERA_FIND_POOL_CAP] = {};
static SRWLOCK     g_era_find_srw = SRWLOCK_INIT;

static inline bool era_should_hide_gfx_root_entry_w(const wchar_t* fname) {
    return (fname && _wcsicmp(fname, L"era_overrides") == 0);
}

static inline bool era_should_hide_data_root_entry_w(const wchar_t* fname) {
    return (fname && _wcsicmp(fname, L"graphics_eras") == 0);
}

static bool era_is_base_data_root_wildcard_w(const wchar_t* pat) {
    if (!pat || g_era_base_data_norm_len == 0u) return false;
    wchar_t norm[512] = {};
    era_norm_wpath_lower(pat, norm, 512);
    if (_wcsnicmp(norm, g_era_base_data_norm_w, g_era_base_data_norm_len) != 0) return false;
    const wchar_t* tail = norm + g_era_base_data_norm_len;
    return (wcscmp(tail, L"\\*") == 0 || wcscmp(tail, L"\\*.*") == 0);
}

static bool era_is_graphics_eras_wildcard_w(const wchar_t* pat) {
    if (!pat || g_era_base_data_norm_len == 0u) return false;
    wchar_t norm[512] = {};
    era_norm_wpath_lower(pat, norm, 512);
    if (_wcsnicmp(norm, g_era_base_data_norm_w, g_era_base_data_norm_len) != 0) return false;
    if (norm[g_era_base_data_norm_len] != L'\\') return false;
    const wchar_t* tail = norm + g_era_base_data_norm_len + 1u;
    if (_wcsnicmp(tail, L"graphics_eras", 13u) != 0) return false;
    return (tail[13] == L'\\' || tail[13] == L'\0');
}

static bool era_is_base_gfx_root_wildcard_any_w(const wchar_t* pat) {
    if (!pat || g_era_base_gfx_norm_len == 0u) return false;
    wchar_t norm[512] = {};
    era_norm_wpath_lower(pat, norm, 512);
    if (_wcsnicmp(norm, g_era_base_gfx_norm_w, g_era_base_gfx_norm_len) != 0) return false;
    const wchar_t* tail = norm + g_era_base_gfx_norm_len;
    return (wcscmp(tail, L"\\*") == 0 || wcscmp(tail, L"\\*.*") == 0);
}

static bool era_is_era_overrides_wildcard_w(const wchar_t* pat) {
    if (!pat || g_era_base_gfx_norm_len == 0u) return false;
    wchar_t norm[512] = {};
    era_norm_wpath_lower(pat, norm, 512);
    if (_wcsnicmp(norm, g_era_base_gfx_norm_w, g_era_base_gfx_norm_len) != 0) return false;
    if (norm[g_era_base_gfx_norm_len] != L'\\') return false;
    const wchar_t* tail = norm + g_era_base_gfx_norm_len + 1u;
    if (_wcsnicmp(tail, L"era_overrides", 13u) != 0) return false;
    return (tail[13] == L'\\' || tail[13] == L'\0');
}

static bool era_is_base_gfx_root_wildcard_w(const wchar_t* pat) {
    if (!g_era.gfx_overlay_present) return false;
    return era_is_base_gfx_root_wildcard_any_w(pat);
}

// Pure helper: strip optional "<active_profile_id>\" scope segment right after "_era_overlay\"
// so virtual FindFirstFileW / CreateFileW paths resolve to "data\graphics_eras\<pid>\..."
// instead of duplicating "<pid>\<pid>\"!
static inline const wchar_t* era_strip_virtual_profile_prefix_pure(const wchar_t* rest, const char* profile_id) {
    if (!rest || !rest[0] || !profile_id || !profile_id[0]) return rest;
    wchar_t pid_w[32] = {};
    size_t pid_len = 0u;
    while (pid_len < 31u && profile_id[pid_len]) {
        char ch = profile_id[pid_len];
        pid_w[pid_len] = static_cast<wchar_t>((ch >= 'A' && ch <= 'Z') ? (ch + ('a' - 'A')) : ch);
        ++pid_len;
    }
    if (pid_len > 0u && _wcsnicmp(rest, pid_w, pid_len) == 0 &&
        (rest[pid_len] == L'\\' || rest[pid_len] == L'/' || rest[pid_len] == L'\0')) {
        rest += pid_len;
        if (*rest == L'\\' || *rest == L'/') ++rest;
    }
    return rest;
}

static bool era_remap_virtual_wildcard_w(const wchar_t* pat, wchar_t* out, size_t cap) {
    if (!pat || !g_era.gfx_overlay_present || g_era_base_gfx_norm_len == 0u) return false;
    wchar_t norm[512] = {};
    era_norm_wpath_lower(pat, norm, 512);
    if (_wcsnicmp(norm, g_era_base_gfx_norm_w, g_era_base_gfx_norm_len) != 0) return false;
    if (norm[g_era_base_gfx_norm_len] != L'\\') return false;
    const wchar_t* tail = norm + g_era_base_gfx_norm_len + 1u;
    if (_wcsnicmp(tail, kEraGfxVirtualSubdirW, kEraGfxVirtualSubdirLen) != 0) return false;
    if (tail[kEraGfxVirtualSubdirLen] != L'\\' && tail[kEraGfxVirtualSubdirLen] != L'\0') return false;
    const wchar_t* rest = tail + kEraGfxVirtualSubdirLen;
    if (*rest == L'\\') ++rest;
    rest = era_strip_virtual_profile_prefix_pure(rest, g_era.profile_id);

    AcquireSRWLockShared(&g_era_srw);
    if (!g_era.gfx_overlay_present || !g_era.gfx_overlay_dir_w[0]) {
        ReleaseSRWLockShared(&g_era_srw);
        return false;
    }
    if (rest[0]) _snwprintf(out, cap - 1, L"%ls\\%ls", g_era.gfx_overlay_dir_w, rest);
    else         wcsncpy(out, g_era.gfx_overlay_dir_w, cap - 1);
    out[cap - 1] = L'\0';
    ReleaseSRWLockShared(&g_era_srw);
    return true;
}

static void era_track_gfx_root_find_handle_ex(HANDLE h, bool pending_virt, bool hide_overrides, bool hide_gfx_eras = false) {
    if (!h || h == INVALID_HANDLE_VALUE) return;
    AcquireSRWLockExclusive(&g_era_find_srw);
    for (int i = 0; i < ERA_FIND_POOL_CAP; ++i) {
        if (g_era_find_pool[i].real_h == nullptr) {
            g_era_find_pool[i].real_h = h;
            g_era_find_pool[i].pending_virtual_dir = pending_virt;
            g_era_find_pool[i].hide_era_overrides  = hide_overrides;
            g_era_find_pool[i].hide_graphics_eras  = hide_gfx_eras;
            break;
        }
    }
    ReleaseSRWLockExclusive(&g_era_find_srw);
}

static void era_track_gfx_root_find_handle(HANDLE h) {
    era_track_gfx_root_find_handle_ex(h, true, true, false);
}

static HANDLE WINAPI hook_era_FindFirstFileW(LPCWSTR lpFileName, LPWIN32_FIND_DATAW lpFindFileData) {
    EraFindFirstWFn orig = g_orig_era_find_first_w ? g_orig_era_find_first_w : &FindFirstFileW;
    if (lpFileName && g_era.db_dir_w[0] != L'\0') {
        wchar_t db_dir_redir[MAX_PATH * 2] = {};
        if (era_try_redirect_db_dir_scan_w(lpFileName, db_dir_redir, MAX_PATH * 2)) {
            return orig(db_dir_redir, lpFindFileData);
        }
    }
    // Never let FM 2006's startup config.xml scanner walk data\graphics\era_overrides\*
    // or data\graphics_eras\* directly (prevents 1999_00 retro logos polluting modern 2024/25 'maps'!).
    if (lpFileName && (era_is_era_overrides_wildcard_w(lpFileName) || era_is_graphics_eras_wildcard_w(lpFileName))) {
        SetLastError(ERROR_FILE_NOT_FOUND);
        return INVALID_HANDLE_VALUE;
    }
    if (g_era.gfx_overlay_present && lpFileName) {
        wchar_t remapped[MAX_PATH] = {};
        if (era_remap_virtual_wildcard_w(lpFileName, remapped, MAX_PATH)) {
            g_era_gfx_virtual_scans.fetch_add(1u, std::memory_order_relaxed);
            return orig(remapped, lpFindFileData);
        }
    }
    if (lpFileName && era_is_base_data_root_wildcard_w(lpFileName)) {
        HANDLE h = orig(lpFileName, lpFindFileData);
        if (h != INVALID_HANDLE_VALUE) {
            EraFindNextWFn orig_next = g_orig_era_find_next_w ? g_orig_era_find_next_w : &FindNextFileW;
            while (lpFindFileData && era_should_hide_data_root_entry_w(lpFindFileData->cFileName)) {
                if (!orig_next(h, lpFindFileData)) {
                    EraFindCloseFn orig_close = g_orig_era_find_close ? g_orig_era_find_close : &FindClose;
                    orig_close(h);
                    SetLastError(ERROR_NO_MORE_FILES);
                    return INVALID_HANDLE_VALUE;
                }
            }
            era_track_gfx_root_find_handle_ex(h, false, false, true);
        }
        return h;
    }
    if (lpFileName && era_is_base_gfx_root_wildcard_any_w(lpFileName)) {
        HANDLE h = orig(lpFileName, lpFindFileData);
        if (h != INVALID_HANDLE_VALUE) {
            EraFindNextWFn orig_next = g_orig_era_find_next_w ? g_orig_era_find_next_w : &FindNextFileW;
            while (lpFindFileData && era_should_hide_gfx_root_entry_w(lpFindFileData->cFileName)) {
                if (!orig_next(h, lpFindFileData)) {
                    EraFindCloseFn orig_close = g_orig_era_find_close ? g_orig_era_find_close : &FindClose;
                    orig_close(h);
                    SetLastError(ERROR_NO_MORE_FILES);
                    return INVALID_HANDLE_VALUE;
                }
            }
            era_track_gfx_root_find_handle_ex(h, g_era.gfx_overlay_present, true, false);
        }
        return h;
    }
    return orig(lpFileName, lpFindFileData);
}

static BOOL WINAPI hook_era_FindNextFileW(HANDLE hFindFile, LPWIN32_FIND_DATAW lpFindFileData) {
    EraFindNextWFn orig = g_orig_era_find_next_w ? g_orig_era_find_next_w : &FindNextFileW;
    bool hide_ov = false;
    bool hide_ge = false;
    if (hFindFile && hFindFile != INVALID_HANDLE_VALUE) {
        AcquireSRWLockShared(&g_era_find_srw);
        for (int i = 0; i < ERA_FIND_POOL_CAP; ++i) {
            if (g_era_find_pool[i].real_h == hFindFile) {
                hide_ov = g_era_find_pool[i].hide_era_overrides;
                hide_ge = g_era_find_pool[i].hide_graphics_eras;
                break;
            }
        }
        ReleaseSRWLockShared(&g_era_find_srw);
    }
    BOOL ok = orig(hFindFile, lpFindFileData);
    while (ok && lpFindFileData &&
           ((hide_ov && era_should_hide_gfx_root_entry_w(lpFindFileData->cFileName)) ||
            (hide_ge && era_should_hide_data_root_entry_w(lpFindFileData->cFileName)))) {
        ok = orig(hFindFile, lpFindFileData);
    }
    if (ok) return TRUE;
    if (g_era.gfx_overlay_present && lpFindFileData && hFindFile && hFindFile != INVALID_HANDLE_VALUE) {
        bool inject = false;
        AcquireSRWLockExclusive(&g_era_find_srw);
        for (int i = 0; i < ERA_FIND_POOL_CAP; ++i) {
            if (g_era_find_pool[i].real_h == hFindFile && g_era_find_pool[i].pending_virtual_dir) {
                g_era_find_pool[i].pending_virtual_dir = false;
                inject = true;
                break;
            }
        }
        ReleaseSRWLockExclusive(&g_era_find_srw);
        if (inject) {
            memset(lpFindFileData, 0, sizeof(*lpFindFileData));
            lpFindFileData->dwFileAttributes = FILE_ATTRIBUTE_DIRECTORY;
            wcsncpy(lpFindFileData->cFileName, kEraGfxVirtualSubdirW, MAX_PATH - 1);
            g_era_gfx_virtual_scans.fetch_add(1u, std::memory_order_relaxed);
            SetLastError(NO_ERROR);
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL WINAPI hook_era_FindClose(HANDLE hFindFile) {
    if (hFindFile && hFindFile != INVALID_HANDLE_VALUE) {
        AcquireSRWLockExclusive(&g_era_find_srw);
        for (int i = 0; i < ERA_FIND_POOL_CAP; ++i) {
            if (g_era_find_pool[i].real_h == hFindFile) {
                g_era_find_pool[i].real_h = nullptr;
                g_era_find_pool[i].pending_virtual_dir = false;
                g_era_find_pool[i].hide_era_overrides  = false;
                g_era_find_pool[i].hide_graphics_eras  = false;
                break;
            }
        }
        ReleaseSRWLockExclusive(&g_era_find_srw);
    }
    return g_orig_era_find_close ? g_orig_era_find_close(hFindFile) : FindClose(hFindFile);
}

static void install_era_find_overlay_hooks() {
    if (!g_in_fm2006_host) return;
    auto patch_slot = [](uintptr_t slot_va, void* fn_ptr, void** out_prev) -> bool {
        uintptr_t* slot = reinterpret_cast<uintptr_t*>(slot_va);
        uintptr_t cur = *slot;
        if (cur == reinterpret_cast<uintptr_t>(fn_ptr)) return true;
        if (out_prev) *out_prev = (cur >= 0x10000000u) ? reinterpret_cast<void*>(cur) : nullptr;
        DWORD old = 0u;
        if (!VirtualProtect(slot, 4, PAGE_READWRITE, &old)) return false;
        *slot = reinterpret_cast<uintptr_t>(fn_ptr);
        VirtualProtect(slot, 4, old, &old);
        return true;
    };
    bool ok1 = patch_slot(VA_ERA_DYN_FINDFIRSTW, reinterpret_cast<void*>(&hook_era_FindFirstFileW),
                          reinterpret_cast<void**>(&g_orig_era_find_first_w));
    bool ok2 = patch_slot(VA_ERA_DYN_FINDNEXTW, reinterpret_cast<void*>(&hook_era_FindNextFileW),
                          reinterpret_cast<void**>(&g_orig_era_find_next_w));
    bool ok3 = patch_slot(VA_ERA_IAT_FINDCLOSE, reinterpret_cast<void*>(&hook_era_FindClose),
                          reinterpret_cast<void**>(&g_orig_era_find_close));
    log_newgame_diag("EraGraphicsOverlay (Phase 3): FindFirstW=%d FindNextW=%d FindClose=%d overlay=%s",
                     ok1 ? 1 : 0, ok2 ? 1 : 0, ok3 ? 1 : 0,
                     g_era.gfx_overlay_present ? g_era.gfx_overlay : "inactive");
}

// =============================================================================
// 9. Forced Native DATABASE Reload on Main Menu Profile Switch + IAT CreateFileA
// =============================================================================
// Binary-verified in fm2006_2024.exe (6.0.2f72973):
//   0x00460BA0 = GAME::load_server_db_if_needed(uint8_t async_flag)
//     0x00460BF4: 0F 85 05 02 00 00 (jne 0x00460DFF -> skips load_srv_cli if boot DB already loaded!)
//   0x00464070 = GAME::load_client_db_if_needed(uint8_t async_flag)
//     0x004640AD: 0F 85 4E 02 00 00 (jne 0x00464301 -> skips load_srv_cli if client DB already loaded!)
//   0x00E3114C = IAT KERNEL32.dll!CreateFileA
static constexpr uintptr_t VA_ERA_LOAD_SRV_DB       = 0x00460BA0u;
static constexpr uintptr_t VA_ERA_LOAD_SRV_DB_SKIP  = 0x00460BF4u;
static constexpr uintptr_t VA_ERA_LOAD_CLI_DB       = 0x00464070u;
static constexpr uintptr_t VA_ERA_LOAD_CLI_DB_SKIP  = 0x004640ADu;
static constexpr uintptr_t VA_ERA_IAT_CREATEFILEA   = 0x00E3114Cu;

using EraGameLoadDbFn  = uint8_t (__thiscall*)(void* game, uint8_t async_flag);
using EraCreateFileAFn = HANDLE  (WINAPI*)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);

static EraGameLoadDbFn  g_orig_era_load_srv_db  = nullptr;
static EraGameLoadDbFn  g_orig_era_load_cli_db  = nullptr;
static EraCreateFileAFn g_orig_era_CreateFileA  = nullptr;

static bool era_patch_skip_jmp_6b(uintptr_t va, const uint8_t orig6[6], bool nop_it) {
    uint8_t* p = reinterpret_cast<uint8_t*>(va);
    static const uint8_t kNops[6] = { 0x90, 0x90, 0x90, 0x90, 0x90, 0x90 };
    const uint8_t* expect = nop_it ? orig6 : kNops;
    const uint8_t* write  = nop_it ? kNops : orig6;
    if (memcmp(p, expect, 6) != 0) return false;
    DWORD old_p = 0u;
    if (!VirtualProtect(p, 6, PAGE_EXECUTE_READWRITE, &old_p)) return false;
    memcpy(p, write, 6);
    VirtualProtect(p, 6, old_p, &old_p);
    FlushInstructionCache(GetCurrentProcess(), p, 6);
    return true;
}

static uint8_t __fastcall hook_era_load_server_db(void* game, void* /*edx*/, uint8_t async_flag) {
    static const uint8_t kSkipSrv[6] = { 0x0F, 0x85, 0x05, 0x02, 0x00, 0x00 };
    bool need_reload = false;
    char loaded_pid[32] = {};
    char wanted_pid[32] = {};
    AcquireSRWLockShared(&g_era_srw);
    strncpy(loaded_pid, g_era_loaded_srv_profile, sizeof(loaded_pid) - 1);
    strncpy(wanted_pid, g_era.profile_id, sizeof(wanted_pid) - 1);
    need_reload = (loaded_pid[0] != '\0' && _stricmp(loaded_pid, wanted_pid) != 0);
    ReleaseSRWLockShared(&g_era_srw);

    bool patched = false;
    if (need_reload) {
        era_invalidate_all_db_caches("force_srv_db_reload");
        patched = era_patch_skip_jmp_6b(VA_ERA_LOAD_SRV_DB_SKIP, kSkipSrv, true);
        g_era_db_reloads.fetch_add(1u, std::memory_order_relaxed);
        log_newgame_diag("ERA_DB_RELOAD: forcing server_db/client_db reload (loaded=%s -> active=%s, async=%u, bypass_skip=%d)",
                         loaded_pid, wanted_pid, static_cast<unsigned>(async_flag), patched ? 1 : 0);
    }
    uint8_t rc = g_orig_era_load_srv_db ? g_orig_era_load_srv_db(game, async_flag) : 0u;
    if (patched) {
        era_patch_skip_jmp_6b(VA_ERA_LOAD_SRV_DB_SKIP, kSkipSrv, false);
    }
    return rc;
}

static uint8_t __fastcall hook_era_load_client_db(void* game, void* /*edx*/, uint8_t async_flag) {
    static const uint8_t kSkipCli[6] = { 0x0F, 0x85, 0x4E, 0x02, 0x00, 0x00 };
    bool need_reload = false;
    char loaded_pid[32] = {};
    char wanted_pid[32] = {};
    AcquireSRWLockShared(&g_era_srw);
    strncpy(loaded_pid, g_era_loaded_cli_profile, sizeof(loaded_pid) - 1);
    strncpy(wanted_pid, g_era.profile_id, sizeof(wanted_pid) - 1);
    need_reload = (loaded_pid[0] != '\0' && _stricmp(loaded_pid, wanted_pid) != 0);
    ReleaseSRWLockShared(&g_era_srw);

    bool patched = false;
    if (need_reload) {
        era_invalidate_all_db_caches("force_cli_db_reload");
        patched = era_patch_skip_jmp_6b(VA_ERA_LOAD_CLI_DB_SKIP, kSkipCli, true);
        g_era_db_reloads.fetch_add(1u, std::memory_order_relaxed);
        log_newgame_diag("ERA_DB_RELOAD: forcing client_db reload (loaded=%s -> active=%s, async=%u, bypass_skip=%d)",
                         loaded_pid, wanted_pid, static_cast<unsigned>(async_flag), patched ? 1 : 0);
    }
    uint8_t rc = g_orig_era_load_cli_db ? g_orig_era_load_cli_db(game, async_flag) : 0u;
    if (patched) {
        era_patch_skip_jmp_6b(VA_ERA_LOAD_CLI_DB_SKIP, kSkipCli, false);
    }
    return rc;
}

static HANDLE WINAPI hook_era_CreateFileA(LPCSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode,
                                          LPSECURITY_ATTRIBUTES lpSec, DWORD dwCreationDisposition,
                                          DWORD dwFlags, HANDLE hTemplate) {
    LPCSTR eff = lpFileName;
    char redir_a[MAX_PATH * 2] = {};
    if (lpFileName && (dwDesiredAccess & GENERIC_WRITE) == 0u && dwCreationDisposition == OPEN_EXISTING) {
        if (era_try_redirect_db_read_a(lpFileName, redir_a, sizeof(redir_a), true)) {
            eff = redir_a;
        }
    }
    EraCreateFileAFn orig = g_orig_era_CreateFileA ? g_orig_era_CreateFileA : &CreateFileA;
    return orig(eff, dwDesiredAccess, dwShareMode, lpSec, dwCreationDisposition, dwFlags, hTemplate);
}

static void install_era_db_reload_and_ansi_hooks() {
    if (!g_in_fm2006_host) return;
    static const uint8_t b_srv[7] = { 0x6A, 0xFF, 0x68, 0x70, 0x58, 0xD9, 0x00 };
    static const uint8_t b_cli[7] = { 0x6A, 0xFF, 0x68, 0x10, 0x5C, 0xD9, 0x00 };
    g_orig_era_load_srv_db = reinterpret_cast<EraGameLoadDbFn>(
        install_hook(VA_ERA_LOAD_SRV_DB, b_srv, sizeof(b_srv),
                     reinterpret_cast<void*>(&hook_era_load_server_db), true));
    g_orig_era_load_cli_db = reinterpret_cast<EraGameLoadDbFn>(
        install_hook(VA_ERA_LOAD_CLI_DB, b_cli, sizeof(b_cli),
                     reinterpret_cast<void*>(&hook_era_load_client_db), true));

    bool ok_cfa = false;
    uintptr_t* iat_cfa = reinterpret_cast<uintptr_t*>(VA_ERA_IAT_CREATEFILEA);
    DWORD old_p = 0u;
    if (VirtualProtect(iat_cfa, 4, PAGE_READWRITE, &old_p)) {
        uintptr_t cur = *iat_cfa;
        if (cur != reinterpret_cast<uintptr_t>(&hook_era_CreateFileA)) {
            g_orig_era_CreateFileA = (cur >= 0x10000000u)
                ? reinterpret_cast<EraCreateFileAFn>(cur) : &CreateFileA;
            *iat_cfa = reinterpret_cast<uintptr_t>(&hook_era_CreateFileA);
        }
        VirtualProtect(iat_cfa, 4, old_p, &old_p);
        ok_cfa = true;
    }
    log_newgame_diag("EraDbRedirect (Module 47): load_srv_db=%d load_cli_db=%d iat_CreateFileA=%d",
                     g_orig_era_load_srv_db ? 1 : 0, g_orig_era_load_cli_db ? 1 : 0, ok_cfa ? 1 : 0);
}

// =============================================================================
// 10. O(1) Retro Era Facepack Index & Deterministic Portrait Override
// =============================================================================
// Solves FM 2006's two native portrait pitfalls for classic eras (2005/06, 2008/09):
//   1. FM 2006 scans data\graphics\ at startup (when 2024_25 is active) and
//      randomly picks 50/50 if a UID appears in two config.xml 'maps' lists
//      (0x00CAE5C6..0x00CAE5D9).
//   2. Switching to 2005/06 or 2008/09 in the Main Menu or via Save Load must
//      IMMEDIATELY override modern 2024/25 portraits for overlapping UIDs AND
//      resolve retro-only UIDs without requiring Reload Skin, while leaving
//      2024/25 & 2026/27 100% untouched.
//
// How it works:
//   * Lazily indexes <gfx_overlay_dir>\faces\part_XXX\*.png (+ direct faces\*.png)
//     into a flat open-addressed hash table (uid -> part_num) in ~20ms.
//   * Intercepts SIOS::has_picture (0x00CAE6E0) & SIOS::load_picture (0x00CAE860)
//     BEFORE modern 2024/25 lookup when active era has retro faces.
//   * Registers per-era virtual resource node:
//       graphics/_era_overlay/<profile_id>/faces/part_XXX/<uid>
//     with native 'imfl' (data root FOLDER symbol) & 'imsc'=0 (cache=false),
//     letting native FM 2006 decode, scale, and refcount the retro PNG cleanly!
struct EraFaceSlot {
    int32_t  uid;       // 0 = empty
    uint16_t part_num;  // 0 = faces\<uid>.png, 1..9999 = faces\part_XXX\<uid>.png
    uint16_t pad;
};

static EraFaceSlot* g_era_face_table      = nullptr;
static uint32_t     g_era_face_cap        = 0u;
static uint32_t     g_era_face_count      = 0u;
static uint32_t     g_era_face_built_gen  = 0xFFFFFFFFu;
static bool         g_era_face_built      = false;
static char         g_era_face_built_pid[32] = {};
static uint32_t     g_era_data_imfl_sym   = 0u;
static SRWLOCK      g_era_face_srw        = SRWLOCK_INIT;

static inline uint32_t era_face_hash_u32(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7FEB352Du;
    x ^= x >> 15;
    x *= 0x846CA68Bu;
    x ^= x >> 16;
    return x;
}

static void era_face_index_free_locked() {
    if (g_era_face_table) {
        VirtualFree(g_era_face_table, 0, MEM_RELEASE);
        g_era_face_table = nullptr;
    }
    g_era_face_cap   = 0u;
    g_era_face_count = 0u;
    g_era_face_built = false;
    g_era_face_built_gen = 0xFFFFFFFFu;
    g_era_face_built_pid[0] = '\0';
}

static void era_gfx_ov_free_locked();
static void era_legend_face_shutdown();

static void era_face_index_invalidate() {
    AcquireSRWLockExclusive(&g_era_face_srw);
    era_face_index_free_locked();
    era_gfx_ov_free_locked();
    ReleaseSRWLockExclusive(&g_era_face_srw);
}

static void era_face_index_shutdown() {
    era_face_index_invalidate();
    era_legend_face_shutdown();
}

static inline bool era_face_table_grow_locked(uint32_t min_cap) {
    uint32_t new_cap = g_era_face_cap ? (g_era_face_cap * 2u) : 16384u;
    while (new_cap < min_cap) new_cap *= 2u;
    EraFaceSlot* nt = reinterpret_cast<EraFaceSlot*>(
        VirtualAlloc(nullptr, static_cast<SIZE_T>(new_cap) * sizeof(EraFaceSlot),
                     MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!nt) return false;
    const uint32_t mask = new_cap - 1u;
    if (g_era_face_table) {
        for (uint32_t i = 0u; i < g_era_face_cap; ++i) {
            int32_t u = g_era_face_table[i].uid;
            if (u <= 0) continue;
            uint32_t idx = era_face_hash_u32(static_cast<uint32_t>(u)) & mask;
            while (nt[idx].uid != 0) idx = (idx + 1u) & mask;
            nt[idx] = g_era_face_table[i];
        }
        VirtualFree(g_era_face_table, 0, MEM_RELEASE);
    }
    g_era_face_table = nt;
    g_era_face_cap   = new_cap;
    return true;
}

static inline void era_face_table_insert_locked(int32_t uid, uint16_t part_num) {
    if (uid <= 0) return;
    if (!g_era_face_table || (g_era_face_count + 1u) * 10u >= g_era_face_cap * 7u) {
        if (!era_face_table_grow_locked(g_era_face_cap ? g_era_face_cap * 2u : 131072u)) return;
    }
    const uint32_t mask = g_era_face_cap - 1u;
    uint32_t idx = era_face_hash_u32(static_cast<uint32_t>(uid)) & mask;
    while (g_era_face_table[idx].uid != 0) {
        if (g_era_face_table[idx].uid == uid) return; // First seen wins
        idx = (idx + 1u) & mask;
    }
    g_era_face_table[idx].uid      = uid;
    g_era_face_table[idx].part_num = part_num;
    ++g_era_face_count;
}

static inline bool era_face_parse_png_uid_w(const wchar_t* fname, int32_t* out_uid) {
    if (!fname || !fname[0]) return false;
    size_t len = wcslen(fname);
    if (len < 5u || len > 16u) return false;
    if (_wcsicmp(fname + len - 4u, L".png") != 0) return false;
    uint64_t val = 0u;
    for (size_t i = 0u; i < len - 4u; ++i) {
        wchar_t c = fname[i];
        if (c < L'0' || c > L'9') return false;
        val = val * 10u + static_cast<uint64_t>(c - L'0');
        if (val > 2147483647ull) return false;
    }
    if (val == 0u) return false;
    *out_uid = static_cast<int32_t>(val);
    return true;
}

static void era_face_scan_dir_pngs_locked(const wchar_t* dir_w, uint16_t part_num) {
    wchar_t pat[MAX_PATH * 2] = {};
    _snwprintf(pat, MAX_PATH * 2 - 1u, L"%ls\\*.png", dir_w);
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileExW(pat, FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
    if (h == INVALID_HANDLE_VALUE) h = FindFirstFileW(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0u) continue;
        int32_t uid = 0;
        if (era_face_parse_png_uid_w(fd.cFileName, &uid)) {
            era_face_table_insert_locked(uid, part_num);
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

static void era_face_ensure_index_built() {
    if (!g_era.gfx_overlay_present) return;
    const uint32_t cur_gen = g_era_profile_gen.load(std::memory_order_acquire);
    AcquireSRWLockShared(&g_era_face_srw);
    if (g_era_face_built && g_era_face_built_gen == cur_gen) {
        ReleaseSRWLockShared(&g_era_face_srw);
        return;
    }
    ReleaseSRWLockShared(&g_era_face_srw);

    wchar_t ov_dir[MAX_PATH] = {};
    char pid_copy[32] = {};
    bool ov_ok = false;
    AcquireSRWLockShared(&g_era_srw);
    ov_ok = g_era.gfx_overlay_present && g_era.gfx_overlay_dir_w[0] != L'\0';
    if (ov_ok) {
        wcsncpy(ov_dir, g_era.gfx_overlay_dir_w, MAX_PATH - 1u);
        strncpy(pid_copy, g_era.profile_id, sizeof(pid_copy) - 1u);
    }
    ReleaseSRWLockShared(&g_era_srw);

    AcquireSRWLockExclusive(&g_era_face_srw);
    if (g_era_face_built && g_era_face_built_gen == cur_gen) {
        ReleaseSRWLockExclusive(&g_era_face_srw);
        return;
    }
    era_face_index_free_locked();
    g_era_face_built     = true;
    g_era_face_built_gen = cur_gen;
    strncpy(g_era_face_built_pid, pid_copy, sizeof(g_era_face_built_pid) - 1u);

    if (ov_ok) {
        wchar_t faces_root[MAX_PATH * 2] = {};
        _snwprintf(faces_root, MAX_PATH * 2 - 1u, L"%ls\\faces", ov_dir);
        DWORD fa = GetFileAttributesW(faces_root);
        if (fa != INVALID_FILE_ATTRIBUTES && (fa & FILE_ATTRIBUTE_DIRECTORY) != 0u) {
            DWORD t0 = GetTickCount();
            // 1. Direct faces\*.png (part_num == 0)
            era_face_scan_dir_pngs_locked(faces_root, 0u);
            // 2. Chunked faces\part_XXX\*.png (part_num == 1..9999)
            wchar_t sub_pat[MAX_PATH * 2] = {};
            _snwprintf(sub_pat, MAX_PATH * 2 - 1u, L"%ls\\part_*", faces_root);
            WIN32_FIND_DATAW fd{};
            HANDLE hs = FindFirstFileExW(sub_pat, FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
            if (hs == INVALID_HANDLE_VALUE) hs = FindFirstFileW(sub_pat, &fd);
            int parts_found = 0;
            if (hs != INVALID_HANDLE_VALUE) {
                do {
                    if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0u) continue;
                    if (_wcsnicmp(fd.cFileName, L"part_", 5u) != 0) continue;
                    unsigned long pnum = wcstoul(fd.cFileName + 5u, nullptr, 10);
                    if (pnum >= 1ul && pnum <= 9999ul) {
                        wchar_t part_dir[MAX_PATH * 2] = {};
                        _snwprintf(part_dir, MAX_PATH * 2 - 1u, L"%ls\\%ls", faces_root, fd.cFileName);
                        era_face_scan_dir_pngs_locked(part_dir, static_cast<uint16_t>(pnum));
                        ++parts_found;
                    }
                } while (FindNextFileW(hs, &fd));
                FindClose(hs);
            }
            DWORD dt = GetTickCount() - t0;
            if (g_era_face_count > 0u) {
                log_newgame_diag("ERA_FACE_INDEX: profile=%s indexed=%u faces across %d part_XXX folders in %ums",
                                 pid_copy, static_cast<unsigned>(g_era_face_count), parts_found, static_cast<unsigned>(dt));
            }
        }
    }
    ReleaseSRWLockExclusive(&g_era_face_srw);
}

// Pure unit-testable portrait path parser:
//   "pictures/person/7458500/portrait"          -> true, uid=7458500
//   "graphics/pictures/person/830573/portrait"  -> true, uid=830573
//   "pictures/club/602/logo"                    -> false
static inline bool era_parse_person_portrait_uid_pure(const wchar_t* in_path, size_t in_len, int32_t* out_uid) {
    if (out_uid) *out_uid = 0;
    if (!in_path || in_len < 24u || in_len > 220u) return false;
    auto eq_ci = [](const wchar_t* s, const wchar_t* pfx, size_t* plen) -> bool {
        size_t i = 0u;
        while (pfx[i]) {
            wchar_t a = s[i];
            if (!a) return false;
            if (a == L'\\') a = L'/';
            else if (a >= L'A' && a <= L'Z') a = static_cast<wchar_t>(a + (L'a' - L'A'));
            if (a != pfx[i]) return false;
            ++i;
        }
        *plen = i;
        return true;
    };
    size_t p = 0u;
    if (!eq_ci(in_path, L"pictures/person/", &p)) {
        if (!eq_ci(in_path, L"graphics/pictures/person/", &p)) return false;
    }
    size_t d0 = p;
    uint64_t val = 0u;
    while (p < in_len && in_path[p] >= L'0' && in_path[p] <= L'9') {
        val = val * 10u + static_cast<uint64_t>(in_path[p] - L'0');
        if (val > 2147483647ull) return false;
        ++p;
    }
    if (p == d0 || val == 0u || p + 9u != in_len) return false;
    size_t slen = 0u;
    if (!eq_ci(in_path + p, L"/portrait", &slen) || slen != 9u) return false;
    if (out_uid) *out_uid = static_cast<int32_t>(val);
    return true;
}

// Pure unit-testable virtual resource path builder (passed to SIOS::has_picture / load_picture,
// which automatically prepends "graphics/" -> "graphics/_era_overlay/<pid>/faces/part_XXX/<uid>").
static inline bool era_build_retro_face_res_path_pure(const char* profile_id, uint16_t part_num, int32_t uid,
                                                      wchar_t* out_rel, size_t out_cap) {
    if (!profile_id || !profile_id[0] || uid <= 0 || !out_rel || out_cap < 48u) return false;
    wchar_t pid_w[32] = {};
    size_t n = 0u;
    while (n < 31u && profile_id[n]) {
        pid_w[n] = static_cast<wchar_t>(profile_id[n]);
        ++n;
    }
    if (part_num > 0u) {
        _snwprintf(out_rel, out_cap - 1u, L"_era_overlay/%ls/faces/part_%03u/%d",
                   pid_w, static_cast<unsigned>(part_num), uid);
    } else {
        _snwprintf(out_rel, out_cap - 1u, L"_era_overlay/%ls/faces/%d", pid_w, uid);
    }
    out_rel[out_cap - 1u] = L'\0';
    return true;
}

static bool era_face_lookup_uid_live(int32_t uid, uint16_t* out_part, int32_t* out_resolved_uid,
                                     char* out_pid, size_t pid_cap) {
    if (!g_era.gfx_overlay_present || uid <= 0) return false;
    era_face_ensure_index_built();
    bool hit = false;
    uint16_t part = 0u;
    int32_t ruid = uid;
    AcquireSRWLockShared(&g_era_face_srw);
    if (g_era_face_table && g_era_face_cap > 0u && g_era_face_count > 0u) {
        const uint32_t mask = g_era_face_cap - 1u;
        auto probe = [&](int32_t q) -> bool {
            uint32_t idx = era_face_hash_u32(static_cast<uint32_t>(q)) & mask;
            while (g_era_face_table[idx].uid != 0) {
                if (g_era_face_table[idx].uid == q) {
                    part = g_era_face_table[idx].part_num;
                    ruid = q;
                    return true;
                }
                idx = (idx + 1u) & mask;
            }
            return false;
        };
        hit = probe(uid);
        if (!hit && uid >= 1800000000 && uid < 1900000000) {
            hit = probe(uid - 1800000000);
        }
        if (hit && out_pid && pid_cap > 1u) {
            strncpy(out_pid, g_era_face_built_pid, pid_cap - 1u);
            out_pid[pid_cap - 1u] = '\0';
        }
    }
    ReleaseSRWLockShared(&g_era_face_srw);
    if (hit) {
        if (out_part) *out_part = part;
        if (out_resolved_uid) *out_resolved_uid = ruid;
    }
    return hit;
}

// Binary-verified FM 2006 (6.0.2f72973) native RESOURCE_TREE registration helpers
struct EraRegFaceCtx {
    const wchar_t* full_key_w; // "graphics/_era_overlay/<pid>/faces/part_XXX/<uid>"
    bool           ok;
};

static void __cdecl era_register_retro_face_node_inner(void* raw) {
    auto* ctx = reinterpret_cast<EraRegFaceCtx*>(raw);
    using SiStrCtorWFn  = void (__thiscall*)(void*, const wchar_t*);
    using SiStrDtorFn   = void (__thiscall*)(void*);
    using SymInternFn   = uint32_t* (__thiscall*)(uint32_t*, const void*);
    using SymHasPropFn  = uint8_t   (__thiscall*)(uint32_t*, uint32_t);
    using SymGetPropFn  = void*     (__thiscall*)(uint32_t*, uint32_t);
    using SymSetPropFn  = void      (__thiscall*)(uint32_t*, uint32_t, const void*);
    using VarCtorSymFn  = void*     (__thiscall*)(void*, const uint32_t*);
    using VarCtorBoolFn = void*     (__thiscall*)(void*, uint32_t);
    using VarDtorFn     = void      (__thiscall*)(void*);
    using VarAsSymFn    = uint32_t* (__thiscall*)(void*, uint32_t*);

    auto fn_str_w  = reinterpret_cast<SiStrCtorWFn>(0x00C52090u);
    auto fn_str_d  = reinterpret_cast<SiStrDtorFn>(0x00C50B30u);
    auto fn_intern = reinterpret_cast<SymInternFn>(0x00C58ED0u);
    auto fn_has    = reinterpret_cast<SymHasPropFn>(0x00C58F60u);
    auto fn_get    = reinterpret_cast<SymGetPropFn>(0x00C58F90u);
    auto fn_set    = reinterpret_cast<SymSetPropFn>(0x00C58FB0u);
    auto fn_vsym   = reinterpret_cast<VarCtorSymFn>(0x00C75080u);
    auto fn_vbool  = reinterpret_cast<VarCtorBoolFn>(0x00C74AD0u);
    auto fn_vdtor  = reinterpret_cast<VarDtorFn>(0x00C72650u);
    auto fn_vas    = reinterpret_cast<VarAsSymFn>(0x00C72830u);

    constexpr uint32_t kIMFL = 0x696d666cu; // 'imfl'
    constexpr uint32_t kIMSC = 0x696d7363u; // 'imsc'
    constexpr uint32_t kFOLD = 0x666f6c64u; // 'fold'
    constexpr uint32_t kFLNM = 0x666c6e6du; // 'flnm'

    if (*reinterpret_cast<void* const*>(0x014ED688u) == nullptr) return;

    auto intern_w = [&](const wchar_t* w) -> uint32_t {
        uint32_t sbuf[8] = {};
        uint32_t sym = 0u;
        fn_str_w(sbuf, w);
        fn_intern(&sym, sbuf);
        fn_str_d(sbuf);
        return sym;
    };

    uint32_t res_sym = intern_w(ctx->full_key_w);
    if (!res_sym) return;
    if (fn_has(&res_sym, kIMFL) && fn_has(&res_sym, kIMSC)) {
        ctx->ok = true;
        return;
    }

    // Resolve and cache the game's native "data" root folder symbol once
    if (g_era_data_imfl_sym == 0u) {
        wchar_t data_dir[MAX_PATH] = {};
        if (g_era_exe_dir_w[0]) {
            _snwprintf(data_dir, MAX_PATH - 1u, L"%ls\\data", g_era_exe_dir_w);
            uint32_t dsym = intern_w(data_dir);
            if (dsym && (fn_has(&dsym, kFOLD) || fn_has(&dsym, kFLNM))) {
                g_era_data_imfl_sym = dsym;
            }
        }
        if (g_era_data_imfl_sym == 0u) {
            static const wchar_t* kProbes[3] = {
                L"graphics/pictures/faces/1/0",
                L"graphics/pictures/person/7458500/portrait",
                L"graphics/button/standard/button"
            };
            for (const wchar_t* pr : kProbes) {
                uint32_t ps = intern_w(pr);
                if (ps && fn_has(&ps, kIMFL)) {
                    void* vp = fn_get(&ps, kIMFL);
                    uint32_t out_s = 0u;
                    if (vp) {
                        fn_vas(vp, &out_s);
                        if (out_s) { g_era_data_imfl_sym = out_s; break; }
                    }
                }
            }
        }
    }
    if (g_era_data_imfl_sym == 0u) return;

    uint32_t var_imfl[4] = {};
    fn_vsym(var_imfl, &g_era_data_imfl_sym);
    fn_set(&res_sym, kIMFL, var_imfl);
    fn_vdtor(var_imfl);

    uint32_t var_imsc[4] = {};
    fn_vbool(var_imsc, 0u); // cache=false (matches faces/config.xml)
    fn_set(&res_sym, kIMSC, var_imsc);
    fn_vdtor(var_imsc);

    ctx->ok = true;
}

// =============================================================================
// 11B. Persistent Runtime Portrait UID Remap (donor_live_puid -> hist_face_uid)
// =============================================================================
// Allows reshaped historical regens (Balotelli, Kroos, De Gea, Henderson, and
// all 2006-2025+ waves) to load their authentic facepack portraits via BOTH
// retro era overlays and modern facepack fallback, persisted in .regens.json!
static constexpr int ERA_MAX_FACE_REMAPS = 4096;
struct EraFaceRemapEntry {
    int32_t live_puid;
    int32_t face_uid;
};
static EraFaceRemapEntry g_era_face_remaps[ERA_MAX_FACE_REMAPS] = {};
static int               g_era_face_remap_count = 0;
static SRWLOCK           g_era_face_remap_srw   = SRWLOCK_INIT;
static std::atomic<uint32_t> g_era_face_remap_hits{ 0u };

static inline void era_face_remap_clear() {
    AcquireSRWLockExclusive(&g_era_face_remap_srw);
    g_era_face_remap_count = 0;
    ReleaseSRWLockExclusive(&g_era_face_remap_srw);
}

static inline bool era_face_remap_set(int32_t live_puid, int32_t face_uid) {
    if (live_puid <= 0 || face_uid <= 0) return false;
    AcquireSRWLockExclusive(&g_era_face_remap_srw);
    for (int i = 0; i < g_era_face_remap_count; ++i) {
        if (g_era_face_remaps[i].live_puid == live_puid) {
            g_era_face_remaps[i].face_uid = face_uid;
            ReleaseSRWLockExclusive(&g_era_face_remap_srw);
            return true;
        }
    }
    bool added = false;
    if (g_era_face_remap_count < ERA_MAX_FACE_REMAPS) {
        g_era_face_remaps[g_era_face_remap_count++] = { live_puid, face_uid };
        added = true;
    }
    ReleaseSRWLockExclusive(&g_era_face_remap_srw);
    return added;
}

static inline int32_t era_face_remap_lookup(int32_t live_puid) {
    if (live_puid <= 0) return 0;
    int32_t out = 0;
    AcquireSRWLockShared(&g_era_face_remap_srw);
    for (int i = 0; i < g_era_face_remap_count; ++i) {
        if (g_era_face_remaps[i].live_puid == live_puid) {
            out = g_era_face_remaps[i].face_uid;
            break;
        }
    }
    ReleaseSRWLockShared(&g_era_face_remap_srw);
    return out;
}

static inline int era_face_remap_snapshot(EraFaceRemapEntry* out, int cap) {
    if (!out || cap <= 0) return 0;
    AcquireSRWLockShared(&g_era_face_remap_srw);
    int n = (g_era_face_remap_count < cap) ? g_era_face_remap_count : cap;
    if (n > 0) memcpy(out, g_era_face_remaps, static_cast<size_t>(n) * sizeof(EraFaceRemapEntry));
    ReleaseSRWLockShared(&g_era_face_remap_srw);
    return n;
}

// Pure unit-testable modern facepack fallback path builder for remapped historical regens:
//   attempt 0: "pictures/person/<face_uid>/portrait"
//   attempt 1: raw FM ID (18xxxxxxxx -> raw) OR modern FM24 2000xxxxxx alias (1900xxxxxx -> 2000xxxxxx)
//   attempt 2: FM24 1950xxxxxx -> 2000xxxxxx offset alias when applicable
static inline bool era_build_modern_portrait_fallback_pure(int32_t face_uid, int attempt,
                                                           wchar_t* out_rel, size_t out_cap) {
    if (face_uid <= 0 || !out_rel || out_cap < 40u) return false;
    int32_t cand = 0;
    if (attempt == 0) {
        cand = face_uid;
    } else if (attempt == 1) {
        if (face_uid >= 1800000000 && face_uid < 1900000000)      cand = face_uid - 1800000000;
        else if (face_uid >= 1900000000 && face_uid < 2000000000) cand = face_uid + 100000000;
        else return false;
    } else {
        return false;
    }
    if (cand <= 0) return false;
    _snwprintf(out_rel, out_cap - 1u, L"pictures/person/%d/portrait", cand);
    out_rel[out_cap - 1u] = L'\0';
    return true;
}

// Cross-era Legend Face Fallback Index (STRICTLY for dynamically spawned historical legends
// where remapped_face_uid > 0! Never used for start-DB 1999/00 players, preserving 100%
// face isolation on 1999/00 start squads). Searches in strict chronological earliest-portrait
// order: 2005_06 -> 2008_09 -> 2013_14 (with modern 2024_25 fallback handled by caller).
struct EraLegendFaceSlot {
    int32_t  uid;       // 0 = empty
    uint16_t part_num;  // 0 = faces\<uid>.png, 1..9999 = faces\part_XXX\<uid>.png
    uint8_t  era_idx;   // 0 = 2005_06, 1 = 2008_09, 2 = 2013_14
    uint8_t  pad;
};

static const char* const    kEraLegendFacePids[3]    = { "2005_06", "2008_09", "2013_14" };
static const wchar_t* const kEraLegendFacePidsW[3]   = { L"2005_06", L"2008_09", L"2013_14" };
static EraLegendFaceSlot*   g_era_leg_face_table     = nullptr;
static uint32_t             g_era_leg_face_cap       = 0u;
static uint32_t             g_era_leg_face_count     = 0u;
static bool                 g_era_leg_face_built     = false;
static SRWLOCK              g_era_leg_face_srw       = SRWLOCK_INIT;

static void era_legend_face_free_locked() {
    if (g_era_leg_face_table) {
        VirtualFree(g_era_leg_face_table, 0, MEM_RELEASE);
        g_era_leg_face_table = nullptr;
    }
    g_era_leg_face_cap   = 0u;
    g_era_leg_face_count = 0u;
    g_era_leg_face_built = false;
}

static void era_legend_face_shutdown() {
    AcquireSRWLockExclusive(&g_era_leg_face_srw);
    era_legend_face_free_locked();
    ReleaseSRWLockExclusive(&g_era_leg_face_srw);
}

static inline bool era_legend_face_grow_locked(uint32_t min_cap) {
    uint32_t new_cap = g_era_leg_face_cap ? (g_era_leg_face_cap * 2u) : 131072u;
    while (new_cap < min_cap) new_cap *= 2u;
    EraLegendFaceSlot* nt = reinterpret_cast<EraLegendFaceSlot*>(
        VirtualAlloc(nullptr, static_cast<SIZE_T>(new_cap) * sizeof(EraLegendFaceSlot),
                     MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!nt) return false;
    const uint32_t mask = new_cap - 1u;
    if (g_era_leg_face_table) {
        for (uint32_t i = 0u; i < g_era_leg_face_cap; ++i) {
            int32_t u = g_era_leg_face_table[i].uid;
            if (u <= 0) continue;
            uint32_t idx = era_face_hash_u32(static_cast<uint32_t>(u)) & mask;
            while (nt[idx].uid != 0) idx = (idx + 1u) & mask;
            nt[idx] = g_era_leg_face_table[i];
        }
        VirtualFree(g_era_leg_face_table, 0, MEM_RELEASE);
    }
    g_era_leg_face_table = nt;
    g_era_leg_face_cap   = new_cap;
    return true;
}

static inline void era_legend_face_insert_locked(int32_t uid, uint16_t part_num, uint8_t era_idx) {
    if (uid <= 0) return;
    if (!g_era_leg_face_table || (g_era_leg_face_count + 1u) * 10u >= g_era_leg_face_cap * 7u) {
        if (!era_legend_face_grow_locked(g_era_leg_face_cap ? g_era_leg_face_cap * 2u : 131072u)) return;
    }
    const uint32_t mask = g_era_leg_face_cap - 1u;
    uint32_t idx = era_face_hash_u32(static_cast<uint32_t>(uid)) & mask;
    while (g_era_leg_face_table[idx].uid != 0) {
        if (g_era_leg_face_table[idx].uid == uid) return; // Earliest era wins!
        idx = (idx + 1u) & mask;
    }
    g_era_leg_face_table[idx].uid      = uid;
    g_era_leg_face_table[idx].part_num = part_num;
    g_era_leg_face_table[idx].era_idx  = era_idx;
    ++g_era_leg_face_count;
}

static void era_legend_face_scan_dir_locked(const wchar_t* dir_w, uint16_t part_num, uint8_t era_idx) {
    wchar_t pat[MAX_PATH * 2] = {};
    _snwprintf(pat, MAX_PATH * 2 - 1u, L"%ls\\*.png", dir_w);
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileExW(pat, FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
    if (h == INVALID_HANDLE_VALUE) h = FindFirstFileW(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0u) continue;
        int32_t uid = 0;
        if (era_face_parse_png_uid_w(fd.cFileName, &uid)) {
            era_legend_face_insert_locked(uid, part_num, era_idx);
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

static void era_legend_face_ensure_built() {
    AcquireSRWLockShared(&g_era_leg_face_srw);
    if (g_era_leg_face_built) {
        ReleaseSRWLockShared(&g_era_leg_face_srw);
        return;
    }
    ReleaseSRWLockShared(&g_era_leg_face_srw);

    AcquireSRWLockExclusive(&g_era_leg_face_srw);
    if (!g_era_leg_face_built) {
        g_era_leg_face_built = true;
        if (g_era_exe_dir_w[0]) {
            DWORD t0 = GetTickCount();
            for (uint8_t ei = 0u; ei < 3u; ++ei) {
                wchar_t faces_root[MAX_PATH * 2] = {};
                _snwprintf(faces_root, MAX_PATH * 2 - 1u, L"%ls\\data\\graphics_eras\\%ls\\faces",
                           g_era_exe_dir_w, kEraLegendFacePidsW[ei]);
                DWORD fa = GetFileAttributesW(faces_root);
                if (fa == INVALID_FILE_ATTRIBUTES || (fa & FILE_ATTRIBUTE_DIRECTORY) == 0u) continue;
                era_legend_face_scan_dir_locked(faces_root, 0u, ei);
                wchar_t sub_pat[MAX_PATH * 2] = {};
                _snwprintf(sub_pat, MAX_PATH * 2 - 1u, L"%ls\\part_*", faces_root);
                WIN32_FIND_DATAW fd{};
                HANDLE hs = FindFirstFileExW(sub_pat, FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
                if (hs == INVALID_HANDLE_VALUE) hs = FindFirstFileW(sub_pat, &fd);
                if (hs != INVALID_HANDLE_VALUE) {
                    do {
                        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0u) continue;
                        if (_wcsnicmp(fd.cFileName, L"part_", 5u) != 0) continue;
                        unsigned long pnum = wcstoul(fd.cFileName + 5u, nullptr, 10);
                        if (pnum >= 1ul && pnum <= 9999ul) {
                            wchar_t part_dir[MAX_PATH * 2] = {};
                            _snwprintf(part_dir, MAX_PATH * 2 - 1u, L"%ls\\%ls", faces_root, fd.cFileName);
                            era_legend_face_scan_dir_locked(part_dir, static_cast<uint16_t>(pnum), ei);
                        }
                    } while (FindNextFileW(hs, &fd));
                    FindClose(hs);
                }
            }
            if (g_era_leg_face_count > 0u) {
                log_newgame_diag("ERA_LEGEND_FACE_INDEX: indexed=%u earliest cross-era portraits (2005_06->2008_09->2013_14) in %ums",
                                 static_cast<unsigned>(g_era_leg_face_count),
                                 static_cast<unsigned>(GetTickCount() - t0));
            }
        }
    }
    ReleaseSRWLockExclusive(&g_era_leg_face_srw);
}

static bool era_legend_face_lookup_uid_live(int32_t uid, uint16_t* out_part, int32_t* out_resolved_uid,
                                            char* out_pid, size_t pid_cap) {
    if (uid <= 0) return false;
    era_legend_face_ensure_built();
    bool hit = false;
    uint16_t part = 0u;
    uint8_t era_idx = 0u;
    int32_t ruid = uid;
    AcquireSRWLockShared(&g_era_leg_face_srw);
    if (g_era_leg_face_table && g_era_leg_face_cap > 0u && g_era_leg_face_count > 0u) {
        const uint32_t mask = g_era_leg_face_cap - 1u;
        auto probe = [&](int32_t q) -> bool {
            uint32_t idx = era_face_hash_u32(static_cast<uint32_t>(q)) & mask;
            while (g_era_leg_face_table[idx].uid != 0) {
                if (g_era_leg_face_table[idx].uid == q) {
                    part    = g_era_leg_face_table[idx].part_num;
                    era_idx = g_era_leg_face_table[idx].era_idx;
                    ruid    = q;
                    return true;
                }
                idx = (idx + 1u) & mask;
            }
            return false;
        };
        hit = probe(uid);
        if (!hit && uid >= 1800000000 && uid < 1900000000) {
            hit = probe(uid - 1800000000);
        }
    }
    ReleaseSRWLockShared(&g_era_leg_face_srw);
    if (hit) {
        if (out_part) *out_part = part;
        if (out_resolved_uid) *out_resolved_uid = ruid;
        if (out_pid && pid_cap > 1u) {
            const char* p = (era_idx < 3u) ? kEraLegendFacePids[era_idx] : "2005_06";
            strncpy(out_pid, p, pid_cap - 1u);
            out_pid[pid_cap - 1u] = '\0';
        }
    }
    return hit;
}

// Called from hook_bt_has_picture / hook_bt_load_picture BEFORE modern 2024/25 portrait lookup.
// Also resolves persistent donor_live_puid -> historical_face_uid remappings for ALL waves (1985-2025+)
// using earliest available cross-era portrait (active_era -> 2005_06 -> 2008_09 -> 2013_14 -> 2024_25)!
static bool era_face_prepare_override_rel_live(const wchar_t* in_path, size_t in_len,
                                               wchar_t* out_rel, size_t out_cap,
                                               int32_t* out_remapped_face_uid = nullptr) {
    if (out_remapped_face_uid) *out_remapped_face_uid = 0;
    if (!out_rel || out_cap < 64u) return false;
    int32_t uid = 0;
    if (!era_parse_person_portrait_uid_pure(in_path, in_len, &uid)) return false;

    int32_t remapped = era_face_remap_lookup(uid);
    if (remapped > 0) {
        if (out_remapped_face_uid) *out_remapped_face_uid = remapped;
        g_era_face_remap_hits.fetch_add(1u, std::memory_order_relaxed);
    }

    uint16_t part_num = 0u;
    int32_t resolved_uid = (remapped > 0) ? remapped : uid;
    char pid[32] = {};
    bool found = false;

    if (g_era.gfx_overlay_present) {
        found = era_face_lookup_uid_live(resolved_uid, &part_num, &resolved_uid, pid, sizeof(pid));
    }
    // For dynamically spawned historical legends ONLY (remapped > 0), also search earliest
    // cross-era packs (2005_06 -> 2008_09 -> 2013_14) before falling back to 2024_25!
    if (!found && remapped > 0) {
        found = era_legend_face_lookup_uid_live(remapped, &part_num, &resolved_uid, pid, sizeof(pid));
    }
    if (!found) return false;
    if (!era_build_retro_face_res_path_pure(pid, part_num, resolved_uid, out_rel, out_cap)) return false;

    if (g_in_fm2006_host) {
        wchar_t full_key[256] = {};
        _snwprintf(full_key, 255u, L"graphics/%ls", out_rel);
        EraRegFaceCtx ctx{ full_key, false };
        run_guarded_call(&era_register_retro_face_node_inner, &ctx);
        if (!ctx.ok) return false;
    }
    return true;
}

// =============================================================================
// 11C. Strict Modern Facepack Isolation for 1999/00 + O(1) Retro Logo/Kit Overlay
// =============================================================================
// Prevents unvalidated bare-UID leakage from base modern data\graphics\pictures\faces\
// into 1999/00 profiles (blank portrait is strictly better than a stranger's photo!).
// Spawned historical regens (remapped_face_uid > 0) keep their verified remap path.
static inline bool era_should_block_modern_face_fallback_pure(uint16_t start_year,
                                                              bool     gfx_overlay_present,
                                                              int32_t  remapped_face_uid) {
    return (start_year <= 1999u && gfx_overlay_present && remapped_face_uid <= 0);
}

// O(1) open-addressed hash table loaded lazily from <gfx_overlay_dir>\overlay_map.tsv
// (<canonical_lower_key>\t<rel_path_no_ext>\n) so retro 1999 logos, icons, flags & kits
// override base data\graphics\ with STRICT HIGHEST PRIORITY (without Reload Skin!).
struct EraGfxOvSlot {
    uint64_t hash;     // 0 = empty (computed 0 remapped to 1)
    uint32_t key_off;  // offset into g_era_gfx_ov_buf
    uint32_t val_off;  // offset into g_era_gfx_ov_buf
};

static char*         g_era_gfx_ov_buf       = nullptr;
static EraGfxOvSlot* g_era_gfx_ov_table     = nullptr;
static uint32_t      g_era_gfx_ov_cap       = 0u;
static uint32_t      g_era_gfx_ov_count     = 0u;
static uint32_t      g_era_gfx_ov_built_gen = 0xFFFFFFFFu;
static bool          g_era_gfx_ov_built     = false;
static char          g_era_gfx_ov_built_pid[32] = {};
static std::atomic<uint32_t> g_era_gfx_ov_hits{ 0u };

static inline uint64_t era_gfx_ov_fnv1a64(const char* s) {
    uint64_t h = 14695981039346656037ull;
    while (*s) {
        h ^= static_cast<uint8_t>(*s++);
        h *= 1099511628211ull;
    }
    return h ? h : 1ull;
}

static void era_gfx_ov_free_locked() {
    if (g_era_gfx_ov_table) {
        VirtualFree(g_era_gfx_ov_table, 0, MEM_RELEASE);
        g_era_gfx_ov_table = nullptr;
    }
    if (g_era_gfx_ov_buf) {
        VirtualFree(g_era_gfx_ov_buf, 0, MEM_RELEASE);
        g_era_gfx_ov_buf = nullptr;
    }
    g_era_gfx_ov_cap   = 0u;
    g_era_gfx_ov_count = 0u;
    g_era_gfx_ov_built = false;
    g_era_gfx_ov_built_gen = 0xFFFFFFFFu;
    g_era_gfx_ov_built_pid[0] = '\0';
}

// Pure key normalizer: strips optional "graphics/", lowercases, '\'->'/', excludes person portraits.
static inline bool era_gfx_ov_normalize_key_pure(const wchar_t* in_path, size_t in_len,
                                                 char* out_key, size_t out_cap) {
    if (!in_path || in_len < 12u || in_len > 220u || !out_key || out_cap < 32u) return false;
    char tmp[240];
    size_t o = 0u;
    bool prev_sl = false;
    for (size_t i = 0u; i < in_len && o + 1u < sizeof(tmp); ++i) {
        wchar_t wc = in_path[i];
        if (wc == 0u || wc >= 0x80u) return false;
        char c = static_cast<char>(wc);
        if (c == '\\') c = '/';
        else if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + ('a' - 'A'));
        if (c == '/') {
            if (o == 0u || prev_sl) continue;
            prev_sl = true;
        } else {
            prev_sl = false;
        }
        tmp[o++] = c;
    }
    while (o > 0u && tmp[o - 1u] == '/') --o;
    tmp[o] = '\0';

    const char* p = tmp;
    if (strncmp(p, "graphics/", 9u) == 0) p += 9u;
    if (strncmp(p, "pictures/", 9u) != 0) return false;
    if (strncmp(p + 9u, "person/", 7u) == 0) return false; // portraits handled by ERA_FACE_INDEX

    size_t plen = strlen(p);
    if (plen < 12u || plen + 1u > out_cap) return false;
    memcpy(out_key, p, plen + 1u);
    return true;
}

static bool era_gfx_ov_load_file_locked(const wchar_t* tsv_path_w, const char* pid_copy) {
    HANDLE hf = CreateFileW(tsv_path_w, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                            nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER fsz{};
    if (!GetFileSizeEx(hf, &fsz) || fsz.QuadPart <= 0 || fsz.QuadPart > (64ll * 1024ll * 1024ll)) {
        CloseHandle(hf);
        return false;
    }
    SIZE_T sz = static_cast<SIZE_T>(fsz.QuadPart);
    char* buf = reinterpret_cast<char*>(VirtualAlloc(nullptr, sz + 2u, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!buf) { CloseHandle(hf); return false; }

    DWORD rd = 0u;
    BOOL ok = ReadFile(hf, buf, static_cast<DWORD>(sz), &rd, nullptr);
    CloseHandle(hf);
    if (!ok || rd == 0u) {
        VirtualFree(buf, 0, MEM_RELEASE);
        return false;
    }
    buf[rd] = '\0';
    buf[rd + 1u] = '\0';

    // Strip optional UTF-8 BOM
    uint32_t start_off = 0u;
    if (rd >= 3u && static_cast<uint8_t>(buf[0]) == 0xEFu &&
        static_cast<uint8_t>(buf[1]) == 0xBBu && static_cast<uint8_t>(buf[2]) == 0xBFu) {
        start_off = 3u;
    }

    uint32_t lines = 1u;
    for (uint32_t i = start_off; i < rd; ++i) {
        if (buf[i] == '\n') ++lines;
    }
    uint32_t cap = 1024u;
    while (cap < lines * 2u) cap *= 2u;
    EraGfxOvSlot* tbl = reinterpret_cast<EraGfxOvSlot*>(
        VirtualAlloc(nullptr, static_cast<SIZE_T>(cap) * sizeof(EraGfxOvSlot),
                     MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!tbl) {
        VirtualFree(buf, 0, MEM_RELEASE);
        return false;
    }

    const uint32_t mask = cap - 1u;
    uint32_t count = 0u;
    uint32_t pos = start_off;
    while (pos < rd) {
        uint32_t line_start = pos;
        uint32_t tab_pos = 0xFFFFFFFFu;
        while (pos < rd && buf[pos] != '\n') {
            if (buf[pos] == '\t' && tab_pos == 0xFFFFFFFFu) tab_pos = pos;
            ++pos;
        }
        uint32_t line_end = pos;
        if (pos < rd && buf[pos] == '\n') ++pos;
        while (line_end > line_start && (buf[line_end - 1u] == '\r' || buf[line_end - 1u] == ' ')) --line_end;
        if (tab_pos == 0xFFFFFFFFu || tab_pos <= line_start || tab_pos + 1u >= line_end) continue;

        buf[tab_pos]  = '\0';
        buf[line_end] = '\0';
        const char* k = buf + line_start;
        const char* v = buf + tab_pos + 1u;
        if (!k[0] || !v[0]) continue;

        uint64_t h = era_gfx_ov_fnv1a64(k);
        uint32_t idx = static_cast<uint32_t>(h) & mask;
        bool updated = false;
        while (tbl[idx].hash != 0ull) {
            if (tbl[idx].hash == h && strcmp(buf + tbl[idx].key_off, k) == 0) {
                tbl[idx].val_off = tab_pos + 1u;
                updated = true;
                break;
            }
            idx = (idx + 1u) & mask;
        }
        if (!updated) {
            tbl[idx].hash    = h;
            tbl[idx].key_off = line_start;
            tbl[idx].val_off = tab_pos + 1u;
            ++count;
        }
    }

    g_era_gfx_ov_buf   = buf;
    g_era_gfx_ov_table = tbl;
    g_era_gfx_ov_cap   = cap;
    g_era_gfx_ov_count = count;
    strncpy(g_era_gfx_ov_built_pid, pid_copy ? pid_copy : "", sizeof(g_era_gfx_ov_built_pid) - 1u);
    g_era_gfx_ov_built_pid[sizeof(g_era_gfx_ov_built_pid) - 1u] = '\0';
    return (count > 0u);
}

static void era_gfx_ov_ensure_built() {
    if (!g_era.gfx_overlay_present) return;
    const uint32_t cur_gen = g_era_profile_gen.load(std::memory_order_acquire);
    AcquireSRWLockShared(&g_era_face_srw);
    if (g_era_gfx_ov_built && g_era_gfx_ov_built_gen == cur_gen) {
        ReleaseSRWLockShared(&g_era_face_srw);
        return;
    }
    ReleaseSRWLockShared(&g_era_face_srw);

    wchar_t ov_dir[MAX_PATH] = {};
    char pid_copy[32] = {};
    bool ov_ok = false;
    AcquireSRWLockShared(&g_era_srw);
    ov_ok = g_era.gfx_overlay_present && g_era.gfx_overlay_dir_w[0] != L'\0';
    if (ov_ok) {
        wcsncpy(ov_dir, g_era.gfx_overlay_dir_w, MAX_PATH - 1u);
        strncpy(pid_copy, g_era.profile_id, sizeof(pid_copy) - 1u);
    }
    ReleaseSRWLockShared(&g_era_srw);

    AcquireSRWLockExclusive(&g_era_face_srw);
    if (g_era_gfx_ov_built && g_era_gfx_ov_built_gen == cur_gen) {
        ReleaseSRWLockExclusive(&g_era_face_srw);
        return;
    }
    era_gfx_ov_free_locked();
    g_era_gfx_ov_built     = true;
    g_era_gfx_ov_built_gen = cur_gen;

    if (ov_ok) {
        wchar_t tsv_path[MAX_PATH * 2] = {};
        _snwprintf(tsv_path, MAX_PATH * 2 - 1u, L"%ls\\overlay_map.tsv", ov_dir);
        DWORD t0 = GetTickCount();
        if (era_gfx_ov_load_file_locked(tsv_path, pid_copy)) {
            log_newgame_diag("ERA_GFX_OVERLAY_INDEX: profile=%s indexed=%u logo/kit/flag overrides in %ums",
                             pid_copy, static_cast<unsigned>(g_era_gfx_ov_count),
                             static_cast<unsigned>(GetTickCount() - t0));
        }
    }
    ReleaseSRWLockExclusive(&g_era_face_srw);
}

static bool era_gfx_ov_lookup_key_live(const char* key_norm, wchar_t* out_rel, size_t out_cap) {
    if (!key_norm || !key_norm[0] || !out_rel || out_cap < 64u) return false;
    era_gfx_ov_ensure_built();

    bool hit = false;
    char val_utf8[240] = {};
    char pid[32] = {};
    AcquireSRWLockShared(&g_era_face_srw);
    if (g_era_gfx_ov_table && g_era_gfx_ov_buf && g_era_gfx_ov_cap > 0u && g_era_gfx_ov_count > 0u) {
        const uint32_t mask = g_era_gfx_ov_cap - 1u;
        auto probe = [&](const char* q) -> const char* {
            uint64_t h = era_gfx_ov_fnv1a64(q);
            uint32_t idx = static_cast<uint32_t>(h) & mask;
            while (g_era_gfx_ov_table[idx].hash != 0ull) {
                if (g_era_gfx_ov_table[idx].hash == h &&
                    strcmp(g_era_gfx_ov_buf + g_era_gfx_ov_table[idx].key_off, q) == 0) {
                    return g_era_gfx_ov_buf + g_era_gfx_ov_table[idx].val_off;
                }
                idx = (idx + 1u) & mask;
            }
            return nullptr;
        };
        const char* found = probe(key_norm);
        if (!found) {
            size_t klen = strlen(key_norm);
            if (klen > 10u && strcmp(key_norm + klen - 10u, "/logo/huge") == 0) {
                char alt[240] = {};
                if (klen - 5u < sizeof(alt)) {
                    memcpy(alt, key_norm, klen - 5u); // strip "/huge" -> ends in "/logo"
                    alt[klen - 5u] = '\0';
                    found = probe(alt);
                }
            }
        }
        if (found) {
            strncpy(val_utf8, found, sizeof(val_utf8) - 1u);
            strncpy(pid, g_era_gfx_ov_built_pid, sizeof(pid) - 1u);
            hit = true;
        }
    }
    ReleaseSRWLockShared(&g_era_face_srw);
    if (!hit || !val_utf8[0] || !pid[0]) return false;

    wchar_t pid_w[32] = {};
    wchar_t val_w[240] = {};
    MultiByteToWideChar(CP_UTF8, 0, pid, -1, pid_w, 32);
    if (MultiByteToWideChar(CP_UTF8, 0, val_utf8, -1, val_w, 240) <= 0) return false;

    int n = _snwprintf(out_rel, out_cap - 1u, L"_era_overlay/%ls/%ls", pid_w, val_w);
    if (n <= 0 || static_cast<size_t>(n) >= out_cap - 1u) return false;
    out_rel[out_cap - 1u] = L'\0';
    return true;
}

static bool era_gfx_overlay_prepare_rel_live(const wchar_t* in_path, size_t in_len,
                                             wchar_t* out_rel, size_t out_cap) {
    if (!g_era.gfx_overlay_present || !out_rel || out_cap < 64u) return false;
    char key_norm[240] = {};
    if (!era_gfx_ov_normalize_key_pure(in_path, in_len, key_norm, sizeof(key_norm))) return false;
    if (!era_gfx_ov_lookup_key_live(key_norm, out_rel, out_cap)) return false;

    if (g_in_fm2006_host) {
        wchar_t full_key[288] = {};
        _snwprintf(full_key, 287u, L"graphics/%ls", out_rel);
        EraRegFaceCtx ctx{ full_key, false };
        run_guarded_call(&era_register_retro_face_node_inner, &ctx);
        if (!ctx.ok) return false;
    }
    return true;
}
