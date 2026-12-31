// =============================================================================
// Module 50: Dynamic Historical Scenarios (Investor Takeovers & Club Renames)
// =============================================================================
// 100% CC0 clean-room engine module for exp/multi-era (2005/06, 2008/09, 2013/14).
//
// Design & Safety Guarantees:
//   1. STRICTLY PAST-ERA GATED: NEVER triggers on 2024/25 or 2026/27 starts
//      (start_year >= 2024 -> 100% no-op!).
//   2. UPWARD BOOST ONLY (NO decline, NO bankruptcies, NO club deletions, NO UID
//      changes, NO division/table corruption):
//        - Jul 2007 (2007-07-01): TSG 1899 Hoffenheim (879226)
//        - Sep 2008 (2008-09-01): Manchester City (679)
//        - Jul 2009 (2009-07-01): RB Leipzig / SSV Markranstadt (879693)
//        - Jul 2011 (2011-07-01): Paris Saint-Germain (868)
//        - Jul 2012 (2012-07-01): AS Monaco (826)
//        - Oct 2021 (2021-10-07): Newcastle United (688)
//   3. SAFE CLUB RENAMES (SI_STRING + DATABASE::on_name_changed 0x009E2580,
//      idempotent across Save/Load, zero club deletions or FK breakage):
//        - Jul 2006: Napoli Soccer -> S.S.C. Napoli (1150)
//        - Jul 2006: MetroStars -> New York Red Bulls (1908)
//        - Jul 2007: FC Wacker Tirol -> FC Wacker Innsbruck (5603779)
//        - Jul 2009: SSV Markranstadt -> RB Leipzig (879693)
//        - Jul 2009: FC Fehervar -> Videoton FC (1062)
//        - Jan 2011: Kansas City Wizards -> Sporting Kansas City (1906)
//        - Jun 2014: Istanbul BB -> Istanbul Basaksehir (130343)
//        - Jul 2017: FC Steaua Bucharest -> FCSB (1513)
//        - Jul 2017: Terek Grozny -> Akhmat Grozny (477632)
//        - Jul 2018: Videoton FC -> MOL Fehervar FC (1062)
//        - Jan 2021: Montreal Impact -> CF Montreal (105180)
//   4. STRICT ACTUAL_CLUB_FINANCE vtable guard (0x010EFE14; on stub 0x010EF344
//      NEVER reads/writes past +0x04 balance!).
//   5. ATOMIC SAVE/LOAD INVARIANCE: Fired takeover/rename bitmasks persist in
//      <save>.fm.regens.json (schema v4, backward compatible with v1/v2/v3),
//      guaranteeing takeovers fire ONCE and NEVER duplicate on reload.
//   6. INI toggles ([HistoricalEvents] Enabled=1, Takeovers=1, Renames=1;
//      env kill-switch FM2006_NO_HISTORICAL_EVENTS=1).
// =============================================================================
#pragma once
#define FM2006_HISTORICAL_EVENTS_MOD_INCLUDED 1

#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <atomic>

static constexpr uintptr_t VA_HE_VT_ACTUAL_CF = 0x010EFE14u;
static constexpr uintptr_t VA_HE_VT_STUB_CF   = 0x010EF344u;
static constexpr int32_t   HE_MAX_MONEY_GBP   = 2000000000;

struct HistoricalEventsConfig {
    bool enabled;
    bool takeovers;
    bool renames;
};

static HistoricalEventsConfig g_he_cfg = { true, true, true };
static bool                   g_he_inited = false;
static uint32_t               g_he_fired_takeover_mask = 0u;
static uint32_t               g_he_fired_rename_mask   = 0u;
static std::atomic<uint32_t>  g_he_takeovers_applied{ 0u };
static std::atomic<uint32_t>  g_he_renames_applied{ 0u };

// =============================================================================
// 1. Verified Historical Investor Takeovers Table (Upward Boost Only!)
// =============================================================================
// Monetary values are expressed in 2005/06 base GBP (classic currency_mult=1.00;
// DynamicEconomy scales display/market automatically as years progress).
struct HistTakeoverSpec {
    uint8_t  bit;
    uint32_t trigger_ymd;      // YYYYMMDD
    int32_t  club_uid;
    int32_t  add_balance_gbp;  // Upward-only injection (classic base GBP)
    int32_t  min_balance_gbp;  // Floor balance after takeover
    int32_t  min_tb_gbp;       // Minimum transfer budget floor
    int32_t  min_wb_gbp;       // Minimum weekly wage budget floor
    int16_t  rep_boost;        // Upward reputation boost (clamped <= rep_cap)
    int16_t  rep_cap;
    uint8_t  min_train_fac;    // Minimum training facilities (1..20)
    uint8_t  min_youth_fac;    // Minimum youth facilities (1..20)
    uint8_t  sugar_daddy;      // 1 = Foreground sugar daddy, 2 = Background
    const char* label_en;
    const char* label_ru;
};

static constexpr int HE_TAKEOVER_COUNT = 7;
static const HistTakeoverSpec kHistTakeovers[HE_TAKEOVER_COUNT] = {
    { 0u, 20070701u, 879226,   22000000,  28000000,  16000000,   420000,  900, 7400, 16u, 17u, 2u,
      "TSG 1899 Hoffenheim: Dietmar Hopp backing & academy project",
      "TSG 1899 Hoffenheim: инвестиции Дитмара Хоппа и развитие академии" },
    { 1u, 20080901u,    679,  160000000, 180000000, 110000000,  2200000, 1100, 8800, 18u, 18u, 1u,
      "Manchester City: Abu Dhabi United Group (ADUG) takeover",
      "Manchester City: приход инвесторов Abu Dhabi United Group" },
    { 2u, 20090701u, 879693,   30000000,  35000000,  20000000,   500000, 1400, 7300, 16u, 17u, 1u,
      "RB Leipzig: Red Bull project launch & infrastructure boost",
      "RB Leipzig: запуск проекта Red Bull и рост инфраструктуры" },
    { 3u, 20110701u,    868,  150000000, 170000000, 100000000,  2000000, 1100, 8800, 18u, 18u, 1u,
      "Paris Saint-Germain: Qatar Sports Investments (QSI) takeover",
      "Paris Saint-Germain: приход инвесторов Qatar Sports Investments (QSI)" },
    { 4u, 20120701u,    826,   75000000,  90000000,  55000000,  1100000,  800, 8200, 17u, 18u, 2u,
      "AS Monaco: Major investor takeover & squad rebuild budget",
      "AS Monaco: приход крупного инвестора и усиление бюджета" },
    { 5u, 20211007u,    688,  180000000, 200000000, 120000000,  2400000, 1000, 8600, 17u, 16u, 1u,
      "Newcastle United: Public Investment Fund (PIF) consortium takeover",
      "Newcastle United: приход консорциума Public Investment Fund (PIF)" },
    { 6u, 20030702u,    630,  120000000, 140000000,  95000000,  1600000,  900, 9000, 18u, 18u, 1u,
      "Chelsea FC: Roman Abramovich takeover & Stamford Bridge investment",
      "Chelsea FC: покупка клуба Романом Абрамовичем и масштабные инвестиции" },
};

// =============================================================================
// 2. Verified Historical Club Renames Table (Safe SI_STRING Update Only!)
// =============================================================================
struct HistClubRenameSpec {
    uint8_t        bit;
    uint32_t       trigger_ymd;
    int32_t        club_uid;
    const wchar_t* new_long_w;
    const wchar_t* new_short_w;
    const char*    label_en;
};

static constexpr int HE_RENAME_COUNT = 17;
static const HistClubRenameSpec kHistClubRenames[HE_RENAME_COUNT] = {
    {  0u, 20060701u,    1150, L"S.S.C. Napoli",         L"Napoli",           "Napoli Soccer -> S.S.C. Napoli" },
    {  1u, 20060701u,    1908, L"New York Red Bulls",    L"NY Red Bulls",     "MetroStars -> New York Red Bulls" },
    {  2u, 20070701u, 5603779, L"FC Wacker Innsbruck",   L"Wacker Innsbruck", "FC Wacker Tirol -> FC Wacker Innsbruck" },
    {  3u, 20090701u,  879693, L"RB Leipzig",            L"RB Leipzig",       "SSV Markranstadt -> RB Leipzig" },
    {  4u, 20090701u,    1062, L"Videoton FC",           L"Videoton",         "FC Fehervar -> Videoton FC" },
    {  5u, 20110101u,    1906, L"Sporting Kansas City",  L"Sporting KC",      "Kansas City Wizards -> Sporting Kansas City" },
    {  6u, 20140605u,  130343, L"Istanbul Basaksehir",   L"Basaksehir",       "Istanbul BB -> Istanbul Basaksehir" },
    {  7u, 20170701u,    1513, L"FCSB",                  L"FCSB",             "FC Steaua Bucharest -> FCSB" },
    {  8u, 20170701u,  477632, L"Akhmat Grozny",         L"Akhmat",           "Terek Grozny -> Akhmat Grozny" },
    {  9u, 20180701u,    1062, L"MOL Fehervar FC",       L"MOL Fehervar",     "Videoton FC -> MOL Fehervar FC" },
    { 10u, 20210114u,  105180, L"CF Montreal",           L"CF Montreal",      "Montreal Impact -> CF Montreal" },
    { 11u, 20000214u,     432, L"NK Dinamo Zagreb",      L"Dinamo Zagreb",    "Croatia Zagreb -> Dinamo Zagreb" },
    { 12u, 20020101u,    1883, L"FC Arsenal Kyiv",       L"Arsenal Kyiv",     "CSKA Kyiv -> Arsenal Kyiv" },
    { 13u, 20030101u,  130870, L"FC Illichivets Mariupol", L"Illichivets",    "Metalurh Mariupol -> Illichivets Mariupol" },
    { 14u, 20030201u, 1301104, L"FC Rostov",             L"FC Rostov",        "Rostselmash -> FC Rostov" },
    { 15u, 20030701u,  484460, L"PFC Oleksandriya",      L"Oleksandriya",     "Polihraftekhnika -> PFC Oleksandriya" },
    { 16u, 20040701u,    1532, L"FC Moscow",             L"FC Moscow",        "Torpedo-ZIL -> FC Moscow" },
};

// =============================================================================
// 2B. Verified Historical Competition Renames Table (Safe Display Name Only!)
// =============================================================================
// Mutates ONLY COMP long name (+0x34) & short name (+0x24) via DATABASE::on_name_changed;
// NEVER changes competition UIDs, division links, or rule structures.
// Strictly gated by [HistoricalEvents] Enabled=1 & Renames=1 and start_year < 2024.
struct HistCompRenameSpec {
    int32_t        comp_uid;
    uint32_t       effective_ymd; // YYYYMMDD (July 1 of transition year; 19900701 = era baseline)
    const wchar_t* long_w;
    const wchar_t* short_w;
    const char*    label_en;
};

static constexpr int HE_COMP_RENAME_COUNT = 30;
static const HistCompRenameSpec kHistCompRenames[HE_COMP_RENAME_COUNT] = {
    // England D1 (11): FA Carling -> FA Barclaycard -> FA Barclays -> Barclays PL -> Premier League
    {      11, 19900701u, L"FA Carling Premiership",       L"Premiership",      "ENG D1 (1999-2000)" },
    {      11, 20010701u, L"FA Barclaycard Premiership",   L"Premiership",      "ENG D1 (2001-2003)" },
    {      11, 20040701u, L"FA Barclays Premiership",      L"Premiership",      "ENG D1 (2004-2006)" },
    {      11, 20070701u, L"Barclays Premier League",      L"Premier League",   "ENG D1 (2007-2015)" },
    {      11, 20160701u, L"Premier League",               L"Premier League",   "ENG D1 (2016+)" },
    // England D2-D4 (12, 13, 14): First/Second/Third Division -> Championship / League One / League Two (2004+)
    {      12, 19900701u, L"Nationwide First Division",    L"First Division",   "ENG D2 (1999-2003)" },
    {      12, 20040701u, L"Football League Championship", L"Championship",     "ENG D2 (2004+)" },
    {      13, 19900701u, L"Nationwide Second Division",   L"Second Division",  "ENG D3 (1999-2003)" },
    {      13, 20040701u, L"Football League One",          L"League One",       "ENG D3 (2004+)" },
    {      14, 19900701u, L"Nationwide Third Division",    L"Third Division",   "ENG D4 (1999-2003)" },
    {      14, 20040701u, L"Football League Two",          L"League Two",       "ENG D4 (2004+)" },
    // France D1/D2 (16, 17): Division 1/2 -> Ligue 1/2 (2002+)
    {      16, 19900701u, L"Division 1",                   L"Division 1",       "FRA D1 (1999-2001)" },
    {      16, 20020701u, L"Ligue 1",                      L"Ligue 1",          "FRA D1 (2002+)" },
    {      17, 19900701u, L"Division 2",                   L"Division 2",       "FRA D2 (1999-2001)" },
    {      17, 20020701u, L"Ligue 2",                      L"Ligue 2",          "FRA D2 (2002+)" },
    // UEFA (1301396): UEFA Cup -> UEFA Europa League (2009+)
    { 1301396, 19900701u, L"UEFA Cup",                     L"UEFA Cup",         "UEFA Cup (1999-2008)" },
    { 1301396, 20090701u, L"UEFA Europa League",           L"Europa League",    "UEFA Europa League (2009+)" },
    // Ukraine D1 (5314301): Vyshcha Liha -> Ukrainian Premier League (2008+)
    { 5314301, 19900701u, L"Vyshcha Liha",                 L"Vyshcha Liha",     "UKR D1 (1999-2007)" },
    { 5314301, 20080701u, L"Ukrainian Premier League",     L"Premier League",   "UKR D1 (2008+)" },
    // Russia D1 (130486): Russian Top Division -> Russian Premier League (2002+)
    {  130486, 19900701u, L"Russian Top Division",         L"Top Division",     "RUS D1 (1999-2001)" },
    {  130486, 20020701u, L"Russian Premier League",       L"Premier League",   "RUS D1 (2002+)" },
    // Italy D3 (145429, 34, 35): Serie C1 -> Lega Pro (2008-2016) -> Serie C (2017+)
    {  145429, 19900701u, L"Serie C1",                     L"Serie C1",         "ITA D3 (1999-2007)" },
    {  145429, 20080701u, L"Lega Pro Prima Divisione",     L"Lega Pro",         "ITA D3 (2008-2016)" },
    {  145429, 20170701u, L"Serie C",                      L"Serie C",          "ITA D3 (2017+)" },
    {      34, 19900701u, L"Serie C1/A",                   L"Serie C1/A",       "ITA D3/A (1999-2007)" },
    {      34, 20080701u, L"Lega Pro Prima Divisione/A",   L"Lega Pro/A",       "ITA D3/A (2008-2016)" },
    {      34, 20170701u, L"Serie C/A",                    L"Serie C/A",        "ITA D3/A (2017+)" },
    {      35, 19900701u, L"Serie C1/B",                   L"Serie C1/B",       "ITA D3/B (1999-2007)" },
    {      35, 20080701u, L"Lega Pro Prima Divisione/B",   L"Lega Pro/B",       "ITA D3/B (2008-2016)" },
    {      35, 20170701u, L"Serie C/B",                    L"Serie C/B",        "ITA D3/B (2017+)" },
};

// =============================================================================
// 3. Pure Unit-Testable Predicates & Upward-Only Takeover Mutator
// =============================================================================
// An event is eligible ONLY when:
//   - enabled && start_year < 2024 (NEVER fires on 2024/25 or 2026/27!)
//   - start_date (start_year-07-01) < trigger_ymd (already happened before start -> skip!)
//   - cur_ymd >= trigger_ymd (holiday-skip-proof!)
//   - bit NOT already set in fired_mask (fires strictly ONCE!)
static inline bool hist_events_should_trigger_pure(uint16_t start_year,
                                                   uint32_t cur_ymd,
                                                   uint32_t trigger_ymd,
                                                   uint32_t fired_mask,
                                                   uint8_t  bit,
                                                   bool     enabled) {
    if (!enabled || start_year >= 2024u || bit >= 32u) return false;
    uint32_t start_ymd = static_cast<uint32_t>(start_year) * 10000u + 701u;
    if (start_ymd >= trigger_ymd) return false;
    if (cur_ymd < trigger_ymd) return false;
    if ((fired_mask & (1u << bit)) != 0u) return false;
    return true;
}

// Pure upward-only takeover mutation (strictly clamped <= 2,000,000,000, NEVER reduces any value!)
struct HistTakeoverClubState {
    bool    has_actual_cf; // true iff *(u32*)cf == 0x010EFE14; false on stub 0x010EF344 (balance only!)
    int32_t balance_gbp;
    int32_t rem_tb_gbp;
    int32_t season_tb_gbp;
    int32_t wage_budget_gbp;
    uint8_t sugar_daddy;
    int8_t  fin_status;
    int16_t team_rep;
    uint8_t train_fac;
    uint8_t youth_fac;
};

static inline int32_t hist_clamp_money_i64(int64_t v) {
    if (v > static_cast<int64_t>(HE_MAX_MONEY_GBP)) return HE_MAX_MONEY_GBP;
    if (v < -static_cast<int64_t>(HE_MAX_MONEY_GBP)) return -HE_MAX_MONEY_GBP;
    return static_cast<int32_t>(v);
}

static inline void hist_events_apply_takeover_pure(const HistTakeoverSpec& spec,
                                                   HistTakeoverClubState& st) {
    // 1. Balance (valid on BOTH actual CF and stub CF +0x04) — upward only!
    int64_t boosted_bal = static_cast<int64_t>(st.balance_gbp) + static_cast<int64_t>(spec.add_balance_gbp);
    if (boosted_bal < static_cast<int64_t>(spec.min_balance_gbp)) {
        boosted_bal = static_cast<int64_t>(spec.min_balance_gbp);
    }
    int32_t new_bal = hist_clamp_money_i64(boosted_bal);
    if (new_bal > st.balance_gbp) st.balance_gbp = new_bal;

    // 2. Full ACTUAL_CLUB_FINANCE fields ONLY when vtable == 0x010EFE14!
    if (st.has_actual_cf) {
        if (st.rem_tb_gbp < spec.min_tb_gbp)      st.rem_tb_gbp      = spec.min_tb_gbp;
        if (st.season_tb_gbp < spec.min_tb_gbp)   st.season_tb_gbp   = spec.min_tb_gbp;
        if (st.wage_budget_gbp < spec.min_wb_gbp) st.wage_budget_gbp = spec.min_wb_gbp;
        // Foreground (1) is stronger than Background (2) which is stronger than None (0)
        if (st.sugar_daddy == 0u || (spec.sugar_daddy == 1u && st.sugar_daddy != 1u)) {
            st.sugar_daddy = spec.sugar_daddy;
        }
        if (st.fin_status < 2) st.fin_status = 2;
    }

    // 3. Upward-only Reputation & Facilities boost!
    int32_t new_rep = static_cast<int32_t>(st.team_rep) + static_cast<int32_t>(spec.rep_boost);
    if (new_rep > static_cast<int32_t>(spec.rep_cap)) new_rep = static_cast<int32_t>(spec.rep_cap);
    if (new_rep > static_cast<int32_t>(st.team_rep)) st.team_rep = static_cast<int16_t>(new_rep);

    if (st.train_fac < spec.min_train_fac && spec.min_train_fac <= 20u) st.train_fac = spec.min_train_fac;
    if (st.youth_fac < spec.min_youth_fac && spec.min_youth_fac <= 20u) st.youth_fac = spec.min_youth_fac;
}

// Pure club-rename resolver for Save/Load idempotency: returns latest due rename spec for club_uid (or nullptr)
static inline const HistClubRenameSpec* hist_events_latest_rename_for_club_pure(int32_t  club_uid,
                                                                                uint16_t start_year,
                                                                                uint32_t cur_ymd,
                                                                                bool     enabled) {
    if (!enabled || start_year >= 2024u || club_uid <= 0) return nullptr;
    uint32_t start_ymd = static_cast<uint32_t>(start_year) * 10000u + 701u;
    const HistClubRenameSpec* best = nullptr;
    for (int i = 0; i < HE_RENAME_COUNT; ++i) {
        const HistClubRenameSpec& sp = kHistClubRenames[i];
        if (sp.club_uid != club_uid) continue;
        if (start_ymd >= sp.trigger_ymd) continue;
        if (cur_ymd < sp.trigger_ymd) continue;
        if (!best || sp.trigger_ymd >= best->trigger_ymd) best = &sp;
    }
    return best;
}

// Pure competition-rename resolver: selects latest effective name for (comp_uid, cur_ymd)
// immediately on era start (when start_year >= transition_year) AND on July of transition_year.
// Strictly NO-OP for 2024/25 & 2026/27 (start_year >= 2024) or when Renames=0.
static inline const HistCompRenameSpec* hist_events_resolve_comp_rename_pure(int32_t  comp_uid,
                                                                             uint16_t start_year,
                                                                             uint32_t cur_ymd,
                                                                             bool     enabled) {
    if (!enabled || start_year >= 2024u || comp_uid <= 0) return nullptr;
    const HistCompRenameSpec* best = nullptr;
    for (int i = 0; i < HE_COMP_RENAME_COUNT; ++i) {
        const HistCompRenameSpec& sp = kHistCompRenames[i];
        if (sp.comp_uid != comp_uid) continue;
        if (cur_ymd < sp.effective_ymd) continue;
        if (!best || sp.effective_ymd >= best->effective_ymd) best = &sp;
    }
    return best;
}

// =============================================================================
// 4. INI Configuration, Runtime Reset & Sidecar Accessors (Schema v4)
// =============================================================================
static void hist_events_load_ini() {
    if (g_he_inited) return;
    g_he_inited = true;

    if (GetEnvironmentVariableA("FM2006_NO_HISTORICAL_EVENTS", nullptr, 0) > 0) {
        g_he_cfg.enabled   = false;
        g_he_cfg.takeovers = false;
        g_he_cfg.renames   = false;
        log_newgame_diag("HistoricalEvents (Module 50): disabled by FM2006_NO_HISTORICAL_EVENTS");
        return;
    }

    char ini_path[MAX_PATH] = {};
    if (GetModuleFileNameA(nullptr, ini_path, MAX_PATH) > 0) {
        char* slash = strrchr(ini_path, '\\');
        if (slash) strcpy(slash + 1, "fm2006_speedup.ini");
        else strcpy(ini_path, "fm2006_speedup.ini");
        g_he_cfg.enabled   = (GetPrivateProfileIntA("HistoricalEvents", "Enabled",   1, ini_path) != 0);
        g_he_cfg.takeovers = (GetPrivateProfileIntA("HistoricalEvents", "Takeovers", 1, ini_path) != 0);
        g_he_cfg.renames   = (GetPrivateProfileIntA("HistoricalEvents", "Renames",   1, ini_path) != 0);
    }
    log_newgame_diag("HistoricalEvents (Module 50): initialized (Enabled=%d Takeovers=%d Renames=%d | scenarios=%d takeovers, %d renames)",
                     g_he_cfg.enabled ? 1 : 0, g_he_cfg.takeovers ? 1 : 0, g_he_cfg.renames ? 1 : 0,
                     HE_TAKEOVER_COUNT, HE_RENAME_COUNT);
}

static inline void hist_events_reset_runtime_state() {
    g_he_fired_takeover_mask = 0u;
    g_he_fired_rename_mask   = 0u;
}

static inline uint32_t hist_events_get_takeover_mask() { return g_he_fired_takeover_mask; }
static inline uint32_t hist_events_get_rename_mask()   { return g_he_fired_rename_mask; }
static inline bool     hist_events_renames_enabled()   { return g_he_cfg.enabled && g_he_cfg.renames; }
static inline void     hist_events_set_masks_from_sidecar(uint32_t to_mask, uint32_t rn_mask) {
    g_he_fired_takeover_mask = to_mask;
    g_he_fired_rename_mask   = rn_mask;
}

// =============================================================================
// 5. Live Engine Executors (Guarded SEH, Immortal StaticSiString, Zero Crash!)
// =============================================================================
alignas(4) static StaticSiString     g_he_rn_long_str[HE_RENAME_COUNT]   = {};
alignas(4) static StaticSiStringData g_he_rn_long_data[HE_RENAME_COUNT]  = {};
alignas(4) static StaticSiString     g_he_rn_short_str[HE_RENAME_COUNT]  = {};
alignas(4) static StaticSiStringData g_he_rn_short_data[HE_RENAME_COUNT] = {};
alignas(4) static StaticSiString     g_he_cr_long_str[HE_COMP_RENAME_COUNT]   = {};
alignas(4) static StaticSiStringData g_he_cr_long_data[HE_COMP_RENAME_COUNT]  = {};
alignas(4) static StaticSiString     g_he_cr_short_str[HE_COMP_RENAME_COUNT]  = {};
alignas(4) static StaticSiStringData g_he_cr_short_data[HE_COMP_RENAME_COUNT] = {};
static bool                          g_he_rn_strings_init = false;

static void hist_events_init_rename_strings() {
    if (g_he_rn_strings_init) return;
    auto init_one = [](StaticSiString& s, StaticSiStringData& d, const wchar_t* ws) {
        uint16_t len = static_cast<uint16_t>(wcslen(ws));
        d.ref_cnt  = 0xFFFFu;
        d.pool_idx = 0u;
        d.len      = len;
        d.cap      = static_cast<uint16_t>(len + 1u);
        d.wbuf     = ws;
        s.vtbl0    = static_cast<uint32_t>(VA_SI_STR_VTBL0);
        s.vtbl4    = static_cast<uint32_t>(VA_SI_STR_VTBL4);
        s.data     = &d;
        s.pad      = 0u;
    };
    for (int i = 0; i < HE_RENAME_COUNT; ++i) {
        init_one(g_he_rn_long_str[i],  g_he_rn_long_data[i],  kHistClubRenames[i].new_long_w);
        init_one(g_he_rn_short_str[i], g_he_rn_short_data[i], kHistClubRenames[i].new_short_w);
    }
    for (int i = 0; i < HE_COMP_RENAME_COUNT; ++i) {
        init_one(g_he_cr_long_str[i],  g_he_cr_long_data[i],  kHistCompRenames[i].long_w);
        init_one(g_he_cr_short_str[i], g_he_cr_short_data[i], kHistCompRenames[i].short_w);
    }
    g_he_rn_strings_init = true;
}

struct HistEventsTickCtx {
    uint16_t cur_year;
    uint8_t  cur_month;
    uint8_t  cur_day;
    bool     reapply_renames_only;
};

static void __cdecl hist_events_tick_live_inner(void* raw) {
    auto* c = reinterpret_cast<HistEventsTickCtx*>(raw);
    if (!c || g_era.start_year >= 2024u || !g_he_cfg.enabled) return;

    void* club_db = *reinterpret_cast<void**>(VA_ET_CLUB_DB_PTR);
    if (!is_plausible_ptr(club_db)) return;

    const uint32_t cur_ymd = era_pack_ymd_pure(c->cur_year, c->cur_month, c->cur_day);
    auto get_team_fn = reinterpret_cast<TcGetTeamFn>(VA_TC_GET_TEAM);

    // A. Investor Takeovers (upward boost ONLY, fires strictly ONCE per save!)
    if (!c->reapply_renames_only && g_he_cfg.takeovers) {
        for (int i = 0; i < HE_TAKEOVER_COUNT; ++i) {
            const HistTakeoverSpec& sp = kHistTakeovers[i];
            if (!hist_events_should_trigger_pure(g_era.start_year, cur_ymd, sp.trigger_ymd,
                                                 g_he_fired_takeover_mask, sp.bit, true)) {
                continue;
            }
            void* club = hook_find_by_uid(reinterpret_cast<DbTable*>(club_db), nullptr, sp.club_uid);
            if (!is_plausible_ptr(club)) {
                g_he_fired_takeover_mask |= (1u << sp.bit);
                continue;
            }

            uint8_t* cb = reinterpret_cast<uint8_t*>(club);
            void* cf_ptr = *reinterpret_cast<void**>(cb + 0x118u);
            uintptr_t cf_vt = is_plausible_ptr(cf_ptr) ? *reinterpret_cast<const uintptr_t*>(cf_ptr) : 0u;
            bool is_actual = (cf_vt == VA_HE_VT_ACTUAL_CF);
            bool is_stub   = (cf_vt == VA_HE_VT_STUB_CF);

            void* tm = get_team_fn(club, FM_TEAM_TYPE_SENIOR);
            int16_t cur_rep = is_plausible_ptr(tm)
                ? *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(tm) + 0x6Cu)
                : 5000;

            HistTakeoverClubState st{};
            st.has_actual_cf = is_actual;
            if (is_actual || is_stub) {
                uint8_t* cf = reinterpret_cast<uint8_t*>(cf_ptr);
                st.balance_gbp = *reinterpret_cast<const int32_t*>(cf + 0x04u);
                if (is_actual) {
                    st.sugar_daddy     = cf[0x0Cu];
                    st.rem_tb_gbp      = *reinterpret_cast<const int32_t*>(cf + 0x1Cu);
                    st.season_tb_gbp   = *reinterpret_cast<const int32_t*>(cf + 0x20u);
                    st.fin_status      = static_cast<int8_t>(cf[0x84u]);
                    st.wage_budget_gbp = *reinterpret_cast<const int32_t*>(cf + 0x88u);
                }
            }
            st.team_rep  = cur_rep;
            st.train_fac = cb[0xE0u];
            st.youth_fac = cb[0xE1u];

            int32_t old_bal = st.balance_gbp;
            int16_t old_rep = st.team_rep;
            hist_events_apply_takeover_pure(sp, st);

            // Commit mutated values safely under strict vtable guard!
            if (is_actual || is_stub) {
                uint8_t* cf = reinterpret_cast<uint8_t*>(cf_ptr);
                *reinterpret_cast<int32_t*>(cf + 0x04u) = st.balance_gbp;
                if (is_actual) {
                    cf[0x0Cu] = st.sugar_daddy;
                    *reinterpret_cast<int32_t*>(cf + 0x1Cu) = st.rem_tb_gbp;
                    *reinterpret_cast<int32_t*>(cf + 0x20u) = st.season_tb_gbp;
                    cf[0x84u] = static_cast<uint8_t>(st.fin_status);
                    *reinterpret_cast<int32_t*>(cf + 0x88u) = st.wage_budget_gbp;
                }
            }
            if (is_plausible_ptr(tm)) {
                *reinterpret_cast<int16_t*>(reinterpret_cast<uint8_t*>(tm) + 0x6Cu) = st.team_rep;
            }
            if (cb[0xE0u] < st.train_fac) cb[0xE0u] = st.train_fac;
            if (cb[0xEBu] < st.train_fac) cb[0xEBu] = st.train_fac;
            if (cb[0xE1u] < st.youth_fac) cb[0xE1u] = st.youth_fac;

            g_he_fired_takeover_mask |= (1u << sp.bit);
            g_he_takeovers_applied.fetch_add(1u, std::memory_order_relaxed);
            log_newgame_diag(
                "HIST_TAKEOVER: date=%04u-%02u-%02u club_uid=%d (%s) | cf=%s bal=%d->%d tb=%d wb=%d rep=%d->%d fac=%u/%u sd=%u",
                static_cast<unsigned>(c->cur_year), static_cast<unsigned>(c->cur_month), static_cast<unsigned>(c->cur_day),
                sp.club_uid, sp.label_en, is_actual ? "ACTUAL" : (is_stub ? "STUB" : "NONE"),
                old_bal, st.balance_gbp, st.season_tb_gbp, st.wage_budget_gbp,
                static_cast<int>(old_rep), static_cast<int>(st.team_rep),
                static_cast<unsigned>(st.train_fac), static_cast<unsigned>(st.youth_fac),
                static_cast<unsigned>(st.sugar_daddy));
        }
    }

    // B. Historical Club Renames (safe SI_STRING + DATABASE::on_name_changed, idempotent on Save/Load!)
    if (g_he_cfg.renames) {
        hist_events_init_rename_strings();
        auto assign_fn  = reinterpret_cast<FmStrAssignFn>(VA_FM_STR_ASSIGN);
        auto changed_fn = reinterpret_cast<DbOnNameChangedFn>(VA_DB_ON_NAME_CHANGED);

        for (int i = 0; i < HE_RENAME_COUNT; ++i) {
            const HistClubRenameSpec& sp = kHistClubRenames[i];
            const HistClubRenameSpec* latest = hist_events_latest_rename_for_club_pure(
                sp.club_uid, g_era.start_year, cur_ymd, true);
            if (latest != &sp) continue;

            void* club = hook_find_by_uid(reinterpret_cast<DbTable*>(club_db), nullptr, sp.club_uid);
            if (!is_plausible_ptr(club)) continue;

            uint8_t* cb = reinterpret_cast<uint8_t*>(club);
            bool mod = false;
            if (!fm_str_equals_wstr(cb + 0x20u, g_he_rn_long_data[i].wbuf))  { assign_fn(cb + 0x20u, &g_he_rn_long_str[i]);  mod = true; }
            if (!fm_str_equals_wstr(cb + 0x30u, g_he_rn_short_data[i].wbuf)) { assign_fn(cb + 0x30u, &g_he_rn_short_str[i]); mod = true; }
            if (mod) {
                changed_fn(reinterpret_cast<void*>(VA_DATABASE_INST), club);
            }
            bool newly_fired = ((g_he_fired_rename_mask & (1u << sp.bit)) == 0u);
            if (newly_fired || mod) {
                g_he_fired_rename_mask |= (1u << sp.bit);
                if (newly_fired) {
                    g_he_renames_applied.fetch_add(1u, std::memory_order_relaxed);
                    log_newgame_diag("HIST_CLUB_RENAME: date=%04u-%02u-%02u club_uid=%d (%s)",
                                     static_cast<unsigned>(c->cur_year), static_cast<unsigned>(c->cur_month),
                                     static_cast<unsigned>(c->cur_day), sp.club_uid, sp.label_en);
                }
            }
        }

        // C. Historical Competition Renames (safe display/short name ONLY, strictly idempotent!)
        DbTable* comp_db = *reinterpret_cast<DbTable**>(VA_COMP_DB_PTR);
        if (is_plausible_ptr(comp_db)) {
            for (int i = 0; i < HE_COMP_RENAME_COUNT; ++i) {
                const HistCompRenameSpec& sp = kHistCompRenames[i];
                const HistCompRenameSpec* active_sp = hist_events_resolve_comp_rename_pure(
                    sp.comp_uid, g_era.start_year, cur_ymd, true);
                if (active_sp != &sp) continue;

                void* comp = hook_find_by_uid(comp_db, nullptr, sp.comp_uid);
                if (!is_plausible_ptr(comp)) continue;

                uint8_t* cb = reinterpret_cast<uint8_t*>(comp);
                bool mod = false;
                if (!fm_str_equals_wstr(cb + 0x34u, g_he_cr_long_data[i].wbuf))  { assign_fn(cb + 0x34u, &g_he_cr_long_str[i]);  mod = true; }
                if (!fm_str_equals_wstr(cb + 0x24u, g_he_cr_short_data[i].wbuf)) { assign_fn(cb + 0x24u, &g_he_cr_short_str[i]); mod = true; }
                if (mod) {
                    changed_fn(reinterpret_cast<void*>(VA_DATABASE_INST), comp);
                    g_he_renames_applied.fetch_add(1u, std::memory_order_relaxed);
                    log_newgame_diag("HIST_COMP_RENAME: date=%04u-%02u-%02u comp_uid=%d (%s)",
                                     static_cast<unsigned>(c->cur_year), static_cast<unsigned>(c->cur_month),
                                     static_cast<unsigned>(c->cur_day), sp.comp_uid, sp.label_en);
                }
            }
        }
    }
}

static void hist_events_on_date_tick_live(uint16_t cur_year, uint8_t cur_month, uint8_t cur_day) {
    if (!g_in_fm2006_host || g_era.start_year >= 2024u || !g_he_cfg.enabled) return;
    HistEventsTickCtx ctx{ cur_year, cur_month, cur_day, false };
    run_guarded_call(&hist_events_tick_live_inner, &ctx);
}

static void hist_events_reapply_renames_live() {
    if (!g_in_fm2006_host || g_era.start_year >= 2024u || !g_he_cfg.enabled || !g_he_cfg.renames) return;
    uint16_t yr = 0u; uint8_t mon = 7u, day = 1u;
    era_get_live_date_clamped(&yr, &mon, &day);
    HistEventsTickCtx ctx{ yr, mon, day, true };
    run_guarded_call(&hist_events_tick_live_inner, &ctx);
}
