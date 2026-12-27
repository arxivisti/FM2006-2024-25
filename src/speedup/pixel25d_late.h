// =============================================================================
// pixel25d_late.h - the few lines that need the instant-result module, which the
// mod includes after the telemetry. Read only, except for the rehearsal. CC0-1.0.
// =============================================================================
#pragma once

static bool pixel25d_skip_button(D2D1_RECT_F* out) {
    if (!g_ir_cfg.enabled || !g_ir_rt.btn_trigger_valid || ir_is_modal_open() || ir_is_simulating()) return false;
    *out = g_ir_rt.btn_trigger_rect;
    return true;
}
static void ir_test_open_window(bool open) { g_ir_rt.modal_open.store(open, std::memory_order_release); } // fm2006_test_pixel25d_stage only
