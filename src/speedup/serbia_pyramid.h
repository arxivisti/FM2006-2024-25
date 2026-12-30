// ============================================================================
// v24: SERBIA PYRAMID - removes the 2005 "Serbia and Montenegro" slots from the YUG rule group.
// Active only when the database is the fixed one (db_2024_srb, serbia\build_serbia_db.py): the former
// Montenegrin groups 5745020 (2nd level) and 5754888 (3rd level) have no teams. Otherwise every
// function below behaves exactly like the original game.
//
//   SuperLiga 132321 (16)  --2 down / 2 up-->  Prva liga 5776050 (16, the only group of parent 132322)
//   Prva liga  --4 down / 4 up (group champions)-->  Srpska liga: Beograd, Vojvodina, Zapad, Istok (16 each)
//   (real 2023/24: 2 direct + 2 play-offs each way; FM06 cannot play those play-offs)
//
// Engine pieces (FM 2006 6.0.2, YUG rule group):
//   yug_get_settings 0x00BA4600, yug_get_minimum_division_teams 0x00BA4840, yug_setup_comps 0x00BA7460
//   second-level parent 0x00BA6460 (children: Serbia idx0, Montenegro idx1), third-level parent 0x00BA7130
//   (Beograd, Istok, Montenegro, Zapad, Vojvodina), parent ordering of promoted teams 0x00BA65C0 (2 groups
//   hard-coded), relegation target from SuperLiga 0x00BA5270, SuperLiga stage settings (4 down) 0x00BA7850,
//   region assignment for clubs without one 0x00BA5190 (alternates SRB/MNE), cup qualifying for
//   Montenegro 0x00BA5CC0 (teams from the Montenegrin groups).
// ============================================================================
static constexpr int32_t SRB_SUPER = 132321, SRB_PRVA_PARENT = 132322, SRB_PRVA = 5776050, SRB_LOWER = 132323;
static constexpr int32_t SRB_SRPSKA_PARENT = 147006, SRB_MNE2 = 5745020, SRB_MNE3 = 5754888;
static bool g_srb_active = false;
static bool g_ukr_active = false;   // ukraine_pyramid.h

static void* srb_comp(int32_t uid) {
    DbTable* comp_db = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
    return is_plausible_ptr(comp_db) ? hook_find_by_uid(comp_db, nullptr, uid) : nullptr;
}
static int srb_count_teams_in(void* comp) {
    DbTable* team_db = *reinterpret_cast<DbTable**>(VA_TEAM_DB_PTR);
    if (!comp || !is_plausible_ptr(team_db) || !is_plausible_ptr(team_db->arr)) return -1;
    StepArray* tarr = team_db->arr;
    int32_t tcnt = tarr->count;
    if (tcnt <= 0 || tcnt > 500000 || !is_plausible_ptr(tarr->data)) return -1;
    int n = 0;
    for (int32_t i = 0; i < tcnt; ++i) {
        uint8_t* t = reinterpret_cast<uint8_t*>(get_array_elem(tarr, i));
        if (is_plausible_ptr(t) && *reinterpret_cast<void**>(t + 0x54) == comp) ++n;
    }
    return n;
}
static bool srb_detect() {
    if (!era_is_modern_formats()) return false;
    void* m2 = srb_comp(SRB_MNE2); void* m3 = srb_comp(SRB_MNE3); void* pr = srb_comp(SRB_PRVA);
    if (!m2 || !m3 || !pr) return false;
    int n2 = srb_count_teams_in(m2), n3 = srb_count_teams_in(m3), np = srb_count_teams_in(pr);
    return n2 == 0 && n3 == 0 && np > 0;
}

// ---- yug_get_settings: decide active / inactive ------------------------------------------------
using YugGetSettingsFn = void* (__cdecl*)();
static YugGetSettingsFn g_orig_yug_get_settings = nullptr;
static void* __cdecl hook_yug_get_settings() {
    bool was = g_srb_active;
    g_srb_active = srb_detect();
    static int logged = 0;
    if (++logged <= 4 || was != g_srb_active)
        log_newgame_diag("SRB_PYRAMID yug_get_settings: %s", g_srb_active
                         ? "ACTIVE (SuperLiga 16, Prva liga 16, Srpska liga 4x16; Montenegrin groups removed)"
                         : "inactive (old database) - stock Serbia");
    void* rgs = g_orig_yug_get_settings();
    if (g_srb_active && rgs) {
        // stock FM06 offered only SuperLiga and Prva liga as playable levels; add the Srpska liga (4 groups)
        reinterpret_cast<void (__thiscall*)(void*, int32_t, int32_t, int32_t)>(VA_RGS_ADD_DIV)(rgs, SRB_SRPSKA_PARENT, 2, 2);
    }
    return rgs;
}

// ---- yug_get_minimum_division_teams ----------------------------------------------------------------
static void __cdecl hook_yug_min_teams(void* /*a1*/, void* obj) {
    auto set = reinterpret_cast<void (__thiscall*)(void*, int32_t, int32_t, int32_t, int32_t, int32_t)>(0x00AA7BF0u);
    if (!g_srb_active) {                                  // original values
        set(obj, SRB_SUPER, 0, 0x10, -2, 0); set(obj, SRB_PRVA, 0, 0x14, -2, 0); set(obj, SRB_MNE2, 0, 0x0A, -2, 0);
        set(obj, 5770142, 0, 0x12, -2, 0);   set(obj, 5770143, 0, 0x12, -2, 0);  set(obj, SRB_MNE3, 0, 0x0C, -2, 0);
        set(obj, 5754884, 0, 0x12, -2, 0);   set(obj, 5754885, 0, 0x14, -2, 0);  set(obj, SRB_LOWER, 0, 0x50, -1, 0);
        return;
    }
    set(obj, SRB_SUPER, 0, 0x10, -2, 0); set(obj, SRB_PRVA, 0, 0x10, -2, 0);
    set(obj, 5770142, 0, 0x10, -2, 0);   set(obj, 5770143, 0, 0x10, -2, 0);
    set(obj, 5754884, 0, 0x10, -2, 0);   set(obj, 5754885, 0, 0x10, -2, 0);
    set(obj, SRB_LOWER, 0, 0x50, -1, 0);
}

// ---- yug_setup_comps: same objects, without the Montenegrin groups --------------------------------
static int srb_detach_child(uint8_t* parent, int32_t uid) {
    if (!is_plausible_ptr(parent)) return 0;
    void** kids = *reinterpret_cast<void***>(parent + 0x194);
    int8_t n = static_cast<int8_t>(parent[0x198]);
    if (!is_plausible_ptr(kids) || n <= 0 || n > 16) return 0;
    for (int i = 0; i < n; ++i) {
        if (is_plausible_ptr(kids[i]) && call_get_uid(kids[i]) == uid) {
            for (int j = i; j + 1 < n; ++j) kids[j] = kids[j + 1];
            kids[n - 1] = nullptr;
            parent[0x198] = static_cast<uint8_t>(n - 1);
            return 1;
        }
    }
    return 0;
}
static void __cdecl hook_yug_setup_comps(void* rg) {
    auto alloc = reinterpret_cast<void* (__cdecl*)(uint32_t)>(0x00A3BB00u);
    auto add = [&](void* c) { if (c) reinterpret_cast<void (__thiscall*)(void*, void*)>((*reinterpret_cast<void***>(rg))[0])(rg, c); };
    auto make = [&](uint32_t size, uintptr_t ctor) -> uint8_t* {
        void* m = alloc(size);
        return m ? reinterpret_cast<uint8_t*>(reinterpret_cast<void* (__thiscall*)(void*)>(ctor)(m)) : nullptr;
    };
    uint8_t* first = make(0x190, 0x00BA4AC0u);            // SuperLiga
    uint8_t* second = make(0x1A0, 0x00BA6460u);           // Prva liga parent (+ Serbia, Montenegro groups)
    uint8_t* third = make(0x1A0, 0x00BA7130u);            // Srpska liga parent (+ 5 groups)
    uint8_t* cup = make(0x190, 0x00BA4960u);              // Kup Srbije
    if (g_srb_active) {
        int a = srb_detach_child(second, SRB_MNE2);
        int b = srb_detach_child(third, SRB_MNE3);
        log_newgame_diag("SRB_PYRAMID setup_comps: Montenegrin groups removed (2nd level %d, 3rd level %d); groups now %d + %d",
                         a, b, second ? static_cast<int8_t>(second[0x198]) : -1, third ? static_cast<int8_t>(third[0x198]) : -1);
    }
    add(first); add(second); add(third); add(cup);
}

// ---- Prva liga parent: order of teams promoted from the Srpska liga (was: 2 groups hard-coded) ----
using SrbOrderFn = uint8_t (__thiscall*)(void* parent, void* list);
static SrbOrderFn g_orig_srb_order = nullptr;
static uint8_t __fastcall hook_srb_order(void* parent, void*, void* list) {
    if (!g_srb_active) return g_orig_srb_order(parent, list);
    return 1;                                             // one group: every promoted team goes to the Prva liga
}

// ---- relegation target from the SuperLiga: always the Prva liga ---------------------------------------
using SrbTargetFn = void* (__thiscall*)(void* self, void* team);
static SrbTargetFn g_orig_srb_target = nullptr;
static void* __fastcall hook_srb_target(void* self, void*, void* team) {
    if (!g_srb_active) return g_orig_srb_target(self, team);
    return srb_comp(SRB_PRVA);
}

// ---- new-game region assignment for clubs without one (alternated Serbia / Montenegro) ------------
using ClubAddRegionFn = void (__thiscall*)(void* club, void* comp);
static ClubAddRegionFn g_orig_club_add_region = nullptr;
static void __fastcall hook_club_add_region(void* club, void*, void* comp) {
    if (g_srb_active && reinterpret_cast<uintptr_t>(__builtin_return_address(0)) == 0x00BA5255u &&
        is_plausible_ptr(comp) && call_get_uid(comp) == SRB_MNE2) {
        void* p = srb_comp(SRB_PRVA);
        if (p) comp = p;
    }
    g_orig_club_add_region(club, comp);
}

// ---- Kup Srbije qualifying -----------------------------------------------------------------------
// Serbian path (0x00BA58B0) fills from the lower leagues 132323; the old Montenegrin path (0x00BA5CC0)
// took its 20 clubs from 5745020 + 5754888, which are empty now. The Montenegrin path now takes Serbian
// lower-league clubs instead, split by uid so that no club can be in both paths: even uid -> Serbian path,
// odd uid -> the second path.
using CompTeamsAddFn = uint32_t (__cdecl*)(int32_t uid, void* list, int32_t a3, int32_t a4, int32_t a5, int32_t a6);
static CompTeamsAddFn g_orig_comp_teams_add = nullptr;
static void srb_keep_parity(void* list, uint16_t from, int parity) {
    if (!is_plausible_ptr(list)) return;
    uint8_t* l = reinterpret_cast<uint8_t*>(list);
    void** data = *reinterpret_cast<void***>(l + 4);
    uint16_t n = *reinterpret_cast<uint16_t*>(l + 8);
    if (!is_plausible_ptr(data) || n <= from) return;
    uint16_t w = from;
    for (uint16_t i = from; i < n; ++i) {
        void* t = data[i];
        if (is_plausible_ptr(t) && (call_get_uid(t) & 1) == parity) data[w++] = t;
    }
    for (uint16_t i = w; i < n; ++i) data[i] = nullptr;
    *reinterpret_cast<uint16_t*>(l + 8) = w;
}
static uint32_t __cdecl hook_comp_teams_add(int32_t uid, void* list, int32_t a3, int32_t a4, int32_t a5, int32_t a6) {
    if (!g_srb_active) return g_orig_comp_teams_add(uid, list, a3, a4, a5, a6);
    uintptr_t ra = reinterpret_cast<uintptr_t>(__builtin_return_address(0));
    uint16_t before = is_plausible_ptr(list) ? *reinterpret_cast<uint16_t*>(reinterpret_cast<uint8_t*>(list) + 8) : 0;
    if (ra == 0x00BA5ABCu && uid == SRB_LOWER) {          // Serbian path, lower-league pool
        uint32_t r = g_orig_comp_teams_add(uid, list, a3, a4, a5, a6);
        srb_keep_parity(list, before, 0);
        return r;
    }
    if (ra == 0x00BA5D54u && uid == SRB_MNE2) {           // second path: lower leagues instead of Montenegro
        uint32_t r = g_orig_comp_teams_add(SRB_LOWER, list, a3, a4, a5, a6);
        srb_keep_parity(list, before, 1);
        static int logged = 0;
        if (++logged <= 3)
            log_newgame_diag("SRB_PYRAMID Kup Srbije: second qualifying path from Serbian lower leagues (%u clubs)",
                             static_cast<unsigned>(*reinterpret_cast<uint16_t*>(reinterpret_cast<uint8_t*>(list) + 8)));
        return r;
    }
    if (ra == 0x00BA5D69u && uid == SRB_MNE3) return 0;   // second Montenegrin source: nothing to add
    return g_orig_comp_teams_add(uid, list, a3, a4, a5, a6);
}

// called by hook_lss_releg (germany_pyramid.h): SuperLiga relegates 2 (was 4: 3 SRB + 1 MNE group)
static void srb_fix_relegation(void* lss, uintptr_t ra, int32_t uid, int32_t& places) {
    if (g_srb_active && ra == 0x00BA7931u && uid == SRB_PRVA_PARENT) {
        // the table marks relegated rows from lss+0x14 (stock: 3) - must equal the 2 promoted from the Prva liga,
        // or the season-end move (0x00AFAF30) cancels every move between the two leagues
        uint8_t* l = reinterpret_cast<uint8_t*>(lss);
        static int logged = 0;
        if (++logged <= 3) log_newgame_diag("SRB_PYRAMID SuperLiga relegation: %d -> 2 (table marks %u -> 2)",
                                            places, is_plausible_ptr(lss) ? l[0x14] : 0);
        places = 2;
        if (is_plausible_ptr(lss)) l[0x14] = 2;
    }
}

// ---- season-end check: league sizes after the moves (0x00AFAF30, one call per nation) --------------
using SeasonMovesFn = void (__thiscall*)(void* self, void* comps);
static SeasonMovesFn g_orig_season_moves = nullptr;
static void srbger_sizes(char* line, size_t cap) {
    static const int32_t uids[] = { 22, 23, 1970000031, 26, 27, 1970000032, 1970000033, 1970000034,
                                    SRB_SUPER, SRB_PRVA, 5754885, 5754884, 5770142, 5770143,
                                    5314301, 5314302, 5314303, 5314304, 5314305 };
    int pos = 0; line[0] = 0;
    for (int32_t u : uids) {
        void* c = srb_comp(u);
        if (!c) continue;
        int n = srb_count_teams_in(c);
        if (pos >= 0 && pos < static_cast<int>(cap) - 24) pos += snprintf(line + pos, cap - pos, " %d=%d", u, n);
    }
}
static void ukr_pool_snapshot();
static void ukr_pool_lottery();
static void __fastcall hook_season_moves(void* self, void*, void* comps) {
    static char last[512] = "";
    static int logged = 0;
    bool watch = (g_srb_active || g_ger_active || g_ukr_active) && logged < 40;
    char now[512];
    if (watch && !last[0]) { srbger_sizes(last, sizeof(last)); log_newgame_diag("LEAGUE_SIZES before season-end moves:%s", last); ++logged; }
    ukr_pool_snapshot();
    g_orig_season_moves(self, comps);
    ukr_pool_lottery();
    if (watch) {
        srbger_sizes(now, sizeof(now));
        if (strcmp(now, last) != 0) {
            uint32_t date = *reinterpret_cast<const volatile uint32_t*>(0x014EAB38u);
            log_newgame_diag("LEAGUE_SIZES after season-end moves (day=%u year=%u):%s", date & 0xFFFFu, date >> 16, now);
            memcpy(last, now, sizeof(last)); ++logged;
        }
    }
}

static void install_serbia_pyramid() {
    static const uint8_t b_set[6]  = { 0x53, 0x55, 0x56, 0x57, 0x6A, 0x58 };
    static const uint8_t b_min[5]  = { 0x56, 0x8B, 0x74, 0x24, 0x0C };
    static const uint8_t b_comp[6] = { 0x56, 0x68, 0x90, 0x01, 0x00, 0x00 };
    static const uint8_t b_ord[6]  = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
    static const uint8_t b_tgt[9]  = { 0x83, 0xEC, 0x0C, 0x8B, 0x0D, 0x34, 0xAA, 0x4E, 0x01 };
    static const uint8_t b_reg[6]  = { 0x83, 0xEC, 0x0C, 0x53, 0x55, 0x56 };
    static const uint8_t b_add[6]  = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
    int ok = 0;
    g_orig_yug_get_settings = reinterpret_cast<YugGetSettingsFn>(install_hook(0x00BA4600u, b_set, sizeof(b_set), reinterpret_cast<void*>(&hook_yug_get_settings), true));
    ok += g_orig_yug_get_settings != nullptr;
    ok += install_hook(0x00BA4840u, b_min, sizeof(b_min), reinterpret_cast<void*>(&hook_yug_min_teams), false) != nullptr;
    ok += install_hook(0x00BA7460u, b_comp, sizeof(b_comp), reinterpret_cast<void*>(&hook_yug_setup_comps), false) != nullptr;
    g_orig_srb_order = reinterpret_cast<SrbOrderFn>(install_hook(0x00BA65C0u, b_ord, sizeof(b_ord), reinterpret_cast<void*>(&hook_srb_order), true));
    g_orig_srb_target = reinterpret_cast<SrbTargetFn>(install_hook(0x00BA5270u, b_tgt, sizeof(b_tgt), reinterpret_cast<void*>(&hook_srb_target), true));
    g_orig_club_add_region = reinterpret_cast<ClubAddRegionFn>(install_hook(0x00A29DF0u, b_reg, sizeof(b_reg), reinterpret_cast<void*>(&hook_club_add_region), true));
    g_orig_comp_teams_add = reinterpret_cast<CompTeamsAddFn>(install_hook(0x00ACA130u, b_add, sizeof(b_add), reinterpret_cast<void*>(&hook_comp_teams_add), true));
    static const uint8_t b_mov[7]  = { 0x6A, 0xFF, 0x68, 0xE0, 0xB8, 0xDE, 0x00 };
    g_orig_season_moves = reinterpret_cast<SeasonMovesFn>(install_hook(0x00AFAF30u, b_mov, sizeof(b_mov), reinterpret_cast<void*>(&hook_season_moves), true));
    ok += g_orig_season_moves != nullptr;
    ok += (g_orig_srb_order != nullptr) + (g_orig_srb_target != nullptr) + (g_orig_club_add_region != nullptr) + (g_orig_comp_teams_add != nullptr);
    log_newgame_diag("Serbia pyramid hooks installed: %d/8 (active only with the fixed Serbia database)", ok);
}
