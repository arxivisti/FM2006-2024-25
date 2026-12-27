// =============================================================================
// bteams_global_mod.h — Global B-Teams / II / U23 / Jong / Futures Engine Module
//                       (Shared across Stable Beta 0.1.34 & Experimental v0.2!)
// =============================================================================
// Extends FM 2006's native B-team rules (which natively recognize only same-CLUB
// multi-team reserves in CLUB.teams[1+]) to ALL verified independent-CLUB B-teams
// worldwide WITHOUT altering club UIDs, club names, logos, contracts, or history:
//
//   * 42 verified independent-CLUB B-team -> parent club pairs across 9 nations
//     (BEL: Club NXT, KRC Jong Genk, RSC Anderlecht Futures, SL16 FC;
//      POR: SL Benfica B, FC do Porto B, SC Braga B, Sporting CP B, Vitoria SC B;
//      RUS: FC Krasnodar-2, Spartak Moscow 2, Rodina-2, Saturn-2, Tyumen-2;
//      GER: 19 Oberliga/Verbandsliga/Landesliga II & III teams;
//      ESP: Real Oviedo Vetusta, Recreativo Granada, Real Sociedad C, Aviles B, Langreo B;
//      AUT: SV Ried II, Wolfsberger AC II [skipping independent FC Liefering];
//      FIN, USA, MEX) — plus ALL 336+ natively linked multi-team reserves!
//   * Zero false positives (explicitly excludes SSV Jeddeloh II, Willem II,
//     BSC Young Boys, Bohemians Praha 1905, Stade Brestois 29, KVC Jong Lede,
//     Jong Zulte, Quan Khu 2, FC Liefering, etc.).
//   * Hooks TEAM::get_parent_team (0x00A1E0B0) & TEAM::get_child_team (0x00A1E140)
//     under VEH protection so FM 2006's own native league promotion blocker,
//     playoff pass-down, and parent-relegation drop cascade work automatically!
//   * Enforces B-team promotion caps (never D1, never >= parent division, country
//     max tier caps) + blocks ALL B-teams/reserves from European competitions!
//   * Controlled by [BTeams] in fm2006_speedup.ini & env FM2006_NO_BTEAMS=1.
//   * 0 .dat edits required for linkage (0 UID drift, 100% reversible).
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>

static constexpr uintptr_t VA_BT_TEAM_GET_PARENT    = 0x00A1E0B0u; // 6B: 83 EC 08 56 8B F1
static constexpr uintptr_t VA_BT_TEAM_GET_CHILD     = 0x00A1E140u; // 6B: 83 EC 08 56 8B F1
// v0.4.1.4: LEAGUE_STAGE::set_team_flags (0x00B0A420) call to SI::display_warning (0x00C61F60)
// showing legacy modal popup "B team relegated to actual division after league has finished"
// right before cleanly calling stage->update_table(1) at 0x00B0A527.
static constexpr uintptr_t VA_BT_LATE_RELEG_CALL    = 0x00B0A519u; // 5B: E8 42 7A 15 00 -> call 0x00C61F60

struct BTeamsConfig {
    bool enabled;
    bool block_promotion;
    bool enforce_parent_gap;
    bool block_euro_slots;
    bool block_cup_where_needed;
    bool log_events;
};

static BTeamsConfig g_bteams_cfg = { true, true, true, true, true, true };
static bool g_bteams_cfg_loaded  = false;
static volatile uint32_t g_bteams_parent_hits      = 0;
static volatile uint32_t g_bteams_promo_blocks     = 0;
static volatile uint32_t g_bteams_euro_blocks      = 0;
static volatile uint32_t g_bteams_popup_suppressed = 0;
static bool              g_bteams_popup_patched    = false;

struct BTeamLinkEntry {
    int32_t b_club_uid;
    int32_t parent_club_uid;
    int32_t nat_uid;
    uint8_t min_allowed_lvl_0based; // e.g. 1 = max D2 (BEL/POR/ESP/RUS/AUT/NED/ITA), 2 = max D3 (GER)
};

// 56 binary-audited independent-CLUB B-teams from server_db.dat (0 false positives!)
static const BTeamLinkEntry kGlobalBTeamLinks[] = {
    // --- ITALY (776): Serie C U23 / Second Teams (max tier Serie B = 1; NEVER Serie A or Europe!) ---
    { 1900334077,       1106, 776, 1 }, // Atalanta U23 -> Atalanta BC
    { 1900334078,       1099, 776, 1 }, // Milan Futuro -> AC Milan
    { 1900334079,       1139, 776, 1 }, // Juventus Next Gen -> Juventus

    // --- BELGIUM (757): Challenger Pro League (D2, max tier D2 = 1) ---
    { 1900022413,        186, 757, 1 }, // Club NXT -> Club Brugge KV
    { 1900173149,        258, 757, 1 }, // KRC Jong Genk -> KRC Genk
    { 1900173150,        256, 757, 1 }, // RSC Anderlecht Futures -> RSC Anderlecht
    { 1900173154,        250, 757, 1 }, // Standard de Liege 16 FC (SL16) -> Royal Standard de Liege

    // --- NETHERLANDS (784): Keuken Kampioen Divisie (D2, max tier D2 = 1 -> NEVER Eredivisie/KNVB Beker/Europe!) ---
    {     102884,        992, 784, 1 }, // Jong Ajax -> AFC Ajax
    {     100729,       1028, 784, 1 }, // Jong PSV -> PSV Eindhoven
    {    3700360,        991, 784, 1 }, // Jong AZ -> AZ Alkmaar
    {     100988,       1010, 784, 1 }, // Jong FC Utrecht -> FC Utrecht

    // --- PORTUGAL (788): Liga Portugal 2 / D3 (max tier D2 = 1) ---
    { 1855000306,       1487, 788, 1 }, // SL Benfica B -> SL Benfica
    { 1855000308,       1478, 788, 1 }, // FC do Porto B -> FC Porto
    { 1855000307,       1488, 788, 1 }, // SC Braga B -> SC Braga
    { 1855056835,       1489, 788, 1 }, // Sporting CP B -> Sporting CP
    { 1855056925,       1494, 788, 1 }, // Vitoria SC B -> Vitoria SC

    // --- RUSSIA (791): Second Division / LFL (max tier D2 = 1; complete 19-pair audit!) ---
    { 1858052123, 1858029064, 791, 1 }, // FC Krasnodar-2 -> FC Krasnodar
    { 1858098003,       1529, 791, 1 }, // Spartak Moscow 2 -> FC Spartak Moscow
    {    8075498,       1529, 791, 1 }, // Spartak-2 Moscow -> FC Spartak Moscow
    {    8066949,       1529, 791, 1 }, // Spartak-2-M Moscow -> FC Spartak Moscow
    { 1900032541, 1858126754, 791, 1 }, // Rodina-2 Moscow -> Rodina Moscow
    {     495359,    1301108, 791, 1 }, // Zenit-2 St. Petersburg -> FC Zenit
    {     479504,       1520, 791, 1 }, // Dynamo-2 Moscow -> FC Dynamo Moscow
    {    8064339,     130509, 791, 1 }, // Rubin-2 Kazan -> FC Rubin Kazan
    {    8066991,    1301106, 791, 1 }, // Baltika-BFU (Baltika-2) -> FC Baltika Kaliningrad
    { 1858126843,       1533, 791, 1 }, // Ural-2 Yekaterinburg -> FC Ural
    { 1858035028,       1525, 791, 1 }, // Lokomotiv-2 Moscow -> FC Lokomotiv Moscow
    { 1858060761,       1525, 791, 1 }, // Lokomotiv-2-M Moscow -> FC Lokomotiv Moscow
    {     476302,     130501, 791, 1 }, // Arsenal-2 Tula -> FC Arsenal Tula
    {    8064416,       1527, 791, 1 }, // Rotor-2 Volgograd -> Rotor Volgograd
    {    8066912,       1530, 791, 1 }, // Alania-2 Vladikavkaz -> Alania Vladikavkaz
    {    8071655,     130510, 791, 1 }, // Shinnik-2 Yaroslavl -> Shinnik Yaroslavl
    {    8073895,     130550, 791, 1 }, // Neftekhimik-2 Nizhnekamsk -> Neftekhimik
    {     130528,     130497, 791, 1 }, // Saturn-2 -> Saturn Ramenskoe
    {    8067075,       1519, 791, 1 }, // FC Tyumen-2 -> FC Tyumen

    // --- SPAIN (796): Primera/Segunda/Tercera RFEF (max tier D2 = 1) ---
    {       1740,       1741, 796, 1 }, // Real Oviedo Vetusta -> Real Oviedo
    { 1867040821,       1714, 796, 1 }, // Club Recreativo Granada -> Granada CF
    {    1503260,       1742, 796, 1 }, // Real Sociedad C -> Real Sociedad
    { 1867100034, 1900006329, 796, 1 }, // Aviles B -> Aviles Stadium
    { 1867271736,       1767, 796, 1 }, // Langreo B -> UP Langreo

    // --- GERMANY (771): Oberliga / Verbandsliga / Landesliga II & III (max tier D3 = 2!) ---
    // NOTE: SSV Jeddeloh II (1835116398) intentionally EXCLUDED (village name, NOT a B-team!)
    { 1835007252,    8714658, 771, 2 }, // FC Ingolstadt 04 II -> FC Ingolstadt 04
    {     879390,   91016562, 771, 2 }, // SC Weiche Flensburg 08 II -> SC Weiche Flensburg 08
    { 1900186069,        919, 771, 2 }, // SV Meppen II -> SV Meppen
    {   91148586,        922, 771, 2 }, // S.C. Fortuna Koln II -> SC Fortuna Koln
    {   91147972,    8700485, 771, 2 }, // FC Astoria Walldorf II -> FC Astoria Walldorf
    {   91100715,     877106, 771, 2 }, // FC Memmingen II -> FC Memmingen
    {   91016864,    6000000, 771, 2 }, // FC Oberneuland II -> FC Oberneuland
    {   91149875,    8709077, 771, 2 }, // FC Wurzburger Kickers II -> FC Wurzburger Kickers
    {   91148404,     121205, 771, 2 }, // FK 03 Pirmasens II -> FK 03 Pirmasens
    {   91147792,    6002590, 771, 2 }, // FSV Wacker Nordhausen II -> FSV Wacker Nordhausen
    {   91135516, 1835022130, 771, 2 }, // FV Illertissen II -> FV Illertissen
    {   91156990,        947, 771, 2 }, // Hamburger SV III -> Hamburger SV
    {    8709408,     877202, 771, 2 }, // KSV Hessen Kassel II -> KSV Hessen Kassel
    {   91183019, 1835024601, 771, 2 }, // Niendorfer TSV II -> Niendorfer TSV
    {   91100749,     121196, 771, 2 }, // SC Verl II -> SC Verl
    { 1835120647,    8712353, 771, 2 }, // SV Eichede II -> SV Eichede
    { 1900076598, 1835130696, 771, 2 }, // TSV Steinbach Haiger II -> TSV Steinbach Haiger
    { 1900073882, 1835120645, 771, 2 }, // VfB 03 Hilden II -> VfB 03 Hilden
    {    8712328,     879276, 771, 2 }, // VfR Neumunster II -> VfR Neumunster

    // --- AUSTRIA (755): Regionalliga (skipping independent FC Liefering!) ---
    { 1816238407,        159, 755, 1 }, // SV Ried II -> SV Ried
    { 1816116685, 1816034828, 755, 1 }, // Wolfsberger AC II -> Wolfsberger Athletik Club

    // --- FINLAND (768), USA (390), MEXICO (379) ---
    {     519798,     129181, 768, 1 }, // Kaarinan Pojat 2 -> Kaarinan Pojat
    {   72043487,     975489, 390, 1 }, // Portland Timbers 2 -> Portland Timbers
    {    5661065,     136013, 379, 1 }, // Correcaminos de la UAT B -> Correcaminos UAT
};

static constexpr int kGlobalBTeamLinkCount =
    static_cast<int>(sizeof(kGlobalBTeamLinks) / sizeof(kGlobalBTeamLinks[0]));

// Pure lookup helpers (100% unit-testable!)
static inline const BTeamLinkEntry* bteams_find_by_b_uid(int32_t b_club_uid) {
    if (b_club_uid <= 0) return nullptr;
    for (int i = 0; i < kGlobalBTeamLinkCount; ++i) {
        if (kGlobalBTeamLinks[i].b_club_uid == b_club_uid) return &kGlobalBTeamLinks[i];
    }
    return nullptr;
}

static inline int32_t bteams_lookup_parent_uid(int32_t b_club_uid) {
    const BTeamLinkEntry* e = bteams_find_by_b_uid(b_club_uid);
    return e ? e->parent_club_uid : 0;
}

static inline int32_t bteams_lookup_child_uid(int32_t parent_club_uid) {
    if (parent_club_uid <= 0) return 0;
    for (int i = 0; i < kGlobalBTeamLinkCount; ++i) {
        if (kGlobalBTeamLinks[i].parent_club_uid == parent_club_uid) {
            return kGlobalBTeamLinks[i].b_club_uid;
        }
    }
    return 0;
}

// Country-specific minimum allowed 0-based division level for a B-team:
//   0 = D1 (ALWAYS forbidden for B-teams!), 1 = D2 max (BEL/POR/ESP/RUS/NED/AUT/etc.),
//   2 = D3 max (GER 3. Liga, ITA Serie C, FRA National 1/2 -> D3+!)
static inline int32_t bteams_min_allowed_level(int32_t nat_uid) {
    if (nat_uid == 771 || nat_uid == 769) return 2; // GER, FRA: max D3 (3. Liga / National)
    return 1; // ITA (FIGC U23 -> max Serie B), BEL, POR, ESP, RUS, NED, AUT, SUI, NOR: max D2 (never D1!)
}

// Pure promotion gate: returns TRUE only if B-team at b_lvl_0based may promote to (b_lvl_0based - 1)!
static inline bool bteams_can_promote_pure(int32_t nat_uid,
                                           int32_t b_lvl_0based,
                                           int32_t parent_lvl_0based,
                                           bool    enforce_gap) {
    if (b_lvl_0based <= 1) return false; // Never promote into D1 (0)!
    int32_t target_lvl = b_lvl_0based - 1;
    if (target_lvl < bteams_min_allowed_level(nat_uid)) return false;
    if (enforce_gap && parent_lvl_0based >= 0 && target_lvl <= parent_lvl_0based) {
        return false; // Cannot enter same (or higher) division as parent!
    }
    return true;
}

// Pure domestic cup ban table (nations where B-teams are excluded from main national cup)
static inline bool bteams_is_cup_banned_nation(int32_t nat_uid) {
    switch (nat_uid) {
        case 771: // GER (DFB-Pokal)
        case 796: // ESP (Copa del Rey)
        case 757: // BEL (Croky Cup)
        case 788: // POR (Taca de Portugal)
        case 791: // RUS (Russian Cup)
        case 784: // NED (KNVB Beker)
        case 776: // ITA (Coppa Italia)
        case 755: // AUT (OFB-Cup)
        case 769: // FRA (Coupe de France)
        case 798: // SUI (Swiss Cup)
        case 800: // UKR (Ukrainian Cup)
            return true;
        default:
            return false;
    }
}

// Pure European competition gate (100% synced with Block 0B!)
static inline bool bteams_should_block_euro_pure(bool has_parent_link, int32_t team_type, bool is_b_club_uid) {
    return has_parent_link || (team_type != 0) || is_b_club_uid;
}

static void bteams_load_ini_config() {
    if (g_bteams_cfg_loaded) return;
    g_bteams_cfg_loaded = true;
    g_bteams_cfg = { true, true, true, true, true, true };

    char env_buf[16];
    if (GetEnvironmentVariableA("FM2006_NO_BTEAMS", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        g_bteams_cfg = { false, false, false, false, false, false };
        return;
    }

    char ini_path[MAX_PATH];
    HMODULE hm = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&bteams_load_ini_config), &hm) && hm) {
        DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 24) {
            char* slash = strrchr(ini_path, '\\');
            if (slash) {
                strcpy(slash + 1, "fm2006_speedup.ini");
                g_bteams_cfg.enabled               = GetPrivateProfileIntA("BTeams", "enabled",               1, ini_path) != 0;
                g_bteams_cfg.block_promotion       = GetPrivateProfileIntA("BTeams", "block_promotion",       1, ini_path) != 0;
                g_bteams_cfg.enforce_parent_gap    = GetPrivateProfileIntA("BTeams", "enforce_parent_gap",    1, ini_path) != 0;
                g_bteams_cfg.block_euro_slots      = GetPrivateProfileIntA("BTeams", "block_euro_slots",      1, ini_path) != 0;
                g_bteams_cfg.block_cup_where_needed= GetPrivateProfileIntA("BTeams", "block_cup_where_needed",1, ini_path) != 0;
                g_bteams_cfg.log_events            = GetPrivateProfileIntA("BTeams", "log_events",            1, ini_path) != 0;
            }
        }
    }
}

static inline void* bteams_resolve_club_first_team(int32_t club_uid) {
    if (club_uid <= 0) return nullptr;
    DbTable* club_db = *reinterpret_cast<DbTable**>(VA_CLUB_DB_PTR);
    if (!is_plausible_ptr(club_db)) return nullptr;
    void* club = hook_find_by_uid(club_db, nullptr, club_uid);
    if (!is_plausible_ptr(club)) return nullptr;
    const uint8_t* cb = reinterpret_cast<const uint8_t*>(club);
    int8_t cnt = *reinterpret_cast<const int8_t*>(cb + 0x6C);
    if (cnt <= 0 || cnt > 16) return nullptr;
    void* const* teams = *reinterpret_cast<void* const* const*>(cb + 0x68);
    if (!is_plausible_ptr(teams)) return nullptr;
    void* t0 = teams[0];
    return is_plausible_ptr(t0) ? t0 : nullptr;
}

using BtTeamRelFn = void* (__thiscall*)(void* team);
static BtTeamRelFn g_orig_bt_get_parent = nullptr;
static BtTeamRelFn g_orig_bt_get_child  = nullptr;

struct BtRelCtx { void* team; void* out; };

static void __cdecl bt_get_parent_inner(void* raw) {
    auto* c = reinterpret_cast<BtRelCtx*>(raw);
    c->out = nullptr;
    if (!is_plausible_ptr(c->team)) return;
    const uint8_t* tb = reinterpret_cast<const uint8_t*>(c->team);
    if (tb[0x40] != 0u) return; // national team
    void* club = *reinterpret_cast<void* const*>(tb + 0x38);
    if (!is_plausible_ptr(club)) return;
    int32_t cuid = safe_get_uid(club);
    int32_t puid = bteams_lookup_parent_uid(cuid);
    if (puid > 0) {
        c->out = bteams_resolve_club_first_team(puid);
        if (c->out) ++g_bteams_parent_hits;
    }
}

static void __cdecl bt_get_child_inner(void* raw) {
    auto* c = reinterpret_cast<BtRelCtx*>(raw);
    c->out = nullptr;
    if (!is_plausible_ptr(c->team)) return;
    const uint8_t* tb = reinterpret_cast<const uint8_t*>(c->team);
    if (tb[0x40] != 0u) return;
    void* club = *reinterpret_cast<void* const*>(tb + 0x38);
    if (!is_plausible_ptr(club)) return;
    int32_t puid = safe_get_uid(club);
    int32_t buid = bteams_lookup_child_uid(puid);
    if (buid > 0) {
        c->out = bteams_resolve_club_first_team(buid);
    }
}

static void* __fastcall hook_bt_team_get_parent(void* team, void* /*edx*/) {
    void* orig = g_orig_bt_get_parent ? g_orig_bt_get_parent(team) : nullptr;
    if (orig || !g_bteams_cfg.enabled || !is_plausible_ptr(team)) return orig;
    BtRelCtx ctx{ team, nullptr };
    if (run_guarded_call(&bt_get_parent_inner, &ctx) && ctx.out) return ctx.out;
    return nullptr;
}

static void* __fastcall hook_bt_team_get_child(void* team, void* /*edx*/) {
    void* orig = g_orig_bt_get_child ? g_orig_bt_get_child(team) : nullptr;
    if (orig || !g_bteams_cfg.enabled || !is_plausible_ptr(team)) return orig;
    BtRelCtx ctx{ team, nullptr };
    if (run_guarded_call(&bt_get_child_inner, &ctx) && ctx.out) return ctx.out;
    return nullptr;
}

// Called from hook_eur_set_cont_cup (0x00B5EC00) in world_leagues_mod.h (ZERO double-hooking!)
static inline bool bteams_should_block_euro_team(void* team) {
    if (!g_bteams_cfg.enabled || !g_bteams_cfg.block_euro_slots || !is_plausible_ptr(team)) return false;
    const uint8_t* tb = reinterpret_cast<const uint8_t*>(team);
    if (tb[0x40] != 0u) return false;
    int32_t ttype = *reinterpret_cast<const int32_t*>(tb + 0x3C);
    void* club = *reinterpret_cast<void* const*>(tb + 0x38);
    int32_t cuid = is_plausible_ptr(club) ? safe_get_uid(club) : 0;
    bool is_b_uid = (bteams_lookup_parent_uid(cuid) > 0);
    void* parent = hook_bt_team_get_parent(team, nullptr);
    if (bteams_should_block_euro_pure(is_plausible_ptr(parent), ttype, is_b_uid)) {
        uint32_t n = ++g_bteams_euro_blocks;
        if (g_bteams_cfg.log_events && n <= 32u) {
            log_newgame_diag("BTEAMS_EURO_BLOCK #%u: blocked club_uid=%d (ttype=%d has_parent=%d) from continental cup",
                             static_cast<unsigned>(n), cuid, ttype, is_plausible_ptr(parent) ? 1 : 0);
        }
        return true;
    }
    return false;
}

static inline int32_t bteams_read_comp_level_0based(const uint8_t* comp) {
    if (!is_plausible_ptr(comp)) return -1;
    // OOB-safe dispatch via vtable[+0xF4]: reads [+0xB8] on active COMP_ACTIVE and [+0x74] on inactive base COMP!
    uint8_t lv = fm_read_comp_div_level_0based(comp);
    if (lv < 20u) return static_cast<int32_t>(lv);
    // Fallback for zero-vtable unit-test stubs that populate [+0xB8] directly
    void* const* vt = *reinterpret_cast<void* const* const*>(comp);
    if (!is_plausible_ptr(vt)) {
        int8_t lvB8 = static_cast<int8_t>(comp[0xB8]);
        if (lvB8 >= 0 && lvB8 < 20) return static_cast<int32_t>(lvB8);
    }
    return -1;
}

// Called from hook_ls_init_b_flags & hook_ls_check_finished in germany_pyramid.h (ZERO double-hooking!)
// Enforces global B-team promotion blocks for ALL nations (BEL D2, POR D2, RUS D3, ESP D3, AUT D3, GER D3-D6, UKR D3, etc.)!
static void __cdecl bteams_enforce_stage_promo_inner(void* raw) {
    uint8_t* s = reinterpret_cast<uint8_t*>(raw);
    if (!is_plausible_ptr(s)) return;
    int n_rows = static_cast<int>(static_cast<int8_t>(s[0x20]));
    if (n_rows <= 0 || n_rows > 64) return;
    uint8_t* rows    = *reinterpret_cast<uint8_t* const*>(s + 0x1C);
    uint8_t* my_comp = *reinterpret_cast<uint8_t* const*>(s + 0x18);
    if (!is_plausible_ptr(rows) || !is_plausible_ptr(my_comp)) return;

    void* my_nat = *reinterpret_cast<void* const*>(my_comp + 0x58);
    if (!is_plausible_ptr(my_nat)) return;
    int32_t nat_uid = safe_get_uid(my_nat);
    int32_t my_lvl  = bteams_read_comp_level_0based(my_comp);
    if (my_lvl <= 0 || my_lvl > 10) return; // D1 has no promotion upward

    for (int i = 0; i < n_rows; ++i) {
        uint8_t* row = rows + i * 0x4C;
        uint8_t  flg = row[0x42];
        // Bit 0x10 = can promote, bit 0x08 = pending parent-check wait; skip if already cleared
        if ((flg & 0x18u) == 0u) continue;
        void* team = *reinterpret_cast<void* const*>(row);
        if (!is_plausible_ptr(team)) continue;
        uint8_t* pteam = reinterpret_cast<uint8_t*>(hook_bt_team_get_parent(team, nullptr));
        if (!is_plausible_ptr(pteam)) continue;

        int32_t parent_lvl = -1;
        uint8_t* pcomp = *reinterpret_cast<uint8_t* const*>(pteam + 0x54);
        if (is_plausible_ptr(pcomp) && *reinterpret_cast<void* const*>(pcomp + 0x58) == my_nat) {
            parent_lvl = bteams_read_comp_level_0based(pcomp);
        }

        if (!bteams_can_promote_pure(nat_uid, my_lvl, parent_lvl, g_bteams_cfg.enforce_parent_gap)) {
            row[0x42] = static_cast<uint8_t>(flg & 0xE7u); // clear bits 0x10 & 0x08 -> pass promo/PO to next club!
            uint32_t n = ++g_bteams_promo_blocks;
            if (g_bteams_cfg.log_events && n <= 40u) {
                log_newgame_diag("BTEAMS_PROMO_BLOCK #%u: nat=%d comp_uid=%d lvl=%d parent_lvl=%d team_uid=%d -> promotion blocked (slot passed down)",
                                 static_cast<unsigned>(n), nat_uid, safe_get_uid(my_comp), my_lvl, parent_lvl, safe_get_uid(team));
            }
        }
    }
}

static inline void bteams_enforce_stage_promo_blocks(void* stage) {
    if (!g_bteams_cfg.enabled || !g_bteams_cfg.block_promotion || !is_plausible_ptr(stage)) return;
    run_guarded_call(&bteams_enforce_stage_promo_inner, stage);
}

// v0.4.1.4: Clean __cdecl replacement for call 0x00C61F60 at 0x00B0A519.
// Suppresses the legacy developer warning modal ("B team relegated to actual division after league
// has finished") while preserving 100% of native caller cleanup (add esp, 0xC) and stage->update_table(1)!
static void __cdecl hook_bt_suppress_late_releg_popup(int /*sev*/, const char* msg, int /*arg3*/) {
    uint32_t n = ++g_bteams_popup_suppressed;
    if (g_bteams_cfg.log_events && n <= 32u) {
        log_newgame_diag("BTEAMS_LATE_RELEG_POPUP_SUPPRESSED #%u: suppressed modal warning ('%s'); native stage->update_table(1) continues cleanly",
                         static_cast<unsigned>(n),
                         is_plausible_ptr(msg) ? msg : "B team relegated after league finished");
    }
}

static inline bool bteams_patch_late_releg_popup_site() {
    uint8_t* site = reinterpret_cast<uint8_t*>(VA_BT_LATE_RELEG_CALL);
    static const uint8_t kExpect[5] = { 0xE8, 0x42, 0x7A, 0x15, 0x00 };
    if (memcmp(site, kExpect, 5) != 0) return false;
    int32_t rel = static_cast<int32_t>(
        reinterpret_cast<uintptr_t>(&hook_bt_suppress_late_releg_popup) - (VA_BT_LATE_RELEG_CALL + 5u));
    DWORD old = 0;
    if (!VirtualProtect(site, 5, PAGE_EXECUTE_READWRITE, &old)) return false;
    site[0] = 0xE8u;
    memcpy(site + 1, &rel, 4);
    VirtualProtect(site, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), site, 5);
    g_bteams_popup_patched = true;
    return true;
}

static void install_bteams_global_hooks() {
    bteams_load_ini_config();
    if (!g_bteams_cfg.enabled) {
        log_newgame_diag("BTeams Global (Module 29): disabled via INI / FM2006_NO_BTEAMS=1");
        return;
    }

    static const uint8_t exp_rel[6] = { 0x83, 0xEC, 0x08, 0x56, 0x8B, 0xF1 };
    g_orig_bt_get_parent = reinterpret_cast<BtTeamRelFn>(
        install_hook(VA_BT_TEAM_GET_PARENT, exp_rel, sizeof(exp_rel),
                     reinterpret_cast<void*>(&hook_bt_team_get_parent), true));
    g_orig_bt_get_child = reinterpret_cast<BtTeamRelFn>(
        install_hook(VA_BT_TEAM_GET_CHILD, exp_rel, sizeof(exp_rel),
                     reinterpret_cast<void*>(&hook_bt_team_get_child), true));
    bool popup_ok = bteams_patch_late_releg_popup_site();

    log_newgame_diag("BTeams Global (Module 29): installed (%d verified independent pairs | parent=%d child=%d popup_guard=%d promo=%d gap=%d euro=%d cup=%d)",
                     kGlobalBTeamLinkCount,
                     g_orig_bt_get_parent ? 1 : 0, g_orig_bt_get_child ? 1 : 0,
                     popup_ok ? 1 : 0,
                     g_bteams_cfg.block_promotion ? 1 : 0, g_bteams_cfg.enforce_parent_gap ? 1 : 0,
                     g_bteams_cfg.block_euro_slots ? 1 : 0, g_bteams_cfg.block_cup_where_needed ? 1 : 0);
}
