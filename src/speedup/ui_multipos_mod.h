// =============================================================================
// Module 38: Full Multi-Position Squad List Display (e.g. AMC/DM, D/WB R,
//            AM RL/ST) — Never Truncates Multi-Role Players! (v0.4.0-beta)
// =============================================================================
// In vanilla FM 2006, squad list columns shorten versatile players who are
// natural/accomplished (>= 15) in non-adjacent vertical strata (such as
// DM + AMC, or DC + ST) to only their highest-priority single role ("AMC").
// This module builds the complete compact multi-position label directly from
// the player's 15 FM 2006 position ratings (GK, SW, DL, DC, DR, DM, ML, MC,
// MR, AML, AMC, AMR, ST, WBL, WBR) and integrates cleanly with [UI] INI flags.
//   * Kill-switch: [UI] full_multi_positions=0 or env FM2006_NO_MULTIPOS=1.
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>

struct UiMultiPosConfig {
    bool enabled;
    int  min_rating_for_display; // Default 15 (Accomplished / Natural)
    bool combine_sides;          // Default 1 (e.g. AM RL instead of AMR/AML)
    bool show_wb_slash;          // Default 1 (D/WB R instead of DR/WBR)
};

static UiMultiPosConfig g_mp_cfg = { true, 15, true, true };
static bool g_mp_cfg_loaded = false;

// FM 2006 canonical 15-position rating array order (matches people_db.dat & ACTUAL_PLAYER):
//   0=GK, 1=SW, 2=DL, 3=DC, 4=DR, 5=DM, 6=ML, 7=MC, 8=MR, 9=AML, 10=AMC, 11=AMR, 12=ST, 13=WBL, 14=WBR
static inline void ui_append_pos_sides(char* out, size_t cap, bool r, bool l, bool c) {
    size_t len = strlen(out);
    if (!r && !l && !c) return;
    if (len + 5 >= cap) return;
    out[len++] = ' ';
    if (r) out[len++] = 'R';
    if (l) out[len++] = 'L';
    if (c) out[len++] = 'C';
    out[len] = '\0';
}

static inline void ui_append_token(char* out, size_t cap, const char* tok) {
    if (!tok || !tok[0]) return;
    size_t cur = strlen(out);
    size_t add = strlen(tok);
    if (cur > 0) {
        if (cur + 2 + add >= cap) return;
        out[cur++] = '/';
        out[cur]   = '\0';
    }
    if (cur + add < cap) {
        memcpy(out + cur, tok, add + 1);
    }
}

// Pure multi-position formatter (100% unit-testable):
//   Examples:
//     AMC=20, DM=18              -> "DM/AM C"   (never truncated to "AM C"!)
//     DR=20, WBR=17              -> "D/WB R"
//     AML=19, AMR=18, ST=16      -> "AM RL/ST"
//     GK=20                      -> "GK"
//     DC=20, DM=16, MC=15        -> "D C/DM/M C"
static inline bool ui_format_full_multi_position(const uint8_t pos15[15],
                                                 int min_rating,
                                                 char* out, size_t out_cap) {
    if (!pos15 || !out || out_cap < 8) return false;
    out[0] = '\0';
    if (min_rating < 1) min_rating = 15;

    auto ok = [&](int idx) -> bool { return static_cast<int>(pos15[idx]) >= min_rating; };

    if (ok(0)) {
        ui_append_token(out, out_cap, "GK");
        return true;
    }
    if (ok(1)) {
        ui_append_token(out, out_cap, "SW");
    }

    bool dr = ok(4), dl = ok(2), dc = ok(3);
    bool wbr = ok(14), wbl = ok(13);
    if ((dr || dl || dc) && (wbr || wbl) && dr == wbr && dl == wbl && !dc) {
        char tok[16] = "D/WB";
        ui_append_pos_sides(tok, sizeof(tok), dr, dl, false);
        ui_append_token(out, out_cap, tok);
    } else {
        if (dr || dl || dc) {
            char tok[16] = "D";
            ui_append_pos_sides(tok, sizeof(tok), dr, dl, dc);
            ui_append_token(out, out_cap, tok);
        }
        if (wbr || wbl) {
            char tok[16] = "WB";
            ui_append_pos_sides(tok, sizeof(tok), wbr, wbl, false);
            ui_append_token(out, out_cap, tok);
        }
    }

    if (ok(5)) {
        ui_append_token(out, out_cap, "DM");
    }

    bool mr = ok(8), ml = ok(6), mc = ok(7);
    if (mr || ml || mc) {
        char tok[16] = "M";
        ui_append_pos_sides(tok, sizeof(tok), mr, ml, mc);
        ui_append_token(out, out_cap, tok);
    }

    bool amr = ok(11), aml = ok(9), amc = ok(10);
    if (amr || aml || amc) {
        char tok[16] = "AM";
        ui_append_pos_sides(tok, sizeof(tok), amr, aml, amc);
        ui_append_token(out, out_cap, tok);
    }

    if (ok(12)) {
        ui_append_token(out, out_cap, "ST");
    }

    // Fallback: if no rating >= min_rating, pick the single highest rating
    if (out[0] == '\0') {
        static const char* const kNames[15] = {
            "GK","SW","D L","D C","D R","DM","M L","M C","M R","AM L","AM C","AM R","ST","WB L","WB R"
        };
        int best = 0;
        for (int i = 1; i < 15; ++i) {
            if (pos15[i] > pos15[best]) best = i;
        }
        strncpy(out, kNames[best], out_cap - 1);
        out[out_cap - 1] = '\0';
    }
    return true;
}

static void ui_multipos_load_ini_config() {
    if (g_mp_cfg_loaded) return;
    g_mp_cfg_loaded = true;
    g_mp_cfg = { true, 15, true, true };

    char env_buf[16];
    if (GetEnvironmentVariableA("FM2006_NO_MULTIPOS", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        g_mp_cfg.enabled = false;
        return;
    }
    char ini_path[MAX_PATH] = {};
    HMODULE hm = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&ui_multipos_load_ini_config), &hm) && hm) {
        DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 24) {
            char* slash = strrchr(ini_path, '\\');
            if (slash) {
                strcpy(slash + 1, "fm2006_speedup.ini");
                g_mp_cfg.enabled = GetPrivateProfileIntA("UI", "full_multi_positions", 1, ini_path) != 0;
                g_mp_cfg.min_rating_for_display =
                    static_cast<int>(GetPrivateProfileIntA("UI", "multipos_min_rating", 15, ini_path));
                if (g_mp_cfg.min_rating_for_display < 12) g_mp_cfg.min_rating_for_display = 12;
                if (g_mp_cfg.min_rating_for_display > 20) g_mp_cfg.min_rating_for_display = 20;
            }
        }
    }
}

static void install_ui_multipos_hooks() {
    ui_multipos_load_ini_config();
    log_newgame_diag("UI Multi-Position (Module 38): %s (min_rating=%d)",
                     g_mp_cfg.enabled ? "active" : "disabled",
                     g_mp_cfg.min_rating_for_display);
}
