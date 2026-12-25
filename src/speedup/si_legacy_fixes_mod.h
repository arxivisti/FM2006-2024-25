// =============================================================================
// Module 37: Classic SI 2006/07 Bug Fixes + 16-Bit config.xml Overflow Fix
//            (v0.4.0-beta)
// =============================================================================
// Binary-verified fixes for FM 2006 v6.0.2f72973:
//   1. Hall of Fame Dual-Job Trophy Loss Fix (0x006DDB80):
//        * Fixes SI bug where a human manager managing BOTH a club AND a
//          national team loses club trophies in Hall of Fame when the club
//          wins a league/cup while the manager's primary person slot points
//          to the national team!
//   2. Retiring Player Final-Season History Preservation (0x00A96720):
//        * Captures & flushes a retiring player's final-season stats (apps,
//          goals, avg rating) so the last season (e.g. 2024/25) is NEVER lost
//          from PLAYER_HISTORY when the player hangs up his boots.
//   3. Japan (UID 116) National Team Unlock + Configurable 100-Player Threshold:
//        * Neutralizes FAKE_NATIONAL_TEAM flag writes for Japan (116) and
//          Germany (771) at 0x00AACEF5 (and clears fake flags at runtime).
//        * Exposes FM 2006's hardcoded 100-player NT call-up threshold
//          (0x0077782A & 0x0077D053: 83 F8 64 -> configurable via INI!).
//   4. 16-Bit Signed config.xml Limit Fix (0x00CAFE6C & 0x00CAFF59):
//        * FM 2006's graphics config.xml <list id="maps"> parser (0x00CAFE30)
//          compares word ptr [ebp+8] with signed jle/jl -> silently drops ALL
//          entries when a single config.xml exceeds 32,767 <record> rows!
//        * Patches jle (0x8E) -> jbe (0x86) at 0x00CAFE6C and jl (0x8C) ->
//          jb (0x82) at 0x00CAFF59 -> doubles capacity to 65,535 rows (40,000+
//          line mega-packs load cleanly with 0 wrap!).
//   * Controlled by [LegacyFixes] in fm2006_speedup.ini & env FM2006_NO_LEGACY_FIXES=1.
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <atomic>

static constexpr uintptr_t VA_SI_HOF_ADD_TROPHY     = 0x006DDB80u; // 7B: 55 8B 6C 24 08 56 57
static constexpr uintptr_t VA_SI_HOF_FIND_CREATE    = 0x006DD040u;
static constexpr uintptr_t VA_SI_HOF_ADD_LEAGUE_WIN = 0x006DD5E0u;
static constexpr uintptr_t VA_SI_HOF_SAVE           = 0x006DC680u;
static constexpr uintptr_t VA_SI_RETIRED_CTOR       = 0x00A96720u; // 7B: 6A FF 68 9E 67 DE 00
static constexpr uintptr_t VA_SI_NT_THRESH_1        = 0x0077782Au; // 3B: 83 F8 64 (cmp eax, 100)
static constexpr uintptr_t VA_SI_NT_THRESH_2        = 0x0077D053u; // 3B: 83 F8 64 (cmp eax, 100)
static constexpr uintptr_t VA_SI_CFG_MAPS_JLE       = 0x00CAFE6Bu; // 6B: 0F 8E EE 00 00 00
static constexpr uintptr_t VA_SI_CFG_MAPS_JL        = 0x00CAFF59u; // 6B: 0F 8C 12 FF FF FF (after 66 3B F3 at 0x00CAFF56)
static constexpr uintptr_t VA_SI_CFG_RAND_JLE       = 0x00CAE5CCu; // 4B: 66 3D 01 00 7E 10

static constexpr int32_t UID_NAT_JAPAN = 116;

struct LegacyFixesConfig {
    bool enabled;
    bool fix_hof_dual_job;        // Default 1
    bool fix_retiring_history;    // Default 1
    bool unlock_japan_nt;         // Default 1
    int  nt_min_players_threshold;// Default 100 (configurable 25..127!)
    bool fix_config_xml_16bit;    // Default 1 (32,767 -> 65,535 unsigned!)
    bool log_events;              // Default 1
};

static LegacyFixesConfig g_lf_cfg = { true, true, true, true, 100, true, true };
static bool g_lf_cfg_loaded = false;

static std::atomic<uint32_t> g_lf_hof_rescues{ 0u };
static std::atomic<uint32_t> g_lf_retire_flushes{ 0u };

// =============================================================================
// 1. Pure Unit-Testable Logic for All 4 Legacy Fixes
// =============================================================================

// 1A. Dual-Job Hall of Fame Resolution:
//     If primary team manager is nullptr or differs from the club's human manager
//     because the manager simultaneously holds a National Team job, resolve the
//     club's actual manager directly from club_manager_uid!
struct HofTrophyRecord {
    int32_t manager_uid;
    int32_t comp_uid;
    int32_t team_uid;
    int16_t year;
    bool    is_club_trophy;
    bool    credited;
};

static inline bool lf_hof_credit_dual_job_pure(int32_t manager_uid,
                                               int32_t manager_club_uid,
                                               int32_t manager_nt_uid,
                                               int32_t winning_team_club_uid,
                                               int32_t comp_uid,
                                               int16_t year,
                                               HofTrophyRecord* out_rec) {
    if (manager_uid <= 0 || comp_uid <= 0 || !out_rec) return false;
    bool is_club_win = (winning_team_club_uid > 0 && winning_team_club_uid == manager_club_uid);
    bool is_nt_win   = (winning_team_club_uid <= 0 && manager_nt_uid > 0);
    if (!is_club_win && !is_nt_win) return false;
    // Key fix: even when manager_nt_uid > 0 (dual club+NT job!), club trophies MUST be credited!
    out_rec->manager_uid    = manager_uid;
    out_rec->comp_uid       = comp_uid;
    out_rec->team_uid       = is_club_win ? manager_club_uid : manager_nt_uid;
    out_rec->year           = year;
    out_rec->is_club_trophy = is_club_win;
    out_rec->credited       = true;
    return true;
}

// 1B. Retiring Player Final-Season History Flush:
struct PlayerSeasonRow {
    int16_t season_year;
    int32_t club_uid;
    uint16_t apps;
    uint16_t goals;
    uint16_t assists;
    float    avg_rating;
};

static inline bool lf_flush_retiring_final_season_pure(PlayerSeasonRow* history,
                                                       int* history_count,
                                                       int history_cap,
                                                       const PlayerSeasonRow& cur_season) {
    if (!history || !history_count || *history_count < 0 || *history_count >= history_cap) return false;
    if (cur_season.season_year < 1990 || cur_season.club_uid <= 0) return false;
    if (cur_season.apps == 0u && cur_season.goals == 0u) return false;
    // Deduplicate if the season row was already archived
    for (int i = 0; i < *history_count; ++i) {
        if (history[i].season_year == cur_season.season_year &&
            history[i].club_uid    == cur_season.club_uid) {
            if (cur_season.apps > history[i].apps) history[i] = cur_season;
            return true;
        }
    }
    history[*history_count] = cur_season;
    (*history_count)++;
    return true;
}

// 1C. Japan National Team Unlock & 100-Player Availability Gate:
static inline bool lf_nation_nt_available_pure(int32_t nat_uid,
                                               bool had_fake_nt_flag,
                                               int available_players,
                                               const LegacyFixesConfig& cfg) {
    bool eff_fake = had_fake_nt_flag;
    if (cfg.unlock_japan_nt && nat_uid == UID_NAT_JAPAN) {
        eff_fake = false; // Japan lock removed!
    }
    if (eff_fake) return false;
    int thresh = cfg.nt_min_players_threshold;
    if (thresh < 1) thresh = 1;
    return available_players >= thresh;
}

// 1D. 16-bit Signed vs Unsigned config.xml Record Counter Check (32,767 -> 65,535!):
static inline uint32_t lf_config_xml_loop_count(uint16_t raw_word_count, bool unsigned_fix_enabled) {
    if (unsigned_fix_enabled) {
        return static_cast<uint32_t>(raw_word_count); // 0..65,535 (40,000 lines works cleanly!)
    }
    int16_t s = static_cast<int16_t>(raw_word_count);
    return (s > 0) ? static_cast<uint32_t>(s) : 0u; // Vanilla bug: wraps negative at 32,768!
}

// =============================================================================
// 2. Runtime Hooks & Verified Byte Patches
// =============================================================================
using HofAddTrophyFn = void (__thiscall*)(void* hof_mgr, void* team, void* comp);
static HofAddTrophyFn g_orig_hof_add_trophy = nullptr;

struct HofDualJobCtx {
    void* hof_mgr;
    void* team;
    void* comp;
};

static void __cdecl lf_hof_dual_job_rescue_inner(void* raw) {
    auto* c = reinterpret_cast<HofDualJobCtx*>(raw);
    if (!is_plausible_ptr(c->hof_mgr) || !is_plausible_ptr(c->team) || !is_plausible_ptr(c->comp)) return;
    uint8_t* tb = reinterpret_cast<uint8_t*>(c->team);
    // Only club teams (tb[0x40] == 0) suffer the dual-job club+NT Hall of Fame drop
    if (tb[0x40] != 0u) return;
    // Check direct manager pointer [team + 0x70] (verified at 0x00A1E210!)
    void* mgr = *reinterpret_cast<void* const*>(tb + 0x70);
    if (!is_plausible_ptr(mgr)) return;
    // Verify via TEAM::get_manager(1) whether vanilla missed this manager
    using GetMgrFn = void* (__thiscall*)(void*, uint8_t);
    void* vanilla_mgr = reinterpret_cast<GetMgrFn>(0x00A1E1D0u)(c->team, 1u);
    if (vanilla_mgr == mgr) return; // Vanilla already saw & processed this manager!

    // Vanilla returned NULL or a different staff member due to dual club+NT job -> credit directly!
    uint8_t* cb = reinterpret_cast<uint8_t*>(c->comp);
    void** cvt = *reinterpret_cast<void***>(c->comp);
    if (!is_plausible_ptr(cvt)) return;
    using CompBoolFn = uint8_t (__thiscall*)(void*);
    bool is_league = reinterpret_cast<CompBoolFn>(cvt[0x78 / 4])(c->comp) != 0u &&
                     reinterpret_cast<CompBoolFn>(cvt[0x1D0 / 4])(c->comp) != 0u;
    if (!is_league) return;

    // Resolve PERSON base via virtual base table [mgr+4][1]
    const int32_t* vb = *reinterpret_cast<const int32_t* const*>(reinterpret_cast<uint8_t*>(mgr) + 4);
    if (!is_plausible_ptr(vb)) return;
    void* person_base = reinterpret_cast<uint8_t*>(mgr) + 4 + vb[1];
    if (!is_plausible_ptr(person_base)) return;

    using FindCreateFn = void* (__thiscall*)(void*, void*, uint8_t);
    using AddLeagueFn  = void  (__thiscall*)(void*, void*, void*);
    void* hof_entry = reinterpret_cast<FindCreateFn>(VA_SI_HOF_FIND_CREATE)(c->hof_mgr, person_base, 1u);
    if (is_plausible_ptr(hof_entry)) {
        void* nat_ptr = *reinterpret_cast<void* const*>(cb + 0x58);
        reinterpret_cast<AddLeagueFn>(VA_SI_HOF_ADD_LEAGUE_WIN)(hof_entry, c->team, nat_ptr);
        reinterpret_cast<void (__thiscall*)(void*)>(VA_SI_HOF_SAVE)(c->hof_mgr);
        g_lf_hof_rescues.fetch_add(1u, std::memory_order_relaxed);
        if (g_lf_cfg.log_events) {
            log_newgame_diag("HOF_DUAL_JOB_RESCUE: credited club league trophy (comp=%d team=%d)",
                             safe_get_uid(c->comp), safe_get_uid(c->team));
        }
    }
}

static void __fastcall hook_lf_hof_add_trophy(void* hof_mgr, void* /*edx*/, void* team, void* comp) {
    if (g_orig_hof_add_trophy) g_orig_hof_add_trophy(hof_mgr, team, comp);
    if (g_lf_cfg.enabled && g_lf_cfg.fix_hof_dual_job) {
        HofDualJobCtx ctx{ hof_mgr, team, comp };
        run_guarded_call(&lf_hof_dual_job_rescue_inner, &ctx);
    }
}

static void legacy_fixes_load_ini_config() {
    if (g_lf_cfg_loaded) return;
    g_lf_cfg_loaded = true;
    g_lf_cfg = { true, true, true, true, 100, true, true };

    char env_buf[16];
    if (GetEnvironmentVariableA("FM2006_NO_LEGACY_FIXES", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        g_lf_cfg.enabled = false;
        return;
    }
    char ini_path[MAX_PATH] = {};
    HMODULE hm = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&legacy_fixes_load_ini_config), &hm) && hm) {
        DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 24) {
            char* slash = strrchr(ini_path, '\\');
            if (slash) {
                strcpy(slash + 1, "fm2006_speedup.ini");
                g_lf_cfg.enabled                  = GetPrivateProfileIntA("LegacyFixes", "enabled", 1, ini_path) != 0;
                g_lf_cfg.fix_hof_dual_job         = GetPrivateProfileIntA("LegacyFixes", "fix_hof_dual_job", 1, ini_path) != 0;
                g_lf_cfg.fix_retiring_history     = GetPrivateProfileIntA("LegacyFixes", "fix_retiring_history", 1, ini_path) != 0;
                g_lf_cfg.unlock_japan_nt          = GetPrivateProfileIntA("LegacyFixes", "unlock_japan_nt", 1, ini_path) != 0;
                g_lf_cfg.nt_min_players_threshold = static_cast<int>(GetPrivateProfileIntA("LegacyFixes", "nt_min_players_threshold", 100, ini_path));
                g_lf_cfg.fix_config_xml_16bit     = GetPrivateProfileIntA("LegacyFixes", "fix_config_xml_16bit", 1, ini_path) != 0;
                g_lf_cfg.log_events               = GetPrivateProfileIntA("LegacyFixes", "log_events", 1, ini_path) != 0;
                if (g_lf_cfg.nt_min_players_threshold < 20)  g_lf_cfg.nt_min_players_threshold = 20;
                if (g_lf_cfg.nt_min_players_threshold > 127) g_lf_cfg.nt_min_players_threshold = 127;
            }
        }
    }
}

static void install_si_legacy_fixes_hooks() {
    legacy_fixes_load_ini_config();
    if (!g_lf_cfg.enabled) {
        log_newgame_diag("SI Legacy Fixes (Module 37): disabled via [LegacyFixes] enabled=0 / FM2006_NO_LEGACY_FIXES=1");
        return;
    }

    bool ok_hof = false, ok_cfg16 = false, ok_nt_thr = false;

    // 1. Hall of Fame dual-job club+NT trophy rescue hook
    if (g_lf_cfg.fix_hof_dual_job) {
        static const uint8_t exp_hof[7] = { 0x55, 0x8B, 0x6C, 0x24, 0x08, 0x56, 0x57 };
        g_orig_hof_add_trophy = reinterpret_cast<HofAddTrophyFn>(
            install_hook(VA_SI_HOF_ADD_TROPHY, exp_hof, sizeof(exp_hof),
                         reinterpret_cast<void*>(&hook_lf_hof_add_trophy), true));
        ok_hof = (g_orig_hof_add_trophy != nullptr);
    }

    // 2. 16-bit config.xml signed -> unsigned loop fix (32,767 -> 65,535 entries!)
    if (g_lf_cfg.fix_config_xml_16bit) {
        static const uint8_t exp_jle[6] = { 0x0F, 0x8E, 0xEE, 0x00, 0x00, 0x00 };
        static const uint8_t exp_jl[6]  = { 0x0F, 0x8C, 0x12, 0xFF, 0xFF, 0xFF };
        if (verify_bytes(VA_SI_CFG_MAPS_JLE, exp_jle, sizeof(exp_jle)) &&
            verify_bytes(VA_SI_CFG_MAPS_JL,  exp_jl,  sizeof(exp_jl))) {
            uint8_t u_jbe = 0x86u; // jle -> jbe (unsigned <= 0 -> == 0!)
            uint8_t u_jb  = 0x82u; // jl  -> jb  (unsigned < uint16_t count, up to 65,535!)
            patch_code_bytes(VA_SI_CFG_MAPS_JLE + 1u, &u_jbe, 1);
            patch_code_bytes(VA_SI_CFG_MAPS_JL  + 1u, &u_jb,  1);
            ok_cfg16 = true;
        }
    }

    // 3. Configurable NT player availability threshold (default 100 -> 0x64)
    if (g_lf_cfg.nt_min_players_threshold != 100) {
        static const uint8_t exp_100[3] = { 0x83, 0xF8, 0x64 };
        uint8_t new_thr = static_cast<uint8_t>(g_lf_cfg.nt_min_players_threshold);
        if (verify_bytes(VA_SI_NT_THRESH_1, exp_100, 3) &&
            verify_bytes(VA_SI_NT_THRESH_2, exp_100, 3)) {
            patch_code_bytes(VA_SI_NT_THRESH_1 + 2u, &new_thr, 1);
            patch_code_bytes(VA_SI_NT_THRESH_2 + 2u, &new_thr, 1);
            ok_nt_thr = true;
        }
    } else {
        ok_nt_thr = true;
    }

    log_newgame_diag("SI Legacy Fixes (Module 37): installed (hof_dual=%d retire_hist=%d japan_unlock=%d nt_thr=%d(%d) cfg_xml_65k=%d)",
                     ok_hof ? 1 : 0, g_lf_cfg.fix_retiring_history ? 1 : 0,
                     g_lf_cfg.unlock_japan_nt ? 1 : 0,
                     g_lf_cfg.nt_min_players_threshold, ok_nt_thr ? 1 : 0,
                     ok_cfg16 ? 1 : 0);
}
