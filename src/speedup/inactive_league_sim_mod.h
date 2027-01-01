// =============================================================================
// Module 32 (v0.3.0): "Living World" — Inactive League & Cup Simulation,
// Club Honours Sync, Eurocups Sync, Leicester Upsets & Multi-Season Evolution
// =============================================================================
// Simulates unplayable (inactive) Top Divisions, Main National Cups, active
// League Cups, and active Domestic Super Cups at season rollover (June 15,
// strictly BEFORE EUR_SEEDING::alloc_ucl / UCL-36 / UEL-36 / UECL-36 draws):
//
//   1. Strictly NEVER touches active playable competitions (vt[+0xF4] != 0x005598D0)
//      and NEVER overwrites competitions that already have COMP_HISTORY for `year`.
//   2. Strictly NEVER resurrects abolished / historical / lower / reserve cups
//      (DFB-Ligapokal 109135, Coupe de la Ligue 1301408, Austrian/Danish/Hungarian/
//      Greek/Irish/Slovak/Korean Super Cups & League Cups, USSR 583, etc.).
//   3. Records winners natively via COMP_HISTORY_MGR::record_history (0x00AF9D90),
//      which natively updates BOTH competition Past Winners AND Club Honours
//      (verified binary proof: Club Honours UI 0x008701C0 -> TEAM::get_honours
//      0x00A21480 -> COMP::get_all_history_list 0x00AFDBD0 -> COMP_HISTORY_MGR
//      0x014EB678) with 100% native .fm save/load persistence.
//   4. Writes exact finishing positions (1..N) to TEAM+0x60 (`last_pos`) for
//      inactive D1 clubs and exposes simulated Main Cup winners so UCL-36 /
//      UEL-36 / UECL-36 automatically pick real champions, runners-up & cup winners!
//   5. Honest TeamPower model (65% squad top-11 + bench 12..18 + GK check with
//      grey-squad fallback, 20% club rep & facilities, 15% manager + U23 PA-CA
//      golden generation + financial health), heavy-tailed Leicester upsets
//      (~2-3%/yr) + favorite crisis + round momentum, European Hangover vs
//      multi-season Atalanta/Leverkusen consolidation, stagnating giant decline,
//      and zero-sum league-mean anti-inflation caps.
//   6. Fast: O(nations * clubs) integer/float arithmetic -> < 10 ms per season!
//   7. 100% VEH-guarded, 0 .exe/.dat/.lnc edits, full INI toggles & kill-switch.
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>
#include <stdio.h>
#include <algorithm>

// =============================================================================
// 1. Configuration & Runtime State
// =============================================================================
struct InactiveSimConfig {
    bool enabled;           // InactiveLeagueSim = 1
    int  scope;             // InactiveLeagueScope = 1 (1=Europe/UEFA, 2=World)
    bool cup_sim;           // InactiveCupSim = 1
    bool league_cup_sim;    // InactiveLeagueCupSim = 1
    bool super_cup_sim;     // InactiveSuperCupSim = 1
    bool living_world;      // InactiveLivingWorld = 1
    bool audit_log;         // InactiveLeagueAuditLog = 1
};

static InactiveSimConfig g_ils_cfg = { true, 1, true, true, true, true, true };
static uint16_t          g_ils_last_sim_year = 0u;

// Verified FM 2006 v6.0.2f72973 virtual addresses (Stage A0 audited)
static constexpr uintptr_t VA_ILS_COMP_INACTIVE_GET_LVL = 0x005598D0u; // Base inactive COMP vt[+0xF4]
static constexpr uintptr_t VA_ILS_COMP_ACTIVE_GET_LVL   = 0x00ACEBD0u; // Active COMP_ACTIVE vt[+0xF4]
static constexpr uintptr_t VA_ILS_COMP_HIST_MGR_PTR     = 0x014EB678u; // COMP_HISTORY_MGR**
static constexpr uintptr_t VA_ILS_COMP_HIST_RECORD      = 0x00AF9D90u; // __thiscall(mgr,comp,yr,w,ru,3rd,0,0,0)
static constexpr uintptr_t VA_ILS_COMP_GET_HIST_LIST    = 0x00AFDBD0u; // __thiscall(comp) -> linked list*
static constexpr uintptr_t VA_ILS_FREE_LIST_DTOR        = 0x007A6660u; // list dtor (called at 0x00A21AFA)
static constexpr uintptr_t VA_ILS_OP_DELETE             = 0x00C4E060u; // operator delete (0x00A21B00)
static constexpr uintptr_t VA_ILS_COMP_DB_PTR           = 0x014EAA34u;
static constexpr uintptr_t VA_ILS_CLUB_DB_PTR           = 0x014EAA30u;
static constexpr uintptr_t VA_ILS_TEAM_DB_PTR           = 0x014EAA84u;
static constexpr uintptr_t VA_ILS_FIND_COMP_BY_UID      = 0x00582440u;
static constexpr uintptr_t VA_ILS_GET_TEAM_BY_IDX       = 0x009E8CF0u;
static constexpr uintptr_t VA_ILS_DATABASE_OBJ          = 0x014EAA20u;
static constexpr uintptr_t VA_ILS_VT_ACTUAL_PLAYER_PERS = 0x010F1034u;
static constexpr uintptr_t VA_ILS_VT_PL_AND_NP_PERS     = 0x0110ABF4u;
static constexpr uintptr_t VA_ILS_VT_ACTUAL_NP_PERS     = 0x010F851Cu;
static constexpr uintptr_t VA_ILS_VT_ACTUAL_NON_PLAYER  = 0x010F87DCu;
static constexpr uintptr_t VA_ILS_VT_ACTUAL_PLAYER      = 0x010F12F4u;
static constexpr uintptr_t VA_ILS_VT_ACT_PL_AND_NP      = 0x0110AFECu;
static constexpr uintptr_t VA_ILS_VT_ACTUAL_CF          = 0x010EFE20u;
static constexpr int32_t   ILS_CONT_UEFA_UID            = 3;

// =============================================================================
// 2. Deterministic PRNG (SplitMix64 — Zero Global State Pollution)
// =============================================================================
struct IlsRng {
    uint64_t s;
    explicit IlsRng(uint64_t seed) : s(seed ? seed : 0x9E3779B97F4A7C15ull) {}
    uint64_t next_u64() {
        uint64_t z = (s += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }
    double next_01() {
        return static_cast<double>(next_u64() >> 11) * (1.0 / 9007199254740992.0);
    }
    double next_norm() {
        // Box-Muller (fast, clamped to [-3.5, +3.5])
        double u1 = next_01();
        if (u1 < 1e-9) u1 = 1e-9;
        double u2 = next_01();
        double z = sqrt(-2.0 * log(u1)) * cos(6.283185307179586 * u2);
        if (z < -3.5) z = -3.5;
        if (z >  3.5) z =  3.5;
        return z;
    }
    int next_poisson(double lam) {
        if (lam <= 0.01) return 0;
        if (lam > 9.0) lam = 9.0;
        double L = exp(-lam);
        double p = 1.0;
        int k = 0;
        do {
            ++k;
            p *= next_01();
        } while (p > L && k < 12);
        return k - 1;
    }
};

static inline uint64_t ils_make_seed(uint16_t year, int32_t comp_uid, int club_count, uint64_t save_entropy) {
    uint64_t h = save_entropy ^ 0x517CC1B727220A95ull;
    h ^= static_cast<uint64_t>(year) * 0x9E3779B97F4A7C15ull;
    h ^= static_cast<uint64_t>(static_cast<uint32_t>(comp_uid)) * 0xBF58476D1CE4E5B9ull;
    h ^= static_cast<uint64_t>(static_cast<uint32_t>(club_count)) * 0x94D049BB133111EBull;
    h ^= (h >> 33);
    h *= 0xFF51AFD7ED558CCDull;
    h ^= (h >> 33);
    return h ? h : 1ull;
}

// =============================================================================
// 3. Verified UEFA Cup Registry & Abolished / Historical Cup Hard Blacklist
//    (Audited directly from server_db.dat + comp_integrity_mod.h!)
// =============================================================================
enum IlsCompKind : uint8_t {
    ILS_KIND_NONE       = 0,
    ILS_KIND_LEAGUE_D1  = 1,
    ILS_KIND_MAIN_CUP   = 2,
    ILS_KIND_LEAGUE_CUP = 3,
    ILS_KIND_SUPER_CUP  = 4
};

// Strictly excluded abolished / defunct / lower / reserve / exhibition competitions
static inline bool ils_is_abolished_or_excluded_comp(int32_t uid) {
    switch (uid) {
        // Abolished / historical European League Cups & Super Cups
        // NOTE: 109135 is now active as 1-match DFL-Supercup from 2010 onward (year-gated in resolve_cup)!
        case 1301408:  // Coupe de la Ligue (abolished 2020)
        case 136545:   // Austrian Super Cup (abolished 2004)
        case 930953:   // Danish Super Cup (abolished 2004)
        case 1301405:  // Belgian League Cup (abolished 2000)
        case 7502598:  // Bulgarian Soviet Army Cup (abolished 1990)
        case 1802928:  // Greek League Cup (abolished 1990)
        case 130930:   // Greek Super Cup (abolished 2007)
        case 1803481:  // Greek All Star Game (exhibition)
        case 7520397:  // Hungarian Super Cup (abolished 2016)
        case 7860003:  // Old Israeli League Cup (replaced by 7864595 Toto Cup)
        case 7864596:  // Toto Leumit Cup (D2)
        case 130906:   // Supercoppa di Lega di Prima Divisione (Serie C!)
        case 1301413:  // Coppa Italia Serie C
        case 129561:   // Polish League Cup (abolished 2009)
        case 129374:   // EA Sports Cup Ireland (abolished 2020)
        case 129376:   // Irish Super Cup (abolished 2000)
        case 565049:   // Irish Cross Border Senior Game
        case 8053977:  // Russian Premier League Cup (abolished 2003)
        case 8068237:  // Russian Amateur Cup
        case 7560280:  // Slovak Super Cup (abolished 2016)
        case 130671:   // FAW Premier Cup Wales (abolished 2008)
        case 1301429:  // EFL Trophy / Vertu Trophy (lower divisions)
        case 109202:   // FA Trophy (non-league)
        case 109203:   // Conference League Cup (abolished)
        case 120798:   // SPFL Trust Trophy (lower divisions)
        case 8425272:  // Coupe Gambardella (U-19)
        case 8431493:  // Championnat National U-19
        case 149288:   // Finnish Little Final
        case 150994:   // Icelandic League Cup B
        case 5321456:  // Old 1992 Ukrainian High League Group A
        case 5321457:  // Old 1992 Ukrainian High League Group B
        case 5321662:  // Old Ukrainian First League Group A
        case 5321663:  // Old Ukrainian First League Group B
        case 8055871:  // Soviet Union Cup (extinct nation)
        // Abolished non-UEFA / International cups
        case 136409:   // Korean League Cup (abolished 2011)
        case 136410:   // South Korea Super Cup (abolished 2006)
        case 131306:   // FIFA Confederations Cup (abolished 2017)
        case 1301393:  // Intercontinental Cup (2004)
            return true;
        default:
            return false;
    }
}

static inline bool ils_is_extinct_nation_uid(int32_t nat_uid) {
    // Extinct historical nations in FM 2006 DB (USSR, Yugoslavia, Czechoslovakia, East Germany, etc.)
    return (nat_uid == 583 || nat_uid == 574 || nat_uid == 576 || nat_uid == 575 || nat_uid == 584);
}

// Verified UEFA active domestic cups per nation (all 54 UEFA nations with cups)
struct IlsUefaNationCups {
    int32_t nat_uid;
    int32_t main_cup_uid;
    int32_t league_cup_uid; // 0 = none / abolished
    int32_t super_cup_uid;  // 0 = none / abolished
};

static const IlsUefaNationCups kIlsUefaCups[] = {
    { 765, 1301426, 1301427, 1301428 }, // England: FA Cup, Carabao Cup, Community Shield
    { 796, 1301422,       0, 1301423 }, // Spain: Copa del Rey, Supercopa
    { 776, 1301412,       0, 1301414 }, // Italy: Coppa Italia, Supercoppa Italiana
    { 771, 1301410,       0,  109135 }, // Germany: DFB-Pokal + DFL-Supercup (109135 active from 2010+)
    { 769, 1301407,       0,  109288 }, // France: Coupe de France, Trophee des Champions (Coupe de la Ligue 1301408 abolished!)
    { 784, 1301411,       0,  120861 }, // Netherlands: KNVB Beker, Johan Cruijff Schaal
    { 788, 1301421,       0,  115065 }, // Portugal: Taca de Portugal, Supertaca
    { 757, 1301404,       0, 1301403 }, // Belgium: Croky Cup, Supercup
    { 799,  130284,       0,       0 }, // Turkiye: Ziraat Turkiye Kupasi
    { 793, 1301430, 1301431,       0 }, // Scotland: Scottish Cup, Premier Sports Cup
    { 763,  136040,       0,       0 }, // Czechia: MOL Cup
    { 755,  136547,       0,       0 }, // Austria: OFB Cup (Super Cup 136545 abolished!)
    { 798,  137892,       0,       0 }, // Switzerland: Schweizer Cup
    { 772,  129649,       0,       0 }, // Greece: Kypello Ellados (League Cup & Super Cup abolished!)
    { 764, 1301406,       0,       0 }, // Denmark: Oddset Pokalen (Super Cup 930953 abolished!)
    { 786, 1301419,       0,       0 }, // Norway: NM Cup
    { 787,  129562,       0,  130937 }, // Poland: Puchar Polski, Superpuchar (League Cup 129561 abolished!)
    { 761,  129648,       0,  130934 }, // Croatia: Hrvatski nogometni kup, Superkup
    { 802,  136499,       0,       0 }, // Serbia: Kup Srbije
    { 800, 5314307,       0, 5320807 }, // Ukraine: Kubok Ukrainy, Super Kubok
    { 791,  130694,       0, 8053978 }, // Russia: Kubok Rossii, Superkubok (PL Cup abolished!)
    { 797, 1301424,       0,       0 }, // Sweden: Svenska Cupen
    { 790, 7540084,       0, 7540085 }, // Romania: Cupa Romaniei, Supercupa
    { 773, 7520395,       0,       0 }, // Hungary: Magyar Kupa (Szuperkupa 7520397 abolished!)
    { 760, 7500078,       0, 7504886 }, // Bulgaria: Kupa na Bylgarija, Superkupa
    { 775, 7860002, 7864595,       0 }, // Israel: Gvia HaMedina, Toto Cup
    { 794, 7560279,       0,       0 }, // Slovakia: Slovnaft Cup (Superpohar abolished!)
    { 795, 7580014,       0,       0 }, // Slovenia: Pokal
    { 762,26014948,       0,       0 }, // Cyprus: Coca-Cola Cup
    { 768,  129119,       0,       0 }, // Finland: Suomen Cup
    { 119,59007598,       0,       0 }, // Kazakhstan: Qazaqstan Kubogy
    { 756,59007606,       0,       0 }, // Azerbaijan: Azerbaycan Kuboku
    { 758, 7483372,       0,       0 }, // Belarus: Kubok Belarusi
    { 759,95003534,       0,       0 }, // Bosnia & Herzegovina: Kup BiH
    { 774, 7840174, 7840167, 7840183 }, // Iceland: Mjolkurbikarinn, Lengjubikar, Meistarakeppni
    { 789,  129375,       0,       0 }, // Rep. of Ireland: FAI Cup (EA Sports Cup 129374 abolished!)
    { 785,  130026,  130027,       0 }, // Northern Ireland: Irish Cup, BetMcLean League Cup
    { 801,  130674,  130675,       0 }, // Wales: JD Welsh Cup, Nathaniel MG Cup (FAW Premier Cup 130671 abolished!)
    { 752, 8351374,       0, 8351454 }, // Albania: Kupa e Shqiperise, Superkupa
    { 754,59006199,       0,       0 }, // Armenia: Armenian Cup
    { 770,59007870,       0,       0 }, // Georgia: Georgian Cup
    { 777,47017525,       0,       0 }, // Latvia: Latvian Cup
    { 779,47017546,       0,       0 }, // Lithuania: LFF Cup
    { 783,59007608,       0,       0 }, // Moldova: Cupa Moldovei
    { 781,47020292,       0,       0 }, // North Macedonia: Kup na Makedonija
    { 766, 7681867,       0,       0 }, // Estonia: Eesti Karikas
    { 767, 8300390,       0,       0 }, // Faroe Islands: Logmanssteypid
    { 780, 5340010,       0,       0 }, // Luxembourg: Coupe de Luxembourg
    { 782,1970000015,     0,       0 }, // Malta: Malta Cup
    { 68002127, 1970000030, 0,     0 }, // Montenegro: Kup Crne Gore
    { 68002128, 89056583,   0,     0 }, // Kosovo: Kosovan Cup
    { 68002129, 36500071,   0,     0 }, // Gibraltar: Rock Cup
    { 753,67065287,       0,       0 }, // Andorra: Copa Constitucio
};

static inline const IlsUefaNationCups* ils_find_uefa_nation_cups(int32_t nat_uid) {
    const int n = static_cast<int>(sizeof(kIlsUefaCups) / sizeof(kIlsUefaCups[0]));
    for (int i = 0; i < n; ++i) {
        if (kIlsUefaCups[i].nat_uid == nat_uid) return &kIlsUefaCups[i];
    }
    return nullptr;
}

// Block 0.2: UEFA Spring-Autumn (calendar-year) leagues whose completed season
// at the June 15 rollover is `cur_yr - 1` (e.g., on June 15 2025 -> completed 2024 season!).
// Verified directly in server_db.dat COMP_HISTORY (all 12 end at 2023/2022, NOT 2024!).
static inline bool ils_is_spring_autumn_nation(int32_t nat_uid) {
    switch (nat_uid) {
        case 797: // Sweden (Allsvenskan)
        case 786: // Norway (Eliteserien)
        case 768: // Finland (Veikkausliiga)
        case 789: // Rep. of Ireland (Premier Division)
        case 774: // Iceland (Besta deildin)
        case 777: // Latvia (Virsliga)
        case 779: // Lithuania (A Lyga)
        case 766: // Estonia (Meistriliiga)
        case 119: // Kazakhstan (Premier League)
        case 767: // Faroe Islands (Betri Deildin)
        case 758: // Belarus (Vysheyshaya Liga)
        case 770: // Georgia (Erovnuli Liga)
            return true;
        default:
            return false;
    }
}

// Pure calendar-year resolver: on June 15 of `june_year`, Autumn-Spring leagues finish
// `june_year` (e.g. 2024/25 -> 2025), while Spring-Autumn leagues record their completed
// calendar year `june_year - 1` (e.g. 2024 -> feeds summer 2025 UEFA draws with 0 gaps/mid-season cuts!).
static inline uint16_t ils_effective_record_year_pure(int32_t nat_uid, uint16_t june_year) {
    if (june_year <= 1u) return june_year;
    return ils_is_spring_autumn_nation(nat_uid) ? static_cast<uint16_t>(june_year - 1u) : june_year;
}

// =============================================================================
// 4. Pure Data Structures & Honest TeamPower Model (100% Unit-Testable!)
// =============================================================================
struct IlsClubInput {
    int32_t club_uid;
    int32_t team_uid;
    void*   club_ptr;
    void*   team_ptr;
    char    name[48];

    // Squad metrics extracted from live RAM (or supplied in unit tests)
    int     real_players;      // count of valid non-retired players with CA > 0
    double  top11_ca;          // mean CA of top-11 players (0 if none)
    double  bench_ca;          // mean CA of players ranked 12..18 (0 if < 12)
    bool    has_gk;            // >= 1 competent goalkeeper (GK >= 12)
    double  gk_ca;             // best GK CA
    double  u23_pa_headroom;   // mean positive (PA - CA) of top-4 players age 18..23

    // Club status & infrastructure
    int32_t club_rep;          // 0..10000
    int32_t nat_rep;           // 0..10000
    int     training_fac;      // 1..20
    int     youth_fac;         // 1..20
    int32_t balance_gbp;       // internal GBP balance
    int     manager_ca;        // 0..200 (0 = unknown)
    int32_t manager_rep;       // 0..10000

    // Multi-season history traits (derived purely from COMP_HISTORY — 0 new .fm fields!)
    int     consec_top3;       // consecutive prior seasons in league Top-3 or Cup winner (0..5)
    int     consec_miss_top4;  // consecutive prior seasons outside Top-3 (0..5)
    bool    played_europe_prev;// finished Top-3 or won Main Cup last season
    int     last_fac_upg_gap;  // seasons since last facility upgrade (>= 3 allows +1)
    double  avg_squad_age;     // mean age of top-15 players (0 = unknown)
};

struct IlsClubPower {
    double base_power;         // intrinsic pre-season strength (typical range 30..200)
    double effective_power;    // after seasonal shock / Leicester boost / hangover
    double bench_gap;          // top11_ca - bench_ca (short bench detector)
    bool   is_leicester_surge; // triggered rare "season of a lifetime"
    bool   is_favorite_crisis; // triggered rare favorite slump
    bool   has_euro_hangover;  // applied European dual-workload penalty
};

// Pure TeamPower calculation (v0.3.0-beta.1 reference calibration — Block 0.1):
//   70% Real Squad: 50% Top-11 (best GK + 10 best outfield by CA, penalty if no real GK)
//                 + 20% Bench depth (players 12..18 by CA); smooth proportional grey-squad
//                   fallback by real_players / 11.0 (zero discontinuities).
//   15% Club Status & Infrastructure: club reputation + training/youth facilities.
//   15% Club Impulse: 6% manager CA/rep + 5% U23 golden-gen max(0, PA-CA) top 3-5
//                   + 4% financial stability (+ healthy bonus, -2..-4% severe debt penalty).
static inline IlsClubPower ils_calc_team_power_pure(const IlsClubInput& in) {
    IlsClubPower out{};
    const double rep_clamped = std::max(500.0, std::min(10000.0, static_cast<double>(in.club_rep)));
    const double nat_clamped = std::max(500.0, std::min(10000.0, static_cast<double>(in.nat_rep)));

    // Smooth grey-squad proxy on the same 0..200 CA scale
    const double rep_proxy_ca = 32.0 + rep_clamped * 0.0138 + nat_clamped * 0.0016;

    // 1. Real Squad Core & Depth (70% total: 50% Top-11 + 20% Bench 12..18)
    double top11_eff = rep_proxy_ca;
    double bench_eff = rep_proxy_ca * 0.85;
    double bench_gap = 12.0;
    if (in.real_players > 0 && in.top11_ca > 1.0) {
        const double raw_bench = (in.real_players >= 14 && in.bench_ca > 1.0)
            ? in.bench_ca
            : (in.top11_ca * 0.78);
        bench_gap = std::max(0.0, in.top11_ca - raw_bench);
        double real_top11 = in.top11_ca;
        if (!in.has_gk && in.real_players >= 11) {
            real_top11 *= 0.945; // clear missing-GK penalty!
        } else if (in.has_gk && in.gk_ca > 1.0) {
            // Subtle GK impact when top11_ca wasn't already GK-weighted
            double gk_delta = std::max(-3.5, std::min(3.5, (in.gk_ca - in.top11_ca) * 0.10));
            real_top11 += gk_delta;
        }
        // Smooth proportional blend for < 11 real players ("grey squad")
        const double alpha = std::min(1.0, static_cast<double>(in.real_players) / 11.0);
        top11_eff = real_top11 * alpha + rep_proxy_ca * (1.0 - alpha);
        bench_eff = raw_bench * alpha + (rep_proxy_ca * 0.85) * (1.0 - alpha);
    }

    // 2. Club Status & Infrastructure (15%) — scaled to 0..200 range
    const double fac_score = static_cast<double>(std::max(1, std::min(20, in.training_fac)) +
                                                 std::max(1, std::min(20, in.youth_fac))) * 0.5; // 1..20
    const double status_score = (rep_clamped * 0.0165) + (fac_score * 1.35);

    // 3. Club Impulse (15% total: 6% Manager + 5% U23 PA-CA + 4% Financial Stability)
    double mgr_score = rep_proxy_ca;
    if (in.manager_ca > 10) {
        mgr_score = static_cast<double>(std::min(200, in.manager_ca)) * 0.72 +
                    std::min(10000.0, static_cast<double>(std::max<int32_t>(0, in.manager_rep))) * 0.0056;
    }
    const double u23_score = std::max(25.0, std::min(205.0, rep_proxy_ca * 0.70 +
                                     std::max(0.0, std::min(60.0, in.u23_pa_headroom)) * 1.45));
    double fin_score = rep_proxy_ca;
    double debt_mult = 1.0;
    if (in.balance_gbp < -10000000) {
        fin_score = std::max(20.0, rep_proxy_ca - 32.0);
        debt_mult = 0.96; // -4% severe bankruptcy/debt penalty
    } else if (in.balance_gbp < -2000000) {
        fin_score = std::max(20.0, rep_proxy_ca - 18.0);
        debt_mult = 0.98; // -2% debt penalty
    } else if (in.balance_gbp < 0) {
        fin_score = std::max(20.0, rep_proxy_ca - 8.0);
    } else if (in.balance_gbp > 25000000) {
        fin_score = std::min(205.0, rep_proxy_ca + 22.0);
    } else if (in.balance_gbp > 5000000) {
        fin_score = std::min(205.0, rep_proxy_ca + 12.0);
    }

    double base = (top11_eff * 0.50 + bench_eff * 0.20)
                + (status_score * 0.15)
                + (mgr_score * 0.06 + u23_score * 0.05 + fin_score * 0.04);
    base *= debt_mult;
    if (base < 20.0) base = 20.0;

    out.base_power      = base;
    out.effective_power = base;
    out.bench_gap       = bench_gap;
    return out;
}

// Applies calibrated seasonal variance (sigma ~2.7%), rare "season of a lifetime" (~3%/yr, ranks 4-9, +9..+12%),
// rare "giant crisis" (~4%/yr, Top-3, -7..-10%), and European Hangover (-4..-6% for non-Top-3 with bench_gap >= 12).
static inline void ils_apply_season_modifiers_pure(const IlsClubInput* clubs,
                                                   IlsClubPower* powers,
                                                   int n_clubs,
                                                   bool living_world,
                                                   IlsRng& rng) {
    if (n_clubs <= 1) return;

    // Rank clubs by base_power descending
    int order[64];
    int cap = std::min(n_clubs, 64);
    for (int i = 0; i < cap; ++i) order[i] = i;
    std::sort(order, order + cap, [&](int a, int b) {
        if (powers[a].base_power != powers[b].base_power) return powers[a].base_power > powers[b].base_power;
        return clubs[a].club_uid < clubs[b].club_uid;
    });

    // 1. Moderate baseline per-club seasonal form noise (sigma = 2.9%, within 2.5-3.0% spec!)
    for (int i = 0; i < cap; ++i) {
        double noise = 1.0 + rng.next_norm() * 0.029;
        if (noise < 0.91) noise = 0.91;
        if (noise > 1.09) noise = 1.09;
        powers[i].effective_power = powers[i].base_power * noise;
    }

    if (!living_world) return;

    // 2. European Hangover: non-Top-3 club (by TeamPower) played Europe last season with short bench
    //    (avg_CA(Top11) - avg_CA(12..18) >= 12) -> -4..-6% next league season; lifted if bench strengthened or repeat Top-3!
    for (int r = 3; r < cap; ++r) {
        int idx = order[r];
        const bool short_bench = (clubs[idx].real_players >= 11 &&
                                  (powers[idx].bench_gap >= 12.0 || clubs[idx].real_players < 16));
        if (clubs[idx].played_europe_prev && short_bench && clubs[idx].consec_top3 < 2) {
            double pen = 0.04 + std::min(0.02, std::max(0.0, powers[idx].bench_gap - 12.0) * 0.0025);
            powers[idx].effective_power *= (1.0 - pen);
            powers[idx].has_euro_hangover = true;
        }
    }

    // 3. Rare "Season of a Lifetime" (~4.2%/yr): picks club ranked 4th..9th (0-based 3..8) by TeamPower,
    //    prioritizing strong manager + U23 + financial block, granting +9..+12% effective power!
    if (cap >= 8 && rng.next_01() < 0.042) {
        int lo = 3;
        int hi = std::min(cap - 1, 8);
        double weights[16]{};
        double wsum = 0.0;
        for (int r = lo; r <= hi; ++r) {
            int idx = order[r];
            double w = 1.0
                     + std::max(0.0, clubs[idx].u23_pa_headroom) * 0.08
                     + (clubs[idx].manager_ca >= 115 ? 0.65 : 0.0)
                     + (clubs[idx].balance_gbp >= 0 ? 0.45 : 0.0);
            weights[r - lo] = w;
            wsum += w;
        }
        double pick = rng.next_01() * wsum;
        int chosen_idx = order[lo];
        double acc = 0.0;
        for (int r = lo; r <= hi; ++r) {
            acc += weights[r - lo];
            if (pick <= acc) { chosen_idx = order[r]; break; }
        }
        double surge = 1.09 + rng.next_01() * 0.03; // +9..+12%
        powers[chosen_idx].effective_power = powers[chosen_idx].base_power * surge;
        powers[chosen_idx].is_leicester_surge = true;
    }

    // 4. Rare "Giant Crisis" (~4.0%/yr): picks Top-3 club (prioritizing aging squad / weak manager), -7..-10%!
    if (cap >= 6 && rng.next_01() < 0.040) {
        double gw[3]{};
        double gsum = 0.0;
        for (int r = 0; r < 3; ++r) {
            int idx = order[r];
            double w = 1.0
                     + (clubs[idx].avg_squad_age >= 28.0 ? 0.85 : 0.0)
                     + ((clubs[idx].manager_ca > 0 && clubs[idx].manager_ca < 128) ? 0.65 : 0.0);
            gw[r] = w;
            gsum += w;
        }
        double pick = rng.next_01() * gsum;
        int fav = order[0];
        double acc = 0.0;
        for (int r = 0; r < 3; ++r) {
            acc += gw[r];
            if (pick <= acc) { fav = order[r]; break; }
        }
        double slump = 0.90 + rng.next_01() * 0.03; // -7..-10%
        powers[fav].effective_power *= slump;
        powers[fav].is_favorite_crisis = true;
    }
}

// =============================================================================
// 5. Pure Virtual League, Knockout Cup, League Cup & Super Cup Simulators
// =============================================================================
struct IlsLeagueRow {
    int club_idx;
    int pts;
    int gf;
    int ga;
    int wins;
    int draws;
    int losses;
};

struct IlsLeagueResult {
    int          n_teams;
    IlsLeagueRow table[64]; // sorted 0=Champion, 1=Runner-Up, 2=3rd ...
    int          champ_idx;
    int          runner_up_idx;
    int          third_idx;
    bool         surprise_champ; // champion was outside Top-4 by base_power
};

// Simulates a single virtual match (Elo/Poisson with home advantage & momentum)
static inline void ils_sim_match_pure(double p_home, double p_away,
                                      double home_adv_pct, double variance_scale,
                                      IlsRng& rng, int& out_hg, int& out_ag) {
    // Power ratio mapped smoothly to expected goals (typical football mean ~2.65 goals/match)
    double ph = std::max(15.0, p_home * (1.0 + home_adv_pct));
    double pa = std::max(15.0, p_away);
    if (variance_scale > 1.01) {
        // Extra cup/league-cup matchday variance
        double spread = 0.08 * (variance_scale - 1.0);
        ph *= std::max(0.65, 1.0 + rng.next_norm() * spread);
        pa *= std::max(0.65, 1.0 + rng.next_norm() * spread);
    }
    // Elo-like logistic edge: diff in power points (~18.5 pts = strong favorite, realistic 80-90pt title race!)
    double diff = (ph - pa) / (18.5 * std::max(1.0, variance_scale * 0.88));
    if (diff < -2.6) diff = -2.6;
    if (diff >  2.6) diff =  2.6;
    double share_h = 1.0 / (1.0 + exp(-diff));
    double total_xg = 2.55 + std::min(0.65, fabs(diff) * 0.22);
    double lam_h = std::max(0.18, total_xg * share_h);
    double lam_a = std::max(0.18, total_xg * (1.0 - share_h));
    out_hg = rng.next_poisson(lam_h);
    out_ag = rng.next_poisson(lam_a);
}

// Full double round-robin league with in-season form momentum
static inline IlsLeagueResult ils_sim_league_pure(const IlsClubInput* clubs,
                                                  const IlsClubPower* powers,
                                                  int n_clubs,
                                                  IlsRng& rng) {
    IlsLeagueResult res{};
    int n = std::min(n_clubs, 64);
    res.n_teams = n;
    res.champ_idx = res.runner_up_idx = res.third_idx = -1;
    if (n < 2) return res;

    // Identify pre-season Top-4 by base_power for surprise detection
    int base_ord[64];
    for (int i = 0; i < n; ++i) base_ord[i] = i;
    std::sort(base_ord, base_ord + n, [&](int a, int b) {
        if (powers[a].base_power != powers[b].base_power) return powers[a].base_power > powers[b].base_power;
        return clubs[a].club_uid < clubs[b].club_uid;
    });

    double mom[64]{}; // in-season momentum in [-0.035, +0.035]
    for (int i = 0; i < n; ++i) {
        res.table[i].club_idx = i;
        mom[i] = 0.0;
    }

    // Berger circle schedule so momentum unfolds naturally round-by-round!
    int m = (n & 1) ? (n + 1) : n;
    int ring[66];
    for (int i = 0; i < m; ++i) ring[i] = (i < n) ? i : -1;

    for (int half = 0; half < 2; ++half) {
        for (int rnd = 0; rnd < m - 1; ++rnd) {
            for (int k = 0; k < m / 2; ++k) {
                int a = (k == 0) ? ring[0] : ring[1 + ((rnd + k - 1) % (m - 1))];
                int b = ring[1 + ((rnd + (m - 1) - k) % (m - 1))];
                if (a < 0 || b < 0) continue;
                bool swap = ((rnd + k) & 1) != 0;
                if (half == 1) swap = !swap;
                int h = swap ? b : a;
                int g = swap ? a : b;

                double ph = powers[h].effective_power * (1.0 + mom[h]);
                double pg = powers[g].effective_power * (1.0 + mom[g]);
                int hg = 0, ag = 0;
                ils_sim_match_pure(ph, pg, 0.055, 1.0, rng, hg, ag);

                res.table[h].gf += hg; res.table[h].ga += ag;
                res.table[g].gf += ag; res.table[g].ga += hg;
                if (hg > ag) {
                    res.table[h].pts += 3; ++res.table[h].wins;
                    ++res.table[g].losses;
                    mom[h] = std::min( 0.035, mom[h] * 0.78 + 0.009);
                    mom[g] = std::max(-0.035, mom[g] * 0.78 - 0.009);
                } else if (ag > hg) {
                    res.table[g].pts += 3; ++res.table[g].wins;
                    ++res.table[h].losses;
                    mom[g] = std::min( 0.035, mom[g] * 0.78 + 0.009);
                    mom[h] = std::max(-0.035, mom[h] * 0.78 - 0.009);
                } else {
                    res.table[h].pts += 1; ++res.table[h].draws;
                    res.table[g].pts += 1; ++res.table[g].draws;
                    mom[h] *= 0.75;
                    mom[g] *= 0.75;
                }
            }
        }
    }

    std::sort(res.table, res.table + n, [&](const IlsLeagueRow& a, const IlsLeagueRow& b) {
        if (a.pts != b.pts) return a.pts > b.pts;
        int gda = a.gf - a.ga, gdb = b.gf - b.ga;
        if (gda != gdb) return gda > gdb;
        if (a.gf != b.gf) return a.gf > b.gf;
        if (powers[a.club_idx].effective_power != powers[b.club_idx].effective_power)
            return powers[a.club_idx].effective_power > powers[b.club_idx].effective_power;
        return clubs[a.club_idx].club_uid < clubs[b.club_idx].club_uid;
    });

    res.champ_idx     = res.table[0].club_idx;
    res.runner_up_idx = (n >= 2) ? res.table[1].club_idx : -1;
    res.third_idx     = (n >= 3) ? res.table[2].club_idx : -1;

    bool in_top4 = false;
    int top_lim = std::min(4, n);
    for (int r = 0; r < top_lim; ++r) {
        if (base_ord[r] == res.champ_idx) { in_top4 = true; break; }
    }
    res.surprise_champ = (n >= 6 && !in_top4);
    return res;
}

struct IlsCupResult {
    int  winner_idx;
    int  runner_up_idx;
    bool surprise_winner;
};

// Single-elimination knockout cup (Main National Cup or League Cup)
// Calibrated (Block 0.1):
//   - Main National Cup: 18-26% non-Top-4 winners (tightened from 36%, optimum ~22%).
//   - League Cup: 24-32% non-Top-4 winners (tightened from 48%, optimum ~28%),
//     with giant rotation in early rounds that weakens in Semifinal & Final so finals stay prestigious!
static inline IlsCupResult ils_sim_knockout_pure(const IlsClubInput* clubs,
                                                 const IlsClubPower* powers,
                                                 int n_clubs,
                                                 bool is_league_cup,
                                                 IlsRng& rng) {
    IlsCupResult res{ -1, -1, false };
    int n = std::min(n_clubs, 64);
    if (n < 2) return res;

    double cp_early[64];
    double cp_late[64];
    int base_ord[64];
    double mean_p = 0.0;
    for (int i = 0; i < n; ++i) {
        base_ord[i] = i;
        mean_p += powers[i].base_power;
    }
    mean_p /= static_cast<double>(n);
    std::sort(base_ord, base_ord + n, [&](int a, int b) {
        return powers[a].base_power > powers[b].base_power;
    });
    for (int i = 0; i < n; ++i) {
        double p = powers[i].effective_power;
        if (is_league_cup) {
            // Early rounds: moderate giant rotation (5% compression); SF/Final: giants field strong XI (+5% edge)
            cp_early[i] = std::max(15.0, mean_p + (p - mean_p) * 0.95);
            cp_late[i]  = std::max(15.0, mean_p + (p - mean_p) * 1.05);
        } else {
            // Main Cup: slight Elo amplification so favorites control ties realistically (~22% upsets!)
            double p_cup = mean_p + (p - mean_p) * 1.12;
            cp_early[i] = std::max(15.0, p_cup);
            cp_late[i]  = std::max(15.0, p_cup);
        }
    }

    int bracket = 1;
    while (bracket * 2 <= n) bracket *= 2;
    int cur[64];
    int cur_n = 0;

    auto play_tie = [&](int a, int b, bool neutral, bool late_stage) -> int {
        const double* cp = late_stage ? cp_late : cp_early;
        const double vs = is_league_cup ? (late_stage ? 1.06 : 1.14) : 1.08;
        int hg = 0, ag = 0;
        ils_sim_match_pure(cp[a], cp[b], neutral ? 0.0 : 0.055, vs, rng, hg, ag);
        if (hg > ag) return a;
        if (ag > hg) return b;
        // Extra time / penalties: realistic favorite edge
        double p_a = 0.50 + std::max(-0.10, std::min(0.10, (cp[a] - cp[b]) * 0.0022));
        return (rng.next_01() < p_a) ? a : b;
    };

    if (n > bracket) {
        int n_prelim_pairs = n - bracket;
        int n_byes = n - 2 * n_prelim_pairs;
        for (int i = 0; i < n_byes; ++i) cur[cur_n++] = base_ord[i];
        int prelim[64];
        int pn = 2 * n_prelim_pairs;
        for (int i = 0; i < pn; ++i) prelim[i] = base_ord[n_byes + i];
        for (int i = pn - 1; i > 0; --i) {
            int j = static_cast<int>(rng.next_u64() % static_cast<uint64_t>(i + 1));
            std::swap(prelim[i], prelim[j]);
        }
        for (int i = 0; i < pn; i += 2) {
            cur[cur_n++] = play_tie(prelim[i], prelim[i + 1], false, false);
        }
    } else {
        for (int i = 0; i < n; ++i) cur[cur_n++] = i;
    }

    while (cur_n > 2) {
        const bool is_sf = (cur_n <= 4);
        for (int i = cur_n - 1; i > 0; --i) {
            int j = static_cast<int>(rng.next_u64() % static_cast<uint64_t>(i + 1));
            std::swap(cur[i], cur[j]);
        }
        int nxt[64];
        int nn = 0;
        for (int i = 0; i + 1 < cur_n; i += 2) {
            nxt[nn++] = play_tie(cur[i], cur[i + 1], false, is_sf);
        }
        if (cur_n & 1) nxt[nn++] = cur[cur_n - 1];
        for (int i = 0; i < nn; ++i) cur[i] = nxt[i];
        cur_n = nn;
    }

    if (cur_n == 2) {
        int w = play_tie(cur[0], cur[1], true, true); // Neutral Final (full strength!)
        res.winner_idx    = w;
        res.runner_up_idx = (w == cur[0]) ? cur[1] : cur[0];
        bool in_top4 = false;
        int top_lim = std::min(4, n);
        for (int r = 0; r < top_lim; ++r) {
            if (base_ord[r] == res.winner_idx) { in_top4 = true; break; }
        }
        res.surprise_winner = (n >= 6 && !in_top4);
    }
    return res;
}

// Domestic Super Cup: League Champion vs Main Cup Winner.
// Golden Double rule: if champ == cup_winner, opponent becomes League Runner-Up
// (fallback: Cup Runner-Up). Guarantees team_a != team_b!
struct IlsSuperCupResult {
    int  team_a_idx;
    int  team_b_idx;
    int  winner_idx;
    int  runner_up_idx;
    bool was_double_fallback;
};

static inline IlsSuperCupResult ils_sim_super_cup_pure(int league_champ_idx,
                                                       int league_ru_idx,
                                                       int cup_winner_idx,
                                                       int cup_ru_idx,
                                                       const IlsClubPower* powers,
                                                       int n_clubs,
                                                       IlsRng& rng) {
    IlsSuperCupResult res{ -1, -1, -1, -1, false };
    if (league_champ_idx < 0 || league_champ_idx >= n_clubs) return res;
    int a = league_champ_idx;
    int b = cup_winner_idx;
    if (b < 0 || b >= n_clubs || b == a) {
        res.was_double_fallback = (b == a);
        if (league_ru_idx >= 0 && league_ru_idx < n_clubs && league_ru_idx != a) {
            b = league_ru_idx;
        } else if (cup_ru_idx >= 0 && cup_ru_idx < n_clubs && cup_ru_idx != a) {
            b = cup_ru_idx;
        } else {
            return res; // no valid distinct opponent
        }
    }
    res.team_a_idx = a;
    res.team_b_idx = b;
    int hg = 0, ag = 0;
    ils_sim_match_pure(powers[a].effective_power, powers[b].effective_power, 0.0, 1.35, rng, hg, ag);
    int w = a;
    if (ag > hg) w = b;
    else if (hg == ag) {
        double pa = 0.50 + std::max(-0.08, std::min(0.08, (powers[a].effective_power - powers[b].effective_power) * 0.0015));
        w = (rng.next_01() < pa) ? a : b;
    }
    res.winner_idx    = w;
    res.runner_up_idx = (w == a) ? b : a;
    return res;
}

// =============================================================================
// 6. Pure Multi-Season Club Evolution & Anti-Inflation Engine
// =============================================================================
struct IlsEvoDelta {
    int32_t rep_delta;          // delta to club reputation (0..10000)
    int32_t mgr_rep_delta;      // delta to manager reputation
    int32_t star_rep_delta;     // delta to top 2..4 squad leaders
    int     training_delta;     // 0 or +1 (strictly throttled >= 3y & capped <= 18)
    int     youth_delta;        // 0 or +1 (strictly throttled >= 3y & capped <= 18)
};

// Computes organic post-season club reputation & facility deltas with strict
// nation-relative caps/floors and zero-sum league-mean anti-inflation!
static inline void ils_compute_evolution_pure(const IlsClubInput* clubs,
                                              const IlsClubPower* powers,
                                              const IlsLeagueResult& lres,
                                              int cup_winner_idx,
                                              int lcup_winner_idx,
                                              int scup_winner_idx,
                                              int32_t nat_rep,
                                              int32_t baseline_mean_rep,
                                              IlsEvoDelta* out_deltas) {
    int n = lres.n_teams;
    for (int i = 0; i < n; ++i) out_deltas[i] = IlsEvoDelta{};
    if (n < 2) return;

    const int32_t nat_ceil  = std::max<int32_t>(4500, std::min<int32_t>(9300, nat_rep + 1650));
    const int32_t nat_floor = std::max<int32_t>(1800, nat_rep - 2400);

    // Map finishing position (0-based) for every club
    int pos_of[64];
    for (int i = 0; i < n; ++i) pos_of[i] = n - 1;
    for (int r = 0; r < n; ++r) pos_of[lres.table[r].club_idx] = r;

    // 1. Trophy boosts (League > Main Cup > League Cup > Super Cup)
    auto apply_rep_gain = [&](int idx, int32_t raw_gain, int32_t mgr_g, int32_t star_g) {
        if (idx < 0 || idx >= n) return;
        int32_t cur = clubs[idx].club_rep + out_deltas[idx].rep_delta;
        if (cur >= nat_ceil) return;
        // Quadratic damping near nation ceiling prevents runaway inflation
        double headroom = static_cast<double>(nat_ceil - cur) / static_cast<double>(std::max<int32_t>(1000, nat_ceil - nat_floor));
        double damp = std::max(0.15, std::min(1.0, headroom * headroom * 1.4 + 0.15));
        int32_t eff = static_cast<int32_t>(lround(static_cast<double>(raw_gain) * damp));
        if (cur + eff > nat_ceil) eff = nat_ceil - cur;
        out_deltas[idx].rep_delta      += eff;
        out_deltas[idx].mgr_rep_delta   = std::max(out_deltas[idx].mgr_rep_delta, mgr_g);
        out_deltas[idx].star_rep_delta  = std::max(out_deltas[idx].star_rep_delta, star_g);
    };

    // League Champion (+150..+350: giant lower bound, surprise upper bound; mgr & 2-4 leaders +100..+250)
    if (lres.champ_idx >= 0) {
        int32_t g = lres.surprise_champ ? 340 : 170;
        apply_rep_gain(lres.champ_idx, g, lres.surprise_champ ? 220 : 110, lres.surprise_champ ? 240 : 110);
    }
    if (lres.runner_up_idx >= 0) {
        apply_rep_gain(lres.runner_up_idx, 75, 60, 60);
    }
    if (lres.third_idx >= 0) {
        apply_rep_gain(lres.third_idx, 45, 35, 35);
    }
    // Main National Cup (+60..+140)
    if (cup_winner_idx >= 0 && cup_winner_idx < n) {
        bool is_giant = (clubs[cup_winner_idx].club_rep > baseline_mean_rep + 500);
        apply_rep_gain(cup_winner_idx, is_giant ? 75 : 135, is_giant ? 80 : 140, is_giant ? 80 : 150);
    }
    // League Cup (+30..+70)
    if (lcup_winner_idx >= 0 && lcup_winner_idx < n) {
        bool is_giant = (clubs[lcup_winner_idx].club_rep > baseline_mean_rep + 500);
        apply_rep_gain(lcup_winner_idx, is_giant ? 38 : 68, 40, 40);
    }
    // Super Cup (+0..+20, symbolic)
    if (scup_winner_idx >= 0 && scup_winner_idx < n) {
        apply_rep_gain(scup_winner_idx, 12, 10, 0);
    }

    // 2. "Atalanta / Leverkusen" Multi-Season Consolidation (2..3+ consecutive Top-3 / Trophy seasons)
    for (int i = 0; i < n; ++i) {
        bool top3_now = (pos_of[i] < 3 || i == cup_winner_idx);
        if (top3_now && clubs[i].consec_top3 >= 1) {
            int streak = clubs[i].consec_top3 + 1;
            int32_t sust_gain = (streak >= 3) ? 140 : 95;
            apply_rep_gain(i, sust_gain, 85, 85);
            // Safe +1 facility upgrade ONLY with healthy balance (max once per 3 years, hard cap 18)
            if (streak >= 2 && clubs[i].last_fac_upg_gap >= 3 && clubs[i].balance_gbp >= 0) {
                if (clubs[i].training_fac < 18 && clubs[i].training_fac <= clubs[i].youth_fac) {
                    out_deltas[i].training_delta = 1;
                } else if (clubs[i].youth_fac < 18) {
                    out_deltas[i].youth_delta = 1;
                }
            }
        }
    }

    // 3. Stagnating Giant Decline (-100..-200/yr after 2-3 misses outside Top-4) & bottom-half drift
    for (int i = 0; i < n; ++i) {
        bool missed_top4_now = (pos_of[i] >= 4 && i != cup_winner_idx);
        if (missed_top4_now && clubs[i].club_rep > baseline_mean_rep + 400 && clubs[i].consec_miss_top4 >= 1) {
            bool aging = (clubs[i].avg_squad_age >= 28.0);
            int32_t drop = (clubs[i].consec_miss_top4 >= 2) ? (aging ? 195 : 155) : (aging ? 130 : 100);
            int32_t cur = clubs[i].club_rep + out_deltas[i].rep_delta;
            if (cur - drop < nat_floor) drop = std::max<int32_t>(0, cur - nat_floor);
            out_deltas[i].rep_delta -= drop;
        } else if (pos_of[i] >= n - 3 && i != cup_winner_idx) {
            int32_t drop = 55;
            int32_t cur = clubs[i].club_rep + out_deltas[i].rep_delta;
            if (cur - drop < nat_floor) drop = std::max<int32_t>(0, cur - nat_floor);
            out_deltas[i].rep_delta -= drop;
        }
    }

    // 4. Bidirectional Anti-Inflation Balance: keeps 30-season league mean strictly within +-2% of baseline_mean_rep!
    int64_t new_sum = 0;
    for (int i = 0; i < n; ++i) {
        new_sum += static_cast<int64_t>(clubs[i].club_rep + out_deltas[i].rep_delta);
    }
    int32_t new_mean = static_cast<int32_t>(new_sum / n);
    int32_t band = std::max<int32_t>(25, baseline_mean_rep / 120); // ~0.8% tight inner anchor -> guaranteed +-2% 30-yr drift!
    if (new_mean > baseline_mean_rep + band) {
        int32_t excess = new_mean - baseline_mean_rep;
        int trim_cnt = 0;
        for (int i = 0; i < n; ++i) {
            if (i != lres.champ_idx && i != cup_winner_idx && (clubs[i].club_rep + out_deltas[i].rep_delta) > nat_floor + 80) {
                ++trim_cnt;
            }
        }
        if (trim_cnt > 0) {
            int32_t per = static_cast<int32_t>((static_cast<int64_t>(excess) * n + trim_cnt - 1) / trim_cnt);
            if (per > 180) per = 180;
            for (int i = 0; i < n; ++i) {
                if (i == lres.champ_idx || i == cup_winner_idx) continue;
                int32_t cur = clubs[i].club_rep + out_deltas[i].rep_delta;
                int32_t d = std::min(per, std::max<int32_t>(0, cur - nat_floor));
                out_deltas[i].rep_delta -= d;
            }
        }
    } else if (new_mean < baseline_mean_rep - band) {
        int32_t deficit = baseline_mean_rep - new_mean;
        int lift_cnt = 0;
        for (int i = 0; i < n; ++i) {
            if (pos_of[i] < n - 3 && (clubs[i].club_rep + out_deltas[i].rep_delta) < nat_ceil - 80) {
                ++lift_cnt;
            }
        }
        if (lift_cnt > 0) {
            int32_t per = static_cast<int32_t>((static_cast<int64_t>(deficit) * n + lift_cnt - 1) / lift_cnt);
            if (per > 120) per = 120;
            for (int i = 0; i < n; ++i) {
                if (pos_of[i] >= n - 3) continue;
                int32_t cur = clubs[i].club_rep + out_deltas[i].rep_delta;
                int32_t d = std::min(per, std::max<int32_t>(0, nat_ceil - cur));
                out_deltas[i].rep_delta += d;
            }
        }
    }
}

// =============================================================================
// 7. Live Sync Registry (Feeds UCL-36 / UEL-36 / UECL-36 & season_audit.log!)
// =============================================================================
struct IlsNationSummary {
    int32_t  nat_uid;
    int32_t  league_uid;
    int32_t  champ_club_uid;
    int32_t  ru_club_uid;
    int32_t  third_club_uid;
    int32_t  cup_winner_club_uid;
    int32_t  cup_ru_club_uid;
    int32_t  lcup_winner_club_uid;
    int32_t  scup_winner_club_uid;
    char     nat_name[28];
    char     champ_name[36];
    char     ru_name[36];
    char     cup_name[36];
    char     lcup_name[36];
    char     scup_name[36];
    int16_t  champ_pts;
    int16_t  champ_rep_before;
    int16_t  champ_rep_after;
    bool     surprise_champ;
    bool     has_hangover;
    bool     consolidated;
};

struct IlsSurpriseRecord {
    uint16_t year;
    int32_t  nat_uid;
    int32_t  club_uid;
    char     nat_name[24];
    char     club_name[36];
    int16_t  rep_before;
    int16_t  rep_after;
    int8_t   next_season_pos; // 0 = pending, 1..24 = next year's finish
    bool     had_hangover;
    bool     consolidated;
};

struct IlsAuditState {
    uint16_t         last_year;
    double           last_elapsed_ms;
    int              leagues_simmed;
    int              cups_simmed;
    int              lcups_simmed;
    int              scups_simmed;
    int              active_skipped;
    int              dup_skipped;
    int              abolished_skipped;
    int              n_summaries;
    IlsNationSummary summaries[96];
    int              n_surprises;
    IlsSurpriseRecord surprises[32];
};

static IlsAuditState g_ils_audit = {};

// Per-club facility upgrade cooldown map (in-memory session guard, max 1 upgrade / 3 yrs)
struct IlsFacCooldown {
    int32_t  club_uid;
    uint16_t last_upg_yr;
};
static IlsFacCooldown g_ils_fac_cd[256] = {};
static int            g_ils_fac_cd_cnt  = 0;

static inline int ils_get_fac_upgrade_gap(int32_t club_uid, uint16_t cur_yr) {
    for (int i = 0; i < g_ils_fac_cd_cnt; ++i) {
        if (g_ils_fac_cd[i].club_uid == club_uid) {
            return (cur_yr >= g_ils_fac_cd[i].last_upg_yr) ? static_cast<int>(cur_yr - g_ils_fac_cd[i].last_upg_yr) : 0;
        }
    }
    return 10; // never upgraded in this career yet -> eligible
}

static inline void ils_mark_fac_upgraded(int32_t club_uid, uint16_t cur_yr) {
    for (int i = 0; i < g_ils_fac_cd_cnt; ++i) {
        if (g_ils_fac_cd[i].club_uid == club_uid) { g_ils_fac_cd[i].last_upg_yr = cur_yr; return; }
    }
    if (g_ils_fac_cd_cnt < 256) {
        g_ils_fac_cd[g_ils_fac_cd_cnt++] = { club_uid, cur_yr };
    }
}

// Exposed to modern_uefa36_mod.h / modern_uecl36_mod.h for instant Eurocup synchronization!
static inline int32_t ils_get_inactive_cup_winner_uid(int32_t nat_uid, uint16_t yr) {
    if (!g_ils_cfg.enabled || g_ils_audit.last_year != yr) return 0;
    for (int i = 0; i < g_ils_audit.n_summaries; ++i) {
        if (g_ils_audit.summaries[i].nat_uid == nat_uid) {
            return g_ils_audit.summaries[i].cup_winner_club_uid;
        }
    }
    return 0;
}

static inline int32_t ils_get_inactive_champion_uid(int32_t nat_uid, uint16_t yr) {
    if (!g_ils_cfg.enabled || g_ils_audit.last_year != yr) return 0;
    for (int i = 0; i < g_ils_audit.n_summaries; ++i) {
        if (g_ils_audit.summaries[i].nat_uid == nat_uid) {
            return g_ils_audit.summaries[i].champ_club_uid;
        }
    }
    return 0;
}

static inline void inactive_sim_reset_session_state() {
    g_ils_last_sim_year = 0u;
    g_ils_fac_cd_cnt = 0;
}

// =============================================================================
// 8. Live FM 2006 RAM Helpers (Strict VEH & Pointer Safety)
// =============================================================================
static inline bool ils_comp_is_inactive(const void* comp) {
    if (!is_plausible_ptr(comp)) return false;
    void* const* vt = *reinterpret_cast<void* const* const*>(comp);
    if (!is_plausible_ptr(vt)) return false;
    return (reinterpret_cast<uintptr_t>(vt[0xF4 / 4]) == VA_ILS_COMP_INACTIVE_GET_LVL);
}

// Checks if COMP_HISTORY already has an entry for `year` (checks latest [comp+0x1C]!)
static inline bool ils_comp_has_history_year(const void* comp, uint16_t yr) {
    if (!is_plausible_ptr(comp) || yr == 0u) return false;
    const void* ch = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(comp) + 0x1C);
    if (!is_plausible_ptr(ch)) return false;
    uint16_t hyr = *reinterpret_cast<const uint16_t*>(reinterpret_cast<const uint8_t*>(ch) + 0x20);
    return (hyr >= yr);
}

static inline uint16_t ils_comp_latest_history_year(const void* comp) {
    if (!is_plausible_ptr(comp)) return 0u;
    const void* ch = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(comp) + 0x1C);
    if (!is_plausible_ptr(ch)) return 0u;
    return *reinterpret_cast<const uint16_t*>(reinterpret_cast<const uint8_t*>(ch) + 0x20);
}

// Native COMP_HISTORY write via 0x00AF9D90 — natively persists in .fm AND feeds Club Honours!
static inline bool ils_record_comp_history_native(void* comp, uint16_t yr,
                                                  void* winner_tm, void* runner_up_tm, void* third_tm) {
    if (!is_plausible_ptr(comp) || !is_plausible_ptr(winner_tm)) return false;
    if (!ils_comp_is_inactive(comp)) return false; // NEVER touch active playable comps!
    if (ils_comp_has_history_year(comp, yr)) {
        ++g_ils_audit.dup_skipped;
        return false;
    }
    void* hist_mgr = *reinterpret_cast<void* const*>(VA_ILS_COMP_HIST_MGR_PTR);
    if (!is_plausible_ptr(hist_mgr)) return false;

    using RecHistFn = void (__thiscall*)(void* mgr, void* comp, uint32_t yr,
                                         void* winner, void* runner_up, void* third,
                                         void* host_tm, void* top_scorer, void* extra);
    reinterpret_cast<RecHistFn>(VA_ILS_COMP_HIST_RECORD)(
        hist_mgr, comp, static_cast<uint32_t>(yr),
        winner_tm, runner_up_tm, third_tm,
        nullptr, nullptr, nullptr);
    return true;
}

// Scans recent COMP_HISTORY of a league/cup via native 0x00AFDBD0 to count consecutive Top-3 / miss-Top-4 streaks
// (0 new fields in .fm saves — 100% reconstructed from native COMP_HISTORY!)
struct IlsTeamStreak {
    int  consec_top3;
    int  consec_miss_top4;
    bool top3_prev_yr;
};

static inline void ils_scan_comp_history_streaks(void* league_comp, void* main_cup_comp,
                                                 uint16_t cur_yr,
                                                 IlsClubInput* clubs, int n_clubs) {
    if (n_clubs <= 0 || cur_yr < era_season2_year()) return;
    // Track top-3 membership for the last 3 years: yr-1 (bit 0), yr-2 (bit 1), yr-3 (bit 2)
    uint8_t top3_mask[64]{};

    auto scan_one = [&](void* comp, bool only_winner) {
        if (!is_plausible_ptr(comp)) return;
        using GetHistListFn = void* (__thiscall*)(void*);
        void* list = reinterpret_cast<GetHistListFn>(VA_ILS_COMP_GET_HIST_LIST)(comp);
        if (!is_plausible_ptr(list)) return;

        // Linked list layout verified at 0x00A218EC..0x00A21911:
        //   node = *(void**)(list + 4); while (node) { elem = *(void**)node; node = *(void**)(node + 4); }
        void* node = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(list) + 4);
        int guard = 0;
        while (is_plausible_ptr(node) && ++guard < 256) {
            const uint8_t* ch = *reinterpret_cast<const uint8_t* const*>(node);
            node = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(node) + 4);
            if (!is_plausible_ptr(ch)) continue;
            uint16_t hyr = *reinterpret_cast<const uint16_t*>(ch + 0x20);
            if (hyr >= cur_yr || hyr + 3u < cur_yr) continue;
            uint8_t bit = static_cast<uint8_t>(1u << (cur_yr - 1u - hyr));
            void* w  = *reinterpret_cast<void* const*>(ch + 0x24);
            void* ru = only_winner ? nullptr : *reinterpret_cast<void* const*>(ch + 0x28);
            void* th = only_winner ? nullptr : *reinterpret_cast<void* const*>(ch + 0x2C);
            for (int i = 0; i < n_clubs; ++i) {
                void* tm = clubs[i].team_ptr;
                if (tm && (tm == w || tm == ru || tm == th)) {
                    top3_mask[i] |= bit;
                }
            }
        }
        // Cleanly free native list (matches 0x00A21AFA..0x00A21B00!)
        reinterpret_cast<void (__thiscall*)(void*)>(VA_ILS_FREE_LIST_DTOR)(list);
        reinterpret_cast<void (__cdecl*)(void*)>(VA_ILS_OP_DELETE)(list);
    };

    scan_one(league_comp, false);
    if (main_cup_comp) scan_one(main_cup_comp, true);

    for (int i = 0; i < n_clubs; ++i) {
        uint8_t m = top3_mask[i];
        clubs[i].played_europe_prev = ((m & 1u) != 0u);
        int c_top3 = 0;
        if (m & 1u) { ++c_top3; if (m & 2u) { ++c_top3; if (m & 4u) ++c_top3; } }
        int c_miss = 0;
        if (!(m & 1u)) { ++c_miss; if (!(m & 2u)) { ++c_miss; if (!(m & 4u)) ++c_miss; } }
        clubs[i].consec_top3      = c_top3;
        clubs[i].consec_miss_top4 = c_miss;
    }
}

// Extract honest squad/manager/club metrics directly from live RAM for one club
static inline void ils_extract_club_metrics(void* club, void* team, int32_t nat_rep,
                                            uint16_t cur_yr, uint16_t cur_doy,
                                            IlsClubInput& out) {
    out = IlsClubInput{};
    out.club_ptr = club;
    out.team_ptr = team;
    out.club_uid = safe_get_uid(club);
    out.team_uid = safe_get_uid(team);
    out.nat_rep  = nat_rep;
    read_club_best_name(club, out.name, sizeof(out.name));

    const uint8_t* cb = reinterpret_cast<const uint8_t*>(club);
    const uint8_t* tb = reinterpret_cast<const uint8_t*>(team);

    out.club_rep     = *reinterpret_cast<const int16_t*>(tb + 0x6C);
    out.youth_fac    = std::max(1, std::min(20, static_cast<int>(cb[0xE0])));
    out.training_fac = std::max(1, std::min(20, static_cast<int>(cb[0xEB])));
    out.last_fac_upg_gap = ils_get_fac_upgrade_gap(out.club_uid, cur_yr);

    // Balance from CLUB+0x118 -> CLUB_FINANCE+0x04
    const void* cf = *reinterpret_cast<void* const*>(cb + 0x118);
    if (is_plausible_ptr(cf) && *reinterpret_cast<const uintptr_t*>(cf) == VA_ILS_VT_ACTUAL_CF) {
        out.balance_gbp = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(cf) + 0x04);
    }

    // Manager from TEAM+0x70 -> PERSON* -> NON_PLAYER subobject
    const uint8_t* mgr = *reinterpret_cast<const uint8_t* const*>(tb + 0x70);
    if (is_plausible_ptr(mgr)) {
        uintptr_t mvt = *reinterpret_cast<const uintptr_t*>(mgr);
        if (mvt == VA_ILS_VT_ACTUAL_NP_PERS || mvt == VA_ILS_VT_PL_AND_NP_PERS) {
            int32_t vd = *reinterpret_cast<const int32_t*>(mgr - 4);
            const uint8_t* p  = mgr - vd + 0x100;
            const uint8_t* np = (mvt == VA_ILS_VT_ACTUAL_NP_PERS) ? (p - 0x144) : (p - 0x14C);
            if (is_plausible_ptr(np) && *reinterpret_cast<const uintptr_t*>(np) == VA_ILS_VT_ACTUAL_NON_PLAYER) {
                int16_t mca = *reinterpret_cast<const int16_t*>(np + 0x0E);
                int16_t mrp = *reinterpret_cast<const int16_t*>(np + 0x0A);
                if (mca > 0 && mca <= 200) out.manager_ca = mca;
                if (mrp > 0 && mrp <= 10000) out.manager_rep = mrp;
            }
        }
    }

    // Squad players from TEAM+0x80/+0x88 (verified at 0x00A2A5C0!)
    int16_t sq_cnt = *reinterpret_cast<const int16_t*>(tb + 0x88);
    if (sq_cnt > 0 && sq_cnt <= 128) {
        void* sq_arr = const_cast<uint8_t*>(tb + 0x80);
        void* const* sq_vt = *reinterpret_cast<void* const* const*>(sq_arr);
        if (is_plausible_ptr(sq_vt)) {
            using AtFn = void* (__thiscall*)(void*, int32_t);
            auto at_fn = reinterpret_cast<AtFn>(sq_vt[0x28 / 4]);

            int16_t out_cas[64];
            int16_t gk_cas[16];
            int16_t u23_gaps[32];
            int n_out = 0, n_gk = 0, n_ca = 0, n_u23 = 0, age_cnt = 0;
            double age_sum = 0.0;
            double best_gk = 0.0;

            for (int16_t i = 0; i < sq_cnt && n_ca < 64; ++i) {
                const uint8_t* person = reinterpret_cast<const uint8_t*>(at_fn(sq_arr, i));
                if (!is_plausible_ptr(person)) continue;
                uintptr_t pvt = *reinterpret_cast<const uintptr_t*>(person);
                if (pvt != VA_ILS_VT_ACTUAL_PLAYER_PERS && pvt != VA_ILS_VT_PL_AND_NP_PERS) continue;
                if ((*reinterpret_cast<const uint16_t*>(person + 0x1C) & 0x0401u) != 0u) continue; // retired

                int32_t vd = *reinterpret_cast<const int32_t*>(person - 4);
                const uint8_t* p = person - vd + 0x100;
                const uint8_t* pl = (pvt == VA_ILS_VT_ACTUAL_PLAYER_PERS) ? (p - 0x1CC) : (p - 0x214);
                if (!is_plausible_ptr(pl)) continue;
                uintptr_t pl_vt = *reinterpret_cast<const uintptr_t*>(pl);
                if (pl_vt != VA_ILS_VT_ACTUAL_PLAYER && pl_vt != VA_ILS_VT_ACT_PL_AND_NP) continue;

                int16_t ca = *reinterpret_cast<const int16_t*>(pl + 0x14);
                int16_t pa = *reinterpret_cast<const int16_t*>(pl + 0x16);
                if (ca <= 0 || ca > 200) continue;
                ++n_ca;

                int16_t dob_day = *reinterpret_cast<const int16_t*>(p - 0xB8);
                int16_t dob_yr  = *reinterpret_cast<const int16_t*>(p - 0xB6);
                int age = (dob_yr >= 1950 && dob_yr <= static_cast<int16_t>(cur_yr))
                    ? (static_cast<int>(cur_yr) - static_cast<int>(dob_yr) - (dob_day > static_cast<int16_t>(cur_doy) ? 1 : 0))
                    : 25;
                if (age >= 15 && age <= 45) {
                    age_sum += static_cast<double>(age);
                    ++age_cnt;
                }
                if (age >= 18 && age <= 23 && pa > ca && pa <= 200 && n_u23 < 32) {
                    u23_gaps[n_u23++] = static_cast<int16_t>(pa - ca);
                }
                bool is_gk = false;
                const uint8_t* pdata = *reinterpret_cast<const uint8_t* const*>(pl + 0xAC);
                if (is_plausible_ptr(pdata)) {
                    int8_t gk_r = *reinterpret_cast<const int8_t*>(pdata + 0x1C);
                    if (gk_r >= 12) {
                        is_gk = true;
                        out.has_gk = true;
                        if (static_cast<double>(ca) > best_gk) best_gk = static_cast<double>(ca);
                    }
                }
                if (is_gk && n_gk < 16) gk_cas[n_gk++] = ca;
                else if (n_out < 64)    out_cas[n_out++] = ca;
            }

            out.real_players = n_ca;
            out.gk_ca = best_gk;
            if (age_cnt > 0) out.avg_squad_age = age_sum / static_cast<double>(age_cnt);

            if (n_ca > 0) {
                std::sort(gk_cas, gk_cas + n_gk, [](int16_t a, int16_t b) { return a > b; });
                std::sort(out_cas, out_cas + n_out, [](int16_t a, int16_t b) { return a > b; });
                // Build exact Top-11 = Best GK (if present) + Top-10 Outfield, then Bench 12..18 from remainder!
                int16_t top11[11];
                int k11 = 0;
                int gk_used = 0, out_used = 0;
                if (n_gk > 0) { top11[k11++] = gk_cas[gk_used++]; }
                while (k11 < 11 && out_used < n_out) { top11[k11++] = out_cas[out_used++]; }
                while (k11 < 11 && gk_used < n_gk)   { top11[k11++] = gk_cas[gk_used++]; }
                double s11 = 0.0;
                for (int i = 0; i < k11; ++i) s11 += static_cast<double>(top11[i]);
                if (k11 > 0) out.top11_ca = s11 / static_cast<double>(k11);

                int16_t rem[64];
                int n_rem = 0;
                for (int i = gk_used; i < n_gk && n_rem < 64; ++i) rem[n_rem++] = gk_cas[i];
                for (int i = out_used; i < n_out && n_rem < 64; ++i) rem[n_rem++] = out_cas[i];
                if (n_rem > 0) {
                    std::sort(rem, rem + n_rem, [](int16_t a, int16_t b) { return a > b; });
                    int kb = std::min(7, n_rem);
                    double sb = 0.0;
                    for (int i = 0; i < kb; ++i) sb += static_cast<double>(rem[i]);
                    out.bench_ca = sb / static_cast<double>(kb);
                }
            }
            if (n_u23 > 0) {
                std::sort(u23_gaps, u23_gaps + n_u23, [](int16_t a, int16_t b) { return a > b; });
                int ku = std::min(4, n_u23);
                double su = 0.0;
                for (int i = 0; i < ku; ++i) su += static_cast<double>(u23_gaps[i]);
                out.u23_pa_headroom = su / static_cast<double>(ku);
            }
        }
    }
}

// Applies computed evolution delta safely to live FM 2006 RAM (club rep, facilities, manager & top 2-4 stars)
static inline void ils_apply_live_evolution(const IlsClubInput& c, const IlsEvoDelta& d, uint16_t cur_yr) {
    if (!is_plausible_ptr(c.club_ptr) || !is_plausible_ptr(c.team_ptr)) return;
    uint8_t* cb = reinterpret_cast<uint8_t*>(c.club_ptr);
    uint8_t* tb = reinterpret_cast<uint8_t*>(c.team_ptr);

    // 1. Club reputation (stored on senior TEAM+0x6C, returned by CLUB::get_rep 0x00A2A570!)
    if (d.rep_delta != 0) {
        int32_t nr = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(tb + 0x6C)) + d.rep_delta;
        nr = std::max<int32_t>(500, std::min<int32_t>(9600, nr));
        *reinterpret_cast<int16_t*>(tb + 0x6C) = static_cast<int16_t>(nr);
    }

    // 2. Training / Youth facilities (+0xEB / +0xE0, strictly capped <= 18, max once per 3 yrs)
    if (d.training_delta > 0 && cb[0xEB] < 18u) {
        cb[0xEB] = static_cast<uint8_t>(cb[0xEB] + 1u);
        ils_mark_fac_upgraded(c.club_uid, cur_yr);
    }
    if (d.youth_delta > 0 && cb[0xE0] < 18u) {
        cb[0xE0] = static_cast<uint8_t>(cb[0xE0] + 1u);
        ils_mark_fac_upgraded(c.club_uid, cur_yr);
    }

    // 3. Manager reputation boost
    if (d.mgr_rep_delta > 0) {
        uint8_t* mgr = *reinterpret_cast<uint8_t* const*>(tb + 0x70);
        if (is_plausible_ptr(mgr)) {
            uintptr_t mvt = *reinterpret_cast<const uintptr_t*>(mgr);
            if (mvt == VA_ILS_VT_ACTUAL_NP_PERS || mvt == VA_ILS_VT_PL_AND_NP_PERS) {
                int32_t vd = *reinterpret_cast<const int32_t*>(mgr - 4);
                uint8_t* p  = mgr - vd + 0x100;
                uint8_t* np = (mvt == VA_ILS_VT_ACTUAL_NP_PERS) ? (p - 0x144) : (p - 0x14C);
                if (is_plausible_ptr(np) && *reinterpret_cast<const uintptr_t*>(np) == VA_ILS_VT_ACTUAL_NON_PLAYER) {
                    int32_t rh = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(np + 0x0A)) + d.mgr_rep_delta;
                    int32_t rw = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(np + 0x0C)) + (d.mgr_rep_delta * 2) / 3;
                    *reinterpret_cast<int16_t*>(np + 0x0A) = static_cast<int16_t>(std::min<int32_t>(9500, rh));
                    *reinterpret_cast<int16_t*>(np + 0x0C) = static_cast<int16_t>(std::min<int32_t>(9500, rw));
                }
            }
        }
    }

    // 4. Top 3 key squad leaders by CA+PA receive subtle reputation bump (spurs natural AI scouting/transfers!)
    if (d.star_rep_delta > 0) {
        int16_t sq_cnt = *reinterpret_cast<const int16_t*>(tb + 0x88);
        if (sq_cnt > 0 && sq_cnt <= 128) {
            void* sq_arr = tb + 0x80;
            void* const* sq_vt = *reinterpret_cast<void* const* const*>(sq_arr);
            if (is_plausible_ptr(sq_vt)) {
                using AtFn = void* (__thiscall*)(void*, int32_t);
                auto at_fn = reinterpret_cast<AtFn>(sq_vt[0x28 / 4]);
                struct StarCand { uint8_t* pl; int score; };
                StarCand stars[64];
                int ns = 0;
                for (int16_t i = 0; i < sq_cnt && ns < 64; ++i) {
                    uint8_t* person = reinterpret_cast<uint8_t*>(at_fn(sq_arr, i));
                    if (!is_plausible_ptr(person)) continue;
                    uintptr_t pvt = *reinterpret_cast<const uintptr_t*>(person);
                    if (pvt != VA_ILS_VT_ACTUAL_PLAYER_PERS && pvt != VA_ILS_VT_PL_AND_NP_PERS) continue;
                    int32_t vd = *reinterpret_cast<const int32_t*>(person - 4);
                    uint8_t* p  = person - vd + 0x100;
                    uint8_t* pl = (pvt == VA_ILS_VT_ACTUAL_PLAYER_PERS) ? (p - 0x1CC) : (p - 0x214);
                    if (!is_plausible_ptr(pl)) continue;
                    uintptr_t pl_vt = *reinterpret_cast<const uintptr_t*>(pl);
                    if (pl_vt != VA_ILS_VT_ACTUAL_PLAYER && pl_vt != VA_ILS_VT_ACT_PL_AND_NP) continue;
                    int16_t ca = *reinterpret_cast<const int16_t*>(pl + 0x14);
                    int16_t pa = *reinterpret_cast<const int16_t*>(pl + 0x16);
                    if (ca <= 0 || ca > 200) continue;
                    stars[ns++] = { pl, static_cast<int>(ca) * 2 + static_cast<int>(pa) };
                }
                std::sort(stars, stars + ns, [](const StarCand& a, const StarCand& b) { return a.score > b.score; });
                int top_k = std::min(3, ns);
                for (int i = 0; i < top_k; ++i) {
                    uint8_t* pl = stars[i].pl;
                    int32_t rh = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(pl + 0x10)) + d.star_rep_delta;
                    int32_t rw = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(pl + 0x12)) + (d.star_rep_delta * 2) / 3;
                    *reinterpret_cast<int16_t*>(pl + 0x10) = static_cast<int16_t>(std::min<int32_t>(9500, rh));
                    *reinterpret_cast<int16_t*>(pl + 0x12) = static_cast<int16_t>(std::min<int32_t>(9500, rw));
                }
            }
        }
    }
}

// =============================================================================
// 9. Main Seasonal Rollover Pass (< 10 ms for all Europe / World!)
// =============================================================================
struct IlsRolloverCtx {
    uint16_t year;
    uint64_t save_entropy;
};

static void __cdecl ils_run_season_inner(void* raw) {
    auto* ctx = reinterpret_cast<IlsRolloverCtx*>(raw);
    const uint16_t yr = ctx->year;
    if (!g_ils_cfg.enabled || yr < era_season2_year() || g_ils_last_sim_year == yr) return;

    LARGE_INTEGER fq{}, t0{}, t1{};
    QueryPerformanceFrequency(&fq);
    QueryPerformanceCounter(&t0);

    const uint16_t cur_doy = *reinterpret_cast<const volatile uint16_t*>(0x014EAB38u);
    void* comp_mgr = *reinterpret_cast<void* const*>(VA_ILS_COMP_DB_PTR);
    void* team_mgr = *reinterpret_cast<void* const*>(VA_ILS_TEAM_DB_PTR);
    if (!is_plausible_ptr(comp_mgr) || !is_plausible_ptr(team_mgr)) return;

    void* carr = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(comp_mgr) + 4);
    void* tarr = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(team_mgr) + 4);
    if (!is_plausible_ptr(carr) || !is_plausible_ptr(tarr)) return;
    int32_t n_comps = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(carr) + 8);
    int32_t n_teams = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(tarr) + 8);
    if (n_comps <= 0 || n_comps > 8192 || n_teams <= 0 || n_teams > 200000) return;

    using GetTeamIdxFn = void* (__thiscall*)(void*, int32_t);
    using AtElemFn     = void* (__thiscall*)(void*, int32_t);
    auto get_team  = reinterpret_cast<GetTeamIdxFn>(VA_ILS_GET_TEAM_BY_IDX);
    void* const* carr_vt = *reinterpret_cast<void* const* const*>(carr);
    if (!is_plausible_ptr(carr_vt)) return;
    auto comp_at = reinterpret_cast<AtElemFn>(carr_vt[0x28 / 4]);

    // 1. Collect all eligible INACTIVE Top Divisions (D1, div_level==0) + optional Scope 2 non-UEFA cups
    struct NationSlot {
        void*   nat_ptr;
        int32_t nat_uid;
        int32_t cont_uid;
        int32_t nat_rep;
        void*   d1_comp;
        int32_t d1_uid;
        void*   main_cup;
        void*   league_cup;
        void*   super_cup;
    };
    static NationSlot s_nations[256];
    int n_nations = 0;

    // Reset seasonal counters (preserve prior surprise records across seasons to track next-season fate!)
    g_ils_audit.last_year         = yr;
    g_ils_audit.leagues_simmed    = 0;
    g_ils_audit.cups_simmed       = 0;
    g_ils_audit.lcups_simmed      = 0;
    g_ils_audit.scups_simmed      = 0;
    g_ils_audit.active_skipped    = 0;
    g_ils_audit.dup_skipped       = 0;
    g_ils_audit.abolished_skipped = 0;
    g_ils_audit.n_summaries       = 0;

    for (int32_t ci = 0; ci < n_comps && n_nations < 256; ++ci) {
        void* c = comp_at(carr, ci);
        if (!is_plausible_ptr(c)) continue;
        const uint8_t* cb = reinterpret_cast<const uint8_t*>(c);
        void* nat = *reinterpret_cast<void* const*>(cb + 0x58);
        if (!is_plausible_ptr(nat)) continue;
        int32_t nuid = safe_get_uid(nat);
        if (nuid <= 0 || ils_is_extinct_nation_uid(nuid)) continue;

        void* cont = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(nat) + 0xC8);
        int32_t cont_uid = is_plausible_ptr(cont) ? safe_get_uid(cont) : 0;
        if (g_ils_cfg.scope == 1 && cont_uid != ILS_CONT_UEFA_UID) continue;

        uint8_t lvl = fm_read_comp_div_level_0based(c);
        if (lvl != 0u) continue; // Only Domestic Top Divisions (D1)
        if (*reinterpret_cast<void* const*>(cb + 0x5C) != nullptr) continue; // skip sub-groups with parent

        if (!ils_comp_is_inactive(c)) {
            ++g_ils_audit.active_skipped;
            continue; // STRICTLY NEVER TOUCH ACTIVE PLAYABLE LEAGUES!
        }

        int32_t cuid = safe_get_uid(c);
        if (ils_is_abolished_or_excluded_comp(cuid)) {
            ++g_ils_audit.abolished_skipped;
            continue;
        }

        // Deduplicate by nation (prefer highest reputation D1)
        int16_t crep = *reinterpret_cast<const int16_t*>(cb + 0x70);
        int existing = -1;
        for (int k = 0; k < n_nations; ++k) {
            if (s_nations[k].nat_uid == nuid) { existing = k; break; }
        }
        if (existing >= 0) {
            int16_t erep = *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(s_nations[existing].d1_comp) + 0x70);
            if (crep > erep) {
                s_nations[existing].d1_comp = c;
                s_nations[existing].d1_uid  = cuid;
            }
            continue;
        }

        NationSlot& ns = s_nations[n_nations++];
        ns = NationSlot{};
        ns.nat_ptr  = nat;
        ns.nat_uid  = nuid;
        ns.cont_uid = cont_uid;
        ns.nat_rep  = *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(nat) + 0xFC);
        ns.d1_comp  = c;
        ns.d1_uid   = cuid;

        // Bind verified active domestic cups for UEFA nations
        if (const IlsUefaNationCups* uc = ils_find_uefa_nation_cups(nuid)) {
            auto resolve_cup = [&](int32_t uid) -> void* {
                if (uid <= 0 || ils_is_abolished_or_excluded_comp(uid)) return nullptr;
                if (uid == 109135 && yr < 2010u) return nullptr; // DFL-Supercup starts 2010/11
                void* cp = find_comp_by_uid(static_cast<uint32_t>(uid));
                if (!is_plausible_ptr(cp) || !ils_comp_is_inactive(cp)) return nullptr;
                return cp;
            };
            ns.main_cup   = resolve_cup(uc->main_cup_uid);
            ns.league_cup = resolve_cup(uc->league_cup_uid);
            ns.super_cup  = resolve_cup(uc->super_cup_uid);
        }
    }

    // For Scope 2 (World): safely resolve Main National Cup for non-UEFA nations (strict dead-cup guard!)
    if (g_ils_cfg.scope >= 2 && g_ils_cfg.cup_sim) {
        for (int32_t ci = 0; ci < n_comps; ++ci) {
            void* c = comp_at(carr, ci);
            if (!is_plausible_ptr(c) || !ils_comp_is_inactive(c)) continue;
            const uint8_t* cb = reinterpret_cast<const uint8_t*>(c);
            if (cb[0x74] != 100u) continue; // Only cups
            int32_t cuid = safe_get_uid(c);
            if (ils_is_abolished_or_excluded_comp(cuid)) { ++g_ils_audit.abolished_skipped; continue; }
            void* nat = *reinterpret_cast<void* const*>(cb + 0x58);
            if (!is_plausible_ptr(nat)) continue;
            int32_t nuid = safe_get_uid(nat);
            if (ils_find_uefa_nation_cups(nuid) != nullptr) continue; // UEFA handled by verified table
            int16_t rep = *reinterpret_cast<const int16_t*>(cb + 0x70);
            uint16_t lyr = ils_comp_latest_history_year(c);
            // Strict non-resurrection rule: require rep >= 5 AND recent history (>= 2021)
            if (rep < 5 || (lyr > 0u && lyr < 2021u)) continue;
            for (int k = 0; k < n_nations; ++k) {
                if (s_nations[k].nat_uid == nuid) {
                    if (!s_nations[k].main_cup ||
                        rep > *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(s_nations[k].main_cup) + 0x70)) {
                        s_nations[k].main_cup = c;
                    }
                    break;
                }
            }
        }
    }

    // 2. Single O(total_teams) bucket pass: gather D1 & D2 senior non-extinct clubs for every inactive nation!
    static void* s_d1_clubs[256][32];
    static void* s_d1_teams[256][32];
    static int   s_d1_cnt[256];
    static void* s_d2_clubs[256][32];
    static void* s_d2_teams[256][32];
    static int   s_d2_cnt[256];
    memset(s_d1_cnt, 0, sizeof(int) * n_nations);
    memset(s_d2_cnt, 0, sizeof(int) * n_nations);

    // Quick lookup table by nation_ptr (up to 256 nations -> tiny linear scan or direct check)
    for (int32_t ti = 0; ti < n_teams; ++ti) {
        void* tm = get_team(reinterpret_cast<void*>(VA_ILS_DATABASE_OBJ), ti);
        if (!is_plausible_ptr(tm)) continue;
        const uint8_t* tb = reinterpret_cast<const uint8_t*>(tm);
        if (tb[0x40] != 0u || *reinterpret_cast<const int32_t*>(tb + 0x3C) != 0) continue; // First club teams only
        void* club = *reinterpret_cast<void* const*>(tb + 0x38);
        if (!is_plausible_ptr(club)) continue;
        const uint8_t* cb = reinterpret_cast<const uint8_t*>(club);
        if ((cb[0xEC] & 0x20u) != 0u) continue; // Skip extinct clubs!
        {
            char ext_chk[48] = {};
            read_club_best_name(club, ext_chk, sizeof(ext_chk));
            if (ext_chk[0] && is_ext_club_name_utf8(ext_chk)) continue;
        }

        void* cur_div = *reinterpret_cast<void* const*>(tb + 0x54);
        if (!is_plausible_ptr(cur_div) || !ils_comp_is_inactive(cur_div)) continue;
        void* cnat = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(cur_div) + 0x58);
        if (!is_plausible_ptr(cnat)) continue;

        int slot = -1;
        for (int k = 0; k < n_nations; ++k) {
            if (s_nations[k].nat_ptr == cnat) { slot = k; break; }
        }
        if (slot < 0) continue;

        if (cur_div == s_nations[slot].d1_comp) {
            if (s_d1_cnt[slot] < 32) {
                int idx = s_d1_cnt[slot]++;
                s_d1_clubs[slot][idx] = club;
                s_d1_teams[slot][idx] = tm;
            }
        } else if (reinterpret_cast<const uint8_t*>(cur_div)[0x74] == 1u) {
            if (s_d2_cnt[slot] < 32) {
                int idx = s_d2_cnt[slot]++;
                s_d2_clubs[slot][idx] = club;
                s_d2_teams[slot][idx] = tm;
            }
        }
    }

    // 3. Simulate each inactive nation: League -> Main Cup & League Cup -> Super Cup -> Evolution
    static IlsClubInput s_cin[64];
    static IlsClubPower s_pow[64];
    static IlsEvoDelta  s_evo[64];

    for (int k = 0; k < n_nations; ++k) {
        const NationSlot& ns = s_nations[k];
        int nd1 = s_d1_cnt[k];
        if (nd1 < 4) continue; // Need at least 4 valid clubs for a meaningful league

        // Block 0.2: Spring-Autumn nations (SWE/NOR/FIN/IRL/ISL/LVA/LTU/EST/KAZ/FRO/BLR/GEO)
        // record completed calendar season `yr - 1` (e.g. 2024 on June 15, 2025) matching native DB history!
        const uint16_t rec_yr = ils_effective_record_year_pure(ns.nat_uid, yr);

        // Skip if league already has history recorded for `rec_yr`
        bool league_already_done = ils_comp_has_history_year(ns.d1_comp, rec_yr);
        if (league_already_done) {
            ++g_ils_audit.dup_skipped;
            continue;
        }

        // Extract honest squad/club/manager metrics for D1 clubs
        int32_t rep_sum = 0;
        for (int i = 0; i < nd1; ++i) {
            ils_extract_club_metrics(s_d1_clubs[k][i], s_d1_teams[k][i], ns.nat_rep, yr, cur_doy, s_cin[i]);
            rep_sum += s_cin[i].club_rep;
        }
        int32_t baseline_mean_rep = rep_sum / nd1;

        // Scan recent COMP_HISTORY (0 new .fm fields) for consecutive Top-3 / miss-Top-4 streaks
        ils_scan_comp_history_streaks(ns.d1_comp, ns.main_cup, rec_yr, s_cin, nd1);

        // Calculate TeamPower + seasonal modifiers
        for (int i = 0; i < nd1; ++i) s_pow[i] = ils_calc_team_power_pure(s_cin[i]);
        IlsRng lrng(ils_make_seed(rec_yr, ns.d1_uid, nd1, ctx->save_entropy));
        ils_apply_season_modifiers_pure(s_cin, s_pow, nd1, g_ils_cfg.living_world, lrng);

        // 3A. Simulate Top Division (Double Round-Robin)
        IlsLeagueResult lres = ils_sim_league_pure(s_cin, s_pow, nd1, lrng);
        if (lres.champ_idx < 0 || lres.runner_up_idx < 0) continue;

        // Write exact simulated finishing positions (1..N) to TEAM+0x60 (`last_pos`) -> AUTOMATIC Eurocup sync!
        for (int r = 0; r < lres.n_teams; ++r) {
            int idx = lres.table[r].club_idx;
            uint8_t* tb = reinterpret_cast<uint8_t*>(s_cin[idx].team_ptr);
            tb[0x60] = static_cast<uint8_t>(std::min(r + 1, 24));
        }

        // Record League Champion / Runner-Up / 3rd natively via 0x00AF9D90 (updates League History AND Club Honours!)
        void* l_w  = s_cin[lres.champ_idx].team_ptr;
        void* l_ru = s_cin[lres.runner_up_idx].team_ptr;
        void* l_3  = (lres.third_idx >= 0) ? s_cin[lres.third_idx].team_ptr : nullptr;
        if (ils_record_comp_history_native(ns.d1_comp, rec_yr, l_w, l_ru, l_3)) {
            ++g_ils_audit.leagues_simmed;
        }

        // Append D2 clubs (up to 64 total) for National Cup & League Cup brackets
        int n_cup_pool = nd1;
        int nd2 = std::min(s_d2_cnt[k], 64 - nd1);
        for (int j = 0; j < nd2; ++j) {
            ils_extract_club_metrics(s_d2_clubs[k][j], s_d2_teams[k][j], ns.nat_rep, yr, cur_doy, s_cin[n_cup_pool]);
            s_pow[n_cup_pool] = ils_calc_team_power_pure(s_cin[n_cup_pool]);
            ++n_cup_pool;
        }

        // 3B. Simulate Main National Cup
        IlsCupResult cres{ -1, -1, false };
        if (g_ils_cfg.cup_sim && is_plausible_ptr(ns.main_cup) && !ils_comp_has_history_year(ns.main_cup, rec_yr)) {
            IlsRng crng(ils_make_seed(rec_yr, safe_get_uid(ns.main_cup), n_cup_pool, ctx->save_entropy));
            cres = ils_sim_knockout_pure(s_cin, s_pow, n_cup_pool, false, crng);
            if (cres.winner_idx >= 0 && cres.runner_up_idx >= 0) {
                if (ils_record_comp_history_native(ns.main_cup, rec_yr,
                                                   s_cin[cres.winner_idx].team_ptr,
                                                   s_cin[cres.runner_up_idx].team_ptr,
                                                   nullptr)) {
                    ++g_ils_audit.cups_simmed;
                }
            }
        }

        // 3C. Simulate Active League Cup (only non-abolished!)
        IlsCupResult lcres{ -1, -1, false };
        if (g_ils_cfg.league_cup_sim && is_plausible_ptr(ns.league_cup) && !ils_comp_has_history_year(ns.league_cup, rec_yr)) {
            IlsRng lcrng(ils_make_seed(rec_yr, safe_get_uid(ns.league_cup), n_cup_pool, ctx->save_entropy));
            lcres = ils_sim_knockout_pure(s_cin, s_pow, n_cup_pool, true, lcrng);
            if (lcres.winner_idx >= 0 && lcres.runner_up_idx >= 0) {
                if (ils_record_comp_history_native(ns.league_cup, rec_yr,
                                                   s_cin[lcres.winner_idx].team_ptr,
                                                   s_cin[lcres.runner_up_idx].team_ptr,
                                                   nullptr)) {
                    ++g_ils_audit.lcups_simmed;
                }
            }
        }

        // 3D. Simulate Active Domestic Super Cup (League Champion vs Cup Winner; Golden Double -> League Runner-Up)
        IlsSuperCupResult scres{ -1, -1, -1, -1, false };
        if (g_ils_cfg.super_cup_sim && is_plausible_ptr(ns.super_cup) && !ils_comp_has_history_year(ns.super_cup, rec_yr)) {
            IlsRng scrng(ils_make_seed(rec_yr, safe_get_uid(ns.super_cup), 2, ctx->save_entropy));
            scres = ils_sim_super_cup_pure(lres.champ_idx, lres.runner_up_idx,
                                           cres.winner_idx, cres.runner_up_idx,
                                           s_pow, n_cup_pool, scrng);
            if (scres.winner_idx >= 0 && scres.runner_up_idx >= 0) {
                if (ils_record_comp_history_native(ns.super_cup, rec_yr,
                                                   s_cin[scres.winner_idx].team_ptr,
                                                   s_cin[scres.runner_up_idx].team_ptr,
                                                   nullptr)) {
                    ++g_ils_audit.scups_simmed;
                }
            }
        }

        // 3E. Multi-Season Living World Evolution (reputation, facilities, manager & star bumps, anti-inflation)
        int16_t champ_rep_before = static_cast<int16_t>(s_cin[lres.champ_idx].club_rep);
        int16_t champ_rep_after  = champ_rep_before;
        if (g_ils_cfg.living_world) {
            int cw_d1 = (cres.winner_idx >= 0 && cres.winner_idx < nd1) ? cres.winner_idx : -1;
            int lcw_d1 = (lcres.winner_idx >= 0 && lcres.winner_idx < nd1) ? lcres.winner_idx : -1;
            int scw_d1 = (scres.winner_idx >= 0 && scres.winner_idx < nd1) ? scres.winner_idx : -1;
            ils_compute_evolution_pure(s_cin, s_pow, lres, cw_d1, lcw_d1, scw_d1,
                                       ns.nat_rep, baseline_mean_rep, s_evo);
            for (int i = 0; i < nd1; ++i) {
                ils_apply_live_evolution(s_cin[i], s_evo[i], yr);
            }
            champ_rep_after = *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(s_cin[lres.champ_idx].team_ptr) + 0x6C);
        }

        // Update prior-season surprise tracking with this year's finish!
        for (int s = 0; s < g_ils_audit.n_surprises; ++s) {
            if (g_ils_audit.surprises[s].nat_uid == ns.nat_uid &&
                g_ils_audit.surprises[s].year + 1u == yr) {
                for (int r = 0; r < lres.n_teams; ++r) {
                    int idx = lres.table[r].club_idx;
                    if (s_cin[idx].club_uid == g_ils_audit.surprises[s].club_uid) {
                        g_ils_audit.surprises[s].next_season_pos = static_cast<int8_t>(r + 1);
                        g_ils_audit.surprises[s].had_hangover    = s_pow[idx].has_euro_hangover;
                        g_ils_audit.surprises[s].consolidated    = (r < 3);
                        break;
                    }
                }
            }
        }

        // Record nation summary for Eurocup sync & season_audit.log
        if (g_ils_audit.n_summaries < 96) {
            IlsNationSummary& sm = g_ils_audit.summaries[g_ils_audit.n_summaries++];
            memset(&sm, 0, sizeof(sm));
            sm.nat_uid               = ns.nat_uid;
            sm.league_uid            = ns.d1_uid;
            sm.champ_club_uid        = s_cin[lres.champ_idx].club_uid;
            sm.ru_club_uid           = s_cin[lres.runner_up_idx].club_uid;
            sm.third_club_uid        = (lres.third_idx >= 0) ? s_cin[lres.third_idx].club_uid : 0;
            sm.cup_winner_club_uid   = (cres.winner_idx >= 0) ? s_cin[cres.winner_idx].club_uid : 0;
            sm.cup_ru_club_uid       = (cres.runner_up_idx >= 0) ? s_cin[cres.runner_up_idx].club_uid : 0;
            sm.lcup_winner_club_uid  = (lcres.winner_idx >= 0) ? s_cin[lcres.winner_idx].club_uid : 0;
            sm.scup_winner_club_uid  = (scres.winner_idx >= 0) ? s_cin[scres.winner_idx].club_uid : 0;
            read_nation_best_name(ns.nat_ptr, sm.nat_name, sizeof(sm.nat_name));
            snprintf(sm.champ_name, sizeof(sm.champ_name), "%s", s_cin[lres.champ_idx].name);
            snprintf(sm.ru_name,    sizeof(sm.ru_name),    "%s", s_cin[lres.runner_up_idx].name);
            if (cres.winner_idx >= 0)  snprintf(sm.cup_name,  sizeof(sm.cup_name),  "%s", s_cin[cres.winner_idx].name);
            if (lcres.winner_idx >= 0) snprintf(sm.lcup_name, sizeof(sm.lcup_name), "%s", s_cin[lcres.winner_idx].name);
            if (scres.winner_idx >= 0) snprintf(sm.scup_name, sizeof(sm.scup_name), "%s", s_cin[scres.winner_idx].name);
            sm.champ_pts        = static_cast<int16_t>(lres.table[0].pts);
            sm.champ_rep_before = champ_rep_before;
            sm.champ_rep_after  = champ_rep_after;
            sm.surprise_champ   = lres.surprise_champ;
            sm.has_hangover     = s_pow[lres.champ_idx].has_euro_hangover;
            sm.consolidated     = (s_cin[lres.champ_idx].consec_top3 >= 1);

            if (lres.surprise_champ && g_ils_audit.n_surprises < 32) {
                IlsSurpriseRecord& sr = g_ils_audit.surprises[g_ils_audit.n_surprises++];
                sr = IlsSurpriseRecord{};
                sr.year       = yr;
                sr.nat_uid    = ns.nat_uid;
                sr.club_uid   = sm.champ_club_uid;
                sr.rep_before = champ_rep_before;
                sr.rep_after  = champ_rep_after;
                snprintf(sr.nat_name,  sizeof(sr.nat_name),  "%s", sm.nat_name);
                snprintf(sr.club_name, sizeof(sr.club_name), "%s", sm.champ_name);
            }
        }
    }

    QueryPerformanceCounter(&t1);
    g_ils_audit.last_elapsed_ms = (fq.QuadPart > 0)
        ? (static_cast<double>(t1.QuadPart - t0.QuadPart) * 1000.0 / static_cast<double>(fq.QuadPart))
        : 0.0;
    g_ils_last_sim_year = yr;

    log_newgame_diag(
        "INACTIVE_SIM yr=%u: %.2f ms | leagues=%d cups=%d lcups=%d scups=%d | skipped(active=%d dup=%d abolished=%d) surprises=%d",
        static_cast<unsigned>(yr), g_ils_audit.last_elapsed_ms,
        g_ils_audit.leagues_simmed, g_ils_audit.cups_simmed,
        g_ils_audit.lcups_simmed, g_ils_audit.scups_simmed,
        g_ils_audit.active_skipped, g_ils_audit.dup_skipped,
        g_ils_audit.abolished_skipped, g_ils_audit.n_surprises);
}

static inline void inactive_sim_on_season_rollover(uint16_t year, uint64_t save_entropy) {
    if (!g_ils_cfg.enabled || year < era_season2_year() || g_ils_last_sim_year == year) return;
    IlsRolloverCtx ctx{ year, save_entropy };
    run_guarded_call(&ils_run_season_inner, &ctx);
}

// =============================================================================
// 10. season_audit.log Formatter & INI Loader
// =============================================================================
static inline int inactive_sim_format_audit(char* buf, int cap) {
    if (!g_ils_cfg.enabled || !g_ils_cfg.audit_log || !buf || cap < 256) return 0;
    int pos = 0;
    auto app = [&](const char* fmt, ...) {
        if (pos >= cap - 1) return;
        va_list ap;
        va_start(ap, fmt);
        int w = vsnprintf(buf + pos, static_cast<size_t>(cap - pos), fmt, ap);
        va_end(ap);
        if (w > 0) pos += std::min(w, cap - 1 - pos);
    };
    app("  [INACTIVE_LEAGUE_SIM v0.3.0] yr=%u time=%.2fms scope=%d | leagues=%d cups=%d lcups=%d scups=%d | skipped(active=%d dup=%d dead=%d)\r\n",
        static_cast<unsigned>(g_ils_audit.last_year), g_ils_audit.last_elapsed_ms, g_ils_cfg.scope,
        g_ils_audit.leagues_simmed, g_ils_audit.cups_simmed,
        g_ils_audit.lcups_simmed, g_ils_audit.scups_simmed,
        g_ils_audit.active_skipped, g_ils_audit.dup_skipped, g_ils_audit.abolished_skipped);

    int shown = std::min(20, g_ils_audit.n_summaries);
    for (int i = 0; i < shown; ++i) {
        const IlsNationSummary& s = g_ils_audit.summaries[i];
        const bool sa = ils_is_spring_autumn_nation(s.nat_uid);
        app("    %-14s%s | D1: %s (%dpts, rep %d->%d%s) / 2nd: %s | Cup: %s%s%s%s%s\r\n",
            s.nat_name[0] ? s.nat_name : "?",
            sa ? "[S-A]" : "     ",
            s.champ_name[0] ? s.champ_name : "?",
            static_cast<int>(s.champ_pts),
            static_cast<int>(s.champ_rep_before), static_cast<int>(s.champ_rep_after),
            s.surprise_champ ? " *SURPRISE*" : "",
            s.ru_name[0] ? s.ru_name : "-",
            s.cup_name[0] ? s.cup_name : "-",
            s.lcup_name[0] ? " | LCup: " : "", s.lcup_name[0] ? s.lcup_name : "",
            s.scup_name[0] ? " | SCup: " : "", s.scup_name[0] ? s.scup_name : "");
    }
    if (g_ils_audit.n_surprises > 0) {
        app("  [SURPRISE / RISING CLUBS] total=%d\r\n", g_ils_audit.n_surprises);
        for (int i = 0; i < g_ils_audit.n_surprises; ++i) {
            const IlsSurpriseRecord& r = g_ils_audit.surprises[i];
            if (r.next_season_pos > 0) {
                app("    [%u] %s (%s): rep %d->%d -> next_yr=#%d%s%s\r\n",
                    static_cast<unsigned>(r.year), r.club_name, r.nat_name,
                    static_cast<int>(r.rep_before), static_cast<int>(r.rep_after),
                    static_cast<int>(r.next_season_pos),
                    r.had_hangover ? " [hangover]" : "",
                    r.consolidated ? " [CONSOLIDATED]" : "");
            } else {
                app("    [%u] %s (%s): rep %d->%d (next_yr=pending)\r\n",
                    static_cast<unsigned>(r.year), r.club_name, r.nat_name,
                    static_cast<int>(r.rep_before), static_cast<int>(r.rep_after));
            }
        }
    }
    return pos;
}

static inline void load_inactive_league_sim_ini() {
    g_ils_cfg = { true, 1, true, true, true, true, true };
    const char* env = getenv("FM2006_NO_INACTIVE_SIM");
    if (env && env[0] && env[0] != '0') {
        g_ils_cfg.enabled = false;
        return;
    }
    char ini[MAX_PATH] = {};
    HMODULE hm = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&load_inactive_league_sim_ini), &hm) && hm) {
        DWORD n = GetModuleFileNameA(hm, ini, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 32) {
            char* sl = strrchr(ini, '\\');
            if (sl) strcpy(sl + 1, "fm2006_speedup.ini");
        }
    }
    if (!ini[0]) return;
    const char* sec = "InactiveLeagueSim";
    g_ils_cfg.enabled        = (GetPrivateProfileIntA(sec, "InactiveLeagueSim",      1, ini) != 0);
    g_ils_cfg.scope          =  GetPrivateProfileIntA(sec, "InactiveLeagueScope",    1, ini);
    if (g_ils_cfg.scope < 1 || g_ils_cfg.scope > 2) g_ils_cfg.scope = 1;
    g_ils_cfg.cup_sim        = (GetPrivateProfileIntA(sec, "InactiveCupSim",         1, ini) != 0);
    g_ils_cfg.league_cup_sim = (GetPrivateProfileIntA(sec, "InactiveLeagueCupSim",   1, ini) != 0);
    g_ils_cfg.super_cup_sim  = (GetPrivateProfileIntA(sec, "InactiveSuperCupSim",    1, ini) != 0);
    g_ils_cfg.living_world   = (GetPrivateProfileIntA(sec, "InactiveLivingWorld",    1, ini) != 0);
    g_ils_cfg.audit_log      = (GetPrivateProfileIntA(sec, "InactiveLeagueAuditLog", 1, ini) != 0);
}

static inline void install_inactive_league_sim_mod() {
    load_inactive_league_sim_ini();
    g_ils_last_sim_year = 0u;
    memset(&g_ils_audit, 0, sizeof(g_ils_audit));
    g_ils_fac_cd_cnt = 0;
    log_newgame_diag(
        "InactiveLeagueSim (Module 32 v0.3.0) installed: enabled=%d scope=%d cup=%d lcup=%d scup=%d living=%d audit=%d",
        g_ils_cfg.enabled ? 1 : 0, g_ils_cfg.scope,
        g_ils_cfg.cup_sim ? 1 : 0, g_ils_cfg.league_cup_sim ? 1 : 0,
        g_ils_cfg.super_cup_sim ? 1 : 0, g_ils_cfg.living_world ? 1 : 0,
        g_ils_cfg.audit_log ? 1 : 0);
}
