// =============================================================================
// Module 31: Actual 2024/25 FIFA World Rankings Sync (Downloads v0.2 ONLY!)
// =============================================================================
// Hooks FIFA_RANKINGS::init_new_game (VA 0x00C49930, 7B: 51 8B 15 4C AA 4E 01)
// BEFORE FM 2006 seeds every nation's 8-year FIFA history ring buffer [nat+0x120]
// and runs FIFA_RANKINGS::recalc (0x00C496E0).
//
// Why this is critical (verified from data\db\server_db.dat):
//   - Stock DB still held 2005 FIFA points: Brazil #1 (837), Czechia #4 (777),
//     USA/Mexico #5-6 (768-770), France/Spain #9-10 (737-739), Belgium #50 (585),
//     and newly-added Gibraltar/Kosovo/Montenegro all inherited Serbia's 593 pts
//     (ranking Gibraltar Top 40 in the world!).
//   - Calibrated directly to FM 2006's native 0..900 FIFA points equilibrium scale
//     (Argentina #1 = 860 .. San Marino = 115) so live post-match updates via
//     0x00C49440 / 0x00C496E0 evolve smoothly across decades without drift!
//   - Zero edits to .dat files (0 UID drift, 100% Stable DB parity), 100% native
//     Save/Load persistence, VEH-guarded, toggleable via [FifaRanking] enabled=1
//     or env FM2006_NO_FIFA_RANKING=1.
// =============================================================================
#pragma once

#include "modern_youth_mod.h"

static constexpr uintptr_t VA_FIFA_RANKINGS_INIT_NG = 0x00C49930u; // 7B: 51 8B 15 4C AA 4E 01

struct FifaRankingConfig {
    bool enabled;
    bool log_changes;
};

static FifaRankingConfig g_fifa_rank_cfg = { true, true };
static bool g_fifa_rank_cfg_loaded = false;

static void fifa_rank_load_ini_config() {
    if (g_fifa_rank_cfg_loaded) return;
    g_fifa_rank_cfg_loaded = true;
    g_fifa_rank_cfg = { true, true };

    if (mf_env_disabled("FM2006_NO_FIFA_RANKING") || mf_env_disabled("FM2006_NO_MODERN_FORMATS")) {
        g_fifa_rank_cfg.enabled = false;
        return;
    }

    char ini_path[MAX_PATH];
    HMODULE hm = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&fifa_rank_load_ini_config), &hm) && hm) {
        DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 24) {
            char* slash = strrchr(ini_path, '\\');
            if (slash) {
                strcpy(slash + 1, "fm2006_speedup.ini");
                g_fifa_rank_cfg.enabled     = (GetPrivateProfileIntA("FifaRanking", "enabled",     1, ini_path) != 0u);
                g_fifa_rank_cfg.log_changes = (GetPrivateProfileIntA("FifaRanking", "log_changes", 1, ini_path) != 0u);
            }
        }
    }
}

struct FifaNationEntry {
    int32_t nat_uid;
    int16_t fm06_pts; // Calibrated to FM 2006 native equilibrium scale (860 = #1 .. 115 = #210)
};

// Authentic 2024/25 FIFA World Ranking table (post Euro 2024 & Copa America 2024 — exact start of 2024/25 season!)
// Every single Nation UID below is 100% binary-verified from data\db\server_db.dat!
static const FifaNationEntry kFifaRanking2024Table[] = {
    // Top 1..20
    { 1649, 860 }, //  1. Argentina
    {  769, 848 }, //  2. France
    {  796, 844 }, //  3. Spain (Euro 2024 winners!)
    {  765, 832 }, //  4. England
    { 1651, 822 }, //  5. Brazil
    {  757, 814 }, //  6. Belgium
    {  784, 808 }, //  7. Netherlands
    {  788, 802 }, //  8. Portugal
    { 1653, 795 }, //  9. Colombia
    {  776, 788 }, // 10. Italy
    { 1657, 782 }, // 11. Uruguay
    {  761, 776 }, // 12. Croatia
    {  771, 772 }, // 13. Germany
    {   34, 764 }, // 14. Morocco
    {  798, 758 }, // 15. Switzerland
    {  390, 752 }, // 16. United States
    {  379, 746 }, // 17. Mexico
    {  116, 740 }, // 18. Japan
    {   41, 734 }, // 19. Senegal
    {  114, 728 }, // 20. Iran
    // 21..45
    {  764, 724 }, // 21. Denmark
    {  755, 718 }, // 22. Austria
    {  135, 712 }, // 23. South Korea
    { 1435, 706 }, // 24. Australia
    {  800, 702 }, // 25. Ukraine
    {  799, 696 }, // 26. Türkiye
    { 1654, 690 }, // 27. Ecuador
    {  787, 684 }, // 28. Poland
    {  797, 678 }, // 29. Sweden
    {  801, 674 }, // 30. Wales
    {  773, 670 }, // 31. Hungary
    {  802, 666 }, // 32. Serbia
    {  791, 662 }, // 33. Russia
    {  132, 658 }, // 34. Qatar
    {   16, 654 }, // 35. Egypt
    {   24, 650 }, // 36. Ivory Coast
    { 1658, 646 }, // 37. Venezuela
    {   38, 642 }, // 38. Nigeria
    {  364, 638 }, // 39. Canada
    {  382, 634 }, // 40. Panama
    {   51, 630 }, // 41. Tunisia
    { 1656, 626 }, // 42. Peru
    { 1652, 622 }, // 43. Chile
    {  794, 618 }, // 44. Slovakia
    {  790, 614 }, // 45. Romania
    // 46..75
    {    5, 610 }, // 46. Algeria
    {  763, 606 }, // 47. Czechia (was 777/#4 in 2005 DB!)
    {  793, 602 }, // 48. Scotland
    {  786, 598 }, // 49. Norway
    {   11, 594 }, // 50. Cameroon
    {   31, 590 }, // 51. Mali
    {  795, 586 }, // 52. Slovenia
    {  772, 582 }, // 53. Greece
    {  366, 578 }, // 54. Costa Rica
    { 1655, 574 }, // 55. Paraguay
    {  133, 570 }, // 56. Saudi Arabia
    {  115, 566 }, // 57. Iraq
    {   45, 562 }, // 58. South Africa
    {  377, 558 }, // 59. Jamaica
    {   53, 554 }, // 60. DR Congo
    {  789, 550 }, // 61. Republic of Ireland
    {  144, 546 }, // 62. Uzbekistan
    {  768, 542 }, // 63. Finland
    {   21, 538 }, // 64. Ghana
    {   12, 534 }, // 65. Cape Verde
    {  752, 530 }, // 66. Albania
    {    9, 526 }, // 67. Burkina Faso
    {  117, 522 }, // 68. Jordan
    {  143, 518 }, // 69. UAE
    {  770, 514 }, // 70. Georgia
    {  774, 510 }, // 71. Iceland
    {  781, 506 }, // 72. North Macedonia
    { 68002127, 502 }, // 73. Montenegro (was 593 template!)
    {  785, 498 }, // 74. Northern Ireland
    {  759, 494 }, // 75. Bosnia & Herzegovina
    // 76..118 (including all European mid/small nations + key OFC/CONCACAF/AFC/CAF!)
    {  130, 490 }, // 76. Oman
    {   22, 486 }, // 77. Guinea
    {  775, 482 }, // 78. Israel
    {  376, 478 }, // 79. Honduras
    {  107, 474 }, // 80. Bahrain
    {  760, 470 }, // 81. Bulgaria
    {   19, 466 }, // 82. Gabon
    {  780, 462 }, // 83. Luxembourg
    {  375, 458 }, // 84. Haiti
    {  380, 454 }, // 85. Curaçao
    {    6, 450 }, // 86. Angola
    {  110, 446 }, // 87. China PR
    { 1650, 442 }, // 88. Bolivia
    {   17, 438 }, // 89. Equatorial Guinea
    {   54, 434 }, // 90. Zambia
    { 1438, 430 }, // 91. New Zealand
    {  137, 426 }, // 92. Syria
    {    7, 422 }, // 93. Benin
    {  754, 418 }, // 94. Armenia
    {  758, 414 }, // 95. Belarus
    { 1662, 410 }, // 96. Palestine
    {  140, 406 }, // 97. Thailand
    {  389, 402 }, // 98. Trinidad & Tobago
    { 68002128, 398 }, // 99. Kosovo (was 593 template!)
    {   52, 394 }, // 100. Uganda
    {  119, 388 }, // 101. Kazakhstan
    {  373, 384 }, // 102. Guatemala
    {  121, 380 }, // 103. Kyrgyzstan
    {   35, 376 }, // 104. Mozambique
    {   36, 372 }, // 105. Namibia
    {   25, 368 }, // 106. Kenya
    {  370, 364 }, // 107. El Salvador
    {  756, 358 }, // 108. Azerbaijan
    {   23, 352 }, // 109. Guinea-Bissau
    {   29, 348 }, // 110. Madagascar
    {   49, 344 }, // 111. Congo
    {   48, 340 }, // 112. Tanzania
    {  766, 334 }, // 113. Estonia
    {  762, 330 }, // 114. Cyprus
    {  767, 316 }, // 115. Faroe Islands
    {  777, 310 }, // 116. Latvia
    {  779, 304 }, // 117. Lithuania
    {  783, 290 }, // 118. Moldova
    { 1437, 258 }, // 119. Fiji
    { 1441, 250 }, // 120. Tahiti
    {  782, 240 }, // 121. Malta
    { 1439, 232 }, // 122. Papua New Guinea
    {  753, 224 }, // 123. Andorra
    {  778, 165 }, // 124. Liechtenstein (FIFA ~#199, was 331!)
    { 68002129, 160 }, // 125. Gibraltar (FIFA ~#198, was 593 template!)
    {  792, 115 }, // 126. San Marino (FIFA #210, was 229!)
};

// Pure unit-testable FIFA 2024/25 points mapper (returns 0 for non-FIFA territories)
static inline int16_t fifa24_compute_nation_points(int32_t nat_uid, int16_t db_rep, bool is_fifa) {
    if (!is_fifa) return 0;
    int16_t era_pts = era_fifa_lookup_pts(nat_uid);
    if (era_pts > 0) return era_pts;
    if (!era_is_modern_formats()) return 0; // Retro eras (e.g. 1999/00) NEVER fall back to 2024 table!
    const int n = static_cast<int>(sizeof(kFifaRanking2024Table) / sizeof(kFifaRanking2024Table[0]));
    for (int i = 0; i < n; ++i) {
        if (kFifaRanking2024Table[i].nat_uid == nat_uid) {
            return kFifaRanking2024Table[i].fm06_pts;
        }
    }
    // Smooth rep-derived fallback for remaining ~85 smaller FIFA nations (keeps ranks ~115..209 strictly realistic!)
    int32_t r = db_rep;
    if (r < 0) r = 0;
    if (r > 4000) r = 4000;
    int32_t pts = 120 + (r * 240) / 3500;
    if (pts < 120) pts = 120;
    if (pts > 365) pts = 365;
    return static_cast<int16_t>(pts);
}

using FifaInitNgFn = void (__thiscall*)(void* fifa_mgr);
static FifaInitNgFn g_orig_fifa_init_ng = nullptr;

static void __cdecl fifa_rank_presync_inner(void* /*arg*/) {
    DbTable* nat_db = *reinterpret_cast<DbTable**>(VA_NATION_DB_TABLE);
    if (!is_plausible_ptr(nat_db) || !is_plausible_ptr(nat_db->arr)) return;
    int32_t total = nat_db->arr->count;
    if (total <= 0 || total > 1024) return;

    int updated = 0;
    int16_t pts_arg = 0, pts_fra = 0, pts_esp = 0, pts_eng = 0, pts_bra = 0, pts_ukr = 0, pts_gib = 0, pts_lie = 0;
    for (int32_t i = 0; i < total; ++i) {
        void* nat = get_array_elem(nat_db->arr, i);
        if (!is_plausible_ptr(nat)) continue;
        uint8_t* nb = reinterpret_cast<uint8_t*>(nat);
        void* cont = *reinterpret_cast<void* const*>(nb + 0xC8);
        if (!is_plausible_ptr(cont)) continue;
        bool is_fifa = (nb[0xE8] != 0u);
        int32_t uid  = safe_get_uid(nat);
        int16_t rep  = *reinterpret_cast<const int16_t*>(nb + 0xFC);
        int16_t pts  = fifa24_compute_nation_points(uid, rep, is_fifa);
        if (is_fifa && pts > 0) {
            *reinterpret_cast<int16_t*>(nb + 0x11E) = pts;
            ++updated;
            if (uid == 1649) pts_arg = pts;
            else if (uid == 769) pts_fra = pts;
            else if (uid == 796) pts_esp = pts;
            else if (uid == 765) pts_eng = pts;
            else if (uid == 1651) pts_bra = pts;
            else if (uid == 800) pts_ukr = pts;
            else if (uid == 68002129) pts_gib = pts;
            else if (uid == 778) pts_lie = pts;
        }
    }
    if (g_fifa_rank_cfg.log_changes) {
        log_newgame_diag("FIFA_RANKING_2024: synced %d FIFA nations before init_new_game (ARG=%d FRA=%d ESP=%d ENG=%d BRA=%d | UKR=%d | GIB=%d LIE=%d)",
                         updated, pts_arg, pts_fra, pts_esp, pts_eng, pts_bra, pts_ukr, pts_gib, pts_lie);
    }
}

static void __fastcall hook_fifa_rankings_init_ng(void* fifa_mgr, void* /*edx*/) {
    if (g_fifa_rank_cfg.enabled && (era_is_modern_formats() || g_era_fifa_init.n_nations > 0)) {
        run_guarded_call(&fifa_rank_presync_inner, nullptr);
    }
    if (g_orig_fifa_init_ng) g_orig_fifa_init_ng(fifa_mgr);
}

static void install_modern_fifa_ranking_hooks() {
    fifa_rank_load_ini_config();
    if (!g_fifa_rank_cfg.enabled) {
        log_newgame_diag("ModernFormats Module 31 (FIFA World Rankings 2024/25): disabled via [FifaRanking] enabled=0 / FM2006_NO_FIFA_RANKING=1");
        return;
    }
    static const uint8_t exp_init[7] = { 0x51, 0x8B, 0x15, 0x4C, 0xAA, 0x4E, 0x01 };
    g_orig_fifa_init_ng = reinterpret_cast<FifaInitNgFn>(
        install_hook(VA_FIFA_RANKINGS_INIT_NG, exp_init, sizeof(exp_init),
                     reinterpret_cast<void*>(&hook_fifa_rankings_init_ng), true));
    log_newgame_diag("ModernFormats Module 31 (FIFA World Rankings 2024/25): installed (init_ng=%d table=%d nations)",
                     g_orig_fifa_init_ng ? 1 : 0,
                     static_cast<int>(sizeof(kFifaRanking2024Table) / sizeof(kFifaRanking2024Table[0])));
}
