// ============================================================================
// finance_sync_mod.h — Module 22 (DLL v61 -> recalibrated v62): FM 2024
// Calibrated Two-Component Recurring Revenue & Wage-Budget Synchronization
// harmonized with v62 Universal Currency Scaling (x2.80 display / ~0.50x internal).
//
// Bridges FM 2006's 2005-era commercial/TV revenues with modern 2024/25
// recalibrated internal wage bills (0.196x FM24 = £25M-£50M/yr internal,
// displaying as €100M-€205M/yr at x2.80 EUR) WITHOUT cash hoarding:
//   1. Hooks CLUB_FINANCE::process_monthly_update (0x00A84C00):
//      Reads LIVE club reputation (0x00A2A570), LIVE senior division COMP*
//      (club+0x68 -> team0+0x68 -> comp+0x70 rep 1..20 & div_uid), nation_uid
//      (club+0xDC), and balance (cf+0x04). Computes TWO grounded components:
//        (a) Division Equal-Share Broadcast/TV Bridge (tracks promotion,
//            relegation & Module 18 DynamicLeagueRep):
//              - EPL (div_uid=11 / ENG div_rep>=19): +£550k/mo (+£6.6M/yr int = +€26.8M/yr disp)
//              - Top-4 D1 & KSA D1 (div_rep>=17):    +£280k/mo (+£3.36M/yr int = +€13.6M/yr disp)
//              - Upper D1 (div_rep 13..16):          +£85k..£165k/mo
//              - Mid D1 / Top-5 D2 (div_rep 11..12): +£36k/mo
//              - Lower leagues (div_rep <= 9 or club_rep < 3500): £0
//        (b) Global Commercial & Sponsorship Scale (club_rep >= 5000,
//            damped 0.30x if temporarily relegated below div_rep 14, e.g. Schalke):
//              - Smooth quadratic scale up to +£950k/mo (+£11.4M/yr int = +€46.3M/yr disp)
//      Applies a smooth wealth-saturation damper (£75M -> £175M internal =
//      €305M -> €710M displayed, >12x below INT32_MAX) and credits via
//      ACTUAL_CLUB_FINANCE::add_merchandising_income (vtable +0x88 = 0x00A7CA20).
//   2. Hooks CLUB_FINANCE::calc_wage_budget (0x00A7C3D0):
//      Aligns annual wage budget capacity with recurring revenue bridge
//      (tightened for indebted clubs; £80M/yr internal = €325M/yr display cap).
//   3. Fully INI-toggleable via [FinanceSync] in fm2006_speedup.ini and
//      FM2006_NO_FINANCE_SYNC=1 kill-switch; 100% VEH-guarded via run_guarded_call.
// ============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <math.h>
#include <stdio.h>

static constexpr uintptr_t VA_CF_MONTHLY_UPDATE      = 0x00A84C00u; // void __thiscall(CLUB_FINANCE*)
static constexpr uintptr_t VA_CF_CALC_WAGE_BUDGET    = 0x00A7C3D0u; // int32_t __thiscall(CLUB_FINANCE*, u8)
static constexpr uintptr_t VA_ACTUAL_CF_VTABLE       = 0x010EFE20u; // ACTUAL_CLUB_FINANCE primary vtable
static constexpr uintptr_t VA_CLUB_GET_REP           = 0x00A2A570u; // int16_t __thiscall(CLUB*)

struct FinanceSyncConfig {
    bool    enabled;
    bool    monthly_rev_sync;
    bool    wage_budget_sync;
    bool    log_summary;
    int32_t wealth_taper_start; // internal GBP (default 75,000,000 -> ~€305M display)
    int32_t wealth_ceiling;     // internal GBP (default 175,000,000 -> ~€710M display)
};

static FinanceSyncConfig g_finsync_cfg = {
    true, true, true, true, 75000000, 175000000
};

static volatile LONG     g_finsync_installed       = 0;
static volatile uint32_t g_finsync_monthly_calls   = 0;
static volatile uint32_t g_finsync_credits_applied = 0;
static volatile uint32_t g_finsync_wealth_capped   = 0;
static volatile uint32_t g_finsync_wb_adjusts      = 0;
static volatile int32_t  g_finsync_max_credit      = 0;
static volatile uint64_t g_finsync_total_credited  = 0;

using CfMonthlyUpdateFn  = void    (__thiscall*)(void* cf);
using CfCalcWageBudgetFn = int32_t (__thiscall*)(void* cf, uint8_t flag);
using CfAddIncomeFn      = void    (__thiscall*)(void* cf, int32_t amount);
using ClubGetRepFn       = int16_t (__thiscall*)(void* club);

static CfMonthlyUpdateFn  g_orig_cf_monthly_update   = nullptr;
static CfCalcWageBudgetFn g_orig_cf_calc_wage_budget = nullptr;

// Pure, deterministic nation commercial multiplier (calibrated to FM 2024 2430_fm)
static inline double finance_sync_nation_comm_tier(int32_t nat_uid) {
    if (nat_uid == 765) return 1.00; // ENG
    if (nat_uid == 796 || nat_uid == 771 || nat_uid == 776 ||
        nat_uid == 769 || nat_uid == 133) {
        return 0.88; // ESP, GER, ITA, FRA, KSA
    }
    if (nat_uid == 784 || nat_uid == 788 || nat_uid == 757 || nat_uid == 799 ||
        nat_uid == 1651 || nat_uid == 379 || nat_uid == 390 || nat_uid == 791 ||
        nat_uid == 793 || nat_uid == 755 || nat_uid == 798 || nat_uid == 772 ||
        nat_uid == 764 || nat_uid == 116) {
        return 0.45; // NED, POR, BEL, TUR, BRA, MEX, USA, RUS, SCO, AUT, SUI, GRE, DEN, JPN
    }
    if (nat_uid == 800 || nat_uid == 763 || nat_uid == 787 || nat_uid == 761 ||
        nat_uid == 802 || nat_uid == 786 || nat_uid == 797 || nat_uid == 790 ||
        nat_uid == 1649 || nat_uid == 135 || nat_uid == 775 || nat_uid == 773 ||
        nat_uid == 760 || nat_uid == 762 || nat_uid == 794 || nat_uid == 1653 ||
        nat_uid == 1652 || nat_uid == 1435) {
        return 0.24; // UKR, CZE, POL, CRO, SRB, NOR, SWE, ROU, ARG, KOR, ISR, HUN, BUL, CYP, SVK, COL, CHI, AUS
    }
    return 0.10;
}

// Pure division-aware monthly credit calculation (directly unit-tested in x86 test suite!)
//   div_rep: COMP+0x70 (1..20, or 0 if unknown/inactive)
//   div_uid: COMP UID (e.g. 11=EPL, 67=LaLiga, 22=BL, 32=SerieA, 16=Ligue1, 12=Championship, 23=2.BL)
static inline int32_t finance_sync_compute_monthly_credit(int32_t rep, int32_t nat_uid, int32_t balance,
                                                          int32_t div_rep     = 0,
                                                          int32_t div_uid     = -1,
                                                          int32_t taper_start = 75000000,
                                                          int32_t ceiling     = 175000000) {
    if (rep < 3500 || rep > 10000) return 0;
    if (ceiling <= taper_start) ceiling = taper_start + 1;
    if (balance >= ceiling) return 0;

    // 1. Division Equal-Share Broadcast/TV Bridge (tracks live promotion/relegation & DynamicLeagueRep!)
    //    Recalibrated in v62 (~0.48x internal) to match 0.56x wages & x2.80 display scale!
    double tv_mo = 0.0;
    if (div_uid == 11 || (nat_uid == 765 && div_rep >= 19)) {
        // English Premier League equal-share global TV deal (+£6.6M/yr internal = +€26.8M/yr display)
        tv_mo = 550000.0;
    } else if (div_uid == 67 || div_uid == 22 || div_uid == 32 || div_uid == 16 || div_rep >= 17) {
        // La Liga / Bundesliga / Serie A / Ligue 1 / Top-tier D1 (+£3.36M/yr internal = +€13.6M/yr display)
        tv_mo = 280000.0;
    } else if (div_rep >= 15) {
        tv_mo = 165000.0;  // +£1.98M/yr internal (+€8.0M/yr display)
    } else if (div_rep >= 13) {
        tv_mo = 85000.0;   // +£1.02M/yr internal (+€4.1M/yr display)
    } else if (div_rep >= 11) {
        tv_mo = 36000.0;   // +£0.43M/yr internal (+€1.75M/yr display)
    } else if (div_rep >= 9 && rep >= 5000) {
        tv_mo = 12000.0;   // +£0.14M/yr internal
    } else if (div_rep == 0 && rep >= 5500) {
        // Fallback if club division pointer is temporarily unset (unloaded inactive nation)
        tv_mo = finance_sync_nation_comm_tier(nat_uid) * 170000.0;
    }

    // 2. Global Commercial / Sponsorship / Matchday-Modernization Scale (club_rep >= 5000)
    double comm_mo = 0.0;
    if (rep >= 5000) {
        double r_norm = static_cast<double>(rep - 5000) / 4500.0;
        if (r_norm < 0.0) r_norm = 0.0;
        if (r_norm > 1.0) r_norm = 1.0;
        double nat_c = finance_sync_nation_comm_tier(nat_uid);
        // Relegated giants (e.g. Schalke in 2. BL div_rep=12) retain ~30% commercial reach vs top flight
        double div_damp = (div_rep > 0 && div_rep < 14) ? 0.30 : ((div_rep > 0 && div_rep < 16) ? 0.65 : 1.00);
        comm_mo = nat_c * div_damp * 950000.0 * (r_norm * r_norm);
    }

    double total_mo = tv_mo + comm_mo;

    // 3. Smooth Wealth-Saturation Damper (£75M -> £175M internal = €305M -> €710M display)
    if (balance > taper_start) {
        double damp = static_cast<double>(ceiling - balance) / static_cast<double>(ceiling - taper_start);
        if (damp < 0.0) damp = 0.0;
        total_mo *= damp;
    }

    int32_t credit = static_cast<int32_t>(total_mo + 0.5);
    if (credit < 0) return 0;
    if (credit > 1600000) credit = 1600000; // £19.2M/yr internal (£53.8M / €78M display) absolute cap
    if (balance > 1500000000 - credit) return 0;
    return credit;
}

// Pure annual wage-budget sync (strictly backed by recurring revenue bridge; never weakens debt discipline)
static inline int32_t finance_sync_adjust_wage_budget(int32_t base_wb, int32_t rep, int32_t nat_uid,
                                                      int32_t balance, int32_t div_rep = 0, int32_t div_uid = -1) {
    if (base_wb <= 0 || rep < 4500 || rep > 10000) return base_wb;
    if (balance < -12000000) return base_wb; // Severely distressed club (-€49M display) keeps strict vanilla cap

    int32_t ref_bal = (balance > 0) ? balance : 0;
    int32_t mo_bridge = finance_sync_compute_monthly_credit(
        rep, nat_uid, ref_bal, div_rep, div_uid, 100000000, 225000000);
    if (mo_bridge <= 0) return base_wb;

    double ann_bridge = static_cast<double>(mo_bridge) * 12.0;
    double share = (balance >= 0) ? 0.85 : 0.35; // Indebted clubs stay genuinely constrained!
    double add = ann_bridge * share;

    if (rep >= 7500 && balance >= 5000000 && (div_rep == 0 || div_rep >= 15)) {
        add += static_cast<double>(base_wb) * 0.25;
    }

    int64_t target = static_cast<int64_t>(base_wb) + static_cast<int64_t>(add + 0.5);
    if (target < base_wb) target = base_wb;
    if (target > 80000000) target = 80000000; // £80M/yr internal (€325M/yr display) hard cap
    return static_cast<int32_t>(target);
}

// Safe helper to read senior team's live division COMP* (rep 1..20 & uid) from CLUB*
// Block 3 fix: TEAM.cur_div is binary-verified at [TEAM + 0x54] (fallback [TEAM + 0x58]), NOT [TEAM + 0x68]!
static inline void finance_sync_read_club_div(const void* club, int32_t* out_div_rep, int32_t* out_div_uid) {
    *out_div_rep = 0;
    *out_div_uid = -1;
    if (!is_plausible_ptr(club)) return;
    const uint8_t* cb = reinterpret_cast<const uint8_t*>(club);
    int8_t tcnt = *reinterpret_cast<const int8_t*>(cb + 0x6C);
    if (tcnt <= 0 || tcnt > 16) return;
    void* const* teams = *reinterpret_cast<void* const* const*>(cb + 0x68);
    if (!is_plausible_ptr(teams)) return;
    const uint8_t* t0 = reinterpret_cast<const uint8_t*>(teams[0]);
    if (!is_plausible_ptr(t0)) return;
    const uint8_t* div = *reinterpret_cast<const uint8_t* const*>(t0 + 0x54);
    if (!is_plausible_ptr(div)) div = *reinterpret_cast<const uint8_t* const*>(t0 + 0x58);
    if (!is_plausible_ptr(div)) return;
    if (div[0x73] != 0u) return; // domestic league only
    int16_t drep = *reinterpret_cast<const int16_t*>(div + 0x70);
    if (drep >= 1 && drep <= 20) {
        *out_div_rep = static_cast<int32_t>(drep);
    }
    *out_div_uid = safe_get_uid(const_cast<uint8_t*>(div));
}

struct FinanceSyncMonthlyCtx {
    void* cf;
};

static void __cdecl finance_sync_monthly_inner(void* raw_arg) {
    auto* ctx = reinterpret_cast<FinanceSyncMonthlyCtx*>(raw_arg);
    void* cf = ctx->cf;
    if (!is_plausible_ptr(cf)) return;

    uintptr_t vt = *reinterpret_cast<const uintptr_t*>(cf);
    if (vt != VA_ACTUAL_CF_VTABLE) return;

    void* club = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(cf) + 0x08);
    if (!is_plausible_ptr(club)) return;

    int32_t rep = static_cast<int32_t>(reinterpret_cast<ClubGetRepFn>(VA_CLUB_GET_REP)(club));
    if (rep < 3500 || rep > 10000) return;

    void* nat = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(club) + 0xDC);
    int32_t nat_uid = is_plausible_ptr(nat) ? safe_get_uid(nat) : -1;
    int32_t bal = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(cf) + 0x04);

    if (bal >= g_finsync_cfg.wealth_ceiling) {
        ++g_finsync_wealth_capped;
        return;
    }

    int32_t div_rep = 0, div_uid = -1;
    finance_sync_read_club_div(club, &div_rep, &div_uid);

    int32_t credit = finance_sync_compute_monthly_credit(
        rep, nat_uid, bal, div_rep, div_uid,
        g_finsync_cfg.wealth_taper_start, g_finsync_cfg.wealth_ceiling);
    if (!era_is_modern_formats()) {
        double frac = era_economy_bridge_fraction_pure(era_economy_current_multiplier());
        credit = era_economy_scale_i32_safe_pure(credit, frac);
    }
    if (credit <= 0) return;

    // ACTUAL_CLUB_FINANCE::add_merchandising_income (vtable +0x88 -> 0x00A7CA20)
    // Atomically updates balance (+0x04) + Monthly/Season/Year income ledgers (+0x6C/+0x100/+0x1C8)
    void** vtbl = reinterpret_cast<void**>(vt);
    auto add_merch = reinterpret_cast<CfAddIncomeFn>(vtbl[0x88 / 4]);
    if (!is_plausible_ptr(reinterpret_cast<void*>(add_merch))) return;
    add_merch(cf, credit);

    ++g_finsync_credits_applied;
    g_finsync_total_credited += static_cast<uint64_t>(credit);
    if (credit > g_finsync_max_credit) g_finsync_max_credit = credit;
}

static void __fastcall hook_cf_monthly_update(void* cf, void* /*edx*/) {
    if (g_orig_cf_monthly_update) {
        g_orig_cf_monthly_update(cf);
    }
    ++g_finsync_monthly_calls;
    bool active_era = era_is_modern_formats() || era_economy_is_active_for_current_era();
    if (g_finsync_cfg.enabled && g_finsync_cfg.monthly_rev_sync && active_era && is_plausible_ptr(cf)) {
        FinanceSyncMonthlyCtx ctx{ cf };
        run_guarded_call(&finance_sync_monthly_inner, &ctx);
    }
}

struct FinanceSyncWbCtx {
    void*   cf;
    int32_t base_wb;
    int32_t out_wb;
};

static void __cdecl finance_sync_wb_inner(void* raw_arg) {
    auto* ctx = reinterpret_cast<FinanceSyncWbCtx*>(raw_arg);
    ctx->out_wb = ctx->base_wb;
    void* cf = ctx->cf;
    if (!is_plausible_ptr(cf) || ctx->base_wb <= 0) return;

    void* club = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(cf) + 0x08);
    if (!is_plausible_ptr(club)) return;

    int32_t rep = static_cast<int32_t>(reinterpret_cast<ClubGetRepFn>(VA_CLUB_GET_REP)(club));
    if (rep < 4500 || rep > 10000) return;

    void* nat = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(club) + 0xDC);
    int32_t nat_uid = is_plausible_ptr(nat) ? safe_get_uid(nat) : -1;
    int32_t bal = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(cf) + 0x04);
    int32_t div_rep = 0, div_uid = -1;
    finance_sync_read_club_div(club, &div_rep, &div_uid);

    int32_t adj = finance_sync_adjust_wage_budget(ctx->base_wb, rep, nat_uid, bal, div_rep, div_uid);
    if (!era_is_modern_formats() && adj > ctx->base_wb) {
        double frac = era_economy_bridge_fraction_pure(era_economy_current_multiplier());
        int32_t delta = era_economy_scale_i32_safe_pure(adj - ctx->base_wb, frac);
        adj = era_economy_scale_i32_safe_pure(ctx->base_wb + delta, 1.0);
    }
    if (adj > ctx->base_wb) {
        ctx->out_wb = adj;
        ++g_finsync_wb_adjusts;
    }
}

static int32_t __fastcall hook_cf_calc_wage_budget(void* cf, void* /*edx*/, uint8_t flag) {
    int32_t base_wb = g_orig_cf_calc_wage_budget ? g_orig_cf_calc_wage_budget(cf, flag) : 0;
    bool active_era = era_is_modern_formats() || era_economy_is_active_for_current_era();
    if (g_finsync_cfg.enabled && g_finsync_cfg.wage_budget_sync && active_era && base_wb > 0 && is_plausible_ptr(cf)) {
        FinanceSyncWbCtx ctx{ cf, base_wb, base_wb };
        run_guarded_call(&finance_sync_wb_inner, &ctx);
        return ctx.out_wb;
    }
    return base_wb;
}

static void finance_sync_load_ini() {
    char ini_path[MAX_PATH] = {};
    if (GetModuleFileNameA(nullptr, ini_path, MAX_PATH) == 0) return;
    char* slash = strrchr(ini_path, '\\');
    if (slash) strcpy(slash + 1, "fm2006_speedup.ini");
    else strcpy(ini_path, "fm2006_speedup.ini");

    g_finsync_cfg.enabled          = GetPrivateProfileIntA("FinanceSync", "enabled", 1, ini_path) != 0;
    g_finsync_cfg.monthly_rev_sync = GetPrivateProfileIntA("FinanceSync", "monthly_rev_sync", 1, ini_path) != 0;
    g_finsync_cfg.wage_budget_sync = GetPrivateProfileIntA("FinanceSync", "wage_budget_sync", 1, ini_path) != 0;
    g_finsync_cfg.log_summary      = GetPrivateProfileIntA("FinanceSync", "log_summary", 1, ini_path) != 0;
    int taper_m = GetPrivateProfileIntA("FinanceSync", "wealth_taper_start_m", 75, ini_path);
    int ceil_m  = GetPrivateProfileIntA("FinanceSync", "wealth_ceiling_m", 175, ini_path);
    if (taper_m < 25)   taper_m = 25;
    if (taper_m > 300)  taper_m = 300;
    if (ceil_m < taper_m + 30) ceil_m = taper_m + 30;
    if (ceil_m > 600)   ceil_m = 600;
    g_finsync_cfg.wealth_taper_start = taper_m * 1000000;
    g_finsync_cfg.wealth_ceiling     = ceil_m  * 1000000;
}

static void install_finance_sync_hooks() {
    if (GetEnvironmentVariableA("FM2006_NO_FINANCE_SYNC", nullptr, 0) > 0) {
        g_finsync_cfg.enabled = false;
        log_newgame_diag("FINANCE_SYNC v61: disabled by FM2006_NO_FINANCE_SYNC");
        return;
    }
    finance_sync_load_ini();
    if (!g_finsync_cfg.enabled) {
        log_newgame_diag("FINANCE_SYNC v61: disabled by [FinanceSync] enabled=0 in fm2006_speedup.ini");
        return;
    }

    // Both 0x00A84C00 & 0x00A7C3D0 have verified 6B prolog: 55 8B EC 83 E4 F8
    static const uint8_t exp_prolog[6] = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
    bool ok_mo = false, ok_wb = false;

    if (g_finsync_cfg.monthly_rev_sync) {
        g_orig_cf_monthly_update = reinterpret_cast<CfMonthlyUpdateFn>(
            install_hook(VA_CF_MONTHLY_UPDATE, exp_prolog, sizeof(exp_prolog),
                         reinterpret_cast<void*>(&hook_cf_monthly_update), true));
        ok_mo = (g_orig_cf_monthly_update != nullptr);
    }
    if (g_finsync_cfg.wage_budget_sync) {
        g_orig_cf_calc_wage_budget = reinterpret_cast<CfCalcWageBudgetFn>(
            install_hook(VA_CF_CALC_WAGE_BUDGET, exp_prolog, sizeof(exp_prolog),
                         reinterpret_cast<void*>(&hook_cf_calc_wage_budget), true));
        ok_wb = (g_orig_cf_calc_wage_budget != nullptr);
    }

    if (ok_mo || ok_wb) {
        InterlockedExchange(&g_finsync_installed, 1);
    }
    log_newgame_diag("FINANCE_SYNC v62 installed: monthly=%d wb=%d taper=£%dM..£%dM int (division-aware TV+Commercial)",
                     ok_mo ? 1 : 0, ok_wb ? 1 : 0,
                     g_finsync_cfg.wealth_taper_start / 1000000,
                     g_finsync_cfg.wealth_ceiling / 1000000);
}
