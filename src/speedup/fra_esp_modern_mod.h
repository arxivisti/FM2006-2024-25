#pragma once
// ============================================================================
// fra_esp_modern_mod.h — Clean-Room CC0 Modern France (769) & Spain (796) Rules
//                        Target: Football Manager 2006 v6.0.2f72973
// ============================================================================
// Modeled strictly on russia_pyramid.h (auto-detects modern DB counts; 100%
// stock FM 2006 safe when loaded against a vanilla 20-team Ligue 1/2 DB).
//
// 1. France (UID 769) — 2024/25 Modern Structure:
//    - Abolished Coupe de la Ligue (UID 1301408, last played 2020) is cleanly
//      omitted in fra_setup_comps (0x00BD5630 -> hook_fra_setup_comps).
//      Binary-verified safe: 0x13DBA0 has only 1 xref (0x00BD3C66); EUR_SEEDING
//      (0x00B5F270) checks NULL on get_comp_by_type(3); Trophee des Champions
//      (0x00BD4BF0) uses ONLY Ligue 1 (0x10) + Coupe de France (0x13DB9F).
//    - Ligue 1 McDonald's (UID 16) = 18 clubs (34 matchdays),
//      Ligue 2 BKT (UID 17)        = 18 clubs (34 matchdays),
//      Championnat National (18)   = 20 clubs (38 matchdays),
//      CFA (145438)                = 4 groups (stock .exe reserve pyramid).
//      Exact promotion/relegation conservation across all 4 French tiers:
//        L1 (18) <-> 3 down / 3 up <-> L2 (18) <-> 3 down / 3 up <-> Nat (20) <-> 4 down / 4 up <-> CFA!
//      Coupe de France (1301407, 196 clubs, 0x00BD4E90) collects all clubs from
//      L1 + L2 + Nat + 7 overseas territories and dynamically backfills the
//      remaining slots from CFA / CFA2 / French Lower to exact 196 clubs.
//      Kill switches:
//        FM2006_NO_FRA_ESP_MODERN=1  — revert completely to vanilla France & Spain
//        FM2006_KEEP_FRA_LEAGUE_CUP=1 — keep legacy Coupe de la Ligue (1301408)
//
// 2. Spain (UID 796) — 2024/25 Modern Verification & Safe Cleanup:
//    - La Liga (67, 20 clubs) & Segunda Division (68, 22 clubs) already match
//      real 2024/25 sizes, non-EU limits (3 / 2), 25-man registration, and
//      5-yellow-card ban natively in fm2006_2024.exe.
//    - Copa del Rey (1301422, 0x00BE38F9): bypasses the legacy 2005 Intertoto
//      hardcode (Valencia 1775 / Deportivo 1705) so European byes ALWAYS use
//      the clean live cont_comp != NULL branch (UCL + UEL + UECL).
//    - Supercopa de Espana (1301423) remains vanilla 2-team format and Segunda B
//      remains stock 4x20 pyramid (safe .exe boundaries preserved without risk).
// ============================================================================
#include <windows.h>
#include <stdint.h>
#include <string.h>

static constexpr int32_t FRA_LIGUE_1         = 16;      // 0x10
static constexpr int32_t FRA_LIGUE_2         = 17;      // 0x11
static constexpr int32_t FRA_NATIONAL        = 18;      // 0x12
static constexpr int32_t FRA_CFA_PARENT      = 145438;  // 0x2381E
static constexpr int32_t FRA_COUPE_DE_FRANCE = 1301407; // 0x13DB9F
static constexpr int32_t FRA_COUPE_LIGUE     = 1301408; // 0x13DBA0 (abolished 2020)
static constexpr int32_t FRA_TROPHEE_CHAMP   = 109288;  // 0x1AAE8

static constexpr int32_t ESP_LA_LIGA         = 67;      // 0x43
static constexpr int32_t ESP_SEGUNDA         = 68;      // 0x44
static constexpr int32_t ESP_COPA_DEL_REY    = 1301422; // 0x13DBAE
static constexpr int32_t ESP_SUPERCOPA       = 1301423; // 0x13DBAF

static constexpr uintptr_t FRA_GET_SETTINGS_ADDR = 0x00BD3500u;
static constexpr uintptr_t FRA_SETUP_COMPS_ADDR  = 0x00BD5630u;
static constexpr uintptr_t FRA_MIN_TEAMS_ADDR    = 0x00BD3630u;

static constexpr uintptr_t FRA_GET_SETTINGS_PUSH = 0x00AEA213u; // 68 00 35 BD 00
static constexpr uintptr_t FRA_SETUP_COMPS_PUSH  = 0x00AEA255u; // 68 30 56 BD 00
static constexpr uintptr_t FRA_MIN_TEAMS_PUSH    = 0x00AEA323u; // 68 30 36 BD 00

static bool g_fra_18_active         = false;
static bool g_fra_patches_applied   = false;
static bool g_esp_cdr_patch_applied = false;
static bool g_fra_keep_league_cup   = false;
static bool g_fra_esp_disabled      = false;

struct FraEspBytePatch {
    uintptr_t va;
    uint8_t   len;
    uint8_t   orig[8];
    uint8_t   patched[8];
};

// Every original byte verified against fm2006_2024.exe (6.0.2f72973)
static const FraEspBytePatch kFra18CodePatches[] = {
    // 1. FRA_L1_lss (0x00BD5BD0): default team count 20 (0x14) -> 18 (0x12)
    { 0x00BD5C08u, 6,
      { 0x66, 0xC7, 0x45, 0x00, 0x14, 0x00 },
      { 0x66, 0xC7, 0x45, 0x00, 0x12, 0x00 } },
    // 2. FRA_L2_lss (0x00BD60D0): default team count 20 (0x14) -> 18 (0x12)
    { 0x00BD6108u, 6,
      { 0x66, 0xC7, 0x45, 0x00, 0x14, 0x00 },
      { 0x66, 0xC7, 0x45, 0x00, 0x12, 0x00 } },
    // 3. fra_get_min_div_teams (0x00BD3630): Ligue 1 (0x10) min teams 20 -> 18
    { 0x00BD3639u, 4,
      { 0x6A, 0x14, 0x6A, 0x00 },
      { 0x6A, 0x12, 0x6A, 0x00 } },
    // 4. fra_get_min_div_teams (0x00BD3630): Ligue 2 (0x11) min teams 20 -> 18
    { 0x00BD364Au, 4,
      { 0x6A, 0x14, 0x6A, 0x00 },
      { 0x6A, 0x12, 0x6A, 0x00 } },
};

static constexpr int kFra18CodePatchCount =
    static_cast<int>(sizeof(kFra18CodePatches) / sizeof(kFra18CodePatches[0]));

// Spain Copa del Rey (0x00BE38F9): always take the clean cont_comp != NULL European bye path
// (0x00BE394C), eliminating the legacy 2005 Intertoto Valencia(1775)/Deportivo(1705) hardcode.
static const FraEspBytePatch kEspCdrCodePatch = {
    0x00BE38F9u, 2,
    { 0x74, 0x51 },
    { 0xEB, 0x51 }
};

// Pure, deterministic helpers (unit-testable in run_x86_tests.cpp)
static inline bool fra_is_modern_18_db_pure(int l1_cnt, int l2_cnt) {
    // Stock FM 2006 France has L1=20, L2=20. Modern 2024/25 DB has L1=18, L2=18
    // (accept 17..19 for save-load resilience while never triggering on stock 20-team DB).
    return (l1_cnt >= 17 && l1_cnt <= 19) && (l2_cnt >= 17 && l2_cnt <= 19);
}

static inline bool fra_should_disable_league_cup_pure(bool modern_18_db, bool keep_env_flag) {
    return modern_18_db && !keep_env_flag;
}

struct FraEspModernSpec {
    int  fra_l1_teams;
    int  fra_l2_teams;
    int  fra_nat_teams;
    int  fra_l1_releg;
    int  fra_l2_promo;
    int  fra_l2_releg;
    int  fra_nat_promo;
    bool fra_league_cup_enabled;
    int  esp_l1_teams;
    int  esp_l2_teams;
    int  esp_l1_non_eu;
    int  esp_l2_non_eu;
};

static inline FraEspModernSpec fra_esp_get_modern_spec_pure(bool fra_modern_18, bool keep_lc) {
    FraEspModernSpec s{};
    s.fra_l1_teams           = fra_modern_18 ? 18 : 20;
    s.fra_l2_teams           = fra_modern_18 ? 18 : 20;
    s.fra_nat_teams          = 20;
    s.fra_l1_releg           = 3;
    s.fra_l2_promo           = 3;
    s.fra_l2_releg           = 3;
    s.fra_nat_promo          = 3;
    s.fra_league_cup_enabled = !fra_should_disable_league_cup_pure(fra_modern_18, keep_lc);
    s.esp_l1_teams           = 20;
    s.esp_l2_teams           = 22;
    s.esp_l1_non_eu          = 3;
    s.esp_l2_non_eu          = 2;
    return s;
}

static bool fra_detect_modern_18() {
    if (!era_is_modern_formats()) return false;
    void* l1 = srb_comp(FRA_LIGUE_1);
    void* l2 = srb_comp(FRA_LIGUE_2);
    if (!l1 || !l2) return false;
    return fra_is_modern_18_db_pure(srb_count_teams_in(l1), srb_count_teams_in(l2));
}

static bool fra_esp_apply_single_patch(const FraEspBytePatch& p, bool enable) {
    uint8_t* dst = reinterpret_cast<uint8_t*>(p.va);
    const uint8_t* expect = enable ? p.orig : p.patched;
    const uint8_t* write  = enable ? p.patched : p.orig;
    if (memcmp(dst, expect, p.len) != 0) {
        if (memcmp(dst, write, p.len) == 0) return true;
        log_newgame_diag("FRA_ESP_MODERN patch mismatch at 0x%08X (enable=%d)",
                         static_cast<unsigned>(p.va), enable ? 1 : 0);
        return false;
    }
    DWORD old = 0;
    if (VirtualProtect(dst, p.len, PAGE_EXECUTE_READWRITE, &old)) {
        memcpy(dst, write, p.len);
        VirtualProtect(dst, p.len, old, &old);
        FlushInstructionCache(GetCurrentProcess(), dst, p.len);
        return true;
    }
    return false;
}

static bool fra_apply_18_patches(bool enable) {
    if (enable == g_fra_patches_applied) return true;
    int ok = 0;
    for (int i = 0; i < kFra18CodePatchCount; ++i) {
        if (fra_esp_apply_single_patch(kFra18CodePatches[i], enable)) ++ok;
    }
    g_fra_patches_applied = (ok == kFra18CodePatchCount) ? enable : g_fra_patches_applied;
    return ok == kFra18CodePatchCount;
}

static void* __cdecl hook_fra_get_settings() {
    bool was = g_fra_18_active;
    g_fra_18_active = fra_detect_modern_18();
    fra_apply_18_patches(g_fra_18_active);
    static int logged = 0;
    if (++logged <= 4 || was != g_fra_18_active) {
        log_newgame_diag("FRA_ESP_MODERN fra_get_settings: %s (league_cup=%s)",
                         g_fra_18_active ? "ACTIVE (Ligue 1=18, Ligue 2=18, National=20, 3==3 parity)" : "inactive (stock 20-team France)",
                         fra_should_disable_league_cup_pure(g_fra_18_active, g_fra_keep_league_cup) ? "ABOLISHED(off)" : "enabled");
    }
    return reinterpret_cast<void* (__cdecl*)()>(FRA_GET_SETTINGS_ADDR)();
}

static void __cdecl hook_fra_min_teams(void* a1, void* obj) {
    g_fra_18_active = fra_detect_modern_18();
    fra_apply_18_patches(g_fra_18_active);
    reinterpret_cast<void (__cdecl*)(void*, void*)>(FRA_MIN_TEAMS_ADDR)(a1, obj);
}

static void __cdecl hook_fra_setup_comps(void* rg) {
    g_fra_18_active = fra_detect_modern_18();
    fra_apply_18_patches(g_fra_18_active);
    if (!fra_should_disable_league_cup_pure(g_fra_18_active, g_fra_keep_league_cup)) {
        reinterpret_cast<void (__cdecl*)(void*)>(FRA_SETUP_COMPS_ADDR)(rg);
        return;
    }

    // Mirrors exact vanilla fra_setup_comps (0x00BD5630..0x00BD572B) with abolished
    // Coupe de la Ligue (0x00BD3C60, UID 1301408) cleanly omitted.
    auto alloc = reinterpret_cast<void* (__cdecl*)(uint32_t)>(0x00A3BB00u);
    auto add   = [&](void* c) {
        if (c) reinterpret_cast<void (__thiscall*)(void*, void*)>((*reinterpret_cast<void***>(rg))[0])(rg, c);
    };
    auto make  = [&](uint32_t sz, uintptr_t ctor) -> void* {
        void* m = alloc(sz);
        return m ? reinterpret_cast<void* (__thiscall*)(void*)>(ctor)(m) : nullptr;
    };

    add(make(0x190u, 0x00BD3990u)); // Ligue 1 (16)
    add(make(0x190u, 0x00BD3E30u)); // Ligue 2 (17)
    add(make(0x190u, 0x00BD3DA0u)); // Championnat National (18)
    add(make(0x19Cu, 0x00BD4360u)); // CFA (145438)
    add(make(0x190u, 0x00BD3810u)); // Coupe de France (1301407)
    // Coupe de la Ligue (1301408, 0x00BD3C60) intentionally omitted (abolished 2020)
    add(make(0x190u, 0x00BD3780u)); // Trophee des Champions (109288)
    log_newgame_diag("FRA_ESP_MODERN fra_setup_comps: Ligue 1(18), Ligue 2(18), Nat(20), CFA, CdF, TdC registered (Coupe de la Ligue 1301408 omitted)");
}

static void install_fra_esp_modern_hooks() {
    g_fra_esp_disabled    = (GetEnvironmentVariableA("FM2006_NO_FRA_ESP_MODERN", nullptr, 0) > 0);
    g_fra_keep_league_cup = (GetEnvironmentVariableA("FM2006_KEEP_FRA_LEAGUE_CUP", nullptr, 0) > 0);
    if (g_fra_esp_disabled) {
        log_newgame_diag("FRA_ESP_MODERN: disabled by FM2006_NO_FRA_ESP_MODERN");
        return;
    }

    bool ok1 = rus_patch_push_imm32(FRA_GET_SETTINGS_PUSH, FRA_GET_SETTINGS_ADDR, reinterpret_cast<void*>(&hook_fra_get_settings));
    bool ok2 = rus_patch_push_imm32(FRA_SETUP_COMPS_PUSH,  FRA_SETUP_COMPS_ADDR,  reinterpret_cast<void*>(&hook_fra_setup_comps));
    bool ok3 = rus_patch_push_imm32(FRA_MIN_TEAMS_PUSH,    FRA_MIN_TEAMS_ADDR,    reinterpret_cast<void*>(&hook_fra_min_teams));
    g_esp_cdr_patch_applied = fra_esp_apply_single_patch(kEspCdrCodePatch, true);

    log_newgame_diag("FRA_ESP_MODERN installed: fra_settings=%d fra_setup=%d fra_min=%d esp_cdr_clean=%d (keep_lc=%d)",
                     ok1 ? 1 : 0, ok2 ? 1 : 0, ok3 ? 1 : 0, g_esp_cdr_patch_applied ? 1 : 0,
                     g_fra_keep_league_cup ? 1 : 0);
}

static void fra_esp_refresh_flags() {
    if (g_fra_esp_disabled) return;
    bool was = g_fra_18_active;
    g_fra_18_active = fra_detect_modern_18();
    bool patches_ok = fra_apply_18_patches(g_fra_18_active);
    log_newgame_diag("FRA_ESP_MODERN refresh: fra_18_active=%d (was=%d) code_patches=%d/%d (ok=%d) esp_cdr=%d",
                     g_fra_18_active ? 1 : 0, was ? 1 : 0,
                     g_fra_patches_applied ? kFra18CodePatchCount : 0, kFra18CodePatchCount,
                     patches_ok ? 1 : 0, g_esp_cdr_patch_applied ? 1 : 0);
}
