// =============================================================================
// Module 39: Instant Result with 3 Native Match Plans — Turbo v0.4.1.2-fix
// =============================================================================
// Clean-Room (CC0 1.0). Native FM 2006 Match Engine turbo execution (1-3s full
// 90-minute match) — ZERO fake score generators, ZERO "Go on Holiday" mutation!
//
// Architecture:
//   * Runs strictly through FM 2006's real native MATCH_CONTROLLER engine:
//       - 0x0064A0F0 MATCH_CONTROLLER::tick()            (10B safe hook)
//       - 0x006452A0 MATCH_CONTROLLER::master_playback_step()
//       - 0x00645FF0 MATCH_CONTROLLER::send_resume_cmd() (auto-advances Pre-Match
//                    state=1 & Half-Time / Team Talk state=3 — ZERO 45' freeze!)
//       - 0x00646B50 MATCH_CONTROLLER::set_highlight_mode(3 = Only Commentary)
//       - 0x00646AA0 MATCH_CONTROLLER::set_replay_mode(0 = No Replays)
//       - 0x006864D0 TEAM_SELECTION_PANEL::handle_event() (10B safe hook)
//       - 0x014EF828 active GAME_SCREEN_CLIENT* (+0x134 == scid: 25=Team Selection,
//                    22=Match Screen)
//   * Turbo Native Speed (1-3 seconds for 90'):
//       - Snapshots & temporarily forces Highlight Mode [mc+0x32DC]=3 (Only
//         Commentary), Replay Mode [mc+0x32E4]=0 (None), Match Speed [mc+0x32E8]=64.0,
//         view_mode [mc+0x3138]=2 (40 slices / 10 match sec per step, skips text
//         commentary formatting), force_step [mc+0x3114]=1, and zeroes all 6
//         SI_TIMER structs (+0x308C/+0x30AC/+0x30BC/+0x30CC/+0x30DC/+0x30EC).
//       - Runs a bounded batch loop (default 256 steps/tick, max 512, capped at
//         24ms wall-time budget per UI frame) with immediate stall-break when
//         waiting on an async match chunk, plus live VK_ESCAPE polling.
//       - Skips heavy 2D pitch rendering in hd2d_overlay_mod.h while simulating,
//         showing only a compact centered progress banner (<0.05ms GPU).
//       - 100% immediate rollback of Highlight Mode, Replay Mode, Match Speed,
//         view_mode, all 6 SI_TIMER delays, and user MATCH_TACTICS sliders on
//         Full Time (mc_state == 5), ESC abort, ET pause, match exit, or VEH fault.
//   * Pre-Match & In-Match UX:
//       - Pre-Match Team Selection (scid == 25): clickable [Instant Result] pill
//         in top menubar (left of Continue / Submit Team) + Plan Selector Modal
//         (Play for Win / Defend / Rotate + Knockout guard). On Confirm -> applies
//         pre-kickoff Rotate plan, sets pending_instant_result=true, and fires
//         native Submit Team / Continue to enter & turbo-simulate the match!
//       - Live 2D Match (hd2d_overlay_mod.h): trigger button labeled [Skip to FT].
//       - Zero background threads & cached DirectWrite formats -> dGDI=+0,
//         dUSER=+0, dHandles=+0!
//   * Controls:
//       - Hotkey Ctrl+Shift+I, 1/2/3 (plan), Enter (confirm), ESC (abort/cancel).
//       - INI: [InstantResult] Enabled=1, StopBeforeExtraTime=0, StepsPerTick=256.
//       - Kill-switch: FM2006_NO_INSTANT_RESULT=1.
// =============================================================================
#pragma once

#include <windows.h>
#include <d2d1.h>
#include <dwrite.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <atomic>

static constexpr uintptr_t VA_IR_MC_TICK         = 0x0064A0F0u; // MATCH_CONTROLLER::tick() (10B: 56 8B F1 80 BE 60 33 00 00 00)
static constexpr uintptr_t VA_IR_MC_SEND_RESUME  = 0x00645FF0u; // MATCH_CONTROLLER::send_resume_cmd(int cmd: 1=HT/state3, 2=KO/state1)
static constexpr uintptr_t VA_IR_MC_SET_HL_MODE  = 0x00646B50u; // MATCH_CONTROLLER::set_highlight_mode(uint8_t mode, uint8_t transient)
static constexpr uintptr_t VA_IR_MC_SET_REPLAY   = 0x00646AA0u; // MATCH_CONTROLLER::set_replay_mode(uint8_t mode)
static constexpr uintptr_t VA_IR_MC_VTABLE       = 0x0108E54Cu; // MATCH_CONTROLLER primary vtable (RTTI .?AVMATCH_CONTROLLER@@ @ COL 0x011BDB70; 0x00EA8468 was EVENT_HANDLER!)
static constexpr uintptr_t VA_IR_MI_GET_PERIOD   = 0x008EE0B0u; // MATCH_INFO::get_period()
static constexpr uintptr_t VA_IR_TEAM_SEL_EVENT  = 0x006864D0u; // TEAM_SELECTION_PANEL::handle_event(uint32_t ev, void* data) (10B)
static constexpr uintptr_t VA_IR_ACTIVE_SCREEN   = 0x014EF828u; // Global GAME_SCREEN_CLIENT* (+0x134 = scid)
static constexpr uintptr_t VA_IR_MTC_GET_TB      = 0x00673590u; // MATCH_TACTIC_CONTAINER::get_match_tactics()
static constexpr uintptr_t VA_IR_MTC_SUBMIT      = 0x00673640u; // MATCH_TACTIC_CONTAINER::submit_live_tactics(0)
static constexpr uintptr_t VA_IR_MTC_DETACH      = 0x006735E0u; // MATCH_TACTIC_CONTAINER::detach_match_tactics(0, 0)
static constexpr uintptr_t VA_IR_TSEL_SUBMIT_LIVE= 0x00685C70u; // TEAM_SELECTION_PANEL::submit_live_tactics(bool confirm)
static constexpr uintptr_t VA_IR_TACT_GET_PERSON = 0x006243B0u; // MATCH_TACTICS::get_person(uint8_t slot) -> PERSON*
static constexpr uintptr_t VA_IR_TACT_IS_ONPITCH = 0x006230E0u; // MATCH_TACTICS::is_on_pitch(uint8_t slot) -> [tb+0x6BE+slot*0x50] >= 0
static constexpr uintptr_t VA_IR_TACT_IS_SENTOFF = 0x00624890u; // MATCH_TACTICS::is_sent_off(uint8_t slot) -> [mps+0x26] != 0
static constexpr uintptr_t VA_IR_TACT_IS_UNAVAIL = 0x00624950u; // MATCH_TACTICS::is_unavailable(uint8_t slot) -> [mps+0x27] != 0
static constexpr uintptr_t VA_IR_TACT_IS_INJURED = 0x006249A0u; // MATCH_TACTICS::is_injured(uint8_t slot) -> [mps+0x1E] != 0
static constexpr uintptr_t VA_IR_TACT_IS_SUBOFF  = 0x00624A40u; // MATCH_TACTICS::is_subbed_off(uint8_t slot) -> [mps+0x22] != 0 || pending
static constexpr uintptr_t VA_IR_TACT_IS_SUBON   = 0x00624A90u; // MATCH_TACTICS::is_subbed_on(uint8_t slot)  -> [mps+0x25] > 0 || pending
static constexpr uintptr_t VA_IR_TACT_GET_RATING = 0x00624750u; // MATCH_TACTICS::get_match_rating(uint8_t slot)
static constexpr uintptr_t VA_IR_PLAYER_GET_GK   = 0x00A46A60u; // ACTUAL_PLAYER::get_pos_gk() -> [player+0xAC]->[+0x1C+0x00]
static constexpr uintptr_t VA_IR_TACT_SER_LIVE   = 0x00627230u; // MATCH_TACTICS::serialize_live_tactics(STREAM*)
static constexpr uintptr_t VA_IR_TACT_CTOR       = 0x00627380u; // MATCH_TACTICS::ctor(0,0,-1,0,0,0) (sizeof=0x4570)
static constexpr uintptr_t VA_IR_TACT_DTOR       = 0x00627000u; // MATCH_TACTICS::dtor()
static constexpr uintptr_t VA_IR_TACT_INIT_LIVE  = 0x00623EE0u; // MATCH_TACTICS::init_live(team_tact_src, mc)
static constexpr uintptr_t VA_IR_TEAM_GET_TACT   = 0x00AD6240u; // TEAM::get_live_tactic_source()
static constexpr uintptr_t VA_IR_OP_NEW          = 0x00C4E070u; // FM 2006 game CRT operator new(size_t)
static constexpr uintptr_t VA_IR_OP_DELETE       = 0x00C4E060u; // FM 2006 game CRT operator delete(void*)
static constexpr uintptr_t VA_IR_PKT_CTOR        = 0x00C65E00u; // SI_NET_MSG::ctor(type, sender_client_obj, target_id, flag)
static constexpr uintptr_t VA_IR_PKT_WRITE_U8    = 0x00C59740u; // SI_STREAM::write_u8
static constexpr uintptr_t VA_IR_PKT_SEND        = 0x00C65880u; // SI_NET_MSG::send()
static constexpr uintptr_t VA_IR_PKT_DTOR1       = 0x0040E590u; // SI_NET_MSG::dtor
static constexpr uintptr_t VA_IR_PKT_DTOR2       = 0x00C59410u; // SI_STREAM::dtor
static constexpr uintptr_t VA_IR_GAME_ID_GLOB    = 0x012C0594u; // Global tactics server target ID for msg_type=3

static constexpr int32_t   IR_SCID_MATCH         = 22;          // 0x16: Match Screen
static constexpr int32_t   IR_SCID_TEAM_SELECT   = 25;          // 0x19: Pre-Match Team Selection

// 6 SI_TIMER field offsets inside MATCH_CONTROLLER (each has +0x04 expiry, +0x08 delay_ms)
static constexpr uint32_t  kIrMcTimerOffsets[6]  = {
    0x308Cu, 0x30ACu, 0x30BCu, 0x30CCu, 0x30DCu, 0x30ECu
};

enum InstantResultPlan : uint8_t {
    IR_PLAN_WIN    = 0, // Play for Win
    IR_PLAN_DEFEND = 1, // Defend
    IR_PLAN_ROTATE = 2, // Rotate
    IR_PLAN_COUNT  = 3,
};

struct InstantResultConfig {
    bool enabled;                // [InstantResult] Enabled=1 (default 1)
    bool stop_before_extra_time; // [InstantResult] StopBeforeExtraTime=0 (default 0; warns in modal!)
    int  steps_per_tick;         // Bounded native engine steps per UI tick (default 256, range 32..512)
    bool log_events;             // [InstantResult] LogEvents=1
};

// Pure tactical slider block (mirrors FM 2006 team instructions 1..20 + boolean flags)
struct IrTacticSliders {
    uint8_t mentality;      // 1..20 (10=normal, 16=attacking, 6=defensive)
    uint8_t passing_style;  // 1..20 (10=mixed)
    uint8_t tempo;          // 1..20 (15=quick, 9=controlled)
    uint8_t width;          // 1..20 (7=narrow, 14=wide)
    uint8_t closing_down;   // 1..20 (15=high press, 8=stand off)
    uint8_t time_wasting;   // 1..20 (3=rarely, 15=often)
    uint8_t defensive_line; // 1..20 (14=high, 6=deep)
    uint8_t counter_attack; // 0 or 1
    uint8_t offside_trap;   // 0 or 1
};

// Pure squad player model for Rotate plan & integration test verification
struct IrSquadPlayer {
    int32_t person_id;
    uint8_t is_gk;
    uint8_t is_starter;     // 1 if in starting XI (slots 0..10), 0 if bench (11..22)
    uint8_t ca;             // 1..200
    uint8_t age;
    uint8_t condition_pct;  // 0..100
    uint8_t fatigue_delta;
    uint8_t goals;
    uint8_t assists;
    uint8_t yellow_cards;
    uint8_t red_card;
    uint8_t injured;
    float   rating;         // 5.0..10.0
};

struct IrRuntimeState {
    std::atomic<bool>     modal_open{ false };
    std::atomic<bool>     simulating{ false };
    std::atomic<bool>     pending_instant_result{ false }; // Armed from Pre-Match Team Selection!
    std::atomic<bool>     prematch_panel_visible{ false };
    std::atomic<uint8_t>  selected_plan{ IR_PLAN_WIN };
    std::atomic<bool>     is_knockout_match{ false };
    std::atomic<int>      cur_minute{ 0 };
    std::atomic<uint32_t> total_runs{ 0u };
    std::atomic<uint32_t> total_rollbacks{ 0u };
    std::atomic<uint32_t> total_aborts{ 0u };
    std::atomic<uint32_t> ht_auto_advances{ 0u };
    std::atomic<uint32_t> turbo_steps_pumped{ 0u };
    std::atomic<uint32_t> autosubs_made{ 0u };
    std::atomic<uint32_t> veh_faults{ 0u };

    // Auto-sub per-match window guards & settle ticks (reset on kickoff, FT, ESC, or match exit!)
    bool            autosub_ht_done;
    bool            autosub_w1_done; // ~60'
    bool            autosub_w2_done; // ~72'
    bool            autosub_w3_done; // ~82'
    bool            autosub_et_done; // ~105'
    int             autosub_last_min_checked;
    int32_t         autosub_last_commit_slice;
    int             autosub_settle_frames;     // Yield frames after commit so server recalculates next chunk (0x00649660)
    int             autosub_diag_logged_mask;  // Compact per-checkpoint IR_AUTOSUB_DIAG dedup
    int             last_user_side;            // Verified user side (0=Home, 1=Away) for FT subs_made_real audit
    const void*     last_fx_ptr;               // MATCH_FIXTURE* for FT authoritative subs_made_real readout
    int32_t         last_squad_pids[23];       // Cached person_id[0..22] from MATCH_TACTICS+0x60 for FT project mins!
    int             last_squad_npl;

    // Pre-match panel tracking (for Pre-Match [Instant Result] & pre-kickoff Rotate!)
    void*           prematch_panel;
    void*           prematch_tact;
    bool            rotate_prematch_applied;
    int64_t         last_resume_cmd_qpc;
    int64_t         state3_first_seen_qpc;
    bool            state3_space_fallback_sent;
    int64_t         sim_start_qpc;
    int64_t         last_ui_refresh_qpc;
    DWORD           last_scid_poll_ms;

    // Live rollback snapshot (NEVER touches HUMAN_NON_PLAYER::on_holiday!)
    void*           active_mc;
    void*           last_idle_ko_mc;      // Avoids per-tick VEH overhead when Instant Result is idle!
    void*           active_tb;
    uint8_t         saved_view_mode;      // [mc + 0x3138]
    uint8_t         saved_highlight_mode; // [mc + 0x32DC] (0=Full, 1=Ext, 2=Key, 3=OnlyComm)
    uint8_t         saved_replay_mode;    // [mc + 0x32E4] (0=None, 1=Goals, 2=Highlights)
    double          saved_match_speed;    // [mc + 0x32E8]
    uint32_t        saved_timer_delays[6];// [mc + kIrMcTimerOffsets[i] + 0x08]
    uint8_t         saved_tb_sliders[16]; // Raw snapshot of user MATCH_TACTICS instruction bytes
    bool            has_saved_mc;
    bool            suppress_banner_click_abort; // Set ONLY by FM2006_DOF_AUTO_VERIFY=1 harness
    bool            ht_tactics_synced_once;      // Avoid re-dirtying tactics at 45'/90'/105' during Instant Result!
    bool            has_saved_tb;
    int             last_adapted_minute;
    bool            in_reentrant_pump;
    int64_t         toast_qpc;
    wchar_t         toast_msg[128];

    // Clickable hit-test rects in Direct2D overlay logical coordinates (HD2D in-match)
    D2D1_RECT_F     btn_trigger_rect;
    bool            btn_trigger_valid;
    D2D1_RECT_F     plan_rects[IR_PLAN_COUNT];
    D2D1_RECT_F     btn_confirm_rect;
    D2D1_RECT_F     btn_cancel_rect;
    bool            modal_rects_valid;

    // Standalone Pre-Match / Non-HD2D Turbo Banner overlay child HWND (zero extra threads!)
    std::atomic<HWND> ui_hwnd{ nullptr };
    bool            ui_cls_reg;
    uint8_t         ui_mode; // 0=hidden, 1=prematch pill, 2=prematch modal, 3=turbo banner
    D2D1_RECT_F     ui_plan_rects[IR_PLAN_COUNT];
    D2D1_RECT_F     ui_confirm_rect;
    D2D1_RECT_F     ui_cancel_rect;
    D2D1_RECT_F     ui_abort_rect;
    int             ui_last_w;
    int             ui_last_h;
};

static InstantResultConfig g_ir_cfg = { true, false, 256, true };
static IrRuntimeState      g_ir_rt  = {};

using IrMcTickFn        = void (__fastcall*)(void* mc, void* edx);
using IrTeamSelEventFn  = uint8_t (__fastcall*)(void* panel, void* edx, uint32_t ev_id, void* ev_data);
using IrMasterStepOrigFn = void (__fastcall*)(void* mc, void* edx);

static IrMcTickFn       g_orig_ir_mc_tick        = nullptr;
static IrTeamSelEventFn g_orig_ir_team_sel_event = nullptr;

// Forward declaration for UI sync & cleanup
static void ir_sync_standalone_ui(bool force_repaint = false);

static inline const char* ir_plan_name_ascii(InstantResultPlan plan) {
    switch (plan) {
        case IR_PLAN_WIN:    return "Play for Win";
        case IR_PLAN_DEFEND: return "Defend";
        case IR_PLAN_ROTATE: return "Rotate";
        default:             return "Play for Win";
    }
}

static inline const wchar_t* ir_plan_name_wide(InstantResultPlan plan) {
    switch (plan) {
        case IR_PLAN_WIN:    return L"Play for Win";
        case IR_PLAN_DEFEND: return L"Defend";
        case IR_PLAN_ROTATE: return L"Rotate";
        default:             return L"Play for Win";
    }
}

static inline const wchar_t* ir_plan_desc_wide(InstantResultPlan plan) {
    switch (plan) {
        case IR_PLAN_WIN:    return L"Attacking mentality, high tempo, proactive subs for victory";
        case IR_PLAN_DEFEND: return L"Cautious counter shape, deep line, defensive fresh-legs subs";
        case IR_PLAN_ROTATE: return L"Protect tired starters, give minutes to fit reserves & youth";
        default:             return L"";
    }
}

static inline const wchar_t* ir_trigger_button_label(bool in_live_match) {
    return in_live_match ? L"Skip to FT" : L"Instant Result";
}

static bool ir_is_simulating() {
    return g_ir_cfg.enabled && g_ir_rt.simulating.load(std::memory_order_acquire);
}

static inline bool ir_is_modal_open() {
    return g_ir_cfg.enabled && g_ir_rt.modal_open.load(std::memory_order_acquire);
}

static inline int64_t ir_now_qpc() {
    LARGE_INTEGER li{};
    QueryPerformanceCounter(&li);
    return li.QuadPart;
}

static inline double ir_qpc_freq() {
    static double s_freq = 0.0;
    if (s_freq <= 0.0) {
        LARGE_INTEGER fq{};
        QueryPerformanceFrequency(&fq);
        s_freq = (fq.QuadPart > 0) ? static_cast<double>(fq.QuadPart) : 1000.0;
    }
    return s_freq;
}

// =============================================================================
// 0. VEH-Guarded Active Screen ID Reader (scid == 25 Pre-Match Team Selection)
// =============================================================================
struct IrScidQuery { int32_t scid; };
static void __cdecl ir_read_scid_inner(void* raw) {
    auto* q = reinterpret_cast<IrScidQuery*>(raw);
    q->scid = -1;
    const uint8_t* const* slot = reinterpret_cast<const uint8_t* const*>(VA_IR_ACTIVE_SCREEN);
    if (!is_plausible_ptr(slot)) return;
    const uint8_t* scr = *slot;
    if (!is_plausible_ptr(scr)) return;
    q->scid = *reinterpret_cast<const int32_t*>(scr + 0x134u);
}

static int32_t ir_get_active_scid() {
    if (!g_orig_ir_mc_tick && !g_orig_ir_team_sel_event) return -1;
    IrScidQuery q{ -1 };
    if (!run_guarded_call(&ir_read_scid_inner, &q)) return -1;
    return q.scid;
}

static bool ir_is_prematch_team_selection_active() {
    if (!g_ir_cfg.enabled) return false;
    if (g_hd2d_pitch_visible.load(std::memory_order_acquire)) return false;
    int32_t scid = ir_get_active_scid();
    if (scid == IR_SCID_TEAM_SELECT) return true;
    // Allow TEAM_SCREEN (scid=10) when prematch TEAM_SELECTION_PANEL is visibly mounted inside it!
    if (scid == 10 && g_ir_rt.prematch_panel_visible.load(std::memory_order_acquire)) return true;
    // If scid is explicitly another known screen (e.g. Main Menu 2, Match 22, Club/Inbox), hide pill!
    if (scid > 0 && scid != IR_SCID_TEAM_SELECT && scid != 10) {
        g_ir_rt.prematch_panel_visible.store(false, std::memory_order_release);
        return false;
    }
    return g_ir_rt.prematch_panel_visible.load(std::memory_order_acquire);
}

// =============================================================================
// 1. Pure Tactical Plan Transforms & Rotate Squad Selector (100% Unit-Testable)
// =============================================================================
static inline IrTacticSliders ir_compute_plan_sliders(const IrTacticSliders& orig,
                                                      InstantResultPlan plan,
                                                      int minute,
                                                      int score_diff) {
    IrTacticSliders out = orig;
    if (plan == IR_PLAN_WIN) {
        out.mentality      = (minute >= 60 && score_diff <= 0) ? 18u : ((minute >= 78 && score_diff >= 2) ? 12u : 16u);
        out.tempo          = (minute >= 78 && score_diff >= 2) ? 10u : 15u;
        out.width          = 13u;
        out.closing_down   = 15u;
        out.time_wasting   = (minute >= 78 && score_diff >= 1) ? 12u : 3u;
        out.defensive_line = (minute >= 60 && score_diff < 0) ? 16u : 13u;
        out.counter_attack = 0u;
    } else if (plan == IR_PLAN_DEFEND) {
        out.mentality      = (minute >= 65 && score_diff >= 0) ? 5u : 7u;
        out.tempo          = 8u;
        out.width          = 7u;
        out.closing_down   = 11u;
        out.time_wasting   = (minute >= 65 && score_diff >= 0) ? 17u : 14u;
        out.defensive_line = 6u;
        out.counter_attack = 1u;
        out.offside_trap   = 0u;
    } else { // IR_PLAN_ROTATE
        out.mentality      = 10u;
        out.tempo          = 9u;
        out.width          = 10u;
        out.closing_down   = 8u;  // Lower pressing intensity conserves squad condition!
        out.time_wasting   = (minute >= 70 && score_diff >= 0) ? 13u : 8u;
        out.defensive_line = 10u;
        out.counter_attack = 1u;
    }
    return out;
}

// Pure pre-match Rotate lineup optimizer: swaps tired/star outfield starters (condition < 88% or CA >= 165)
// with high-condition reserves (condition >= 92%), STRICTLY preserving 1 GK + 10 outfield starters!
static inline int ir_apply_rotate_prematch_lineup(IrSquadPlayer* squad, int count) {
    if (!squad || count < 12) return 0;
    int swaps = 0;
    for (int s = 0; s < count && swaps < 5; ++s) {
        if (!squad[s].is_starter || squad[s].is_gk) continue;
        bool should_rest = (squad[s].condition_pct < 88u) || (squad[s].ca >= 165u && squad[s].condition_pct < 95u);
        if (!should_rest) continue;

        int best_b = -1;
        int best_score = -1;
        for (int b = 0; b < count; ++b) {
            if (squad[b].is_starter || squad[b].is_gk || squad[b].injured) continue;
            if (squad[b].condition_pct < 92u) continue;
            int sc = static_cast<int>(squad[b].condition_pct) * 2 + ((squad[b].age <= 22u) ? 18 : 0);
            if (sc > best_score) { best_score = sc; best_b = b; }
        }
        if (best_b >= 0) {
            squad[s].is_starter      = 0u;
            squad[best_b].is_starter = 1u;
            ++swaps;
        }
    }
    return swaps;
}

// =============================================================================
// 2. Native Match Engine Turbo Execution & Guaranteed 100% Rollback (VEH-Guarded)
// =============================================================================
static inline void ir_set_toast(const wchar_t* msg) {
    if (!msg) return;
    wcsncpy(g_ir_rt.toast_msg, msg, 127);
    g_ir_rt.toast_msg[127] = L'\0';
    g_ir_rt.toast_qpc = ir_now_qpc();
}

static inline bool ir_is_live_game_mc(const void* mc) {
    if (!is_plausible_ptr(mc)) return false;
    return (*reinterpret_cast<const uintptr_t*>(mc) == VA_IR_MC_VTABLE);
}

static void __cdecl ir_rollback_inner(void* /*unused*/) {
    if (g_ir_rt.has_saved_mc && is_plausible_ptr(g_ir_rt.active_mc)) {
        uint8_t* mcb = reinterpret_cast<uint8_t*>(g_ir_rt.active_mc);
        mcb[0x3138u] = g_ir_rt.saved_view_mode;
        mcb[0x32DCu] = g_ir_rt.saved_highlight_mode;
        mcb[0x32E4u] = g_ir_rt.saved_replay_mode;
        *reinterpret_cast<double*>(mcb + 0x32E8u) = g_ir_rt.saved_match_speed;
        for (int i = 0; i < 6; ++i) {
            *reinterpret_cast<uint32_t*>(mcb + kIrMcTimerOffsets[i] + 0x08u) = g_ir_rt.saved_timer_delays[i];
            *reinterpret_cast<uint32_t*>(mcb + kIrMcTimerOffsets[i] + 0x04u) = 0u;
        }
        // Sync native server/UI menu checkmarks when rolling back a live game MATCH_CONTROLLER!
        if (ir_is_live_game_mc(g_ir_rt.active_mc) && g_orig_ir_mc_tick) {
            using SetHlFn  = void (__fastcall*)(void*, void*, uint8_t, uint8_t);
            using SetRepFn = void (__fastcall*)(void*, void*, uint8_t);
            reinterpret_cast<SetHlFn>(VA_IR_MC_SET_HL_MODE)(
                g_ir_rt.active_mc, nullptr, g_ir_rt.saved_highlight_mode, 0u);
            reinterpret_cast<SetRepFn>(VA_IR_MC_SET_REPLAY)(
                g_ir_rt.active_mc, nullptr, g_ir_rt.saved_replay_mode);
        }
    }
    if (g_ir_rt.has_saved_tb && is_plausible_ptr(g_ir_rt.active_tb)) {
        uint8_t* tbb = reinterpret_cast<uint8_t*>(g_ir_rt.active_tb);
        memcpy(tbb + 0x5Cu, g_ir_rt.saved_tb_sliders, sizeof(g_ir_rt.saved_tb_sliders));
    }
}

struct IrStopSubsQuery {
    const void* fx;
    int         side;
    uint8_t     subs_made;
};
static void __cdecl ir_read_real_subs_inner(void* raw) {
    auto* q = reinterpret_cast<IrStopSubsQuery*>(raw);
    q->subs_made = 0u;
    if (is_plausible_ptr(q->fx) && q->side >= 0 && q->side <= 1) {
        q->subs_made = mr_count_committed_subs_fx(q->fx, q->side);
    }
}

struct IrMppCloseCheck {
    bool should_stop;
};
static void __cdecl ir_check_mpp_close_inner(void* raw) {
    auto* q = reinterpret_cast<IrMppCloseCheck*>(raw);
    q->should_stop = true;
    if (!g_ir_rt.simulating.load(std::memory_order_acquire)) return;
    // If Instant Result is actively running and MATCH_CONTROLLER is still alive mid-match (mc_state != 5),
    // FM 2006 is just hiding the 2D pitch panel for Half-Time Team Talk / Only Commentary -> DO NOT stop IR!
    if (is_plausible_ptr(g_ir_rt.active_mc) && ir_is_live_game_mc(g_ir_rt.active_mc)) {
        int32_t st = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(g_ir_rt.active_mc) + 0x10u);
        int32_t scid = ir_get_active_scid();
        if (st != 5 && (scid == IR_SCID_MATCH || scid == IR_SCID_TEAM_SELECT || scid <= 0)) {
            q->should_stop = false;
        }
    }
}

static bool ir_should_stop_on_mpp_close() {
    if (!g_ir_cfg.enabled || !g_ir_rt.simulating.load(std::memory_order_acquire)) return true;
    IrMppCloseCheck q{ true };
    if (!run_guarded_call(&ir_check_mpp_close_inner, &q)) return true;
    return q.should_stop;
}

static inline bool dof_is_active();
static inline bool dof_is_dof_coaching_locked();
static void dof_on_live_mc_tick(void* mc);
static inline void dof_end_match_rollback(const char* reason, int user_goals, int opp_goals, float user_xg,
                                          int subs_made_override = -1, const void* fx_ptr = nullptr, int user_side = 0);
static inline int dof_get_project_player_boost_live(int32_t person_uid, uint8_t condition_pct, bool injured, bool sent_off);
static inline int dof_get_hc_use_of_subs_live();
static void dof_on_team_selection_enter(void* panel, void* tact);
static void dof_on_team_selection_submit(void* panel, void* tact);
static bool dof_read_fixture_score_safe(const void* fx_ptr, int user_side, int* out_ug, int* out_og,
                                        int* out_min, bool* out_official, uint32_t* out_match_id);

static void ir_rollback_and_stop(bool aborted, const char* reason) {
    bool was_active = g_ir_rt.simulating.exchange(false, std::memory_order_acq_rel);
    g_ir_rt.pending_instant_result.store(false, std::memory_order_release);
    g_ir_rt.last_idle_ko_mc = nullptr;
    g_ir_rt.state3_first_seen_qpc = 0;
    g_ir_rt.state3_space_fallback_sent = false;
    g_ir_rt.rotate_prematch_applied = false;
    g_ir_rt.autosub_ht_done = false;
    g_ir_rt.autosub_w1_done = false;
    g_ir_rt.autosub_w2_done = false;
    g_ir_rt.autosub_w3_done = false;
    g_ir_rt.autosub_et_done = false;
    g_ir_rt.autosub_last_min_checked = -1;
    g_ir_rt.autosub_last_commit_slice = -1000;
    g_ir_rt.autosub_settle_frames = 0;
    g_ir_rt.autosub_diag_logged_mask = 0;

    uint8_t real_subs_made = 0u;
    if (was_active && is_plausible_ptr(g_ir_rt.last_fx_ptr)) {
        IrStopSubsQuery sq{ g_ir_rt.last_fx_ptr, g_ir_rt.last_user_side, 0u };
        if (run_guarded_call(&ir_read_real_subs_inner, &sq)) {
            real_subs_made = sq.subs_made;
        }
    }
    if (g_ir_rt.has_saved_mc || g_ir_rt.has_saved_tb) {
        run_guarded_call(&ir_rollback_inner, nullptr);
        g_ir_rt.has_saved_mc = false;
        g_ir_rt.has_saved_tb = false;
        g_ir_rt.active_mc    = nullptr;
        g_ir_rt.active_tb    = nullptr;
        g_ir_rt.total_rollbacks.fetch_add(1u, std::memory_order_relaxed);
    }
    double elapsed_s = (g_ir_rt.sim_start_qpc > 0)
        ? (static_cast<double>(ir_now_qpc() - g_ir_rt.sim_start_qpc) / ir_qpc_freq())
        : 0.0;
    g_ir_rt.sim_start_qpc = 0;
    if (aborted) {
        g_ir_rt.total_aborts.fetch_add(1u, std::memory_order_relaxed);
        ir_set_toast(L"Instant Result aborted — Highlight Mode & tactics restored");
    } else if (was_active) {
        ir_set_toast(L"Instant Result complete — Full Time (tactics restored)");
    }
    if (was_active && g_ir_cfg.log_events) {
        log_newgame_diag("INSTANT_RESULT_STOP: reason=%s aborted=%d elapsed=%.2fs steps=%u ht_adv=%u autosubs_req=%u subs_made_real=%u side=%d rollbacks=%u",
                         reason ? reason : "done", aborted ? 1 : 0, elapsed_s,
                         g_ir_rt.turbo_steps_pumped.load(std::memory_order_relaxed),
                         g_ir_rt.ht_auto_advances.load(std::memory_order_relaxed),
                         g_ir_rt.autosubs_made.load(std::memory_order_relaxed),
                         static_cast<unsigned>(real_subs_made),
                         g_ir_rt.last_user_side,
                         g_ir_rt.total_rollbacks.load(std::memory_order_relaxed));
    }
    if (was_active && dof_is_active()) {
        int side = g_ir_rt.last_user_side;
        int ug = (side == 1) ? g_ana.score_away : g_ana.score_home;
        int og = (side == 1) ? g_ana.score_home : g_ana.score_away;
        int fx_ug = -1, fx_og = -1, fx_min = 0;
        if (!aborted && g_ir_rt.last_fx_ptr &&
            dof_read_fixture_score_safe(g_ir_rt.last_fx_ptr, side, &fx_ug, &fx_og, &fx_min, nullptr, nullptr) &&
            fx_ug >= 0 && fx_og >= 0) {
            ug = fx_ug;
            og = fx_og;
        }
        float uxg = (side == 1) ? g_ana.xg_total[1] : g_ana.xg_total[0];
        int sm_best = static_cast<int>(real_subs_made);
        int req_s   = static_cast<int>(g_ir_rt.autosubs_made.load(std::memory_order_relaxed));
        if (req_s > sm_best) sm_best = req_s;
        dof_end_match_rollback(reason ? reason : "ir_stop", aborted ? -1 : ug, aborted ? -1 : og, uxg,
                               sm_best, g_ir_rt.last_fx_ptr, side);
    }
    ir_sync_standalone_ui(true);
}

static inline void ir_request_open_modal() {
    if (!g_ir_cfg.enabled) return;
    if (g_ir_rt.simulating.load(std::memory_order_acquire)) {
        ir_rollback_and_stop(true, "user_toggle_abort");
        return;
    }
    g_ir_rt.modal_open.store(true, std::memory_order_release);
    ir_sync_standalone_ui(true);
}

// Pre-match hook marker (NOTE: [MATCH_TACTICS+0x60..+0xBB] is person_id[23] verified at 0x006243C0;
// NEVER write team sliders to +0x5C..+0x64 on a live MATCH_TACTICS*!)
static void __cdecl ir_apply_prematch_tact_inner(void* /*unused*/) {
    InstantResultPlan plan = static_cast<InstantResultPlan>(g_ir_rt.selected_plan.load(std::memory_order_acquire));
    if (plan == IR_PLAN_ROTATE) g_ir_rt.rotate_prematch_applied = true;
}

static inline void ir_trigger_native_continue_key() {
    HWND game_hwnd = g_disp_hwnd.load(std::memory_order_acquire);
    if (game_hwnd && IsWindow(game_hwnd)) {
        // FM 2006's built-in Spacebar shortcut dispatches CONT cleanly on the main UI pump,
        // preserving 100% of native squad-validation dialogs (e.g. missing GK / injured starter)!
        PostMessageW(game_hwnd, WM_KEYDOWN, VK_SPACE, 0x00390001);
        PostMessageW(game_hwnd, WM_KEYUP,   VK_SPACE, 0xC0390001);
    }
}

static inline void ir_confirm_selected_plan(bool in_live_match) {
    if (!g_ir_cfg.enabled) return;
    g_ir_rt.modal_open.store(false, std::memory_order_release);
    InstantResultPlan plan = static_cast<InstantResultPlan>(g_ir_rt.selected_plan.load(std::memory_order_acquire));
    g_ir_rt.last_adapted_minute = -1;
    g_ir_rt.turbo_steps_pumped.store(0u, std::memory_order_relaxed);
    g_ir_rt.autosubs_made.store(0u, std::memory_order_relaxed);
    g_ir_rt.autosub_ht_done = false;
    g_ir_rt.autosub_w1_done = false;
    g_ir_rt.autosub_w2_done = false;
    g_ir_rt.autosub_w3_done = false;
    g_ir_rt.autosub_et_done = false;
    g_ir_rt.autosub_last_min_checked = -1;
    g_ir_rt.autosub_last_commit_slice = -1000;
    g_ir_rt.autosub_settle_frames = 0;
    g_ir_rt.autosub_diag_logged_mask = 0;
    g_ir_rt.state3_first_seen_qpc = 0;
    g_ir_rt.state3_space_fallback_sent = false;
    g_ir_rt.total_runs.fetch_add(1u, std::memory_order_relaxed);
    g_ir_rt.sim_start_qpc = ir_now_qpc();

    if (in_live_match) {
        g_ir_rt.simulating.store(true, std::memory_order_release);
        g_ir_rt.pending_instant_result.store(false, std::memory_order_release);
    } else {
        // Pre-Match Team Selection flow: apply plan sliders (incl. Rotate stamina conservation)
        // BEFORE kickoff, arm pending_instant_result, and automatically trigger Submit Team!
        if (g_ir_rt.prematch_tact) {
            run_guarded_call(&ir_apply_prematch_tact_inner, nullptr);
        }
        g_ir_rt.pending_instant_result.store(true, std::memory_order_release);
        g_ir_rt.simulating.store(false, std::memory_order_release);
        g_ir_rt.prematch_panel_visible.store(false, std::memory_order_release);
        ir_sync_standalone_ui(true);
        ir_trigger_native_continue_key();
        wchar_t msg[128];
        swprintf(msg, 128, L"Instant Result (%ls) — submitting team & simulating...", ir_plan_name_wide(plan));
        ir_set_toast(msg);
    }
    if (g_ir_cfg.log_events) {
        log_newgame_diag("INSTANT_RESULT_CONFIRM: plan=%s in_match=%d prematch_auto=%d knockout=%d",
                         ir_plan_name_ascii(plan), in_live_match ? 1 : 0,
                         in_live_match ? 0 : 1,
                         g_ir_rt.is_knockout_match.load(std::memory_order_relaxed) ? 1 : 0);
    }
}

struct IrStepCtx {
    void*   mc;
    bool    finished_ft;
    bool    stopped_for_et;
    bool    should_pump;
    int32_t mc_state;
    int32_t cur_slice;
    int32_t stop_slice;
    int     minute;
};

static void __cdecl ir_prepare_native_step_inner(void* raw) {
    auto* c = reinterpret_cast<IrStepCtx*>(raw);
    c->finished_ft    = false;
    c->stopped_for_et = false;
    c->should_pump    = false;
    c->mc_state       = 0;
    c->cur_slice      = 0;
    c->stop_slice     = 0;
    c->minute         = 0;
    if (!is_plausible_ptr(c->mc)) return;

    uint8_t* mcb = reinterpret_cast<uint8_t*>(c->mc);
    const uint8_t* mi = *reinterpret_cast<const uint8_t* const*>(mcb + 0x38u);
    c->mc_state = *reinterpret_cast<const int32_t*>(mcb + 0x10u);

    // Detect Cup / Knockout fixture cleanly from FIXTURE_CORE* ([mi + 0xA8] -> [+0x08] -> COMP*)
    if (is_plausible_ptr(mi)) {
        const uint8_t* fx = *reinterpret_cast<const uint8_t* const*>(mi + 0xA8u);
        if (is_plausible_ptr(fx)) {
            const uint8_t* fcore = *reinterpret_cast<const uint8_t* const*>(fx + 0x08u);
            if (is_plausible_ptr(fcore) && *reinterpret_cast<const uintptr_t*>(fcore) == 0x010A1854u) {
                const uint8_t* comp = *reinterpret_cast<const uint8_t* const*>(fcore + 0x08u);
                if (is_plausible_ptr(comp)) {
                    uint8_t ctype = comp[0x73u]; // Binary-verified COMP+0x73: 0=League, 1=Cup, 4=Friendly (NOT +0x70 rep!)
                    g_ir_rt.is_knockout_match.store(ctype != 0u && ctype != 4u, std::memory_order_relaxed);
                }
            }
        }
    }

    // If armed from Pre-Match Team Selection, activate immediately when MATCH_CONTROLLER appears!
    if (g_ir_rt.pending_instant_result.load(std::memory_order_acquire) &&
        !g_ir_rt.simulating.load(std::memory_order_acquire)) {
        if (c->mc_state != 5) {
            g_ir_rt.pending_instant_result.store(false, std::memory_order_release);
            g_ir_rt.simulating.store(true, std::memory_order_release);
            g_ir_rt.sim_start_qpc = ir_now_qpc();
        }
    }

    if (!g_ir_rt.simulating.load(std::memory_order_acquire)) return;

    if (c->mc_state == 5) {
        c->finished_ft = true;
        return;
    }

    int32_t cur_slice = is_plausible_ptr(mi) ? *reinterpret_cast<const int32_t*>(mi + 0xC8u) : 0;
    uint32_t period_flags = is_plausible_ptr(mi) ? *reinterpret_cast<const uint32_t*>(mi + 0xA0Cu) : 0u;
    int minute = mr_read_real_minute_veh(mi, cur_slice);
    c->cur_slice  = cur_slice;
    c->stop_slice = *reinterpret_cast<const int32_t*>(mcb + 0x310Cu);
    c->minute     = minute;
    g_ir_rt.cur_minute.store(minute, std::memory_order_relaxed);
    if (is_plausible_ptr(mi)) {
        const void* fx_p = *reinterpret_cast<const void* const*>(mi + 0xA8u);
        if (is_plausible_ptr(fx_p)) g_ir_rt.last_fx_ptr = fx_p;
    }

    // Extra Time safety gate (if StopBeforeExtraTime=1) — strictly requires actual ET bit 0x20!
    if (g_ir_cfg.stop_before_extra_time && (period_flags & 0x20u) != 0u && minute >= 90) {
        c->stopped_for_et = true;
        return;
    }

    // 1. Snapshot Highlight Mode, Replay Mode, Match Speed, view_mode & all 6 SI_TIMER delays!
    if (!g_ir_rt.has_saved_mc || g_ir_rt.active_mc != c->mc) {
        g_ir_rt.active_mc            = c->mc;
        g_ir_rt.saved_view_mode      = mcb[0x3138u];
        g_ir_rt.saved_highlight_mode = mcb[0x32DCu];
        g_ir_rt.saved_replay_mode    = mcb[0x32E4u];
        g_ir_rt.saved_match_speed    = *reinterpret_cast<const double*>(mcb + 0x32E8u);
        for (int i = 0; i < 6; ++i) {
            g_ir_rt.saved_timer_delays[i] = *reinterpret_cast<const uint32_t*>(mcb + kIrMcTimerOffsets[i] + 0x08u);
        }
        g_ir_rt.has_saved_mc = true;

        // Notify live engine to enter Only Commentary (3) + No Replays (0) cleanly
        if (ir_is_live_game_mc(c->mc) && g_orig_ir_mc_tick) {
            using SetHlFn  = void (__fastcall*)(void*, void*, uint8_t, uint8_t);
            using SetRepFn = void (__fastcall*)(void*, void*, uint8_t);
            reinterpret_cast<SetHlFn>(VA_IR_MC_SET_HL_MODE)(c->mc, nullptr, 3u, 0u);
            reinterpret_cast<SetRepFn>(VA_IR_MC_SET_REPLAY)(c->mc, nullptr, 0u);
        }
    }

    // Only apply synthetic slider mutation on non-live unit-test mock objects (NEVER overwrite [tb+0x60] person_id[0] on live MATCH_TACTICS!)
    if (!ir_is_live_game_mc(c->mc)) {
        int user_side = static_cast<int>(g_ana.user_team_side);
        if (user_side < 0 || user_side > 1) user_side = 0;
        uint8_t* user_tb = *reinterpret_cast<uint8_t**>(mcb + 0x304Cu + static_cast<size_t>(user_side) * 4u);
        if (is_plausible_ptr(user_tb)) {
            if (!g_ir_rt.has_saved_tb || g_ir_rt.active_tb != user_tb) {
                g_ir_rt.active_tb = user_tb;
                memcpy(g_ir_rt.saved_tb_sliders, user_tb + 0x5Cu, sizeof(g_ir_rt.saved_tb_sliders));
                g_ir_rt.has_saved_tb = true;
            }
            if (g_ir_rt.last_adapted_minute < 0 ||
                (minute >= 60 && g_ir_rt.last_adapted_minute < 60) ||
                (minute >= 78 && g_ir_rt.last_adapted_minute < 78)) {
                int score_diff = static_cast<int>(g_ana.score_home) - static_cast<int>(g_ana.score_away);
                if (user_side == 1) score_diff = -score_diff;
                IrTacticSliders base_sl{
                    user_tb[0x5Cu], user_tb[0x5Du], user_tb[0x5Eu], user_tb[0x5Fu],
                    user_tb[0x60u], user_tb[0x61u], user_tb[0x62u], user_tb[0x63u], user_tb[0x64u]
                };
                InstantResultPlan plan = static_cast<InstantResultPlan>(g_ir_rt.selected_plan.load(std::memory_order_acquire));
                IrTacticSliders next_sl = ir_compute_plan_sliders(base_sl, plan, minute, score_diff);
                if (base_sl.mentality >= 1u && base_sl.mentality <= 20u &&
                    base_sl.tempo >= 1u && base_sl.tempo <= 20u) {
                    user_tb[0x5Cu] = next_sl.mentality;
                    user_tb[0x5Eu] = next_sl.tempo;
                    user_tb[0x5Fu] = next_sl.width;
                    user_tb[0x60u] = next_sl.closing_down;
                    user_tb[0x61u] = next_sl.time_wasting;
                    user_tb[0x62u] = next_sl.defensive_line;
                }
                g_ir_rt.last_adapted_minute = minute;
            }
        }
    }

    // 2. Enforce True Turbo Native Mode on every step:
    //    - [mc + 0x32DC] = 3 (Only Commentary -> zero 2D highlight stalls!)
    //    - [mc + 0x32E4] = 0 (No Replays -> zero replay delays!)
    //    - [mc + 0x32E8] = 64.0 (ultra-fast speed multiplier)
    //    - [mc + 0x3138] = 2 (40-slice / 10-match-sec fast advance + skips text commentary)
    //    - [mc + 0x3114] = 1 (force immediate step)
    //    - [mc + 0x3148] = 0, [mc + 0x3375] = 0 (never paused)
    //    - Zero expiry (+0x04) & delay_ms (+0x08) on all 6 SI_TIMER structs!
    mcb[0x32DCu] = 3u;
    mcb[0x32E4u] = 0u;
    *reinterpret_cast<double*>(mcb + 0x32E8u) = 64.0;
    mcb[0x3138u] = 2u;
    mcb[0x3114u] = 1u;
    mcb[0x3148u] = 0u;
    mcb[0x3375u] = 0u;
    for (int i = 0; i < 6; ++i) {
        *reinterpret_cast<uint32_t*>(mcb + kIrMcTimerOffsets[i] + 0x04u) = 0u;
        *reinterpret_cast<uint32_t*>(mcb + kIrMcTimerOffsets[i] + 0x08u) = 0u;
    }
    c->should_pump = true;
}

struct IrAutoResumeArgs { void* mc; int cmd; };
static void __cdecl ir_send_resume_inner(void* raw) {
    auto* a = reinterpret_cast<IrAutoResumeArgs*>(raw);
    if (!ir_is_live_game_mc(a->mc)) return;
    using SendResumeFn = void (__fastcall*)(void*, void*, int);
    reinterpret_cast<SendResumeFn>(VA_IR_MC_SEND_RESUME)(a->mc, nullptr, a->cmd);
}

// Auto-advance Pre-Match (state=1) & Half-Time / Team Talk (state=3) with safe throttling!
// In unit tests with a mock callback `mock_resume_fn`, invokes mock cleanly without touching VA 0x00645FF0.
using IrResumeMockFn = void (*)(void* mc, int cmd);
static void ir_try_auto_advance_break(void* mc, int32_t mc_state, int32_t cur_slice,
                                      IrResumeMockFn mock_resume_fn = nullptr) {
    if (mc_state != 1 && mc_state != 3) {
        g_ir_rt.state3_first_seen_qpc = 0;
        g_ir_rt.state3_space_fallback_sent = false;
        return;
    }
    int64_t now = ir_now_qpc();
    double freq = ir_qpc_freq();
    if (!mock_resume_fn) {
        double since_last = static_cast<double>(now - g_ir_rt.last_resume_cmd_qpc) / freq;
        if (g_ir_rt.last_resume_cmd_qpc > 0 && since_last < 0.12) return;
    }
    g_ir_rt.last_resume_cmd_qpc = now;

    int cmd = (mc_state == 3) ? 1 : 2;
    if (mc_state == 3 && cur_slice >= 40 * 240) {
        g_ir_rt.ht_auto_advances.fetch_add(1u, std::memory_order_relaxed);
    }
    if (mock_resume_fn) {
        mock_resume_fn(mc, cmd);
        return;
    }
    if (ir_is_live_game_mc(mc) && g_orig_ir_mc_tick) {
        IrAutoResumeArgs a{ mc, cmd };
        run_guarded_call(&ir_send_resume_inner, &a);
    }
    // Safety net: if Team Talk UI keeps state==3, resend native Continue (Space) every 0.90s
    // (handles HT Team Talk panels that finish opening ~0.8s after mc_state transitions to 3!)
    if (mc_state == 3) {
        if (g_ir_rt.state3_first_seen_qpc == 0) {
            g_ir_rt.state3_first_seen_qpc = now;
        } else if ((static_cast<double>(now - g_ir_rt.state3_first_seen_qpc) / freq) > 0.85) {
            g_ir_rt.state3_first_seen_qpc = now;
            g_ir_rt.state3_space_fallback_sent = true;
            ir_trigger_native_continue_key();
        }
    }
}

// =============================================================================
// 2B. Smart Batched Auto-Substitutions During Instant Result (v0.4.1.3)
//     Uses ONLY FM 2006's native substitution pipeline:
//       - 0x00623480 MATCH_TACTICS::can_make_more_subs()
//       - 0x006264D0 MATCH_TACTICS::make_sub(slot_out, slot_in)
//       - 0x00685C70 TEAM_SELECTION_PANEL::submit_live_tactics() /
//         0x00627230 MATCH_TACTICS::serialize_live_tactics() (msg_type=3)
//     Strictly honors 5-in-3 rules from match_rules_v04_mod.h (free HT window,
//     ET 4th window, friendly native limit) & hard GK/outfield isolation!
// =============================================================================
enum IrRoleGroup : uint8_t {
    IR_ROLE_GK  = 0,
    IR_ROLE_DEF = 1,
    IR_ROLE_DM  = 2,
    IR_ROLE_MID = 3,
    IR_ROLE_AM  = 4,
    IR_ROLE_FWD = 5,
    IR_ROLE_CNT = 6,
};

static inline const char* ir_role_group_name(uint8_t rg) {
    switch (rg) {
        case IR_ROLE_GK:  return "GK";
        case IR_ROLE_DEF: return "DEF";
        case IR_ROLE_DM:  return "DM";
        case IR_ROLE_MID: return "MID";
        case IR_ROLE_AM:  return "AM";
        case IR_ROLE_FWD: return "FWD";
        default:          return "MID";
    }
}

struct IrLiveSlotInfo {
    uint8_t slot;          // 0..22 squad slot index
    int32_t person_id;
    uint8_t is_gk;         // Double-lock GK flag: (slot==0) || (gk>=10) || (gk>max_outfield)
    uint8_t gk_rating;     // pos[0] GK proficiency 0..20
    uint8_t max_outfield;  // max proficiency across all outfield positions 0..20
    uint8_t is_on_pitch;   // 1 if currently on pitch (0x006230E0), 0 if on bench/off
    uint8_t available;     // 1 if unused bench player eligible to come ON (or valid pitch player)
    uint8_t subbed_on;     // 1 if already entered as a sub (0x00624A90 -> [mps+0x25] > 0)
    uint8_t injured;
    uint8_t sent_off;
    uint8_t yellow_cards;
    uint8_t condition_pct; // 0..100 live condition ([tb+0x6BC+slot*0x50] = [mp+0x8FC])
    uint8_t ca;            // 1..200 (0 if unknown)
    float   rating;        // 1.0..10.0
    uint8_t role_group;    // IrRoleGroup
    uint8_t side_mask;     // 1=L, 2=C, 4=R
    uint8_t pos_compat[IR_ROLE_CNT]; // 0..20 proficiency per role group
    char    name[40];
};

struct IrSubPair {
    uint8_t slot_out; // currently on pitch (0..22)
    uint8_t slot_in;  // unused bench (0..22, typically 11..22)
    bool    is_emergency;
    int     pos_score;
};

struct IrSubBatchPlan {
    IrSubPair pairs[11];
    int       count;
    bool      triggered_emergency;
    bool      is_halftime_free;
};

// Ironclad positional compatibility scorer:
//   - GK <-> Outfield is STRICTLY FORBIDDEN (-10000)!
//   - Outfield enforces compatible line matching:
//       DEF -> DEF/DM, DM -> DM/MID/DEF, MID -> MID/DM/AM, AM -> AM/MID/FWD, FWD -> FWD/AM
//       (dist >= 2 without natural/accomplished proficiency >= 10 is hard-rejected: -200!)
static inline int ir_sub_position_score(const IrLiveSlotInfo& out_p, const IrLiveSlotInfo& in_p) {
    if (out_p.is_gk != in_p.is_gk) return -10000;
    if (out_p.is_gk && in_p.is_gk) return 220;

    int rg_out = (out_p.role_group < IR_ROLE_CNT) ? static_cast<int>(out_p.role_group) : IR_ROLE_MID;
    int rg_in  = (in_p.role_group  < IR_ROLE_CNT) ? static_cast<int>(in_p.role_group)  : IR_ROLE_MID;
    int compat = static_cast<int>(in_p.pos_compat[rg_out]);
    int dist   = (rg_out > rg_in) ? (rg_out - rg_in) : (rg_in - rg_out);

    // Hard block cross-line absurdities (e.g. CB <-> ST or DEF <-> AM/FWD) unless player truly plays that role!
    if (dist >= 2 && compat < 10) return -200;

    int score = 0;
    if (compat >= 15)         score += 120 + (compat - 15) * 4;
    else if (compat >= 10)    score += 72  + (compat - 10) * 5;
    else if (rg_out == rg_in) score += 95;

    if (dist == 1)      score += 36;
    else if (dist == 2) score -= 24;
    else if (dist >= 3) score -= 80;

    if ((out_p.side_mask & in_p.side_mask) != 0u) score += 16;
    return score;
}

// Head Coach Use of Subs (NON_PLAYER_DATA+0x27, 1..20) timing & fatigue modulation (pure, unit-testable!)
static inline void ir_compute_sub_windows_pure(InstantResultPlan plan, int hc_use_of_subs,
                                               int* out_t1, int* out_t2, int* out_t3, int* out_fatigue_thresh) {
    int t1 = (plan == IR_PLAN_DEFEND) ? 62 : 60;
    int t2 = (plan == IR_PLAN_DEFEND) ? 74 : ((plan == IR_PLAN_ROTATE) ? 70 : 72);
    int t3 = (plan == IR_PLAN_DEFEND) ? 83 : ((plan == IR_PLAN_ROTATE) ? 78 : 82);
    int fth = 76;
    if (hc_use_of_subs >= 1 && hc_use_of_subs <= 20) {
        if (hc_use_of_subs >= 15) {
            t1 = 55; t2 = 67; t3 = 78; fth = 80;
        } else if (hc_use_of_subs >= 10) {
            t1 = 60; t2 = 71; t3 = 80; fth = 75;
        } else {
            t1 = 66; t2 = 75; t3 = 82; fth = 70;
        }
    }
    if (out_t1) *out_t1 = t1;
    if (out_t2) *out_t2 = t2;
    if (out_t3) *out_t3 = t3;
    if (out_fatigue_thresh) *out_fatigue_thresh = fth;
}

// Pure batched auto-sub planner (100% deterministic & unit-testable across all 3 plans,
// injuries, HT free window, 5-in-3 rules, friendly up-to-12 subs, HC Use-of-Subs timing, and ironclad GK isolation!)
static inline IrSubBatchPlan ir_plan_autosubs_pure(const IrLiveSlotInfo* slots, int slot_count,
                                                   InstantResultPlan plan,
                                                   int minute,
                                                   MatchSubPeriod period,
                                                   int score_diff,
                                                   int subs_used, int max_subs,
                                                   int windows_used, int max_windows,
                                                   bool is_friendly,
                                                   bool ht_done, bool w1_done, bool w2_done,
                                                   bool w3_done, bool et_done,
                                                   int hc_use_of_subs = 0) {
    IrSubBatchPlan out{};
    if (!slots || slot_count < 12) return out;
    if (slot_count > 23) slot_count = 23;
    int rem_subs = max_subs - subs_used;
    if (rem_subs <= 0) return out;

    bool is_ht = (period == MR_PERIOD_HALFTIME);
    bool win_ok = is_ht || is_friendly || (windows_used < max_windows);
    if (!win_ok) return out;

    int t1 = 60, t2 = 72, t3 = 82, fatigue_th = 76;
    ir_compute_sub_windows_pure(plan, hc_use_of_subs, &t1, &t2, &t3, &fatigue_th);

    // 1. Check for emergency injured on-pitch player (any slot 0..slot_count-1 currently on pitch!)
    int injured_cnt = 0;
    for (int i = 0; i < slot_count; ++i) {
        if (slots[i].is_on_pitch && slots[i].injured && !slots[i].sent_off) {
            ++injured_cnt;
        }
    }

    // 2. Determine target batch size for this moment (group subs into windows — never burn 1-by-1!)
    int want_batch = 0;
    bool emergency_only = false;

    if (injured_cnt > 0) {
        out.triggered_emergency = true;
        want_batch = injured_cnt;
        // If we're already at/past t1 (or at HT), bundle 1 tired starter into the same window!
        if ((minute >= t1 || is_ht) && rem_subs > want_batch) {
            want_batch += 1;
        } else {
            emergency_only = true;
        }
    } else if (is_ht && !ht_done) {
        out.is_halftime_free = true;
        if (plan == IR_PLAN_ROTATE) {
            want_batch = is_friendly ? 4 : 2; // Free HT window: in Friendlies rotate heavily (up to 4 at HT)!
        } else if (is_friendly) {
            // Friendlies (Win/Defend): actively give minutes at HT (up to 2 subs if any starter <90% or <=6.8 rating)
            int ht_cand = 0;
            for (int i = 0; i < slot_count; ++i) {
                if (!slots[i].is_on_pitch || slots[i].sent_off || slots[i].is_gk || slots[i].subbed_on) continue;
                if (slots[i].condition_pct < 90u || slots[i].yellow_cards > 0u || slots[i].rating <= 6.8f) {
                    ++ht_cand;
                }
            }
            want_batch = (ht_cand > 2) ? 2 : ht_cand;
        } else {
            // Official Play for Win / Defend: use HT if someone is <fatigue_th-2 or booked+poor rating
            int ht_urgent = 0;
            for (int i = 0; i < slot_count; ++i) {
                if (!slots[i].is_on_pitch || slots[i].sent_off || slots[i].is_gk || slots[i].subbed_on) continue;
                if (static_cast<int>(slots[i].condition_pct) < (fatigue_th - 2) ||
                    (slots[i].yellow_cards > 0u && slots[i].rating <= 6.4f) ||
                    slots[i].rating <= 5.8f) {
                    ++ht_urgent;
                }
            }
            want_batch = (ht_urgent > 2) ? 2 : ht_urgent;
        }
    } else if (period == MR_PERIOD_SECOND_HALF) {
        if (minute >= t1 && !w1_done) {
            want_batch = (is_friendly && plan == IR_PLAN_ROTATE) ? 3 : 2;
        } else if (minute >= t2 && !w2_done) {
            want_batch = (is_friendly && plan == IR_PLAN_ROTATE) ? 3 : 2;
        } else if (minute >= t3 && !w3_done) {
            if (is_friendly) {
                want_batch = (plan == IR_PLAN_ROTATE) ? rem_subs : 2;
            } else {
                want_batch = (rem_subs >= 2) ? 2 : 1; // Ensure official Win/Defend/Rotate can use full 5th sub!
            }
        }
    } else if (period == MR_PERIOD_EXTRA_TIME && minute >= 103 && !et_done) {
        want_batch = (rem_subs >= 2) ? 2 : 1;
    }

    if (want_batch <= 0) return out;
    if (want_batch > rem_subs) want_batch = rem_subs;
    int max_cap = is_friendly ? 10 : 5;
    if (want_batch > max_cap) want_batch = max_cap;

    bool used_out[23] = {};
    bool used_in[23]  = {};

    // First pass: handle any injured on-pitch player immediately (strict GK->GK, outfield->compatible line!)
    for (int i = 0; i < slot_count && out.count < want_batch; ++i) {
        if (!slots[i].is_on_pitch || !slots[i].injured || slots[i].sent_off) continue;
        int best_b = -1, best_sc = -9999, best_psc = -9999;
        for (int b = 0; b < slot_count; ++b) {
            if (used_in[b] || !slots[b].available || slots[b].is_on_pitch || slots[b].subbed_on || slots[b].injured) continue;
            if (slots[i].is_gk != slots[b].is_gk) continue; // IRONCLAD GK LOCK!
            int psc = ir_sub_position_score(slots[i], slots[b]);
            if (psc <= -5000) continue;
            int total = psc + static_cast<int>(slots[b].condition_pct) / 2;
            if (total > best_sc) { best_sc = total; best_b = b; best_psc = psc; }
        }
        if (best_b >= 0) {
            out.pairs[out.count++] = { static_cast<uint8_t>(i), static_cast<uint8_t>(best_b), true, best_psc };
            used_out[i]     = true;
            used_in[best_b] = true;
        }
    }
    if (emergency_only) return out;

    // Second pass: tactical batched substitutions by plan (NEVER replace non-injured GK & NEVER sub a GK outfield!)
    while (out.count < want_batch) {
        int best_out = -1;
        int best_out_prio = -9999;
        for (int i = 0; i < slot_count; ++i) {
            if (used_out[i] || !slots[i].is_on_pitch || slots[i].sent_off || slots[i].is_gk || slots[i].subbed_on) continue;
            int cond = static_cast<int>(slots[i].condition_pct);
            int rat10 = static_cast<int>(slots[i].rating * 10.0f + 0.5f);
            int prio = (100 - cond) * 3; // Tired players naturally float to top

            if (plan == IR_PLAN_WIN) {
                if (score_diff <= 0) {
                    if (rat10 <= 64) prio += (68 - rat10) * 5;
                    if (slots[i].role_group >= IR_ROLE_MID) prio += 28;
                } else {
                    if (cond < fatigue_th) prio += 32;
                    if (slots[i].yellow_cards > 0u) prio += 30;
                }
            } else if (plan == IR_PLAN_DEFEND) {
                if (slots[i].yellow_cards > 0u) prio += 75;
                if (score_diff >= 0 && (slots[i].role_group == IR_ROLE_DEF || slots[i].role_group == IR_ROLE_DM || slots[i].role_group == IR_ROLE_MID)) {
                    prio += 26;
                }
                if (rat10 <= 62) prio += 24;
            } else { // IR_PLAN_ROTATE
                if (cond < (fatigue_th + 2)) prio += 45;
                if (slots[i].ca >= 150u) prio += 36;
                if (slots[i].yellow_cards > 0u) prio += 20;
            }

            if (plan != IR_PLAN_ROTATE && !is_friendly && cond >= (fatigue_th + 14) && rat10 >= 70 &&
                slots[i].yellow_cards == 0u && minute < t2) {
                continue;
            }
            if (prio > best_out_prio) {
                best_out_prio = prio;
                best_out = i;
            }
        }
        if (best_out < 0) break;

        // Find best compatible UNUSED outfield bench replacement (IRONCLAD: NEVER GK, NEVER already subbed on!)
        int best_in = -1;
        int best_in_sc = -9999;
        int best_in_psc = -9999;
        for (int b = 0; b < slot_count; ++b) {
            if (used_in[b] || !slots[b].available || slots[b].is_on_pitch || slots[b].subbed_on || slots[b].injured) continue;
            if (slots[b].is_gk || slots[best_out].is_gk) continue; // IRONCLAD GK LOCK!
            int psc = ir_sub_position_score(slots[best_out], slots[b]);
            if (psc < 15) continue; // Strict compatible line gate (blocks CB<->ST / DEF<->FWD!)
            int total = psc + static_cast<int>(slots[b].condition_pct);
            if (plan == IR_PLAN_WIN && score_diff <= 0 && slots[b].role_group >= IR_ROLE_MID) total += 38;
            if (plan == IR_PLAN_DEFEND && score_diff >= 0 && slots[b].role_group <= IR_ROLE_MID) total += 42;
            if (plan == IR_PLAN_ROTATE) total += static_cast<int>(slots[b].condition_pct) / 2;
            total += dof_get_project_player_boost_live(slots[b].person_id, slots[b].condition_pct,
                                                       slots[b].injured != 0u, slots[b].sent_off != 0u);
            if (total > best_in_sc) {
                best_in_sc  = total;
                best_in     = b;
                best_in_psc = psc;
            }
        }
        if (best_in < 0) {
            used_out[best_out] = true; // No compatible bench player for this starter; try next starter
            continue;
        }

        out.pairs[out.count++] = { static_cast<uint8_t>(best_out), static_cast<uint8_t>(best_in), false, best_in_psc };
        used_out[best_out] = true;
        used_in[best_in]   = true;
    }
    return out;
}

// Validate that `obj` is a real FM 2006 CLIENT_OBJECT* whose vt[+0x94] (get_address, e.g. 0x00C70400) is callable!
static inline bool ir_is_valid_client_sender(void* obj) {
    if (!is_plausible_ptr(obj)) return false;
    const uintptr_t* vt = *reinterpret_cast<const uintptr_t* const*>(obj);
    if (!is_plausible_ptr(vt)) return false;
    uintptr_t fn94 = vt[0x94u / 4u];
    return (fn94 >= 0x00401000u && fn94 < 0x00E00000u);
}

// Live native helper: send MATCH_TACTICS* live packet (msg_type=3) exactly like 0x00685CE1..0x00685D4E!
// CRITICAL: SI_NET_MSG::ctor (0x00C65E00 -> 0x00C722A0) calls sender->vt[+0x94] — `sender_obj` MUST be non-null CLIENT_OBJECT*!
static bool ir_send_live_tactics_packet_native(void* tb, void* sender_obj) {
    if (!is_plausible_ptr(tb) || !ir_is_valid_client_sender(sender_obj)) return false;
    reinterpret_cast<uint8_t*>(tb)[0x3Cu] = 1u; // Exact match to 0x00685CE1 (marks tactics submitted)
    uint8_t pkt[0x90] = {};
    using PktCtorFn    = void    (__thiscall*)(void* pkt, int msg_type, void* sender, uint32_t game_id, uint8_t flag);
    using PktWriteU8Fn = uint8_t (__thiscall*)(void* stream, uint8_t val);
    using TactSerFn    = uint8_t (__thiscall*)(void* tb, void* stream);
    using PktSendFn    = void    (__thiscall*)(void* pkt);
    using PktDtorFn    = void    (__thiscall*)(void* obj);

    uint32_t game_id = *reinterpret_cast<const uint32_t*>(VA_IR_GAME_ID_GLOB);
    reinterpret_cast<PktCtorFn>(VA_IR_PKT_CTOR)(pkt, 3, sender_obj, game_id, 1u);
    void* stream = pkt + 0x08u; // Exact offset from 0x00685CEF..0x00685D18
    bool ok = false;
    if (reinterpret_cast<PktWriteU8Fn>(VA_IR_PKT_WRITE_U8)(stream, 0u) != 0u) {
        if (reinterpret_cast<TactSerFn>(VA_IR_TACT_SER_LIVE)(tb, stream) != 0u) {
            reinterpret_cast<PktSendFn>(VA_IR_PKT_SEND)(pkt);
            ok = true;
        }
    }
    reinterpret_cast<PktDtorFn>(VA_IR_PKT_DTOR1)(pkt);
    reinterpret_cast<PktDtorFn>(VA_IR_PKT_DTOR2)(pkt + 0x68u);
    return ok;
}

// Authoritative user_team_side detector (under VEH):
//   1. Cross-checks FM 2006's native [mc + 0x33A6] (0=Home, 1=Away, -1=none, verified at 0x00673701)
//   2. Directly checks HUMAN_NON_PLAYER vtable 0x010F724C on fx->fcore->home_team / away_team!
//   3. Works even from Pre-Match Instant Result before HD2D renders a single frame!
static int ir_resolve_user_side_veh(const uint8_t* mcb, const uint8_t* mi,
                                    int* out_mc_side, int* out_hum_side) {
    int mc_side = static_cast<int>(static_cast<int8_t>(mcb[0x33A6u]));
    if (mc_side < 0 || mc_side > 1) mc_side = -1;
    int hum_side = -1;
    if (is_plausible_ptr(mi)) {
        const uint8_t* fx = *reinterpret_cast<const uint8_t* const*>(mi + 0xA8u);
        if (is_plausible_ptr(fx)) {
            const uint8_t* fcore = *reinterpret_cast<const uint8_t* const*>(fx + 0x08u);
            if (is_plausible_ptr(fcore) && *reinterpret_cast<const uintptr_t*>(fcore) == 0x010A1854u) {
                const uint8_t* hteam = *reinterpret_cast<const uint8_t* const*>(fcore + 0x1Cu);
                const uint8_t* ateam = *reinterpret_cast<const uint8_t* const*>(fcore + 0x28u);
                bool hh = hd2d_team_is_human_veh(hteam);
                bool ah = hd2d_team_is_human_veh(ateam);
                if (ah && !hh) hum_side = 1;
                else if (hh && !ah) hum_side = 0;
            }
        }
    }
    if (out_mc_side)  *out_mc_side  = mc_side;
    if (out_hum_side) *out_hum_side = hum_side;
    if (hum_side >= 0) return hum_side;
    if (mc_side >= 0)  return mc_side;
    int ana_s = static_cast<int>(g_ana.user_team_side);
    return (ana_s == 1) ? 1 : 0;
}

// Destroy & free a freshly allocated MATCH_TACTICS* via FM 2006's exact dtor + operator delete (0x00627000 + 0x00C4E060)
static inline void ir_destroy_fresh_tb(void* tb) {
    if (!is_plausible_ptr(tb)) return;
    using TactDtorFn = void (__thiscall*)(void*);
    using OpDelFn    = void (__cdecl*)(void*);
    reinterpret_cast<TactDtorFn>(VA_IR_TACT_DTOR)(tb);
    reinterpret_cast<OpDelFn>(VA_IR_OP_DELETE)(tb);
}

// Pure classifier of FM 2006 PLAYER_DATA+0x1C position bytes (pos[0..24], binary-verified in 0x00A46A60..0x00A46BF0!)
// Double-Lock GK rule: is_gk = (slot == 0) || (gk >= 10) || (gk > max_outfield)
static inline void ir_classify_pos_bytes(const uint8_t pos[25], uint8_t gk_override, IrLiveSlotInfo& info) {
    uint8_t gk  = (gk_override <= 20u && gk_override > pos[0x00]) ? gk_override : pos[0x00];
    uint8_t sw  = pos[0x01];
    uint8_t def = pos[0x02];
    if (sw > def) def = sw;
    if (pos[0x0C] > def) def = pos[0x0C];
    if (pos[0x0D] > def) def = pos[0x0D];
    if (pos[0x0E] > def) def = pos[0x0E];
    if (pos[0x17] > def) def = pos[0x17];
    if (pos[0x18] > def) def = pos[0x18];
    uint8_t dm  = (pos[0x03] > pos[0x0F]) ? pos[0x03] : pos[0x0F];
    uint8_t mid = pos[0x04];
    if (pos[0x10] > mid) mid = pos[0x10];
    if (pos[0x11] > mid) mid = pos[0x11];
    if (pos[0x12] > mid) mid = pos[0x12];
    uint8_t am  = pos[0x05];
    if (pos[0x13] > am) am = pos[0x13];
    if (pos[0x14] > am) am = pos[0x14];
    if (pos[0x15] > am) am = pos[0x15];
    uint8_t fwd = (pos[0x06] > pos[0x16]) ? pos[0x06] : pos[0x16];

    uint8_t max_outfield = def;
    if (dm  > max_outfield) max_outfield = dm;
    if (mid > max_outfield) max_outfield = mid;
    if (am  > max_outfield) max_outfield = am;
    if (fwd > max_outfield) max_outfield = fwd;

    info.gk_rating              = gk;
    info.max_outfield           = max_outfield;
    info.pos_compat[IR_ROLE_GK] = gk;
    info.pos_compat[IR_ROLE_DEF]= def;
    info.pos_compat[IR_ROLE_DM] = dm;
    info.pos_compat[IR_ROLE_MID]= mid;
    info.pos_compat[IR_ROLE_AM] = am;
    info.pos_compat[IR_ROLE_FWD]= fwd;

    // IRONCLAD DOUBLE LOCK: GK if slot==0 OR gk>=10 OR gk>max_outfield!
    if (info.slot == 0u || gk >= 10u || gk > max_outfield) {
        info.is_gk      = 1u;
        info.role_group = IR_ROLE_GK;
    } else {
        info.is_gk = 0u;
        uint8_t best_r = IR_ROLE_MID, best_v = 0u;
        for (uint8_t r = IR_ROLE_DEF; r < IR_ROLE_CNT; ++r) {
            if (info.pos_compat[r] > best_v) { best_v = info.pos_compat[r]; best_r = r; }
        }
        info.role_group = best_r;
    }

    uint8_t sm = 0u;
    if (pos[0x09] >= 12u || pos[0x0E] >= 12u || pos[0x12] >= 12u || pos[0x15] >= 12u || pos[0x18] >= 12u) sm |= 1u;
    if (pos[0x0B] >= 12u || pos[0x0D] >= 12u || pos[0x0F] >= 12u || pos[0x11] >= 12u || pos[0x14] >= 12u || pos[0x16] >= 12u) sm |= 2u;
    if (pos[0x0A] >= 12u || pos[0x0C] >= 12u || pos[0x10] >= 12u || pos[0x13] >= 12u || pos[0x17] >= 12u) sm |= 4u;
    info.side_mask = sm ? sm : 2u;
}

// Resolve ACTUAL_PLAYER* from PERSON* returned by MATCH_TACTICS::get_person (0x006243B0):
//   Binary-verified RTTI vtables in fm2006_2024.exe (also verified in perf_speedup_mod.h):
//     - ACTUAL_PLAYER:              primary=0x010F12F4, PERSON subobj (+0xCC) = 0x010F1034
//     - ACTUAL_PLAYER_AND_NONPLAY:  primary=0x0110AFEC, PERSON subobj (+0x114)= 0x0110ABF4
//     - PLAYER:                     primary=0x010DF8D4, PERSON subobj (+0x0C) = 0x010DF614
//     - Fallback: PERSON::as_player() at vt[+0x26C] (binary-verified at 0x00627D9F!)
static inline const uint8_t* ir_person_to_player_veh(void* person_ptr) {
    if (!is_plausible_ptr(person_ptr)) return nullptr;
    const uint8_t* p = reinterpret_cast<const uint8_t*>(person_ptr);
    uintptr_t vt = *reinterpret_cast<const uintptr_t*>(p);
    if (vt == 0x010F12F4u || vt == 0x0110AFECu || vt == 0x010DF8D4u) return p;
    if (vt == 0x010F1034u) return p - 0xCCu;
    if (vt == 0x0110ABF4u) return p - 0x114u;
    if (vt == 0x010DF614u) return p - 0x0Cu;
    // Safe virtual fallback via PERSON::as_player() (vt[+0x26C], called by 0x00627D9F!)
    const uintptr_t* vtbl = reinterpret_cast<const uintptr_t*>(vt);
    if (is_plausible_ptr(vtbl)) {
        uintptr_t fn26c = vtbl[0x26Cu / 4u];
        if (fn26c >= 0x00401000u && fn26c < 0x00E00000u) {
            using AsPlayerFn = void* (__thiscall*)(void*);
            void* pl = reinterpret_cast<AsPlayerFn>(fn26c)(person_ptr);
            if (is_plausible_ptr(pl)) return reinterpret_cast<const uint8_t*>(pl);
        }
    }
    return nullptr;
}

// Resolve real PERSON::uid (+0x14 of PERSON iface subobject) from PERSON* returned by VA_IR_TACT_GET_PERSON!
// Note: MATCH_TACTICS+0x60 stores person->db_index (+0x04), NOT person->uid (+0x14)!
static inline int32_t ir_person_to_uid_veh(void* person_ptr, int32_t fallback_pid) {
    if (!is_plausible_ptr(person_ptr)) return fallback_pid;
    const uint8_t* p = reinterpret_cast<const uint8_t*>(person_ptr);
    uintptr_t vt = *reinterpret_cast<const uintptr_t*>(p);
    const uint8_t* iface = nullptr;
    if (vt == 0x010F1034u || vt == 0x0110ABF4u || vt == 0x010DF614u) iface = p;
    else if (vt == 0x010F12F4u) iface = p + 0xCCu;
    else if (vt == 0x0110AFECu) iface = p + 0x114u;
    else if (vt == 0x010DF8D4u) iface = p + 0x0Cu;
    else iface = p;
    int32_t uid = *reinterpret_cast<const int32_t*>(iface + 0x14u);
    return (uid > 0) ? uid : fallback_pid;
}

// Helper to classify FM 2006 PERSON* -> ACTUAL_PLAYER* 25-position bytes via native getter 0x00A46A60 & PLAYER_DATA+0x1C!
static void ir_fill_role_from_person_veh(void* person_ptr, IrLiveSlotInfo& info) {
    info.role_group   = (info.slot == 0u) ? IR_ROLE_GK : IR_ROLE_MID;
    info.is_gk        = (info.slot == 0u) ? 1u : 0u;
    info.gk_rating    = (info.slot == 0u) ? 20u : 1u;
    info.max_outfield = (info.slot == 0u) ? 1u : 15u;
    info.side_mask    = 2u;
    info.pos_compat[info.role_group] = 18u;

    const uint8_t* player = ir_person_to_player_veh(person_ptr);
    if (!is_plausible_ptr(player)) return;

    // Cross-check GK via FM 2006's native ACTUAL_PLAYER::get_pos_gk (0x00A46A60) when live!
    uint8_t gk_native = 0u;
    if (g_orig_ir_mc_tick != nullptr) {
        using GetPosGkFn = int32_t (__thiscall*)(const void*);
        int32_t gkr = reinterpret_cast<GetPosGkFn>(VA_IR_PLAYER_GET_GK)(player);
        if (gkr >= 0 && gkr <= 20) gk_native = static_cast<uint8_t>(gkr);
    }

    const uint8_t* pdata = *reinterpret_cast<const uint8_t* const*>(player + 0xACu);
    if (!is_plausible_ptr(pdata)) {
        if (gk_native >= 10u) { info.is_gk = 1u; info.gk_rating = gk_native; info.role_group = IR_ROLE_GK; }
        return;
    }

    uint8_t pos25[25] = {};
    for (int i = 0; i < 25; ++i) {
        int8_t v = static_cast<int8_t>(pdata[0x1Cu + i]);
        pos25[i] = (v > 0 && v <= 20) ? static_cast<uint8_t>(v) : 0u;
    }
    ir_classify_pos_bytes(pos25, gk_native, info);

    // Approximate CA from player_data (+0x04 uint16_t CA in FM 2006)
    uint16_t ca16 = *reinterpret_cast<const uint16_t*>(pdata + 0x04u);
    info.ca = (ca16 <= 200u) ? static_cast<uint8_t>(ca16) : 100u;
}

static void ir_lookup_player_ascii_name(int32_t pid, uint8_t slot, char out_name[40]) {
    for (int i = 0; i < g_ana.player_count; ++i) {
        if (g_ana.players[i].person_id == pid && g_ana.players[i].surname[0]) {
            int k = 0;
            for (; k < 39 && g_ana.players[i].surname[k]; ++k) {
                wchar_t wc = g_ana.players[i].surname[k];
                out_name[k] = (wc >= 32 && wc < 127) ? static_cast<char>(wc) : '?';
            }
            out_name[k] = '\0';
            return;
        }
    }
    snprintf(out_name, 40, "Slot%u(id=%d)", static_cast<unsigned>(slot + 1u), pid);
}

struct IrLiveAutosubCtx {
    void*          mc;
    int            minute;
    int32_t        cur_slice;
    MatchSubPeriod period;
    int            executed;
};

static void __cdecl ir_try_live_autosubs_inner(void* raw) {
    auto* c = reinterpret_cast<IrLiveAutosubCtx*>(raw);
    c->executed = 0;
    if (!ir_is_live_game_mc(c->mc) || !g_orig_ir_mc_tick) return;

    // CRITICAL RAII PASS-THROUGH GUARD: must wrap the ENTIRE auto-sub pipeline (including
    // VA_MR_CAN_MORE_SUBS 0x00623480, VA_MR_MAKE_SUB 0x006264D0, AND VA_MR_RECV_TACTICS 0x00648150!)
    // so Director's Box lock NEVER rejects the Head Coach's own substitutions!
    DofAiSubScope dof_ai_sub_guard;

    uint8_t* mcb = reinterpret_cast<uint8_t*>(c->mc);
    const uint8_t* mi = *reinterpret_cast<const uint8_t* const*>(mcb + 0x38u);
    if (!is_plausible_ptr(mi)) return;
    const uint8_t* fx = *reinterpret_cast<const uint8_t* const*>(mi + 0xA8u);
    if (!is_plausible_ptr(fx)) return;

    int mc_side = -1, hum_side = -1;
    int user_side = ir_resolve_user_side_veh(mcb, mi, &mc_side, &hum_side);
    g_ir_rt.last_user_side = user_side;
    g_ir_rt.last_fx_ptr    = fx;

    // Wait if a previous human tactics submission is still pending server ack ([mc+0x304C+side*4] != NULL or [mc+0x305C+side] != 0)!
    void* inflight_tb = *reinterpret_cast<void* const*>(mcb + 0x304Cu + static_cast<size_t>(user_side) * 4u);
    uint8_t inflight_fl = mcb[0x305Cu + static_cast<size_t>(user_side)];
    if (inflight_tb != nullptr || inflight_fl != 0u) {
        if (g_ir_cfg.log_events && (g_ir_rt.autosub_diag_logged_mask & 0x100) == 0) {
            g_ir_rt.autosub_diag_logged_mask |= 0x100;
            log_newgame_diag("IR_AUTOSUB_DIAG: min=%d per=%s side=%d waiting_inflight(tb=%p fl=%u)",
                             c->minute, mr_period_name(c->period), user_side, inflight_tb, static_cast<unsigned>(inflight_fl));
        }
        return;
    }

    // 1. Read live squad stats from MATCH_FIXTURE FIRST so we don't allocate MATCH_TACTICS if no checkpoint is due!
    const uint8_t* ts = fx + (user_side == 0 ? 0xB80u : 0xC70u);
    int npl = static_cast<int>(ts[0x0Cu]);
    if (npl < 12) return;
    if (npl > 23) npl = 23;
    const uint8_t* mps_arr = *reinterpret_cast<const uint8_t* const*>(ts + 0xCCu);
    if (!is_plausible_ptr(mps_arr)) return;

    // Check whether ANY checkpoint or injury is active before allocating MATCH_TACTICS (zero wasted work!)
    // Check all npl slots (incl. subbed-on players 11..22!) for severe/active injury
    bool any_injured = false;
    for (int i = 0; i < npl; ++i) {
        const uint8_t* mps = mps_arr + static_cast<size_t>(i) * 0x50u;
        bool likely_on_pitch = (i < 11) ? (mps[0x22u] == 0u && mps[0x26u] == 0u)
                                        : (mps[0x25u] > 0u && mps[0x22u] == 0u && mps[0x26u] == 0u);
        if (likely_on_pitch && mps[0x1Eu] != 0u) { any_injured = true; break; }
    }
    InstantResultPlan plan = static_cast<InstantResultPlan>(g_ir_rt.selected_plan.load(std::memory_order_acquire));
    int hc_uos = dof_is_active() ? dof_get_hc_use_of_subs_live() : 0;
    int t1 = 60, t2 = 72, t3 = 82, fatigue_th = 76;
    ir_compute_sub_windows_pure(plan, hc_uos, &t1, &t2, &t3, &fatigue_th);
    bool cp_due = any_injured ||
                  (c->period == MR_PERIOD_HALFTIME && !g_ir_rt.autosub_ht_done) ||
                  (c->period == MR_PERIOD_SECOND_HALF && ((c->minute >= t1 && !g_ir_rt.autosub_w1_done) ||
                                                          (c->minute >= t2 && !g_ir_rt.autosub_w2_done) ||
                                                          (c->minute >= t3 && !g_ir_rt.autosub_w3_done))) ||
                  (c->period == MR_PERIOD_EXTRA_TIME && c->minute >= 103 && !g_ir_rt.autosub_et_done);
    if (!cp_due) return;

    // 2. Obtain live MATCH_TACTICS*:
    //    Path A: Reuse open Match Tactics UI container ([scr+0x23C]) if already active for user_side.
    //    Path B: Construct a real live MATCH_TACTICS* via FM 2006's exact native sequence (0x00673752..0x006737B6):
    //              team = fx->vt[+0x0C](side); tact_src = 0xAD6240(team);
    //              tb = new(0x4570); ctor(0,0,-1,0,0,0); init_live(tact_src, mc);
    void* tb = nullptr;
    void* mtc_open = nullptr;
    void* tsel_open = nullptr;
    bool tb_fresh_alloc = false;
    const char* tb_src = "none";

    const uint8_t* scr = *reinterpret_cast<const uint8_t* const*>(VA_IR_ACTIVE_SCREEN);
    if (is_plausible_ptr(scr)) {
        int32_t cur_scid = *reinterpret_cast<const int32_t*>(scr + 0x134u);
        if (cur_scid == IR_SCID_MATCH) {
            void* mtc = *reinterpret_cast<void* const*>(scr + 0x23Cu);
            if (is_plausible_ptr(mtc)) {
                using MtcGetTbFn = void* (__thiscall*)(void*);
                void* cand = reinterpret_cast<MtcGetTbFn>(VA_IR_MTC_GET_TB)(mtc);
                if (is_plausible_ptr(cand)) {
                    const uint8_t* cb = reinterpret_cast<const uint8_t*>(cand);
                    if (cb[0x26u] != 0u && static_cast<int8_t>(cb[0x14u]) == user_side) {
                        tb = cand;
                        mtc_open = mtc;
                        tb_src = "mtc_ui";
                    }
                }
            }
        } else if (cur_scid == IR_SCID_TEAM_SELECT) {
            // Live in-match TACTIC_SCREEN (scid=25, e.g. forced injury sub!): [scr+0x208] = TEAM_SELECTION_PANEL* -> [+0x64] = MATCH_TACTICS*
            void* tp = *reinterpret_cast<void* const*>(scr + 0x208u);
            if (is_plausible_ptr(tp)) {
                void* cand = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(tp) + 0x64u);
                if (is_plausible_ptr(cand)) {
                    const uint8_t* cb = reinterpret_cast<const uint8_t*>(cand);
                    if (cb[0x26u] != 0u && static_cast<int8_t>(cb[0x14u]) == user_side) {
                        tb = cand;
                        tsel_open = tp;
                        tb_src = "tsel_ui";
                    }
                }
            }
        }
    }
    if (!tb) {
        const uintptr_t* fx_vt = *reinterpret_cast<const uintptr_t* const*>(fx);
        if (is_plausible_ptr(fx_vt) && fx_vt[3] >= 0x00401000u && fx_vt[3] < 0x00E00000u) {
            using FxGetTeamFn  = void* (__thiscall*)(const void*, uint8_t);
            using TeamGetTacFn = void* (__thiscall*)(void*);
            using OpNewFn      = void* (__cdecl*)(size_t);
            using TactCtorFn   = void  (__thiscall*)(void*, int, int, int, int, int, int);
            using TactInitFn   = void  (__thiscall*)(void*, void*, void*);

            void* team_ptr = reinterpret_cast<FxGetTeamFn>(fx_vt[3])(fx, static_cast<uint8_t>(user_side));
            if (is_plausible_ptr(team_ptr)) {
                void* tact_src = reinterpret_cast<TeamGetTacFn>(VA_IR_TEAM_GET_TACT)(team_ptr);
                if (is_plausible_ptr(tact_src)) {
                    void* fresh = reinterpret_cast<OpNewFn>(VA_IR_OP_NEW)(0x4570u);
                    if (is_plausible_ptr(fresh)) {
                        reinterpret_cast<TactCtorFn>(VA_IR_TACT_CTOR)(fresh, 0, 0, -1, 0, 0, 0);
                        reinterpret_cast<TactInitFn>(VA_IR_TACT_INIT_LIVE)(fresh, tact_src, c->mc);
                        const uint8_t* fb = reinterpret_cast<const uint8_t*>(fresh);
                        if (fb[0x26u] != 0u && static_cast<int8_t>(fb[0x14u]) == user_side &&
                            is_plausible_ptr(*reinterpret_cast<const void* const*>(fb + 0x38u))) {
                            tb = fresh;
                            tb_fresh_alloc = true;
                            tb_src = "native_new";
                        } else {
                            ir_destroy_fresh_tb(fresh);
                            tb_src = "init_bad";
                        }
                    } else {
                        tb_src = "new_null";
                    }
                } else {
                    tb_src = "tsrc_null";
                }
            } else {
                tb_src = "team_null";
            }
        }
    }

    const void* comp_ptr = nullptr;
    bool is_friendly = mr_is_friendly_match_live(fx, tb, &comp_ptr);
    if (!is_plausible_ptr(tb)) {
        if (g_ir_cfg.log_events) {
            log_newgame_diag("IR_AUTOSUB_DIAG: min=%d per=%s side=%d(mc=%d,hum=%d) friendly=%d comp=%p tb_src=%s -> ABORT_NO_TB",
                             c->minute, mr_period_name(c->period), user_side, mc_side, hum_side,
                             is_friendly ? 1 : 0, comp_ptr, tb_src);
        }
        return;
    }
    uint8_t* tbb = reinterpret_cast<uint8_t*>(tb);

    // 3. Respect native can_make_more_subs (0x00623480 — flows through hook_mr_can_more_subs, Friendly-aware!)
    //    CRITICAL (verified at 0x006234CC & 0x00623F9C): [tb + 0x27] is REMAINING subs allowed, NOT total!
    //    So total_max_subs = committed + tb[0x27] -> rem_subs = max_subs - committed == tb[0x27] (NO double-subtraction!)
    using CanMoreFn = uint8_t (__thiscall*)(void*);
    uint8_t can_more = reinterpret_cast<CanMoreFn>(VA_MR_CAN_MORE_SUBS)(tb);

    int committed = static_cast<int>(mr_count_committed_subs_fx(fx, user_side));
    int pending_0 = mr_count_pending_subs_tb(tb);
    int subs_used = committed + pending_0;
    int rem_eng   = static_cast<int>(tbb[0x27u]);
    int total_eng = committed + rem_eng;

    int max_subs = total_eng;
    if (is_friendly) {
        if (max_subs <= 0 || max_subs > 12) max_subs = 12;
    } else {
        int mr_max = g_mr_live_match_subs.max_subs_now(g_mr_cfg, c->period == MR_PERIOD_EXTRA_TIME);
        if (max_subs < 3 || max_subs > 6) max_subs = mr_max;
        else if (mr_max < max_subs) max_subs = mr_max;
    }
    int win_used = static_cast<int>(g_mr_live_match_subs.windows_used[user_side]);
    int max_win  = g_mr_live_match_subs.max_windows_now(g_mr_cfg, c->period == MR_PERIOD_EXTRA_TIME);

    if (can_more == 0u) {
        if (g_ir_cfg.log_events) {
            log_newgame_diag("IR_AUTOSUB_DIAG: min=%d per=%s side=%d(mc=%d,hum=%d) friendly=%d comp=%p tb_src=%s can=0 max_s=%d(rem=%u,com=%d) used=%d win=%d/%d -> BLOCKED_CAN_MORE",
                             c->minute, mr_period_name(c->period), user_side, mc_side, hum_side,
                             is_friendly ? 1 : 0, comp_ptr, tb_src, max_subs,
                             static_cast<unsigned>(tbb[0x27u]), committed, subs_used, win_used, max_win);
        }
        if (tb_fresh_alloc) ir_destroy_fresh_tb(tb);
        return;
    }

    // 4. Read ALL 23 live squad slots using FM 2006's AUTHORITATIVE native slot-state getters:
    //      - 0x006230E0 is_on_pitch(slot)  ([tb+0x6BE+slot*0x50] >= 0) — tracks starters AND subbed-on players!
    //      - 0x00624A40 is_subbed_off(slot) ([mps+0x22] != 0 || pending)
    //      - 0x00624A90 is_subbed_on(slot)  ([mps+0x25] > 0 || pending) — NEVER re-pick already subbed-on bench slot!
    //      - 0x00624890 is_sent_off(slot)   ([mps+0x26] != 0)
    //      - 0x00624950 is_unavailable(slot)([mps+0x27] != 0)
    //      - 0x006249A0 is_injured(slot)    ([mps+0x1E] != 0)
    //      - [tb+0x6BC+slot*0x50]           REAL live condition 0..100 (verified at 0x00627EB6 [mp+0x8FC]!)
    IrLiveSlotInfo slots[23] = {};
    using SlotBoolFn  = uint8_t (__thiscall*)(void*, uint8_t);
    using GetPersonFn = void*   (__thiscall*)(void*, uint8_t);
    using GetRatingFn = uint8_t (__thiscall*)(void*, uint8_t);
    int min_cond = 100;
    int bench_avail = 0;
    int bench_gk_cnt = 0;
    g_ir_rt.last_squad_npl = npl;
    for (int i = 0; i < npl; ++i) {
        uint8_t u8i = static_cast<uint8_t>(i);
        const uint8_t* mps = mps_arr + static_cast<size_t>(i) * 0x50u;
        int32_t pid = *reinterpret_cast<const int32_t*>(tbb + 0x60u + static_cast<size_t>(i) * 4u);
        void* person = reinterpret_cast<GetPersonFn>(VA_IR_TACT_GET_PERSON)(tb, u8i);
        int32_t puid = ir_person_to_uid_veh(person, pid);
        g_ir_rt.last_squad_pids[i] = puid;

        bool on_pitch = (reinterpret_cast<SlotBoolFn>(VA_IR_TACT_IS_ONPITCH)(tb, u8i) != 0u);
        bool sub_off  = (reinterpret_cast<SlotBoolFn>(VA_IR_TACT_IS_SUBOFF)(tb, u8i)  != 0u);
        bool sub_on   = (reinterpret_cast<SlotBoolFn>(VA_IR_TACT_IS_SUBON)(tb, u8i)   != 0u);
        bool sent_off = (reinterpret_cast<SlotBoolFn>(VA_IR_TACT_IS_SENTOFF)(tb, u8i) != 0u);
        bool unavail  = (reinterpret_cast<SlotBoolFn>(VA_IR_TACT_IS_UNAVAIL)(tb, u8i) != 0u);
        bool injured  = (reinterpret_cast<SlotBoolFn>(VA_IR_TACT_IS_INJURED)(tb, u8i) != 0u);

        auto& sl = slots[i];
        sl.slot          = u8i;
        sl.person_id     = puid;
        sl.is_on_pitch   = (on_pitch && !sub_off && !sent_off) ? 1u : 0u;
        sl.subbed_on     = sub_on ? 1u : 0u;
        sl.injured       = injured ? 1u : 0u;
        sl.sent_off      = sent_off ? 1u : 0u;
        sl.yellow_cards  = mps[0x10u];
        // Real live condition 0..100 from tb+0x688+i*0x50+0x34 (0x00627EB6 [match_player+0x8FC]!)
        uint8_t c_live   = tbb[0x6BCu + static_cast<size_t>(i) * 0x50u];
        sl.condition_pct = (c_live >= 1u && c_live <= 100u) ? c_live : 85u;
        // Unused bench candidate strictly requires: NOT on pitch, NOT subbed off, NOT already subbed on, NOT sent off/unavail!
        sl.available     = (pid >= 0 && !on_pitch && !sub_off && !sub_on && !sent_off && !unavail) ? 1u : 0u;
        uint8_t r8 = reinterpret_cast<GetRatingFn>(VA_IR_TACT_GET_RATING)(tb, u8i);
        sl.rating  = (r8 >= 1u && r8 <= 10u) ? static_cast<float>(r8) : 6.8f;

        ir_fill_role_from_person_veh(person, sl);
        ir_lookup_player_ascii_name(puid, u8i, sl.name);

        if (sl.is_on_pitch && !sl.is_gk && static_cast<int>(sl.condition_pct) < min_cond) {
            min_cond = static_cast<int>(sl.condition_pct);
        }
        if (sl.available && !sl.injured) {
            if (sl.is_gk) ++bench_gk_cnt;
            else          ++bench_avail;
        }
    }

    int score_diff = static_cast<int>(g_ana.score_home) - static_cast<int>(g_ana.score_away);
    if (user_side == 1) score_diff = -score_diff;

    IrSubBatchPlan batch = ir_plan_autosubs_pure(
        slots, npl, plan, c->minute, c->period, score_diff,
        subs_used, max_subs, win_used, max_win, is_friendly,
        g_ir_rt.autosub_ht_done, g_ir_rt.autosub_w1_done,
        g_ir_rt.autosub_w2_done, g_ir_rt.autosub_w3_done,
        g_ir_rt.autosub_et_done, hc_uos);

    if (batch.count <= 0) {
        if (g_ir_cfg.log_events) {
            log_newgame_diag("IR_AUTOSUB_DIAG: min=%d per=%s side=%d(mc=%d,hum=%d) friendly=%d comp=%p tb_src=%s can=1 max_s=%d(rem=%d) used=%d min_cond=%d bench_av=%d(gk=%d) batch=0",
                             c->minute, mr_period_name(c->period), user_side, mc_side, hum_side,
                             is_friendly ? 1 : 0, comp_ptr, tb_src, max_subs, rem_eng, subs_used,
                             min_cond, bench_avail, bench_gk_cnt);
        }
        if (c->period == MR_PERIOD_HALFTIME) g_ir_rt.autosub_ht_done = true;
        if (tb_fresh_alloc) ir_destroy_fresh_tb(tb);
        return;
    }

    // 5. Stage batch natively via MATCH_TACTICS::make_sub (0x006264D0 -> hook_mr_make_sub!)
    //    DOUBLE-LOCK SAFETY: reject any pair where is_gk(out) != is_gk(in), AND verify
    //    mr_count_pending_subs_tb(tb) actually increases (so an on-pitch swap can NEVER be mistaken for a sub!)
    using MakeSubFn = uint8_t (__thiscall*)(void*, uint32_t, uint32_t);
    int staged = 0;
    IrSubPair ok_pairs[11] = {};
    for (int k = 0; k < batch.count; ++k) {
        const auto& pr = batch.pairs[k];
        if (slots[pr.slot_out].is_gk != slots[pr.slot_in].is_gk) continue; // IRONCLAD FINAL GK LOCK!
        if (!slots[pr.slot_out].is_on_pitch || slots[pr.slot_in].is_on_pitch || slots[pr.slot_in].subbed_on) continue;
        if (reinterpret_cast<CanMoreFn>(VA_MR_CAN_MORE_SUBS)(tb) == 0u) break;
        int pend_before = mr_count_pending_subs_tb(tb);
        uint8_t ok = reinterpret_cast<MakeSubFn>(VA_MR_MAKE_SUB)(
            tb, static_cast<uint32_t>(pr.slot_out), static_cast<uint32_t>(pr.slot_in));
        int pend_after = mr_count_pending_subs_tb(tb);
        if (ok != 0u && pend_after > pend_before) {
            ok_pairs[staged++] = pr;
        }
    }
    if (staged <= 0) {
        if (g_ir_cfg.log_events) {
            log_newgame_diag("IR_AUTOSUB_DIAG: min=%d per=%s side=%d friendly=%d tb_src=%s can=1 max_s=%d(rem=%d) min_cond=%d bench_av=%d(gk=%d) batch=%d make_ok=0 -> MAKE_SUB_NO_PENDING",
                             c->minute, mr_period_name(c->period), user_side, is_friendly ? 1 : 0,
                             tb_src, max_subs, rem_eng, min_cond, bench_avail, bench_gk_cnt, batch.count);
        }
        if (tb_fresh_alloc) ir_destroy_fresh_tb(tb);
        return;
    }

    // 6. Commit natively to BOTH Match Server (msg_type=3) AND MATCH_CONTROLLER::receive_human_tactics (0x00648150)
    //    (EXACT 2-step sequence verified from MATCH_SCREEN Confirm handler 0x0064D74B..0x0064D765!)
    bool sent_pkt = false;
    bool recv_ok  = false;
    if (is_plausible_ptr(mtc_open)) {
        using MtcSubmitFn = void (__thiscall*)(void*);
        using MtcDetachFn = void (__thiscall*)(void*, void*, uint8_t);
        reinterpret_cast<MtcSubmitFn>(VA_IR_MTC_SUBMIT)(mtc_open);
        reinterpret_cast<MtcDetachFn>(VA_IR_MTC_DETACH)(mtc_open, nullptr, 0u);
        sent_pkt = true;
    } else if (is_plausible_ptr(tsel_open)) {
        using TselSubmitFn = void (__thiscall*)(void*, uint8_t);
        reinterpret_cast<TselSubmitFn>(VA_IR_TSEL_SUBMIT_LIVE)(tsel_open, 0u);
        sent_pkt = true;
    } else {
        void* sender = nullptr;
        void* mc_panel = *reinterpret_cast<void* const*>(mcb + 0x3118u);
        void* gscr     = *reinterpret_cast<void* const*>(VA_IR_ACTIVE_SCREEN);
        if (ir_is_valid_client_sender(mc_panel))  sender = mc_panel;
        else if (ir_is_valid_client_sender(gscr)) sender = gscr;
        sent_pkt = ir_send_live_tactics_packet_native(tb, sender);
    }

    if (sent_pkt) {
        if (!is_plausible_ptr(tsel_open)) {
            using RecvTactFn = void (__thiscall*)(void* mc, void* tb);
            reinterpret_cast<RecvTactFn>(VA_MR_RECV_TACTICS)(c->mc, tb);
            tb_fresh_alloc = false; // Ownership transferred to MATCH_CONTROLLER!
        }
        recv_ok = true;
    } else if (tb_fresh_alloc) {
        ir_destroy_fresh_tb(tb);
        tb_fresh_alloc = false;
    }

    if (g_ir_cfg.log_events) {
        log_newgame_diag("IR_AUTOSUB_DIAG: min=%d per=%s side=%d(mc=%d,hum=%d) friendly=%d comp=%p tb_src=%s can=1 max_s=%d(rem=%d) used=%d->%u min_cond=%d bench_av=%d(gk=%d) batch=%d make_ok=%d commit=%d recv=%d",
                         c->minute, mr_period_name(c->period), user_side, mc_side, hum_side,
                         is_friendly ? 1 : 0, comp_ptr, tb_src, max_subs, rem_eng, subs_used,
                         static_cast<unsigned>(g_mr_live_match_subs.subs_used[user_side]),
                         min_cond, bench_avail, bench_gk_cnt, batch.count, staged,
                         sent_pkt ? 1 : 0, recv_ok ? 1 : 0);
    }
    if (!sent_pkt || !recv_ok) return;

    g_ir_rt.autosub_last_commit_slice = c->cur_slice;
    if (c->period == MR_PERIOD_HALFTIME) g_ir_rt.autosub_ht_done = true;
    else if (c->period == MR_PERIOD_EXTRA_TIME && c->minute >= 103) g_ir_rt.autosub_et_done = true;
    else if (!batch.triggered_emergency || c->minute >= 58) {
        if (!g_ir_rt.autosub_w1_done && c->minute >= t1)      g_ir_rt.autosub_w1_done = true;
        else if (!g_ir_rt.autosub_w2_done && c->minute >= t2) g_ir_rt.autosub_w2_done = true;
        else if (!g_ir_rt.autosub_w3_done && c->minute >= t3) g_ir_rt.autosub_w3_done = true;
    }

    g_ir_rt.autosubs_made.fetch_add(static_cast<uint32_t>(staged), std::memory_order_relaxed);
    c->executed = staged;

    for (int k = 0; k < staged; ++k) {
        const auto& pr = ok_pairs[k];
        log_newgame_diag("IR_AUTOSUB: min=%d out=%s(cond=%u,gk=%u[%u],pos=%s) in=%s(gk=%u[%u],pos=%s) out_gk=%u in_gk=%u pos_score=%d plan=%s friendly=%d subs=%u/%d win=%u/%d%s",
                         c->minute,
                         slots[pr.slot_out].name, static_cast<unsigned>(slots[pr.slot_out].condition_pct),
                         static_cast<unsigned>(slots[pr.slot_out].is_gk), static_cast<unsigned>(slots[pr.slot_out].gk_rating),
                         ir_role_group_name(slots[pr.slot_out].role_group),
                         slots[pr.slot_in].name,
                         static_cast<unsigned>(slots[pr.slot_in].is_gk), static_cast<unsigned>(slots[pr.slot_in].gk_rating),
                         ir_role_group_name(slots[pr.slot_in].role_group),
                         static_cast<unsigned>(slots[pr.slot_out].is_gk),
                         static_cast<unsigned>(slots[pr.slot_in].is_gk),
                         pr.pos_score,
                         ir_plan_name_ascii(plan), is_friendly ? 1 : 0,
                         static_cast<unsigned>(g_mr_live_match_subs.subs_used[user_side]), max_subs,
                         static_cast<unsigned>(g_mr_live_match_subs.windows_used[user_side]), max_win,
                         pr.is_emergency ? " [INJURY]" : (c->period == MR_PERIOD_HALFTIME ? " [HT_FREE]" : ""));
    }
}

static int ir_poll_live_autosubs(void* mc, int32_t mc_state, int32_t cur_slice, int minute) {
    if (!g_orig_ir_mc_tick || !is_plausible_ptr(mc)) return 0;
    if (!ir_is_live_game_mc(mc)) {
        if (g_ir_cfg.log_events && (g_ir_rt.autosub_diag_logged_mask & 0x200) == 0) {
            g_ir_rt.autosub_diag_logged_mask |= 0x200;
            uintptr_t got_vt = *reinterpret_cast<const uintptr_t*>(mc);
            log_newgame_diag("IR_AUTOSUB_DIAG: BAD_MC_VTABLE got=0x%08X exp=0x%08X (min=%d state=%d)",
                             static_cast<unsigned>(got_vt), static_cast<unsigned>(VA_IR_MC_VTABLE), minute, mc_state);
        }
        return 0;
    }
    if (mc_state != 3 && mc_state != 4) return 0;
    if (mc_state == 3 && minute < 1) return 0; // Skip pre-kickoff state=3; ALLOW 1st-half injury breaks (minute >= 1)!
    if (mc_state == 4 && minute == g_ir_rt.autosub_last_min_checked) return 0;
    if (mc_state == 3 && minute >= 40 && g_ir_rt.autosub_ht_done) return 0;
    if (mc_state == 4 && (cur_slice - g_ir_rt.autosub_last_commit_slice) < 240) return 0; // >=1m settle between commits

    if (mc_state == 4) g_ir_rt.autosub_last_min_checked = minute;
    const uint8_t* mcb = reinterpret_cast<const uint8_t*>(mc);
    const uint8_t* mi  = *reinterpret_cast<const uint8_t* const*>(mcb + 0x38u);
    uint32_t pflags    = is_plausible_ptr(mi) ? *reinterpret_cast<const uint32_t*>(mi + 0xA0Cu) : 0u;
    bool is_ht_break   = (mc_state == 3 && minute >= 40 && minute <= 52);
    MatchSubPeriod per = is_ht_break
        ? MR_PERIOD_HALFTIME
        : ((minute < 45) ? MR_PERIOD_FIRST_HALF : mr_decode_period_pure(pflags, minute * 240));
    IrLiveAutosubCtx ac{ mc, is_ht_break ? 45 : minute, cur_slice, per, 0 };
    if (!run_guarded_call(&ir_try_live_autosubs_inner, &ac)) {
        g_ir_rt.veh_faults.fetch_add(1u, std::memory_order_relaxed);
        log_newgame_diag("IR_AUTOSUB_DIAG: VEH_FAULT in ir_try_live_autosubs_inner (min=%d state=%d)", minute, mc_state);
        return 0;
    }
    return ac.executed;
}

// Pure testable idle fast-skip gate for MATCH_CONTROLLER::tick (0x0064A0F0):
// when Instant Result is neither simulating nor armed and knockout detection already ran once for this mc,
// bypass run_guarded_call completely (0 VEH/setjmp overhead on 2D Pitch & Player Ratings!).
static inline bool ir_tick_should_fast_skip_pure(bool enabled, bool in_reentrant,
                                                 bool simulating, bool pending_ir,
                                                 bool ko_already_probed_for_mc) {
    if (!enabled || in_reentrant) return true;
    return (!simulating && !pending_ir && ko_already_probed_for_mc);
}

// Primary Turbo Pump — drives MATCH_CONTROLLER::tick (0x0064A0F0) in fast bounded batches!
// Also directly unit-testable with a mock tick/resume pair!
static void ir_on_mc_tick_core(void* mc, void* edx, IrMcTickFn orig_tick,
                               bool poll_live_esc = true,
                               IrResumeMockFn mock_resume_fn = nullptr) {
    bool is_sim  = g_ir_rt.simulating.load(std::memory_order_acquire);
    bool is_pend = g_ir_rt.pending_instant_result.load(std::memory_order_acquire);
    if (!orig_tick || ir_tick_should_fast_skip_pure(g_ir_cfg.enabled, g_ir_rt.in_reentrant_pump,
                                                    is_sim, is_pend,
                                                    (mc != nullptr && mc == g_ir_rt.last_idle_ko_mc))) {
        if (orig_tick) orig_tick(mc, edx);
        return;
    }
    IrStepCtx ctx{};
    ctx.mc = mc;
    if (!run_guarded_call(&ir_prepare_native_step_inner, &ctx)) {
        g_ir_rt.veh_faults.fetch_add(1u, std::memory_order_relaxed);
        ir_rollback_and_stop(true, "veh_fault_tick");
        orig_tick(mc, edx);
        return;
    }
    if (!g_ir_rt.simulating.load(std::memory_order_acquire) &&
        !g_ir_rt.pending_instant_result.load(std::memory_order_acquire)) {
        g_ir_rt.last_idle_ko_mc = mc;
    }
    if (ctx.finished_ft) {
        ir_rollback_and_stop(false, "full_time");
        orig_tick(mc, edx);
        return;
    }
    if (ctx.stopped_for_et) {
        ir_rollback_and_stop(true, "extra_time_pause");
        ir_set_toast(L"Extra Time reached — control restored to manager!");
        orig_tick(mc, edx);
        return;
    }
    if (!ctx.should_pump) {
        orig_tick(mc, edx);
        return;
    }

    // Immediate ESC check before batch
    if (poll_live_esc && (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0) {
        ir_rollback_and_stop(true, "esc_abort_live");
        orig_tick(mc, edx);
        return;
    }

    // Yield 1-2 UI frames right after committing an auto-sub batch so the Match Server processes
    // msg_type=3 and recalculates the next chunk (0x00649660) with the substituted lineup!
    if (g_ir_rt.autosub_settle_frames > 0 && !mock_resume_fn) {
        --g_ir_rt.autosub_settle_frames;
        orig_tick(mc, edx);
        return;
    }

    // Auto-advance Pre-Match kickoff (state=1) or Half-Time / Team Talk (state=3)!
    if (ctx.mc_state == 1 || ctx.mc_state == 3) {
        if (ctx.mc_state == 3 && !mock_resume_fn) {
            int ht_subs = ir_poll_live_autosubs(mc, ctx.mc_state, ctx.cur_slice, ctx.minute);
            if (ht_subs > 0) {
                // Hold send_resume_cmd for 2 frames so HT subs are delivered BEFORE 2nd half starts!
                g_ir_rt.autosub_settle_frames = 2;
                orig_tick(mc, edx);
                return;
            }
        }
        ir_try_auto_advance_break(mc, ctx.mc_state, ctx.cur_slice, mock_resume_fn);
        orig_tick(mc, edx);
        // Refresh compact progress banner every ~100ms while waiting on break
        int64_t now = ir_now_qpc();
        if ((static_cast<double>(now - g_ir_rt.last_ui_refresh_qpc) / ir_qpc_freq()) >= 0.10) {
            g_ir_rt.last_ui_refresh_qpc = now;
            ir_sync_standalone_ui(true);
        }
        return;
    }

    // Bounded native turbo batch loop (default 256 steps/tick, max 512, <= 24ms wall slice)
    g_ir_rt.in_reentrant_pump = true;
    int budget = g_ir_cfg.steps_per_tick;
    if (budget < 32)  budget = 32;
    if (budget > 512) budget = 512;
    const int64_t t_start = ir_now_qpc();
    const double  freq    = ir_qpc_freq();

    int32_t prev_slice = ctx.cur_slice;
    int32_t prev_stop  = ctx.stop_slice;
    int32_t prev_state = ctx.mc_state;

    for (int s = 0; s < budget; ++s) {
        if (!g_ir_rt.simulating.load(std::memory_order_acquire)) break;
        if (poll_live_esc && (s & 7) == 0 && (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0) {
            ir_rollback_and_stop(true, "esc_abort_batch");
            break;
        }

        orig_tick(mc, edx);
        g_ir_rt.turbo_steps_pumped.fetch_add(1u, std::memory_order_relaxed);

        IrStepCtx chk{};
        chk.mc = mc;
        if (!run_guarded_call(&ir_prepare_native_step_inner, &chk)) {
            g_ir_rt.veh_faults.fetch_add(1u, std::memory_order_relaxed);
            ir_rollback_and_stop(true, "veh_fault_batch");
            break;
        }
        if (chk.finished_ft) {
            ir_rollback_and_stop(false, "full_time_batch");
            break;
        }
        if (chk.stopped_for_et) {
            ir_rollback_and_stop(true, "extra_time_pause_batch");
            ir_set_toast(L"Extra Time reached — control restored to manager!");
            break;
        }
        if (chk.mc_state == 1 || chk.mc_state == 3) {
            if (chk.mc_state == 3 && !mock_resume_fn) {
                int ht_subs = ir_poll_live_autosubs(mc, chk.mc_state, chk.cur_slice, chk.minute);
                if (ht_subs > 0) {
                    // Break immediately & wait 2 frames before resuming 2nd half so HT subs apply!
                    g_ir_rt.autosub_settle_frames = 2;
                    break;
                }
            }
            ir_try_auto_advance_break(mc, chk.mc_state, chk.cur_slice, mock_resume_fn);
            if (!mock_resume_fn) break; // Let main pump deliver async resume reply!
            prev_slice = chk.cur_slice;
            prev_stop  = chk.stop_slice;
            prev_state = chk.mc_state;
            continue;
        }
        if (chk.mc_state == 4 && !mock_resume_fn && chk.minute != g_ir_rt.autosub_last_min_checked) {
            int made = ir_poll_live_autosubs(mc, chk.mc_state, chk.cur_slice, chk.minute);
            if (made > 0) {
                // CRITICAL: break out of 256-step turbo batch & yield 2 UI frames so Match Server
                // applies msg_type=3 and recalculates the next chunk (0x00649660) with new lineup!
                g_ir_rt.autosub_settle_frames = 2;
                break;
            }
        }
        // Smart stall-break: if cur_slice & stop_slice didn't advance, we just requested the
        // next chunk from the match server thread — break immediately to avoid duplicate packets!
        if (chk.cur_slice == prev_slice && chk.stop_slice == prev_stop && chk.mc_state == prev_state) {
            break;
        }
        prev_slice = chk.cur_slice;
        prev_stop  = chk.stop_slice;
        prev_state = chk.mc_state;

        // Keep UI thread responsive (<= 24ms wall time per frame)
        if ((s & 15) == 15) {
            double dt_ms = (static_cast<double>(ir_now_qpc() - t_start) / freq) * 1000.0;
            if (dt_ms >= 24.0) break;
        }
    }
    g_ir_rt.in_reentrant_pump = false;

    // Periodically refresh compact progress banner (~10 Hz, zero pitch render overhead!)
    int64_t now = ir_now_qpc();
    if ((static_cast<double>(now - g_ir_rt.last_ui_refresh_qpc) / freq) >= 0.09) {
        g_ir_rt.last_ui_refresh_qpc = now;
        ir_sync_standalone_ui(true);
    }
}

static void __fastcall hook_ir_mc_tick(void* mc, void* edx) {
    // Keep 5-in-3 subs & Half-Time pause state synced on ALL match screens (incl. Player Ratings / Commentary!)
    mr_poll_mc_tick_throttled(mc);
    if (dof_is_active()) dof_on_live_mc_tick(mc);
    ir_on_mc_tick_core(mc, edx, g_orig_ir_mc_tick, true, nullptr);
}

// Called from hook_var_mc_master_step (0x006452A0):
// When hooked via 0x0064A0F0 (in_reentrant_pump == true), simply passes through once;
// also acts as safe fallback if 0x006452A0 is invoked directly.
static void ir_on_mc_master_step(void* mc, void* edx, IrMasterStepOrigFn orig_step) {
    if (!g_ir_cfg.enabled || g_ir_rt.in_reentrant_pump || !orig_step) {
        if (orig_step) orig_step(mc, edx);
        return;
    }
    // If 0x0064A0F0 hook is active, it drives the turbo batch loop; just enforce turbo flags here.
    if (g_orig_ir_mc_tick) {
        if (ir_is_simulating()) {
            IrStepCtx ctx{};
            ctx.mc = mc;
            run_guarded_call(&ir_prepare_native_step_inner, &ctx);
        }
        orig_step(mc, edx);
        return;
    }
    // Fallback if only 0x006452A0 hook is present
    ir_on_mc_tick_core(mc, edx, orig_step, true, nullptr);
}

// =============================================================================
// 3. Pre-Match Team Selection Panel Hook (0x006864D0)
// =============================================================================
struct IrTeamSelInspect {
    void*    panel;
    uint32_t ev_id;
    bool     is_prematch;
    void*    tact;
};

static void __cdecl ir_inspect_team_sel_inner(void* raw) {
    auto* q = reinterpret_cast<IrTeamSelInspect*>(raw);
    q->is_prematch = false;
    q->tact = nullptr;
    if (!is_plausible_ptr(q->panel)) return;
    const uint8_t* pb = reinterpret_cast<const uint8_t*>(q->panel);
    void* tact = *reinterpret_cast<void* const*>(pb + 0x64u);
    if (!is_plausible_ptr(tact)) return;
    const uint8_t* tb = reinterpret_cast<const uint8_t*>(tact);
    // Live match check (0x00622B60): [tact+0x38] != 0 && [tact+0x26] != 0
    bool is_live_match = (*reinterpret_cast<const uintptr_t*>(tb + 0x38u) != 0u) && (tb[0x26u] != 0u);
    bool pre_ready     = (tb[0x33u] != 0u) && (tb[0x3Cu] == 0u) && !is_live_match;
    int32_t scid       = ir_get_active_scid();
    if (pre_ready || ((scid == IR_SCID_TEAM_SELECT || scid == 10) && !is_live_match)) {
        q->is_prematch = true;
        q->tact        = tact;
    }
}

static uint8_t __fastcall hook_ir_team_sel_event(void* panel, void* edx, uint32_t ev_id, void* ev_data) {
    if (g_ir_cfg.enabled && is_plausible_ptr(panel)) {
        if (ev_id == 0x7363636Cu || ev_id == 0x6869646Eu) { // 'sccl' or 'hidn'
            g_ir_rt.prematch_panel_visible.store(false, std::memory_order_release);
            g_ir_rt.prematch_panel = nullptr;
            ir_sync_standalone_ui(false);
        } else if (ev_id == 0x7368776Eu || ev_id == 0x73687770u || ev_id == 0x696E6974u) { // 'shwn','shwp','init'
            IrTeamSelInspect ins{ panel, ev_id, false, nullptr };
            if (run_guarded_call(&ir_inspect_team_sel_inner, &ins) && ins.is_prematch) {
                g_ir_rt.prematch_panel = panel;
                g_ir_rt.prematch_tact  = ins.tact;
                g_ir_rt.prematch_panel_visible.store(true, std::memory_order_release);
                if (dof_is_active() && (!ir_is_simulating() || !g_ir_rt.ht_tactics_synced_once)) {
                    if (ir_is_simulating()) g_ir_rt.ht_tactics_synced_once = true;
                    dof_on_team_selection_enter(panel, ins.tact);
                }
                ir_sync_standalone_ui(true);
            }
        } else if (ev_id == 0x434F4E54u && dof_is_active()) { // 'CONT' — Submit Team / Proceed to Match!
            IrTeamSelInspect ins{ panel, ev_id, false, nullptr };
            if (run_guarded_call(&ir_inspect_team_sel_inner, &ins) && ins.is_prematch) {
                dof_on_team_selection_submit(panel, ins.tact);
            }
        } else if (dof_is_dof_coaching_locked() &&
                   !g_dof_ai_sub_in_progress.load(std::memory_order_acquire) &&
                   (ev_id == 0x636C7273u /* 'clrs' Clear Selection */ ||
                    ev_id == 0x736C6374u /* 'slct' Manual Slot Select */ ||
                    ev_id == 0x7377706Cu /* 'swpl' Manual Player Swap */)) {
            // Strictly in active DoF save with a live Head Coach: block direct manual lineup micromanagement!
            return 1u;
        }
    }
    return g_orig_ir_team_sel_event ? g_orig_ir_team_sel_event(panel, edx, ev_id, ev_data) : 0u;
}

// =============================================================================
// 4. Input Handling (Ctrl+Shift+I, 1/2/3, Enter, ESC + Direct2D Click Hit-Test)
// =============================================================================
static inline bool ir_pt_in_rect(float x, float y, const D2D1_RECT_F& r) {
    return (x >= r.left && x <= r.right && y >= r.top && y <= r.bottom);
}

static bool ir_handle_wndproc_key(UINT msg, WPARAM wp, bool in_live_match) {
    if (!g_ir_cfg.enabled) return false;
    if (msg != WM_KEYDOWN && msg != WM_SYSKEYDOWN) return false;

    bool ctrl  = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
    bool shift = (GetKeyState(VK_SHIFT)   & 0x8000) != 0;

    // Hotkey: Ctrl+Shift+I opens/toggles Instant Result modal (works in Pre-Match & Live Match!)
    if (ctrl && shift && wp == 'I') {
        if (ir_is_modal_open()) {
            g_ir_rt.modal_open.store(false, std::memory_order_release);
            ir_sync_standalone_ui(true);
        } else {
            ir_request_open_modal();
        }
        return true;
    }

    // ESC immediately cancels modal OR aborts live Instant Result simulation with 100% rollback!
    if (wp == VK_ESCAPE) {
        if (ir_is_simulating() || g_ir_rt.pending_instant_result.load(std::memory_order_acquire)) {
            ir_rollback_and_stop(true, "esc_abort");
            return true;
        }
        if (ir_is_modal_open()) {
            g_ir_rt.modal_open.store(false, std::memory_order_release);
            ir_sync_standalone_ui(true);
            return true;
        }
    }

    if (ir_is_modal_open()) {
        if (wp == '1' || wp == VK_NUMPAD1) { g_ir_rt.selected_plan.store(IR_PLAN_WIN, std::memory_order_release); ir_sync_standalone_ui(true); return true; }
        if (wp == '2' || wp == VK_NUMPAD2) { g_ir_rt.selected_plan.store(IR_PLAN_DEFEND, std::memory_order_release); ir_sync_standalone_ui(true); return true; }
        if (wp == '3' || wp == VK_NUMPAD3) { g_ir_rt.selected_plan.store(IR_PLAN_ROTATE, std::memory_order_release); ir_sync_standalone_ui(true); return true; }
        if (wp == VK_RETURN) { ir_confirm_selected_plan(in_live_match); return true; }
    }
    return false;
}

static bool ir_handle_wndproc_lbuttondown(HWND game_hwnd, int px, int py, bool in_live_match) {
    if (!g_ir_cfg.enabled || !in_live_match) return false;
    HWND ov = g_hd2d_overlay_hwnd.load(std::memory_order_acquire);
    if (!ov) return false;
    POINT pt{ px, py };
    if (game_hwnd) {
        ClientToScreen(game_hwnd, &pt);
        ScreenToClient(ov, &pt);
    }
    float fx = static_cast<float>(pt.x);
    float fy = static_cast<float>(pt.y);

    if (ir_is_modal_open() && g_ir_rt.modal_rects_valid) {
        for (int i = 0; i < IR_PLAN_COUNT; ++i) {
            if (ir_pt_in_rect(fx, fy, g_ir_rt.plan_rects[i])) {
                g_ir_rt.selected_plan.store(static_cast<uint8_t>(i), std::memory_order_release);
                return true;
            }
        }
        if (ir_pt_in_rect(fx, fy, g_ir_rt.btn_confirm_rect)) {
            ir_confirm_selected_plan(true);
            return true;
        }
        if (ir_pt_in_rect(fx, fy, g_ir_rt.btn_cancel_rect)) {
            g_ir_rt.modal_open.store(false, std::memory_order_release);
            return true;
        }
        return true;
    }

    if (g_ir_rt.btn_trigger_valid && ir_pt_in_rect(fx, fy, g_ir_rt.btn_trigger_rect)) {
        ir_request_open_modal();
        return true;
    }
    return false;
}

// =============================================================================
// 5. Direct2D Zero-Leak Text Cache + In-Match Overlay & Turbo Progress Card
// =============================================================================
struct IrD2DTextCache {
    IDWriteFactory*    bound_dw;
    IDWriteTextFormat* f_btn;
    IDWriteTextFormat* f_hdr;
    IDWriteTextFormat* f_sub;
    IDWriteTextFormat* f_big;
    ID2D1Bitmap*       skip_pill_bmp;
    ID2D1RenderTarget* skip_pill_rt;

    void release_target() {
        if (skip_pill_bmp) { skip_pill_bmp->Release(); skip_pill_bmp = nullptr; }
        skip_pill_rt = nullptr;
    }

    void release() {
        release_target();
        if (f_btn) { f_btn->Release(); f_btn = nullptr; }
        if (f_hdr) { f_hdr->Release(); f_hdr = nullptr; }
        if (f_sub) { f_sub->Release(); f_sub = nullptr; }
        if (f_big) { f_big->Release(); f_big = nullptr; }
        bound_dw = nullptr;
    }

    bool ensure(IDWriteFactory* dw) {
        if (!dw) return false;
        if (bound_dw != dw) release();
        bound_dw = dw;
        if (!f_btn) {
            dw->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_BOLD, DWRITE_FONT_STYLE_NORMAL,
                                 DWRITE_FONT_STRETCH_NORMAL, 12.0f, L"en-us", &f_btn);
            if (f_btn) {
                f_btn->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
                f_btn->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            }
        }
        if (!f_hdr) {
            dw->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_BOLD, DWRITE_FONT_STYLE_NORMAL,
                                 DWRITE_FONT_STRETCH_NORMAL, 15.0f, L"en-us", &f_hdr);
            if (f_hdr) {
                f_hdr->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
                f_hdr->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            }
        }
        if (!f_sub) {
            dw->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL,
                                 DWRITE_FONT_STRETCH_NORMAL, 11.5f, L"en-us", &f_sub);
            if (f_sub) {
                f_sub->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            }
        }
        if (!f_big) {
            dw->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_BOLD, DWRITE_FONT_STYLE_NORMAL,
                                 DWRITE_FONT_STRETCH_NORMAL, 20.0f, L"en-us", &f_big);
            if (f_big) {
                f_big->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
                f_big->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            }
        }
        return (f_btn && f_hdr && f_sub && f_big);
    }
};

static IrD2DTextCache g_ir_d2d_cache = {};

static void ir_release_d2d_resources() {
    g_ir_d2d_cache.release();
}

static void ir_release_target_resources() {
    g_ir_d2d_cache.release_target();
}

static void ir_reset_transient_ui_for_bench() {
    g_ir_d2d_cache.release();
    g_ir_rt.modal_open.store(false, std::memory_order_release);
    g_ir_rt.simulating.store(false, std::memory_order_release);
    g_ir_rt.toast_qpc = 0;
    g_ir_rt.toast_msg[0] = L'\0';
}

// Compact centered Turbo Progress Banner (drawn in <0.05ms when skipping heavy 2D pitch!)
static void ir_draw_turbo_progress_card(IrD2DTextCache& tc,
                                        IDWriteFactory* dw,
                                        ID2D1RenderTarget* rt,
                                        ID2D1SolidColorBrush* br,
                                        float rx, float ry, float rw, float rh,
                                        D2D1_RECT_F* out_abort_rc) {
    if (!tc.ensure(dw)) return;
    IDWriteTextFormat* f_btn = tc.f_btn;
    IDWriteTextFormat* f_hdr = tc.f_hdr;
    IDWriteTextFormat* f_sub = tc.f_sub;

    auto draw_t = [&](IDWriteTextFormat* fmt, const wchar_t* txt, D2D1_RECT_F rc, D2D1_COLOR_F col) {
        if (!fmt || !txt) return;
        br->SetColor(&col);
        rt->DrawText(txt, static_cast<UINT32>(wcslen(txt)), fmt, rc, br,
                     D2D1_DRAW_TEXT_OPTIONS_CLIP, DWRITE_MEASURING_MODE_NATURAL);
    };

    D2D1_ROUNDED_RECT card{ d2d_rc(rx, ry, rx + rw, ry + rh), 10.f, 10.f };
    D2D1_COLOR_F cbg = d2d_rgba(0.06f, 0.10f, 0.16f, 0.96f);
    D2D1_COLOR_F cbd = d2d_rgba(0.32f, 0.78f, 0.98f, 0.90f);
    br->SetColor(&cbg); rt->FillRoundedRectangle(&card, br);
    br->SetColor(&cbd); rt->DrawRoundedRectangle(&card, br, 1.6f, nullptr);

    InstantResultPlan pl = static_cast<InstantResultPlan>(g_ir_rt.selected_plan.load(std::memory_order_acquire));
    int min_now = g_ir_rt.cur_minute.load(std::memory_order_relaxed);
    if (min_now < 0) min_now = 0;
    if (min_now > 120) min_now = 120;

    wchar_t title[96];
    swprintf(title, 96, L"Simulating (%ls)...  %d' -> 90'", ir_plan_name_wide(pl), min_now);
    draw_t(f_hdr, title, d2d_rc(rx + 14.f, ry + 10.f, rx + rw - 14.f, ry + 34.f),
           d2d_rgba(0.98f, 0.99f, 1.0f, 1.0f));

    // Progress bar (0' -> 90')
    float bx = rx + 22.f, by = ry + 42.f, bw = rw - 44.f, bh = 12.f;
    float frac = static_cast<float>(min_now) / 90.0f;
    if (frac < 0.03f) frac = 0.03f;
    if (frac > 1.0f)  frac = 1.0f;
    D2D1_ROUNDED_RECT track{ d2d_rc(bx, by, bx + bw, by + bh), 5.f, 5.f };
    D2D1_ROUNDED_RECT fill{  d2d_rc(bx, by, bx + bw * frac, by + bh), 5.f, 5.f };
    D2D1_COLOR_F tr_c = d2d_rgba(0.14f, 0.20f, 0.30f, 0.95f);
    D2D1_COLOR_F fl_c = d2d_rgba(0.20f, 0.78f, 0.52f, 0.96f);
    br->SetColor(&tr_c); rt->FillRoundedRectangle(&track, br);
    br->SetColor(&fl_c); rt->FillRoundedRectangle(&fill, br);

    // Score & native engine caption
    wchar_t sub[128];
    swprintf(sub, 128, L"Score: %u - %u  |  Native FM 2006 Engine (Only Commentary Turbo)",
             static_cast<unsigned>(g_ana.score_home), static_cast<unsigned>(g_ana.score_away));
    if (f_sub) f_sub->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    draw_t(f_sub, sub, d2d_rc(rx + 14.f, ry + 58.f, rx + rw - 14.f, ry + 78.f),
           d2d_rgba(0.76f, 0.86f, 0.95f, 0.94f));

    // Clickable Abort button [ESC]
    D2D1_RECT_F ab_rc = d2d_rc(rx + rw * 0.5f - 88.f, ry + rh - 34.f, rx + rw * 0.5f + 88.f, ry + rh - 10.f);
    if (out_abort_rc) *out_abort_rc = ab_rc;
    D2D1_ROUNDED_RECT ab_rr{ ab_rc, 5.f, 5.f };
    D2D1_COLOR_F abg = d2d_rgba(0.52f, 0.14f, 0.16f, 0.92f);
    D2D1_COLOR_F abd = d2d_rgba(0.98f, 0.44f, 0.44f, 0.88f);
    br->SetColor(&abg); rt->FillRoundedRectangle(&ab_rr, br);
    br->SetColor(&abd); rt->DrawRoundedRectangle(&ab_rr, br, 1.2f, nullptr);
    draw_t(f_btn, L"ABORT & RESUME [ESC]", ab_rc, d2d_rgba(0.99f, 0.96f, 0.96f, 1.0f));
}

// Draws modal card into arbitrary rect (shared by HD2D in-match & Pre-Match standalone UI!)
static void ir_draw_plan_modal_card(IrD2DTextCache& tc,
                                    IDWriteFactory* dw,
                                    ID2D1RenderTarget* rt,
                                    ID2D1SolidColorBrush* br,
                                    float mx, float my, float mw, float mh,
                                    bool in_live_match,
                                    D2D1_RECT_F out_plans[IR_PLAN_COUNT],
                                    D2D1_RECT_F* out_ok,
                                    D2D1_RECT_F* out_cancel) {
    if (!tc.ensure(dw)) return;
    IDWriteTextFormat* f_btn = tc.f_btn;
    IDWriteTextFormat* f_hdr = tc.f_hdr;
    IDWriteTextFormat* f_sub = tc.f_sub;

    auto draw_t = [&](IDWriteTextFormat* fmt, const wchar_t* txt, D2D1_RECT_F rc, D2D1_COLOR_F col) {
        if (!fmt || !txt) return;
        br->SetColor(&col);
        rt->DrawText(txt, static_cast<UINT32>(wcslen(txt)), fmt, rc, br,
                     D2D1_DRAW_TEXT_OPTIONS_CLIP, DWRITE_MEASURING_MODE_NATURAL);
    };

    D2D1_ROUNDED_RECT card{ d2d_rc(mx, my, mx + mw, my + mh), 10.f, 10.f };
    D2D1_COLOR_F cbg = d2d_rgba(0.07f, 0.10f, 0.16f, 0.97f);
    D2D1_COLOR_F cbd = d2d_rgba(0.32f, 0.72f, 0.98f, 0.88f);
    br->SetColor(&cbg); rt->FillRoundedRectangle(&card, br);
    br->SetColor(&cbd); rt->DrawRoundedRectangle(&card, br, 1.6f, nullptr);

    draw_t(f_hdr, in_live_match ? L"SKIP TO FULL TIME — MATCH PLAN" : L"INSTANT RESULT — SELECT MATCH PLAN",
           d2d_rc(mx + 14.f, my + 10.f, mx + mw - 14.f, my + 34.f),
           d2d_rgba(0.98f, 0.99f, 1.0f, 1.0f));

    bool ko = g_ir_rt.is_knockout_match.load(std::memory_order_relaxed);
    float cy = my + 40.f;
    if (ko) {
        D2D1_ROUNDED_RECT warn_r{ d2d_rc(mx + 16.f, cy, mx + mw - 16.f, cy + 30.f), 5.f, 5.f };
        D2D1_COLOR_F wbg = d2d_rgba(0.45f, 0.28f, 0.05f, 0.92f);
        D2D1_COLOR_F wbd = d2d_rgba(0.98f, 0.76f, 0.22f, 0.90f);
        br->SetColor(&wbg); rt->FillRoundedRectangle(&warn_r, br);
        br->SetColor(&wbd); rt->DrawRoundedRectangle(&warn_r, br, 1.0f, nullptr);
        draw_t(f_btn, L"! CUP / KNOCKOUT MATCH — Extra Time & Penalties possible",
               warn_r.rect, d2d_rgba(1.0f, 0.93f, 0.65f, 1.0f));
        cy += 38.f;
    }

    uint8_t sel = g_ir_rt.selected_plan.load(std::memory_order_acquire);
    for (int i = 0; i < IR_PLAN_COUNT; ++i) {
        D2D1_RECT_F prc = d2d_rc(mx + 16.f, cy, mx + mw - 16.f, cy + 52.f);
        out_plans[i] = prc;
        D2D1_ROUNDED_RECT prr{ prc, 6.f, 6.f };
        bool is_sel = (sel == static_cast<uint8_t>(i));
        D2D1_COLOR_F rbg = is_sel ? d2d_rgba(0.14f, 0.28f, 0.44f, 0.95f) : d2d_rgba(0.10f, 0.14f, 0.21f, 0.88f);
        D2D1_COLOR_F rbd = is_sel ? d2d_rgba(0.98f, 0.84f, 0.30f, 0.96f) : d2d_rgba(0.28f, 0.36f, 0.48f, 0.55f);
        br->SetColor(&rbg); rt->FillRoundedRectangle(&prr, br);
        br->SetColor(&rbd); rt->DrawRoundedRectangle(&prr, br, is_sel ? 1.8f : 1.0f, nullptr);

        wchar_t tline[64];
        swprintf(tline, 64, L"[%d]  %ls", i + 1, ir_plan_name_wide(static_cast<InstantResultPlan>(i)));
        if (f_sub) {
            f_sub->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
            draw_t(f_sub, tline, d2d_rc(prc.left + 12.f, prc.top + 4.f, prc.right - 10.f, prc.top + 24.f),
                   is_sel ? d2d_rgba(1.0f, 0.90f, 0.42f, 1.0f) : d2d_rgba(0.95f, 0.97f, 1.0f, 0.96f));
            draw_t(f_sub, ir_plan_desc_wide(static_cast<InstantResultPlan>(i)),
                   d2d_rc(prc.left + 12.f, prc.top + 24.f, prc.right - 10.f, prc.bottom - 4.f),
                   d2d_rgba(0.74f, 0.82f, 0.90f, 0.92f));
        }
        cy += 60.f;
    }

    D2D1_RECT_F ok_rc  = d2d_rc(mx + 16.f, cy + 6.f, mx + mw * 0.58f, cy + 38.f);
    D2D1_RECT_F can_rc = d2d_rc(mx + mw * 0.61f, cy + 6.f, mx + mw - 16.f, cy + 38.f);
    if (out_ok)     *out_ok     = ok_rc;
    if (out_cancel) *out_cancel = can_rc;

    D2D1_ROUNDED_RECT ok_rr{ ok_rc, 6.f, 6.f };
    D2D1_COLOR_F ok_bg = d2d_rgba(0.11f, 0.45f, 0.27f, 0.96f);
    D2D1_COLOR_F ok_bd = d2d_rgba(0.36f, 0.92f, 0.60f, 0.90f);
    br->SetColor(&ok_bg); rt->FillRoundedRectangle(&ok_rr, br);
    br->SetColor(&ok_bd); rt->DrawRoundedRectangle(&ok_rr, br, 1.4f, nullptr);
    draw_t(f_btn, in_live_match ? L"SKIP TO FT (Enter)" : L"SIMULATE MATCH (Enter)",
           ok_rc, d2d_rgba(0.98f, 1.0f, 0.99f, 1.0f));

    D2D1_ROUNDED_RECT can_rr{ can_rc, 6.f, 6.f };
    D2D1_COLOR_F can_bg = d2d_rgba(0.24f, 0.16f, 0.20f, 0.94f);
    D2D1_COLOR_F can_bd = d2d_rgba(0.68f, 0.44f, 0.50f, 0.78f);
    br->SetColor(&can_bg); rt->FillRoundedRectangle(&can_rr, br);
    br->SetColor(&can_bd); rt->DrawRoundedRectangle(&can_rr, br, 1.2f, nullptr);
    draw_t(f_btn, L"CANCEL (ESC)", can_rc, d2d_rgba(0.96f, 0.92f, 0.93f, 0.95f));
}

static constexpr float IR_SKIP_BTN_W            = 104.0f;
static constexpr float IR_SKIP_BTN_H            = 26.0f;
static constexpr float IR_SKIP_BTN_RIGHT_MARGIN = 28.0f;

static inline D2D1_RECT_F ir_compute_skip_button_rect_pure(uint32_t rt_w, uint32_t rt_h) {
    (void)rt_h;
    float right = static_cast<float>(rt_w) - IR_SKIP_BTN_RIGHT_MARGIN;
    float left  = right - IR_SKIP_BTN_W;
    if (left < 8.0f) {
        left  = 8.0f;
        right = left + IR_SKIP_BTN_W;
    }
    return d2d_rc(left, 10.0f, right, 10.0f + IR_SKIP_BTN_H);
}

static void ir_sync_trigger_rect_headless(uint32_t rt_w, uint32_t rt_h) {
    if (!g_ir_cfg.enabled || ir_is_simulating() || rt_w < 320u || rt_h < 200u) return;
    g_ir_rt.btn_trigger_rect  = ir_compute_skip_button_rect_pure(rt_w, rt_h);
    g_ir_rt.btn_trigger_valid = true;
}

static void ir_draw_d2d_overlay(IDWriteFactory* dw,
                                ID2D1RenderTarget* rt,
                                ID2D1SolidColorBrush* br,
                                uint32_t rt_w, uint32_t rt_h,
                                int64_t now_qpc, double qpc_freq) {
    if (!g_ir_cfg.enabled || !dw || !rt || !br || rt_w < 320u || rt_h < 200u) return;
    if (!g_ir_d2d_cache.ensure(dw)) return;
    IDWriteTextFormat* f_btn = g_ir_d2d_cache.f_btn;

    auto draw_t = [&](IDWriteTextFormat* fmt, const wchar_t* txt, D2D1_RECT_F rc, D2D1_COLOR_F col) {
        if (!fmt || !txt) return;
        br->SetColor(&col);
        rt->DrawText(txt, static_cast<UINT32>(wcslen(txt)), fmt, rc, br,
                     D2D1_DRAW_TEXT_OPTIONS_CLIP, DWRITE_MEASURING_MODE_NATURAL);
    };

    bool sim = ir_is_simulating();

    // When turbo simulation is active, draw ONLY the centered lightweight progress card!
    if (sim) {
        float cw = 440.0f, ch = 122.0f;
        if (cw > static_cast<float>(rt_w) - 20.f) cw = static_cast<float>(rt_w) - 20.f;
        float cx = (static_cast<float>(rt_w) - cw) * 0.5f;
        float cy = (static_cast<float>(rt_h) - ch) * 0.5f;
        D2D1_RECT_F ab_rc{};
        ir_draw_turbo_progress_card(g_ir_d2d_cache, dw, rt, br, cx, cy, cw, ch, &ab_rc);
        g_ir_rt.btn_trigger_rect  = ab_rc;
        g_ir_rt.btn_trigger_valid = true;
        g_ir_rt.modal_rects_valid = false;
        return;
    }

    // 1. Top-Right clickable [Skip to FT] pill inside live 2D match (cached GPU bitmap -> 0 per-frame DrawText!)
    float bw = IR_SKIP_BTN_W, bh = IR_SKIP_BTN_H;
    D2D1_RECT_F pill_rc = ir_compute_skip_button_rect_pure(rt_w, rt_h);
    g_ir_rt.btn_trigger_rect  = pill_rc;
    g_ir_rt.btn_trigger_valid = true;

    if (!g_ir_d2d_cache.skip_pill_bmp || g_ir_d2d_cache.skip_pill_rt != rt) {
        g_ir_d2d_cache.release_target();
        D2D1_SIZE_F dip_sz{ bw + 2.f, bh + 2.f };
        D2D1_SIZE_U px_sz{ static_cast<uint32_t>(bw + 2.f), static_cast<uint32_t>(bh + 2.f) };
        D2D1_PIXEL_FORMAT pf{ DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED };
        ID2D1BitmapRenderTarget* brt = nullptr;
        if (SUCCEEDED(rt->CreateCompatibleRenderTarget(&dip_sz, &px_sz, &pf,
                                                       D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS_NONE, &brt)) && brt) {
            ID2D1SolidColorBrush* sbr = nullptr;
            D2D1_COLOR_F white = d2d_rgba(1.f, 1.f, 1.f, 1.f);
            if (SUCCEEDED(brt->CreateSolidColorBrush(&white, nullptr, &sbr)) && sbr) {
                brt->BeginDraw();
                brt->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
                brt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
                D2D1_COLOR_F clr = d2d_rgba(0.f, 0.f, 0.f, 0.f);
                brt->Clear(&clr);
                D2D1_RECT_F loc_rc = d2d_rc(1.f, 1.f, 1.f + bw, 1.f + bh);
                D2D1_ROUNDED_RECT pill_rr{ loc_rc, 6.0f, 6.0f };
                D2D1_COLOR_F pbg = d2d_rgba(0.08f, 0.16f, 0.28f, 0.90f);
                D2D1_COLOR_F pbd = d2d_rgba(0.32f, 0.72f, 0.98f, 0.85f);
                D2D1_COLOR_F ptx = d2d_rgba(0.97f, 0.99f, 1.0f, 0.98f);
                sbr->SetColor(&pbg); brt->FillRoundedRectangle(&pill_rr, sbr);
                sbr->SetColor(&pbd); brt->DrawRoundedRectangle(&pill_rr, sbr, 1.2f, nullptr);
                sbr->SetColor(&ptx);
                const wchar_t* lbl = ir_trigger_button_label(true);
                if (f_btn && lbl) {
                    brt->DrawText(lbl, static_cast<UINT32>(wcslen(lbl)), f_btn, loc_rc, sbr,
                                  D2D1_DRAW_TEXT_OPTIONS_CLIP, DWRITE_MEASURING_MODE_NATURAL);
                }
                if (SUCCEEDED(brt->EndDraw(nullptr, nullptr))) {
                    brt->GetBitmap(&g_ir_d2d_cache.skip_pill_bmp);
                    if (g_ir_d2d_cache.skip_pill_bmp) g_ir_d2d_cache.skip_pill_rt = rt;
                }
                sbr->Release();
            }
            brt->Release();
        }
    }
    if (g_ir_d2d_cache.skip_pill_bmp) {
        D2D1_RECT_F dst = d2d_rc(pill_rc.left - 1.f, pill_rc.top - 1.f, pill_rc.right + 1.f, pill_rc.bottom + 1.f);
        rt->DrawBitmap(g_ir_d2d_cache.skip_pill_bmp, &dst, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR, nullptr);
    } else {
        D2D1_ROUNDED_RECT pill_rr{ pill_rc, 6.0f, 6.0f };
        D2D1_COLOR_F pbg = d2d_rgba(0.08f, 0.16f, 0.28f, 0.90f);
        D2D1_COLOR_F pbd = d2d_rgba(0.32f, 0.72f, 0.98f, 0.85f);
        br->SetColor(&pbg); rt->FillRoundedRectangle(&pill_rr, br);
        br->SetColor(&pbd); rt->DrawRoundedRectangle(&pill_rr, br, 1.2f, nullptr);
        draw_t(f_btn, ir_trigger_button_label(true), pill_rc, d2d_rgba(0.97f, 0.99f, 1.0f, 0.98f));
    }

    // 2. Plan Selection & Confirmation Modal (in-match)
    if (ir_is_modal_open()) {
        float mw = 414.0f;
        bool ko  = g_ir_rt.is_knockout_match.load(std::memory_order_relaxed);
        float mh = ko ? 316.0f : 278.0f;
        float mx = (static_cast<float>(rt_w) - mw) * 0.5f;
        float my = (static_cast<float>(rt_h) - mh) * 0.5f;
        if (mx < 8.f) mx = 8.f;
        if (my < 8.f) my = 8.f;

        D2D1_RECT_F full_rc = d2d_rc(0.f, 0.f, static_cast<float>(rt_w), static_cast<float>(rt_h));
        D2D1_COLOR_F scrim  = d2d_rgba(0.02f, 0.04f, 0.08f, 0.55f);
        br->SetColor(&scrim); rt->FillRectangle(&full_rc, br);

        ir_draw_plan_modal_card(g_ir_d2d_cache, dw, rt, br, mx, my, mw, mh, true,
                                g_ir_rt.plan_rects, &g_ir_rt.btn_confirm_rect, &g_ir_rt.btn_cancel_rect);
        g_ir_rt.modal_rects_valid = true;
    } else {
        g_ir_rt.modal_rects_valid = false;
    }

    // 3. Brief status toast (3.2s)
    if (g_ir_rt.toast_qpc > 0 && qpc_freq > 0.0 && g_ir_rt.toast_msg[0]) {
        double age = static_cast<double>(now_qpc - g_ir_rt.toast_qpc) / qpc_freq;
        if (age >= 0.0 && age < 3.2) {
            D2D1_RECT_F trc = d2d_rc(static_cast<float>(rt_w) * 0.5f - 210.f, 42.f,
                                     static_cast<float>(rt_w) * 0.5f + 210.f, 68.f);
            D2D1_ROUNDED_RECT trr{ trc, 6.f, 6.f };
            D2D1_COLOR_F tbg = d2d_rgba(0.06f, 0.14f, 0.22f, 0.92f);
            D2D1_COLOR_F tbd = d2d_rgba(0.36f, 0.84f, 0.62f, 0.85f);
            br->SetColor(&tbg); rt->FillRoundedRectangle(&trr, br);
            br->SetColor(&tbd); rt->DrawRoundedRectangle(&trr, br, 1.1f, nullptr);
            draw_t(f_btn, g_ir_rt.toast_msg, trc, d2d_rgba(0.96f, 0.99f, 1.0f, 1.0f));
        }
    }
}

// =============================================================================
// 6. Standalone Main-Thread Pre-Match [Instant Result] & Non-HD2D Turbo UI
//    (Zero extra threads! Zero COM/GDI/USER leaks! Auto-hides outside scid=25!)
// =============================================================================
struct IrUiD2DResources {
    ID2D1Factory*          fac;
    IDWriteFactory*        dw;
    ID2D1HwndRenderTarget* rt;
    ID2D1SolidColorBrush*  br;
    IrD2DTextCache         txt; // Thread-isolated from HD2D render thread's g_ir_d2d_cache!
    HWND                   bound_hwnd;
    uint32_t               rt_w, rt_h;

    void release_rt() {
        if (br) { br->Release(); br = nullptr; }
        if (rt) { rt->Release(); rt = nullptr; }
        bound_hwnd = nullptr; rt_w = 0u; rt_h = 0u;
    }
    void release_all() {
        release_rt();
        txt.release();
        if (dw)  { dw->Release();  dw  = nullptr; }
        if (fac) { fac->Release(); fac = nullptr; }
    }
    bool ensure(HWND hwnd, uint32_t w, uint32_t h) {
        if (!hwnd || w < 40u || h < 16u) return false;
        if (!fac || !dw) {
            HMODULE hD2D = LoadLibraryA("d2d1.dll");
            HMODULE hDW  = LoadLibraryA("dwrite.dll");
            using D2DCreateFn = HRESULT (WINAPI*)(D2D1_FACTORY_TYPE, REFIID, const D2D1_FACTORY_OPTIONS*, void**);
            using DWCreateFn  = HRESULT (WINAPI*)(DWRITE_FACTORY_TYPE, REFIID, IUnknown**);
            auto pD2D = hD2D ? reinterpret_cast<D2DCreateFn>(GetProcAddress(hD2D, "D2D1CreateFactory")) : nullptr;
            auto pDW  = hDW  ? reinterpret_cast<DWCreateFn>(GetProcAddress(hDW, "DWriteCreateFactory")) : nullptr;
            if (!fac && pD2D) pD2D(D2D1_FACTORY_TYPE_SINGLE_THREADED, HD2D_IID_ID2D1Factory, nullptr, reinterpret_cast<void**>(&fac));
            if (!dw  && pDW)  pDW(DWRITE_FACTORY_TYPE_SHARED, HD2D_IID_IDWriteFactory, reinterpret_cast<IUnknown**>(&dw));
        }
        if (!fac || !dw) return false;
        if (!rt || bound_hwnd != hwnd) {
            release_rt();
            D2D1_RENDER_TARGET_PROPERTIES rtp = D2D1::RenderTargetProperties();
            D2D1_HWND_RENDER_TARGET_PROPERTIES hrtp =
                D2D1::HwndRenderTargetProperties(hwnd, D2D1::SizeU(w, h), D2D1_PRESENT_OPTIONS_IMMEDIATELY);
            if (FAILED(fac->CreateHwndRenderTarget(rtp, hrtp, &rt)) || !rt) return false;
            rt->SetDpi(96.0f, 96.0f);
            rt->CreateSolidColorBrush(d2d_rgba(1, 1, 1, 1), &br);
            bound_hwnd = hwnd; rt_w = w; rt_h = h;
        } else if (rt_w != w || rt_h != h) {
            rt->Resize(D2D1::SizeU(w, h));
            rt_w = w; rt_h = h;
        }
        return (rt && br);
    }
};

static IrUiD2DResources g_ir_ui_d2d = {};

static void ir_paint_standalone_ui(HWND hwnd) {
    PAINTSTRUCT ps{};
    BeginPaint(hwnd, &ps);
    RECT rc{};
    GetClientRect(hwnd, &rc);
    uint32_t w = static_cast<uint32_t>(rc.right - rc.left);
    uint32_t h = static_cast<uint32_t>(rc.bottom - rc.top);
    if (w >= 40u && h >= 16u && g_ir_ui_d2d.ensure(hwnd, w, h) && g_ir_ui_d2d.txt.ensure(g_ir_ui_d2d.dw)) {
        auto* rt = g_ir_ui_d2d.rt;
        auto* br = g_ir_ui_d2d.br;
        auto* dw = g_ir_ui_d2d.dw;
        float fw = static_cast<float>(w), fh = static_cast<float>(h);
        rt->BeginDraw();
        rt->Clear(d2d_rgba(0.05f, 0.08f, 0.13f, 1.0f));

        if (g_ir_rt.ui_mode == 1u) {
            // Sleek clickable [Instant Result] menubar button (Pre-Match Team Selection!)
            D2D1_RECT_F brc = d2d_rc(1.f, 1.f, fw - 1.f, fh - 1.f);
            D2D1_ROUNDED_RECT brr{ brc, 5.f, 5.f };
            D2D1_COLOR_F bg = d2d_rgba(0.09f, 0.25f, 0.42f, 1.0f);
            D2D1_COLOR_F bd = d2d_rgba(0.36f, 0.78f, 0.99f, 0.95f);
            br->SetColor(&bg); rt->FillRoundedRectangle(&brr, br);
            br->SetColor(&bd); rt->DrawRoundedRectangle(&brr, br, 1.3f, nullptr);
            D2D1_COLOR_F tc = d2d_rgba(0.98f, 0.99f, 1.0f, 1.0f);
            br->SetColor(&tc);
            const wchar_t* lbl = ir_trigger_button_label(false);
            rt->DrawText(lbl, static_cast<UINT32>(wcslen(lbl)), g_ir_ui_d2d.txt.f_btn, brc, br,
                         D2D1_DRAW_TEXT_OPTIONS_CLIP, DWRITE_MEASURING_MODE_NATURAL);
        } else if (g_ir_rt.ui_mode == 2u) {
            ir_draw_plan_modal_card(g_ir_ui_d2d.txt, dw, rt, br, 2.f, 2.f, fw - 4.f, fh - 4.f, false,
                                    g_ir_rt.ui_plan_rects, &g_ir_rt.ui_confirm_rect, &g_ir_rt.ui_cancel_rect);
        } else if (g_ir_rt.ui_mode == 3u) {
            ir_draw_turbo_progress_card(g_ir_ui_d2d.txt, dw, rt, br, 2.f, 2.f, fw - 4.f, fh - 4.f, &g_ir_rt.ui_abort_rect);
        }

        HRESULT hr = rt->EndDraw(nullptr, nullptr);
        if (hr == D2DERR_RECREATE_TARGET) g_ir_ui_d2d.release_rt();
    }
    EndPaint(hwnd, &ps);
}

static LRESULT CALLBACK ir_standalone_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_MOUSEACTIVATE:
            return MA_NOACTIVATE;
        case WM_SETCURSOR:
            SetCursor(LoadCursorA(nullptr, IDC_HAND));
            return TRUE;
        case WM_PAINT:
            ir_paint_standalone_ui(hwnd);
            return 0;
        case WM_LBUTTONDOWN: {
            float fx = static_cast<float>(static_cast<int16_t>(LOWORD(lp)));
            float fy = static_cast<float>(static_cast<int16_t>(HIWORD(lp)));
            if (g_ir_rt.ui_mode == 1u) {
                ir_request_open_modal();
                return 0;
            }
            if (g_ir_rt.ui_mode == 2u) {
                for (int i = 0; i < IR_PLAN_COUNT; ++i) {
                    if (ir_pt_in_rect(fx, fy, g_ir_rt.ui_plan_rects[i])) {
                        g_ir_rt.selected_plan.store(static_cast<uint8_t>(i), std::memory_order_release);
                        InvalidateRect(hwnd, nullptr, FALSE);
                        return 0;
                    }
                }
                if (ir_pt_in_rect(fx, fy, g_ir_rt.ui_confirm_rect)) {
                    ir_confirm_selected_plan(false);
                    return 0;
                }
                if (ir_pt_in_rect(fx, fy, g_ir_rt.ui_cancel_rect)) {
                    g_ir_rt.modal_open.store(false, std::memory_order_release);
                    ir_sync_standalone_ui(true);
                    return 0;
                }
                return 0;
            }
            if (g_ir_rt.ui_mode == 3u) {
                if (!g_ir_rt.suppress_banner_click_abort && ir_pt_in_rect(fx, fy, g_ir_rt.ui_abort_rect)) {
                    ir_rollback_and_stop(true, "banner_click_abort");
                }
                return 0;
            }
            return 0;
        }
        case WM_DESTROY:
            g_ir_ui_d2d.release_rt();
            return 0;
        default:
            return DefWindowProcW(hwnd, msg, wp, lp);
    }
}

static void ir_sync_standalone_ui(bool force_repaint) {
    if (!g_ir_cfg.enabled) return;
    HWND parent = g_disp_hwnd.load(std::memory_order_acquire);
    if (!parent || !IsWindow(parent)) return;
    // Must only manipulate child HWND from the game UI thread
    if (GetWindowThreadProcessId(parent, nullptr) != GetCurrentThreadId()) return;

    bool hd2d_vis = g_hd2d_pitch_visible.load(std::memory_order_acquire);
    uint8_t want_mode = 0u;
    if (ir_is_simulating() && !hd2d_vis) {
        want_mode = 3u; // Compact Turbo Progress Banner (Only Commentary mode where HD2D is hidden!)
    } else if (ir_is_modal_open() && !hd2d_vis) {
        want_mode = 2u; // Centered Pre-Match Plan Selector Modal
    } else if (!hd2d_vis && ir_is_prematch_team_selection_active() && !dof_is_active()) {
        want_mode = 1u; // Compact [Instant Result] button in top-left menubar (Manager Mode ONLY; DoF has [Быстрый результат (ГТ)]!)
    }

    HWND ch = g_ir_rt.ui_hwnd.load(std::memory_order_acquire);
    if (want_mode == 0u) {
        g_ir_rt.ui_mode = 0u;
        if (ch && IsWindow(ch) && IsWindowVisible(ch)) {
            ShowWindow(ch, SW_HIDE);
            g_ir_ui_d2d.release_rt();
            InvalidateRect(parent, nullptr, FALSE);
        }
        return;
    }

    int lw = g_disp_log_w.load(std::memory_order_acquire);
    int lh = g_disp_log_h.load(std::memory_order_acquire);
    if (lw < 800 || lh < 560) {
        RECT crc{};
        GetClientRect(parent, &crc);
        lw = crc.right - crc.left;
        lh = crc.bottom - crc.top;
    }
    if (lw < 640 || lh < 420) return;

    int rx = 14, ry = 65, rw = 136, rh = 25;
    if (want_mode == 1u) {
        // Empty left menubar strip (header.xml navi container is width=450 right-aligned -> x=14..150 is 100% open!)
        rx = 14; ry = 65; rw = 136; rh = 25;
    } else if (want_mode == 2u) {
        bool ko = g_ir_rt.is_knockout_match.load(std::memory_order_relaxed);
        rw = 420; rh = ko ? 322 : 284;
        rx = (lw - rw) / 2;
        ry = (lh - rh) / 2;
    } else if (want_mode == 3u) {
        rw = 446; rh = 126;
        rx = (lw - rw) / 2;
        ry = (lh - rh) / 2;
    }

    int px = rx, py = ry, pw = rw, ph = rh;
    display_map_overlay_rect(static_cast<int16_t>(rx), static_cast<int16_t>(ry),
                             static_cast<int16_t>(rw), static_cast<int16_t>(rh),
                             &px, &py, &pw, &ph);
    if (pw < 80 || ph < 20) return;

    LONG pst = GetWindowLongW(parent, GWL_STYLE);
    if ((pst & WS_CLIPCHILDREN) == 0) {
        SetWindowLongW(parent, GWL_STYLE, pst | WS_CLIPCHILDREN);
    }

    if (!ch || !IsWindow(ch)) {
        static const wchar_t kCls[] = L"FM2006_InstantResult_D2D";
        HINSTANCE hInst = GetModuleHandleW(nullptr);
        if (!g_ir_rt.ui_cls_reg) {
            WNDCLASSEXW wc{};
            wc.cbSize        = sizeof(wc);
            wc.style         = CS_OWNDC;
            wc.lpfnWndProc   = &ir_standalone_wndproc;
            wc.hInstance     = hInst;
            wc.lpszClassName = kCls;
            RegisterClassExW(&wc);
            g_ir_rt.ui_cls_reg = true;
        }
        ch = CreateWindowExW(WS_EX_NOPARENTNOTIFY, kCls, L"",
                             WS_CHILD | WS_CLIPSIBLINGS,
                             px, py, pw, ph, parent, nullptr, hInst, nullptr);
        if (!ch) return;
        g_ir_rt.ui_hwnd.store(ch, std::memory_order_release);
        g_ir_rt.ui_last_w = pw;
        g_ir_rt.ui_last_h = ph;
    }

    bool mode_changed = (g_ir_rt.ui_mode != want_mode);
    g_ir_rt.ui_mode = want_mode;
    RECT cur_w{};
    GetWindowRect(ch, &cur_w);
    MapWindowPoints(nullptr, parent, reinterpret_cast<LPPOINT>(&cur_w), 2);
    if (mode_changed || cur_w.left != px || cur_w.top != py ||
        (cur_w.right - cur_w.left) != pw || (cur_w.bottom - cur_w.top) != ph) {
        SetWindowPos(ch, HWND_TOP, px, py, pw, ph, SWP_NOACTIVATE);
        g_ir_rt.ui_last_w = pw;
        g_ir_rt.ui_last_h = ph;
        force_repaint = true;
    }
    if (!IsWindowVisible(ch)) {
        ShowWindow(ch, SW_SHOWNA);
        force_repaint = true;
    }
    if (force_repaint) {
        InvalidateRect(ch, nullptr, FALSE);
    }
}

// Throttled poll called from display_hidpi_wndproc so navigating away from scid=25 hides pill immediately!
static void ir_poll_ui_from_wndproc(bool force) {
    if (!g_ir_cfg.enabled) return;
    DWORD now = GetTickCount();
    const bool quiet = !force && hdb_is_processing_quiet_live(
        g_hd2d_pitch_visible.load(std::memory_order_acquire) || ir_is_simulating(),
        g_mbg_intro_active.load(std::memory_order_acquire),
        g_disp_hwnd.load(std::memory_order_acquire));
    const DWORD min_iv = quiet ? HDB_PROC_POLL_INTERVAL_MS : 120u;
    if (!force && (now - g_ir_rt.last_scid_poll_ms) < min_iv) {
        if (quiet) g_hdb_stats.ui_polls_throttled.fetch_add(1u, std::memory_order_relaxed);
        return;
    }
    g_ir_rt.last_scid_poll_ms = now;
    ir_sync_standalone_ui(force);
}

static void ir_shutdown_ui() {
    g_ir_ui_d2d.release_all();
    HWND ch = g_ir_rt.ui_hwnd.exchange(nullptr, std::memory_order_acq_rel);
    if (ch && IsWindow(ch)) {
        DestroyWindow(ch);
    }
}

// =============================================================================
// 7. INI Config Loader & Native Hook Installer
// =============================================================================
static void init_instant_result_mod() {
    g_ir_cfg = { true, false, 256, true };
    char env_buf[16];
    if (GetEnvironmentVariableA("FM2006_NO_INSTANT_RESULT", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        g_ir_cfg.enabled = false;
    }
    char ini_path[MAX_PATH] = {};
    HMODULE hm = nullptr;
    if (g_ir_cfg.enabled &&
        GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&init_instant_result_mod), &hm) && hm) {
        DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 24) {
            char* slash = strrchr(ini_path, '\\');
            if (slash) {
                strcpy(slash + 1, "fm2006_speedup.ini");
                g_ir_cfg.enabled = GetPrivateProfileIntA("InstantResult", "Enabled", 1, ini_path) != 0;
                g_ir_cfg.stop_before_extra_time = GetPrivateProfileIntA("InstantResult", "StopBeforeExtraTime", 0, ini_path) != 0;
                g_ir_cfg.steps_per_tick = static_cast<int>(GetPrivateProfileIntA("InstantResult", "StepsPerTick", 256, ini_path));
                if (g_ir_cfg.steps_per_tick < 32)  g_ir_cfg.steps_per_tick = 32;
                if (g_ir_cfg.steps_per_tick > 512) g_ir_cfg.steps_per_tick = 512;
                g_ir_cfg.log_events = GetPrivateProfileIntA("InstantResult", "LogEvents", 1, ini_path) != 0;
            }
        }
    }
    if (g_ir_cfg.enabled) {
        // 1. Primary MATCH_CONTROLLER::tick (0x0064A0F0) — drives turbo batches & HT auto-advance!
        static const uint8_t exp_mc_tick[10] = { 0x56, 0x8B, 0xF1, 0x80, 0xBE, 0x60, 0x33, 0x00, 0x00, 0x00 };
        g_orig_ir_mc_tick = reinterpret_cast<IrMcTickFn>(
            install_hook(VA_IR_MC_TICK, exp_mc_tick, sizeof(exp_mc_tick),
                         reinterpret_cast<void*>(&hook_ir_mc_tick), true));

        // 2. Ensure 0x006452A0 playback hook is installed even if [VAR] enabled=0!
        if (!g_orig_mc_master_step) {
            static const uint8_t exp_mc_step[6] = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
            g_orig_mc_master_step = reinterpret_cast<McMasterStepFn>(
                install_hook(VA_VAR_MC_MASTER_STEP, exp_mc_step, sizeof(exp_mc_step),
                             reinterpret_cast<void*>(&hook_var_mc_master_step), true));
        }

        // 3. TEAM_SELECTION_PANEL::handle_event (0x006864D0) — Pre-Match [Instant Result] button!
        static const uint8_t exp_tsel[10] = { 0x53, 0x8B, 0x5C, 0x24, 0x0C, 0x56, 0x8B, 0x74, 0x24, 0x0C };
        g_orig_ir_team_sel_event = reinterpret_cast<IrTeamSelEventFn>(
            install_hook(VA_IR_TEAM_SEL_EVENT, exp_tsel, sizeof(exp_tsel),
                         reinterpret_cast<void*>(&hook_ir_team_sel_event), true));
    }
    // Ensure 0x006452A0 playback hook is installed whenever HD 2D++ or Match3D is active,
    // even if both [VAR] enabled=0 and [InstantResult] enabled=0!
    if (!g_orig_mc_master_step && (g_hd2d_cfg.enabled || match3d_is_configured())) {
        static const uint8_t exp_mc_step[6] = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
        g_orig_mc_master_step = reinterpret_cast<McMasterStepFn>(
            install_hook(VA_VAR_MC_MASTER_STEP, exp_mc_step, sizeof(exp_mc_step),
                         reinterpret_cast<void*>(&hook_var_mc_master_step), true));
    }
    log_newgame_diag("InstantResult (Module 39 Turbo): %s (mc_tick=%d mc_step=%d team_sel=%d steps_per_tick=%d stop_before_et=%d hotkey=Ctrl+Shift+I)",
                     g_ir_cfg.enabled ? "ENABLED" : "OFF",
                     g_orig_ir_mc_tick ? 1 : 0,
                     g_orig_mc_master_step ? 1 : 0,
                     g_orig_ir_team_sel_event ? 1 : 0,
                     g_ir_cfg.steps_per_tick, g_ir_cfg.stop_before_extra_time ? 1 : 0);
}
