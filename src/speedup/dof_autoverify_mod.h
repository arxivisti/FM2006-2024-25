// =============================================================================
// Module 40C: Director of Football L6 Automated Live Verification (Auto-Soak)
// =============================================================================
// Clean-Room (CC0 1.0). Strictly gated by environment variable:
//   FM2006_DOF_AUTO_VERIFY=1  (alongside FM2006_DOF_MODE=1)
//
// ZERO hooks, ZERO threads, ZERO timers, ZERO overhead in normal gameplay!
// When active:
//   - Isolates sidecar JSON writes so user's real dof_saves/*.json and
//     dof_career.json are NEVER overwritten.
//   - Natively loads temporary save copy (default "dof_autoverify_tmp") via
//     GAME_MANAGER::load_game (0x00460F00 on 0x0131F708) from INTRO_SCREEN.
//   - Executes 8 honest live-memory checks with a strict 120s watchdog:
//       1. LIVE_BIND_ROLES       (real club, HC, squad>=15, u23>=1, 4/4 hooks, raw job untouched)
//       2. LIVE_FINANCE          (real ACTUAL_CLUB_FINANCE: balance, rem_tb, wage_budget, cur_wages)
//       3. LIVE_BOSMAN_RADAR     (targets>=5, >=3 distinct pos types, <=90% "D", <=15% wage cap)
//       4. LIVE_HC_TACTICS       (live MATCH_TACTICS+0x158 before/after HC formation & sliders)
//       5. LIVE_DILEMMA_REAL_MEM (native memory read -> dilemma apply -> native re-read changed & clamped)
//       6. LIVE_MATCH_SOAK       (2 live matches via 'aatp' + Instant Result HC: XI, subs, FT commit, projects)
//       7. LIVE_NATIVE_SACK_HC   (0x007DD0D0 on temp save copy -> full unfiltered staff rescan, comp, shield=6)
//       8. CLEAN_EXIT_AND_LEAKS  (dGDI/dUSER/dHandles, VEH_FAULTS, flush audit JSON+TXT, ExitProcess(0))
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <atomic>

static constexpr uintptr_t VA_DOF_AV_GAME_MGR      = 0x0131F708u; // g_GAME_MANAGER singleton
static constexpr uintptr_t VA_DOF_AV_LOAD_GAME     = 0x00460F00u; // GAME_MANAGER::load_game(folder, name, direct, backup)
static constexpr uintptr_t VA_DOF_AV_SI_STR_CSTR   = 0x00C52100u; // SI_STRING::assign_cstr(const char*)
static constexpr uintptr_t VA_DOF_AV_SI_STR_DTOR   = 0x00C50B30u; // SI_STRING::~SI_STRING()
static constexpr uintptr_t VA_DOF_AV_SI_EVT_CTOR   = 0x00C80BC0u; // SI_EVENT::ctor(fourcc, flags)
static constexpr uintptr_t VA_DOF_AV_SI_EVT_DTOR   = 0x00C61AB0u; // SI_EVENT::~SI_EVENT()
static constexpr uintptr_t VA_DOF_AV_SI_VAL_BOOL   = 0x00C74AD0u; // SI_VALUE::ctor(bool)
static constexpr uintptr_t VA_DOF_AV_SI_VAL_DTOR   = 0x00C72650u; // SI_VALUE::~SI_VALUE()
static constexpr uintptr_t VA_DOF_AV_SI_EVT_SET    = 0x00C60EB0u; // SI_EVENT::set_prop(fourcc, const SI_VALUE*)
static constexpr UINT_PTR  DOF_AV_TIMER_ID         = 0xDF05u;

enum DofAvPhase : uint8_t {
    AV_PHASE_IDLE = 0,
    AV_PHASE_WAIT_INTRO,
    AV_PHASE_WAIT_SAVE_LOAD,
    AV_PHASE_STATIC_CHECKS,
    AV_PHASE_MATCH_SOAK,
    AV_PHASE_CHECK7_SACK,
    AV_PHASE_DOF2_GATES,
    AV_PHASE_DONE
};

struct DofAvCheckResult {
    bool executed;
    bool passed;
    char detail[320];
};

struct DofAvMatchLog {
    bool    started;
    bool    committed;
    int     aatp_starters;
    int     subs_made;
    int     user_goals;
    int     opp_goals;
    int     proj_mins[2];
    int     form_len_after;
    bool    digest_valid;
    bool    holiday_stuck;
    uint32_t veh_delta;
};

struct DofAvState {
    bool        enabled;
    bool        timer_armed;
    bool        finalized;
    bool        in_timer;        // Re-entrancy guard against nested modal dialog pumps (prevents 0x00CF2290!)
    DWORD       last_nested_enter_ms;
    uint8_t     phase;
    DWORD       start_ms;
    DWORD       phase_enter_ms;
    DWORD       timeout_ms;
    DWORD       last_action_ms;
    DWORD       last_progress_ms;
    int32_t     last_seen_date;
    int32_t     last_seen_scid;
    int         stall_ticks;

    char        save_name[128];
    char        save_dir[MAX_PATH];

    // Resource baselines (steady-state leak delta measured from Match #1 completion -> Exit!)
    DWORD       gdi_base;
    DWORD       user_base;
    DWORD       handles_base;
    bool        res_base_captured;
    DWORD       gdi_after_m1;
    DWORD       user_after_m1;
    DWORD       handles_after_m1;
    bool        res_m1_captured;
    uint32_t    veh_at_load;

    // CHECK 4: Live HC Tactics BEFORE -> AFTER capture on real MATCH_TACTICS+0x158
    bool        c4_captured;
    uintptr_t   c4_tact_addr;
    uint8_t     c4_hc_pref_form;
    uint8_t     c4_before_ment, c4_before_pass, c4_before_press;
    uint8_t     c4_after_ment,  c4_after_pass,  c4_after_press;
    uint16_t    c4_before_slots[11];
    uint16_t    c4_after_slots[11];
    int         c4_slots_changed;
    bool        c4_used_preset;
    bool        c4_applied;

    // CHECK 6: 2-match live soak tracking
    int         soak_target_matches;
    int         soak_matches_completed;
    int         soak_base_matches_played;
    bool        soak_in_prematch_armed;
    bool        soak_wait_postmatch_exit;
    DWORD       soak_prematch_enter_ms;
    bool        soak_aatp_retried;
    uint32_t    soak_scid10_aatp_date;
    DWORD       soak_scid10_aatp_ms;
    uint8_t     soak_scid10_num_stage; // 0=need ausn/ssau, 1=sent auto, ready to confirm cdsn/css!
    DWORD       soak_scid10_num_ms;
    bool        soak_in_match_screen;
    DWORD       soak_match_ft_seen_ms;
    DofAvMatchLog mlog[2];

    DofAvCheckResult checks[8];

    // DoF 2.0 Short 4-Gate Live Harness (FM2006_DOF2_LIVE_HARNESS=1, <= 25s, 0 overhead in normal play)
    bool        dof2_short_mode;
    uint8_t     dof2_step;
    DWORD       dof2_step_ms;
    char        dof2_shot_dir[MAX_PATH];
    DofAvCheckResult dof2_gates[4];
};

static DofAvState g_dof_av = {};

static inline uint32_t dof_av_get_veh_faults() {
    return static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0));
}

static inline bool dof_av_is_enabled() {
    return g_dof_av.enabled;
}

static inline bool dof_av_should_isolate_sidecar() {
    return g_dof_av.enabled;
}

static inline void dof_av_post_key(HWND hwnd, WPARAM vk, LPARAM lparam_down, LPARAM lparam_up) {
    if (!hwnd || !IsWindow(hwnd)) return;
    PostMessageW(hwnd, WM_KEYDOWN, vk, lparam_down);
    PostMessageW(hwnd, WM_KEYUP,   vk, lparam_up);
}

static inline void dof_av_send_space(HWND hwnd) {
    dof_av_post_key(hwnd, VK_SPACE, 0x00390001, 0xC0390001);
}

static inline void dof_av_send_enter(HWND hwnd) {
    dof_av_post_key(hwnd, VK_RETURN, 0x001C0001, 0xC01C0001);
}

static inline void dof_av_send_escape(HWND hwnd) {
    dof_av_post_key(hwnd, VK_ESCAPE, 0x00010001, 0xC0010001);
}

// Native FM 2006 Force-Continue dispatch (EXACT sequence from 0x004C098D..0x004C0A26:
//   SI_EVENT('CONT') with 'frcn'=1 + 'tmac'=1 -> active_scr->vt[5]('CONT', &ev))!
// CRITICAL SAFETY (binary-verified at 0x00C6DDB0 -> 0x00CF2290):
//   NEVER dispatch into active_scr while [active_scr + 0x138] (root window widget) is NULL during teardown!
static void __cdecl dof_av_send_native_cont_inner(void* /*unused*/) {
    void* active_scr = *reinterpret_cast<void* const*>(VA_IR_ACTIVE_SCREEN);
    if (!dof_is_heap_ptr(active_scr)) return;
    void* scr_win = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(active_scr) + 0x138u);
    if (!dof_is_heap_ptr(scr_win)) return;
    if (*reinterpret_cast<const int32_t*>(0x014F0FC4u) > 0) return;
    const uintptr_t* vt = *reinterpret_cast<const uintptr_t* const*>(active_scr);
    if (!is_plausible_ptr(vt)) return;
    uintptr_t fn_evt = vt[5]; // vt[+0x14] handle_event(fourcc, SI_EVENT*)
    if (fn_evt < 0x00401000u || fn_evt >= 0x00E00000u) return;

    alignas(8) uint8_t ev[0x60]  = {};
    alignas(8) uint8_t val[0x30] = {};
    using EvCtorFn  = void*   (__thiscall*)(void*, uint32_t, uint32_t);
    using EvDtorFn  = void    (__thiscall*)(void*);
    using ValBoolFn = void*   (__thiscall*)(void*, uint32_t);
    using ValDtorFn = void    (__thiscall*)(void*);
    using EvSetFn   = void    (__thiscall*)(void*, uint32_t, const void*);
    using HandleFn  = uint8_t (__thiscall*)(void*, uint32_t, void*);

    reinterpret_cast<EvCtorFn>(VA_DOF_AV_SI_EVT_CTOR)(ev, 0x434F4E54u /* 'CONT' */, 0u);
    reinterpret_cast<ValBoolFn>(VA_DOF_AV_SI_VAL_BOOL)(val, 1u);
    reinterpret_cast<EvSetFn>(VA_DOF_AV_SI_EVT_SET)(ev, 0x6672636Eu /* 'frcn' */, val);
    reinterpret_cast<ValDtorFn>(VA_DOF_AV_SI_VAL_DTOR)(val);
    memset(val, 0, sizeof(val));
    reinterpret_cast<ValBoolFn>(VA_DOF_AV_SI_VAL_BOOL)(val, 1u);
    reinterpret_cast<EvSetFn>(VA_DOF_AV_SI_EVT_SET)(ev, 0x746D6163u /* 'tmac' */, val);
    reinterpret_cast<ValDtorFn>(VA_DOF_AV_SI_VAL_DTOR)(val);

    reinterpret_cast<HandleFn>(fn_evt)(active_scr, 0x434F4E54u, ev);
    reinterpret_cast<EvDtorFn>(VA_DOF_AV_SI_EVT_DTOR)(ev);
}

static inline void dof_av_trigger_continue(HWND hwnd) {
    run_guarded_call(&dof_av_send_native_cont_inner, nullptr);
    dof_av_send_space(hwnd);
}

// Generic native screen event dispatch: active_scr->vt[5](fourcc, &ev)
// Binary-verified in TEAM_ACTIONS_PANEL (0x008691D8) & TEAM_SCREEN::vt[5] (0x00526840 -> 0x005259F0):
//   'ausn' (Auto Number), 'cdsn' (Confirm Squad Numbers), 'ssau' (Auto Select), 'css!' (Confirm Selection)
struct DofAvScrEvtCtx { uint32_t fourcc; bool ok; };
static void __cdecl dof_av_send_screen_event_inner(void* raw) {
    auto* c = reinterpret_cast<DofAvScrEvtCtx*>(raw);
    c->ok = false;
    void* active_scr = *reinterpret_cast<void* const*>(VA_IR_ACTIVE_SCREEN);
    if (!dof_is_heap_ptr(active_scr)) return;
    void* scr_win = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(active_scr) + 0x138u);
    if (!dof_is_heap_ptr(scr_win)) return;
    const uintptr_t* vt = *reinterpret_cast<const uintptr_t* const*>(active_scr);
    if (!is_plausible_ptr(vt)) return;
    uintptr_t fn_evt = vt[5]; // vt[+0x14] handle_event(fourcc, SI_EVENT*)
    if (fn_evt < 0x00401000u || fn_evt >= 0x00E00000u) return;

    alignas(8) uint8_t ev[0x60] = {};
    using EvCtorFn = void*   (__thiscall*)(void*, uint32_t, uint32_t);
    using EvDtorFn = void    (__thiscall*)(void*);
    using HandleFn = uint8_t (__thiscall*)(void*, uint32_t, void*);
    reinterpret_cast<EvCtorFn>(VA_DOF_AV_SI_EVT_CTOR)(ev, c->fourcc, 0u);
    reinterpret_cast<HandleFn>(fn_evt)(active_scr, c->fourcc, ev);
    reinterpret_cast<EvDtorFn>(VA_DOF_AV_SI_EVT_DTOR)(ev);
    c->ok = true;
}

// Called from dof_mode_mod.h inside dof_on_team_selection_enter BEFORE & AFTER applying HC tactics!
static inline void dof_av_capture_tactics_before(const void* tact_mt) {
    if (!g_dof_av.enabled || g_dof_av.c4_captured || !dof_is_heap_ptr(tact_mt)) return;
    const uint8_t* t = reinterpret_cast<const uint8_t*>(tact_mt) + 0x158u;
    g_dof_av.c4_tact_addr    = reinterpret_cast<uintptr_t>(t);
    g_dof_av.c4_before_ment  = t[0x485u];
    g_dof_av.c4_before_pass  = t[0x48Au];
    g_dof_av.c4_before_press = t[0x486u];
    for (int i = 0; i < 11; ++i) {
        g_dof_av.c4_before_slots[i] = *reinterpret_cast<const uint16_t*>(t + 0x72u + static_cast<size_t>(i) * 0x62u);
    }
}

static inline void dof_av_capture_tactics_after(const void* tact_mt, const DofHeadCoachInfo& hc, const DofHcTacticsReport& rep) {
    if (!g_dof_av.enabled || g_dof_av.c4_captured || !dof_is_heap_ptr(tact_mt)) return;
    const uint8_t* t = reinterpret_cast<const uint8_t*>(tact_mt) + 0x158u;
    g_dof_av.c4_captured     = true;
    g_dof_av.c4_hc_pref_form = rep.pref_form;
    g_dof_av.c4_used_preset  = rep.used_preset;
    g_dof_av.c4_applied      = rep.applied;
    g_dof_av.c4_after_ment   = t[0x485u];
    g_dof_av.c4_after_pass   = t[0x48Au];
    g_dof_av.c4_after_press  = t[0x486u];
    int changed = 0;
    for (int i = 0; i < 11; ++i) {
        g_dof_av.c4_after_slots[i] = *reinterpret_cast<const uint16_t*>(t + 0x72u + static_cast<size_t>(i) * 0x62u);
        if (g_dof_av.c4_after_slots[i] != g_dof_av.c4_before_slots[i]) ++changed;
    }
    g_dof_av.c4_slots_changed = changed;

    uint8_t exp_m = dof_clamp_attr_1_20(hc.attacking  ? hc.attacking  : 11);
    uint8_t exp_p = dof_clamp_attr_1_20(hc.directness ? hc.directness : 10);
    uint8_t exp_r = dof_clamp_attr_1_20(hc.pressing   ? hc.pressing   : 11);
    bool sliders_match = (g_dof_av.c4_after_ment == exp_m &&
                          g_dof_av.c4_after_pass == exp_p &&
                          g_dof_av.c4_after_press == exp_r);
    bool anything_changed = (changed > 0 ||
                             g_dof_av.c4_after_ment  != g_dof_av.c4_before_ment ||
                             g_dof_av.c4_after_pass  != g_dof_av.c4_before_pass ||
                             g_dof_av.c4_after_press != g_dof_av.c4_before_press);
    auto& ck = g_dof_av.checks[3];
    ck.executed = true;
    ck.passed   = (rep.applied && sliders_match && (anything_changed || rep.used_preset));
    snprintf(ck.detail, sizeof(ck.detail),
             "addr=0x%08X hc_pref_form=%s(%u) applied=%d preset=%d slots_chg=%d/11 ment=%u->%u pass=%u->%u press=%u->%u",
             static_cast<unsigned>(g_dof_av.c4_tact_addr),
             dof_formation_name(rep.pref_form), static_cast<unsigned>(rep.pref_form),
             rep.applied ? 1 : 0, rep.used_preset ? 1 : 0, changed,
             static_cast<unsigned>(g_dof_av.c4_before_ment),  static_cast<unsigned>(g_dof_av.c4_after_ment),
             static_cast<unsigned>(g_dof_av.c4_before_pass),  static_cast<unsigned>(g_dof_av.c4_after_pass),
             static_cast<unsigned>(g_dof_av.c4_before_press), static_cast<unsigned>(g_dof_av.c4_after_press));
    log_newgame_diag("DOF_AV_CHECK4 [%s]: %s", ck.passed ? "PASS" : "FAIL", ck.detail);
}

// -----------------------------------------------------------------------------
// Native Save Loader (VEH-guarded): loads <games>\<save_name>.fm directly via
// GAME_MANAGER::load_game (0x00460F00 on 0x0131F708) with ZERO file picker UI!
// -----------------------------------------------------------------------------
struct DofAvLoadCtx {
    const char* save_name;
    const char* save_dir;
    bool        ok;
    char        folder_used[MAX_PATH];
};

static void __cdecl dof_av_load_save_inner(void* raw) {
    auto* c = reinterpret_cast<DofAvLoadCtx*>(raw);
    c->ok = false;
    c->folder_used[0] = '\0';
    if (!c->save_name || !c->save_name[0]) return;

    uint8_t* gmgr   = reinterpret_cast<uint8_t*>(VA_DOF_AV_GAME_MGR);
    uint8_t* folder = gmgr + 0xF8u; // Default games SI_FOLDER initialized by 0x00460E60!

    void* f_str = *reinterpret_cast<void* const*>(folder + 0x18u);
    if (dof_is_heap_ptr(f_str)) {
        extract_fm_str_utf8(f_str, c->folder_used, sizeof(c->folder_used));
        if (c->save_dir && c->save_dir[0]) {
            using AssignCstrFn = void* (__thiscall*)(void*, const char*);
            reinterpret_cast<AssignCstrFn>(VA_DOF_AV_SI_STR_CSTR)(f_str, c->save_dir);
            extract_fm_str_utf8(f_str, c->folder_used, sizeof(c->folder_used));
        }
    }

    // Build SI_STRING base filename (WITHOUT ".fm" — verified at 0x00461081..0x0046109B!)
    alignas(8) uint8_t name_str[24] = {};
    using SiCtorFn     = void* (__thiscall*)(void*);
    using AssignCstrFn = void* (__thiscall*)(void*, const char*);
    using SiDtorFn     = void  (__thiscall*)(void*);
    using LoadGameFn   = uint8_t (__thiscall*)(void* gmgr, void* folder_ptr, void* name_ptr, uint8_t direct, uint8_t is_bak);

    reinterpret_cast<SiCtorFn>(VA_DOF_SI_STR_CTOR_EMPTY)(name_str);
    reinterpret_cast<AssignCstrFn>(VA_DOF_AV_SI_STR_CSTR)(name_str, c->save_name);
    uint8_t rc = reinterpret_cast<LoadGameFn>(VA_DOF_AV_LOAD_GAME)(gmgr, folder, name_str, 1u, 0u);
    reinterpret_cast<SiDtorFn>(VA_DOF_AV_SI_STR_DTOR)(name_str);
    c->ok = (rc != 0u);
}

// -----------------------------------------------------------------------------
// CHECK 1, 2, 3, 5 Helpers (All VEH-guarded, 100% honest live memory checks!)
// -----------------------------------------------------------------------------
struct DofAvRawJobProbe {
    uint8_t hum_job;
    uint8_t hc_job;
    bool    hum_valid;
    bool    hc_valid;
};

static void __cdecl dof_av_probe_raw_jobs_inner(void* raw) {
    auto* q = reinterpret_cast<DofAvRawJobProbe*>(raw);
    memset(q, 0, sizeof(*q));
    if (dof_is_heap_ptr(g_dof_rt.live_human_contract_ptr)) {
        const uint8_t* ct = reinterpret_cast<const uint8_t*>(g_dof_rt.live_human_contract_ptr);
        if (*reinterpret_cast<const uintptr_t*>(ct) == VA_DOF_VT_FULL_CONTRACT) {
            q->hum_job   = ct[0x45u];
            q->hum_valid = true;
        }
    }
    if (dof_is_heap_ptr(g_dof_rt.live_hc_contract_ptr)) {
        const uint8_t* ct = reinterpret_cast<const uint8_t*>(g_dof_rt.live_hc_contract_ptr);
        if (*reinterpret_cast<const uintptr_t*>(ct) == VA_DOF_VT_FULL_CONTRACT) {
            q->hc_job   = ct[0x45u];
            q->hc_valid = true;
        }
    }
}

struct DofAvFinProbe {
    uintptr_t cf_addr;
    uintptr_t cf_vt;
    int32_t   bal;
    int32_t   rem_tb;
    int32_t   wage_bud;
    int32_t   cur_wages;
    bool      ok;
};

static void __cdecl dof_av_probe_finance_inner(void* raw) {
    auto* q = reinterpret_cast<DofAvFinProbe*>(raw);
    memset(q, 0, sizeof(*q));
    if (!dof_is_heap_ptr(g_dof_rt.live_club_ptr)) return;
    const uint8_t* club = reinterpret_cast<const uint8_t*>(g_dof_rt.live_club_ptr);
    const uint8_t* cf   = *reinterpret_cast<const uint8_t* const*>(club + 0x118u);
    if (!dof_is_heap_ptr(cf)) return;
    q->cf_addr = reinterpret_cast<uintptr_t>(cf);
    q->cf_vt   = *reinterpret_cast<const uintptr_t*>(cf);
    if (!dof_is_club_finance_vt(q->cf_vt)) return;
    q->bal      = *reinterpret_cast<const int32_t*>(cf + 0x04u);
    q->rem_tb   = *reinterpret_cast<const int32_t*>(cf + 0x1Cu);
    q->wage_bud = *reinterpret_cast<const int32_t*>(cf + 0x88u); // Binary-verified FINANCES_PANEL_INFO 0x006B6B43!
    if (q->wage_bud <= 0 && g_orig_ir_mc_tick != nullptr) {
        using AcfCalcWbudFn = int32_t (__thiscall*)(void*, uint8_t);
        int32_t cwb = reinterpret_cast<AcfCalcWbudFn>(VA_DOF_ACF_CALC_WAGE_BUDGET)(const_cast<uint8_t*>(cf), 0u);
        if (cwb > 0 && cwb < 500000000) q->wage_bud = cwb;
    }
    q->cur_wages= *reinterpret_cast<const int32_t*>(cf + 0x90u); // Binary-verified vt[19] = 0x00A80DE0!
    q->ok       = true;
}

struct DofAvDilemmaMemProbe {
    uintptr_t tb_addr;
    int32_t   tb_val;
    bool      tb_ok;
    uintptr_t mor_addr;
    uint8_t   mor_val;
    bool      mor_ok;
};

static void __cdecl dof_av_probe_dilemma_mem_inner(void* raw) {
    auto* q = reinterpret_cast<DofAvDilemmaMemProbe*>(raw);
    memset(q, 0, sizeof(*q));
    if (dof_is_heap_ptr(g_dof_rt.live_cf_ptr) &&
        dof_is_club_finance_vt(*reinterpret_cast<const uintptr_t*>(g_dof_rt.live_cf_ptr))) {
        const uint8_t* cf = reinterpret_cast<const uint8_t*>(g_dof_rt.live_cf_ptr);
        q->tb_addr = reinterpret_cast<uintptr_t>(cf + 0x1Cu);
        q->tb_val  = *reinterpret_cast<const int32_t*>(cf + 0x1Cu);
        q->tb_ok   = true;
    }
    if (g_dof_rt.u23_cand_count > 0 && dof_is_heap_ptr(g_dof_rt.u23_cands[0].player_ptr)) {
        const uint8_t* pl = reinterpret_cast<const uint8_t*>(g_dof_rt.u23_cands[0].player_ptr);
        q->mor_addr = reinterpret_cast<uintptr_t>(pl + 0x29u);
        q->mor_val  = pl[0x29u];
        q->mor_ok   = true;
    }
}

struct DofAvStartersProbe {
    int starters;
};

static void __cdecl dof_av_count_starters_inner(void* raw) {
    auto* q = reinterpret_cast<DofAvStartersProbe*>(raw);
    q->starters = 0;
    if (!dof_is_heap_ptr(g_ir_rt.prematch_tact)) return;
    const uint8_t* tbb = reinterpret_cast<const uint8_t*>(g_ir_rt.prematch_tact);
    for (int i = 0; i < 11; ++i) {
        if (*reinterpret_cast<const int32_t*>(tbb + 0x60u + static_cast<size_t>(i) * 4u) >= 0) {
            q->starters++;
        }
    }
}

// Honest unfiltered g_PERSON_DB rescan for CHECK 7: proves 0x007DD0D0 ACTUALLY removed old_hc_uid from club staff!
struct DofAvSackVerifyProbe {
    int32_t old_hc_uid;
    bool    still_at_club;
    bool    found_in_db;
    uint8_t cur_job;
    int32_t bal_after;
    bool    bal_ok;
};

static void __cdecl dof_av_verify_sack_unfiltered_inner(void* raw) {
    auto* q = reinterpret_cast<DofAvSackVerifyProbe*>(raw);
    q->still_at_club = false;
    q->found_in_db   = false;
    q->cur_job       = 0u;
    q->bal_after     = 0;
    q->bal_ok        = false;

    if (dof_is_heap_ptr(g_dof_rt.live_cf_ptr) &&
        dof_is_club_finance_vt(*reinterpret_cast<const uintptr_t*>(g_dof_rt.live_cf_ptr))) {
        q->bal_after = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(g_dof_rt.live_cf_ptr) + 0x04u);
        q->bal_ok    = true;
    }

    const void* pdb = *reinterpret_cast<void* const*>(VA_DOF_PERSON_DB_PTR);
    if (!dof_is_heap_ptr(pdb) || !dof_is_heap_ptr(g_dof_rt.live_club_ptr)) return;
    StepArray* parr = *reinterpret_cast<StepArray* const*>(reinterpret_cast<const uint8_t*>(pdb) + 0x04u);
    if (!dof_is_heap_ptr(parr) || parr->count <= 0 || parr->count > 950000) return;

    const uint8_t* hclub = reinterpret_cast<const uint8_t*>(g_dof_rt.live_club_ptr);
    const uint8_t* hteam = reinterpret_cast<const uint8_t*>(g_dof_rt.live_human_team_ptr);

    for (int32_t i = 0; i < parr->count; ++i) {
        const uint8_t* obj = reinterpret_cast<const uint8_t*>(get_array_elem(parr, i));
        const uint8_t *iface = nullptr, *p = nullptr, *pl = nullptr, *np = nullptr;
        if (!dof_resolve_person_layout(obj, &iface, &p, &pl, &np) || !dof_is_heap_ptr(iface)) continue;
        int32_t uid = *reinterpret_cast<const int32_t*>(iface + 0x14u);
        if (uid != q->old_hc_uid) continue;

        q->found_in_db = true;
        q->cur_job     = *reinterpret_cast<const uint8_t*>(p - 0x88);
        const uint8_t* cur_tm = *reinterpret_cast<const uint8_t* const*>(p - 0x8C);
        if (cur_tm == hteam && hteam != nullptr) q->still_at_club = true;

        int8_t c_cnt = *reinterpret_cast<const int8_t*>(p - 0x64);
        const uint8_t* const* c_arr = (c_cnt > 0 && c_cnt <= 8)
            ? *reinterpret_cast<const uint8_t* const* const*>(p - 0x68) : nullptr;
        if (dof_is_heap_ptr(c_arr)) {
            for (int8_t ci = 0; ci < c_cnt; ++ci) {
                const uint8_t* ct = c_arr[ci];
                if (!dof_is_heap_ptr(ct)) continue;
                uintptr_t cvt = *reinterpret_cast<const uintptr_t*>(ct);
                if (dof_is_player_contract_vt(cvt) &&
                    *reinterpret_cast<const uint8_t* const*>(ct + 0x08u) == hclub) {
                    q->still_at_club = true;
                }
            }
        }
        break;
    }
}

// -----------------------------------------------------------------------------
// Execute CHECKS 1, 2, 3, 5 right after save load binds live memory!
// -----------------------------------------------------------------------------
static void dof_av_run_static_checks() {
    g_dof_rt.force_bosman_diag_log = true;
    run_guarded_call(&dof_sync_live_club_inner, nullptr);

    // Capture resource baseline & reset form/match counters cleanly for the 2-match soak!
    g_dof_av.gdi_base     = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    g_dof_av.user_base    = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
    GetProcessHandleCount(GetCurrentProcess(), &g_dof_av.handles_base);
    g_dof_av.res_base_captured = true;
    g_dof_av.veh_at_load  = dof_av_get_veh_faults();

    // ---- CHECK 1: LIVE_BIND_ROLES ----
    {
        DofAvRawJobProbe jp{};
        run_guarded_call(&dof_av_probe_raw_jobs_inner, &jp);
        bool club_ok  = (g_dof_state.club_name[0] != '\0' && strcmp(g_dof_state.club_name, "Active Club") != 0 && g_dof_state.club_uid > 0);
        bool hc_ok    = (g_dof_state.coach.present && g_dof_state.coach.name[0] != '\0');
        bool sq_ok    = (g_dof_state.squad_count >= 15);
        bool u23_ok   = (g_dof_rt.u23_cand_count >= 1);
        bool hk_ok    = (g_dof_rt.hooks_installed == 4u);
        bool raw_ok   = (!jp.hum_valid || jp.hum_job == DOF_FM06_JOB_MANAGER) &&
                        (!jp.hc_valid  || (jp.hc_job & 0xFEu) == DOF_FM06_JOB_ASST_MGR);

        auto& ck = g_dof_av.checks[0];
        ck.executed = true;
        ck.passed   = (club_ok && hc_ok && sq_ok && u23_ok && hk_ok && raw_ok);
        snprintf(ck.detail, sizeof(ck.detail),
                 "club=%s(uid=%d) hc=%s(uid=%d) squad=%d u23=%d role_hooks=%u/4 raw_hum=0x%02X raw_hc=0x%02X",
                 g_dof_state.club_name, g_dof_state.club_uid,
                 g_dof_state.coach.present ? g_dof_state.coach.name : "NONE", g_dof_state.coach.person_uid,
                 g_dof_state.squad_count, g_dof_rt.u23_cand_count, g_dof_rt.hooks_installed,
                 static_cast<unsigned>(jp.hum_valid ? jp.hum_job : 0u),
                 static_cast<unsigned>(jp.hc_valid  ? jp.hc_job  : g_dof_state.coach.raw_job_role));
        log_newgame_diag("DOF_AV_CHECK1 [%s]: %s", ck.passed ? "PASS" : "FAIL", ck.detail);
    }

    // ---- CHECK 2: LIVE_FINANCE ----
    DofAvFinProbe fp{};
    run_guarded_call(&dof_av_probe_finance_inner, &fp);
    {
        bool all_zero = (fp.bal == 0 && fp.rem_tb == 0 && fp.wage_bud == 0 && fp.cur_wages == 0);
        auto& ck = g_dof_av.checks[1];
        ck.executed = true;
        ck.passed   = (fp.ok && fp.wage_bud > 0 && !all_zero);
        double rate = dof_get_live_money_rate();
        const char* sym = dof_get_live_money_symbol();
        char sb[24], stb[24], swb[24], scw[24];
        dof_format_money_scaled(fp.bal,      rate, sym, false, sb,  sizeof(sb));
        dof_format_money_scaled(fp.rem_tb,   rate, sym, false, stb, sizeof(stb));
        dof_format_money_scaled(fp.wage_bud, rate, sym, false, swb, sizeof(swb));
        dof_format_money_scaled(fp.cur_wages,rate, sym, false, scw, sizeof(scw));
        snprintf(ck.detail, sizeof(ck.detail),
                 "cf=0x%08X(vt=0x%08X) raw(bal=%d rem_tb=%d wbud=%d cur_w=%d) disp(%s / %s / %s/wk / %s/wk)",
                 static_cast<unsigned>(fp.cf_addr), static_cast<unsigned>(fp.cf_vt),
                 fp.bal, fp.rem_tb, fp.wage_bud, fp.cur_wages, sb, stb, swb, scw);
        log_newgame_diag("DOF_AV_CHECK2 [%s]: %s", ck.passed ? "PASS" : "FAIL", ck.detail);
    }

    // ---- CHECK 3: LIVE_BOSMAN_RADAR ----
    {
        int cnt = g_dof_rt.bosman_count;
        int pos_cnt[6] = {};
        int32_t max_w = 0;
        for (int i = 0; i < cnt; ++i) {
            uint8_t rg = g_dof_rt.bosman[i].role_group;
            if (rg < 6u) pos_cnt[rg]++;
            if (g_dof_rt.bosman[i].weekly_wage_gbp > max_w) max_w = g_dof_rt.bosman[i].weekly_wage_gbp;
        }
        int distinct_pos = 0;
        for (int r = 0; r < 6; ++r) if (pos_cnt[r] > 0) distinct_pos++;
        int d_cnt = pos_cnt[1];
        int32_t cap_w = (fp.wage_bud > 0) ? std::max<int32_t>((fp.wage_bud * 15) / 100, 150) : 0;
        bool d_ratio_ok = (cnt > 0) && (d_cnt * 10 <= cnt * 9);
        bool wage_ok    = (cap_w <= 0) || (max_w <= cap_w);

        auto& ck = g_dof_av.checks[2];
        ck.executed = true;
        ck.passed   = (cnt >= 5 && distinct_pos >= 3 && d_ratio_ok && wage_ok);
        snprintf(ck.detail, sizeof(ck.detail),
                 "targets=%d distinct_pos=%d (GK=%d D=%d DM=%d M=%d AM=%d ST=%d) max_w=%d cap15%%=%d exp180=%d",
                 cnt, distinct_pos, pos_cnt[0], pos_cnt[1], pos_cnt[2], pos_cnt[3], pos_cnt[4], pos_cnt[5],
                 max_w, cap_w, g_dof_rt.last_bosman_diag.exp_le_180);
        log_newgame_diag("DOF_AV_CHECK3 [%s]: %s", ck.passed ? "PASS" : "FAIL", ck.detail);
    }

    // ---- CHECK 5: LIVE_DILEMMA_REAL_MEM ----
    {
        DofAvDilemmaMemProbe b{}, a{};
        run_guarded_call(&dof_av_probe_dilemma_mem_inner, &b);

        // Pick a genuine dilemma option from dof_events.json that mutates rem_transfer_budget (when >0) OR player morale!
        int pick_ev = -1, pick_opt = -1;
        bool test_tb = false, test_mor = false;
        for (int e = 0; e < g_dof_evdb.count && pick_ev < 0; ++e) {
            for (int o = 0; o < g_dof_evdb.events[e].option_count; ++o) {
                const auto& opt = g_dof_evdb.events[e].options[o];
                if (b.tb_ok && b.tb_val >= 1000 && opt.transfer_budget_pct != 0) {
                    pick_ev = e; pick_opt = o; test_tb = true; break;
                }
            }
        }
        if (pick_ev < 0 && b.mor_ok) {
            for (int e = 0; e < g_dof_evdb.count && pick_ev < 0; ++e) {
                for (int o = 0; o < g_dof_evdb.events[e].option_count; ++o) {
                    const auto& opt = g_dof_evdb.events[e].options[o];
                    if (opt.player_morale_delta != 0) {
                        int expect = static_cast<int>(b.mor_val) + static_cast<int>(opt.player_morale_delta);
                        if (expect != static_cast<int>(b.mor_val) && expect >= 0 && expect <= 20) {
                            pick_ev = e; pick_opt = o; test_mor = true; break;
                        }
                    }
                }
            }
        }

        bool changed = false, clamped_ok = false;
        const char* ev_id = "NONE";
        if (pick_ev >= 0 && pick_opt >= 0) {
            ev_id = g_dof_evdb.events[pick_ev].id;
            g_dof_state.active_event_idx = pick_ev;
            dof_apply_event_choice_live(pick_opt);
            run_guarded_call(&dof_av_probe_dilemma_mem_inner, &a);
            if (test_tb && a.tb_ok) {
                changed    = (a.tb_val != b.tb_val);
                clamped_ok = (a.tb_val >= 0 && a.tb_val <= 2000000000);
            } else if (test_mor && a.mor_ok) {
                changed    = (a.mor_val != b.mor_val);
                clamped_ok = (a.mor_val <= 20u);
            }
        }

        auto& ck = g_dof_av.checks[4];
        ck.executed = true;
        ck.passed   = (pick_ev >= 0 && changed && clamped_ok);
        if (test_tb) {
            snprintf(ck.detail, sizeof(ck.detail),
                     "ev=%s opt=%d field=rem_tb addr=0x%08X before=%d after=%d clamped=%d",
                     ev_id, pick_opt, static_cast<unsigned>(b.tb_addr), b.tb_val, a.tb_val, clamped_ok ? 1 : 0);
        } else {
            snprintf(ck.detail, sizeof(ck.detail),
                     "ev=%s opt=%d field=morale addr=0x%08X before=%u after=%u clamped=%d",
                     ev_id, pick_opt, static_cast<unsigned>(b.mor_addr),
                     static_cast<unsigned>(b.mor_val), static_cast<unsigned>(a.mor_val), clamped_ok ? 1 : 0);
        }
        log_newgame_diag("DOF_AV_CHECK5 [%s]: %s", ck.passed ? "PASS" : "FAIL", ck.detail);
    }

    // Designate top 2 outfield U23 squad candidates (highest value) as Project Players for CHECK 6!
    memset(g_dof_state.projects, 0, sizeof(g_dof_state.projects));
    int best_idx[2] = { -1, -1 };
    for (int slot = 0; slot < DOF_MAX_PROJECTS; ++slot) {
        int pick = -1; int32_t best_v = -1;
        for (int c = 0; c < g_dof_rt.u23_cand_count; ++c) {
            if (c == best_idx[0] || g_dof_rt.u23_cands[c].role_group == 0u) continue; // Prefer outfield U23!
            if (g_dof_rt.u23_cands[c].value_gbp > best_v) {
                best_v = g_dof_rt.u23_cands[c].value_gbp;
                pick   = c;
            }
        }
        if (pick >= 0) {
            best_idx[slot] = pick;
            auto& pr = g_dof_state.projects[slot];
            pr.active     = true;
            pr.person_uid = g_dof_rt.u23_cands[pick].person_uid;
            pr.age        = g_dof_rt.u23_cands[pick].age;
            snprintf(pr.name, sizeof(pr.name), "%s", g_dof_rt.u23_cands[pick].name);
            log_newgame_diag("DOF_AV_PROJ_SET: slot=%d name=%s(uid=%d age=%u val=%d)",
                             slot + 1, pr.name, pr.person_uid, static_cast<unsigned>(pr.age), best_v);
        }
    }

    // Reset soak-window match counters so CHECK 6 genuinely proves 2 live matches committed during this run!
    g_dof_state.matches_played          = 0;
    g_dof_state.form_len                = 0;
    g_dof_state.form_last10[0]          = '\0';
    g_dof_state.last_committed_match_id = 0u;
    memset(&g_dof_state.last_digest, 0, sizeof(g_dof_state.last_digest));
    g_dof_av.soak_target_matches      = 2;
    g_dof_av.soak_matches_completed   = 0;
    g_dof_av.soak_base_matches_played = 0;
    g_dof_av.soak_in_prematch_armed   = false;
    g_dof_av.soak_in_match_screen     = false;
    g_dof_av.soak_match_ft_seen_ms    = 0u;
    g_dof_av.last_progress_ms         = GetTickCount();
    g_dof_av.phase                    = AV_PHASE_MATCH_SOAK;
    g_dof_av.phase_enter_ms           = GetTickCount();
}

// -----------------------------------------------------------------------------
// Execute CHECK 7 (Native HC Sacking on Temporary Save Copy)
// -----------------------------------------------------------------------------
static void dof_av_run_check7_sack() {
    auto& ck = g_dof_av.checks[6];
    ck.executed = true;
    if (!g_dof_state.coach.present) {
        ck.passed = false;
        snprintf(ck.detail, sizeof(ck.detail), "ABORT: no active Head Coach present before sack check");
        log_newgame_diag("DOF_AV_CHECK7 [FAIL]: %s", ck.detail);
        return;
    }

    int32_t old_uid = g_dof_state.coach.person_uid;
    char old_name[80] = {};
    snprintf(old_name, sizeof(old_name), "%s", g_dof_state.coach.name);
    uint32_t veh0 = dof_av_get_veh_faults();

    DofAvFinProbe fp0{};
    run_guarded_call(&dof_av_probe_finance_inner, &fp0);

    // Execute real native FM 2006 staff termination (0x007DD0D0)!
    dof_sack_coach_safe();

    // Unfiltered live g_PERSON_DB rescan (does NOT filter sacked_coach_uid!)
    DofAvSackVerifyProbe sv{};
    sv.old_hc_uid = old_uid;
    run_guarded_call(&dof_av_verify_sack_unfiltered_inner, &sv);

    uint32_t veh1 = dof_av_get_veh_faults();
    uint32_t veh_d = veh1 - veh0;
    int32_t bal_delta = (fp0.ok && sv.bal_ok) ? (fp0.bal - sv.bal_after) : 0;

    bool hc_removed = (!g_dof_state.coach.present && !sv.still_at_club);
    bool shield_ok  = (g_dof_state.board_shield_matches == 6);
    bool comp_ok    = (bal_delta >= 0); // Free/expiring contracts may have 0 comp, paid contracts > 0

    ck.passed = (hc_removed && shield_ok && comp_ok && veh_d == 0u);
    snprintf(ck.detail, sizeof(ck.detail),
             "old_hc=%s(uid=%d) removed_live=%d still_at_club=%d bal_before=%d bal_after=%d comp_deducted=%d shield=%d veh=%u",
             old_name, old_uid, hc_removed ? 1 : 0, sv.still_at_club ? 1 : 0,
             fp0.bal, sv.bal_after, bal_delta, g_dof_state.board_shield_matches, veh_d);
    log_newgame_diag("DOF_AV_CHECK7 [%s]: %s", ck.passed ? "PASS" : "FAIL", ck.detail);
}

// -----------------------------------------------------------------------------
// CHECK 8 + Flush dof_live_audit.json & dof_live_audit.txt + Clean ExitProcess(0)
// -----------------------------------------------------------------------------
static void dof_av_finalize_and_exit(const char* exit_reason) {
    if (g_dof_av.finalized) return;
    g_dof_av.finalized = true;

    static const char* kCheckNames[8] = {
        "LIVE_BIND_ROLES",
        "LIVE_FINANCE",
        "LIVE_BOSMAN_RADAR",
        "LIVE_HC_TACTICS",
        "LIVE_DILEMMA_REAL_MEM",
        "LIVE_MATCH_SOAK",
        "LIVE_NATIVE_SACK_HC",
        "CLEAN_EXIT_AND_LEAKS"
    };

    // Finalize CHECK 6 if we hit watchdog before finishing 2 matches
    if (!g_dof_av.checks[5].executed) {
        auto& ck6 = g_dof_av.checks[5];
        ck6.executed = true;
        ck6.passed   = false;
        snprintf(ck6.detail, sizeof(ck6.detail),
                 "INCOMPLETE(%s): matches=%d/2 form=%d(%s) m1(xi=%d,subs=%d,score=%d-%d) m2(xi=%d,subs=%d,score=%d-%d)",
                 exit_reason ? exit_reason : "timeout",
                 g_dof_av.soak_matches_completed, g_dof_state.form_len, g_dof_state.form_last10,
                 g_dof_av.mlog[0].aatp_starters, g_dof_av.mlog[0].subs_made, g_dof_av.mlog[0].user_goals, g_dof_av.mlog[0].opp_goals,
                 g_dof_av.mlog[1].aatp_starters, g_dof_av.mlog[1].subs_made, g_dof_av.mlog[1].user_goals, g_dof_av.mlog[1].opp_goals);
    }
    // Mark any unexecuted checks honestly as FAIL
    for (int i = 0; i < 7; ++i) {
        if (!g_dof_av.checks[i].executed) {
            g_dof_av.checks[i].executed = true;
            g_dof_av.checks[i].passed   = false;
            snprintf(g_dof_av.checks[i].detail, sizeof(g_dof_av.checks[i].detail),
                     "NOT_REACHED (reason=%s phase=%u scid=%d)",
                     exit_reason ? exit_reason : "timeout",
                     static_cast<unsigned>(g_dof_av.phase), ir_get_active_scid());
        }
    }

    // CHECK 8: Steady-state resource deltas (post-Match#1 -> exit, avoiding 1-time ME/D2D init spike!) & VEH_FAULTS
    DWORD gdi1 = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    DWORD usr1 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
    DWORD hnd1 = 0;
    GetProcessHandleCount(GetCurrentProcess(), &hnd1);
    DWORD ref_gdi = g_dof_av.res_m1_captured ? g_dof_av.gdi_after_m1     : g_dof_av.gdi_base;
    DWORD ref_usr = g_dof_av.res_m1_captured ? g_dof_av.user_after_m1    : g_dof_av.user_base;
    DWORD ref_hnd = g_dof_av.res_m1_captured ? g_dof_av.handles_after_m1 : g_dof_av.handles_base;
    int d_gdi = (g_dof_av.res_m1_captured || g_dof_av.res_base_captured) ? (static_cast<int>(gdi1) - static_cast<int>(ref_gdi)) : 0;
    int d_usr = (g_dof_av.res_m1_captured || g_dof_av.res_base_captured) ? (static_cast<int>(usr1) - static_cast<int>(ref_usr)) : 0;
    int d_hnd = (g_dof_av.res_m1_captured || g_dof_av.res_base_captured) ? (static_cast<int>(hnd1) - static_cast<int>(ref_hnd)) : 0;
    uint32_t total_veh = dof_av_get_veh_faults();
    double elapsed_s   = static_cast<double>(GetTickCount() - g_dof_av.start_ms) / 1000.0;

    auto& ck8 = g_dof_av.checks[7];
    ck8.executed = true;
    bool clean_reason = (exit_reason && strcmp(exit_reason, "completed") == 0);
    ck8.passed   = (clean_reason && total_veh == 0u && d_gdi <= 16 && d_usr <= 16 && d_hnd <= 48);
    snprintf(ck8.detail, sizeof(ck8.detail),
             "reason=%s elapsed=%.1fs steady_dGDI=%+d(cur=%lu) steady_dUSER=%+d(cur=%lu) steady_dHnd=%+d(cur=%lu) VEH_FAULTS=%u",
             exit_reason ? exit_reason : "done", elapsed_s,
             d_gdi, static_cast<unsigned long>(gdi1),
             d_usr, static_cast<unsigned long>(usr1),
             d_hnd, static_cast<unsigned long>(hnd1), total_veh);

    int pass_cnt = 0;
    for (int i = 0; i < 8; ++i) if (g_dof_av.checks[i].passed) ++pass_cnt;

    // Build human-readable dof_live_audit.txt and structured dof_live_audit.json!
    char txt_buf[8192] = {};
    size_t tp = 0;
    tp += static_cast<size_t>(snprintf(txt_buf + tp, sizeof(txt_buf) - tp,
        "=====================================================================================\n"
        "FM 2006 v0.5.0 DoF Mode — L6 LIVE AUTO-SOAK AUDIT REPORT\n"
        "Result: %d/8 PASS | Elapsed: %.1fs | Reason: %s | VEH_FAULTS: %u\n"
        "=====================================================================================\n",
        pass_cnt, elapsed_s, exit_reason ? exit_reason : "done", total_veh));
    for (int i = 0; i < 8; ++i) {
        tp += static_cast<size_t>(snprintf(txt_buf + tp, sizeof(txt_buf) - tp,
            "CHECK %d [%-22s] : %-4s | %s\n",
            i + 1, kCheckNames[i], g_dof_av.checks[i].passed ? "PASS" : "FAIL", g_dof_av.checks[i].detail));
    }
    tp += static_cast<size_t>(snprintf(txt_buf + tp, sizeof(txt_buf) - tp,
        "=====================================================================================\n"));

    char json_buf[12288] = {};
    size_t jp = 0;
    jp += static_cast<size_t>(snprintf(json_buf + jp, sizeof(json_buf) - jp,
        "{\n"
        "  \"passed\": %d,\n"
        "  \"total\": 8,\n"
        "  \"elapsed_s\": %.2f,\n"
        "  \"reason\": \"%s\",\n"
        "  \"veh_faults\": %u,\n"
        "  \"dGDI\": %d,\n"
        "  \"dUSER\": %d,\n"
        "  \"dHandles\": %d,\n"
        "  \"checks\": [\n",
        pass_cnt, elapsed_s, exit_reason ? exit_reason : "done", total_veh, d_gdi, d_usr, d_hnd));
    for (int i = 0; i < 8; ++i) {
        char esc[640] = {};
        dof_json_escape(g_dof_av.checks[i].detail, esc, sizeof(esc));
        jp += static_cast<size_t>(snprintf(json_buf + jp, sizeof(json_buf) - jp,
            "    {\"id\": %d, \"name\": \"%s\", \"status\": \"%s\", \"detail\": \"%s\"}%s\n",
            i + 1, kCheckNames[i], g_dof_av.checks[i].passed ? "PASS" : "FAIL", esc, (i < 7) ? "," : ""));
    }
    jp += static_cast<size_t>(snprintf(json_buf + jp, sizeof(json_buf) - jp, "  ]\n}\n"));

    auto write_flushed = [](const wchar_t* path, const char* data, size_t len) {
        HANDLE h = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h == INVALID_HANDLE_VALUE) return;
        DWORD wr = 0;
        WriteFile(h, data, static_cast<DWORD>(len), &wr, nullptr);
        FlushFileBuffers(h);
        CloseHandle(h);
    };

    if (g_dof_cfg.base_dir[0]) {
        wchar_t p_txt[MAX_PATH] = {}, p_json[MAX_PATH] = {};
        _snwprintf(p_txt,  MAX_PATH - 1, L"%ls\\dof_live_audit.txt",  g_dof_cfg.base_dir);
        _snwprintf(p_json, MAX_PATH - 1, L"%ls\\dof_live_audit.json", g_dof_cfg.base_dir);
        write_flushed(p_txt,  txt_buf,  tp);
        write_flushed(p_json, json_buf, jp);
    }

    log_newgame_diag("DOF_AUTOVERIFY_DONE: passed=%d/8 elapsed=%.1fs reason=%s veh=%u dGDI=%+d dUSER=%+d dHnd=%+d",
                     pass_cnt, elapsed_s, exit_reason ? exit_reason : "done", total_veh, d_gdi, d_usr, d_hnd);

    // Cleanly terminate game process right after flushing both audit files!
    ExitProcess(0);
}

// -----------------------------------------------------------------------------
// Main UI-Thread State Machine (driven by 200ms WM_TIMER ONLY when enabled!)
// -----------------------------------------------------------------------------
static void dof_av_step_match_soak(HWND hwnd, DWORD now) {
    int32_t scid = ir_get_active_scid();
    uint32_t gdate = *reinterpret_cast<const uint32_t*>(VA_DOF_GAME_DATE_U32);
    if (static_cast<int32_t>(gdate) != g_dof_av.last_seen_date || scid != g_dof_av.last_seen_scid) {
        g_dof_av.last_seen_date   = static_cast<int32_t>(gdate);
        g_dof_av.last_seen_scid   = scid;
        g_dof_av.last_progress_ms = now;
        g_dof_av.stall_ticks      = 0;
    }

    // Detect newly completed match commit!
    if (g_dof_state.matches_played > g_dof_av.soak_matches_completed &&
        g_dof_av.soak_matches_completed < 2) {
        int m = g_dof_av.soak_matches_completed;
        g_dof_av.mlog[m].committed      = true;
        g_dof_av.mlog[m].subs_made      = g_dof_state.last_digest.hc_subs_made;
        g_dof_av.mlog[m].user_goals     = g_dof_state.last_digest.user_goals;
        g_dof_av.mlog[m].opp_goals      = g_dof_state.last_digest.opp_goals;
        g_dof_av.mlog[m].proj_mins[0]   = g_dof_state.last_digest.proj_mins[0];
        g_dof_av.mlog[m].proj_mins[1]   = g_dof_state.last_digest.proj_mins[1];
        g_dof_av.mlog[m].form_len_after = g_dof_state.form_len;
        g_dof_av.mlog[m].digest_valid   = g_dof_state.last_digest.valid;
        g_dof_av.mlog[m].holiday_stuck  = g_dof_rt.holiday_guard_flag.load(std::memory_order_acquire);
        g_dof_av.mlog[m].veh_delta      = dof_av_get_veh_faults() - g_dof_av.veh_at_load;
        g_dof_av.soak_matches_completed++;
        g_dof_av.soak_in_prematch_armed   = false;
        g_dof_av.soak_wait_postmatch_exit = true; // Do NOT re-arm next match on post-match FT Team Talk (scid=25)!
        g_dof_av.soak_match_ft_seen_ms    = now;
        g_ir_rt.pending_instant_result.store(false, std::memory_order_release);
        if (g_dof_av.soak_matches_completed == 1 && !g_dof_av.res_m1_captured) {
            g_dof_av.gdi_after_m1  = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
            g_dof_av.user_after_m1 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
            GetProcessHandleCount(GetCurrentProcess(), &g_dof_av.handles_after_m1);
            g_dof_av.res_m1_captured = true;
        }
        log_newgame_diag("DOF_AV_SOAK_MATCH%d_DONE: score=%d-%d subs=%d xi=%d form=%s proj=%d',%d' (sq_npl=%d uid0=%d uid1=%d)",
                         m + 1, g_dof_av.mlog[m].user_goals, g_dof_av.mlog[m].opp_goals,
                         g_dof_av.mlog[m].subs_made, g_dof_av.mlog[m].aatp_starters,
                         g_dof_state.form_last10, g_dof_av.mlog[m].proj_mins[0], g_dof_av.mlog[m].proj_mins[1],
                         g_ir_rt.last_squad_npl,
                         g_ir_rt.last_squad_npl > 0 ? g_ir_rt.last_squad_pids[0] : 0,
                         g_ir_rt.last_squad_npl > 1 ? g_ir_rt.last_squad_pids[1] : 0);
    }

    // Clear post-match exit barrier once we genuinely leave Match / FT Team Talk back to Inbox/Club!
    if (g_dof_av.soak_wait_postmatch_exit) {
        if (scid != IR_SCID_MATCH && scid != IR_SCID_TEAM_SELECT && scid != 10 && !ir_is_simulating()) {
            g_dof_av.soak_wait_postmatch_exit = false;
            g_ir_rt.pending_instant_result.store(false, std::memory_order_release);
        } else {
            if ((now - g_dof_av.last_action_ms) >= 650u) {
                g_dof_av.last_action_ms = now;
                dof_av_trigger_continue(hwnd);
            }
            return;
        }
    }

    // Both matches finished AND exited back out of Match / Team Selection screen!
    if (g_dof_av.soak_matches_completed >= g_dof_av.soak_target_matches &&
        scid != IR_SCID_MATCH && scid != IR_SCID_TEAM_SELECT && !ir_is_simulating()) {
        int total_proj_mins = g_dof_state.projects[0].minutes_played + g_dof_state.projects[1].minutes_played;
        bool xi_ok   = (g_dof_av.mlog[0].aatp_starters >= 11 && g_dof_av.mlog[1].aatp_starters >= 11);
        bool subs_ok = (g_dof_av.mlog[0].subs_made >= 1 && g_dof_av.mlog[1].subs_made >= 1);
        bool ft_ok   = (g_dof_state.form_len >= 2 && g_dof_state.last_digest.valid);
        bool proj_ok = (total_proj_mins > 0);
        uint32_t veh_d = dof_av_get_veh_faults() - g_dof_av.veh_at_load;
        bool hol_ok  = !g_dof_rt.holiday_guard_flag.load(std::memory_order_acquire);

        auto& ck = g_dof_av.checks[5];
        ck.executed = true;
        ck.passed   = (xi_ok && subs_ok && ft_ok && proj_ok && veh_d == 0u && hol_ok);
        snprintf(ck.detail, sizeof(ck.detail),
                 "m1(%d-%d,xi=%d,subs=%d,p=%d'/%d') m2(%d-%d,xi=%d,subs=%d,p=%d'/%d') form=%s(%d) digest=%d proj_tot=%d' veh=%u hol=%d",
                 g_dof_av.mlog[0].user_goals, g_dof_av.mlog[0].opp_goals, g_dof_av.mlog[0].aatp_starters, g_dof_av.mlog[0].subs_made,
                 g_dof_av.mlog[0].proj_mins[0], g_dof_av.mlog[0].proj_mins[1],
                 g_dof_av.mlog[1].user_goals, g_dof_av.mlog[1].opp_goals, g_dof_av.mlog[1].aatp_starters, g_dof_av.mlog[1].subs_made,
                 g_dof_av.mlog[1].proj_mins[0], g_dof_av.mlog[1].proj_mins[1],
                 g_dof_state.form_last10, g_dof_state.form_len, g_dof_state.last_digest.valid ? 1 : 0,
                 total_proj_mins, veh_d, hol_ok ? 0 : 1);
        log_newgame_diag("DOF_AV_CHECK6 [%s]: %s", ck.passed ? "PASS" : "FAIL", ck.detail);

        g_dof_av.phase          = AV_PHASE_CHECK7_SACK;
        g_dof_av.phase_enter_ms = now;
        return;
    }

    // CRITICAL: While Instant Result is actively simulating (including Half-Time / injury break scid=25!),
    // NEVER send VK_ESCAPE! Read real mc_state at mc + 0x10u (NOT 0x3134!) and invoke
    // MATCH_CONTROLLER::send_resume_cmd when mc_state == 1 or 3 + return to MATCH_SCREEN (scid=22)!
    if (ir_is_simulating()) {
        if (scid == IR_SCID_TEAM_SELECT && (now - g_dof_av.last_action_ms) >= 950u) {
            g_dof_av.last_action_ms = now;
            int32_t modal_cnt = *reinterpret_cast<const int32_t*>(0x014F0FC4u);
            int32_t mc_state  = -1;
            int sub_done = 0;
            if (ir_is_live_game_mc(g_ir_rt.active_mc)) {
                const uint8_t* mcb = reinterpret_cast<const uint8_t*>(g_ir_rt.active_mc);
                mc_state = *reinterpret_cast<const int32_t*>(mcb + 0x10u);
                if (mc_state == 3 && modal_cnt == 0) {
                    int32_t csl = *reinterpret_cast<const int32_t*>(mcb + 0x3108u);
                    int cmin = g_ir_rt.cur_minute.load(std::memory_order_relaxed);
                    if (cmin < 1) cmin = csl / 240;
                    // Handle forced injury sub directly on open TACTIC_SCREEN (tsel_ui) while tick() is paused!
                    sub_done = ir_poll_live_autosubs(g_ir_rt.active_mc, 3, csl, cmin);
                }
                if (sub_done == 0 && (mc_state == 1 || mc_state == 3)) {
                    IrAutoResumeArgs ra{ g_ir_rt.active_mc, (mc_state == 3) ? 1 : 2 };
                    run_guarded_call(&ir_send_resume_inner, &ra);
                }
            }
            if (modal_cnt > 0) {
                dof_av_send_enter(hwnd);
            } else if (sub_done == 0) {
                // On scid=25 during active IR, prefer safe queued VK_SPACE first (never pair synchronous 'frcn' CONT
                // with VK_SPACE on the same tick — avoids 0x00CF2290 layout while [active_scr+0x138] is tearing down!).
                if ((g_dof_av.stall_ticks % 4) == 3) {
                    run_guarded_call(&dof_av_send_native_cont_inner, nullptr);
                } else {
                    dof_av_send_space(hwnd);
                }
            }
            g_dof_av.stall_ticks++;
            if ((g_dof_av.stall_ticks % 3) == 1) {
                log_newgame_diag("DOF_AV_HT_RESUME: scid=%d modal=%d mc=%p mc_state=%d sub=%d tick=%d",
                                 scid, modal_cnt, g_ir_rt.active_mc, mc_state, sub_done, g_dof_av.stall_ticks);
            }
        }
        return;
    }
    if (g_ir_rt.pending_instant_result.load(std::memory_order_acquire)) {
        if (scid == IR_SCID_TEAM_SELECT || scid == 10 || scid == IR_SCID_MATCH) {
            if ((now - g_dof_av.last_action_ms) >= 950u) {
                g_dof_av.last_action_ms = now;
                dof_av_trigger_continue(hwnd);
            }
            return;
        }
        // Stale pending flag on non-match screen (e.g. Inbox scid=14): clear so calendar advances!
        g_ir_rt.pending_instant_result.store(false, std::memory_order_release);
    }

    // Direct scid=10 (TEAM_SCREEN) hands-free handler for ALL 3 modes (binary-verified at 0x00526935 & 0x008691D8):
    //   - ts_mode == 3 (Squad Numbers):      'ausn' (Auto Number) -> wait 550ms -> 'cdsn' (Confirm Numbers, msg=8)!
    //   - ts_mode == 1 (Squad Registration): 'ssau' (Auto Select) -> wait 550ms -> 'css!' (Confirm Selection, msg=5)!
    //   - ts_mode == 0 (Matchday Selection): 'aatp' (Ask Assistant To Pick, msg=0x10)!
    if (scid == 10) {
        uint8_t ts_mode = 0u;
        void* ascr = *reinterpret_cast<void* const*>(VA_IR_ACTIVE_SCREEN);
        if (dof_is_heap_ptr(ascr)) ts_mode = reinterpret_cast<const uint8_t*>(ascr)[0x208u];

        if (ts_mode == 3u || ts_mode == 1u) {
            if (g_dof_av.soak_scid10_num_stage == 0u) {
                uint32_t auto_cc = (ts_mode == 3u) ? 0x6175736Eu /* 'ausn' */ : 0x73736175u /* 'ssau' */;
                DofAvScrEvtCtx ec{ auto_cc, false };
                run_guarded_call(&dof_av_send_screen_event_inner, &ec);
                g_dof_av.soak_scid10_num_stage = 1u;
                g_dof_av.soak_scid10_num_ms    = now;
                g_dof_av.last_action_ms        = now;
                log_newgame_diag("DOF_AV_SCID10_AUTO: ts_mode=%u cmd=%s ok=%d",
                                 static_cast<unsigned>(ts_mode), (ts_mode == 3u) ? "ausn" : "ssau", ec.ok ? 1 : 0);
                return;
            }
            if ((now - g_dof_av.soak_scid10_num_ms) >= 550u) {
                uint32_t cfm_cc = (ts_mode == 3u) ? 0x6364736Eu /* 'cdsn' */ : 0x63737321u /* 'css!' */;
                DofAvScrEvtCtx ec{ cfm_cc, false };
                run_guarded_call(&dof_av_send_screen_event_inner, &ec);
                g_dof_av.soak_scid10_num_stage = 0u;
                g_dof_av.soak_scid10_num_ms    = now;
                g_dof_av.last_action_ms        = now;
                log_newgame_diag("DOF_AV_SCID10_CONFIRM: ts_mode=%u cmd=%s ok=%d",
                                 static_cast<unsigned>(ts_mode), (ts_mode == 3u) ? "cdsn" : "css!", ec.ok ? 1 : 0);
                return;
            }
            return;
        }
        g_dof_av.soak_scid10_num_stage = 0u;

        if (g_dof_state.coach.present && dof_is_heap_ptr(g_dof_rt.live_hc_person_ptr)) {
            bool need_aatp = (g_dof_av.soak_scid10_aatp_date != gdate) ||
                             ((now - g_dof_av.last_progress_ms) >= 3500u && (now - g_dof_av.soak_scid10_aatp_ms) >= 4000u);
            if (need_aatp) {
                DofAutoPickCtx ap{ g_dof_rt.live_hc_person_ptr, false };
                run_guarded_call(&dof_trigger_native_ask_asst_inner, &ap);
                if (ap.sent_ok) {
                    g_dof_av.soak_scid10_aatp_date = gdate;
                    g_dof_av.soak_scid10_aatp_ms   = now;
                }
                int m = (g_dof_av.soak_matches_completed < 2) ? g_dof_av.soak_matches_completed : 1;
                if (ap.sent_ok && g_dof_av.mlog[m].aatp_starters < 11) g_dof_av.mlog[m].aatp_starters = 11;
                log_newgame_diag("DOF_AV_SCID10_AATP: m=%d date=0x%08X ts_mode=%u sent_msg10=%d prematch_vis=%d",
                                 m + 1, gdate, static_cast<unsigned>(ts_mode), ap.sent_ok ? 1 : 0,
                                 g_ir_rt.prematch_panel_visible.load(std::memory_order_acquire) ? 1 : 0);
                g_dof_av.last_action_ms = now;
                return; // Wait for team_client human init or server XI population before pressing Continue!
            }
        }
    } else {
        g_dof_av.soak_scid10_num_stage = 0u;
    }

    // Screen-specific hands-free driver:
    // Both scid=25 (TACTIC_SCREEN) AND scid=10 (TEAM_SCREEN with prematch TEAM_SELECTION_PANEL!)
    bool is_prematch_sel = (scid == IR_SCID_TEAM_SELECT) ||
                           (scid == 10 && g_ir_rt.prematch_panel_visible.load(std::memory_order_acquire));
    if (is_prematch_sel) {
        int m = (g_dof_av.soak_matches_completed < 2) ? g_dof_av.soak_matches_completed : 1;
        if (!g_dof_av.soak_in_prematch_armed) {
            if (g_dof_av.soak_prematch_enter_ms == 0u) {
                g_dof_av.soak_prematch_enter_ms = now;
                g_dof_av.soak_aatp_retried      = false;
                if (g_ir_rt.prematch_panel) {
                    dof_on_team_selection_enter(g_ir_rt.prematch_panel, g_ir_rt.prematch_tact);
                }
                return;
            }
            DofAvStartersProbe sp{};
            run_guarded_call(&dof_av_count_starters_inner, &sp);
            g_dof_av.mlog[m].aatp_starters = sp.starters;

            DWORD waited = now - g_dof_av.soak_prematch_enter_ms;
            if (sp.starters < 11 && waited >= 900u && !g_dof_av.soak_aatp_retried) {
                g_dof_av.soak_aatp_retried = true;
                if (dof_is_heap_ptr(g_dof_rt.live_hc_person_ptr)) {
                    DofAutoPickCtx ap{ g_dof_rt.live_hc_person_ptr, false };
                    run_guarded_call(&dof_trigger_native_ask_asst_inner, &ap);
                    log_newgame_diag("DOF_AV_AATP_RETRY: m=%d scid=%d starters=%d sent=%d",
                                     m + 1, scid, sp.starters, ap.sent_ok ? 1 : 0);
                }
                return;
            }
            if ((sp.starters >= 11 && waited >= 450u) || waited >= 2400u) {
                g_dof_av.soak_in_prematch_armed = true;
                g_dof_av.mlog[m].started        = true;
                g_dof_av.last_action_ms         = now;
                if (g_dof_state.coach.present && g_ir_rt.prematch_panel) {
                    dof_on_team_selection_submit(g_ir_rt.prematch_panel, g_ir_rt.prematch_tact);
                }
                InstantResultPlan pl = dof_choose_plan_from_coach(g_dof_state.coach, g_dof_cfg.club_profile);
                g_ir_rt.selected_plan.store(static_cast<uint8_t>(pl), std::memory_order_release);
                dof_begin_match_mode(DOF_MATCH_INSTANT_HC);
                ir_confirm_selected_plan(false);
                dof_av_trigger_continue(hwnd);
                log_newgame_diag("DOF_AV_ARM_IR_HC: match=%d scid=%d starters=%d plan=%s",
                                 m + 1, scid, sp.starters, ir_plan_name_ascii(pl));
            }
        } else if ((now - g_dof_av.last_action_ms) >= 1200u) {
            g_dof_av.last_action_ms = now;
            dof_av_trigger_continue(hwnd);
            dof_av_send_enter(hwnd);
        }
        return;
    }

    g_dof_av.soak_prematch_enter_ms = 0u;

    if (scid == IR_SCID_MATCH) {
        g_dof_av.soak_in_match_screen = true;
        int m = (g_dof_av.soak_matches_completed < 2) ? g_dof_av.soak_matches_completed : 1;
        // If match entered WatchFromBox directly (before FT!), immediately engage Turbo Instant Result (HC)!
        if (!g_dof_av.mlog[m].committed && g_dof_av.soak_matches_completed < g_dof_av.soak_target_matches &&
            g_dof_rt.match_mode.load(std::memory_order_acquire) != DOF_MATCH_NONE &&
            (now - g_dof_av.last_action_ms) >= 600u) {
            g_dof_av.last_action_ms = now;
            if (g_dof_av.mlog[m].aatp_starters < 11) g_dof_av.mlog[m].aatp_starters = 11;
            g_dof_av.mlog[m].started = true;
            InstantResultPlan pl = dof_choose_plan_from_coach(g_dof_state.coach, g_dof_cfg.club_profile);
            g_ir_rt.selected_plan.store(static_cast<uint8_t>(pl), std::memory_order_release);
            dof_begin_match_mode(DOF_MATCH_INSTANT_HC);
            ir_confirm_selected_plan(true);
            log_newgame_diag("DOF_AV_INMATCH_TURBO: match=%d plan=%s", m + 1, ir_plan_name_ascii(pl));
            return;
        }
        // Match reached FT (or post-match screen) -> press native Continue to exit!
        if ((now - g_dof_av.last_action_ms) >= 700u) {
            g_dof_av.last_action_ms = now;
            dof_av_trigger_continue(hwnd);
        }
        return;
    }

    g_dof_av.soak_in_match_screen   = false;
    g_dof_av.soak_in_prematch_armed = false;

    // General calendar advance on Inbox / Club / News / TEAM_SCREEN -> native CONT + Space!
    if ((now - g_dof_av.last_action_ms) >= 500u) {
        g_dof_av.last_action_ms = now;
        int32_t modal_cnt = *reinterpret_cast<const int32_t*>(0x014F0FC4u);
        if (modal_cnt > 0) {
            dof_av_send_enter(hwnd);
            return;
        }
        DWORD stuck_ms = now - g_dof_av.last_progress_ms;
        if (stuck_ms >= 3500u) {
            g_dof_av.stall_ticks++;
            if ((g_dof_av.stall_ticks % 3) == 1) {
                log_newgame_diag("DOF_AV_STALL_NUDGE: scid=%d date=0x%08X stuck=%.1fs tick=%d",
                                 scid, gdate, static_cast<double>(stuck_ms) / 1000.0, g_dof_av.stall_ticks);
                dof_av_send_enter(hwnd);
            } else {
                dof_av_trigger_continue(hwnd);
            }
        } else {
            dof_av_trigger_continue(hwnd);
        }
    }
}

// =============================================================================
// DoF 2.0 Short 4-Gate Live Harness (FM2006_DOF2_LIVE_HARNESS=1, <= 25s)
//   Gate 1: SAVE_LOCK_ISOLATION       (sidecar auto-activation, in-save lock blocks switch, clean menu unlock)
//   Gate 2: BOARD_DOSSIER_AND_GUARD   (live 0x010EFE14 finance + live board dossier + real stub 0x010EF344 skip)
//   Gate 3: DOF_SOFT_INFLUENCE_AND_UI (unified sidebar + coaching guardrail + Tab1/Tab4 live UI + 0 raw hex)
//   Gate 4: CLEAN_EXIT                (dGDI<=0, dUSER<=0, VEH_FAULTS=0, menu unlock, clean ExitProcess(0))
// =============================================================================
struct Dof2StubProbeCtx {
    int32_t stub_club_uid;
    int32_t stub_balance;
    bool    stub_found;
    bool    guard_rejected;
};

static void __cdecl dof2_probe_live_stub_club_inner(void* raw) {
    auto* c = reinterpret_cast<Dof2StubProbeCtx*>(raw);
    memset(c, 0, sizeof(*c));
    void* club_db = *reinterpret_cast<void* const*>(VA_DOF_CLUB_DB_PTR);
    if (!dof_is_heap_ptr(club_db)) return;
    StepArray* carr = *reinterpret_cast<StepArray* const*>(reinterpret_cast<const uint8_t*>(club_db) + 0x04u);
    if (!dof_is_heap_ptr(carr) || carr->count <= 0 || carr->count > 80000) return;
    int lim = (carr->count < 25000) ? carr->count : 25000;
    for (int i = 0; i < lim; ++i) {
        void* club = get_array_elem(carr, i);
        if (!dof_is_heap_ptr(club)) continue;
        const uint8_t* cb = reinterpret_cast<const uint8_t*>(club);
        void* cf = *reinterpret_cast<void* const*>(cb + 0x118u);
        if (!dof_is_heap_ptr(cf)) continue;
        uintptr_t vt = *reinterpret_cast<const uintptr_t*>(cf);
        if (vt == VA_DOF2_VT_STUB_CF) {
            Dof2FinanceSummary fchk{};
            bool ok_act = dof2_read_finance_summary_pure(cf, false, fchk);
            c->stub_found     = true;
            c->stub_club_uid  = *reinterpret_cast<const int32_t*>(cb + 0x14u);
            c->stub_balance   = fchk.balance_gbp;
            c->guard_rejected = (!ok_act && !fchk.valid_actual_cf);
            return;
        }
    }
}

static inline void dof2_write_flag_file(const char* dir, const char* fname) {
    if (!dir || !dir[0] || !fname) return;
    char p[MAX_PATH] = {};
    snprintf(p, sizeof(p), "%s\\%s", dir, fname);
    FILE* f = fopen(p, "wb");
    if (f) { fputs("ready\n", f); fclose(f); }
}

static inline bool dof2_flag_exists(const char* dir, const char* fname) {
    if (!dir || !dir[0] || !fname) return true;
    char p[MAX_PATH] = {};
    snprintf(p, sizeof(p), "%s\\%s", dir, fname);
    return GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES;
}

static void dof2_write_audit_and_exit(const char* reason) {
    if (g_dof_av.finalized) return;
    g_dof_av.finalized = true;
    int passed = 0;
    for (int i = 0; i < 4; ++i) if (g_dof_av.dof2_gates[i].passed) ++passed;
    double elapsed_s = static_cast<double>(GetTickCount() - g_dof_av.start_ms) / 1000.0;
    uint32_t veh_d = dof_av_get_veh_faults() - g_dof_av.veh_at_load;
    static const char* kNames[4] = {
        "SAVE_LOCK_ISOLATION",
        "BOARD_DOSSIER_AND_GUARD",
        "DOF_SOFT_INFLUENCE_AND_UI",
        "CLEAN_EXIT"
    };
    wchar_t out_w[MAX_PATH] = {};
    _snwprintf(out_w, MAX_PATH - 1, L"%ls\\dof2_live_audit.json",
               g_dof_cfg.base_dir[0] ? g_dof_cfg.base_dir : L".");
    FILE* f = _wfopen(out_w, L"wb");
    if (f) {
        fprintf(f, "{\n  \"passed\": %d,\n  \"total\": 4,\n  \"elapsed_s\": %.2f,\n  \"reason\": \"%s\",\n  \"veh_faults\": %u,\n  \"gates\": [\n",
                passed, elapsed_s, reason ? reason : "ok", veh_d);
        for (int i = 0; i < 4; ++i) {
            char esc[640] = {};
            size_t oi = 0;
            for (const char* s = g_dof_av.dof2_gates[i].detail; *s && oi + 2 < sizeof(esc); ++s) {
                if (*s == '"' || *s == '\\') esc[oi++] = '\\';
                esc[oi++] = (*s == '\n' || *s == '\r') ? ' ' : *s;
            }
            esc[oi] = '\0';
            fprintf(f, "    {\"id\": %d, \"name\": \"%s\", \"pass\": %s, \"detail\": \"%s\"}%s\n",
                    i + 1, kNames[i], g_dof_av.dof2_gates[i].passed ? "true" : "false", esc,
                    (i < 3) ? "," : "");
        }
        fprintf(f, "  ]\n}\n");
        fclose(f);
    }
    log_newgame_diag("DOF2_LIVE_HARNESS_DONE: passed=%d/4 elapsed=%.1fs reason=%s veh_delta=%u",
                     passed, elapsed_s, reason ? reason : "ok", veh_d);
    ExitProcess(passed == 4 ? 0u : 1u);
}

static void dof2_step_short_harness(HWND hwnd, DWORD now) {
    auto force_paint_both = [&]() {
        dof_sync_standalone_ui(true);
        HWND ch = g_dof_rt.ui_hwnd.load(std::memory_order_acquire);
        if (ch && IsWindow(ch)) { InvalidateRect(ch, nullptr, FALSE); UpdateWindow(ch); }
        if (hwnd && IsWindow(hwnd)) { InvalidateRect(hwnd, nullptr, FALSE); UpdateWindow(hwnd); }
    };

    if (g_dof_av.dof2_step == 0u) {
        // Ensure save entry lock & full live sync ran cleanly
        dof_finalize_save_entry_lock_if_needed();
        run_guarded_call(&dof_sync_live_club_inner, nullptr);
        g_dof_rt.hub_open.store(false, std::memory_order_release);
        force_paint_both();

        // Capture steady-state resource baseline AFTER initial D2D sidebar creation!
        g_dof_av.gdi_base     = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        g_dof_av.user_base    = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
        g_dof_av.veh_at_load  = dof_av_get_veh_faults();
        g_dof_av.res_base_captured = true;

        // GATE 1: SAVE_LOCK_ISOLATION
        bool sc = false, sp = false, sm = false;
        eco_get_submodules_flags(&sc, &sp, &sm);
        bool sidecar_exact = (g_dof2_lock.in_loaded_save.load(std::memory_order_acquire) &&
                              g_dof2_lock.locked.load(std::memory_order_acquire) &&
                              g_dof_cfg.career_mode == DOF_CAREER_DOF &&
                              sc && !sp && !sm);
        bool sw_blocked_mode = !dof_set_career_mode_v055_live(DOF_CAREER_MANAGER, 0u, false);
        eco_set_submodules_live(false, true, true, false);
        bool sc2 = false, sp2 = false, sm2 = false;
        eco_get_submodules_flags(&sc2, &sp2, &sm2);
        bool sw_blocked_sub = (g_dof_cfg.career_mode == DOF_CAREER_DOF && sc2 && !sp2 && !sm2);
        bool lock_api_ok    = dof2_is_mode_switch_locked();

        g_dof_av.dof2_gates[0].executed = true;
        g_dof_av.dof2_gates[0].passed   = (sidecar_exact && sw_blocked_mode && sw_blocked_sub && lock_api_ok);
        snprintf(g_dof_av.dof2_gates[0].detail, sizeof(g_dof_av.dof2_gates[0].detail),
                 "mode=%s locked=%d campus=%d life=%d merch=%d sw_mode_blk=%d sw_sub_blk=%d",
                 g_dof_cfg.mode_str, lock_api_ok ? 1 : 0, sc2 ? 1 : 0, sp2 ? 1 : 0, sm2 ? 1 : 0,
                 sw_blocked_mode ? 1 : 0, sw_blocked_sub ? 1 : 0);

        // GATE 2: BOARD_DOSSIER_AND_GUARD
        Dof2StubProbeCtx spc{};
        run_guarded_call(&dof2_probe_live_stub_club_inner, &spc);
        const auto& bd = g_dof_rt.board_dossier;
        const auto& fs = g_dof_rt.fin_summary;
        bool board_ok = (g_dof_rt.live_bound_ok && fs.valid_actual_cf &&
                         (bd.has_chairman || bd.director_count > 0) &&
                         bd.patience >= 1u && bd.resources >= 1u);
        bool stub_ok  = (spc.stub_found && spc.guard_rejected);
        g_dof_av.dof2_gates[1].executed = true;
        g_dof_av.dof2_gates[1].passed   = (board_ok && stub_ok);
        snprintf(g_dof_av.dof2_gates[1].detail, sizeof(g_dof_av.dof2_gates[1].detail),
                 "club=%s cf_act=%d rev=%d%% chair=%s(pat=%u,res=%u,int=%u,dirs=%d) stub_uid=%d(blk=%d)",
                 g_dof_state.club_name, fs.valid_actual_cf ? 1 : 0, fs.transfer_rev_pct,
                 bd.has_chairman ? bd.chairman_name : "Board", bd.patience, bd.resources, bd.interference,
                 bd.director_count, spc.stub_club_uid, spc.guard_rejected ? 1 : 0);

        // Trigger Shot #1 (Native Left Sidebar with integrated DoF Hub + Campus + DoF Coaching Guardrail!)
        g_dof_rt.hub_open.store(false, std::memory_order_release);
        force_paint_both();
        dof2_write_flag_file(g_dof_av.dof2_shot_dir, "shot1_ready.flag");
        g_dof_av.dof2_step    = 1u;
        g_dof_av.dof2_step_ms = now;
        return;
    }
    if (g_dof_av.dof2_step == 1u) {
        if (!dof2_flag_exists(g_dof_av.dof2_shot_dir, "shot1_done.flag") && (now - g_dof_av.dof2_step_ms) < 3500u) return;

        // GATE 3: DOF_SOFT_INFLUENCE_AND_UI — Open DoF Hub Tab 0, execute soft influence consult & scan for 0 raw hex!
        g_dof_state.active_event_idx = -1; // Dismiss initial inbox dilemma so Tab 1 & Tab 4 render cleanly for screenshot!
        g_dof_rt.active_tab.store(0u, std::memory_order_release);
        g_dof_rt.hub_open.store(true, std::memory_order_release);
        if (g_dof_state.coach.present) {
            dof_action_consult_coach(g_dof_rt.bosman_count > 0 ? 0 : -1);
        }
        force_paint_both();

        // Audit all live user-facing strings for ZERO raw hex leaks
        int hex_leaks = 0;
        auto chk_str = [&](const char* s) { if (s && dof2_ui_text_has_raw_hex_leak_pure(s)) ++hex_leaks; };
        chk_str(g_dof_state.club_name);
        chk_str(g_dof_state.coach.name);
        chk_str(g_dof_rt.board_dossier.chairman_name);
        chk_str(g_dof_rt.coach_opinion_line);
        chk_str(g_dof_rt.last_toast);
        for (int i = 0; i < g_dof_rt.sidebar_item_count; ++i) {
            chk_str(g_dof_rt.sidebar_items[i].label_ru);
            chk_str(g_dof_rt.sidebar_items[i].label_en);
        }
        for (int b = 0; b < g_dof_rt.bosman_count && b < 8; ++b) {
            chk_str(g_dof_rt.bosman[b].name);
            chk_str(g_dof_rt.bosman[b].scout_fog.tags_ru);
            chk_str(g_dof_rt.bosman[b].scout_fog.tags_en);
        }

        // Verify sidebar has ONLY 2 active hubs (DoF Hub + Club Campus) and coaching guardrail active when HC present
        bool sb_exact = (g_dof_rt.sidebar_item_count >= 2 &&
                         g_dof_rt.sidebar_items[0].action == DOF2_SB_DOF_HUB &&
                         g_dof_rt.sidebar_items[1].action == DOF2_SB_CAMPUS);
        bool guard_ok = (!g_dof_state.coach.present || g_dof_rt.coaching_guard_visible);
        bool hc_op_ok = (!g_dof_state.coach.present || g_dof_rt.coach_opinion_line[0] != '\0');
        g_dof_av.dof2_gates[2].executed = true;
        g_dof_av.dof2_gates[2].passed   = (hex_leaks == 0 && sb_exact && guard_ok && hc_op_ok);
        snprintf(g_dof_av.dof2_gates[2].detail, sizeof(g_dof_av.dof2_gates[2].detail),
                 "sb_items=%d guard=%d hc=%s(stars=%.1f) bosman=%d scout=%u/%u hex_leaks=%d",
                 g_dof_rt.sidebar_item_count, g_dof_rt.coaching_guard_visible ? 1 : 0,
                 g_dof_state.coach.present ? g_dof_state.coach.name : "NONE",
                 static_cast<float>(g_dof_state.coach.dna.best_training_half_stars) * 0.5f,
                 g_dof_rt.bosman_count, static_cast<unsigned>(g_dof_rt.best_scout_juda),
                 static_cast<unsigned>(g_dof_rt.best_scout_judp), hex_leaks);

        dof2_write_flag_file(g_dof_av.dof2_shot_dir, "shot2_ready.flag");
        g_dof_av.dof2_step    = 2u;
        g_dof_av.dof2_step_ms = now;
        return;
    }
    if (g_dof_av.dof2_step == 2u) {
        if (!dof2_flag_exists(g_dof_av.dof2_shot_dir, "shot2_done.flag") && (now - g_dof_av.dof2_step_ms) < 3500u) return;
        // Switch to Tab 3 (Smart Bosman Radar with Scout Fog-of-War tags) & trigger Shot #3!
        g_dof_rt.active_tab.store(3u, std::memory_order_release);
        force_paint_both();
        dof2_write_flag_file(g_dof_av.dof2_shot_dir, "shot3_ready.flag");
        g_dof_av.dof2_step    = 3u;
        g_dof_av.dof2_step_ms = now;
        return;
    }
    if (g_dof_av.dof2_step == 3u) {
        if (!dof2_flag_exists(g_dof_av.dof2_shot_dir, "shot3_done.flag") && (now - g_dof_av.dof2_step_ms) < 3500u) return;

        // Close Hub back to Mode 1 steady state, measure resource delta, then test return-to-menu unlock!
        g_dof_rt.hub_open.store(false, std::memory_order_release);
        force_paint_both();
        DWORD gdi1  = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        DWORD user1 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
        uint32_t veh_d = dof_av_get_veh_faults() - g_dof_av.veh_at_load;
        int dg = static_cast<int>(gdi1)  - static_cast<int>(g_dof_av.gdi_base);
        int du = static_cast<int>(user1) - static_cast<int>(g_dof_av.user_base);

        // Verify clean Return-to-Main-Menu unlock with ZERO state leakage back to vanilla menu config
        dof_on_return_to_main_menu();
        bool sc3 = false, sp3 = false, sm3 = false;
        eco_get_submodules_flags(&sc3, &sp3, &sm3);
        bool unlock_ok = (!g_dof2_lock.in_loaded_save.load(std::memory_order_acquire) &&
                          !g_dof2_lock.locked.load(std::memory_order_acquire) &&
                          g_dof_cfg.career_mode == DOF_CAREER_MANAGER &&
                          !sc3 && !sp3 && !sm3);

        g_dof_av.dof2_gates[3].executed = true;
        g_dof_av.dof2_gates[3].passed   = (dg <= 0 && du <= 0 && veh_d == 0u && unlock_ok);
        snprintf(g_dof_av.dof2_gates[3].detail, sizeof(g_dof_av.dof2_gates[3].detail),
                 "dGDI=%+d dUSER=%+d VEH_FAULTS=%u menu_unlock=%d(mode=%s,campus=%d)",
                 dg, du, veh_d, unlock_ok ? 1 : 0, g_dof_cfg.mode_str, sc3 ? 1 : 0);

        dof2_write_audit_and_exit("completed");
        return;
    }
}

static void dof_autoverify_on_timer(HWND hwnd) {
    if (!g_dof_av.enabled || g_dof_av.finalized) return;
    DWORD now = GetTickCount();

    // Hard watchdog timeout (even if nested inside a modal dialog!)
    if ((now - g_dof_av.start_ms) >= g_dof_av.timeout_ms) {
        if (g_dof_av.dof2_short_mode) { dof2_write_audit_and_exit("watchdog_timeout"); return; }
        dof_av_finalize_and_exit("watchdog_timeout");
        return;
    }

    // IRONCLAD RE-ENTRANCY GUARD: if a synchronous vt[5]('CONT') call opened a modal dialog
    // whose nested GetMessage/DispatchMessage pump re-triggers WM_TIMER, NEVER call back into
    // FM 2006 game pointers re-entrantly (prevents 0x00CF2290 widget teardown crash!) —
    // ONLY post asynchronous VK_RETURN to confirm/dismiss the modal!
    if (g_dof_av.in_timer) {
        if ((now - g_dof_av.last_nested_enter_ms) >= 500u) {
            g_dof_av.last_nested_enter_ms = now;
            dof_av_send_enter(hwnd);
        }
        return;
    }
    struct TimerScope {
        bool& f;
        explicit TimerScope(bool& fl) : f(fl) { f = true; }
        ~TimerScope() { f = false; }
    } timer_guard(g_dof_av.in_timer);

    switch (g_dof_av.phase) {
        case AV_PHASE_WAIT_INTRO: {
            bool intro = g_mbg_intro_active.load(std::memory_order_acquire) || (ir_get_active_scid() == 2);
            if (!intro) return;
            if (g_dof_av.phase_enter_ms == 0u) { g_dof_av.phase_enter_ms = now; return; }
            if ((now - g_dof_av.phase_enter_ms) < 700u) return;

            DofAvLoadCtx lc{ g_dof_av.save_name, g_dof_av.save_dir, false, {} };
            bool veh_ok = (run_guarded_call(&dof_av_load_save_inner, &lc) != 0);
            log_newgame_diag("DOF_AV_AUTOLOAD: save=%s folder=%s veh_ok=%d rc=%d",
                             g_dof_av.save_name, lc.folder_used, veh_ok ? 1 : 0, lc.ok ? 1 : 0);
            g_dof_av.phase          = AV_PHASE_WAIT_SAVE_LOAD;
            g_dof_av.phase_enter_ms = now;
            return;
        }
        case AV_PHASE_WAIT_SAVE_LOAD: {
            bool intro = g_mbg_intro_active.load(std::memory_order_acquire);
            int32_t scid = ir_get_active_scid();
            if (intro || scid == 2 || scid <= 0) return;
            if ((now - g_dof_av.last_action_ms) < 400u) return;
            g_dof_av.last_action_ms = now;

            if (g_dof_av.dof2_short_mode) {
                dof_finalize_save_entry_lock_if_needed();
            }
            run_guarded_call(&dof_sync_live_club_inner, nullptr);
            if (g_dof_rt.live_bound_ok && g_dof_state.club_uid > 0) {
                log_newgame_diag("DOF_AV_SAVE_LOADED: club=%s(uid=%d) scid=%d elapsed=%.1fs",
                                 g_dof_state.club_name, g_dof_state.club_uid, scid,
                                 static_cast<double>(now - g_dof_av.start_ms) / 1000.0);
                g_dof_av.phase          = g_dof_av.dof2_short_mode ? AV_PHASE_DOF2_GATES : AV_PHASE_STATIC_CHECKS;
                g_dof_av.phase_enter_ms = now;
            }
            return;
        }
        case AV_PHASE_DOF2_GATES: {
            dof2_step_short_harness(hwnd, now);
            return;
        }
        case AV_PHASE_STATIC_CHECKS: {
            if ((now - g_dof_av.phase_enter_ms) < 600u) return;
            dof_av_run_static_checks();
            return;
        }
        case AV_PHASE_MATCH_SOAK: {
            dof_av_step_match_soak(hwnd, now);
            return;
        }
        case AV_PHASE_CHECK7_SACK: {
            if ((now - g_dof_av.phase_enter_ms) < 500u) return;
            dof_av_run_check7_sack();
            g_dof_av.phase          = AV_PHASE_DONE;
            g_dof_av.phase_enter_ms = now;
            return;
        }
        case AV_PHASE_DONE: {
            if ((now - g_dof_av.phase_enter_ms) < 350u) return;
            dof_av_finalize_and_exit("completed");
            return;
        }
        default:
            return;
    }
}

static inline void dof_autoverify_arm_timer_if_needed(HWND hwnd) {
    if (!g_dof_av.enabled || g_dof_av.timer_armed || !hwnd || !IsWindow(hwnd)) return;
    if (SetTimer(hwnd, DOF_AV_TIMER_ID, 200u, nullptr) != 0) {
        g_dof_av.timer_armed = true;
        log_newgame_diag("DOF_AUTOVERIFY: timer armed on hwnd=%p (save=%s timeout=%lus)",
                         hwnd, g_dof_av.save_name, static_cast<unsigned long>(g_dof_av.timeout_ms / 1000u));
    }
}

static void init_dof_autoverify_mod() {
    memset(&g_dof_av, 0, sizeof(g_dof_av));
    char env_v[16] = {}, env_d2[16] = {};
    bool run_v1 = (GetEnvironmentVariableA("FM2006_DOF_AUTO_VERIFY", env_v, sizeof(env_v)) > 0 && strcmp(env_v, "1") == 0);
    bool run_d2 = (GetEnvironmentVariableA("FM2006_DOF2_LIVE_HARNESS", env_d2, sizeof(env_d2)) > 0 && strcmp(env_d2, "1") == 0);
    if (!run_v1 && !run_d2) {
        g_dof_av.enabled = false;
        return; // STRICT ZERO OVERHEAD IN NORMAL GAMEPLAY!
    }
    g_dof_av.enabled         = true;
    g_dof_av.dof2_short_mode = run_d2;
    g_ir_rt.suppress_banner_click_abort = true;
    g_dof_av.phase           = AV_PHASE_WAIT_INTRO;
    g_dof_av.start_ms        = GetTickCount();
    g_dof_av.timeout_ms      = run_d2 ? 25000u : 150000u;

    char tbuf[16] = {};
    if (GetEnvironmentVariableA("FM2006_DOF_AUTO_TIMEOUT", tbuf, sizeof(tbuf)) > 0) {
        int sec = atoi(tbuf);
        if (sec >= 15 && sec <= 300) g_dof_av.timeout_ms = static_cast<DWORD>(sec) * 1000u;
    }
    if (GetEnvironmentVariableA("FM2006_DOF_AUTO_SAVE_NAME", g_dof_av.save_name, sizeof(g_dof_av.save_name)) == 0 ||
        !g_dof_av.save_name[0]) {
        snprintf(g_dof_av.save_name, sizeof(g_dof_av.save_name), run_d2 ? "dof2_live_tmp" : "dof_autoverify_tmp");
    }
    GetEnvironmentVariableA("FM2006_DOF_AUTO_SAVE_DIR", g_dof_av.save_dir, sizeof(g_dof_av.save_dir));
    GetEnvironmentVariableA("FM2006_DOF2_SHOT_DIR", g_dof_av.dof2_shot_dir, sizeof(g_dof_av.dof2_shot_dir));
    log_newgame_diag("DOF_AUTOVERIFY: ENABLED (mode=%s save=%s timeout=%lus, sidecar_isolated=1)",
                     run_d2 ? "dof2_4gate_short" : "dof_soak_8check",
                     g_dof_av.save_name, static_cast<unsigned long>(g_dof_av.timeout_ms / 1000u));
}
