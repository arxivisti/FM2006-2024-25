// ============================================================================
// v29 -> v55 -> v58: UKRAINE PYRAMID - opens the Druha liha (3rd level) as a playable
// league, 2 groups of 10 (Group A West/South, Group B Centre/East), with
// balanced multi-club promotion from the full Ukrainian Amateur/Lower pool.
// Active only when the database has the Druha liha structure (apply_ukraine_druha_liha.py):
// Group C (5314305) has 0 teams while Groups A and B have 10 teams each.
//
//   Prem'ier-liha 5314301 (16) --2 down / 2 up--> Persha liha 5314302 (18)
//   Persha liha   5314302 (18) --2 down / 2 up--> Druha liha 149216: A 5314303 (10), B 5314304 (10)
//   Druha liha groups (10 ea)  --2 down / 2 up ea--> Ukrainian Lower Division 5314306 (~375 amateurs)
//
// v58 CRITICAL FIX (mirrors Germany D5/D6 v38 fix):
//   In vanilla FM 2006 6.0.2, UKR_SECOND_DIVISION (vtable 0x0112D9D4) and UKR_SECOND
//   (vtable 0x0112DC8C) were unplayable stub classes:
//     1) UKR_SECOND_DIVISION slot 69 (+0x114, setup_stages)           = 0x007560A0 (NO-OP ret 4!)
//        -> Groups A & B NEVER built Stage 0 LEAGUE_STAGE, table, or fixtures!
//        Fixed: route active 5314303/5314304 to UKR_FIRST::setup_stages (0x00B88F00),
//        which calls set_num_stages(1) + 0x00B888E0 (dynamically uses this->get_uid()).
//     2) UKR_SECOND slot 153 (+0x264, is_playable_parent)             = 0x0084E950 (return 0!)
//     3) UKR_SECOND slot 150 (+0x258, check_children_finished)        = 0x007560A0 (NO-OP!)
//     4) UKR_SECOND slot 86  (+0x158, sort_promoted_teams)            = 0x00AC8C70 (non-regional!)
//     5) UKR_SECOND ctor season months were Mar..Nov (2..10, wrap=0) and child groups were
//        Oct..May (9..4, wrap=1); aligned to UKR_FIRST's Jun..Jun (5, 0, 5, 1).
//     6) Re-sync all 5 vtable slots on RGM::load (Load Game) as well as New Game!
// ============================================================================
static constexpr int32_t UKR_UPL = 5314301, UKR_PERSHA = 5314302, UKR_DRUHA = 149216;
static constexpr int32_t UKR_GRP_A = 5314303, UKR_GRP_B = 5314304, UKR_GRP_C = 5314305, UKR_LOWER = 5314306;

static constexpr uintptr_t UKR_GET_SETTINGS      = 0x00B882D0u;
static constexpr uintptr_t UKR_GET_SETTINGS_PUSH = 0x00AED47Cu;
static constexpr uintptr_t UKR_FIRST_SETUP_STG   = 0x00B88F00u; // UKR_FIRST::setup_stages (generic via this->get_uid())
static constexpr uintptr_t UKR_PERSHA_LSS        = 0x00B89150u; // UKR_FIRST::get_stage_settings
static constexpr uintptr_t UKR_RA_PROMO          = 0x00B892B8u;
static constexpr uintptr_t UKR_RA_RELEG          = 0x00B892C8u;

static constexpr uintptr_t UKR_GROUP_VT_SLOT69   = 0x0112D9D4u + 69  * 4; // setup_stages (was 0x007560A0 NO-OP!)
static constexpr uintptr_t UKR_GROUP_VT_SLOT71   = 0x0112D9D4u + 71  * 4; // get_stage_settings (was 0x00C11280)
static constexpr uintptr_t UKR_PARENT_VT_SLOT86  = 0x0112DC8Cu + 86  * 4; // sort_promoted_teams (was 0x00AC8C70)
static constexpr uintptr_t UKR_PARENT_VT_SLOT150 = 0x0112DC8Cu + 150 * 4; // check_children_finished (was 0x007560A0)
static constexpr uintptr_t UKR_PARENT_VT_SLOT153 = 0x0112DC8Cu + 153 * 4; // is_playable_parent (was 0x0084E950)

static volatile LONG g_ukr_in_group          = 0;  // >0 while UKR_PERSHA_LSS runs for a Druha group
static int32_t       g_ukr_lss_cur_n         = 10; // team count passed into current ukr_group_lss call
static uint32_t      g_ukr_groups_stages_set = 0;  // live counter of Druha group setup_stages calls

static uintptr_t g_ukr_s69_orig  = 0;
static uintptr_t g_ukr_s71_orig  = 0;
static uintptr_t g_ukr_p86_orig  = 0;
static uintptr_t g_ukr_p150_orig = 0;
static uintptr_t g_ukr_p153_orig = 0;

static bool ukr_comp_is_active(void* comp) {
    if (!is_plausible_ptr(comp)) return false;
    void** vt = *reinterpret_cast<void***>(comp);
    if (!is_plausible_ptr(vt)) return false;
    return reinterpret_cast<uint8_t (__thiscall*)(void*, uint8_t)>(vt[0x54 / 4])(comp, 1) != 0;
}

static void ukr_patch_vt_slot(uintptr_t addr, uintptr_t orig_val, uintptr_t target_val) {
    uintptr_t* slot = reinterpret_cast<uintptr_t*>(addr);
    if (!orig_val || *slot == target_val) return;
    DWORD old = 0;
    if (VirtualProtect(slot, 4, PAGE_EXECUTE_READWRITE, &old)) {
        *slot = target_val;
        VirtualProtect(slot, 4, old, &old);
    }
}

static bool ukr_detect() {
    if (!era_is_modern_formats()) return false;
    void* a = srb_comp(UKR_GRP_A); void* b = srb_comp(UKR_GRP_B); void* c = srb_comp(UKR_GRP_C);
    if (!a || !b || !c) return false;
    return srb_count_teams_in(c) == 0 && srb_count_teams_in(a) > 0 && srb_count_teams_in(b) > 0;
}

// Pure testable decision predicate: only Group A (5314303) and Group B (5314304) when active!
static inline bool ukr_should_setup_stage(bool ukr_enabled, int32_t uid, bool comp_active) {
    if (!ukr_enabled || !comp_active) return false;
    return uid == UKR_GRP_A || uid == UKR_GRP_B;
}

// Pure testable audit predicate: active Druha Liha group is ONLY healthy if it has Stage 0,
// exact table rows (e.g. 10), >0 matchdays/rounds, and (>0 scheduled fixtures OR stage finished).
static inline bool ukr_audit_group_is_healthy(bool active, bool has_stage0, int table_rows,
                                              int mdays, int unplayed_fixtures, bool stage_finished,
                                              int expected_teams) {
    if (!active) return true;
    if (!has_stage0) return false;
    if (expected_teams > 0 && table_rows != expected_teams) return false;
    if (table_rows <= 0) return false;
    if (mdays <= 0) return false;
    if (unplayed_fixtures <= 0 && !stage_finished) return false;
    return true;
}

// Pure testable competition naming contract for Ukraine Druha Liha (matches Persha Liha 5314302)
static inline bool ukr_druha_expected_names(int32_t uid, const char** out_long, const char** out_short, const char** out_code3) {
    switch (uid) {
        case UKR_DRUHA:
            if (out_long)  *out_long  = "Druha Liha";
            if (out_short) *out_short = "Druha Liha";
            if (out_code3) *out_code3 = "UDL";
            return true;
        case UKR_GRP_A:
            if (out_long)  *out_long  = "Druha Liha - Group A";
            if (out_short) *out_short = "Druha Liha A";
            if (out_code3) *out_code3 = "DLA";
            return true;
        case UKR_GRP_B:
            if (out_long)  *out_long  = "Druha Liha - Group B";
            if (out_short) *out_short = "Druha Liha B";
            if (out_code3) *out_code3 = "DLB";
            return true;
        default:
            return false;
    }
}

// ---- v58: Druha group setup_stages (vtable slot 69; stock was 0x007560A0 NO-OP!) --------------------
static void __fastcall hook_ukr_group_setup_stages(void* comp, void*, uint32_t a1) {
    if (!g_ukr_active || !is_plausible_ptr(comp)) return;
    int32_t uid = call_get_uid(comp);
    if (!ukr_should_setup_stage(g_ukr_active, uid, ukr_comp_is_active(comp))) return;
    reinterpret_cast<void (__thiscall*)(void*, uint32_t)>(UKR_FIRST_SETUP_STG)(comp, a1);
    ++g_ukr_groups_stages_set;
    if (g_ukr_groups_stages_set <= 16u) {
        log_newgame_diag("UKR_PYRAMID setup_stages (v58 slot 69): uid=%d (total_calls=%u)",
                         uid, g_ukr_groups_stages_set);
    }
}

// ---- Druha group stage settings (vtable slot 71; stock returns NULL) ---------------------------------
using UkrLssFn = uint32_t (__thiscall*)(void* self, uint32_t flag, int16_t* teams);
static uint32_t __fastcall ukr_group_lss(void* self, void*, uint32_t flag, int16_t* teams) {
    if (!g_ukr_active)
        return reinterpret_cast<UkrLssFn>(g_ukr_s71_orig)(self, flag, teams);
    if ((flag & 0xFFu) != 0u) return 0u;
    int32_t uid = is_plausible_ptr(self) ? call_get_uid(self) : -1;
    if (uid != UKR_GRP_A && uid != UKR_GRP_B) return 0u;

    if (is_plausible_ptr(teams) && *teams == -1) *teams = 10;     // the Persha code would write 18
    int32_t cur_n = (is_plausible_ptr(teams) && *teams >= 4 && *teams <= 30) ? *teams : 10;
    int32_t prev_n = g_ukr_lss_cur_n;
    g_ukr_lss_cur_n = cur_n;
    InterlockedIncrement(&g_ukr_in_group);
    uint32_t r = reinterpret_cast<UkrLssFn>(UKR_PERSHA_LSS)(self, flag, teams);
    InterlockedDecrement(&g_ukr_in_group);
    g_ukr_lss_cur_n = prev_n;
    static int logged = 0;
    if (++logged <= 8) log_newgame_diag("UKR_PYRAMID group stage settings: comp=%d teams=%d -> %u",
                                        uid, cur_n, r);
    return r;
}

// ---- v58: UKR_SECOND parent slot 86 (regional sort of promoted/relegated teams into Group A & B) -----
struct UkrRegSortArg { uint8_t* parent; uint8_t* list; };
static void __cdecl ukr_reg_sort_inner(void* raw) {
    UkrRegSortArg* a = reinterpret_cast<UkrRegSortArg*>(raw);
    uint8_t** kids = *reinterpret_cast<uint8_t***>(a->parent + 0x194);
    int nk = static_cast<int>(static_cast<int8_t>(a->parent[0x198]));
    if (!is_plausible_ptr(kids) || nk <= 0 || nk > 8) return;

    auto get_stage_a = reinterpret_cast<void* (__thiscall*)(void*, int32_t, int32_t, int32_t)>(0x00AC7280u);
    auto get_releg_q = reinterpret_cast<uint8_t (__thiscall*)(void*, uint32_t)>(0x00B0A840u);
    auto in_region   = reinterpret_cast<void* (__thiscall*)(void* club, void* parent)>(0x00AC8CB0u);

    int32_t kid_uid[8] = {};
    int quota[8] = {}, filled[8] = {};
    for (int k = 0; k < nk; ++k) {
        uint8_t* c = kids[k];
        kid_uid[k] = is_plausible_ptr(c) ? call_get_uid(c) : -1;
        int q = 2; // default 2 down/up per Druha group
        if (is_plausible_ptr(c) && ukr_comp_is_active(c)) {
            void* stg = get_stage_a(c, 0, -1, 0);
            if (is_plausible_ptr(stg)) {
                int rq = static_cast<int>(get_releg_q(stg, 0u));
                if (rq >= 1 && rq <= 4) q = rq;
            }
        }
        quota[k] = q;
        filled[k] = 0;
    }

    void** data = *reinterpret_cast<void***>(a->list + 4);
    int n = *reinterpret_cast<int32_t*>(a->list + 8);
    if (!is_plausible_ptr(data) || n <= 0 || n > 2000) return;

    int pos = 0;
    for (int i = 0; i < n; ++i) {
        uint8_t* t = reinterpret_cast<uint8_t*>(data[i]);
        if (!is_plausible_ptr(t) || t[0x40] != 0u || *reinterpret_cast<int32_t*>(t + 0x3C) != 0) continue;
        void* club = *reinterpret_cast<void**>(t + 0x38);
        if (!is_plausible_ptr(club)) continue;
        void* rc = in_region(club, a->parent);
        if (!is_plausible_ptr(rc)) continue;
        int32_t ru = call_get_uid(rc);
        for (int k = 0; k < nk; ++k) {
            if (kid_uid[k] == ru && filled[k] < quota[k]) {
                void* tmp = data[pos]; data[pos] = data[i]; data[i] = tmp;
                ++pos; ++filled[k];
                break;
            }
        }
    }
}

using UkrRegSortFn = uint8_t (__thiscall*)(void* parent, void* list);
static uint8_t __fastcall hook_ukr_parent_reg_sort(void* parent, void*, void* list) {
    if (!g_ukr_active || !is_plausible_ptr(parent) || !ukr_comp_is_active(parent)) {
        return g_ukr_p86_orig ? reinterpret_cast<UkrRegSortFn>(g_ukr_p86_orig)(parent, list) : 0u;
    }
    if (is_plausible_ptr(list)) {
        UkrRegSortArg a{ reinterpret_cast<uint8_t*>(parent), reinterpret_cast<uint8_t*>(list) };
        run_guarded_call(&ukr_reg_sort_inner, &a);
    }
    return 1u;
}

// ---- v58: UKR_SECOND parent slot 150 (check_children_finished -> 0x00C021C0 -> 0x00C4C520) -----------
static uint8_t __fastcall hook_ukr_parent_slot150(void* parent, void*, uint32_t a1) {
    if (g_ukr_active && is_plausible_ptr(parent) && ukr_comp_is_active(parent)) {
        return reinterpret_cast<uint8_t (__thiscall*)(void*, uint32_t)>(0x00C021C0u)(parent, a1);
    }
    return 0u;
}

// ---- v58: UKR_SECOND parent slot 153 (is_playable_parent -> 1 when Druha Liha is active) -------------
static uint8_t __fastcall hook_ukr_parent_is_playable(void* parent, void*) {
    if (g_ukr_active && is_plausible_ptr(parent) && ukr_comp_is_active(parent)) {
        return 1u;
    }
    return 0u;
}

static void ukr_sync_vtable_hooks() {
    ukr_patch_vt_slot(UKR_GROUP_VT_SLOT69,   g_ukr_s69_orig,
                      g_ukr_active ? reinterpret_cast<uintptr_t>(&hook_ukr_group_setup_stages) : g_ukr_s69_orig);
    ukr_patch_vt_slot(UKR_GROUP_VT_SLOT71,   g_ukr_s71_orig,
                      g_ukr_active ? reinterpret_cast<uintptr_t>(&ukr_group_lss) : g_ukr_s71_orig);
    ukr_patch_vt_slot(UKR_PARENT_VT_SLOT86,  g_ukr_p86_orig,
                      g_ukr_active ? reinterpret_cast<uintptr_t>(&hook_ukr_parent_reg_sort) : g_ukr_p86_orig);
    ukr_patch_vt_slot(UKR_PARENT_VT_SLOT150, g_ukr_p150_orig,
                      g_ukr_active ? reinterpret_cast<uintptr_t>(&hook_ukr_parent_slot150) : g_ukr_p150_orig);
    ukr_patch_vt_slot(UKR_PARENT_VT_SLOT153, g_ukr_p153_orig,
                      g_ukr_active ? reinterpret_cast<uintptr_t>(&hook_ukr_parent_is_playable) : g_ukr_p153_orig);
}

static void ukr_refresh_flags() {
    bool was = g_ukr_active;
    g_ukr_active = ukr_detect();
    ukr_sync_vtable_hooks();
    if (was != g_ukr_active) {
        log_newgame_diag("UKR_PYRAMID ukr_refresh_flags: active=%d (vtable 5/5 synced)", g_ukr_active ? 1 : 0);
    }
}

// ---- promotion / relegation targets (called from hook_lss_promo / hook_lss_releg in germany_pyramid.h) --
static void ukr_fix_target(void* lss, uintptr_t ra, bool promo, int32_t& uid, int32_t& places) {
    if (!g_ukr_active) return;
    uint8_t* l = reinterpret_cast<uint8_t*>(lss);
    const uint8_t team_cnt = static_cast<uint8_t>(g_ukr_lss_cur_n >= 4 && g_ukr_lss_cur_n <= 30 ? g_ukr_lss_cur_n : 10);
    static int logged = 0;
    if (g_ukr_in_group > 0) {
        if (promo && ra == UKR_RA_PROMO && uid == UKR_UPL) {
            uid = UKR_PERSHA; places = 1;                  // group winner -> Persha liha (2 total up)
            if (is_plausible_ptr(lss)) { l[0x0B] = team_cnt; l[0x11] = 1; }
        } else if (!promo && ra == UKR_RA_RELEG && uid == UKR_DRUHA) {
            // v55: 2 relegated per group <-> 2 amateurs promoted per group (4 amateur clubs/year!)
            uid = UKR_LOWER; places = 2;
            if (is_plausible_ptr(lss)) { l[0x0B] = team_cnt; l[0x14] = 2; l[0x15] = 2; }
        } else return;
    } else if (!promo && ra == UKR_RA_RELEG && uid == UKR_DRUHA) {
        // Persha liha: 2 down, matching the 2 Druha group winners (1 from A + 1 from B)
        places = 2;
        if (is_plausible_ptr(lss)) { l[0x14] = 2; l[0x15] = 2; }
    } else return;
    if (++logged <= 12) log_newgame_diag("UKR_PYRAMID %s: %s -> %d places=%d", promo ? "promotion" : "relegation",
                                         g_ukr_in_group > 0 ? "Druha group" : "Persha liha", uid, places);
}

// ---- ukr_get_settings: decide active / inactive, add the Druha liha as a playable level ---------------
static void* __cdecl hook_ukr_get_settings() {
    bool was = g_ukr_active;
    g_ukr_active = ukr_detect();
    ukr_sync_vtable_hooks();
    static int logged = 0;
    if (++logged <= 4 || was != g_ukr_active)
        log_newgame_diag("UKR_PYRAMID ukr_get_settings: %s", g_ukr_active
                         ? "ACTIVE (Prem'ier-liha 16, Persha liha 18, Druha liha 2x10; v58 5/5 vtable)"
                         : "inactive (old database) - stock Ukraine");
    void* rgs = reinterpret_cast<void* (__cdecl*)()>(UKR_GET_SETTINGS)();
    if (g_ukr_active && rgs)
        reinterpret_cast<void (__thiscall*)(void*, int32_t, int32_t, int32_t)>(VA_RGS_ADD_DIV)(rgs, UKR_DRUHA, 2, 2);
    return rgs;
}

// ---- ukr_get_minimum_division_teams -------------------------------------------------------------------
static void __cdecl hook_ukr_min_teams(void* /*a1*/, void* obj) {
    auto set = reinterpret_cast<void (__thiscall*)(void*, int32_t, int32_t, int32_t, int32_t, int32_t)>(0x00AA7BF0u);
    set(obj, UKR_UPL, 0, 0x10, -2, 0);
    set(obj, UKR_PERSHA, 0, 0x12, -2, 0);
    if (!g_ukr_active) {                                   // original values
        set(obj, UKR_GRP_A, 0, 0x0B, -1, 0); set(obj, UKR_GRP_B, 0, 0x0B, -1, 0); set(obj, UKR_GRP_C, 0, 0x0B, -1, 0);
    } else {
        set(obj, UKR_GRP_A, 0, 0x0A, -2, 0); set(obj, UKR_GRP_B, 0, 0x0A, -2, 0);
    }
    set(obj, UKR_LOWER, 0x320, 0x1E, -1, 0);
}

// ---- Druha liha parent: detach group C + align season dates to UKR_FIRST (Jun..Jun, wrap=1) ----------
using UkrCtorFn = void* (__thiscall*)(void* self);
static UkrCtorFn g_orig_ukr_druha_ctor = nullptr;
static void* __fastcall hook_ukr_druha_ctor(void* self, void*) {
    void* r = g_orig_ukr_druha_ctor(self);
    if (g_ukr_active && is_plausible_ptr(self)) {
        uint8_t* par = reinterpret_cast<uint8_t*>(self);
        int n = srb_detach_child(par, UKR_GRP_C);
        // Align parent (was Mar..Nov wrap=0) and remaining child groups (were Oct..May wrap=1)
        // with UKR_FIRST (0x00B885D3: start=Jun(5)+0, end=Jun(5)+1) so schedule & rollover stay in sync!
        par[0x85] = 5; par[0x86] = 0; par[0x87] = 5; par[0x88] = 1;
        uint8_t** kids = *reinterpret_cast<uint8_t***>(par + 0x194);
        int nk = static_cast<int>(static_cast<int8_t>(par[0x198]));
        for (int k = 0; is_plausible_ptr(kids) && k < nk && k < 8; ++k) {
            if (is_plausible_ptr(kids[k])) {
                kids[k][0x85] = 5; kids[k][0x86] = 0; kids[k][0x87] = 5; kids[k][0x88] = 1;
                kids[k][0x81] = 3;
            }
        }
        ukr_sync_vtable_hooks();
        log_newgame_diag("UKR_PYRAMID Druha liha: group C removed (%d), groups now %d (season Jun..Jun aligned)", n, nk);
    }
    return r;
}

static void install_ukraine_pyramid() {
    int ok = 0;
    // get_settings starts with a relative call within 9 bytes, so the registration push is redirected instead
    static const uint8_t b_push[5] = { 0x68, 0xD0, 0x82, 0xB8, 0x00 };
    if (verify_bytes(UKR_GET_SETTINGS_PUSH, b_push, sizeof(b_push))) {
        DWORD old = 0;
        if (VirtualProtect(reinterpret_cast<void*>(UKR_GET_SETTINGS_PUSH + 1), 4, PAGE_EXECUTE_READWRITE, &old)) {
            *reinterpret_cast<uintptr_t*>(UKR_GET_SETTINGS_PUSH + 1) = reinterpret_cast<uintptr_t>(&hook_ukr_get_settings);
            VirtualProtect(reinterpret_cast<void*>(UKR_GET_SETTINGS_PUSH + 1), 4, old, &old);
            FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(UKR_GET_SETTINGS_PUSH), 5);
            ++ok;
        }
    }
    static const uint8_t b_min[5] = { 0x56, 0x8B, 0x74, 0x24, 0x0C };
    ok += install_hook(0x00B883C0u, b_min, sizeof(b_min), reinterpret_cast<void*>(&hook_ukr_min_teams), false) != nullptr;
    static const uint8_t b_ctor[7] = { 0x6A, 0xFF, 0x68, 0x6E, 0x27, 0xDF, 0x00 };
    g_orig_ukr_druha_ctor = reinterpret_cast<UkrCtorFn>(install_hook(0x00B889C0u, b_ctor, sizeof(b_ctor), reinterpret_cast<void*>(&hook_ukr_druha_ctor), true));
    ok += g_orig_ukr_druha_ctor != nullptr;

    int vt_ok = 0;
    if (*reinterpret_cast<uintptr_t*>(UKR_GROUP_VT_SLOT69)   == 0x007560A0u) { g_ukr_s69_orig  = 0x007560A0u; ++vt_ok; }
    if (*reinterpret_cast<uintptr_t*>(UKR_GROUP_VT_SLOT71)   == 0x00C11280u) { g_ukr_s71_orig  = 0x00C11280u; ++vt_ok; }
    if (*reinterpret_cast<uintptr_t*>(UKR_PARENT_VT_SLOT86)  == 0x00AC8C70u) { g_ukr_p86_orig  = 0x00AC8C70u; ++vt_ok; }
    if (*reinterpret_cast<uintptr_t*>(UKR_PARENT_VT_SLOT150) == 0x007560A0u) { g_ukr_p150_orig = 0x007560A0u; ++vt_ok; }
    if (*reinterpret_cast<uintptr_t*>(UKR_PARENT_VT_SLOT153) == 0x0084E950u) { g_ukr_p153_orig = 0x0084E950u; ++vt_ok; }

    log_newgame_diag("Ukraine pyramid v58 hooks installed: %d/3 inline + %d/5 vtable (active only with Druha liha DB)", ok, vt_ok);
}

// ---- v58: Deep Live [UKR_PYRAMID_AUDIT] for season_audit.log & crash_newgame.log ---------------------
struct UkrDivAudit {
    int32_t  uid;
    int      db_teams;
    bool     active;
    bool     has_stage0;
    int      table_rows;
    int      mdays;
    int      unplayed_fixtures;
    bool     stage_finished;
    uint16_t date_doy;
    uint16_t date_year;
    bool     healthy;
    char     name[64];
};

static void __cdecl ukr_inspect_div_inner(void* raw) {
    UkrDivAudit* a = reinterpret_cast<UkrDivAudit*>(raw);
    void* comp = srb_comp(a->uid);
    if (!is_plausible_ptr(comp)) return;
    read_comp_best_name(comp, a->name, sizeof(a->name));
    a->db_teams = srb_count_teams_in(comp);
    const uintptr_t vt = *reinterpret_cast<const uintptr_t*>(comp);
    if (vt < 0x00E00000u || vt > 0x01380000u) return;
    a->active = ukr_comp_is_active(comp);
    if (!a->active) return;

    const uint8_t* cb = reinterpret_cast<const uint8_t*>(comp);
    const uintptr_t arr_vt = *reinterpret_cast<const uintptr_t*>(cb + 0x90);
    const int8_t stg_cnt = *reinterpret_cast<const int8_t*>(cb + 0x98);
    if (arr_vt < 0x00E00000u || arr_vt > 0x01380000u || stg_cnt <= 0 || stg_cnt > 32) return;

    auto get_stage_a = reinterpret_cast<void* (__thiscall*)(void*, int32_t, int32_t, int32_t)>(0x00AC7280u);
    void* stg = get_stage_a(comp, 0, -1, 0);
    if (!is_plausible_ptr(stg)) return;
    a->has_stage0 = true;

    const uint8_t* s = reinterpret_cast<const uint8_t*>(stg);
    void* rows = *reinterpret_cast<void* const*>(s + 0x1C);
    int n_rows = static_cast<int>(static_cast<int8_t>(s[0x20]));
    if (is_plausible_ptr(rows) && n_rows > 0 && n_rows <= 64) {
        a->table_rows = n_rows;
    }
    a->mdays             = static_cast<int>(static_cast<uint8_t>(s[0x14]));
    a->unplayed_fixtures = static_cast<int>(*reinterpret_cast<const uint16_t*>(s + 0x38));
    a->stage_finished    = (s[0x09] != 0u);
    a->date_doy          = *reinterpret_cast<const uint16_t*>(s + 0x40);
    a->date_year         = *reinterpret_cast<const uint16_t*>(s + 0x42);
}

static void ukr_inspect_div_safe(int32_t uid, int expected_teams, UkrDivAudit& out) {
    memset(&out, 0, sizeof(out));
    out.uid = uid;
    run_guarded_call(&ukr_inspect_div_inner, &out);
    out.healthy = ukr_audit_group_is_healthy(
        out.active, out.has_stage0, out.table_rows, out.mdays,
        out.unplayed_fixtures, out.stage_finished, expected_teams);
}

static void ukr_format_pyramid_audit(char* audit_out, size_t audit_cap,
                                     char* diag_out, size_t diag_cap,
                                     uint32_t* out_crit_errors) {
    if (out_crit_errors) *out_crit_errors = 0u;
    if (!g_ukr_active) return;

    UkrDivAudit ga{}, gb{}, gc{}, persha{}, upl{};
    ukr_inspect_div_safe(UKR_GRP_A,  10, ga);
    ukr_inspect_div_safe(UKR_GRP_B,  10, gb);
    ukr_inspect_div_safe(UKR_GRP_C,   0, gc);
    ukr_inspect_div_safe(UKR_PERSHA, 18, persha);
    ukr_inspect_div_safe(UKR_UPL,    16, upl);

    void* par = srb_comp(UKR_DRUHA);
    bool par_active = is_plausible_ptr(par) && ukr_comp_is_active(par);
    char par_name[64] = "";
    if (is_plausible_ptr(par)) read_comp_best_name(par, par_name, sizeof(par_name));

    uint32_t crit = 0u;
    if (par_active && (!ga.active || !gb.active)) ++crit;
    if (!ga.healthy) ++crit;
    if (!gb.healthy) ++crit;
    if (gc.db_teams != 0 || gc.active) ++crit;
    if (out_crit_errors) *out_crit_errors = crit;

    char d_a[20] = "-", d_b[20] = "-";
    if (ga.date_year >= 2020u && ga.date_year <= 2500u) format_day_of_year_ymd(ga.date_year, ga.date_doy, d_a, sizeof(d_a));
    if (gb.date_year >= 2020u && gb.date_year <= 2500u) format_day_of_year_ymd(gb.date_year, gb.date_doy, d_b, sizeof(d_b));

    if (audit_out && audit_cap) {
        int pos = snprintf(
            audit_out, audit_cap,
            "[UKR_PYRAMID_AUDIT]\r\n"
            "  Parent 149216 ('%s'): active=%d | setup_stages_calls=%u\r\n"
            "  Group A 5314303 ('%s'): active=%d | db_teams=%d | stage0=%d | table_rows=%d/10 | rounds=%d | fixtures=%d | fin=%d | date=%s | status=%s\r\n"
            "  Group B 5314304 ('%s'): active=%d | db_teams=%d | stage0=%d | table_rows=%d/10 | rounds=%d | fixtures=%d | fin=%d | date=%s | status=%s\r\n"
            "  Group C 5314305 (detached): active=%d | db_teams=%d | Persha(5314302): active=%d rows=%d fix=%d | UPL(5314301): active=%d rows=%d fix=%d\r\n",
            par_name[0] ? par_name : "Druha Liha", par_active ? 1 : 0, g_ukr_groups_stages_set,
            ga.name[0] ? ga.name : "Druha Liha - Group A", ga.active ? 1 : 0, ga.db_teams, ga.has_stage0 ? 1 : 0,
            ga.table_rows, ga.mdays, ga.unplayed_fixtures, ga.stage_finished ? 1 : 0, d_a,
            ga.healthy ? (ga.active ? "OK" : "INACTIVE") : "CRITICAL_BROKEN",
            gb.name[0] ? gb.name : "Druha Liha - Group B", gb.active ? 1 : 0, gb.db_teams, gb.has_stage0 ? 1 : 0,
            gb.table_rows, gb.mdays, gb.unplayed_fixtures, gb.stage_finished ? 1 : 0, d_b,
            gb.healthy ? (gb.active ? "OK" : "INACTIVE") : "CRITICAL_BROKEN",
            gc.active ? 1 : 0, gc.db_teams,
            persha.active ? 1 : 0, persha.table_rows, persha.unplayed_fixtures,
            upl.active ? 1 : 0, upl.table_rows, upl.unplayed_fixtures);
        if (crit > 0u && pos > 0 && static_cast<size_t>(pos) + 128u < audit_cap) {
            snprintf(audit_out + pos, audit_cap - static_cast<size_t>(pos),
                     "  [CRITICAL_UKR_DRUHA] Druha Liha integrity failure (crit=%u: par_active=%d A_ok=%d B_ok=%d C_teams=%d)\r\n",
                     crit, par_active ? 1 : 0, ga.healthy ? 1 : 0, gb.healthy ? 1 : 0, gc.db_teams);
        }
    }
    if (diag_out && diag_cap) {
        snprintf(diag_out, diag_cap,
                 "UKR_PYRAMID_AUDIT: par149216=%d A(5314303):act=%d rows=%d/10 rds=%d fix=%d %s | B(5314304):act=%d rows=%d/10 rds=%d fix=%d %s | C_teams=%d setup_calls=%u crit=%u",
                 par_active ? 1 : 0,
                 ga.active ? 1 : 0, ga.table_rows, ga.mdays, ga.unplayed_fixtures, ga.healthy ? "OK" : "FAIL",
                 gb.active ? 1 : 0, gb.table_rows, gb.mdays, gb.unplayed_fixtures, gb.healthy ? "OK" : "FAIL",
                 gc.db_teams, g_ukr_groups_stages_set, crit);
    }
}

// ---- v55: Realistic multi-tier concave weighted lottery for Amateur -> Druha Liha promotion ----
// Supports multi-slot promotion per group (2 per group = 4 amateur clubs/year across Ukraine):
// - Excludes B/reserve/school teams, EXT clubs, and clubs just relegated from Druha Liha in the same year.
// - Uses concave sqrt-compressed reputation weight: w = 320 + 28*isqrt(clamp(rep, 50, 1800)) + org_bonus
//   so top AAFU/ex-PFL clubs (rep 1000..1800, w~1200..1720) are realistic favourites (~2.5x baseline),
//   mid-tier oblast champions (rep 400..900, w~880..1260) rise regularly, and smaller grassroots clubs
//   (rep 100..350, w~600..840) still earn genuine Cinderella promotions across ~375 Ukrainian amateurs.
// - Gently boosts tiny promoted amateur clubs' rep floor to 800..1050 so they stay competitive in D3.
static inline uint32_t ukr_isqrt32(uint32_t x) {
    uint32_t r = 0, bit = 1u << 30;
    while (bit > x) bit >>= 2;
    while (bit != 0) {
        if (x >= r + bit) { x -= r + bit; r = (r >> 1) + bit; }
        else { r >>= 1; }
        bit >>= 2;
    }
    return r;
}

static inline uint32_t ukr_amateur_promo_weight(int16_t rep, bool has_mgr, int32_t squad_cnt) {
    int32_t r = static_cast<int32_t>(rep);
    if (r < 50) r = 50;
    if (r > 1800) r = 1800;
    uint32_t w = 320u + 28u * ukr_isqrt32(static_cast<uint32_t>(r));
    if (squad_cnt >= 6) w += 140u;
    if (has_mgr)        w += 80u;
    return w;
}

static int ukr_weighted_pick_k(uint32_t seed_key, uint16_t year, int n,
                               const uint32_t* uids, const uint32_t* weights,
                               int k, int* out_idx) {
    if (n <= 0 || k <= 0 || !uids || !weights || !out_idx) return 0;
    if (k > n) k = n;
    bool used[512];
    const int cap = (n < 512) ? n : 512;
    for (int i = 0; i < cap; ++i) used[i] = false;

    uint32_t st = (seed_key * 2654435761u) ^ (static_cast<uint32_t>(year) * 2246822519u) ^ 0x9E3779B9u;
    auto next_u32 = [&]() -> uint32_t {
        st += 0x9E3779B9u;
        uint32_t z = st;
        z = (z ^ (z >> 16)) * 0x85EBCA6Bu;
        z = (z ^ (z >> 13)) * 0xC2B2AE35u;
        return z ^ (z >> 16);
    };

    int picked = 0;
    for (int slot = 0; slot < k; ++slot) {
        uint64_t total_w = 0;
        for (int i = 0; i < cap; ++i) {
            if (!used[i]) total_w += (weights[i] ? weights[i] : 1u);
        }
        if (total_w == 0) break;
        uint64_t r64 = (static_cast<uint64_t>(next_u32()) << 32) | static_cast<uint64_t>(next_u32());
        uint64_t target = r64 % total_w;
        uint64_t acc = 0;
        int chosen = -1;
        for (int i = 0; i < cap; ++i) {
            if (used[i]) continue;
            acc += (weights[i] ? weights[i] : 1u);
            if (target < acc) { chosen = i; break; }
        }
        if (chosen < 0) {
            for (int i = 0; i < cap; ++i) if (!used[i]) { chosen = i; break; }
        }
        if (chosen < 0) break;
        used[chosen] = true;
        out_idx[picked++] = chosen;
    }
    return picked;
}

static bool ukr_is_blocked_amateur_name(const char* nm) {
    if (!nm || !nm[0]) return false;
    if (strstr(nm, "EXT") != nullptr) return true;
    if (strstr(nm, " U19") != nullptr || strstr(nm, " U21") != nullptr || strstr(nm, "Reserves") != nullptr) return true;
    if (strstr(nm, "DUSS-") != nullptr || strstr(nm, "DYuSSh") != nullptr) return true;
    const size_t len = strlen(nm);
    if (len >= 2 && nm[len - 2] == '-' && (nm[len - 1] == '2' || nm[len - 1] == '3')) return true;
    if (strstr(nm, "-2 ") != nullptr || strstr(nm, "-3 ") != nullptr) return true;
    return false;
}

static void* g_ukr_pool_before[1024];
static int   g_ukr_pool_before_n = 0;
static void* g_ukr_druha_before[64];
static int   g_ukr_druha_before_n = 0;

static void ukr_pool_snapshot() {
    g_ukr_pool_before_n = 0;
    g_ukr_druha_before_n = 0;
    if (!g_ukr_active) return;
    void* lower = srb_comp(UKR_LOWER);
    void* ga    = srb_comp(UKR_GRP_A);
    void* gb    = srb_comp(UKR_GRP_B);
    DbTable* team_db = *reinterpret_cast<DbTable**>(VA_TEAM_DB_PTR);
    if (!lower || !is_plausible_ptr(team_db) || !is_plausible_ptr(team_db->arr)) return;
    StepArray* tarr = team_db->arr;
    if (tarr->count <= 0 || tarr->count > 500000 || !is_plausible_ptr(tarr->data)) return;
    for (int32_t i = 0; i < tarr->count; ++i) {
        uint8_t* t = reinterpret_cast<uint8_t*>(get_array_elem(tarr, i));
        if (!is_plausible_ptr(t)) continue;
        void* d = *reinterpret_cast<void**>(t + 0x54);
        if (d == lower && g_ukr_pool_before_n < 1024) {
            g_ukr_pool_before[g_ukr_pool_before_n++] = t;
        } else if ((d == ga || d == gb) && g_ukr_druha_before_n < 64) {
            g_ukr_druha_before[g_ukr_druha_before_n++] = t;
        }
    }
}
static bool ukr_was_in_pool(void* t) {
    for (int i = 0; i < g_ukr_pool_before_n; ++i) if (g_ukr_pool_before[i] == t) return true;
    return false;
}
static bool ukr_was_in_druha(void* t) {
    for (int i = 0; i < g_ukr_druha_before_n; ++i) if (g_ukr_druha_before[i] == t) return true;
    return false;
}

static void ukr_pool_lottery() {
    if (!g_ukr_active || g_ukr_pool_before_n == 0) return;
    void* lower = srb_comp(UKR_LOWER);
    DbTable* team_db = *reinterpret_cast<DbTable**>(VA_TEAM_DB_PTR);
    if (!lower || !is_plausible_ptr(team_db) || !is_plausible_ptr(team_db->arr)) return;
    StepArray* tarr = team_db->arr;
    if (tarr->count <= 0 || tarr->count > 500000 || !is_plausible_ptr(tarr->data)) return;
    auto in_region = reinterpret_cast<void* (__thiscall*)(void* club, void* comp)>(0x00AC8CB0u);
    uint16_t year = *reinterpret_cast<const uint16_t*>(VA_GAME_YEAR_U16);
    const int32_t groups[2] = { UKR_GRP_A, UKR_GRP_B };

    for (int32_t guid : groups) {
        void* g = srb_comp(guid);
        if (!g) continue;

        // 1. Collect ALL engine-promoted teams in this group (typically 2 per group = 4/year!)
        uint8_t* eng_picks[8] = {};
        void*    eng_last_div[8] = {};
        int8_t   eng_last_pos[8] = {};
        int k = 0;
        for (int32_t i = 0; i < tarr->count && k < 8; ++i) {
            uint8_t* x = reinterpret_cast<uint8_t*>(get_array_elem(tarr, i));
            if (!is_plausible_ptr(x) || *reinterpret_cast<void**>(x + 0x54) != g || !ukr_was_in_pool(x)) continue;
            eng_picks[k]    = x;
            eng_last_div[k] = *reinterpret_cast<void**>(x + 0x5C);
            eng_last_pos[k] = *reinterpret_cast<int8_t*>(x + 0x60);
            ++k;
        }
        if (k == 0) continue;

        // 2. Build full eligible regional candidate pool (engine picks + all regional UKR_LOWER amateurs)
        static uint8_t* cand[512];
        static uint32_t uids[512];
        static uint32_t weights[512];
        static int16_t  reps[512];
        int n = 0;

        auto add_cand = [&](uint8_t* t, bool force_keep) {
            if (n >= 512 || !is_plausible_ptr(t)) return;
            for (int p = 0; p < n; ++p) if (cand[p] == t) return;
            void* club = *reinterpret_cast<void**>(t + 0x38);
            if (!is_plausible_ptr(club)) return;
            char nm[64] = "";
            read_club_best_name(club, nm, sizeof(nm));
            if (!force_keep) {
                if (t[0x40] != 0 || *reinterpret_cast<int32_t*>(t + 0x3C) != 0) return;
                if (ukr_was_in_druha(t)) return;
                if (ukr_is_blocked_amateur_name(nm)) return;
                if (!in_region(club, g)) return;
            }
            const int16_t rep = *reinterpret_cast<int16_t*>(t + 0x6C);
            const bool has_mgr = is_plausible_ptr(*reinterpret_cast<void**>(t + 0x48));
            const int32_t sq_n = *reinterpret_cast<int16_t*>(t + 0x88);
            cand[n]    = t;
            uids[n]    = static_cast<uint32_t>(call_get_uid(club));
            reps[n]    = rep;
            weights[n] = ukr_amateur_promo_weight(rep, has_mgr, sq_n);
            ++n;
        };

        for (int p = 0; p < k; ++p) add_cand(eng_picks[p], true);
        for (int32_t j = 0; j < tarr->count && n < 512; ++j) {
            uint8_t* t = reinterpret_cast<uint8_t*>(get_array_elem(tarr, j));
            if (!is_plausible_ptr(t) || *reinterpret_cast<void**>(t + 0x54) != lower) continue;
            add_cand(t, false);
        }

        // 3. Draw k distinct winners via concave multi-tier lottery without replacement
        int pick_idx[8] = {};
        int got = (n > k)
            ? ukr_weighted_pick_k(800u ^ static_cast<uint32_t>(guid), year, n, uids, weights, k, pick_idx)
            : 0;
        if (got != k) {
            for (int p = 0; p < k; ++p) pick_idx[p] = p;
        }

        // 4. First return all k engine picks to UKR_LOWER, then place the k lottery winners cleanly into g
        for (int p = 0; p < k; ++p) {
            *reinterpret_cast<void**>(eng_picks[p] + 0x54) = lower;
        }
        for (int p = 0; p < k; ++p) {
            uint8_t* y = cand[pick_idx[p]];
            *reinterpret_cast<void**>(y + 0x54)   = g;
            *reinterpret_cast<void**>(y + 0x5C)   = eng_last_div[p];
            *reinterpret_cast<int8_t*>(y + 0x60)  = eng_last_pos[p];
            // Post-promotion viability floor for tiny grassroots clubs entering PFL Druha Liha
            int16_t cur_rep = *reinterpret_cast<int16_t*>(y + 0x6C);
            if (cur_rep < 800) {
                int16_t boosted = static_cast<int16_t>(cur_rep + 200);
                if (boosted < 800)  boosted = 800;
                if (boosted > 1050) boosted = 1050;
                *reinterpret_cast<int16_t*>(y + 0x6C) = boosted;
            }
            char nx[64] = "", ny[64] = "";
            read_club_best_name(*reinterpret_cast<void**>(eng_picks[p] + 0x38), nx, sizeof(nx));
            read_club_best_name(*reinterpret_cast<void**>(y + 0x38), ny, sizeof(ny));
            log_newgame_diag("UKR_PYRAMID pool -> %d [%d/%d] (year %u, %d candidates): engine=%s(rep=%d) -> lottery=%s(rep=%d->%d w=%u)",
                             guid, p + 1, k, year, n, nx, reps[p], ny, reps[pick_idx[p]],
                             static_cast<int>(*reinterpret_cast<int16_t*>(y + 0x6C)), weights[pick_idx[p]]);
        }
    }
}
