// ============================================================================
// v19 / v31 / v32: GERMANY PYRAMID - Bundesliga (D1), 2. Bundesliga (D2), 3. Liga (D3),
//   5 Regionalliga (D4), 14 Playable Oberliga (D5), 35 Playable Verbandsliga/Landesliga (D6)
//   + D7 Lower Pool (1970000075), PLUS Native 2-Legged Relegation Playoffs
//   (BL 16th vs 2.BL 3rd & 2.BL 16th vs 3.Liga 3rd).
//
// Active automatically when the database has the new competitions:
//   - D1-D4 (g_ger_active): 3. Liga 1970000031, RL Nordost 1970000032, RL West 1970000033, RL Bayern 1970000034.
//   - D5 Oberliga 14 groups (g_ger_d5_active): 1970000035..1970000038 + 1970000039 (kill-switch: FM2006_NO_GER_D5).
//   - D6 Verbandsliga 35 groups (g_ger_d6_active): 1970000040..1970000074 + D7 Pool 1970000075 (kill-switch: FM2006_NO_GER_D6_D7).
//   - Native 2-legged playoffs (g_ger_playoffs_active): active with g_ger_active (kill-switch: FM2006_NO_GER_PLAYOFFS).
//
// Engine pieces reused (FM 2006 6.0.2):
//   ger_get_settings 0x00BEC360           levels: BL 0, 2.BL 1, 3. Liga 2, Regionalliga 3, Oberliga 4, Verbandsliga 5
//   ger_get_min_div_teams 0x00BEC460      team counts per competition
//   ger_setup_comps 0x00BEDCC0            BL, 2.BL, 3. Liga, RL (+3), OL (-8700010 +4 = 14), VL parent (+35), cups
//   GER_FIRST stage settings 0x00BEE350   Stage 0 (BL) + Stage 1 (BL/2.BL 2-leg relegation playoff)
//   GER_SECOND stage settings 0x00BEE7F0  Stage 0 (2.BL, 3.Liga, OL, VL) + Stage 1 (2.BL/3.Liga 2-leg relegation playoff)
//   GER_FIRST / GER_SECOND slot 72        on_stage_finished -> Stage 1 CUP_STAGE creator (SWE_Allsvenskan pattern 0x00BDA4C0)
//   GER_REGIONAL_DIVISION 0x00BEE570 / 0x00BEE160 (exact 14==14 D4<->D5 parity when Oberliga is active)
//   GER_LOWER_DIV vtable 0x0114C5BC       slot 71 (stage settings for OL x14 & VL x35) + slot 80 (exact 35==35 / D7 snap-back)
//   GER_REGIONAL sort 0x00BECC70          expanded up to 64 child groups
// ============================================================================
static constexpr int32_t GER_BL        = 0x16;        // 22
static constexpr int32_t GER_2BL       = 0x17;        // 23
static constexpr int32_t GER_3LIGA     = 1970000031;
static constexpr int32_t GER_RL_PARENT = 146957;
static constexpr int32_t GER_RL_NORD   = 0x1A;        // 26
static constexpr int32_t GER_RL_SW     = 0x1B;        // 27
static constexpr int32_t GER_RL_NO     = 1970000032;
static constexpr int32_t GER_RL_W      = 1970000033;
static constexpr int32_t GER_RL_BY     = 1970000034;
static constexpr int32_t GER_OL_PARENT = 8700660;     // 0x84C2F4 (Oberliga parent, 14 groups)
static constexpr int32_t GER_OL_UNUSED = 8700010;     // 0x84C06A (detached in D5 mode)
static constexpr int32_t GER_OL_BREMEN = 1970000035;
static constexpr int32_t GER_OL_SH     = 1970000036;
static constexpr int32_t GER_OL_MR     = 1970000037;
static constexpr int32_t GER_OL_BYS    = 1970000038;
static constexpr int32_t GER_D6_POOL   = 1970000039;  // D6 Parent ("Verbandsliga / Landesliga") when D6 active, else D6 pool
static constexpr int32_t GER_D6_FIRST  = 1970000040;
static constexpr int32_t GER_D6_LAST   = 1970000074;
static constexpr int32_t GER_D7_POOL   = 1970000075;  // Inactive D7 pool (204 teams)
static constexpr int32_t GER_DFB_POKAL = 1301410;     // 0x13DBA2 DFB-Pokal
static constexpr int32_t GER_SUPERCUP  = 109135;      // 0x01AA4F DFB-Ligapokal (<=2007) -> DFL-Supercup (>=2010)

static constexpr uintptr_t GER_FIRST_VT_SLOT72   = 0x0114BD94u + 72 * 4;
static constexpr uintptr_t GER_SECOND_VT_SLOT72  = 0x0114C304u + 72 * 4;
static constexpr uintptr_t GER_LC_VT_SLOT69      = 0x0114C04Cu + 69 * 4;  // GER_LEAGUE_CUP setup_stages (orig 0x00BEE0F0)
static constexpr uintptr_t GER_LC_VT_SLOT71      = 0x0114C04Cu + 71 * 4;  // GER_LEAGUE_CUP get_stage_settings (orig 0x00BEEA50)
static constexpr uintptr_t GER_RLPAR_VT_SLOT152  = 0x0114CB2Cu + 152 * 4; // GER_RL_PARENT assign_teams_to_children (orig 0x00C4D360)
static constexpr uintptr_t GER_RLPAR_VT_SLOT153  = 0x0114CB2Cu + 153 * 4; // GER_RL_PARENT skip_balanced_solver! (orig 0x0074EBE0 -> MUST be 0x0084E950!)
static constexpr uintptr_t GER_OLDIV_VT_SLOT69   = 0x0114C5BCu + 69 * 4;  // v38: setup_stages (was 0x007560A0 NO-OP!)
static constexpr uintptr_t GER_OLDIV_VT_SLOT71   = 0x0114C5BCu + 71 * 4;  // get_stage_settings (was 0x00C11280)
static constexpr uintptr_t GER_OLDIV_VT_SLOT80   = 0x0114C5BCu + 80 * 4;  // extra relegation delta (was 0x0084E950)
static constexpr uintptr_t GER_OLPAR_VT_SLOT86   = 0x0114CDF4u + 86 * 4;  // v38: sort_promoted_teams (was 0x00AC8C70)
static constexpr uintptr_t GER_OLPAR_VT_SLOT150  = 0x0114CDF4u + 150 * 4; // v38: check_children_finished (was 0x007560A0)
static constexpr uintptr_t GER_OLPAR_VT_SLOT152  = 0x0114CDF4u + 152 * 4; // v0.9.9: assign_teams_to_children balanced + self-heal (orig 0x00C4D360)
static constexpr uintptr_t GER_OLPAR_VT_SLOT153  = 0x0114CDF4u + 153 * 4; // MUST stay 0x0084E950 (return 0 -> balanced 0x00C4CA10!)

static volatile bool g_ger_d5_active       = false;
static volatile bool g_ger_d6_active       = false;
static volatile bool g_ger_playoffs_active = false;

struct GerOlSpec {
    int32_t uid;
    int16_t target_size;
    int32_t rl_uid;
};
static constexpr int GER_OL_COUNT = 14;
static constexpr GerOlSpec kGerOl14[GER_OL_COUNT] = {
    { 8700001,       19, GER_RL_BY   }, // 0:  Bayernliga Nord
    { 8700002,       18, GER_RL_SW   }, // 1:  Oberliga Baden-Württemberg
    { 8700003,       18, GER_RL_SW   }, // 2:  Hessenliga
    { 8700004,       20, GER_RL_SW   }, // 3:  Oberliga Rheinland-Pfalz/Saar
    { 8700005,       18, GER_RL_W    }, // 4:  Oberliga Westfalen
    { 8700006,       18, GER_RL_W    }, // 5:  Oberliga Niederrhein
    { 8700007,       16, GER_RL_NO   }, // 6:  NOFV-Oberliga Süd
    { 8700008,       16, GER_RL_NO   }, // 7:  NOFV-Oberliga Nord
    { 8700009,       18, GER_RL_NORD }, // 8:  Oberliga Hamburg
    { 8714506,       18, GER_RL_NORD }, // 9:  Oberliga Niedersachsen
    { GER_OL_BREMEN, 16, GER_RL_NORD }, // 10: Bremen-Liga
    { GER_OL_SH,     16, GER_RL_NORD }, // 11: Oberliga Schleswig-Holstein
    { GER_OL_MR,     16, GER_RL_W    }, // 12: Mittelrheinliga
    { GER_OL_BYS,    18, GER_RL_BY   }, // 13: Bayernliga Süd
};
// Number of D6 champions promoted into each of the 14 Oberligas every season (SUM = 35!)
static constexpr int kGerOlD6Up[GER_OL_COUNT] = { 3, 3, 3, 3, 2, 2, 3, 3, 2, 4, 1, 2, 2, 2 };

struct GerD6Spec {
    int32_t uid;
    int16_t target_size;
    int32_t ol_uid;
};
static constexpr int GER_D6_COUNT = 35;
static constexpr GerD6Spec kGerD6_35[GER_D6_COUNT] = {
    { 1970000040, 16, GER_OL_SH     }, // Landesliga Schleswig
    { 1970000041, 16, GER_OL_SH     }, // Landesliga Holstein
    { 1970000042, 16, 8700009       }, // Landesliga Hamburg Hansa
    { 1970000043, 16, 8700009       }, // Landesliga Hamburg Hammonia
    { 1970000044, 16, GER_OL_BREMEN }, // Landesliga Bremen
    { 1970000045, 18, 8714506       }, // Landesliga Hannover
    { 1970000046, 18, 8714506       }, // Landesliga Lüneburg
    { 1970000047, 17, 8714506       }, // Landesliga Weser-Ems
    { 1970000048, 18, 8714506       }, // Landesliga Braunschweig
    { 1970000049, 16, 8700008       }, // Verbandsliga Mecklenburg-Vorpommern
    { 1970000050, 16, 8700008       }, // Brandenburg-Liga
    { 1970000051, 18, 8700008       }, // Berlin-Liga
    { 1970000052, 19, 8700007       }, // Verbandsliga Sachsen-Anhalt
    { 1970000053, 15, 8700007       }, // Thüringenliga
    { 1970000054, 16, 8700007       }, // Sachsenliga
    { 1970000055, 20, 8700006       }, // Landesliga Niederrhein Gr. 1
    { 1970000056, 20, 8700006       }, // Landesliga Niederrhein Gr. 2
    { 1970000057, 16, GER_OL_MR     }, // Landesliga Mittelrhein St. 1
    { 1970000058, 16, GER_OL_MR     }, // Landesliga Mittelrhein St. 2
    { 1970000059, 16, 8700005       }, // Westfalenliga St. 1
    { 1970000060, 16, 8700005       }, // Westfalenliga St. 2
    { 1970000061, 17, 8700004       }, // Rheinlandliga
    { 1970000062, 15, 8700004       }, // Verbandsliga Südwest
    { 1970000063, 18, 8700004       }, // Saarlandliga
    { 1970000064, 17, 8700003       }, // Verbandsliga Hessen Nord
    { 1970000065, 17, 8700003       }, // Verbandsliga Hessen Mitte
    { 1970000066, 17, 8700003       }, // Verbandsliga Hessen Süd
    { 1970000067, 16, 8700002       }, // Verbandsliga Baden
    { 1970000068, 17, 8700002       }, // Verbandsliga Südbaden
    { 1970000069, 16, 8700002       }, // Verbandsliga Württemberg
    { 1970000070, 18, 8700001       }, // Landesliga Bayern NW
    { 1970000071, 18, 8700001       }, // Landesliga Bayern NO
    { 1970000072, 17, 8700001       }, // Landesliga Bayern Mitte
    { 1970000073, 18, GER_OL_BYS    }, // Landesliga Bayern SW
    { 1970000074, 18, GER_OL_BYS    }, // Landesliga Bayern SO
};

static constexpr int GER_RL_COUNT = 5;
static constexpr int32_t kGerRlUids[GER_RL_COUNT] = {
    GER_RL_NORD, GER_RL_NO, GER_RL_W, GER_RL_SW, GER_RL_BY
};
// Number of Oberliga champions promoted into each Regionalliga every season (SUM = 14)
static constexpr int kGerRlOlUp[GER_RL_COUNT] = { 4, 2, 3, 3, 2 };

static int ger_ol_index(int32_t uid) {
    for (int i = 0; i < GER_OL_COUNT; ++i)
        if (kGerOl14[i].uid == uid) return i;
    return -1;
}
static int ger_d6_index(int32_t uid) {
    if (uid < GER_D6_FIRST || uid > GER_D6_LAST) return -1;
    int idx = uid - GER_D6_FIRST;
    return (idx >= 0 && idx < GER_D6_COUNT && kGerD6_35[idx].uid == uid) ? idx : -1;
}
static int ger_rl_index(int32_t uid) {
    for (int i = 0; i < GER_RL_COUNT; ++i)
        if (kGerRlUids[i] == uid) return i;
    return -1;
}

// Pure D4<->D5 parity solver: SUM(out_releg[0..4]) == 14 == SUM(kGerRlOlUp[0..4]) ALWAYS!
static void ger_compute_rl_releg_table(const int cur_n[GER_RL_COUNT], int out_releg[GER_RL_COUNT]) {
    int sum = 0;
    for (int k = 0; k < GER_RL_COUNT; ++k) {
        int r = kGerRlOlUp[k] + (cur_n[k] - 18);
        if (r < 1) r = 1;
        if (r > 7) r = 7;
        out_releg[k] = r;
        sum += r;
    }
    int guard = 0;
    while (sum > 14 && ++guard <= 64) {
        int best = -1, best_score = -999;
        for (int k = 0; k < GER_RL_COUNT; ++k) {
            if (out_releg[k] <= 1) continue;
            int sc = (out_releg[k] - kGerRlOlUp[k]) * 10 - (cur_n[k] - 18);
            if (sc > best_score) { best_score = sc; best = k; }
        }
        if (best < 0) break;
        --out_releg[best];
        --sum;
    }
    guard = 0;
    while (sum < 14 && ++guard <= 64) {
        int best = -1, best_score = -999;
        for (int k = 0; k < GER_RL_COUNT; ++k) {
            if (out_releg[k] >= 7) continue;
            int sc = (cur_n[k] - out_releg[k]) * 10 + (cur_n[k] - 18);
            if (sc > best_score) { best_score = sc; best = k; }
        }
        if (best < 0) break;
        ++out_releg[best];
        ++sum;
    }
}

// Pure D5<->D6 parity solver (v32): SUM(out_releg[0..13]) == 35 == SUM(kGerOlD6Up[0..13]) ALWAYS!
static void ger_compute_ol_releg_table(const int cur_n[GER_OL_COUNT], int out_releg[GER_OL_COUNT]) {
    int sum = 0;
    for (int i = 0; i < GER_OL_COUNT; ++i) {
        int r = kGerOlD6Up[i] + (cur_n[i] - kGerOl14[i].target_size);
        if (r < 1) r = 1;
        if (r > 6) r = 6;
        out_releg[i] = r;
        sum += r;
    }
    int guard = 0;
    while (sum > 35 && ++guard <= 128) {
        int best = -1, best_score = -9999;
        for (int i = 0; i < GER_OL_COUNT; ++i) {
            if (out_releg[i] <= 1) continue;
            int sc = (out_releg[i] - kGerOlD6Up[i]) * 10 - (cur_n[i] - kGerOl14[i].target_size);
            if (sc > best_score) { best_score = sc; best = i; }
        }
        if (best < 0) break;
        --out_releg[best];
        --sum;
    }
    guard = 0;
    while (sum < 35 && ++guard <= 128) {
        int best = -1, best_score = -9999;
        for (int i = 0; i < GER_OL_COUNT; ++i) {
            if (out_releg[i] >= 6) continue;
            int sc = (cur_n[i] - out_releg[i]) * 10 + (cur_n[i] - kGerOl14[i].target_size);
            if (sc > best_score) { best_score = sc; best = i; }
        }
        if (best < 0) break;
        ++out_releg[best];
        ++sum;
    }
}

// Pure bottom-tier <-> inactive pool snap-back solver (used by OL->D6 pool when D6 inactive, and by D6->D7 pool):
// Relegates (2 + cur_n - target_n) clamped to [1, 5], returns slot80 delta = (2 - releg) so incoming == 2 always.
static void ger_ol_releg_and_delta(int cur_n, int target_n, int* out_releg, int8_t* out_slot80) {
    int releg = 2 + (cur_n - target_n);
    if (releg < 1) releg = 1;
    if (releg > 5) releg = 5;
    if (out_releg) *out_releg = releg;
    if (out_slot80) *out_slot80 = static_cast<int8_t>(2 - releg);
}

static void* ger_comp_by_uid(int32_t uid) {
    DbTable* comp_db = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
    return is_plausible_ptr(comp_db) ? hook_find_by_uid(comp_db, nullptr, uid) : nullptr;
}
static bool ger_detect_db() {
    return ger_comp_by_uid(GER_3LIGA) && ger_comp_by_uid(GER_RL_NO) && ger_comp_by_uid(GER_RL_W) && ger_comp_by_uid(GER_RL_BY);
}
static bool ger_detect_d5_db() {
    if (!g_ger_active || getenv("FM2006_NO_GER_D5") != nullptr) return false;
    return ger_comp_by_uid(GER_OL_BREMEN) && ger_comp_by_uid(GER_OL_SH) &&
           ger_comp_by_uid(GER_OL_MR) && ger_comp_by_uid(GER_OL_BYS) && ger_comp_by_uid(GER_D6_POOL);
}
static bool ger_detect_d6_db() {
    if (!g_ger_d5_active || getenv("FM2006_NO_GER_D6_D7") != nullptr) return false;
    return ger_comp_by_uid(GER_D6_FIRST) && ger_comp_by_uid(GER_D6_LAST) && ger_comp_by_uid(GER_D7_POOL);
}
static bool ger_comp_is_active(void* comp) {
    if (!is_plausible_ptr(comp)) return false;
    void** vt = *reinterpret_cast<void***>(comp);
    if (!is_plausible_ptr(vt)) return false;
    return reinterpret_cast<uint8_t (__thiscall*)(void*, uint8_t)>(vt[0x54 / 4])(comp, 1) != 0;
}
static bool ger_ol_is_active() {
    return g_ger_d5_active && ger_comp_is_active(ger_comp_by_uid(GER_OL_PARENT));
}
static bool ger_d6_is_active() {
    return g_ger_d6_active && ger_comp_is_active(ger_comp_by_uid(GER_D6_POOL));
}
static uint8_t ger_rl_promotion_places(int32_t uid) {
    if (uid == GER_RL_W || uid == GER_RL_SW) return 1;       // West, Südwest: champion up
    uint16_t y = *reinterpret_cast<const uint16_t*>(VA_GAME_YEAR_U16);
    int k = static_cast<int>(y % 3u);                        // the group that sits out this year
    int idx = (uid == GER_RL_NORD) ? 0 : (uid == GER_RL_NO) ? 1 : (uid == GER_RL_BY) ? 2 : -1;
    if (idx < 0) return 0;
    return idx == k ? 0 : 1;
}

static void ger_patch_vt_slot(uintptr_t addr, uintptr_t orig_val, uintptr_t target_val) {
    uintptr_t* slot = reinterpret_cast<uintptr_t*>(addr);
    if (!orig_val || *slot == target_val) return;
    DWORD old = 0;
    if (VirtualProtect(slot, 4, PAGE_EXECUTE_READWRITE, &old)) {
        *slot = target_val;
        VirtualProtect(slot, 4, old, &old);
    }
}

// ---- promotion / relegation target translation (only inside the German stage-settings calls) ------
enum GerCtx {
    GER_CTX_NONE   = 0,
    GER_CTX_FIRST  = 1,
    GER_CTX_SECOND = 2,
    GER_CTX_3LIGA  = 3,
    GER_CTX_RLDIV  = 4,
    GER_CTX_OLDIV  = 5,
    GER_CTX_D6DIV  = 6
};
static int g_ger_ctx = GER_CTX_NONE;
static int32_t g_ger_ctx_uid = 0;
static int g_ger_ctx_rl_releg = 0;
static int g_ger_ctx_ol_releg = 2;
static int8_t  g_ger_rl_slot80_delta[GER_RL_COUNT] = {};
static int8_t  g_ger_ol_slot80_delta[GER_OL_COUNT] = {};
static int8_t  g_ger_d6_slot80_delta[GER_D6_COUNT] = {};
static uint8_t g_ger_rl_releg[GER_RL_COUNT]        = { 4, 2, 3, 3, 2 };
static uint8_t g_ger_ol_releg[GER_OL_COUNT]        = { 3, 3, 3, 3, 2, 2, 3, 3, 2, 4, 1, 2, 2, 2 };
static uint8_t g_ger_d6_releg[GER_D6_COUNT]        = {
    2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2
};

// ============================================================================
// Block 2 (v0.9.9): Germany DFL-Supercup (UID 109135, vtable 0x0114C04C)
//   - comp_year <= 2007: Classic 6-team DFB-Ligapokal (mode 0)
//   - comp_year 2008..2009: Historically dormant between Ligapokal & DFL-Supercup (mode 1)
//   - comp_year >= 2010: Authentic 1-match 2-team DFL-Supercup in mid-August (mode 2)
//       Participants: Bundesliga Champion vs DFB-Pokal Winner
//       Domestic double rule -> Bundesliga Runner-Up! (e.g. 2024/25 Leverkusen vs Stuttgart!)
// ============================================================================
static inline int ger_supercup_mode_pure(uint16_t start_year, uint16_t comp_year) {
    uint16_t eff_yr = (comp_year >= 1995u && comp_year <= 2200u) ? comp_year : start_year;
    if (eff_yr <= 2007u) return 0; // Classic 6-team DFB-Ligapokal
    if (eff_yr <= 2009u) return 1; // Historically dormant (2008, 2009)
    return 2;                      // 1-match 2-team DFL-Supercup (2010/11+)
}

static inline bool ger_select_supercup_pair_pure(int32_t bl_winner,
                                                 int32_t bl_runner_up,
                                                 int32_t pokal_winner,
                                                 int32_t pokal_runner_up,
                                                 int32_t bl_third,
                                                 int32_t* out_home,
                                                 int32_t* out_away) {
    if (out_home) *out_home = -1;
    if (out_away) *out_away = -1;
    if (bl_winner <= 0) return false;
    int32_t away = -1;
    if (pokal_winner > 0 && pokal_winner != bl_winner) {
        away = pokal_winner;     // Standard: Bundesliga champion vs DFB-Pokal winner
    } else if (bl_runner_up > 0 && bl_runner_up != bl_winner) {
        away = bl_runner_up;     // Domestic double: Bundesliga runner-up!
    } else if (pokal_runner_up > 0 && pokal_runner_up != bl_winner) {
        away = pokal_runner_up;  // Secondary fallback
    } else if (bl_third > 0 && bl_third != bl_winner) {
        away = bl_third;
    }
    if (away <= 0 || away == bl_winner) return false;
    if (out_home) *out_home = bl_winner;
    if (out_away) *out_away = away;
    return true;
}

static inline void ger_supercup_match_date_pure(uint16_t /*comp_year*/,
                                                uint8_t* out_day,
                                                uint8_t* out_mon0,
                                                uint8_t* out_dow) {
    if (out_day)  *out_day  = 16u; // Mid-August preseason Saturday
    if (out_mon0) *out_mon0 = 7u;  // August (0-based)
    if (out_dow)  *out_dow  = 7u;  // Saturday (FM 2006: 1=Sun..7=Sat)
}

static uintptr_t g_ger_lc_s69_orig = 0;
static uintptr_t g_ger_lc_s71_orig = 0;

struct GerSupercupSetupArg {
    void*    comp;
    uint16_t comp_year;
    bool     created;
};

static void* ger_find_bl_top_team_by_rank(int want_rank, void* skip_team) {
    void* bl = ger_comp_by_uid(GER_BL);
    DbTable* team_db = *reinterpret_cast<DbTable**>(VA_TEAM_DB_PTR);
    if (!is_plausible_ptr(bl) || !is_plausible_ptr(team_db) || !is_plausible_ptr(team_db->arr)) return nullptr;
    StepArray* tarr = team_db->arr;
    int32_t tcnt = tarr->count;
    if (tcnt <= 0 || tcnt > 500000 || !is_plausible_ptr(tarr->data)) return nullptr;
    void* best = nullptr;
    int best_score = -1000000;
    for (int32_t i = 0; i < tcnt; ++i) {
        uint8_t* t = reinterpret_cast<uint8_t*>(get_array_elem(tarr, i));
        if (!is_plausible_ptr(t) || t[0x40] != 0u || *reinterpret_cast<int32_t*>(t + 0x3C) != 0) continue;
        if (*reinterpret_cast<void**>(t + 0x54) != bl) continue;
        if (t == skip_team) continue;
        int8_t lpos = static_cast<int8_t>(t[0x60]);
        int16_t rep = *reinterpret_cast<int16_t*>(t + 0x6C);
        int sc = rep;
        if (lpos == want_rank) sc += 500000;
        else if (lpos >= 1 && lpos <= 18) sc += (20 - lpos) * 5000;
        if (sc > best_score) { best_score = sc; best = t; }
    }
    return best;
}

static void __cdecl ger_supercup_setup_stages_inner(void* raw) {
    auto* a = reinterpret_cast<GerSupercupSetupArg*>(raw);
    a->created = false;
    if (!is_plausible_ptr(a->comp)) return;

    auto read_hist_pair = [](int32_t cuid, void*& out_w, void*& out_ru) {
        out_w = nullptr; out_ru = nullptr;
        void* c = ger_comp_by_uid(cuid);
        if (!is_plausible_ptr(c)) return;
        uint8_t* hi = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(c) + 0x1C);
        if (!is_plausible_ptr(hi)) return;
        void* w  = *reinterpret_cast<void**>(hi + 0x24);
        void* ru = *reinterpret_cast<void**>(hi + 0x28);
        if (is_plausible_ptr(w))  out_w  = w;
        if (is_plausible_ptr(ru)) out_ru = ru;
    };

    void *bl_w = nullptr, *bl_ru = nullptr, *pk_w = nullptr, *pk_ru = nullptr;
    read_hist_pair(GER_BL,        bl_w, bl_ru);
    read_hist_pair(GER_DFB_POKAL, pk_w, pk_ru);
    if (!is_plausible_ptr(bl_w))  bl_w  = ger_find_bl_top_team_by_rank(1, nullptr);
    if (!is_plausible_ptr(bl_ru) || bl_ru == bl_w) bl_ru = ger_find_bl_top_team_by_rank(2, bl_w);
    void* bl_3rd = ger_find_bl_top_team_by_rank(3, bl_w);

    auto t_uid = [](void* tm) -> int32_t {
        if (!is_plausible_ptr(tm)) return -1;
        void* cl = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(tm) + 0x38);
        return is_plausible_ptr(cl) ? call_get_uid(cl) : call_get_uid(tm);
    };
    int32_t uid_bl_w = t_uid(bl_w), uid_bl_ru = t_uid(bl_ru), uid_pk_w = t_uid(pk_w), uid_pk_ru = t_uid(pk_ru), uid_bl_3 = t_uid(bl_3rd);
    int32_t sel_h = -1, sel_a = -1;
    if (!ger_select_supercup_pair_pure(uid_bl_w, uid_bl_ru, uid_pk_w, uid_pk_ru, uid_bl_3, &sel_h, &sel_a)) return;

    void* home_tm = bl_w;
    void* away_tm = (sel_a == uid_pk_w && is_plausible_ptr(pk_w))  ? pk_w  :
                    (sel_a == uid_bl_ru && is_plausible_ptr(bl_ru)) ? bl_ru :
                    (sel_a == uid_pk_ru && is_plausible_ptr(pk_ru)) ? pk_ru : bl_3rd;
    if (!is_plausible_ptr(home_tm) || !is_plausible_ptr(away_tm) || home_tm == away_tm) return;

    // Set num_stages = 1 and attach a single 2-team native CUP_STAGE (Final)
    reinterpret_cast<void (__thiscall*)(void*, int32_t)>(0x00AC24F0u)(a->comp, 1);
    struct ScTeamList { uint32_t vtable; void* data; uint16_t count; uint16_t pad_hi; uint16_t cap; uint16_t pad2; };
    ScTeamList list{ 0x00EB4ECCu, nullptr, 0, 0, 0, 0 };
    using PushTeamFn = void (__thiscall*)(void*, void*);
    auto push_fn = reinterpret_cast<PushTeamFn>(0x005583D0u);
    push_fn(&list, home_tm);
    push_fn(&list, away_tm);

    if (list.count == 2u) {
        void* mem = reinterpret_cast<void* (__cdecl*)(uint32_t)>(0x00C4E070u)(0x30u);
        if (mem) {
            void* cup = reinterpret_cast<void* (__thiscall*)(void*, int32_t, void*, int32_t, int32_t)>(0x00B44060u)(
                mem, 0, &list, 0, 0);
            if (cup) {
                reinterpret_cast<void (__thiscall*)(void*, void*, int32_t)>(0x00AC5150u)(a->comp, cup, 1);
                a->created = true;
                log_newgame_diag("GER_DFL_SUPERCUP (109135): yr=%u scheduled 1-match Final home_uid=%d vs away_uid=%d (double=%d)",
                                 static_cast<unsigned>(a->comp_year), sel_h, sel_a,
                                 (uid_pk_w == uid_bl_w) ? 1 : 0);
            }
        }
    }
    reinterpret_cast<void (__thiscall*)(void*)>(0x00558550u)(&list);
}

static void* ger_build_supercup_stage0_settings(void* comp, uint16_t comp_year, void* a2) {
    int16_t* cnt = reinterpret_cast<int16_t*>(a2);
    if (is_plausible_ptr(cnt) && *cnt == -1) *cnt = 2;
    if (!is_plausible_ptr(cnt) || *cnt != 2) return nullptr;

    uint8_t* css = reinterpret_cast<uint8_t*>(reinterpret_cast<void* (__cdecl*)(uint32_t)>(0x00C4E070u)(0x48u));
    if (!css) return nullptr;
    reinterpret_cast<void* (__thiscall*)(void*)>(0x00B480D0u)(css);
    *reinterpret_cast<uint32_t*>(css + 4) = 0u;
    *reinterpret_cast<uint16_t*>(css + 8) = 2u;

    uint8_t rb[0xA0] = {};
    reinterpret_cast<void* (__thiscall*)(void*, int32_t, void*, void*)>(0x00B49AB0u)(rb, 2000, comp, css);

    uint8_t day = 16u, mon0 = 7u, dow = 7u;
    ger_supercup_match_date_pure(comp_year, &day, &mon0, &dow);

    reinterpret_cast<void (__thiscall*)(void*, uint32_t)>(0x00B43720u)(rb, 0x14u); // Final (0x14)
    reinterpret_cast<void (__thiscall*)(void*, int32_t, int32_t, int32_t, int32_t, int32_t)>(0x00B3B550u)(
        rb, 1200, 1, 6 /*Jul*/, 2000, 6);
    reinterpret_cast<void (__thiscall*)(void*, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t)>(0x00B3B760u)(
        rb, 1930, static_cast<int32_t>(day), static_cast<int32_t>(mon0), 2000, static_cast<int32_t>(dow), 0);

    *reinterpret_cast<uint16_t*>(rb + 0x20) = 0x0003u; // Fixed 1-match Final
    *reinterpret_cast<uint16_t*>(rb + 0x22) = 0u;      // Played at home club's stadium (authentic DFL-Supercup!)
    rb[0x25] = 7u;                                     // 7 subs on bench
    *reinterpret_cast<uint16_t*>(rb + 0x26) = 2u;      // 2 teams
    *reinterpret_cast<uint16_t*>(rb + 0x28) = 1u;      // 1 match
    *reinterpret_cast<uint16_t*>(rb + 0x2A) = 2u;      // 2 entering teams
    *reinterpret_cast<uint16_t*>(rb + 0x2E) = 3u;      // base subs (era-scaled to 5 in modern eras)
    rb[0x33] = 0u;
    rb[0x34] = 1u;                                     // Single leg (1 match!)
    *reinterpret_cast<uint16_t*>(rb + 0x36) = 0u;
    *reinterpret_cast<uint16_t*>(rb + 0x38) = 0u;
    rb[0x3E] = 0u;
    rb[0x4D] = 0xFEu;
    rb[0x4E] = 0xFEu;

    // Extra time + Penalties on draw (exact native pattern!)
    reinterpret_cast<void (__thiscall*)(void*, int32_t, int32_t, int32_t, int32_t)>(0x00B40C80u)(rb, 0, 3, -1, -1);
    reinterpret_cast<void (__thiscall*)(void*, int32_t, int32_t, int32_t, int32_t)>(0x00B3BAD0u)(rb, 0, 0x0C, -1, -1);
    reinterpret_cast<void (__thiscall*)(void*)>(0x00B482E0u)(rb);

    // Record Champion & Runner-Up into native COMP_HISTORY!
    reinterpret_cast<void (__thiscall*)(void*, uint8_t, uint8_t)>(0x00B40280u)(css, 0u, 0u);
    reinterpret_cast<void (__thiscall*)(void*, uint8_t, uint8_t, int32_t, int32_t)>(0x00B455E0u)(css, 0x14u, 1u, -1, -1);
    reinterpret_cast<void (__thiscall*)(void*, uint8_t, uint8_t, int32_t, int32_t)>(0x00B455E0u)(css, 0x14u, 0u, -1, -1);

    *reinterpret_cast<uint32_t*>(rb + 0x7C) = 0x00E31320u;
    *reinterpret_cast<uint32_t*>(rb + 0x84) = 0x00E31320u;
    reinterpret_cast<void (__thiscall*)(void*)>(0x00B48270u)(rb);
    return css;
}

static void __fastcall hook_ger_lc_setup_stages(void* comp, void*, uint32_t a1) {
    uint16_t cy = is_plausible_ptr(comp)
        ? *reinterpret_cast<const uint16_t*>(reinterpret_cast<const uint8_t*>(comp) + 0x9Cu)
        : 0u;
    if (cy < 1995u || cy > 2200u) cy = *reinterpret_cast<const uint16_t*>(VA_GAME_YEAR_U16);
    int mode = ger_supercup_mode_pure(2024u, cy);
    if (mode == 0) {
        if (g_ger_lc_s69_orig) reinterpret_cast<void (__thiscall*)(void*, uint32_t)>(g_ger_lc_s69_orig)(comp, a1);
        return;
    }
    if (mode == 1) return; // Historically dormant 2008..2009
    GerSupercupSetupArg arg{ comp, cy, false };
    run_guarded_call(&ger_supercup_setup_stages_inner, &arg);
}

static void* __fastcall hook_ger_lc_get_stage_settings(void* comp, void*, uint32_t a1, void* a2) {
    uint16_t cy = is_plausible_ptr(comp)
        ? *reinterpret_cast<const uint16_t*>(reinterpret_cast<const uint8_t*>(comp) + 0x9Cu)
        : 0u;
    if (cy < 1995u || cy > 2200u) cy = *reinterpret_cast<const uint16_t*>(VA_GAME_YEAR_U16);
    int mode = ger_supercup_mode_pure(2024u, cy);
    if (mode == 0) {
        return g_ger_lc_s71_orig
            ? reinterpret_cast<void* (__thiscall*)(void*, uint32_t, void*)>(g_ger_lc_s71_orig)(comp, a1, a2)
            : nullptr;
    }
    if (mode == 1 || (a1 & 0xFFu) != 0u) return nullptr;
    return ger_build_supercup_stage0_settings(comp, cy, a2);
}

using LssSetTargetFn = void (__thiscall*)(void* lss, int32_t uid, int32_t places, int32_t a3);
static LssSetTargetFn g_orig_lss_promo = nullptr, g_orig_lss_releg = nullptr;
static uint32_t g_ger_xlate_log = 0;

static void fra_fix_lss_target(bool is_promo, int32_t& uid, int32_t& places, int32_t& a3);

static void __fastcall hook_lss_promo(void* lss, void*, int32_t uid, int32_t places, int32_t a3) {
    ukr_fix_target(lss, reinterpret_cast<uintptr_t>(__builtin_return_address(0)), true, uid, places);
    fra_fix_lss_target(true, uid, places, a3);
    if (g_ger_ctx == GER_CTX_SECOND && uid == GER_BL && g_ger_playoffs_active) {
        places = 2; a3 = 3; // 2 direct up + 1 playoff (max 3 up)
    } else if (g_ger_ctx == GER_CTX_3LIGA && uid == GER_BL) {
        uid = GER_2BL;
        if (g_ger_playoffs_active) { places = 2; a3 = 3; }
        else                       { places = 3; a3 = -1; }
    } else if (g_ger_ctx == GER_CTX_RLDIV && uid == GER_2BL) {
        uid = GER_3LIGA; places = ger_rl_promotion_places(g_ger_ctx_uid); a3 = -1;
    } else if (g_ger_ctx == GER_CTX_OLDIV && uid == GER_BL) {
        uid = GER_RL_PARENT; places = 1; a3 = -1; // Oberliga champion -> Regionalliga
    } else if (g_ger_ctx == GER_CTX_D6DIV && uid == GER_BL) {
        uid = GER_OL_PARENT; places = 1; a3 = -1; // Verbandsliga champion -> Oberliga
    }
    if (g_ger_ctx != GER_CTX_NONE && ++g_ger_xlate_log <= 64)
        log_newgame_diag("GER_PYRAMID promotion: comp=%d -> %d places=%d a3=%d", g_ger_ctx_uid, uid, places, a3);
    g_orig_lss_promo(lss, uid, places, a3);
}
static void ita_fix_releg_target(int32_t& uid, int32_t& places);
static bool ita_fix_comp_teams_to_list(uintptr_t ra, int32_t uid, void* list,
                                       int32_t a3, int32_t a4, int32_t a5, uint32_t& out_ret);

static void __fastcall hook_lss_releg(void* lss, void*, int32_t uid, int32_t places, int32_t a3) {
    srb_fix_relegation(lss, reinterpret_cast<uintptr_t>(__builtin_return_address(0)), uid, places);
    ukr_fix_target(lss, reinterpret_cast<uintptr_t>(__builtin_return_address(0)), false, uid, places);
    ita_fix_releg_target(uid, places);
    fra_fix_lss_target(false, uid, places, a3);
    if (g_ger_ctx == GER_CTX_FIRST && uid == GER_2BL && g_ger_playoffs_active) {
        places = 2; a3 = 3; // 2 direct down + 1 playoff (max 3 down)
    } else if (g_ger_ctx == GER_CTX_SECOND && uid == GER_RL_PARENT) {
        uid = GER_3LIGA;
        if (g_ger_playoffs_active) { places = 2; a3 = 3; }
        else                       { places = 3; a3 = -1; }
    } else if (g_ger_ctx == GER_CTX_RLDIV && uid == GER_OL_PARENT && g_ger_ctx_rl_releg > 0) {
        places = g_ger_ctx_rl_releg; a3 = -1; // exact 14==14 D4<->D5 parity
    } else if (g_ger_ctx == GER_CTX_OLDIV && uid == GER_RL_PARENT) {
        uid = GER_D6_POOL; places = g_ger_ctx_ol_releg; a3 = -1; // Oberliga -> D6 Parent (or D6 pool if D6 inactive)
    } else if (g_ger_ctx == GER_CTX_D6DIV && uid == GER_RL_PARENT) {
        uid = GER_D7_POOL; places = g_ger_ctx_ol_releg; a3 = -1; // Verbandsliga -> D7 Pool
    }
    if (g_ger_ctx != GER_CTX_NONE && ++g_ger_xlate_log <= 64)
        log_newgame_diag("GER_PYRAMID relegation: comp=%d -> %d places=%d a3=%d", g_ger_ctx_uid, uid, places, a3);
    g_orig_lss_releg(lss, uid, places, a3);
}

// ---- Native 2-Legged Relegation Playoff Engine Helpers (verified from SWE_Allsvenskan 0x00BDE480..0x00BDE859 & 0x00BDA4C0) ----
struct GerPlayoffFilter {
    uint32_t vt1;
    uint32_t vt2;
    uint32_t status;
    int32_t  pad;
};
static constexpr uint32_t GER_PO_FILTER_VT1     = 0x01117604u;
static constexpr uint32_t GER_PO_FILTER_VT2     = 0x011175F8u;
static constexpr uint32_t GER_PO_STATUS_PROMO   = 0x15u;
static constexpr uint32_t GER_PO_STATUS_RELEG   = 0x18u;
static constexpr uint32_t GER_PO_FATE_PROMOTED  = 1u;
static constexpr uint32_t GER_PO_FATE_RELEGATED = 4u;
static constexpr uint32_t GER_PO_FATE_STAY      = 6u;

static void ger_add_playoff_zone_rule(void* lss, uint32_t mode, uint32_t status) {
    if (!is_plausible_ptr(lss)) return;
    GerPlayoffFilter flt{ GER_PO_FILTER_VT1, GER_PO_FILTER_VT2, status, -1 };
    reinterpret_cast<void (__thiscall*)(void*, uint32_t, void*)>(0x00B0FF00u)(lss, mode, &flt);
}

static void* ger_build_playoff_stage1_settings(void* comp, void* a2,
                                               int32_t upper_uid, int32_t lower_uid,
                                               int32_t draw_day, int32_t leg1_day) {
    int16_t* cnt = reinterpret_cast<int16_t*>(a2);
    if (is_plausible_ptr(cnt) && *cnt == -1) *cnt = 2;
    if (!is_plausible_ptr(cnt) || *cnt != 2) return nullptr;

    uint8_t* css = reinterpret_cast<uint8_t*>(reinterpret_cast<void* (__cdecl*)(uint32_t)>(0x00C4E070u)(0x48));
    if (!css) return nullptr;
    reinterpret_cast<void* (__thiscall*)(void*)>(0x00B480D0u)(css);
    *reinterpret_cast<uint32_t*>(css + 4) = 0;
    *reinterpret_cast<uint16_t*>(css + 8) = 2;

    uint8_t rb[0xA0] = {};
    reinterpret_cast<void* (__thiscall*)(void*, int32_t, void*, void*)>(0x00B49AB0u)(rb, 0x7D0, comp, css);
    *reinterpret_cast<uint16_t*>(rb + 0x20) = 0;
    *reinterpret_cast<uint16_t*>(rb + 0x22) = 0;
    rb[0x25] = 4;
    *reinterpret_cast<uint16_t*>(rb + 0x2E) = 7;
    rb[0x33] = 0;
    rb[0x34] = 2;
    rb[0x3E] = 1;
    reinterpret_cast<void (__thiscall*)(void*, uint32_t)>(0x00B43720u)(rb, 0x15u);
    reinterpret_cast<void (__thiscall*)(void*, int32_t, int32_t, int32_t, int32_t, int32_t)>(0x00B3B550u)(
        rb, 0x4B0, draw_day, 4, 0x7D1, 2);
    reinterpret_cast<void (__thiscall*)(void*, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t)>(0x00B3B760u)(
        rb, 0x78A, leg1_day, 4, 0x7D1, 4, 0);

    *reinterpret_cast<uint16_t*>(rb + 0x26) = 2;
    *reinterpret_cast<uint16_t*>(rb + 0x28) = 1;
    *reinterpret_cast<uint16_t*>(rb + 0x2A) = 2;
    *reinterpret_cast<uint16_t*>(rb + 0x36) = 4;
    *reinterpret_cast<uint16_t*>(rb + 0x38) = 0x78A;

    auto set_leg_rule = reinterpret_cast<void (__thiscall*)(void*, int32_t, int32_t, int32_t, int32_t)>(0x00B40C80u);
    auto set_leg_tv   = reinterpret_cast<void (__thiscall*)(void*, int32_t, int32_t, int32_t, int32_t)>(0x00B3BAD0u);
    set_leg_rule(rb, 0, 1, -1, -1);
    set_leg_rule(rb, 1, 3, -1, -1);
    set_leg_tv(rb, 0, 0x0A, -1, -1);
    set_leg_tv(rb, 1, 0x0C, -1, -1);
    reinterpret_cast<void (__thiscall*)(void*)>(0x00B482E0u)(rb);

    auto add_fate = reinterpret_cast<void (__thiscall*)(void*, uint32_t, uint32_t, int32_t, uint32_t, uint32_t, uint32_t)>(0x00B46860u);
    add_fate(css, 0x15u, 0, upper_uid, 0, 0, GER_PO_FATE_STAY);
    add_fate(css, 0x15u, 1, upper_uid, 0, 0, GER_PO_FATE_RELEGATED);
    add_fate(css, 0x15u, 0, lower_uid, 0, 0, GER_PO_FATE_PROMOTED);
    add_fate(css, 0x15u, 1, lower_uid, 0, 0, GER_PO_FATE_STAY);

    *reinterpret_cast<uint32_t*>(rb + 0x7C) = 0x00E31320u;
    *reinterpret_cast<uint32_t*>(rb + 0x84) = 0x00E31320u;
    reinterpret_cast<void (__thiscall*)(void*)>(0x00B48270u)(rb);

    static int logged = 0;
    if (++logged <= 8)
        log_newgame_diag("GER_PYRAMID Stage 1 playoff settings built: %d vs %d (draw May %d, leg1 May %d)",
                         upper_uid, lower_uid, draw_day, leg1_day);
    return css;
}

struct GerPlayoffCreateArg { int32_t upper_uid; int32_t lower_uid; };
struct GerTeamList { uint32_t vtable; void* data; uint16_t count; uint16_t pad_hi; uint16_t cap; uint16_t pad2; };

static void __cdecl ger_try_create_playoff_inner(void* raw) {
    GerPlayoffCreateArg* arg = reinterpret_cast<GerPlayoffCreateArg*>(raw);
    void* upper = ger_comp_by_uid(arg->upper_uid);
    void* lower = ger_comp_by_uid(arg->lower_uid);
    if (!is_plausible_ptr(upper) || !is_plausible_ptr(lower) || !ger_comp_is_active(upper)) return;

    auto get_stage_a = reinterpret_cast<void* (__thiscall*)(void*, int32_t, int32_t, int32_t)>(0x00AC7280u);
    auto get_stage_b = reinterpret_cast<void* (__thiscall*)(void*, int32_t, int32_t, int32_t)>(0x00AC7320u);

    void* up_s0 = get_stage_a(upper, 0, -1, 0);
    if (!is_plausible_ptr(up_s0)) return;
    void** up_s0_vt = *reinterpret_cast<void***>(up_s0);
    if (!is_plausible_ptr(up_s0_vt)) return;
    if (reinterpret_cast<uint8_t (__thiscall*)(void*, int32_t)>(up_s0_vt[8 / 4])(up_s0, 0) != 2) return;
    if (get_stage_a(upper, 1, -1, 0) != nullptr) return;

    bool lower_active = ger_comp_is_active(lower);
    if (lower_active) {
        void* lo_s0 = get_stage_a(lower, 0, -1, 0);
        if (!is_plausible_ptr(lo_s0)) return;
        void** lo_s0_vt = *reinterpret_cast<void***>(lo_s0);
        if (!is_plausible_ptr(lo_s0_vt)) return;
        if (reinterpret_cast<uint8_t (__thiscall*)(void*, int32_t)>(lo_s0_vt[8 / 4])(lo_s0, 0) != 2) return;
    }

    GerTeamList list{ 0x00EB4ECCu, nullptr, 0, 0, 0, 0 };
    auto collect_by_filter = reinterpret_cast<void (__thiscall*)(void*, void*, void*, int32_t)>(0x00B18D50u);
    void* up_s0_b = get_stage_b(upper, 0, -1, 0);
    if (is_plausible_ptr(up_s0_b)) {
        GerPlayoffFilter f18{ GER_PO_FILTER_VT1, GER_PO_FILTER_VT2, GER_PO_STATUS_RELEG, -1 };
        collect_by_filter(up_s0_b, &f18, &list, -1);
    }
    if (lower_active) {
        void* lo_s0_b = get_stage_b(lower, 0, -1, 0);
        if (is_plausible_ptr(lo_s0_b)) {
            GerPlayoffFilter f15{ GER_PO_FILTER_VT1, GER_PO_FILTER_VT2, GER_PO_STATUS_PROMO, -1 };
            collect_by_filter(lo_s0_b, &f15, &list, -1);
        }
    } else {
        reinterpret_cast<void (__thiscall*)(void*, int32_t, int32_t, int32_t, void*, int32_t)>(0x00ACA3A0u)(
            upper, arg->lower_uid, 1, 2, &list, 0);
    }

    if (list.count == 2) {
        void* mem = reinterpret_cast<void* (__cdecl*)(uint32_t)>(0x00C4E070u)(0x30);
        if (mem) {
            void* cup = reinterpret_cast<void* (__thiscall*)(void*, int32_t, void*, int32_t, int32_t)>(0x00B44060u)(
                mem, 1, &list, 0, 0);
            if (cup) {
                reinterpret_cast<void (__thiscall*)(void*, void*, int32_t)>(0x00AC5150u)(upper, cup, 1);
                if (lower_active)
                    reinterpret_cast<void (__thiscall*)(void*, void*, int32_t)>(0x00AC70C0u)(lower, cup, -1);
                log_newgame_diag("GER_PYRAMID Stage 1 playoff CREATED: %d vs %d (lower_active=%d, teams=%u)",
                                 arg->upper_uid, arg->lower_uid, lower_active ? 1 : 0, list.count);
            }
        }
    }
    reinterpret_cast<void (__thiscall*)(void*)>(0x00558550u)(&list);
}

static void ger_try_create_playoff(int32_t upper_uid, int32_t lower_uid) {
    if (!g_ger_playoffs_active) return;
    GerPlayoffCreateArg a{ upper_uid, lower_uid };
    run_guarded_call(&ger_try_create_playoff_inner, &a);
}

static uintptr_t g_ger_first_s72_orig  = 0;
static uintptr_t g_ger_second_s72_orig = 0;
static void __fastcall hook_ger_on_stage_finished(void* comp, void*, void* stage) {
    if (!g_ger_playoffs_active || !is_plausible_ptr(comp) || !is_plausible_ptr(stage)) return;
    if (reinterpret_cast<uint8_t*>(stage)[8] != 0) return;
    int32_t uid = call_get_uid(comp);
    if (uid == GER_BL)         { ger_try_create_playoff(GER_BL, GER_2BL); }
    else if (uid == GER_2BL)   { ger_try_create_playoff(GER_BL, GER_2BL); ger_try_create_playoff(GER_2BL, GER_3LIGA); }
    else if (uid == GER_3LIGA) { ger_try_create_playoff(GER_2BL, GER_3LIGA); }
}

// ---- B teams ------------------------------------------------------------------------------------
static constexpr uint16_t LSS_FLAG_NO_B_PROMOTION = 0x10;
static int ger_count_b_teams_in(int32_t comp_uid) {
    void* comp = ger_comp_by_uid(comp_uid);
    DbTable* team_db = *reinterpret_cast<DbTable**>(VA_TEAM_DB_PTR);
    if (!comp || !is_plausible_ptr(team_db) || !is_plausible_ptr(team_db->arr)) return -1;
    StepArray* tarr = team_db->arr;
    int32_t tcnt = tarr->count;
    if (tcnt <= 0 || tcnt > 500000 || !is_plausible_ptr(tarr->data)) return -1;
    int n = 0;
    for (int32_t i = 0; i < tcnt; ++i) {
        uint8_t* t = reinterpret_cast<uint8_t*>(get_array_elem(tarr, i));
        if (!is_plausible_ptr(t) || t[0x40] != 0) continue;
        if (*reinterpret_cast<int32_t*>(t + 0x3C) == 0) continue;
        if (*reinterpret_cast<void**>(t + 0x54) == comp) ++n;
    }
    return n;
}
static void ger_set_b_flag(void* lss, bool block, int32_t comp_uid, int b_in_3liga) {
    if (!is_plausible_ptr(lss)) return;
    uint16_t* f = reinterpret_cast<uint16_t*>(reinterpret_cast<uint8_t*>(lss) + 0x0C);
    uint16_t before = *f;
    *f = block ? static_cast<uint16_t>(before | LSS_FLAG_NO_B_PROMOTION) : static_cast<uint16_t>(before & ~LSS_FLAG_NO_B_PROMOTION);
    static int logged = 0;
    if (++logged <= 24)
        log_newgame_diag("GER_PYRAMID B teams: comp=%d promotion of B teams %s (flags %04X -> %04X, B teams in 3. Liga=%d)",
                         comp_uid, block ? "BLOCKED" : "allowed", before, *f, b_in_3liga);
}

// ---- Stage Settings Hooks (BL, 2.BL, 3.Liga, Regionalliga x5, Oberliga x14, Verbandsliga x35) --
using GerStageSettingsFn = void* (__thiscall*)(void* comp, uint32_t a1, void* a2);
static GerStageSettingsFn g_orig_ger_first_lss  = nullptr;
static GerStageSettingsFn g_orig_ger_second_lss = nullptr;
static GerStageSettingsFn g_orig_ger_rldiv_lss  = nullptr;

static void* __fastcall hook_ger_first_lss(void* comp, void*, uint32_t a1, void* a2) {
    if (!g_ger_playoffs_active) return g_orig_ger_first_lss(comp, a1, a2);
    if ((a1 & 0xFFu) == 1u)
        return ger_build_playoff_stage1_settings(comp, a2, GER_BL, GER_2BL, 21, 23);
    int prev = g_ger_ctx; int32_t prev_uid = g_ger_ctx_uid;
    g_ger_ctx = GER_CTX_FIRST; g_ger_ctx_uid = GER_BL;
    void* r = g_orig_ger_first_lss(comp, a1, a2);
    g_ger_ctx = prev; g_ger_ctx_uid = prev_uid;
    if ((a1 & 0xFFu) == 0u && is_plausible_ptr(r)) {
        uint8_t* l = reinterpret_cast<uint8_t*>(r);
        l[0x13] = 1; l[0x14] = 2;
        ger_add_playoff_zone_rule(r, 3u, GER_PO_STATUS_RELEG);
    }
    return r;
}

static void* __fastcall hook_ger_second_lss(void* comp, void*, uint32_t a1, void* a2) {
    if (!g_ger_active) return g_orig_ger_second_lss(comp, a1, a2);
    int32_t uid = call_get_uid(comp);
    if ((a1 & 0xFFu) == 1u) {
        if (g_ger_playoffs_active && uid == GER_2BL)
            return ger_build_playoff_stage1_settings(comp, a2, GER_2BL, GER_3LIGA, 22, 24);
        return nullptr;
    }
    if (uid == GER_3LIGA && a2) {
        int16_t* cnt = reinterpret_cast<int16_t*>(a2);
        if (*cnt == -1 || *cnt == 18) *cnt = 20;
    }
    int prev = g_ger_ctx; int32_t prev_uid = g_ger_ctx_uid;
    g_ger_ctx = (uid == GER_3LIGA) ? GER_CTX_3LIGA : GER_CTX_SECOND; g_ger_ctx_uid = uid;
    void* r = g_orig_ger_second_lss(comp, a1, a2);
    g_ger_ctx = prev; g_ger_ctx_uid = prev_uid;
    if (uid == GER_3LIGA) ger_set_b_flag(r, true, uid, -1);
    if (is_plausible_ptr(r)) {
        uint8_t* l = reinterpret_cast<uint8_t*>(r);
        if (uid == GER_2BL) {
            if (g_ger_playoffs_active) {
                l[0x11] = 2; l[0x12] = 1; l[0x13] = 1; l[0x14] = 2;
                ger_add_playoff_zone_rule(r, 2u, GER_PO_STATUS_PROMO);
                ger_add_playoff_zone_rule(r, 3u, GER_PO_STATUS_RELEG);
            } else {
                l[0x14] = 3;
            }
        } else if (uid == GER_3LIGA && g_ger_playoffs_active) {
            l[0x11] = 2; l[0x12] = 1; l[0x13] = 0; l[0x14] = 4;
            ger_add_playoff_zone_rule(r, 2u, GER_PO_STATUS_PROMO);
        }
    }
    return r;
}

static void* __fastcall hook_ger_rldiv_lss(void* comp, void*, uint32_t a1, void* a2) {
    if (!g_ger_active) return g_orig_ger_rldiv_lss(comp, a1, a2);
    int32_t uid = call_get_uid(comp);
    int my_idx = ger_rl_index(uid);
    int rl_releg = 0;
    int8_t rl_s80 = 0;
    const bool ol_active = ger_ol_is_active();
    int req_n = 18;
    if (is_plausible_ptr(a2)) {
        int16_t req = *reinterpret_cast<int16_t*>(a2);
        if (req >= 10 && req <= 26) req_n = req;
    } else if (my_idx >= 0) {
        int n = srb_count_teams_in(comp);
        if (n >= 10 && n <= 26) req_n = n;
    }
    if (ol_active && my_idx >= 0) {
        int cur_n[GER_RL_COUNT];
        for (int k = 0; k < GER_RL_COUNT; ++k) {
            void* rc = ger_comp_by_uid(kGerRlUids[k]);
            int n = rc ? srb_count_teams_in(rc) : 18;
            cur_n[k] = (n >= 10 && n <= 26) ? n : 18;
        }
        cur_n[my_idx] = req_n;
        int releg_tbl[GER_RL_COUNT];
        ger_compute_rl_releg_table(cur_n, releg_tbl);
        rl_releg = releg_tbl[my_idx];
        rl_s80   = 0;
    } else if (my_idx >= 0) {
        // Inactive Oberliga mode: exact self-correcting snap-back to 18 teams per RL group
        // (replaces broken vanilla 0x00BEE160 which only recognized RL Nord 0x1A and RL SW 0x1B!).
        ger_ol_releg_and_delta(req_n, 18, &rl_releg, &rl_s80);
    }
    if (my_idx >= 0) {
        g_ger_rl_releg[my_idx]        = static_cast<uint8_t>(rl_releg > 0 ? rl_releg : 2);
        g_ger_rl_slot80_delta[my_idx] = rl_s80;
    }
    int prev = g_ger_ctx; int32_t prev_uid = g_ger_ctx_uid; int prev_rl_r = g_ger_ctx_rl_releg;
    g_ger_ctx = GER_CTX_RLDIV; g_ger_ctx_uid = uid; g_ger_ctx_rl_releg = rl_releg;
    void* r = g_orig_ger_rldiv_lss(comp, a1, a2);
    g_ger_ctx = prev; g_ger_ctx_uid = prev_uid; g_ger_ctx_rl_releg = prev_rl_r;
    int nb = ger_count_b_teams_in(GER_3LIGA);
    ger_set_b_flag(r, nb >= 4, uid, nb);
    if (is_plausible_ptr(r)) {
        uint8_t* l = reinterpret_cast<uint8_t*>(r);
        l[0x11] = static_cast<uint8_t>(ger_rl_promotion_places(uid));
        if (rl_releg > 0) {
            l[0x14] = static_cast<uint8_t>(rl_releg);
            reinterpret_cast<uint8_t*>(comp)[0x1A4] = static_cast<uint8_t>(rl_releg);
        }
    }
    return r;
}

using GerRelegCountFn = uint8_t (__thiscall*)(void* comp);
static GerRelegCountFn g_orig_ger_rldiv_count = nullptr;
static uint8_t __fastcall hook_ger_rldiv_count(void* comp, void*) {
    if (!g_ger_active) return g_orig_ger_rldiv_count(comp);
    if (ger_ol_is_active()) return 0;
    // Never call broken vanilla 0x00BEE160 when 5-group modern Regionalliga is active!
    int idx = is_plausible_ptr(comp) ? ger_rl_index(call_get_uid(comp)) : -1;
    return (idx >= 0) ? static_cast<uint8_t>(g_ger_rl_slot80_delta[idx]) : 0u;
}

// ---- GER_LOWER_DIV (shared by Oberliga x14 AND Verbandsliga x35) vtable slots 69, 71, 80
//      + GER_RL_PARENT & GER_LOWER_PARENT vtable slots 86, 150, 152, 153 ----
static uintptr_t g_ger_rlpar_s152_orig  = 0;
static uintptr_t g_ger_rlpar_s153_orig  = 0;
static uintptr_t g_ger_oldiv_s69_orig   = 0;
static uintptr_t g_ger_oldiv_s71_orig   = 0;
static uintptr_t g_ger_oldiv_s80_orig   = 0;
static uintptr_t g_ger_olpar_s86_orig   = 0;
static uintptr_t g_ger_olpar_s150_orig  = 0;
static uintptr_t g_ger_olpar_s152_orig  = 0;
static uintptr_t g_ger_olpar_s153_orig  = 0;
static uint32_t  g_ger_d5_stages_setup  = 0;
static uint32_t  g_ger_d6_stages_setup  = 0;

// ============================================================================
// Block 4 (v0.9.9): Germany Lower-League Conservation, Geo Boxes & Slot 152/153 Fix
//   Fixes 3-4 club shrinkage in D4 Regionalliga, D5 Oberliga & D6 Verbandsliga:
//   1. Slot 153 on BOTH GER_RL_PARENT (0x0114CB2C) and GER_OL_PARENT/D6_POOL (0x0114CDF4)
//      MUST return 0 (0x0084E950) so 0x00C4D360 runs FM 2006's balanced regional exact-quota
//      solver 0x00C4CA10 instead of uncapped regional dump 0x00C4C640!
//   2. Slot 152 hook refreshes authentic German geographic boxes [+0x194..+0x1A0], detects
//      any pool deficit (e.g. damaged save or B-team forced drop) and backfills exact deficit
//      from the lower pool, synchronizes child lss[0x0B] quotas, and evenly assigns inactive parents!
//   3. Tracks group relegations in static arrays (eliminating OOB c[0x1A4] read on GER_LOWER_DIV!).
// ============================================================================
struct GerGeoBox { float min_lat, max_lat, min_lon, max_lon; };
static const GerGeoBox kGerRlGeoBoxes[GER_RL_COUNT] = {
    { 52.0f, 55.0f,  6.7f, 11.4f }, // 0: RL Nord (SH, HH, HB, NI)
    { 50.2f, 54.6f, 10.6f, 15.0f }, // 1: RL Nordost (MV, BB, BE, ST, TH, SN)
    { 50.3f, 52.5f,  5.9f,  9.5f }, // 2: RL West (NRW)
    { 47.5f, 51.6f,  6.1f, 10.5f }, // 3: RL Suedwest (HE, RP, SL, BW)
    { 47.3f, 50.6f,  9.0f, 13.8f }, // 4: RL Bayern (BY)
};
static const GerGeoBox kGerOlGeoBoxes[GER_OL_COUNT] = {
    { 49.0f, 50.6f,  9.0f, 13.0f }, // 0:  Bayernliga Nord
    { 47.5f, 49.8f,  7.5f, 10.5f }, // 1:  Oberliga Baden-Wuerttemberg
    { 49.4f, 51.6f,  7.8f, 10.2f }, // 2:  Hessenliga
    { 49.1f, 50.9f,  6.1f,  8.5f }, // 3:  Oberliga Rheinland-Pfalz/Saar
    { 50.7f, 52.5f,  7.0f,  9.5f }, // 4:  Oberliga Westfalen
    { 51.0f, 51.9f,  5.9f,  7.3f }, // 5:  Oberliga Niederrhein
    { 50.2f, 52.3f, 10.6f, 15.0f }, // 6:  NOFV-Oberliga Sued
    { 51.8f, 54.6f, 11.0f, 14.8f }, // 7:  NOFV-Oberliga Nord
    { 53.3f, 53.8f,  9.6f, 10.4f }, // 8:  Oberliga Hamburg
    { 51.3f, 53.9f,  6.7f, 11.4f }, // 9:  Oberliga Niedersachsen
    { 52.9f, 53.6f,  8.4f,  9.0f }, // 10: Bremen-Liga
    { 53.4f, 55.0f,  8.3f, 11.4f }, // 11: Oberliga Schleswig-Holstein
    { 50.3f, 51.2f,  6.0f,  7.8f }, // 12: Mittelrheinliga
    { 47.3f, 49.1f,  9.5f, 13.8f }, // 13: Bayernliga Sued
};
static inline bool ger_is_regional_div_vtable_pure(uint32_t vt) {
    // Only active 0x1A4-byte regional/lower division subclasses own geo-box floats at +0x194..+0x1A0.
    // Inactive base COMP objects (0x010E19A4) are 0x80 bytes in DB_POOL(0x80) — writing +0x194 overflows
    // +3 slots forward into unrelated COMP objects (e.g. writing 6.7f into COMP[i+3]::latest_hist)!
    return vt == 0x0114C874u /* GER_REGIONAL_DIVISION */ ||
           vt == 0x0114C5BCu /* GER_LOWER_DIVISIONS */;
}
static void ger_apply_child_geo_box(uint8_t* child, const GerGeoBox& box) {
    if (!is_plausible_ptr(child)) return;
    uint32_t vt = *reinterpret_cast<const uint32_t*>(child);
    if (!ger_is_regional_div_vtable_pure(vt)) return;
    *reinterpret_cast<float*>(child + 0x194) = box.min_lat;
    *reinterpret_cast<float*>(child + 0x198) = box.max_lat;
    *reinterpret_cast<float*>(child + 0x19C) = box.min_lon;
    *reinterpret_cast<float*>(child + 0x1A0) = box.max_lon;
}
static inline GerGeoBox ger_geo_box_for_d6_idx(int d6_idx) {
    if (d6_idx < 0 || d6_idx >= GER_D6_COUNT) return { 47.3f, 55.0f, 5.9f, 15.0f };
    int ol_i = ger_ol_index(kGerD6_35[d6_idx].ol_uid);
    return (ol_i >= 0) ? kGerOlGeoBoxes[ol_i] : GerGeoBox{ 47.3f, 55.0f, 5.9f, 15.0f };
}

// Pure exact-quota balancer across nk groups with heterogeneous targets (e.g. OL 16..20, VL 15..20):
// Guarantees SUM(out_quotas[0..nk-1]) == total_pool with minimum deviation from targets[k]!
static inline void ger_rebalance_quotas_pure(int total_pool, const int* targets, int nk, int* out_quotas) {
    if (!targets || !out_quotas || nk <= 0) return;
    int sum = 0;
    for (int k = 0; k < nk; ++k) {
        out_quotas[k] = targets[k];
        sum += out_quotas[k];
    }
    int guard = 0;
    while (sum < total_pool && ++guard < 256) {
        int best = 0;
        for (int k = 1; k < nk; ++k) {
            if ((out_quotas[k] - targets[k]) < (out_quotas[best] - targets[best]) ||
                ((out_quotas[k] - targets[k]) == (out_quotas[best] - targets[best]) && out_quotas[k] < out_quotas[best])) {
                best = k;
            }
        }
        ++out_quotas[best];
        ++sum;
    }
    guard = 0;
    while (sum > total_pool && ++guard < 256) {
        int best = -1;
        for (int k = 0; k < nk; ++k) {
            if (out_quotas[k] <= 8) continue;
            if (best < 0 || (out_quotas[k] - targets[k]) > (out_quotas[best] - targets[best]) ||
                ((out_quotas[k] - targets[k]) == (out_quotas[best] - targets[best]) && out_quotas[k] > out_quotas[best])) {
                best = k;
            }
        }
        if (best < 0) break;
        --out_quotas[best];
        --sum;
    }
}

// Pure inactive-parent balanced child picker (prefers regional match when within +1 of minimum deficit)
static inline int ger_inactive_child_pick_pure(const int* child_cnt, const int* targets, int nk, int pref_k) {
    if (!child_cnt || !targets || nk <= 0) return -1;
    int min_def = 999999, best = 0;
    for (int k = 0; k < nk; ++k) {
        int d = child_cnt[k] - targets[k];
        if (d < min_def || (d == min_def && child_cnt[k] < child_cnt[best])) {
            min_def = d;
            best = k;
        }
    }
    if (pref_k >= 0 && pref_k < nk && (child_cnt[pref_k] - targets[pref_k]) <= min_def + 1) {
        return pref_k;
    }
    return best;
}

static inline uint8_t ger_get_group_releg(int32_t uid) {
    int i = ger_rl_index(uid); if (i >= 0) return g_ger_rl_releg[i];
    i = ger_ol_index(uid);     if (i >= 0) return g_ger_ol_releg[i];
    i = ger_d6_index(uid);     if (i >= 0) return g_ger_d6_releg[i];
    return 2u;
}

// Pure 10-season multi-tier Germany pyramid conservation simulator (unit-tested in fm2006_test_v099_germany_pyramid_stability!):
// Verifies D1(18) + D2(18) + D3(20) + D4 RL(5x18=90) + D5 OL(14=245) + D6 VL(35=594) + D7 Pool
// across regional skew, B-team forced drops, B-team promotion blocks, AND -4-club damaged-save self-heal!
struct GerPyramidSimResult {
    int seasons_run;
    int min_rl_group;
    int max_rl_group;
    int min_ol_total;
    int min_d6_total;
    int total_lost_clubs;
    int damaged_healed;
};

static inline GerPyramidSimResult ger_simulate_multi_season_conservation_pure(int seasons, bool inject_damaged_save) {
    GerPyramidSimResult res{};
    int rl[GER_RL_COUNT] = { 18, 18, 18, 18, 18 };
    int ol[GER_OL_COUNT];
    int ol_tgt[GER_OL_COUNT];
    int ol_sum_tgt = 0;
    for (int i = 0; i < GER_OL_COUNT; ++i) { ol[i] = kGerOl14[i].target_size; ol_tgt[i] = kGerOl14[i].target_size; ol_sum_tgt += ol_tgt[i]; }
    int d6[GER_D6_COUNT];
    int d6_tgt[GER_D6_COUNT];
    int d6_sum_tgt = 0;
    for (int i = 0; i < GER_D6_COUNT; ++i) { d6[i] = kGerD6_35[i].target_size; d6_tgt[i] = kGerD6_35[i].target_size; d6_sum_tgt += d6_tgt[i]; }
    int d7_pool = 204;
    const int rl_tgt[GER_RL_COUNT] = { 18, 18, 18, 18, 18 };

    if (inject_damaged_save) {
        // Simulate pre-v0.9.9 save that lost 4 clubs across RL/OL/D6!
        rl[2] -= 2; rl[4] -= 2;
        ol[0] -= 2; ol[5] -= 2;
        d6[10] -= 2; d6[20] -= 2;
    }

    res.min_rl_group = 999; res.max_rl_group = 0;
    res.min_ol_total = 9999; res.min_d6_total = 9999;

    for (int s = 0; s < seasons; ++s) {
        // 1. Pre-season slot152 self-heal (mirrors live ger_par_slot152_inner exact deficit backfill + balanced 0x00C4CA10!)
        auto heal_tier = [&](int* cur, const int* tgt, int nk, int target_sum, int& lower_src) {
            int tot = 0;
            for (int k = 0; k < nk; ++k) tot += cur[k];
            if (tot < target_sum) {
                int def = target_sum - tot;
                if (def > lower_src) def = lower_src;
                lower_src -= def;
                tot += def;
                res.damaged_healed += def;
            }
            int q[64] = {};
            ger_rebalance_quotas_pure(tot, tgt, nk, q);
            for (int k = 0; k < nk; ++k) cur[k] = q[k];
        };
        // Bottom-up heal if damaged: D6 from D7, D5 from D6 (compensated by D7), D4 from D5 (compensated downward)
        int d6_tot0 = 0; for (int i = 0; i < GER_D6_COUNT; ++i) d6_tot0 += d6[i];
        int ol_tot0 = 0; for (int i = 0; i < GER_OL_COUNT; ++i) ol_tot0 += ol[i];
        int rl_tot0 = 0; for (int i = 0; i < GER_RL_COUNT; ++i) rl_tot0 += rl[i];
        if (rl_tot0 < 90) { int d = 90 - rl_tot0; d7_pool -= d; res.damaged_healed += d; rl_tot0 = 90; }
        if (ol_tot0 < ol_sum_tgt) { int d = ol_sum_tgt - ol_tot0; d7_pool -= d; res.damaged_healed += d; ol_tot0 = ol_sum_tgt; }
        if (d6_tot0 < d6_sum_tgt) { int d = d6_sum_tgt - d6_tot0; d7_pool -= d; res.damaged_healed += d; d6_tot0 = d6_sum_tgt; }
        ger_rebalance_quotas_pure(rl_tot0, rl_tgt, GER_RL_COUNT, rl);
        ger_rebalance_quotas_pure(ol_tot0, ol_tgt, GER_OL_COUNT, ol);
        ger_rebalance_quotas_pure(d6_tot0, d6_tgt, GER_D6_COUNT, d6);

        // 2. End-of-season promotions & relegations (with adversarial regional skew + B-team forced drops!)
        // 3. Liga <-> RL: 4 down (all skewed to RL Bayern / RL West!), 4 up (1 each from 4 rotating RLs)
        int rl_rel[GER_RL_COUNT] = {};
        ger_compute_rl_releg_table(rl, rl_rel);
        int rl_rel_sum = 0;
        for (int k = 0; k < GER_RL_COUNT; ++k) rl_rel_sum += rl_rel[k];
        // D4 pool after 3.Liga swap (-4 up + 4 down) and OL swap (-rl_rel_sum down + 14 OL champions up):
        int next_rl_pool = 0;
        for (int k = 0; k < GER_RL_COUNT; ++k) next_rl_pool += rl[k];
        next_rl_pool = next_rl_pool - 4 + 4 - rl_rel_sum + GER_OL_COUNT;

        // D5 Oberliga: exact 35==35 parity with D6 Verbandsliga!
        int ol_rel[GER_OL_COUNT] = {};
        ger_compute_ol_releg_table(ol, ol_rel);
        int ol_rel_sum = 0;
        for (int i = 0; i < GER_OL_COUNT; ++i) ol_rel_sum += ol_rel[i];
        int next_ol_pool = 0;
        for (int i = 0; i < GER_OL_COUNT; ++i) next_ol_pool += ol[i];
        next_ol_pool = next_ol_pool - GER_OL_COUNT + rl_rel_sum - ol_rel_sum + GER_D6_COUNT;

        // D6 Verbandsliga <-> D7 Pool: each of 35 groups relegates r_i to D7 and receives (r_i + s80_i == 2) from D7!
        int d6_rel_sum = 0, d6_up_from_d7 = 0;
        for (int i = 0; i < GER_D6_COUNT; ++i) {
            int r = 2; int8_t s80 = 0;
            ger_ol_releg_and_delta(d6[i], d6_tgt[i], &r, &s80);
            d6_rel_sum += r;
            d6_up_from_d7 += (r + static_cast<int>(s80)); // exact 2 per group = 70
        }
        int next_d6_pool = 0;
        for (int i = 0; i < GER_D6_COUNT; ++i) next_d6_pool += d6[i];
        next_d6_pool = next_d6_pool - GER_D6_COUNT + ol_rel_sum - d6_rel_sum + d6_up_from_d7;
        d7_pool = d7_pool + d6_rel_sum - d6_up_from_d7;

        // 3. Balanced regionalizer 0x00C4CA10 (via slot153 == 0!) distributes exact pools across all groups!
        ger_rebalance_quotas_pure(next_rl_pool, rl_tgt, GER_RL_COUNT, rl);
        ger_rebalance_quotas_pure(next_ol_pool, ol_tgt, GER_OL_COUNT, ol);
        ger_rebalance_quotas_pure(next_d6_pool, d6_tgt, GER_D6_COUNT, d6);

        int cur_rl_tot = 0, cur_ol_tot = 0, cur_d6_tot = 0;
        for (int k = 0; k < GER_RL_COUNT; ++k) {
            cur_rl_tot += rl[k];
            if (rl[k] < res.min_rl_group) res.min_rl_group = rl[k];
            if (rl[k] > res.max_rl_group) res.max_rl_group = rl[k];
        }
        for (int i = 0; i < GER_OL_COUNT; ++i) cur_ol_tot += ol[i];
        for (int i = 0; i < GER_D6_COUNT; ++i) cur_d6_tot += d6[i];
        if (cur_ol_tot < res.min_ol_total) res.min_ol_total = cur_ol_tot;
        if (cur_d6_tot < res.min_d6_total) res.min_d6_total = cur_d6_tot;
        if (cur_rl_tot != 90) res.total_lost_clubs += (90 - cur_rl_tot);
        if (cur_ol_tot != ol_sum_tgt) res.total_lost_clubs += (ol_sum_tgt - cur_ol_tot);
        if (cur_d6_tot != d6_sum_tgt) res.total_lost_clubs += (d6_sum_tgt - cur_d6_tot);
        ++res.seasons_run;
    }
    return res;
}

// Pure decision helper (unit-tested in fm2006_test_v38_modules):
// Returns 1 for Oberliga D5, 2 for Verbandsliga D6, 0 otherwise (strictly gated on comp_active so
// selecting Germany only down to D1-D4 NEVER creates stages for inactive D5/D6 tiers!).
static int ger_should_setup_stage(bool d5_enabled, bool d6_enabled, int32_t uid, bool comp_active) {
    if (!d5_enabled || !comp_active) return 0;
    if (ger_ol_index(uid) >= 0) return 1;
    if (d6_enabled && ger_d6_index(uid) >= 0) return 2;
    return 0;
}

// v38: GER_LOWER_DIV slot 69 (setup_stages) — was 0x007560A0 (ret 4 NO-OP!) in vanilla FM 2006!
// Calls native GER_SECOND::setup_stages (0x00BEE230: set_num_stages(1) + build Stage 0 LEAGUE_STAGE + fixtures).
static void __fastcall hook_ger_ol_setup_stages(void* comp, void*, uint32_t a1) {
    if (!g_ger_d5_active || !is_plausible_ptr(comp)) return;
    int32_t uid = call_get_uid(comp);
    int tier = ger_should_setup_stage(g_ger_d5_active, g_ger_d6_active, uid, ger_comp_is_active(comp));
    if (tier == 0) return;
    reinterpret_cast<void (__thiscall*)(void*, uint32_t)>(0x00BEE230u)(comp, a1);
    if (tier == 1) ++g_ger_d5_stages_setup;
    else if (tier == 2) ++g_ger_d6_stages_setup;
    if ((tier == 1 && (g_ger_d5_stages_setup == 1 || g_ger_d5_stages_setup == 14)) ||
        (tier == 2 && (g_ger_d6_stages_setup == 1 || g_ger_d6_stages_setup == 35))) {
        log_newgame_diag("GER_PYRAMID setup_stages (v38 slot 69): tier=D%d uid=%d (total D5=%u D6=%u)",
                         tier == 1 ? 5 : 6, uid, g_ger_d5_stages_setup, g_ger_d6_stages_setup);
    }
}

// v38: GER_LOWER_PARENT slot 150 (check_children_finished -> 0x00C021C0 -> 0x00C4C520 when active)
static uint8_t __fastcall hook_ger_olpar_slot150(void* parent, void*, uint32_t a1) {
    if (g_ger_d5_active && is_plausible_ptr(parent) && ger_comp_is_active(parent)) {
        return reinterpret_cast<uint8_t (__thiscall*)(void*, uint32_t)>(0x00C021C0u)(parent, a1);
    }
    return 0;
}

// v0.9.9: Unified COMP_PARENT slot 152 (assign_teams_to_children) for GER_RL_PARENT (146957),
// GER_OL_PARENT (8700660), and GER_D6_POOL (1970000039):
//   - Refreshes authentic German geo boxes on children so 0x00C4CA10 groups teams geographically.
//   - Active parent: detects any pool deficit (damaged save / B-team forced drop), pulls exact
//     deficit highest-rep eligible clubs from lower pool, syncs every child's Stage 0 lss[0x0B]
//     quotas so sum == total_pool, then runs native balanced 0x00C4D360 (slot 153 == 0 -> 0x00C4CA10!).
//   - Inactive parent: evenly assigns arriving teams across children via ger_inactive_child_pick_pure!
static int ger_pull_deficit_from_lower_pool(void* dst_parent, int32_t puid, int deficit) {
    if (deficit <= 0 || !is_plausible_ptr(dst_parent)) return 0;
    DbTable* team_db = *reinterpret_cast<DbTable**>(VA_TEAM_DB_PTR);
    if (!is_plausible_ptr(team_db) || !is_plausible_ptr(team_db->arr)) return 0;
    StepArray* tarr = team_db->arr;
    int32_t tcnt = tarr->count;
    if (tcnt <= 0 || tcnt > 500000 || !is_plausible_ptr(tarr->data)) return 0;

    // Select lower-tier source pool(s) strictly below puid (never pull from active higher leagues!)
    void* src_pool = nullptr;
    if (puid == GER_D6_POOL)        src_pool = ger_comp_by_uid(GER_D7_POOL);
    else if (puid == GER_OL_PARENT) src_pool = ger_comp_by_uid(ger_d6_is_active() ? GER_D7_POOL : GER_D6_POOL);
    else if (puid == GER_RL_PARENT) src_pool = ger_comp_by_uid(ger_ol_is_active() ? GER_D7_POOL : GER_OL_PARENT);
    if (!is_plausible_ptr(src_pool)) return 0;

    struct Cand { uint8_t* t; int16_t rep; };
    static Cand cands[256];
    int nc = 0;
    for (int32_t i = 0; i < tcnt && nc < 256; ++i) {
        uint8_t* t = reinterpret_cast<uint8_t*>(get_array_elem(tarr, i));
        if (!is_plausible_ptr(t) || t[0x40] != 0u || *reinterpret_cast<int32_t*>(t + 0x3C) != 0) continue;
        if (*reinterpret_cast<void**>(t + 0x54) != src_pool) continue;
        void* cl = *reinterpret_cast<void**>(t + 0x38);
        if (!is_plausible_ptr(cl)) continue;
        if ((reinterpret_cast<const uint8_t*>(cl)[0xEC] & 0x20u) != 0u) continue; // skip extinct
        cands[nc++] = { t, *reinterpret_cast<int16_t*>(t + 0x6C) };
    }
    // Sort descending by reputation so strongest lower-pool clubs fill deficit
    for (int a = 0; a < nc - 1; ++a) {
        for (int b = a + 1; b < nc; ++b) {
            if (cands[b].rep > cands[a].rep) { Cand tmp = cands[a]; cands[a] = cands[b]; cands[b] = tmp; }
        }
    }
    int moved = 0;
    for (int i = 0; i < nc && moved < deficit; ++i) {
        *reinterpret_cast<void**>(cands[i].t + 0x54) = dst_parent;
        ++moved;
    }
    return moved;
}

static void __cdecl ger_par_slot152_inner(void* raw) {
    uint8_t* parent = reinterpret_cast<uint8_t*>(raw);
    if (!is_plausible_ptr(parent)) return;
    if (*reinterpret_cast<const uint32_t*>(parent) == 0x010E19A4u) return; // Inactive 0x80B base COMP!
    int32_t puid = call_get_uid(parent);
    uint8_t** kids = *reinterpret_cast<uint8_t***>(parent + 0x194);
    int nk = static_cast<int>(parent[0x198]);
    if (!is_plausible_ptr(kids) || nk <= 0 || nk > 64) {
        reinterpret_cast<void (__thiscall*)(void*)>(0x00C4D360u)(parent);
        return;
    }

    int targets[64] = {};
    int target_sum = 0;
    for (int k = 0; k < nk; ++k) {
        int32_t cuid = is_plausible_ptr(kids[k]) ? call_get_uid(kids[k]) : -1;
        int tgt = 18;
        if (puid == GER_RL_PARENT) {
            int ri = ger_rl_index(cuid);
            if (ri >= 0 && is_plausible_ptr(kids[k])) ger_apply_child_geo_box(kids[k], kGerRlGeoBoxes[ri]);
            tgt = 18;
        } else if (puid == GER_OL_PARENT) {
            int oi = ger_ol_index(cuid);
            if (oi >= 0) {
                tgt = kGerOl14[oi].target_size;
                if (is_plausible_ptr(kids[k])) ger_apply_child_geo_box(kids[k], kGerOlGeoBoxes[oi]);
            }
        } else if (puid == GER_D6_POOL) {
            int di = ger_d6_index(cuid);
            if (di >= 0) {
                tgt = kGerD6_35[di].target_size;
                if (is_plausible_ptr(kids[k])) ger_apply_child_geo_box(kids[k], ger_geo_box_for_d6_idx(di));
            }
        }
        targets[k] = tgt;
        target_sum += tgt;
    }

    if (ger_comp_is_active(parent)) {
        int total_pool = srb_count_teams_in(parent);
        int sum_lss = 0;
        uint8_t* child_lss[64] = {};
        for (int k = 0; k < nk; ++k) {
            if (!is_plausible_ptr(kids[k])) continue;
            total_pool += srb_count_teams_in(kids[k]);
            void* s0 = reinterpret_cast<void* (__thiscall*)(void*, int32_t, int32_t, int32_t)>(0x00AC7320u)(kids[k], 0, -1, 0);
            if (is_plausible_ptr(s0)) {
                uint8_t* lss = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(s0) + 0x24);
                if (is_plausible_ptr(lss)) {
                    child_lss[k] = lss;
                    sum_lss += static_cast<int>(static_cast<int8_t>(lss[0x0B]));
                }
            }
        }
        if (total_pool < target_sum) {
            int pulled = ger_pull_deficit_from_lower_pool(parent, puid, target_sum - total_pool);
            if (pulled > 0) {
                total_pool += pulled;
                log_newgame_diag("GER_PYRAMID slot152 deficit backfill: parent=%d pulled=+%d from lower pool (pool now %d / target %d)",
                                 puid, pulled, total_pool, target_sum);
            }
        }
        if (total_pool >= nk * 8 && sum_lss != total_pool) {
            int quotas[64] = {};
            ger_rebalance_quotas_pure(total_pool, targets, nk, quotas);
            for (int k = 0; k < nk; ++k) {
                if (child_lss[k]) child_lss[k][0x0B] = static_cast<uint8_t>(quotas[k]);
            }
            log_newgame_diag("GER_PYRAMID slot152 self-heal: parent=%d pool=%d (was sum_lss=%d, target=%d) -> rebalanced across %d groups",
                             puid, total_pool, sum_lss, target_sum, nk);
        }
        reinterpret_cast<void (__thiscall*)(void*)>(0x00C4D360u)(parent);
        return;
    }

    // Inactive parent: evenly assign arriving teams into children (preventing drift/starvation in unloaded D5/D6!)
    DbTable* team_db = *reinterpret_cast<DbTable**>(VA_TEAM_DB_PTR);
    if (!is_plausible_ptr(team_db) || !is_plausible_ptr(team_db->arr)) return;
    StepArray* tarr = team_db->arr;
    int32_t tcnt = tarr->count;
    if (tcnt <= 0 || tcnt > 500000 || !is_plausible_ptr(tarr->data)) return;

    int child_cnt[64] = {};
    int32_t kid_uid[64] = {};
    for (int k = 0; k < nk; ++k) {
        child_cnt[k] = is_plausible_ptr(kids[k]) ? srb_count_teams_in(kids[k]) : 999;
        kid_uid[k]   = is_plausible_ptr(kids[k]) ? call_get_uid(kids[k]) : -1;
    }
    int moved = 0;
    for (int32_t i = 0; i < tcnt; ++i) {
        uint8_t* t = reinterpret_cast<uint8_t*>(get_array_elem(tarr, i));
        if (!is_plausible_ptr(t) || t[0x40] != 0u) continue;
        if (*reinterpret_cast<void**>(t + 0x54) != parent) continue;
        int pref_k = -1;
        void* club = *reinterpret_cast<void**>(t + 0x38);
        if (is_plausible_ptr(club)) {
            void* rc = reinterpret_cast<void* (__thiscall*)(void*, void*)>(0x00AC8CB0u)(club, parent);
            if (is_plausible_ptr(rc)) {
                int32_t ru = call_get_uid(rc);
                for (int k = 0; k < nk; ++k) if (kid_uid[k] == ru) { pref_k = k; break; }
            }
        }
        int dst = ger_inactive_child_pick_pure(child_cnt, targets, nk, pref_k);
        if (dst >= 0 && dst < nk && is_plausible_ptr(kids[dst])) {
            *reinterpret_cast<void**>(t + 0x54) = kids[dst];
            ++child_cnt[dst];
            ++moved;
        }
    }
    if (moved > 0) {
        log_newgame_diag("GER_PYRAMID slot152 inactive-parent balanced assign: parent=%d moved=%d across %d groups",
                         puid, moved, nk);
    }
}

static void __fastcall hook_ger_par_slot152(void* parent, void*) {
    if (!g_ger_active) {
        int32_t uid = is_plausible_ptr(parent) ? call_get_uid(parent) : -1;
        uintptr_t orig = (uid == GER_RL_PARENT) ? g_ger_rlpar_s152_orig : g_ger_olpar_s152_orig;
        if (orig) reinterpret_cast<void (__thiscall*)(void*)>(orig)(parent);
        return;
    }
    if (is_plausible_ptr(parent)) run_guarded_call(&ger_par_slot152_inner, parent);
}

// Forward declaration for slot 86 sync
static uint8_t __fastcall hook_ger_reg_sort(void* parent, void*, void* list);

static void* __fastcall hook_ger_ol_lss(void* comp, void*, uint32_t a1, void* a2) {
    if (!g_ger_d5_active)
        return reinterpret_cast<GerStageSettingsFn>(g_ger_oldiv_s71_orig)(comp, a1, a2);
    if ((a1 & 0xFFu) != 0u) return nullptr;
    int32_t uid = is_plausible_ptr(comp) ? call_get_uid(comp) : -1;

    int ol_idx = ger_ol_index(uid);
    int d6_idx = (ol_idx < 0) ? ger_d6_index(uid) : -1;
    if (ol_idx < 0 && d6_idx < 0) return nullptr;

    int16_t target_n = (ol_idx >= 0) ? kGerOl14[ol_idx].target_size : kGerD6_35[d6_idx].target_size;
    int16_t* cnt = reinterpret_cast<int16_t*>(a2);
    if (is_plausible_ptr(cnt) && *cnt == -1) *cnt = target_n;
    int cur_n = (is_plausible_ptr(cnt) && *cnt > 0) ? *cnt : target_n;

    int releg = 2;
    int8_t s80 = 0;
    if (ol_idx >= 0) {
        if (ger_d6_is_active()) {
            // Exact 35==35 D5<->D6 parity!
            int cur_arr[GER_OL_COUNT];
            for (int i = 0; i < GER_OL_COUNT; ++i) {
                void* oc = ger_comp_by_uid(kGerOl14[i].uid);
                int n = oc ? srb_count_teams_in(oc) : kGerOl14[i].target_size;
                cur_arr[i] = (n >= 10 && n <= 26) ? n : kGerOl14[i].target_size;
            }
            cur_arr[ol_idx] = cur_n;
            int rel_tbl[GER_OL_COUNT];
            ger_compute_ol_releg_table(cur_arr, rel_tbl);
            releg = rel_tbl[ol_idx];
            s80 = 0;
        } else {
            ger_ol_releg_and_delta(cur_n, target_n, &releg, &s80);
        }
        g_ger_ol_slot80_delta[ol_idx] = s80;
        g_ger_ol_releg[ol_idx]        = static_cast<uint8_t>(releg);
    } else {
        ger_ol_releg_and_delta(cur_n, target_n, &releg, &s80);
        g_ger_d6_slot80_delta[d6_idx] = s80;
        g_ger_d6_releg[d6_idx]        = static_cast<uint8_t>(releg);
    }

    int prev = g_ger_ctx; int32_t prev_uid = g_ger_ctx_uid; int prev_ol_r = g_ger_ctx_ol_releg;
    g_ger_ctx = (ol_idx >= 0) ? GER_CTX_OLDIV : GER_CTX_D6DIV;
    g_ger_ctx_uid = uid;
    g_ger_ctx_ol_releg = releg;
    void* r = g_orig_ger_second_lss(comp, 0u, a2);
    g_ger_ctx = prev; g_ger_ctx_uid = prev_uid; g_ger_ctx_ol_releg = prev_ol_r;

    if (is_plausible_ptr(r)) {
        uint8_t* l = reinterpret_cast<uint8_t*>(r);
        l[0x0B] = static_cast<uint8_t>(cur_n);
        l[0x11] = 1; // champion promoted to parent tier above
        l[0x12] = 0;
        l[0x13] = 0;
        l[0x14] = static_cast<uint8_t>(releg);
        ger_set_b_flag(r, false, uid, -1); // B-teams allowed to promote in D5/D6
        static int logged = 0;
        if (++logged <= 25)
            log_newgame_diag("GER_PYRAMID %s %d Stage 0: teams=%d (target=%d) promo=1 releg=%d slot80=%d",
                             ol_idx >= 0 ? "Oberliga" : "Verbandsliga", uid, cur_n, target_n, releg, static_cast<int>(s80));
    }
    return r;
}

static uint8_t __fastcall hook_ger_ol_slot80(void* comp, void*) {
    if (!g_ger_d5_active || !is_plausible_ptr(comp)) return 0;
    int32_t uid = call_get_uid(comp);
    int ol_idx = ger_ol_index(uid);
    if (ol_idx >= 0) return ger_d6_is_active() ? 0 : static_cast<uint8_t>(g_ger_ol_slot80_delta[ol_idx]);
    int d6_idx = ger_d6_index(uid);
    if (d6_idx >= 0) return static_cast<uint8_t>(g_ger_d6_slot80_delta[d6_idx]);
    return 0;
}

static void ger_sync_vtable_hooks() {
    // Block 2: Always wire GER_LEAGUE_CUP (109135) year-gated DFL-Supercup / Ligapokal hooks!
    ger_patch_vt_slot(GER_LC_VT_SLOT69,     g_ger_lc_s69_orig,     reinterpret_cast<uintptr_t>(&hook_ger_lc_setup_stages));
    ger_patch_vt_slot(GER_LC_VT_SLOT71,     g_ger_lc_s71_orig,     reinterpret_cast<uintptr_t>(&hook_ger_lc_get_stage_settings));
    // Block 4: Regionalliga + Oberliga + Verbandsliga balanced exact-quota solver (slot 153 == 0x0084E950 -> 0x00C4CA10!)
    ger_patch_vt_slot(GER_RLPAR_VT_SLOT152, g_ger_rlpar_s152_orig,
                      g_ger_active ? reinterpret_cast<uintptr_t>(&hook_ger_par_slot152) : g_ger_rlpar_s152_orig);
    ger_patch_vt_slot(GER_RLPAR_VT_SLOT153, g_ger_rlpar_s153_orig,
                      g_ger_active ? 0x0084E950u : g_ger_rlpar_s153_orig);
    ger_patch_vt_slot(GER_OLDIV_VT_SLOT69,  g_ger_oldiv_s69_orig,
                      g_ger_d5_active ? reinterpret_cast<uintptr_t>(&hook_ger_ol_setup_stages) : g_ger_oldiv_s69_orig);
    ger_patch_vt_slot(GER_OLDIV_VT_SLOT71,  g_ger_oldiv_s71_orig,
                      g_ger_d5_active ? reinterpret_cast<uintptr_t>(&hook_ger_ol_lss) : g_ger_oldiv_s71_orig);
    ger_patch_vt_slot(GER_OLDIV_VT_SLOT80,  g_ger_oldiv_s80_orig,
                      g_ger_d5_active ? reinterpret_cast<uintptr_t>(&hook_ger_ol_slot80) : g_ger_oldiv_s80_orig);
    ger_patch_vt_slot(GER_OLPAR_VT_SLOT86,  g_ger_olpar_s86_orig,
                      g_ger_d5_active ? reinterpret_cast<uintptr_t>(&hook_ger_reg_sort) : g_ger_olpar_s86_orig);
    ger_patch_vt_slot(GER_OLPAR_VT_SLOT150, g_ger_olpar_s150_orig,
                      g_ger_d5_active ? reinterpret_cast<uintptr_t>(&hook_ger_olpar_slot150) : g_ger_olpar_s150_orig);
    ger_patch_vt_slot(GER_OLPAR_VT_SLOT152, g_ger_olpar_s152_orig,
                      g_ger_active ? reinterpret_cast<uintptr_t>(&hook_ger_par_slot152) : g_ger_olpar_s152_orig);
    // CRITICAL: NEVER set slot 153 to 1! Keep vanilla 0x0084E950 (return 0) so 0x00C4CA10 balances all OL/VL groups!
    ger_patch_vt_slot(GER_OLPAR_VT_SLOT153, g_ger_olpar_s153_orig, g_ger_olpar_s153_orig);
    ger_patch_vt_slot(GER_FIRST_VT_SLOT72,  g_ger_first_s72_orig,
                      g_ger_playoffs_active ? reinterpret_cast<uintptr_t>(&hook_ger_on_stage_finished) : g_ger_first_s72_orig);
    ger_patch_vt_slot(GER_SECOND_VT_SLOT72, g_ger_second_s72_orig,
                      g_ger_playoffs_active ? reinterpret_cast<uintptr_t>(&hook_ger_on_stage_finished) : g_ger_second_s72_orig);
}

// v38: Germany D4 (5) / D5 (14) / D6 (35) live stage & fixture summary for season_audit.log & crash_newgame.log
struct GerTierAudit {
    int total_groups;
    int active_comps;
    int with_stage0;
    int with_fixtures;
    int total_teams;
    int total_fixtures;
};
static void ger_inspect_tier_group(int32_t uid, GerTierAudit& out) {
    ++out.total_groups;
    void* comp = ger_comp_by_uid(uid);
    if (!is_plausible_ptr(comp)) return;
    const uintptr_t vt = *reinterpret_cast<const uintptr_t*>(comp);
    if (vt < 0x00E00000u || vt > 0x01380000u) return;
    // v56 FIX: never call 0x00AC7280 on an inactive plain COMP* (size ~0x90; lacks TINY_ARRAY at +0x90/+0x98).
    if (!ger_comp_is_active(comp)) return;
    ++out.active_comps;
    const uint8_t* cb = reinterpret_cast<const uint8_t*>(comp);
    const uintptr_t arr_vt = *reinterpret_cast<const uintptr_t*>(cb + 0x90);
    const int8_t stg_cnt = *reinterpret_cast<const int8_t*>(cb + 0x98);
    if (arr_vt < 0x00E00000u || arr_vt > 0x01380000u || stg_cnt <= 0 || stg_cnt > 32) return;
    auto get_stage_a = reinterpret_cast<void* (__thiscall*)(void*, int32_t, int32_t, int32_t)>(0x00AC7280u);
    void* stg = get_stage_a(comp, 0, -1, 0);
    if (!is_plausible_ptr(stg)) return;
    ++out.with_stage0;
    uint8_t* s = reinterpret_cast<uint8_t*>(stg);
    int teams = static_cast<int>(static_cast<int8_t>(s[0x20]));
    if (teams > 0 && teams <= 40) out.total_teams += teams;
    int mdays = static_cast<int>(static_cast<uint8_t>(s[0x14]));
    int est_fix = 0;
    uint8_t* lss = *reinterpret_cast<uint8_t**>(s + 0x24);
    if (mdays > 0 && teams >= 2) {
        est_fix = mdays * (teams / 2);
    } else if (is_plausible_ptr(lss) && teams >= 2) {
        int rounds = static_cast<int>(lss[0x0A]);
        if (rounds > 0 && rounds <= 4) est_fix = rounds * (teams * (teams - 1) / 2);
    }
    if (mdays > 0 || (est_fix > 0 && is_plausible_ptr(*reinterpret_cast<void**>(s + 0x1C)))) {
        ++out.with_fixtures;
        out.total_fixtures += est_fix;
    }
}
static void ger_collect_pyramid_audit(GerTierAudit& d4, GerTierAudit& d5, GerTierAudit& d6) {
    memset(&d4, 0, sizeof(d4)); memset(&d5, 0, sizeof(d5)); memset(&d6, 0, sizeof(d6));
    if (!g_ger_active) return;
    for (int i = 0; i < GER_RL_COUNT; ++i) ger_inspect_tier_group(kGerRlUids[i], d4);
    if (g_ger_d5_active) {
        for (int i = 0; i < GER_OL_COUNT; ++i) ger_inspect_tier_group(kGerOl14[i].uid, d5);
    }
    if (g_ger_d6_active) {
        for (int i = 0; i < GER_D6_COUNT; ++i) ger_inspect_tier_group(kGerD6_35[i].uid, d6);
    }
}
static bool              g_ger_bteam_promo_fix   = true;
static volatile uint32_t g_ger_bteam_wait_cleared = 0;

static void ger_format_pyramid_audit(char* audit_out, size_t audit_cap, char* diag_out, size_t diag_cap) {
    GerTierAudit gd4, gd5, gd6;
    ger_collect_pyramid_audit(gd4, gd5, gd6);
    if (audit_out && audit_cap) {
        snprintf(audit_out, audit_cap,
                 "[GER_PYRAMID_AUDIT]\r\n"
                 "  D4 Regionalliga (5): active=%d/%d | stage0=%d/%d | fixtures>0=%d/%d (teams=%d, matches~%d)\r\n"
                 "  D5 Oberliga    (14): active=%d/%d | stage0=%d/%d | fixtures>0=%d/%d (teams=%d, matches~%d)\r\n"
                 "  D6 Verbandsliga(35): active=%d/%d | stage0=%d/%d | fixtures>0=%d/%d (teams=%d, matches~%d)\r\n",
                 gd4.active_comps, gd4.total_groups, gd4.with_stage0, gd4.total_groups, gd4.with_fixtures, gd4.total_groups, gd4.total_teams, gd4.total_fixtures,
                 gd5.active_comps, gd5.total_groups, gd5.with_stage0, gd5.total_groups, gd5.with_fixtures, gd5.total_groups, gd5.total_teams, gd5.total_fixtures,
                 gd6.active_comps, gd6.total_groups, gd6.with_stage0, gd6.total_groups, gd6.with_fixtures, gd6.total_groups, gd6.total_teams, gd6.total_fixtures);
    }
    if (diag_out && diag_cap) {
        snprintf(diag_out, diag_cap,
                 "GER_PYRAMID_AUDIT: D4=%d/%d(fix=%d) D5=%d/%d(fix=%d) D6=%d/%d(fix=%d) [setup_calls D5=%u D6=%u bteam_wait_clr=%u]",
                 gd4.with_stage0, gd4.total_groups, gd4.with_fixtures,
                 gd5.with_stage0, gd5.total_groups, gd5.with_fixtures,
                 gd6.with_stage0, gd6.total_groups, gd6.with_fixtures,
                 g_ger_d5_stages_setup, g_ger_d6_stages_setup,
                 static_cast<unsigned>(g_ger_bteam_wait_cleared));
    }
}

static void ger_refresh_flags() {
    g_ger_active          = ger_detect_db();
    g_ger_d5_active       = ger_detect_d5_db();
    g_ger_d6_active       = ger_detect_d6_db();
    g_ger_playoffs_active = g_ger_active && (getenv("FM2006_NO_GER_PLAYOFFS") == nullptr);
    ger_sync_vtable_hooks();
}

static void __cdecl ger_heal_live_geo_boxes_inner(void* /*unused*/) {
    if (!g_ger_active) return;
    for (int i = 0; i < GER_RL_COUNT; ++i) {
        void* c = ger_comp_by_uid(kGerRlUids[i]);
        if (is_plausible_ptr(c)) ger_apply_child_geo_box(reinterpret_cast<uint8_t*>(c), kGerRlGeoBoxes[i]);
    }
    if (g_ger_d5_active) {
        for (int i = 0; i < GER_OL_COUNT; ++i) {
            void* c = ger_comp_by_uid(kGerOl14[i].uid);
            if (is_plausible_ptr(c)) ger_apply_child_geo_box(reinterpret_cast<uint8_t*>(c), kGerOlGeoBoxes[i]);
        }
    }
    if (g_ger_d6_active) {
        for (int i = 0; i < GER_D6_COUNT; ++i) {
            void* c = ger_comp_by_uid(kGerD6_35[i].uid);
            if (is_plausible_ptr(c)) ger_apply_child_geo_box(reinterpret_cast<uint8_t*>(c), ger_geo_box_for_d6_idx(i));
        }
    }
}

static void ger_on_save_load() {
    ger_refresh_flags();
    if (g_ger_active) {
        run_guarded_call(&ger_heal_live_geo_boxes_inner, nullptr);
    }
}

// v43: Pure testable predicates for deep-pyramid II (B-team) regional sorting & promotion wait flags.
//   Bug 1 (vanilla FM 2006 3-tier assumption in 0x00B0A160 / 0x00AC7C40 / 0x00AC7D90 / 0x00B192C0):
//     LEAGUE_STAGE::init_b_team_flags sets wait-bit 0x08 on ALL II teams with gap != 1, but FM 2006
//     only clears bit 0x08 when gap == 2. In a 6-tier Germany pyramid, any II team with gap >= 3
//     (e.g. BL parent -> RL/OL/VL II team, or 2.BL parent -> OL/VL II team) kept bit 0x08 stuck
//     until check_finished (0x00B192C0) converted it into CANNOT_BE_PROMOTED (bit 0x01)!
//   Bug 2 (ger_reg_sort_inner): previously skipped team_type != 0, leaving II teams (team_type == 1)
//     unsorted and overflowing RL Suedwest when II teams promoted from Oberliga / relegated from 3. Liga.

static inline bool ger_should_regional_sort_team(int32_t team_type, uint8_t is_national) {
    return (team_type == 0 || team_type == 1 || team_type == 2 || team_type == 3 || team_type == 9) &&
           (is_national == 0u);
}

static inline bool ger_bteam_should_clear_wait_flag(int32_t b_lvl, int32_t parent_lvl, uint16_t lss_flags) {
    if (lss_flags & 0x0010u) return false; // LSS_FLAG_NO_B_PROMOTION (e.g. 3. Liga -> 2. Bundesliga)
    if (b_lvl < 0 || parent_lvl < 0) return false;
    int32_t gap = b_lvl - parent_lvl;
    int32_t safe_gap = (lss_flags & 0x2000u) ? 4 : 3;
    return gap >= safe_gap;
}

using LsInitBFlagsFn    = void    (__thiscall*)(void* stage);
using LsCheckFinishedFn = uint8_t (__thiscall*)(void* stage, uint32_t a1);
using TeamGetParentFn   = void*   (__thiscall*)(void* team);
using CompGetLevelFn    = int8_t  (__thiscall*)(void* comp);

static LsInitBFlagsFn    g_orig_ls_init_b_flags    = nullptr;
static LsCheckFinishedFn g_orig_ls_check_finished  = nullptr;

static void __cdecl ger_clear_stuck_bteam_wait_inner(void* raw) {
    uint8_t* s = reinterpret_cast<uint8_t*>(raw);
    if (!is_plausible_ptr(s)) return;
    if (s[0x09] != 0u || *reinterpret_cast<const uint16_t*>(s + 0x38) != 0u) return;
    int n_rows = static_cast<int>(static_cast<int8_t>(s[0x20]));
    if (n_rows <= 0 || n_rows > 64) return;
    uint8_t* rows    = *reinterpret_cast<uint8_t* const*>(s + 0x1C);
    uint8_t* my_comp = *reinterpret_cast<uint8_t* const*>(s + 0x18);
    uint8_t* lss     = *reinterpret_cast<uint8_t* const*>(s + 0x24);
    if (!is_plausible_ptr(rows) || !is_plausible_ptr(my_comp) || !is_plausible_ptr(lss)) return;

    uint16_t lss_flags = *reinterpret_cast<const uint16_t*>(lss + 0x0C);
    if (lss_flags & 0x0010u) return; // B-team promotion banned for this division (e.g. 3. Liga)

    void* my_nat = *reinterpret_cast<void* const*>(my_comp + 0x58);
    if (!is_plausible_ptr(my_nat)) return;
    void** my_vt = *reinterpret_cast<void***>(my_comp);
    if (!is_plausible_ptr(my_vt)) return;
    int32_t my_lvl = static_cast<int32_t>(reinterpret_cast<CompGetLevelFn>(my_vt[0xF4 / 4])(my_comp));
    if (my_lvl < 3) return; // D1..D3 can never have gap >= 3

    for (int i = 0; i < n_rows; ++i) {
        uint8_t* row = rows + i * 0x4C;
        uint8_t  flg = row[0x42];
        if (!(flg & 0x08u) || (flg & 0x01u)) continue;
        void* team = *reinterpret_cast<void* const*>(row);
        if (!is_plausible_ptr(team)) continue;
        uint8_t* pteam = reinterpret_cast<uint8_t*>(reinterpret_cast<TeamGetParentFn>(0x00A1E0B0u)(team));
        if (!is_plausible_ptr(pteam)) continue;
        uint8_t* pcomp = *reinterpret_cast<uint8_t* const*>(pteam + 0x54);
        if (!is_plausible_ptr(pcomp)) continue;
        if (*reinterpret_cast<void* const*>(pcomp + 0x58) != my_nat) continue;
        void** pvt = *reinterpret_cast<void***>(pcomp);
        if (!is_plausible_ptr(pvt)) continue;
        int32_t parent_lvl = static_cast<int32_t>(reinterpret_cast<CompGetLevelFn>(pvt[0xF4 / 4])(pcomp));
        if (ger_bteam_should_clear_wait_flag(my_lvl, parent_lvl, lss_flags)) {
            row[0x42] = static_cast<uint8_t>(flg & 0xF7u);
            ++g_ger_bteam_wait_cleared;
        }
    }
}

static void __fastcall hook_ls_init_b_flags(void* stage, void* /*edx*/) {
    if (g_orig_ls_init_b_flags) g_orig_ls_init_b_flags(stage);
    if (is_plausible_ptr(stage)) {
        bteams_enforce_stage_promo_blocks(stage);
        if (g_ger_bteam_promo_fix && g_ger_active) {
            run_guarded_call(&ger_clear_stuck_bteam_wait_inner, stage);
        }
    }
}

static uint8_t __fastcall hook_ls_check_finished(void* stage, void* /*edx*/, uint32_t a1) {
    if (is_plausible_ptr(stage)) {
        const uint8_t* s = reinterpret_cast<const uint8_t*>(stage);
        if (s[0x09] == 0u && *reinterpret_cast<const uint16_t*>(s + 0x38) == 0u) {
            bteams_enforce_stage_promo_blocks(stage);
            if (g_ger_bteam_promo_fix && g_ger_active) {
                run_guarded_call(&ger_clear_stuck_bteam_wait_inner, stage);
            }
        }
    }
    return g_orig_ls_check_finished ? g_orig_ls_check_finished(stage, a1) : 0u;
}

// GER_REGIONAL: order the teams coming up from below so that each group gets its quota (up to 64 groups)
using GerRegSortFn = uint8_t (__thiscall*)(void* parent, void* list);
static GerRegSortFn g_orig_ger_reg_sort = nullptr;
using ClubRegionFn = void* (__thiscall*)(void* club, void* parent);
struct GerRegSortArg { uint8_t* parent; uint8_t* list; };
static void __cdecl ger_reg_sort_inner(void* raw) {
    GerRegSortArg* a = reinterpret_cast<GerRegSortArg*>(raw);
    uint8_t* kids = *reinterpret_cast<uint8_t**>(a->parent + 0x194);
    int nk = a->parent[0x198];
    if (!is_plausible_ptr(kids) || nk <= 0 || nk > 64) return;
    int32_t kid_uid[64]; int quota[64]; int filled[64];
    for (int k = 0; k < nk; ++k) {
        uint8_t* c = reinterpret_cast<uint8_t**>(kids)[k];
        kid_uid[k] = is_plausible_ptr(c) ? call_get_uid(c) : -1; filled[k] = 0; quota[k] = 0;
        if (is_plausible_ptr(c)) {
            void** vt = *reinterpret_cast<void***>(c);
            uint8_t q = reinterpret_cast<uint8_t (__thiscall*)(void*)>(vt[0x140 / 4])(c);
            // v0.9.9: Read group relegation safely from static arrays (NEVER read OOB c[0x1A4] on 0x1A4-byte GER_LOWER_DIV!)
            quota[k] = static_cast<int8_t>(static_cast<uint8_t>(q + ger_get_group_releg(kid_uid[k])));
        }
    }
    void** data = *reinterpret_cast<void***>(a->list + 4);
    int n = *reinterpret_cast<int32_t*>(a->list + 8);
    if (!is_plausible_ptr(data) || n <= 0 || n > 2000) return;
    int pos = 0;
    for (int i = 0; i < n; ++i) {
        uint8_t* t = reinterpret_cast<uint8_t*>(data[i]);
        if (!is_plausible_ptr(t) || !ger_should_regional_sort_team(*reinterpret_cast<int32_t*>(t + 0x3C), t[0x40])) continue;
        void* club = *reinterpret_cast<void**>(t + 0x38);
        if (!is_plausible_ptr(club)) continue;
        void* rc = reinterpret_cast<ClubRegionFn>(0x00AC8CB0u)(club, a->parent);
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
static uint8_t __fastcall hook_ger_reg_sort(void* parent, void*, void* list) {
    if (!g_ger_active) return g_orig_ger_reg_sort(parent, list);
    GerRegSortArg a{ reinterpret_cast<uint8_t*>(parent), reinterpret_cast<uint8_t*>(list) };
    if (is_plausible_ptr(parent) && is_plausible_ptr(list)) run_guarded_call(&ger_reg_sort_inner, &a);
    return 1;
}

// ---- ger_get_settings (levels 0..5) -------------------------------------------------------------
using RgsU2Fn = void (__thiscall*)(void* rgs, int32_t a, int32_t b);
using RgsU1Fn = void (__thiscall*)(void* rgs, int32_t a);
using RgsDivFn = void (__thiscall*)(void* rgs, int32_t uid, int32_t lvl, int32_t flg);
using XferWin6Fn = uint8_t* (__thiscall*)(void* xfer, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t);
static void* __cdecl hook_ger_get_settings() {
    ger_refresh_flags();
    uint8_t* rgs = reinterpret_cast<uint8_t*>(reinterpret_cast<void* (__cdecl*)(uint32_t)>(VA_GAME_NEW)(0x58));
    if (!rgs) return nullptr;
    reinterpret_cast<void* (__thiscall*)(void*)>(VA_RGS_CTOR)(rgs);
    reinterpret_cast<RgsU2Fn>(0x00ACFFF0u)(rgs, 0x14, 5);
    auto add_div = reinterpret_cast<RgsDivFn>(VA_RGS_ADD_DIV);
    add_div(rgs, GER_BL, 0, 0);
    add_div(rgs, GER_2BL, 1, 0);
    if (g_ger_active) {
        add_div(rgs, GER_3LIGA, 2, 0);
        add_div(rgs, GER_RL_PARENT, 3, 2);
        if (g_ger_d5_active)
            add_div(rgs, GER_OL_PARENT, 4, 2);
        if (g_ger_d6_active)
            add_div(rgs, GER_D6_POOL, 5, 2);
    } else {
        add_div(rgs, GER_RL_PARENT, 2, 2);
    }
    rgs[0x0A] = 1; rgs[0x09] = 1;
    *reinterpret_cast<uint16_t*>(rgs + 0x12) = 0x78A;
    *reinterpret_cast<uint16_t*>(rgs + 0x14) = 0x5FA;
    *reinterpret_cast<uint16_t*>(rgs + 0x16) = 0x6C2;
    reinterpret_cast<RgsU1Fn>(0x00AD1410u)(rgs, 1);
    reinterpret_cast<RgsU1Fn>(0x00AD0020u)(rgs, 6);
    uint8_t* xfer = *reinterpret_cast<uint8_t**>(rgs + 0x34);
    if (is_plausible_ptr(xfer)) {
        xfer[0] = 8;
        uint8_t* w = reinterpret_cast<XferWin6Fn>(0x00B74800u)(xfer, 1, 0x16, 0x0E, 0, 0, 4);
        if (is_plausible_ptr(w)) {
            w[0x15] = 0x1F; w[0x16] = 7; w[0x17] = 0x0D; w[0x18] = 5; w[0x10] = 1;
            *reinterpret_cast<uint16_t*>(w + 0x12) = 0x44C;
        }
    }
    rgs[0x18] = 0x2A;
    log_newgame_diag("GER_PYRAMID ger_get_settings: active=%d d5_ol14=%d d6_vl35=%d playoffs=%d",
                     g_ger_active ? 1 : 0, g_ger_d5_active ? 1 : 0, g_ger_d6_active ? 1 : 0, g_ger_playoffs_active ? 1 : 0);
    return rgs;
}

// ---- ger_get_minimum_division_teams --------------------------------------------------------------
using MinTeamsFn = void (__thiscall*)(void* obj, int32_t uid, int32_t a, int32_t mn, int32_t mx, int32_t f);
static void __cdecl hook_ger_min_teams(void* /*a1*/, void* obj) {
    auto set = reinterpret_cast<MinTeamsFn>(0x00AA7BF0u);
    set(obj, GER_BL, 0, 0x12, -2, 0);
    set(obj, GER_2BL, 0, 0x12, -2, 0);
    if (g_ger_active) {
        set(obj, GER_3LIGA, 0, 20, -2, 0);
        for (int k = 0; k < GER_RL_COUNT; ++k) set(obj, kGerRlUids[k], 0, 14, 22, 0);
    } else {
        set(obj, GER_RL_NORD, 0, 0x10, 0x14, 0);
        set(obj, GER_RL_SW,   0, 0x10, 0x14, 0);
    }
    if (g_ger_d5_active) {
        for (int i = 0; i < GER_OL_COUNT; ++i) set(obj, kGerOl14[i].uid, 0, 14, 22, 0);
        if (g_ger_d6_active) {
            for (int i = 0; i < GER_D6_COUNT; ++i) set(obj, kGerD6_35[i].uid, 0, 13, 22, 0);
            set(obj, GER_D7_POOL, 0x320, 0x1E, -1, 0); // inactive D7 pool (204 teams)
        } else {
            set(obj, GER_D6_POOL, 0x320, 0x1E, -1, 0);
        }
    } else {
        static const int32_t lower[8] = { 0x84C062, 0x84C061, 0x84C063, 0x84C068, 0x84C067, 0x84C066, 0x84C065, 0x84C064 };
        for (int i = 0; i < 8; ++i) set(obj, lower[i], 0, 0x0A, -1, 0);
    }
}

// ---- ger_setup_comps ---------------------------------------------------------------------------
using CompAllocFn = void* (__cdecl*)(uint32_t);
using CompCtorFn = void* (__thiscall*)(void*);
using CompCtorUidFn = void* (__thiscall*)(void*, int32_t);
using CompBaseCtor3Fn = void* (__thiscall*)(void*, int32_t, int32_t, int32_t);
using RgAddFn = void (__thiscall*)(void* rg, void* comp);
using ParentAddKidFn = void (__thiscall*)(void* parent, void* kid, int32_t idx, int32_t flag);
static void __cdecl hook_ger_setup_comps(void* rg) {
    ger_refresh_flags();
    auto alloc = reinterpret_cast<CompAllocFn>(0x00A3BB00u);
    auto add = [&](void* c) { if (c) reinterpret_cast<RgAddFn>((*reinterpret_cast<void***>(rg))[0])(rg, c); };
    auto make = [&](uint32_t size, uintptr_t ctor) -> uint8_t* {
        void* m = alloc(size);
        return m ? reinterpret_cast<uint8_t*>(reinterpret_cast<CompCtorFn>(ctor)(m)) : nullptr;
    };
    add(make(0x190, 0x00BEC690u));                       // Bundesliga
    add(make(0x190, 0x00BEC8D0u));                       // 2. Bundesliga
    if (g_ger_active) {                                  // 3. Liga
        uint8_t* m = reinterpret_cast<uint8_t*>(alloc(0x190));
        if (m) {
            reinterpret_cast<CompBaseCtor3Fn>(0x00ACF2F0u)(m, GER_3LIGA, 1, 2);
            *reinterpret_cast<uint32_t*>(m + 0x00) = 0x0114C304u;
            *reinterpret_cast<uint32_t*>(m + 0x04) = 0x0114C2F0u;
            *reinterpret_cast<uint32_t*>(m + 0x08) = 0x0114C2C8u;
            *reinterpret_cast<uint32_t*>(m + 0x0C) = 0x0114C2BCu;
            *reinterpret_cast<uint32_t*>(m + 0x10) = 0x0114C2A8u;
            m[0x85] = 7; m[0x86] = 0; m[0x87] = 4; m[0x88] = 1; m[0x81] = 5;
            add(m);
        }
    }
    uint8_t* reg = make(0x19C, 0x00BED650u);             // Regionalliga parent (5 groups)
    if (reg && g_ger_active) {
        reg[0xB8] = 3;
        const int32_t extra[3] = { GER_RL_NO, GER_RL_W, GER_RL_BY };
        for (int i = 0; i < 3; ++i) {
            void* m = alloc(0x1A8);
            if (!m) continue;
            void* kid = reinterpret_cast<CompCtorUidFn>(0x00BECBB0u)(m, extra[i]);
            void* vec = reg + 0x190;
            reinterpret_cast<ParentAddKidFn>((*reinterpret_cast<void***>(vec))[2])(vec, kid, 2 + i, 1);
        }
        uint8_t** kids = *reinterpret_cast<uint8_t***>(reg + 0x194);
        int nk = reg[0x198];
        for (int k = 0; is_plausible_ptr(kids) && k < nk && k < 8; ++k) {
            if (is_plausible_ptr(kids[k])) {
                kids[k][0xB8] = 3;
                int ri = ger_rl_index(call_get_uid(kids[k]));
                if (ri >= 0) ger_apply_child_geo_box(kids[k], kGerRlGeoBoxes[ri]);
            }
        }
    }
    add(reg);
    uint8_t* low = make(0x19C, 0x00BED990u);             // Oberliga parent (14 playable groups)
    if (low && g_ger_active) {
        low[0xB8] = 4;
        if (g_ger_d5_active) {
            int rem = srb_detach_child(low, GER_OL_UNUSED);
            const int32_t extra_ol[4] = { GER_OL_BREMEN, GER_OL_SH, GER_OL_MR, GER_OL_BYS };
            void* vec = low + 0x190;
            for (int i = 0; i < 4; ++i) {
                void* m = alloc(0x1A4);
                if (!m) continue;
                void* kid = reinterpret_cast<CompCtorUidFn>(0x00BECA20u)(m, extra_ol[i]);
                int cur_nk = static_cast<int>(low[0x198]);
                reinterpret_cast<ParentAddKidFn>((*reinterpret_cast<void***>(vec))[2])(vec, kid, cur_nk, 1);
            }
            reinterpret_cast<void (__thiscall*)(void*, int32_t)>(0x00C4C5E0u)(low, -1);
            uint8_t** kids = *reinterpret_cast<uint8_t***>(low + 0x194);
            int nk = low[0x198];
            for (int k = 0; is_plausible_ptr(kids) && k < nk && k < 16; ++k) {
                if (is_plausible_ptr(kids[k])) {
                    kids[k][0xB8] = 4;
                    int oi = ger_ol_index(call_get_uid(kids[k]));
                    if (oi >= 0) ger_apply_child_geo_box(kids[k], kGerOlGeoBoxes[oi]);
                }
            }
            log_newgame_diag("GER_PYRAMID setup_comps: Oberliga D5 active (detached=%d, groups=%d)", rem, nk);
        }
    }
    add(low);
    if (g_ger_d6_active) {                               // Verbandsliga / Landesliga parent (35 playable groups!)
        uint8_t* d6 = reinterpret_cast<uint8_t*>(alloc(0x19C));
        if (d6) {
            reinterpret_cast<CompBaseCtor3Fn>(0x00ACF2F0u)(d6, GER_D6_POOL, 1, 5);
            *reinterpret_cast<uint32_t*>(d6 + 0x190) = 0x01112870u;
            *reinterpret_cast<uint32_t*>(d6 + 0x194) = 0;
            d6[0x198] = 0;
            *reinterpret_cast<uint32_t*>(d6 + 0x00) = 0x0114CDF4u;
            *reinterpret_cast<uint32_t*>(d6 + 0x04) = 0x0114CDE0u;
            *reinterpret_cast<uint32_t*>(d6 + 0x08) = 0x0114CDB8u;
            *reinterpret_cast<uint32_t*>(d6 + 0x0C) = 0x0114CDACu;
            *reinterpret_cast<uint32_t*>(d6 + 0x10) = 0x0114CD98u;
            d6[0x85] = 6; d6[0x86] = 0; d6[0x87] = 5; d6[0x88] = 1;
            reinterpret_cast<void (__thiscall*)(void*, int32_t)>(0x00AC24F0u)(d6, 0);
            void* vec = d6 + 0x190;
            for (int i = 0; i < GER_D6_COUNT; ++i) {
                void* m = alloc(0x1A4);
                if (!m) continue;
                void* kid = reinterpret_cast<CompCtorUidFn>(0x00BECA20u)(m, kGerD6_35[i].uid);
                reinterpret_cast<ParentAddKidFn>((*reinterpret_cast<void***>(vec))[2])(vec, kid, i, 1);
            }
            reinterpret_cast<void (__thiscall*)(void*, int32_t)>(0x00C4C5E0u)(d6, -1);
            d6[0xB8] = 5;
            uint8_t** kids = *reinterpret_cast<uint8_t***>(d6 + 0x194);
            int nk = d6[0x198];
            for (int k = 0; is_plausible_ptr(kids) && k < nk && k < 64; ++k) {
                if (is_plausible_ptr(kids[k])) {
                    kids[k][0xB8] = 5;
                    int di = ger_d6_index(call_get_uid(kids[k]));
                    if (di >= 0) ger_apply_child_geo_box(kids[k], ger_geo_box_for_d6_idx(di));
                }
            }
            add(d6);
            log_newgame_diag("GER_PYRAMID setup_comps: Verbandsliga D6 active (parent=%d, groups=%d, D7 pool=%d)",
                             GER_D6_POOL, nk, GER_D7_POOL);
        }
    }
    add(make(0x190, 0x00BEC550u));                       // DFB-Pokal
    add(make(0x190, 0x00BEC800u));                       // League cup
}

// ---- DFB-Pokal: amateur/regional pool --------------------------------------------------------------
using CompTeamsToListFn = uint32_t (__cdecl*)(int32_t uid, void* list, int32_t a3, int32_t a4, int32_t a5);
static CompTeamsToListFn g_orig_comp_teams_to_list = nullptr;
static uint32_t __cdecl hook_comp_teams_to_list(int32_t uid, void* list, int32_t a3, int32_t a4, int32_t a5) {
    uint32_t ita_ret = 0;
    if (ita_fix_comp_teams_to_list(reinterpret_cast<uintptr_t>(__builtin_return_address(0)),
                                   uid, list, a3, a4, a5, ita_ret)) {
        return ita_ret;
    }
    uint32_t r = g_orig_comp_teams_to_list(uid, list, a3, a4, a5);
    if (g_ger_active && uid == 0x84C2F4 &&
        reinterpret_cast<uintptr_t>(__builtin_return_address(0)) == 0x00BEDE33u && ger_comp_by_uid(GER_3LIGA)) {
        g_orig_comp_teams_to_list(GER_3LIGA, list, a3, a4, a5);
        uint16_t n = is_plausible_ptr(list) ? *reinterpret_cast<uint16_t*>(reinterpret_cast<uint8_t*>(list) + 8) : 0;
        log_newgame_diag("GER_PYRAMID DFB-Pokal: 3. Liga added to the regional pool (pool size now %u)", n);
    }
    return r;
}

// ---- Squad / match-squad rules per level (ger_setup_fixture_rules 0x00BEE270) ----------------------
using RuleAddFn = void (__thiscall*)(void* list, int32_t key, int32_t value, int32_t c, int32_t replace);
static void __cdecl hook_ger_fixture_rules(int32_t level_arg, uint8_t* out) {
    const int8_t level = static_cast<int8_t>(level_arg & 0xFF);
    struct R { int32_t key, value, c; };
    R rules[4]; int n = 0;
    if (!g_ger_active) {
        if (level == 1)      { rules[n++] = {0x13, 6, 1}; rules[n++] = {0x14, 2, 1}; rules[n++] = {7, 4, -1}; }
        else if (level == 2) { rules[n++] = {0x13, 6, 1}; rules[n++] = {0x14, 2, 1}; rules[n++] = {7, 3, -1}; }
        else if (level == 0) { rules[n++] = {5, 3, -1}; }
        else                 { rules[n++] = {7, 5, -1}; }
    } else {
        if (level == 0 || level == 1) n = 0;
        else if (level == 2 || level == 3) { rules[n++] = {0x13, 4, 1}; rules[n++] = {7, 3, -1}; }
        else { rules[n++] = {7, 5, -1}; }
    }
    if (n == 0 || !out) return;
    void* mem = reinterpret_cast<void* (__cdecl*)(uint32_t)>(VA_GAME_NEW)(0x10);
    if (!mem) return;
    void* list = reinterpret_cast<void* (__thiscall*)(void*)>(0x0041F6A0u)(mem);
    if (!list) return;
    auto add = reinterpret_cast<RuleAddFn>(0x00A58C60u);
    for (int i = 0; i < n; ++i) add(list, rules[i].key, rules[i].value, rules[i].c, 0);
    out[0x22] |= 2;
    *reinterpret_cast<void**>(out + 0x1C) = list;
    out[1] = 1;
}

static void install_germany_pyramid() {
    static const uint8_t b_set[8]   = { 0x56, 0x6A, 0x58, 0xE8, 0x08, 0x1D, 0x06, 0x00 };
    static const uint8_t b_min[5]   = { 0x56, 0x8B, 0x74, 0x24, 0x0C };
    static const uint8_t b_comp[6]  = { 0x56, 0x68, 0x90, 0x01, 0x00, 0x00 };
    static const uint8_t b_promo[5] = { 0x80, 0x7C, 0x24, 0x0C, 0xFF };
    static const uint8_t b_releg[6] = { 0x56, 0x57, 0x6A, 0x10, 0x8B, 0xF9 };
    static const uint8_t b_1lss[7]  = { 0x6A, 0xFF, 0x68, 0x0B, 0x82, 0xDF, 0x00 };
    static const uint8_t b_2lss[7]  = { 0x6A, 0xFF, 0x68, 0x0B, 0x82, 0xDF, 0x00 };
    static const uint8_t b_rlss[6]  = { 0x64, 0xA1, 0x00, 0x00, 0x00, 0x00 };
    static const uint8_t b_rcnt[6]  = { 0x51, 0x53, 0x56, 0x57, 0x6A, 0x00 };
    static const uint8_t b_sort[6]  = { 0x83, 0xEC, 0x10, 0x53, 0x56, 0x57 };
    static const uint8_t b_fix[7]   = { 0x6A, 0x10, 0xE8, 0xF9, 0xFD, 0x05, 0x00 };
    static const uint8_t b_ctl[7]   = { 0x6A, 0xFF, 0x68, 0x68, 0x86, 0xDE, 0x00 };
    static const uint8_t b_bfg[6]   = { 0x83, 0xEC, 0x0C, 0x57, 0x8B, 0xF9 };
    static const uint8_t b_chk[9]   = { 0x51, 0x56, 0x8B, 0xF1, 0x66, 0x83, 0x7E, 0x38, 0x00 };

    // v43 INI flag for German deep-pyramid II-team promotion wait-flag fix
    {
        char ini[MAX_PATH] = {};
        HMODULE self = nullptr;
        GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&install_germany_pyramid), &self);
        if (self && GetModuleFileNameA(self, ini, MAX_PATH) > 0) {
            char* sl = strrchr(ini, '\\');
            if (sl) {
                strcpy(sl + 1, "fm2006_speedup.ini");
                g_ger_bteam_promo_fix = GetPrivateProfileIntA("CompAudit", "fix_ger_bteam_promo", 1, ini) != 0;
            }
        }
        if (getenv("FM2006_NO_GER_BTEAM_FIX") != nullptr) g_ger_bteam_promo_fix = false;
    }

    int ok = 0;
    ok += install_hook(0x00BEC360u, b_set,  sizeof(b_set),  reinterpret_cast<void*>(&hook_ger_get_settings),   false) != nullptr;
    ok += install_hook(0x00BEC460u, b_min,  sizeof(b_min),  reinterpret_cast<void*>(&hook_ger_min_teams),      false) != nullptr;
    ok += install_hook(0x00BEDCC0u, b_comp, sizeof(b_comp), reinterpret_cast<void*>(&hook_ger_setup_comps),    false) != nullptr;
    g_orig_lss_promo      = reinterpret_cast<LssSetTargetFn>(install_hook(0x00B0FE50u, b_promo, sizeof(b_promo), reinterpret_cast<void*>(&hook_lss_promo),       true));
    g_orig_lss_releg      = reinterpret_cast<LssSetTargetFn>(install_hook(0x00B0FEB0u, b_releg, sizeof(b_releg), reinterpret_cast<void*>(&hook_lss_releg),       true));
    g_orig_ger_first_lss  = reinterpret_cast<GerStageSettingsFn>(install_hook(0x00BEE350u, b_1lss, sizeof(b_1lss), reinterpret_cast<void*>(&hook_ger_first_lss), true));
    g_orig_ger_second_lss = reinterpret_cast<GerStageSettingsFn>(install_hook(0x00BEE7F0u, b_2lss, sizeof(b_2lss), reinterpret_cast<void*>(&hook_ger_second_lss), true));
    g_orig_ger_rldiv_lss  = reinterpret_cast<GerStageSettingsFn>(install_hook(0x00BEE570u, b_rlss, sizeof(b_rlss), reinterpret_cast<void*>(&hook_ger_rldiv_lss),  true));
    g_orig_ger_rldiv_count = reinterpret_cast<GerRelegCountFn>(install_hook(0x00BEE160u, b_rcnt, sizeof(b_rcnt), reinterpret_cast<void*>(&hook_ger_rldiv_count),  true));
    g_orig_ger_reg_sort   = reinterpret_cast<GerRegSortFn>(install_hook(0x00BECC70u, b_sort, sizeof(b_sort), reinterpret_cast<void*>(&hook_ger_reg_sort),        true));
    ok += install_hook(0x00BEE270u, b_fix,  sizeof(b_fix),  reinterpret_cast<void*>(&hook_ger_fixture_rules),  false) != nullptr;
    g_orig_comp_teams_to_list = reinterpret_cast<CompTeamsToListFn>(install_hook(0x00AC9DB0u, b_ctl, sizeof(b_ctl), reinterpret_cast<void*>(&hook_comp_teams_to_list), true));
    int bt_ok = 0;
    if (g_ger_bteam_promo_fix) {
        g_orig_ls_init_b_flags   = reinterpret_cast<LsInitBFlagsFn>   (install_hook(0x00B0A160u, b_bfg, sizeof(b_bfg), reinterpret_cast<void*>(&hook_ls_init_b_flags),   true));
        g_orig_ls_check_finished = reinterpret_cast<LsCheckFinishedFn>(install_hook(0x00B192C0u, b_chk, sizeof(b_chk), reinterpret_cast<void*>(&hook_ls_check_finished), true));
        bt_ok = (g_orig_ls_init_b_flags != nullptr) + (g_orig_ls_check_finished != nullptr);
    }

    ok += (g_orig_lss_promo != nullptr) + (g_orig_lss_releg != nullptr) + (g_orig_ger_first_lss != nullptr) +
          (g_orig_ger_second_lss != nullptr) + (g_orig_ger_rldiv_lss != nullptr) + (g_orig_ger_rldiv_count != nullptr) +
          (g_orig_ger_reg_sort != nullptr) + (g_orig_comp_teams_to_list != nullptr);

    int vt_ok = 0;
    if (*reinterpret_cast<uintptr_t*>(GER_LC_VT_SLOT69)     == 0x00BEE0F0u) { g_ger_lc_s69_orig     = 0x00BEE0F0u; ++vt_ok; }
    if (*reinterpret_cast<uintptr_t*>(GER_LC_VT_SLOT71)     == 0x00BEEA50u) { g_ger_lc_s71_orig     = 0x00BEEA50u; ++vt_ok; }
    if (*reinterpret_cast<uintptr_t*>(GER_RLPAR_VT_SLOT152) == 0x00C4D360u) { g_ger_rlpar_s152_orig = 0x00C4D360u; ++vt_ok; }
    if (*reinterpret_cast<uintptr_t*>(GER_RLPAR_VT_SLOT153) == 0x0074EBE0u) { g_ger_rlpar_s153_orig = 0x0074EBE0u; ++vt_ok; }
    if (*reinterpret_cast<uintptr_t*>(GER_OLDIV_VT_SLOT69)  == 0x007560A0u) { g_ger_oldiv_s69_orig  = 0x007560A0u; ++vt_ok; }
    if (*reinterpret_cast<uintptr_t*>(GER_OLDIV_VT_SLOT71)  == 0x00C11280u) { g_ger_oldiv_s71_orig  = 0x00C11280u; ++vt_ok; }
    if (*reinterpret_cast<uintptr_t*>(GER_OLDIV_VT_SLOT80)  == 0x0084E950u) { g_ger_oldiv_s80_orig  = 0x0084E950u; ++vt_ok; }
    if (*reinterpret_cast<uintptr_t*>(GER_OLPAR_VT_SLOT86)  == 0x00AC8C70u) { g_ger_olpar_s86_orig  = 0x00AC8C70u; ++vt_ok; }
    if (*reinterpret_cast<uintptr_t*>(GER_OLPAR_VT_SLOT150) == 0x007560A0u) { g_ger_olpar_s150_orig = 0x007560A0u; ++vt_ok; }
    if (*reinterpret_cast<uintptr_t*>(GER_OLPAR_VT_SLOT152) == 0x00C4D360u) { g_ger_olpar_s152_orig = 0x00C4D360u; ++vt_ok; }
    if (*reinterpret_cast<uintptr_t*>(GER_OLPAR_VT_SLOT153) == 0x0084E950u) { g_ger_olpar_s153_orig = 0x0084E950u; ++vt_ok; }
    if (*reinterpret_cast<uintptr_t*>(GER_FIRST_VT_SLOT72)  == 0x007560A0u) { g_ger_first_s72_orig  = 0x007560A0u; ++vt_ok; }
    if (*reinterpret_cast<uintptr_t*>(GER_SECOND_VT_SLOT72) == 0x007560A0u) { g_ger_second_s72_orig = 0x007560A0u; ++vt_ok; }

    // Wire DFL-Supercup vtable hooks immediately at startup (active on all eras >= 2010!)
    ger_patch_vt_slot(GER_LC_VT_SLOT69, g_ger_lc_s69_orig, reinterpret_cast<uintptr_t>(&hook_ger_lc_setup_stages));
    ger_patch_vt_slot(GER_LC_VT_SLOT71, g_ger_lc_s71_orig, reinterpret_cast<uintptr_t>(&hook_ger_lc_get_stage_settings));

    log_newgame_diag("Germany pyramid v0.9.9 hooks installed: %d/12 inline + %d/2 bteam_promo + %d/13 vtable (DFL-Supercup 109135 + D1-D6 OLx14 + VLx35 + slot152/153 balanced conservation)",
                     ok, bt_ok, vt_ok);
}
