// ============================================================================
// currency_scale_mod.h — Module 23 (DLL v62): Universal Inflation Display
// Scaling & Exact Round-Trip Input for ALL 53 Currencies (incl. GBP, EUR, USD)
// in Football Manager 2006 (v6.0.2f72973).
//
// Binary architecture verified in fm2006_2024.exe:
//   - All monetary values inside the FM 2006 AI engine are stored as internal
//     GBP int32_t ([CASH + 4]).
//   - Built-in & DB-loaded currency table: g_currencies[53] @ 0x014EDEC0
//     (stride 0x78 = 120B; +0x00 double exchange_rate, +0x08 double approx_rate,
//     +0x10 double unit_step).
//   - Single active display currency: g_active_currency @ 0x014EF798
//     (+0x00 exchange_rate, +0x08 approx_rate, +0x10 unit_step = 0x014EF7A8)
//     and active index int8_t @ 0x0130EAEC.
//   - ZERO special-casing for GBP anywhere in CASH:
//       * CASH::to_display_amount     (0x00C6B920): int64(gbp * [0x014EF798])
//       * CASH::set_from_display_amount(0x00C6C750): gbp = int32(disp / [0x014EF798])
//       * CASH::step_up / step_down   (0x00C6C7E0 / 0x00C6C930): +/- step & / [0x014EF798]
//       * CASH::convert_between_curr  (0x00C6CA00, 229 internal callers):
//           val / (rate(src)*M) * (rate(dst)*M) -> M cancels out identically (1.000x),
//           preserving UEFA CHF prize money & MLS USD salary cap invariance!
//
// Hooks installed (all VEH-guarded, INI-toggleable, kill-switch FM2006_NO_CURRENCY_SCALE=1):
//   1. CASH::set_currency (0x00C6BA10): scales active [0x014EF798] & [0x014EF7A0]
//      by multiplier M without mutating g_currencies[53] (zero double-scaling!).
//      Leaves unit_step [0x014EF7A8] unscaled so UI rounding steps stay crisp
//      (€100k / €500k / €1M / €5M and €5k / €10k / €25k/wk).
//   2. CURRENCY_RECORD::sync_to_cash (0x00AAEAB0): when DB loads currency rates
//      into g_currencies[ui], immediately refreshes active [0x014EF798] if ui == active_idx.
//   3. CASH::set_from_display_amount (0x00C6C750): replaces x87 truncation-toward-zero
//      with nearest-integer rounding (llround) + INT32_MIN..INT32_MAX saturation so
//      reverse input (transfer offers, contract wages, sliders) round-trips cleanly.
// ============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static constexpr uintptr_t VA_CASH_SET_CURRENCY       = 0x00C6BA10u; // uint8_t __cdecl(int8_t idx)
static constexpr uintptr_t VA_CASH_SET_FROM_DISPLAY   = 0x00C6C750u; // void __thiscall(CASH*, int64_t, int8_t)
static constexpr uintptr_t VA_CURR_REC_SYNC_TO_CASH   = 0x00AAEAB0u; // void __thiscall(CURRENCY_RECORD*)
static constexpr uintptr_t VA_CURR_UID_TO_UI_IDX      = 0x00AAE750u; // int8_t __cdecl(int32_t uid)

static constexpr uintptr_t VA_CASH_CURR_TABLE         = 0x014EDEC0u; // 53 * 0x78 bytes
static constexpr uintptr_t VA_CASH_ACTIVE_RATE        = 0x014EF798u; // double exchange_rate
static constexpr uintptr_t VA_CASH_ACTIVE_APPROX      = 0x014EF7A0u; // double approx_rate
static constexpr uintptr_t VA_CASH_ACTIVE_STEP        = 0x014EF7A8u; // double unit_step
static constexpr uintptr_t VA_CASH_ACTIVE_IDX         = 0x0130EAECu; // int8_t active_idx (0..52)
static constexpr uintptr_t VA_CASH_CURR_INITED        = 0x014EDEB8u; // uint8_t table_inited
static constexpr size_t    CASH_CURR_STRIDE           = 0x78u;
static constexpr int       CASH_CURR_COUNT            = 53;

struct CurrencyScaleConfig {
    bool   enabled;
    double multiplier;   // Default 2.80 (Haaland ~€42M -> ~€118M; £29M -> ~£81M)
    bool   round_input;  // Nearest-integer rounding on reverse input (default true)
    bool   log_changes;
};

static CurrencyScaleConfig g_curr_scale_cfg = {
    true, 2.80, true, true
};

static volatile LONG     g_curr_scale_installed      = 0;
static volatile uint32_t g_curr_scale_set_calls      = 0;
static volatile uint32_t g_curr_scale_db_syncs       = 0;
static volatile uint32_t g_curr_scale_input_calls    = 0;
static volatile int32_t  g_curr_scale_last_idx       = -1;

using CashSetCurrencyFn     = uint8_t (__cdecl*)(int8_t idx);
using CashSetFromDisplayFn  = void    (__thiscall*)(void* cash_this, int64_t disp_amt, int8_t curr_idx);
using CurrRecSyncToCashFn   = void    (__thiscall*)(void* rec_this);
using CurrUidToIdxFn        = int8_t  (__cdecl*)(int32_t uid);

static CashSetCurrencyFn    g_orig_cash_set_currency     = nullptr;
static CashSetFromDisplayFn g_orig_cash_set_from_display = nullptr;
static CurrRecSyncToCashFn  g_orig_curr_rec_sync_to_cash = nullptr;

// Pure, directly unit-tested helpers for currency scaling & reverse input round-trip
static inline double currency_scale_effective_rate(double base_rate, double multiplier, bool enabled) {
    if (!enabled || multiplier <= 0.0 || base_rate <= 0.0) return base_rate;
    return base_rate * multiplier;
}

static inline int64_t currency_scale_to_display_exact(int32_t internal_gbp, double eff_rate) {
    if (internal_gbp == 0 || eff_rate <= 0.0) return 0;
    double v = static_cast<double>(internal_gbp) * eff_rate;
    return static_cast<int64_t>(v); // matches x87 _ftol2 truncation in 0x00C6B920
}

static inline int32_t currency_scale_from_display_rounded(int64_t disp_amt, double eff_rate, bool round_nearest) {
    if (disp_amt == 0 || eff_rate <= 0.0) return 0;
    double raw = static_cast<double>(disp_amt) / eff_rate;
    double adj = raw;
    if (round_nearest) {
        adj = (raw >= 0.0) ? floor(raw + 0.5) : ceil(raw - 0.5);
    }
    if (adj >= 2147483647.0)  return 2147483647;
    if (adj <= -2147483648.0) return (-2147483647 - 1);
    return static_cast<int32_t>(adj);
}

static inline int64_t currency_scale_convert_between(int64_t amount, double src_base_rate,
                                                     double dst_base_rate, double multiplier) {
    if (amount == 0 || src_base_rate <= 0.0 || dst_base_rate <= 0.0) return 0;
    double eff_src = currency_scale_effective_rate(src_base_rate, multiplier, true);
    double eff_dst = currency_scale_effective_rate(dst_base_rate, multiplier, true);
    int32_t tmp_gbp = static_cast<int32_t>(static_cast<double>(amount) / eff_src);
    return currency_scale_to_display_exact(tmp_gbp, eff_dst);
}

static inline double currency_scale_resolve_active_mult() {
    return era_economy_effective_currency_mult_pure(
        era_start_year(),
        era_economy_read_live_year(),
        era_is_modern_formats(),
        g_curr_scale_cfg.multiplier,
        g_curr_scale_cfg.enabled,
        g_era_econ_cfg.dynamic_economy,
        g_era_econ_cfg.cap_mult);
}

// Re-derive active rate directly from clean g_currencies[idx] * multiplier (idempotent, never double-scales!)
static void __cdecl currency_scale_apply_active_inner(void* raw_idx) {
    int8_t idx = static_cast<int8_t>(reinterpret_cast<intptr_t>(raw_idx));
    if (idx < 0 || idx >= CASH_CURR_COUNT) return;
    if (*reinterpret_cast<const uint8_t*>(VA_CASH_CURR_INITED) == 0u) return;

    const uint8_t* entry = reinterpret_cast<const uint8_t*>(
        VA_CASH_CURR_TABLE + static_cast<size_t>(idx) * CASH_CURR_STRIDE);
    double base_rate   = *reinterpret_cast<const double*>(entry + 0x00);
    double base_approx = *reinterpret_cast<const double*>(entry + 0x08);
    if (base_rate <= 0.0) return;

    double mult = currency_scale_resolve_active_mult();
    *reinterpret_cast<double*>(VA_CASH_ACTIVE_RATE)   = base_rate * mult;
    *reinterpret_cast<double*>(VA_CASH_ACTIVE_APPROX) = base_approx * mult;
    // Deliberately leave VA_CASH_ACTIVE_STEP (0x014EF7A8) at clean base unit_step
    // so UI rounding & +/- spinbox increments remain crisp (€100k/€1M/€5M, €5k/€25k/wk).
}

static void currency_scale_refresh_active_live(const char* reason) {
    if (!g_in_fm2006_host) return;
    if (*reinterpret_cast<const uint8_t*>(VA_CASH_CURR_INITED) == 0u) return;
    int8_t cur_idx = *reinterpret_cast<const int8_t*>(VA_CASH_ACTIVE_IDX);
    if (cur_idx < 0 || cur_idx >= CASH_CURR_COUNT) return;
    run_guarded_call(&currency_scale_apply_active_inner,
                     reinterpret_cast<void*>(static_cast<intptr_t>(cur_idx)));
    if (g_curr_scale_cfg.log_changes) {
        double eff = *reinterpret_cast<const double*>(VA_CASH_ACTIVE_RATE);
        double mult = currency_scale_resolve_active_mult();
        log_newgame_diag("CURRENCY_SCALE refresh (%s): era=%s idx=%d eff_rate=%.4f (mult=%.3fx)",
                         reason ? reason : "?", g_era.profile_id,
                         static_cast<int>(cur_idx), eff, mult);
    }
}

static uint8_t __cdecl hook_cash_set_currency(int8_t idx) {
    uint8_t ok = g_orig_cash_set_currency ? g_orig_cash_set_currency(idx) : 0u;
    if (ok) {
        double mult = currency_scale_resolve_active_mult();
        if (mult > 0.0) {
            run_guarded_call(&currency_scale_apply_active_inner,
                             reinterpret_cast<void*>(static_cast<intptr_t>(idx)));
            ++g_curr_scale_set_calls;
            int32_t prev = g_curr_scale_last_idx;
            g_curr_scale_last_idx = static_cast<int32_t>(idx);
            if (g_curr_scale_cfg.log_changes && prev != static_cast<int32_t>(idx) && g_curr_scale_set_calls <= 16u) {
                double eff = *reinterpret_cast<const double*>(VA_CASH_ACTIVE_RATE);
                double stp = *reinterpret_cast<const double*>(VA_CASH_ACTIVE_STEP);
                log_newgame_diag("CURRENCY_SCALE v62: active idx=%d eff_rate=%.4f (mult=%.3fx) step=%.1f",
                                 static_cast<int>(idx), eff, mult, stp);
            }
        }
    }
    return ok;
}

static void __cdecl currency_scale_post_db_sync_inner(void* rec_this) {
    if (!is_plausible_ptr(rec_this)) return;
    int32_t uid = safe_get_uid(rec_this);
    if (uid <= 0) return;
    int8_t ui_idx = reinterpret_cast<CurrUidToIdxFn>(VA_CURR_UID_TO_UI_IDX)(uid);
    if (ui_idx < 0 || ui_idx >= CASH_CURR_COUNT) return;
    ++g_curr_scale_db_syncs;
    int8_t cur_idx = *reinterpret_cast<const int8_t*>(VA_CASH_ACTIVE_IDX);
    if (cur_idx == ui_idx) {
        currency_scale_apply_active_inner(reinterpret_cast<void*>(static_cast<intptr_t>(cur_idx)));
    }
}

static void __fastcall hook_curr_rec_sync_to_cash(void* rec_this, void* /*edx*/) {
    if (g_orig_curr_rec_sync_to_cash) {
        g_orig_curr_rec_sync_to_cash(rec_this);
    }
    if (is_plausible_ptr(rec_this) && currency_scale_resolve_active_mult() > 0.0) {
        run_guarded_call(&currency_scale_post_db_sync_inner, rec_this);
    }
}

struct CashSetFromDispCtx {
    void*   cash_this;
    int64_t disp_amt;
    int8_t  curr_idx;
    bool    handled;
};

static void __cdecl cash_set_from_display_inner(void* raw_arg) {
    auto* ctx = reinterpret_cast<CashSetFromDispCtx*>(raw_arg);
    if (!is_plausible_ptr(ctx->cash_this)) return;
    if (ctx->disp_amt == 0) {
        *reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(ctx->cash_this) + 4) = 0;
        ctx->handled = true;
        return;
    }

    int8_t old_idx = *reinterpret_cast<const int8_t*>(VA_CASH_ACTIVE_IDX);
    bool switched = false;
    if (ctx->curr_idx != -1 && ctx->curr_idx != old_idx) {
        hook_cash_set_currency(ctx->curr_idx);
        switched = true;
    }

    double eff_rate = *reinterpret_cast<const double*>(VA_CASH_ACTIVE_RATE);
    if (eff_rate > 0.0) {
        int32_t gbp = currency_scale_from_display_rounded(
            ctx->disp_amt, eff_rate, g_curr_scale_cfg.round_input);
        *reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(ctx->cash_this) + 4) = gbp;
        ctx->handled = true;
        ++g_curr_scale_input_calls;
    }

    if (switched) {
        hook_cash_set_currency(old_idx);
    }
}

static void __fastcall hook_cash_set_from_display(void* cash_this, void* /*edx*/,
                                                  int64_t disp_amt, int8_t curr_idx) {
    if (g_curr_scale_cfg.enabled && g_curr_scale_cfg.round_input && is_plausible_ptr(cash_this)) {
        CashSetFromDispCtx ctx{ cash_this, disp_amt, curr_idx, false };
        run_guarded_call(&cash_set_from_display_inner, &ctx);
        if (ctx.handled) return;
    }
    if (g_orig_cash_set_from_display) {
        g_orig_cash_set_from_display(cash_this, disp_amt, curr_idx);
    }
}

static void currency_scale_load_ini() {
    char ini_path[MAX_PATH] = {};
    if (GetModuleFileNameA(nullptr, ini_path, MAX_PATH) == 0) return;
    char* slash = strrchr(ini_path, '\\');
    if (slash) strcpy(slash + 1, "fm2006_speedup.ini");
    else strcpy(ini_path, "fm2006_speedup.ini");

    g_curr_scale_cfg.enabled     = GetPrivateProfileIntA("CurrencyScale", "enabled", 1, ini_path) != 0;
    g_curr_scale_cfg.round_input = GetPrivateProfileIntA("CurrencyScale", "round_input", 1, ini_path) != 0;
    g_curr_scale_cfg.log_changes = GetPrivateProfileIntA("CurrencyScale", "log_changes", 1, ini_path) != 0;

    char mbuf[64] = {};
    GetPrivateProfileStringA("CurrencyScale", "multiplier", "2.80", mbuf, sizeof(mbuf), ini_path);
    double m = atof(mbuf);
    if (m < 0.50 || m > 10.0) m = 2.80;
    g_curr_scale_cfg.multiplier = m;
}

static void install_currency_scale_hooks() {
    if (GetEnvironmentVariableA("FM2006_NO_CURRENCY_SCALE", nullptr, 0) > 0) {
        g_curr_scale_cfg.enabled = false;
        log_newgame_diag("CURRENCY_SCALE v62: disabled by FM2006_NO_CURRENCY_SCALE");
        return;
    }
    currency_scale_load_ini();
    if (!g_curr_scale_cfg.enabled || fabs(g_curr_scale_cfg.multiplier - 1.0) < 1e-6) {
        log_newgame_diag("CURRENCY_SCALE v62: disabled (enabled=%d mult=%.2f)",
                         g_curr_scale_cfg.enabled ? 1 : 0, g_curr_scale_cfg.multiplier);
        return;
    }

    // Verified prologs in fm2006_2024.exe (v6.0.2f72973):
    //   0x00C6BA10: 80 3D B8 DE 4E 01 00  (7B: cmp byte ptr [0x14edeb8], 0)
    //   0x00AAEAB0: 51 56 8B F1 8B 06     (6B: push ecx; push esi; mov esi, ecx; mov eax, [esi])
    //   0x00C6C750: 51 8B 44 24 08        (5B: push ecx; mov eax, [esp+8])
    static const uint8_t exp_set_curr[7]  = { 0x80, 0x3D, 0xB8, 0xDE, 0x4E, 0x01, 0x00 };
    static const uint8_t exp_db_sync[6]   = { 0x51, 0x56, 0x8B, 0xF1, 0x8B, 0x06 };
    static const uint8_t exp_set_disp[5]  = { 0x51, 0x8B, 0x44, 0x24, 0x08 };

    g_orig_cash_set_currency = reinterpret_cast<CashSetCurrencyFn>(
        install_hook(VA_CASH_SET_CURRENCY, exp_set_curr, sizeof(exp_set_curr),
                     reinterpret_cast<void*>(&hook_cash_set_currency), true));

    g_orig_curr_rec_sync_to_cash = reinterpret_cast<CurrRecSyncToCashFn>(
        install_hook(VA_CURR_REC_SYNC_TO_CASH, exp_db_sync, sizeof(exp_db_sync),
                     reinterpret_cast<void*>(&hook_curr_rec_sync_to_cash), true));

    g_orig_cash_set_from_display = reinterpret_cast<CashSetFromDisplayFn>(
        install_hook(VA_CASH_SET_FROM_DISPLAY, exp_set_disp, sizeof(exp_set_disp),
                     reinterpret_cast<void*>(&hook_cash_set_from_display), true));

    bool ok_set = (g_orig_cash_set_currency != nullptr);
    bool ok_db  = (g_orig_curr_rec_sync_to_cash != nullptr);
    bool ok_in  = (g_orig_cash_set_from_display != nullptr);

    if (ok_set) {
        InterlockedExchange(&g_curr_scale_installed, 1);
    }
    log_newgame_diag("CURRENCY_SCALE v62 installed: mult=%.2fx set_curr=%d db_sync=%d round_input=%d (all 53 currencies incl. GBP/EUR/USD)",
                     g_curr_scale_cfg.multiplier, ok_set ? 1 : 0, ok_db ? 1 : 0, ok_in ? 1 : 0);
}
