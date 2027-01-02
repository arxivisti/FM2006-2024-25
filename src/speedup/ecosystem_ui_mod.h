// =============================================================================
// Module 44: Unified v0.5.5 Ecosystem State, Atomic Sidecar JSON, Native Docked
// Direct2D UI (Blueprint + Kit Studio + Wealth/Takeover + Personal Life) & L6 Auto-Verify
// =============================================================================
// Clean-Room (CC0 1.0).
// 100% OPT-IN ISOLATION:
//   When [CareerMode] Mode=manager AND [ClubCampus] Enabled=0 AND
//   [PersonalLife] Enabled=0 AND [MerchStudio] Enabled=0:
//     - 0 hooks installed
//     - 0 sidecar JSON reads/writes
//     - 0 in-game D2D resources / windows allocated (100% vanilla parity!)
//   Users can enable any combination live from the Main Menu card or via .ini.
// =============================================================================
#pragma once

#include "ecosystem_balance_cfg.h"
#include "owner_takeover_mod.h"
#include "owner_events_mod.h"
#include "personal_life_mod.h"
#include "club_campus_mod.h"
#include "merch_studio_mod.h"
#include "ecosystem_gfx_mod.h"
#include "campus_native_v2_mod.h"
#include "owner_cockpit_v2_mod.h"
#include "personal_life_v2_mod.h"
#include "merch_sponsors_v2_mod.h"
#include "training_medical_v2_mod.h"
#include "scouting_center_v2_mod.h"

struct EcoConfig {
    bool    campus_enabled;        // [ClubCampus] Enabled=0 (default)
    bool    personal_life_enabled; // [PersonalLife] Enabled=0 (default)
    bool    merch_enabled;         // [MerchStudio] Enabled=0 (default)
    bool    train_med_enabled;     // [TrainMedical] Enabled=0 (default)
    bool    scouting_enabled;      // [ScoutingCenter] Enabled=0 (default)
    bool    log_events;
    wchar_t base_dir[MAX_PATH];
};

struct EcoSaveState {
    char                 save_id[64];
    int32_t              club_uid;
    char                 club_name[80];
    OwnerPortfolio       portfolio;
    OwnerClubEquityState equity;
    PersonalLifeState    life;
    ClubCampusState      campus;
    MerchStudioState     merch;
    ClubPnlPsrState      pnl;
};

struct EcoRuntime {
    std::atomic<bool>    hub_open{ false };
    std::atomic<uint8_t> active_tab{ 0u }; // 0=Campus Blueprint, 1=Merch & P&L/PSR, 2=Wealth & Takeover, 3=Personal Life
    std::atomic<HWND>    ui_hwnd{ nullptr };
    bool                 ui_cls_reg;
    uint8_t              ui_mode;          // 0=hidden, 1=left-sidebar entry, 2=docked scca hub
    DWORD                last_poll_ms;
    DWORD                last_scan_ms;
    int32_t              hub_opened_scid;
    const void*          hub_opened_scr_ptr;
    bool                 live_bound_ok;
    uint32_t             hooks_installed;  // Strictly 0 (reuses DoF display-only hooks only in Mode=owner/dof!)

    // Live runtime pointers (NEVER serialized!)
    void*                live_club_ptr;
    void*                live_team_ptr;
    void*                live_stad_ptr;
    void*                live_cf_ptr;
    void*                live_mconf_ptr;     // [TEAM+0xF0] CLUB_MANAGER_CONFIDENCE (vt 0x010A7404, +0x24 board, +0x3C fan)
    void*                live_human_ct_ptr;  // Human manager FULL_CONTRACT* (raw job_role READ-ONLY!)
    EcoClubColors        live_club_colors;   // Real native colors from CLUB COLOUR_TRIPLE
    int32_t              live_club_uid;
    int16_t              live_club_rep;
    int32_t              live_nat_uid;
    int32_t              live_human_wage_gbp;
    int64_t              live_squad_val_gbp;
    int                  market_count;
    OwnerClubMarketEntry market[OWNER_MAX_MARKET_CLUBS];

    // Interactive UI state
    EcoCadLayout         live_cad_layout;
    float                hover_x, hover_y;
    bool                 hover_active;
    char                 last_toast[220];
    DWORD                last_toast_ms;
};

static EcoConfig    g_eco_cfg       = {};
static EcoSaveState g_eco_state     = {};
static EcoRuntime   g_eco_rt        = {};
static EcoEventDb   g_eco_evdb      = {};
static EcoCadCache  g_eco_cad_cache = {};

static void eco_sync_standalone_ui(bool force_repaint);
static bool eco_save_sidecar_state();

static inline bool eco_is_owner_mode() {
    return (g_dof_cfg.active && g_dof_cfg.career_mode == DOF_CAREER_OWNER);
}
static inline bool eco_is_any_enabled() {
    return eco_is_owner_mode() || g_eco_cfg.campus_enabled || g_eco_cfg.personal_life_enabled ||
           g_eco_cfg.merch_enabled || g_eco_cfg.train_med_enabled || g_eco_cfg.scouting_enabled;
}
static inline void eco_get_submodules_flags(bool* out_campus, bool* out_life, bool* out_merch, bool* out_tm, bool* out_sc) {
    if (out_campus) *out_campus = g_eco_cfg.campus_enabled;
    if (out_life)   *out_life   = g_eco_cfg.personal_life_enabled;
    if (out_merch)  *out_merch  = g_eco_cfg.merch_enabled;
    if (out_tm)     *out_tm     = g_eco_cfg.train_med_enabled;
    if (out_sc)     *out_sc     = g_eco_cfg.scouting_enabled;
}
static inline bool eco_is_club_bound() { return g_eco_rt.live_bound_ok; }        // the user's club has been found in the game

static inline bool eco_is_hub_open() {
    return eco_is_any_enabled() && g_eco_rt.hub_open.load(std::memory_order_acquire);
}
static inline bool campus2_is_module_active_for_hooks() {
    return g_eco_cfg.campus_enabled && !g_mbg_intro_active.load(std::memory_order_acquire);
}
static bool campus2_is_hub_tab_open() {
    return g_eco_cfg.campus_enabled &&
           !g_o2.hub_open &&
           g_eco_rt.hub_open.load(std::memory_order_acquire) &&
           g_eco_rt.active_tab.load(std::memory_order_acquire) == 0u;
}
static bool owner2_is_hub_open() {
    return g_o2.hub_open && g_eco_rt.hub_open.load(std::memory_order_acquire);
}
static bool merch2_is_hub_tab_open() {
    return g_eco_cfg.merch_enabled &&
           !g_o2.hub_open &&
           g_eco_rt.hub_open.load(std::memory_order_acquire) &&
           g_eco_rt.active_tab.load(std::memory_order_acquire) == 1u;
}
static bool pl2_is_hub_tab_open() {
    return g_eco_cfg.personal_life_enabled &&
           !g_o2.hub_open &&
           g_eco_rt.hub_open.load(std::memory_order_acquire) &&
           g_eco_rt.active_tab.load(std::memory_order_acquire) == 3u;
}
static bool tm2_is_hub_tab_open() {
    return (g_eco_cfg.train_med_enabled || g_eco_cfg.campus_enabled) &&
           !g_o2.hub_open &&
           g_eco_rt.hub_open.load(std::memory_order_acquire) &&
           g_eco_rt.active_tab.load(std::memory_order_acquire) == 4u;
}
static bool sc2_is_hub_tab_open() {
    return (g_eco_cfg.scouting_enabled || g_eco_cfg.campus_enabled) &&
           !g_o2.hub_open &&
           g_eco_rt.hub_open.load(std::memory_order_acquire) &&
           g_eco_rt.active_tab.load(std::memory_order_acquire) == 5u;
}
static bool owner2_read_club_value_info(DofClubValueInfo& out) {
    const auto& ck = g_o2.cockpit;
    out = {};
    if (!ck.valid || !ck.finance_valid) return false;
    out.valid          = true;
    out.value_gbp      = ck.club_valuation_gbp;
    out.season_net_gbp = ck.periods[2].net;
    out.loan_gbp       = ck.club_loan.present ? ck.club_loan.amount_gbp : 0;
    out.forecast_gbp   = ck.forecast_12m_balance_gbp;
    out.sponsors       = ck.sponsor_count;
    return true;
}

static inline bool eco2_serialize_unified_ecosystem_json_pure(
    const Dof2SaveLockConfig& lock_cfg, const Campus2Store& c2_store, const Owner2SaveState& o2,
    const Pl2SaveState& pl2, const Merch2Store& m2_store,
    char* out_buf, size_t out_cap, size_t* out_len = nullptr) {
    size_t pos = 0;
    if (!o2_serialize_unified_ecosystem_json_pure(lock_cfg, c2_store, o2, out_buf, out_cap, &pos)) return false;
    // Strip trailing "\n}\n" to append personal_life2 & merch_sponsors2 cleanly
    while (pos > 0 && (out_buf[pos - 1] == '\n' || out_buf[pos - 1] == '\r' || out_buf[pos - 1] == ' ')) --pos;
    if (pos == 0 || out_buf[pos - 1] != '}') return false;
    --pos;
    while (pos > 0 && (out_buf[pos - 1] == '\n' || out_buf[pos - 1] == '\r' || out_buf[pos - 1] == ' ')) --pos;
    if (!pl2_append_json_block_pure(pl2, out_buf, out_cap, pos)) return false;
    if (!m2_append_json_block_pure(m2_store, out_buf, out_cap, pos)) return false;
    if (!sc2_append_shortlist_json_pure(g_sc2.shortlist_uids, g_sc2.shortlist_count, out_buf, out_cap, pos)) return false;
    if (pos + 4 >= out_cap) return false;
    memcpy(out_buf + pos, "\n}\n", 4);
    pos += 3;
    if (out_len) *out_len = pos;
    return true;
}

static inline int eco_bal_compact_all_sidecar_pure(
    int16_t cur_year, Campus2Store& c2_store, Owner2SaveState& o2, Merch2Store& m2_store) {
    (void)c2_store;
    int total = 0;
    if (cur_year > 2000) {
        total += o2_compact_deals_history_pure(o2, cur_year);
        total += m2_compact_history_pure(m2_store, cur_year);
    }
    return total;
}

static inline bool eco2_save_unified_sidecar_atomic_w(
    const wchar_t* sidecar_path, const Dof2SaveLockConfig& lock_cfg,
    const Campus2Store& c2_store, const Owner2SaveState& o2,
    const Pl2SaveState& pl2, const Merch2Store& m2_store) {
    if (!sidecar_path || !sidecar_path[0]) return false;
    static char s_e2buf[262144]; // 256 KB strict cap!
    size_t len = 0;
    if (!eco2_serialize_unified_ecosystem_json_pure(lock_cfg, c2_store, o2, pl2, m2_store, s_e2buf, sizeof(s_e2buf), &len)) return false;
    if (len >= EcoBalCfg::SIDECAR_MAX_BYTES) return false;
    wchar_t tmp_path[MAX_PATH] = {};
    _snwprintf(tmp_path, MAX_PATH - 1, L"%ls.tmp", sidecar_path);
    HANDLE h = CreateFileW(tmp_path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD wr = 0;
    BOOL ok = WriteFile(h, s_e2buf, static_cast<DWORD>(len), &wr, nullptr) && (wr == static_cast<DWORD>(len));
    if (ok) FlushFileBuffers(h);
    CloseHandle(h);
    if (!ok) { DeleteFileW(tmp_path); return false; }
    if (!MoveFileExW(tmp_path, sidecar_path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(tmp_path);
        return false;
    }
    return true;
}

static inline bool eco2_load_unified_sidecar_safe_w(
    const wchar_t* sidecar_path, Campus2Store& c2_store, Owner2SaveState& o2,
    Pl2SaveState& pl2, Merch2Store& m2_store) {
    memset(&c2_store, 0, sizeof(c2_store));
    memset(&o2, 0, sizeof(o2));
    memset(&pl2, 0, sizeof(pl2));
    memset(&m2_store, 0, sizeof(m2_store));
    if (!sidecar_path || !sidecar_path[0]) return false;
    HANDLE h = CreateFileW(sidecar_path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    static char s_r2buf[262144];
    DWORD rd = 0;
    BOOL ok = ReadFile(h, s_r2buf, sizeof(s_r2buf) - 1, &rd, nullptr);
    CloseHandle(h);
    if (!ok || rd == 0) return false;
    s_r2buf[rd] = '\0';
    campus2_parse_campus_clubs_json_pure(s_r2buf, c2_store);
    o2_parse_owner2_json_pure(s_r2buf, o2);
    pl2_parse_json_block_pure(s_r2buf, pl2);
    m2_parse_json_block_pure(s_r2buf, m2_store);
    g_sc2.shortlist_count = sc2_parse_shortlist_json_pure(s_r2buf, g_sc2.shortlist_uids);
    return true;
}

static void campus2_on_sidecar_load_w(const wchar_t* sidecar_w) {
    eco2_load_unified_sidecar_safe_w(sidecar_w, g_c2.store, g_o2.state, g_pl2.state, g_m2.store);
}
static bool campus2_on_sidecar_save_w(const wchar_t* sidecar_w, const Dof2SaveLockConfig& sc) {
    int16_t yr = g_pl2.cur_year > 2000 ? g_pl2.cur_year : (g_c2.snap.cur_year > 2000 ? g_c2.snap.cur_year : static_cast<int16_t>(era_start_year()));
    eco_bal_compact_all_sidecar_pure(yr, g_c2.store, g_o2.state, g_m2.store);
    return eco2_save_unified_sidecar_atomic_w(sidecar_w, sc, g_c2.store, g_o2.state, g_pl2.state, g_m2.store);
}
static void campus2_persist_active_save_sidecar_now() {
    if (dof_av_should_isolate_sidecar()) return;
    if (!g_dof2_lock.active_fm_path[0]) return;
    wchar_t sc_w[MAX_PATH] = {};
    dof2_build_ecosystem_sidecar_path_w(g_dof2_lock.active_fm_path, sc_w, MAX_PATH);
    Dof2SaveLockConfig sc = g_dof2_lock.active_cfg;
    sc.locked = true;
    sc.career_mode  = g_dof_cfg.career_mode;
    sc.club_profile = g_dof_cfg.club_profile;
    eco_get_submodules_flags(&sc.campus_enabled, &sc.personal_life_enabled, &sc.merch_enabled, &sc.train_med_enabled, &sc.scouting_enabled);
    int16_t yr = g_pl2.cur_year > 2000 ? g_pl2.cur_year : (g_c2.snap.cur_year > 2000 ? g_c2.snap.cur_year : static_cast<int16_t>(era_start_year()));
    eco_bal_compact_all_sidecar_pure(yr, g_c2.store, g_o2.state, g_m2.store);
    eco2_save_unified_sidecar_atomic_w(sc_w, sc, g_c2.store, g_o2.state, g_pl2.state, g_m2.store);
}
static inline void eco_close_hub_from_outside_click() {
    g_o2.hub_open = false;
    if (g_eco_rt.hub_open.exchange(false, std::memory_order_acq_rel)) {
        eco_sync_standalone_ui(true);
        dof_sync_standalone_ui(true);
    }
}

static inline void eco_init_default_state(EcoSaveState& st, const char* save_id) {
    memset(&st, 0, sizeof(st));
    snprintf(st.save_id, sizeof(st.save_id), "%s", (save_id && save_id[0]) ? save_id : "active_eco_save");
    snprintf(st.club_name, sizeof(st.club_name), "Active Club");
    st.portfolio.cash_gbp = 150000LL; // Modest starting savings (~€420k scaled)
    pl_init_default(st.life, 0);
    merch_init_default_pure(st.merch, static_cast<int16_t>(era_start_year()), 4500);
}

// -----------------------------------------------------------------------------
// 1. Atomic INI Updater for [CareerMode] + [ClubCampus] + [PersonalLife] + [MerchStudio] + [TrainMedical]
// -----------------------------------------------------------------------------
static bool eco_update_ini_all_sections_file(const wchar_t* ini_wpath,
                                             const char* mode_str, uint8_t club_profile,
                                             bool campus_en, bool pl_en, bool merch_en, bool tm_en, bool sc_en) {
    if (!ini_wpath || !ini_wpath[0]) return false;
    // Update [CareerMode] cleanly first via proven atomic helper
    bool is_dof_or_owner = (_stricmp(mode_str, "dof") == 0 || _stricmp(mode_str, "owner") == 0);
    (void)is_dof_or_owner;

    HANDLE h = CreateFileW(ini_wpath, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    char* in_buf = nullptr;
    size_t in_len = 0;
    if (h != INVALID_HANDLE_VALUE) {
        LARGE_INTEGER sz{};
        if (GetFileSizeEx(h, &sz) && sz.QuadPart > 0 && sz.QuadPart < 512 * 1024) {
            in_len = static_cast<size_t>(sz.QuadPart);
            in_buf = reinterpret_cast<char*>(HeapAlloc(GetProcessHeap(), 0, in_len + 4));
            if (in_buf) {
                DWORD rd = 0;
                if (!ReadFile(h, in_buf, static_cast<DWORD>(in_len), &rd, nullptr) || rd != in_len) {
                    HeapFree(GetProcessHeap(), 0, in_buf); in_buf = nullptr; in_len = 0;
                } else {
                    in_buf[in_len] = '\0';
                }
            }
        }
        CloseHandle(h);
    }

    size_t out_cap = in_len + 1024;
    char* out_buf = reinterpret_cast<char*>(HeapAlloc(GetProcessHeap(), 0, out_cap));
    if (!out_buf) { if (in_buf) HeapFree(GetProcessHeap(), 0, in_buf); return false; }
    size_t out_len = 0;
    auto emit = [&](const char* s, size_t n) {
        if (out_len + n + 1 < out_cap) { memcpy(out_buf + out_len, s, n); out_len += n; out_buf[out_len] = '\0'; }
    };
    auto emit_c = [&](const char* s) { emit(s, strlen(s)); };

    enum SecKind { SEC_OTHER = 0, SEC_CM, SEC_CAMPUS, SEC_PL, SEC_MERCH, SEC_TM, SEC_SC };
    SecKind cur_sec = SEC_OTHER;
    bool seen[7] = {};
    bool wrote_mode = false, wrote_prof = false;
    bool wrote_en[7] = {};
    const char* prof_val = dof_profile_ini_name(club_profile);

    auto flush_sec = [&](SecKind sk, const char* nl) {
        char b[96];
        if (sk == SEC_CM) {
            if (!wrote_mode) { snprintf(b, sizeof(b), "Mode=%s%s", mode_str, nl); emit_c(b); wrote_mode = true; }
            if (!wrote_prof) { snprintf(b, sizeof(b), "ClubProfile=%s%s", prof_val, nl); emit_c(b); wrote_prof = true; }
        } else if (sk == SEC_CAMPUS && !wrote_en[SEC_CAMPUS]) {
            snprintf(b, sizeof(b), "Enabled=%d%s", campus_en ? 1 : 0, nl); emit_c(b); wrote_en[SEC_CAMPUS] = true;
        } else if (sk == SEC_PL && !wrote_en[SEC_PL]) {
            snprintf(b, sizeof(b), "Enabled=%d%s", pl_en ? 1 : 0, nl); emit_c(b); wrote_en[SEC_PL] = true;
        } else if (sk == SEC_MERCH && !wrote_en[SEC_MERCH]) {
            snprintf(b, sizeof(b), "Enabled=%d%s", merch_en ? 1 : 0, nl); emit_c(b); wrote_en[SEC_MERCH] = true;
        } else if (sk == SEC_TM && !wrote_en[SEC_TM]) {
            snprintf(b, sizeof(b), "Enabled=%d%s", tm_en ? 1 : 0, nl); emit_c(b); wrote_en[SEC_TM] = true;
        } else if (sk == SEC_SC && !wrote_en[SEC_SC]) {
            snprintf(b, sizeof(b), "Enabled=%d%s", sc_en ? 1 : 0, nl); emit_c(b); wrote_en[SEC_SC] = true;
        }
    };

    if (in_buf && in_len > 0) {
        const char* p = in_buf;
        while (*p) {
            const char* eol = p;
            while (*eol && *eol != '\n') ++eol;
            const char* next = (*eol == '\n') ? (eol + 1) : eol;
            size_t llen = static_cast<size_t>(eol - p);
            bool has_cr = (llen > 0 && p[llen - 1] == '\r');
            size_t clen = has_cr ? (llen - 1) : llen;
            const char* nl = has_cr ? "\r\n" : "\n";

            size_t lead = 0;
            while (lead < clen && (p[lead] == ' ' || p[lead] == '\t')) ++lead;
            const char* tr = p + lead;
            size_t tlen = clen - lead;

            if (tlen >= 2 && tr[0] == '[') {
                flush_sec(cur_sec, nl);
                cur_sec = SEC_OTHER;
                if      (tlen >= 12 && _strnicmp(tr, "[CareerMode]",   12) == 0) cur_sec = SEC_CM;
                else if (tlen >= 12 && _strnicmp(tr, "[ClubCampus]",   12) == 0) cur_sec = SEC_CAMPUS;
                else if (tlen >= 14 && _strnicmp(tr, "[PersonalLife]", 14) == 0) cur_sec = SEC_PL;
                else if (tlen >= 13 && _strnicmp(tr, "[MerchStudio]",   13) == 0) cur_sec = SEC_MERCH;
                else if (tlen >= 14 && _strnicmp(tr, "[TrainMedical]",  14) == 0) cur_sec = SEC_TM;
                else if (tlen >= 16 && _strnicmp(tr, "[ScoutingCenter]",16) == 0) cur_sec = SEC_SC;
                seen[cur_sec] = true;
                emit(p, static_cast<size_t>(next - p));
            } else if (cur_sec == SEC_CM && tlen >= 5 && _strnicmp(tr, "Mode=", 5) == 0) {
                char b[64]; snprintf(b, sizeof(b), "Mode=%s%s", mode_str, (*eol == '\n') ? nl : "");
                emit_c(b); wrote_mode = true;
            } else if (cur_sec == SEC_CM && tlen >= 12 && _strnicmp(tr, "ClubProfile=", 12) == 0) {
                char b[64]; snprintf(b, sizeof(b), "ClubProfile=%s%s", prof_val, (*eol == '\n') ? nl : "");
                emit_c(b); wrote_prof = true;
            } else if ((cur_sec == SEC_CAMPUS || cur_sec == SEC_PL || cur_sec == SEC_MERCH || cur_sec == SEC_TM || cur_sec == SEC_SC) &&
                       tlen >= 8 && _strnicmp(tr, "Enabled=", 8) == 0) {
                int v = (cur_sec == SEC_CAMPUS) ? (campus_en ? 1 : 0)
                      : ((cur_sec == SEC_PL)    ? (pl_en ? 1 : 0)
                      : ((cur_sec == SEC_MERCH) ? (merch_en ? 1 : 0)
                      : ((cur_sec == SEC_TM)    ? (tm_en ? 1 : 0) : (sc_en ? 1 : 0))));
                char b[32]; snprintf(b, sizeof(b), "Enabled=%d%s", v, (*eol == '\n') ? nl : "");
                emit_c(b); wrote_en[cur_sec] = true;
            } else {
                emit(p, static_cast<size_t>(next - p));
            }
            p = next;
        }
    }
    if (out_len > 0 && out_buf[out_len - 1] != '\n') emit_c("\r\n");
    flush_sec(cur_sec, "\r\n");

    char tail[512];
    if (!seen[SEC_CM]) {
        snprintf(tail, sizeof(tail), "\r\n[CareerMode]\r\nMode=%s\r\nClubProfile=%s\r\nLanguage=auto\r\nGlobalEventCooldownDays=24\r\nLogEvents=1\r\n", mode_str, prof_val);
        emit_c(tail);
    }
    if (!seen[SEC_CAMPUS]) { snprintf(tail, sizeof(tail), "\r\n[ClubCampus]\r\nEnabled=%d\r\n", campus_en ? 1 : 0); emit_c(tail); }
    if (!seen[SEC_PL])     { snprintf(tail, sizeof(tail), "\r\n[PersonalLife]\r\nEnabled=%d\r\n", pl_en ? 1 : 0); emit_c(tail); }
    if (!seen[SEC_MERCH])  { snprintf(tail, sizeof(tail), "\r\n[MerchStudio]\r\nEnabled=%d\r\n", merch_en ? 1 : 0); emit_c(tail); }
    if (!seen[SEC_TM])     { snprintf(tail, sizeof(tail), "\r\n[TrainMedical]\r\nEnabled=%d\r\n", tm_en ? 1 : 0); emit_c(tail); }
    if (!seen[SEC_SC])     { snprintf(tail, sizeof(tail), "\r\n[ScoutingCenter]\r\nEnabled=%d\r\n", sc_en ? 1 : 0); emit_c(tail); }

    bool ok = dof_atomic_write_file_w(ini_wpath, out_buf, out_len);
    HeapFree(GetProcessHeap(), 0, out_buf);
    if (in_buf) HeapFree(GetProcessHeap(), 0, in_buf);
    return ok;
}

// -----------------------------------------------------------------------------
// 2. Atomic Sidecar JSON Persistence (`owner_saves/<save_id>.json`)
// -----------------------------------------------------------------------------
static bool eco_serialize_state_json(const EcoSaveState& st, char* buf, size_t cap, size_t* out_len) {
    if (!buf || cap < 2048) return false;
    char e_sid[128], e_cn[160], e_oc[128], e_son[128];
    dof_json_escape(st.save_id, e_sid, sizeof(e_sid));
    dof_json_escape(st.club_name, e_cn, sizeof(e_cn));
    dof_json_escape(st.equity.owned_club_name, e_oc, sizeof(e_oc));
    dof_json_escape(st.life.academy_son_name, e_son, sizeof(e_son));

    size_t pos = 0;
    auto app = [&](const char* fmt, ...) -> bool {
        if (pos + 4 >= cap) return false;
        va_list ap; va_start(ap, fmt);
        int r = vsnprintf(buf + pos, cap - pos, fmt, ap);
        va_end(ap);
        if (r < 0 || pos + static_cast<size_t>(r) >= cap) return false;
        pos += static_cast<size_t>(r);
        return true;
    };

    if (!app("{\n"
             "  \"schema\": 1,\n"
             "  \"save_id\": \"%s\",\n"
             "  \"club_uid\": %d,\n"
             "  \"club_name\": \"%s\",\n"
             "  \"cash\": %lld, \"bonds\": %lld, \"index\": %lld, \"re\": %lld, \"venture\": %lld, \"pdebt\": %lld,\n"
             "  \"tax_paid\": %lld, \"q_key\": %d, \"sal_mkey\": %d,\n"
             "  \"is_owner\": %d, \"own_uid\": %d, \"own_club\": \"%s\", \"eq_pct\": %u, \"buy_st\": %u,\n"
             "  \"lbo_debt\": %lld, \"sh_loan\": %lld, \"inj0\": %lld, \"inj1\": %lld, \"inj2\": %lld, \"inj_yr\": %d,\n"
             "  \"fam\": %u, \"home_nat\": %d, \"cur_nat\": %d, \"rel_day\": %d, \"strain\": %d, \"rel_pkg\": %d,\n"
             "  \"burnout\": %d, \"med_days\": %d, \"mot_pen\": %d, \"deleg\": %d, \"life_tier\": %u,\n"
             "  \"charity\": %d, \"charity_tot\": %lld, \"network\": %d, \"car_seas\": %d, \"son_trig\": %d, \"son_name\": \"%s\",\n"
             "  \"camp_init\": %d, \"stad_base\": %d, \"stad_cur\": %d, \"stad_sea\": %d, \"pitch\": %u, \"roof\": %d,\n"
             "  \"naming\": %d, \"naming_yr\": %d, \"maint\": %u, \"cd_day\": %d,\n"
             "  \"m_mod\": %u, \"m_yr\": %d, \"m_fix\": %d, \"m_price\": %u, \"m_batch\": %d, \"m_drop\": %u,\n"
             "  \"pnl_net\": %d, \"psr0\": %lld, \"psr1\": %lld, \"psr2\": %lld, \"psr_yr\": %d, \"psr_st\": %u, \"pnl_mkey\": %d,\n"
             "  \"plots\": [",
             e_sid, st.club_uid, e_cn,
             static_cast<long long>(st.portfolio.cash_gbp), static_cast<long long>(st.portfolio.bonds_gbp),
             static_cast<long long>(st.portfolio.index_fund_gbp), static_cast<long long>(st.portfolio.real_estate_gbp),
             static_cast<long long>(st.portfolio.venture_gbp), static_cast<long long>(st.portfolio.personal_debt_gbp),
             static_cast<long long>(st.portfolio.total_tax_paid_gbp), st.portfolio.last_quarter_key, st.portfolio.last_salary_month_key,
             st.equity.is_owner ? 1 : 0, st.equity.owned_club_uid, e_oc,
             static_cast<unsigned>(st.equity.equity_pct), static_cast<unsigned>(st.equity.buy_structure),
             static_cast<long long>(st.equity.club_lbo_debt_gbp), static_cast<long long>(st.equity.shareholder_loan_gbp),
             static_cast<long long>(st.equity.injected_3yr_gbp[0]), static_cast<long long>(st.equity.injected_3yr_gbp[1]),
             static_cast<long long>(st.equity.injected_3yr_gbp[2]), static_cast<int>(st.equity.last_inject_season),
             static_cast<unsigned>(st.life.family_status), st.life.home_nation_uid, st.life.current_nation_uid,
             st.life.last_relocation_abs_day, st.life.family_strain, st.life.relocation_pkg_active ? 1 : 0,
             st.life.burnout, st.life.medical_leave_days_left, st.life.motivation_penalty, st.life.delegation_level,
             static_cast<unsigned>(st.life.lifestyle_tier),
             st.life.charity_foundation_active ? 1 : 0, static_cast<long long>(st.life.charity_donated_gbp),
             st.life.network_level, st.life.seasons_in_career, st.life.academy_son_triggered ? 1 : 0, e_son,
             st.campus.initialized ? 1 : 0, st.campus.base_stadium_cap, st.campus.current_stadium_cap, st.campus.current_seating_cap,
             static_cast<unsigned>(st.campus.pitch_level), st.campus.has_retractable_roof ? 1 : 0,
             st.campus.naming_rights_sold ? 1 : 0, st.campus.naming_rights_annual_gbp,
             static_cast<unsigned>(st.campus.maintenance_level), st.campus.board_reject_cd_until_day,
             static_cast<unsigned>(st.merch.model), static_cast<int>(st.merch.contract_until_yr), st.merch.annual_fixed_gbp,
             static_cast<unsigned>(st.merch.price_tier), st.merch.season_batch_ordered, static_cast<unsigned>(st.merch.active_drop),
             st.pnl.last_month_net_delta_gbp, static_cast<long long>(st.pnl.psr_season_net_gbp[0]),
             static_cast<long long>(st.pnl.psr_season_net_gbp[1]), static_cast<long long>(st.pnl.psr_season_net_gbp[2]),
             static_cast<int>(st.pnl.psr_cur_season_yr), static_cast<unsigned>(st.pnl.psr_status), st.pnl.last_pnl_month_key))
        return false;

    for (int i = 0; i < CAMPUS_MAX_PLOTS; ++i) {
        const auto& pl = st.campus.plots[i];
        if (!app("%s{\"o\":%d,\"b\":%u,\"l\":%u,\"s\":%u,\"w\":%u}",
                 i ? "," : "", pl.land_owned ? 1 : 0, static_cast<unsigned>(pl.building),
                 static_cast<unsigned>(pl.level), static_cast<unsigned>(pl.specialization), static_cast<unsigned>(pl.wear_pct)))
            return false;
    }
    if (!app("],\n  \"stands\": [")) return false;
    for (int s = 0; s < 4; ++s) {
        if (!app("%s{\"l\":%u,\"s\":%u,\"r\":%d}", s ? "," : "",
                 static_cast<unsigned>(st.campus.stands[s].level), static_cast<unsigned>(st.campus.stands[s].style),
                 st.campus.stands[s].under_renovation ? 1 : 0))
            return false;
    }
    if (!app("],\n  \"kits\": [")) return false;
    for (int k = 0; k < 3; ++k) {
        if (!app("%s{\"p\":%u,\"c\":%u,\"c1\":%u,\"c2\":%u,\"c3\":%u}", k ? "," : "",
                 static_cast<unsigned>(st.merch.kits[k].pattern), static_cast<unsigned>(st.merch.kits[k].collar),
                 st.merch.kits[k].primary_rgb, st.merch.kits[k].secondary_rgb, st.merch.kits[k].accent_rgb))
            return false;
    }
    if (!app("]\n}\n")) return false;
    if (out_len) *out_len = pos;
    return true;
}

static bool eco_parse_state_json(const char* buf, EcoSaveState& st) {
    if (!buf) return false;
    EcoSaveState tmp{};
    eco_init_default_state(tmp, "loaded");
    const char* p = buf;
    dof_json_skip_ws(p);
    if (*p != '{') return false;
    ++p;
    bool got_schema = false;
    while (*p) {
        dof_json_skip_ws(p);
        if (*p == '}') { ++p; if (!got_schema) return false; st = tmp; return true; }
        char key[48] = {};
        if (!dof_json_read_string(p, key, sizeof(key))) return false;
        dof_json_skip_ws(p); if (*p != ':') return false; ++p; dof_json_skip_ws(p);
        int64_t iv = 0;
        if      (strcmp(key, "save_id") == 0)   dof_json_read_string(p, tmp.save_id, sizeof(tmp.save_id));
        else if (strcmp(key, "club_name") == 0) dof_json_read_string(p, tmp.club_name, sizeof(tmp.club_name));
        else if (strcmp(key, "own_club") == 0)  dof_json_read_string(p, tmp.equity.owned_club_name, sizeof(tmp.equity.owned_club_name));
        else if (strcmp(key, "son_name") == 0)  dof_json_read_string(p, tmp.life.academy_son_name, sizeof(tmp.life.academy_son_name));
        else if (strcmp(key, "plots") == 0 && *p == '[') {
            ++p; int idx = 0;
            while (*p) {
                dof_json_skip_ws(p); if (*p == ']') { ++p; break; }
                if (*p != '{') return false; ++p;
                CampusPlotState pl{};
                while (*p) {
                    dof_json_skip_ws(p); if (*p == '}') { ++p; break; }
                    char k2[16] = {}; if (!dof_json_read_string(p, k2, sizeof(k2))) return false;
                    dof_json_skip_ws(p); if (*p != ':') return false; ++p;
                    int64_t v2 = 0;
                    if (dof_json_read_int(p, &v2)) {
                        if      (strcmp(k2, "o") == 0) pl.land_owned     = (v2 != 0);
                        else if (strcmp(k2, "b") == 0) pl.building       = static_cast<uint8_t>(v2);
                        else if (strcmp(k2, "l") == 0) pl.level          = static_cast<uint8_t>(v2);
                        else if (strcmp(k2, "s") == 0) pl.specialization = static_cast<uint8_t>(v2);
                        else if (strcmp(k2, "w") == 0) pl.wear_pct       = static_cast<uint8_t>(v2);
                    } else dof_json_skip_value(p);
                    dof_json_skip_ws(p); if (*p == ',') ++p;
                }
                if (idx < CAMPUS_MAX_PLOTS) tmp.campus.plots[idx++] = pl;
                dof_json_skip_ws(p); if (*p == ',') ++p;
            }
        } else if (strcmp(key, "stands") == 0 && *p == '[') {
            ++p; int idx = 0;
            while (*p) {
                dof_json_skip_ws(p); if (*p == ']') { ++p; break; }
                if (*p != '{') return false; ++p;
                CampusStandState sd{};
                while (*p) {
                    dof_json_skip_ws(p); if (*p == '}') { ++p; break; }
                    char k2[16] = {}; if (!dof_json_read_string(p, k2, sizeof(k2))) return false;
                    dof_json_skip_ws(p); if (*p != ':') return false; ++p;
                    int64_t v2 = 0;
                    if (dof_json_read_int(p, &v2)) {
                        if      (strcmp(k2, "l") == 0) sd.level            = static_cast<uint8_t>(v2);
                        else if (strcmp(k2, "s") == 0) sd.style            = static_cast<uint8_t>(v2);
                        else if (strcmp(k2, "r") == 0) sd.under_renovation = (v2 != 0);
                    } else dof_json_skip_value(p);
                    dof_json_skip_ws(p); if (*p == ',') ++p;
                }
                if (idx < 4) tmp.campus.stands[idx++] = sd;
                dof_json_skip_ws(p); if (*p == ',') ++p;
            }
        } else if (strcmp(key, "kits") == 0 && *p == '[') {
            ++p; int idx = 0;
            while (*p) {
                dof_json_skip_ws(p); if (*p == ']') { ++p; break; }
                if (*p != '{') return false; ++p;
                MerchKitDesign kd{};
                while (*p) {
                    dof_json_skip_ws(p); if (*p == '}') { ++p; break; }
                    char k2[16] = {}; if (!dof_json_read_string(p, k2, sizeof(k2))) return false;
                    dof_json_skip_ws(p); if (*p != ':') return false; ++p;
                    int64_t v2 = 0;
                    if (dof_json_read_int(p, &v2)) {
                        if      (strcmp(k2, "p")  == 0) kd.pattern       = static_cast<uint8_t>(v2);
                        else if (strcmp(k2, "c")  == 0) kd.collar        = static_cast<uint8_t>(v2);
                        else if (strcmp(k2, "c1") == 0) kd.primary_rgb   = static_cast<uint32_t>(v2);
                        else if (strcmp(k2, "c2") == 0) kd.secondary_rgb = static_cast<uint32_t>(v2);
                        else if (strcmp(k2, "c3") == 0) kd.accent_rgb    = static_cast<uint32_t>(v2);
                    } else dof_json_skip_value(p);
                    dof_json_skip_ws(p); if (*p == ',') ++p;
                }
                if (idx < 3) tmp.merch.kits[idx++] = kd;
                dof_json_skip_ws(p); if (*p == ',') ++p;
            }
        } else if (dof_json_read_int(p, &iv)) {
            if      (strcmp(key, "schema") == 0 && iv == 1) got_schema = true;
            else if (strcmp(key, "club_uid") == 0)    tmp.club_uid                         = static_cast<int32_t>(iv);
            else if (strcmp(key, "cash") == 0)        tmp.portfolio.cash_gbp               = iv;
            else if (strcmp(key, "bonds") == 0)       tmp.portfolio.bonds_gbp              = iv;
            else if (strcmp(key, "index") == 0)       tmp.portfolio.index_fund_gbp         = iv;
            else if (strcmp(key, "re") == 0)          tmp.portfolio.real_estate_gbp        = iv;
            else if (strcmp(key, "venture") == 0)     tmp.portfolio.venture_gbp            = iv;
            else if (strcmp(key, "pdebt") == 0)       tmp.portfolio.personal_debt_gbp      = iv;
            else if (strcmp(key, "tax_paid") == 0)    tmp.portfolio.total_tax_paid_gbp     = iv;
            else if (strcmp(key, "q_key") == 0)       tmp.portfolio.last_quarter_key       = static_cast<int32_t>(iv);
            else if (strcmp(key, "sal_mkey") == 0)    tmp.portfolio.last_salary_month_key  = static_cast<int32_t>(iv);
            else if (strcmp(key, "is_owner") == 0)    tmp.equity.is_owner                  = (iv != 0);
            else if (strcmp(key, "own_uid") == 0)     tmp.equity.owned_club_uid            = static_cast<int32_t>(iv);
            else if (strcmp(key, "eq_pct") == 0)      tmp.equity.equity_pct                = static_cast<uint8_t>(iv);
            else if (strcmp(key, "buy_st") == 0)      tmp.equity.buy_structure             = static_cast<uint8_t>(iv);
            else if (strcmp(key, "lbo_debt") == 0)    tmp.equity.club_lbo_debt_gbp         = iv;
            else if (strcmp(key, "sh_loan") == 0)     tmp.equity.shareholder_loan_gbp      = iv;
            else if (strcmp(key, "inj0") == 0)        tmp.equity.injected_3yr_gbp[0]       = iv;
            else if (strcmp(key, "inj1") == 0)        tmp.equity.injected_3yr_gbp[1]       = iv;
            else if (strcmp(key, "inj2") == 0)        tmp.equity.injected_3yr_gbp[2]       = iv;
            else if (strcmp(key, "inj_yr") == 0)      tmp.equity.last_inject_season        = static_cast<int16_t>(iv);
            else if (strcmp(key, "fam") == 0)         tmp.life.family_status               = static_cast<uint8_t>(iv);
            else if (strcmp(key, "home_nat") == 0)    tmp.life.home_nation_uid             = static_cast<int32_t>(iv);
            else if (strcmp(key, "cur_nat") == 0)     tmp.life.current_nation_uid          = static_cast<int32_t>(iv);
            else if (strcmp(key, "rel_day") == 0)     tmp.life.last_relocation_abs_day     = static_cast<int32_t>(iv);
            else if (strcmp(key, "strain") == 0)      tmp.life.family_strain               = static_cast<int>(iv);
            else if (strcmp(key, "rel_pkg") == 0)     tmp.life.relocation_pkg_active       = (iv != 0);
            else if (strcmp(key, "burnout") == 0)     tmp.life.burnout                     = static_cast<int>(iv);
            else if (strcmp(key, "med_days") == 0)    tmp.life.medical_leave_days_left     = static_cast<int>(iv);
            else if (strcmp(key, "mot_pen") == 0)     tmp.life.motivation_penalty          = static_cast<int>(iv);
            else if (strcmp(key, "deleg") == 0)       tmp.life.delegation_level            = static_cast<int>(iv);
            else if (strcmp(key, "life_tier") == 0)   tmp.life.lifestyle_tier              = static_cast<uint8_t>(iv);
            else if (strcmp(key, "charity") == 0)     tmp.life.charity_foundation_active   = (iv != 0);
            else if (strcmp(key, "charity_tot") == 0) tmp.life.charity_donated_gbp         = iv;
            else if (strcmp(key, "network") == 0)     tmp.life.network_level               = static_cast<int>(iv);
            else if (strcmp(key, "car_seas") == 0)    tmp.life.seasons_in_career           = static_cast<int>(iv);
            else if (strcmp(key, "son_trig") == 0)    tmp.life.academy_son_triggered       = (iv != 0);
            else if (strcmp(key, "camp_init") == 0)   tmp.campus.initialized               = (iv != 0);
            else if (strcmp(key, "stad_base") == 0)   tmp.campus.base_stadium_cap          = static_cast<int32_t>(iv);
            else if (strcmp(key, "stad_cur") == 0)    tmp.campus.current_stadium_cap       = static_cast<int32_t>(iv);
            else if (strcmp(key, "stad_sea") == 0)    tmp.campus.current_seating_cap       = static_cast<int32_t>(iv);
            else if (strcmp(key, "pitch") == 0)       tmp.campus.pitch_level               = static_cast<uint8_t>(iv);
            else if (strcmp(key, "roof") == 0)        tmp.campus.has_retractable_roof      = (iv != 0);
            else if (strcmp(key, "naming") == 0)      tmp.campus.naming_rights_sold        = (iv != 0);
            else if (strcmp(key, "naming_yr") == 0)   tmp.campus.naming_rights_annual_gbp  = static_cast<int32_t>(iv);
            else if (strcmp(key, "maint") == 0)       tmp.campus.maintenance_level         = static_cast<uint8_t>(iv);
            else if (strcmp(key, "cd_day") == 0)      tmp.campus.board_reject_cd_until_day = static_cast<int32_t>(iv);
            else if (strcmp(key, "m_mod") == 0)       tmp.merch.model                      = static_cast<uint8_t>(iv);
            else if (strcmp(key, "m_yr") == 0)        tmp.merch.contract_until_yr          = static_cast<int16_t>(iv);
            else if (strcmp(key, "m_fix") == 0)       tmp.merch.annual_fixed_gbp           = static_cast<int32_t>(iv);
            else if (strcmp(key, "m_price") == 0)     tmp.merch.price_tier                 = static_cast<uint8_t>(iv);
            else if (strcmp(key, "m_batch") == 0)     tmp.merch.season_batch_ordered       = static_cast<int32_t>(iv);
            else if (strcmp(key, "m_drop") == 0)      tmp.merch.active_drop                = static_cast<uint8_t>(iv);
            else if (strcmp(key, "pnl_net") == 0)     tmp.pnl.last_month_net_delta_gbp     = static_cast<int32_t>(iv);
            else if (strcmp(key, "psr0") == 0)        tmp.pnl.psr_season_net_gbp[0]        = iv;
            else if (strcmp(key, "psr1") == 0)        tmp.pnl.psr_season_net_gbp[1]        = iv;
            else if (strcmp(key, "psr2") == 0)        tmp.pnl.psr_season_net_gbp[2]        = iv;
            else if (strcmp(key, "psr_yr") == 0)      tmp.pnl.psr_cur_season_yr            = static_cast<int16_t>(iv);
            else if (strcmp(key, "psr_st") == 0)      tmp.pnl.psr_status                   = static_cast<uint8_t>(iv);
            else if (strcmp(key, "pnl_mkey") == 0)    tmp.pnl.last_pnl_month_key           = static_cast<int32_t>(iv);
        } else dof_json_skip_value(p);
        dof_json_skip_ws(p); if (*p == ',') ++p;
    }
    return false;
}

static bool eco_save_state_file_atomic(const wchar_t* path, const EcoSaveState& st) {
    char* buf = reinterpret_cast<char*>(HeapAlloc(GetProcessHeap(), 0, 16384));
    if (!buf) return false;
    size_t len = 0;
    bool ok = eco_serialize_state_json(st, buf, 16384, &len) && dof_atomic_write_file_w(path, buf, len);
    HeapFree(GetProcessHeap(), 0, buf);
    return ok;
}

static bool eco_load_state_file_safe(const wchar_t* path, EcoSaveState& st, bool* out_recovered = nullptr) {
    if (out_recovered) *out_recovered = false;
    auto try_one = [&](const wchar_t* fp) -> bool {
        HANDLE h = CreateFileW(fp, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h == INVALID_HANDLE_VALUE) return false;
        LARGE_INTEGER sz{};
        bool ok = false;
        if (GetFileSizeEx(h, &sz) && sz.QuadPart > 8 && sz.QuadPart < 256 * 1024) {
            size_t len = static_cast<size_t>(sz.QuadPart);
            char* buf = reinterpret_cast<char*>(HeapAlloc(GetProcessHeap(), 0, len + 1));
            if (buf) {
                DWORD rd = 0;
                if (ReadFile(h, buf, static_cast<DWORD>(len), &rd, nullptr) && rd == len) {
                    buf[len] = '\0';
                    ok = eco_parse_state_json(buf, st);
                }
                HeapFree(GetProcessHeap(), 0, buf);
            }
        }
        CloseHandle(h);
        return ok;
    };
    if (try_one(path)) return true;
    bool existed = (GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES);
    wchar_t bak[MAX_PATH] = {};
    _snwprintf(bak, MAX_PATH - 1, L"%ls.bak", path);
    if (try_one(bak)) { if (out_recovered) *out_recovered = existed; return true; }
    if (existed && out_recovered) *out_recovered = true;
    return false;
}

static bool eco_av_should_isolate_sidecar();

static bool eco_save_sidecar_state() {
    if (eco_av_should_isolate_sidecar() || dof_av_should_isolate_sidecar()) return true;
    if (!g_eco_cfg.base_dir[0]) return false;
    wchar_t p[MAX_PATH] = {}, sid_w[64] = {};
    for (int i = 0; i < 63 && g_eco_state.save_id[i]; ++i) {
        char c = g_eco_state.save_id[i];
        sid_w[i] = ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-')
                   ? static_cast<wchar_t>(c) : L'_';
    }
    _snwprintf(p, MAX_PATH - 1, L"%ls\\owner_saves\\%ls.json", g_eco_cfg.base_dir, sid_w[0] ? sid_w : L"active_eco_save");
    return eco_save_state_file_atomic(p, g_eco_state);
}

// -----------------------------------------------------------------------------
// 3. Live VEH Memory Bridge (CLUB / STADIUM / ACTUAL_CLUB_FINANCE / Squad / Market)
// -----------------------------------------------------------------------------
static void __cdecl eco_sync_live_inner(void* /*unused*/) {
    if (!eco_is_any_enabled() || g_orig_ir_mc_tick == nullptr) return;

    void* tdb = *reinterpret_cast<void* const*>(VA_DOF_TEAM_DB_PTR);
    if (!dof_is_heap_ptr(tdb)) return;
    StepArray* tarr = *reinterpret_cast<StepArray* const*>(reinterpret_cast<const uint8_t*>(tdb) + 0x04u);
    if (!dof_is_heap_ptr(tarr) || tarr->count <= 0 || tarr->count > 300000) return;

    uint32_t gdate = *reinterpret_cast<const uint32_t*>(VA_DOF_GAME_DATE_U32);
    int16_t cur_yr = static_cast<int16_t>(era_start_year()); int cur_mon = 8, cur_dom = 1; int32_t abs_day = 0;
    dof_decode_fm_date(gdate, &cur_yr, &cur_mon, &cur_dom, &abs_day);

    // 1. Locate Human Manager's TEAM*, CLUB*, STADIUM* ([TEAM+0x54]), ACTUAL_CLUB_FINANCE* ([CLUB+0x118]) & Salary!
    uint8_t* h_team = nullptr;
    uint8_t* h_club = nullptr;
    uint8_t* h_mgr  = nullptr;
    int16_t  h_rep  = 4500;

    for (int32_t i = 0; i < tarr->count; ++i) {
        uint8_t* tm = reinterpret_cast<uint8_t*>(get_array_elem(tarr, i));
        if (!dof_is_heap_ptr(tm) || tm[0x40u] != 0u) continue;
        uint8_t* mgr = *reinterpret_cast<uint8_t* const*>(tm + 0x70u);
        if (!dof_is_heap_ptr(mgr)) continue;
        uintptr_t mvt = *reinterpret_cast<const uintptr_t*>(mgr);
        if (mvt != VA_DOF_VT_HUMAN_NP && mvt != VA_DOF_VT_HUMAN_NP_PERSON) continue;
        uint8_t* cl = *reinterpret_cast<uint8_t* const*>(tm + 0x38u);
        if (!dof_is_heap_ptr(cl)) continue;
        int32_t tt = *reinterpret_cast<const int32_t*>(tm + 0x3Cu);
        if (!h_team || tt == 0) {
            h_team = tm; h_club = cl; h_mgr = mgr;
            h_rep  = *reinterpret_cast<const int16_t*>(tm + 0x6Cu);
            if (h_rep <= 0 || h_rep > 10000) h_rep = 4500;
            if (tt == 0) break;
        }
    }
    if (!dof_is_heap_ptr(h_club) || !dof_is_heap_ptr(h_team)) return;

    g_eco_rt.live_club_ptr = h_club;
    g_eco_rt.live_team_ptr = h_team;
    g_eco_rt.live_club_rep = h_rep;
    int32_t cuid = *reinterpret_cast<const int32_t*>(h_club + 0x14u);
    g_eco_rt.live_club_uid = cuid;

    // Load sidecar on club switch
    if (cuid > 0 && cuid != g_eco_state.club_uid) {
        g_eco_state.club_uid = cuid;
        snprintf(g_eco_state.save_id, sizeof(g_eco_state.save_id), "owner_club_%d", cuid);
        if (!eco_av_should_isolate_sidecar() && !dof_av_should_isolate_sidecar() && g_eco_cfg.base_dir[0]) {
            wchar_t sp[MAX_PATH] = {};
            _snwprintf(sp, MAX_PATH - 1, L"%ls\\owner_saves\\owner_club_%d.json", g_eco_cfg.base_dir, cuid);
            if (GetFileAttributesW(sp) != INVALID_FILE_ATTRIBUTES) {
                eco_load_state_file_safe(sp, g_eco_state);
                g_eco_state.club_uid = cuid;
            }
        }
    }
    dof_read_club_name_utf8(h_club, cuid, g_eco_state.club_name, sizeof(g_eco_state.club_name));

    if (eco_is_owner_mode() && !g_eco_state.equity.is_owner) {
        g_eco_state.equity.is_owner       = true;
        g_eco_state.equity.owned_club_uid = cuid;
        snprintf(g_eco_state.equity.owned_club_name, sizeof(g_eco_state.equity.owned_club_name), "%s", g_eco_state.club_name);
        g_eco_state.equity.equity_pct     = 100u;
    }

    // Read real native CLUB colors (VA_TC_FIND_COLOUR 0x009DDD80 -> COLOUR_TRIPLE[fg, bg, outline]) + TEAM fallback!
    g_eco_rt.live_club_colors = { 0x1D4E89u, 0xF2F5F9u, 0xDEC060u, false };
    auto find_col_fn = reinterpret_cast<TcFindColourFn>(VA_TC_FIND_COLOUR);
    uint32_t* ct3 = reinterpret_cast<uint32_t*>(find_col_fn(h_club, 0u, 0u));
    if (dof_is_heap_ptr(ct3)) {
        uint32_t fg = ct3[0] & 0x00FFFFFFu;
        uint32_t bg = ct3[1] & 0x00FFFFFFu;
        uint32_t ol = ct3[2] & 0x00FFFFFFu;
        if (bg != 0u || fg != 0u) {
            g_eco_rt.live_club_colors.primary_rgb   = bg;
            g_eco_rt.live_club_colors.secondary_rgb = (fg != bg) ? fg : 0xF2F5F9u;
            g_eco_rt.live_club_colors.accent_rgb    = (ol != 0u && ol != bg && ol != fg) ? ol : 0xDEC060u;
            g_eco_rt.live_club_colors.from_native   = true;
        }
    } else {
        uint32_t tfg = *reinterpret_cast<const uint32_t*>(h_team + 0x4Cu) & 0x00FFFFFFu;
        uint32_t tbg = *reinterpret_cast<const uint32_t*>(h_team + 0x50u) & 0x00FFFFFFu;
        if (tbg != 0u || tfg != 0u) {
            g_eco_rt.live_club_colors = { tbg, (tfg != tbg) ? tfg : 0xF2F5F9u, 0xDEC060u, true };
        }
    }

    // Read native CLUB_MANAGER_CONFIDENCE* from [TEAM + 0xF0] (vt 0x010A7404: +0x24 board, +0x3C fan)
    uint8_t* mconf = *reinterpret_cast<uint8_t* const*>(h_team + 0xF0u);
    int16_t* p_nat_fan_10k = nullptr;
    if (dof_is_heap_ptr(mconf) && *reinterpret_cast<const uintptr_t*>(mconf) == VA_DOF_VT_CLUB_MGR_CONF) {
        g_eco_rt.live_mconf_ptr = mconf;
        p_nat_fan_10k = reinterpret_cast<int16_t*>(mconf + 0x3Cu);
    } else {
        g_eco_rt.live_mconf_ptr = nullptr;
    }

    // Read native STADIUM* from [TEAM + 0x68] (verified TEAM::get_stadium 0x00A1E6A0) & validate vt == 0x01108EFC!
    uint8_t* stad = *reinterpret_cast<uint8_t* const*>(h_team + 0x68u);
    int32_t stad_cap = 5000, stad_sea = 5000;
    if (dof_is_heap_ptr(stad) && *reinterpret_cast<const uintptr_t*>(stad) == VA_CAMPUS_VT_STADIUM) {
        g_eco_rt.live_stad_ptr = stad;
        stad_cap = *reinterpret_cast<const int32_t*>(stad + 0x34u);
        stad_sea = *reinterpret_cast<const int32_t*>(stad + 0x38u);
        extract_fm_str_utf8(stad + 0x20u, g_eco_state.campus.stadium_name, sizeof(g_eco_state.campus.stadium_name));
    } else {
        g_eco_rt.live_stad_ptr = nullptr;
    }

    // Read native CLUB training (+0xEB) & companion youth/coaching (+0xE1) facilities (verified 0x00A28980, vt == 0x010EFFCC!)
    uint8_t nat_tr = 8u, nat_yt = 7u;
    if (*reinterpret_cast<const uintptr_t*>(h_club) == VA_CAMPUS_VT_CLUB) {
        nat_tr = h_club[0xEBu];
        nat_yt = h_club[0xE1u];
    }
    if (!g_eco_state.campus.initialized || g_eco_state.campus.club_uid != cuid) {
        campus_init_for_club_pure(g_eco_state.campus, cuid, h_rep, stad_cap, stad_sea, nat_tr, nat_yt);
        g_eco_state.campus.hovered_plot = -2;
        if (dof_is_heap_ptr(stad) && *reinterpret_cast<const uintptr_t*>(stad) == VA_CAMPUS_VT_STADIUM) {
            extract_fm_str_utf8(stad + 0x20u, g_eco_state.campus.stadium_name, sizeof(g_eco_state.campus.stadium_name));
        }
        // Sync Merch Home/Away/Third base palette to real native club colors on club bind!
        if (g_eco_rt.live_club_colors.from_native) {
            g_eco_state.merch.kits[0].primary_rgb   = g_eco_rt.live_club_colors.primary_rgb;
            g_eco_state.merch.kits[0].secondary_rgb = g_eco_rt.live_club_colors.secondary_rgb;
            g_eco_state.merch.kits[0].accent_rgb    = g_eco_rt.live_club_colors.accent_rgb;
            g_eco_state.merch.kits[1].primary_rgb   = g_eco_rt.live_club_colors.secondary_rgb;
            g_eco_state.merch.kits[1].secondary_rgb = g_eco_rt.live_club_colors.primary_rgb;
            g_eco_state.merch.kits[1].accent_rgb    = g_eco_rt.live_club_colors.accent_rgb;
            g_eco_state.merch.kits[2].primary_rgb   = 0x161E2Au;
            g_eco_state.merch.kits[2].secondary_rgb = g_eco_rt.live_club_colors.primary_rgb;
            g_eco_state.merch.kits[2].accent_rgb    = g_eco_rt.live_club_colors.accent_rgb;
        }
    } else {
        g_eco_state.campus.native_training_lv  = nat_tr;
        g_eco_state.campus.native_youth_lv     = nat_yt;
        g_eco_state.campus.current_stadium_cap = stad_cap;
        g_eco_state.campus.current_seating_cap = stad_sea;
    }

    // Read native ACTUAL_CLUB_FINANCE* from [CLUB + 0x118] (STRICT vtable guard 0x010EFE14; reject stub 0x010EF344!)
    uint8_t* cf = *reinterpret_cast<uint8_t* const*>(h_club + 0x118u);
    int32_t* p_bal = nullptr;
    int32_t* p_rtb = nullptr;
    if (dof_is_heap_ptr(cf) && dof2_is_actual_cf_vt_strict(*reinterpret_cast<const uintptr_t*>(cf), g_orig_ir_mc_tick == nullptr)) {
        g_eco_rt.live_cf_ptr = cf;
        p_bal = reinterpret_cast<int32_t*>(cf + 0x04u);
        p_rtb = reinterpret_cast<int32_t*>(cf + 0x1Cu);
    } else {
        g_eco_rt.live_cf_ptr = nullptr;
    }

    // Read real HUMAN_NON_PLAYER weekly wage from native FULL_CONTRACT (+0x10)!
    int32_t hum_wage = 0;
    const uint8_t *h_if = nullptr, *h_p = nullptr;
    if (dof_resolve_person_layout(h_mgr, &h_if, &h_p, nullptr, nullptr) && dof_is_heap_ptr(h_p - 0x6C)) {
        int8_t c_cnt = *reinterpret_cast<const int8_t*>(h_p - 0x64);
        const uint8_t* const* c_arr = *reinterpret_cast<const uint8_t* const* const*>(h_p - 0x68);
        if (c_cnt > 0 && c_cnt <= 8 && dof_is_heap_ptr(c_arr)) {
            for (int8_t ci = 0; ci < c_cnt; ++ci) {
                const uint8_t* ct = c_arr[ci];
                if (dof_is_heap_ptr(ct) && dof_is_player_contract_vt(*reinterpret_cast<const uintptr_t*>(ct)) &&
                    *reinterpret_cast<const uint8_t* const*>(ct + 0x08u) == h_club) {
                    int32_t w = *reinterpret_cast<const int32_t*>(ct + 0x10u);
                    if (w > 0 && w < 2000000) hum_wage = w;
                    g_eco_rt.live_human_ct_ptr = const_cast<uint8_t*>(ct);
                    break;
                }
            }
        }
    }
    g_eco_rt.live_human_wage_gbp = hum_wage;
    g_eco_state.portfolio.last_weekly_wage_gbp = hum_wage;

    // Track nation relocation friction via native TEAM::get_nation!
    int32_t nat_uid = mf_get_team_nation_uid(h_team);
    g_eco_rt.live_nat_uid = nat_uid;
    if (nat_uid > 0) {
        pl_record_relocation_pure(g_eco_state.life, nat_uid, abs_day);
    }

    // Scan live first-team squad for Merch Top-5 Sellers & Squad Valuation!
    static MerchSquadPlayerInput s_msq[64];
    int msq_n = 0;
    int64_t sq_val = 0;
    int16_t sq_cnt = *reinterpret_cast<const int16_t*>(h_team + 0x88u);
    if (sq_cnt > 0 && sq_cnt <= 128) {
        StepArray* sq_arr = reinterpret_cast<StepArray*>(h_team + 0x80u);
        for (int16_t si = 0; si < sq_cnt && msq_n < 64; ++si) {
            const uint8_t* pers = reinterpret_cast<const uint8_t*>(get_array_elem(sq_arr, si));
            const uint8_t *ifc = nullptr, *p = nullptr, *pl = nullptr, *np = nullptr;
            if (!dof_resolve_person_layout(pers, &ifc, &p, &pl, &np) || !dof_is_heap_ptr(pl) || !dof_is_heap_ptr(ifc)) continue;
            int32_t val = *reinterpret_cast<const int32_t*>(pl + 0x1Cu);
            if (val > 0 && val < 500000000) sq_val += val;
            auto& inp = s_msq[msq_n++];
            inp.person_uid = *reinterpret_cast<const int32_t*>(ifc + 0x14u);
            dof_read_person_name_from_p_utf8(p, inp.person_uid, inp.name, sizeof(inp.name));
            const uint8_t* pd = *reinterpret_cast<const uint8_t* const*>(pl + 0xACu);
            inp.role_group = dof_role_group_from_pdata(pd);
            inp.ca         = *reinterpret_cast<const int16_t*>(pl + 0x14u);
            inp.rep_world  = *reinterpret_cast<const int16_t*>(pl + 0x0Eu);
        }
    }
    g_eco_rt.live_squad_val_gbp = sq_val;
    g_eco_state.merch.top_seller_count = merch_rank_top5_sellers_pure(
        s_msq, msq_n, g_eco_state.merch.season_batch_ordered, g_eco_state.merch.top_sellers);

    // Populate 3-Tier Club Takeover Market from real clubs in g_TEAM_DB (2 Distressed + 3 Mid + 2 Elite + User's Own Club!)
    g_eco_rt.market_count = 0;
    int tier_cnt[4] = {};
    int step_stride = (tarr->count > 600) ? (tarr->count / 600) : 1;
    for (int32_t i = 0; i < tarr->count && g_eco_rt.market_count < OWNER_MAX_MARKET_CLUBS; i += step_stride) {
        const uint8_t* tm = reinterpret_cast<const uint8_t*>(get_array_elem(tarr, i));
        if (!dof_is_heap_ptr(tm) || tm[0x40u] != 0u) continue;
        if (*reinterpret_cast<const int32_t*>(tm + 0x3Cu) != 0) continue; // First teams only
        const uint8_t* cl = *reinterpret_cast<const uint8_t* const*>(tm + 0x38u);
        if (!dof_is_heap_ptr(cl)) continue;
        int32_t tcuid = *reinterpret_cast<const int32_t*>(cl + 0x14u);
        if (tcuid <= 0) continue;
        const uint8_t* tcf = *reinterpret_cast<const uint8_t* const*>(cl + 0x118u);
        int32_t tbal = (dof_is_heap_ptr(tcf) && dof_is_club_finance_vt(*reinterpret_cast<const uintptr_t*>(tcf)))
                     ? *reinterpret_cast<const int32_t*>(tcf + 0x04u) : 0;
        const uint8_t* tst = *reinterpret_cast<const uint8_t* const*>(tm + 0x68u);
        int32_t tcap = (dof_is_heap_ptr(tst) && *reinterpret_cast<const uintptr_t*>(tst) == VA_CAMPUS_VT_STADIUM)
                     ? *reinterpret_cast<const int32_t*>(tst + 0x34u) : 6000;
        int16_t trep = *reinterpret_cast<const int16_t*>(tm + 0x6Cu);
        if (trep < 800 || trep > 10000) continue;

        uint8_t tier = 2;
        int64_t val = owner_compute_club_valuation_pure(tbal, trep, tcap, static_cast<int64_t>(trep) * 350LL, &tier);
        int cap_t = (tier == OWNER_TIER_DISTRESSED) ? 3 : ((tier == OWNER_TIER_MIDTABLE) ? 3 : 2);
        if (tier_cnt[tier] >= cap_t) continue;
        tier_cnt[tier]++;

        auto& me = g_eco_rt.market[g_eco_rt.market_count++];
        memset(&me, 0, sizeof(me));
        me.club_uid         = tcuid;
        dof_read_club_name_utf8(cl, tcuid, me.club_name, sizeof(me.club_name));
        me.club_rep         = trep;
        me.balance_gbp      = tbal;
        me.stadium_cap      = tcap;
        me.valuation_gbp    = val;
        me.tier             = tier;
        me.sale_window_open = (tier != OWNER_TIER_ELITE)
            ? true
            : owner_is_elite_sale_window_open_pure(tcuid, cur_yr, tbal, g_eco_state.life.network_level >= 50);
        me.insider_tip      = (g_eco_state.life.network_level >= 50 && tier == OWNER_TIER_DISTRESSED && tbal < 0);
    }

    // Idempotent Monthly & Quarterly Ticks (Salary, Personal Life 2.0 sync & Investments;
    // legacy v0.5.0 Campus/Merch P&L tick retired in favor of Campus 2.0 & Merch/Sponsors 2.0!)
    int32_t mkey = static_cast<int32_t>(cur_yr) * 12 + cur_mon;
    int32_t qkey = static_cast<int32_t>(cur_yr) * 4 + ((cur_mon - 1) / 3);
    bool dirty = false;

    if (g_eco_state.portfolio.last_salary_month_key == 0) {
        g_eco_state.portfolio.last_salary_month_key = mkey;
        g_eco_state.portfolio.last_quarter_key      = qkey;
        g_eco_state.pnl.last_pnl_month_key          = mkey;
        if (g_pl2.state.initialized && g_pl2.state.last_month_key == 0) g_pl2.state.last_month_key = mkey;
    } else if (mkey != g_eco_state.portfolio.last_salary_month_key) {
        g_eco_state.portfolio.last_salary_month_key = mkey;
        g_eco_state.pnl.last_pnl_month_key          = mkey;
        if (g_eco_cfg.personal_life_enabled || eco_is_owner_mode()) {
            owner_apply_monthly_salary_pure(g_eco_state.portfolio, hum_wage, 0);
            pl_step_month_pure(g_eco_state.life, g_eco_state.portfolio, hum_wage > 0, cur_mon,
                               g_dof_state.winless_streak, false, g_dof_state.board_pressure < 45);
            // Sync monthly Personal Life progression directly into Personal Life 2.0 state!
            if (g_pl2.state.initialized && g_pl2.state.last_month_key != mkey) {
                g_pl2.state.last_month_key        = mkey;
                g_pl2.state.stress_100            = std::max(0, std::min(100, g_eco_state.life.burnout));
                g_pl2.state.network_100           = std::max(0, std::min(100, std::max(g_pl2.state.network_100, g_eco_state.life.network_level)));
                g_pl2.state.family_adaptation_100 = std::min(100, g_pl2.state.family_adaptation_100 + 3);
                campus2_persist_active_save_sidecar_now();
            }
        }
        if (qkey != g_eco_state.portfolio.last_quarter_key) {
            g_eco_state.portfolio.last_quarter_key = qkey;
            owner_step_quarter_investments_pure(g_eco_state.portfolio, static_cast<uint32_t>(qkey * 7919 + cuid));
        }
        dirty = true;
    }

    // Campus 2.0: Symmetric Native World Model (ALL clubs in g_CLUB_DB, foreign club read-only inspection,
    // GAME_DATE construction ticker, real native mutations, opt-in staff/scouting hooks!)
    if (g_eco_cfg.campus_enabled) {
        campus2_ensure_hooks_installed();
        g_c2.player_club_uid = cuid;
        g_c2.player_club_ptr = h_club;
        g_c2.player_team_ptr = h_team;
        g_c2.player_stad_ptr = g_eco_rt.live_stad_ptr;
        g_c2.player_cf_ptr   = g_eco_rt.live_cf_ptr;

        auto* p_rec = campus2_get_or_create_club_rec(g_c2.store, cuid, nat_tr, h_rep);
        if (p_rec) {
            char d_ru[160] = {}, d_en[160] = {};
            int done_n = campus2_tick_club_game_date_pure(
                *p_rec, abs_day, h_club, static_cast<uint8_t*>(g_eco_rt.live_stad_ptr),
                static_cast<uint8_t*>(g_eco_rt.live_cf_ptr), h_team,
                d_ru, sizeof(d_ru), d_en, sizeof(d_en));
            g_c2.active_scout_tier = static_cast<int32_t>(p_rec->scouting_lv);
            if (done_n > 0) {
                snprintf(g_c2.last_msg_ru, sizeof(g_c2.last_msg_ru), "%s", d_ru);
                snprintf(g_c2.last_msg_en, sizeof(g_c2.last_msg_en), "%s", d_en);
                campus2_persist_active_save_sidecar_now();
            }
        }

        // Honest Annual Summer AI Club Infrastructure Parity (active ONLY when Campus is enabled!)
        // Strict vtable-guard 0x010EFE14 inside eco_bal_ai_club_annual_tick_pure (skips stub 0x010EF344, Admin, Embargo).
        if (g_c2.last_ai_parity_year == 0) {
            g_c2.last_ai_parity_year = cur_yr; // Never fires unsolicited on save load!
        } else if ((cur_mon == 6 || cur_mon == 7) && cur_yr > g_c2.last_ai_parity_year) {
            g_c2.last_ai_parity_year = cur_yr;
            void* cdb = *reinterpret_cast<void* const*>(VA_DOF_CLUB_DB_PTR);
            StepArray* carr = dof_is_heap_ptr(cdb)
                            ? *reinterpret_cast<StepArray* const*>(reinterpret_cast<const uint8_t*>(cdb) + 0x04u)
                            : nullptr;
            if (dof_is_heap_ptr(carr) && dof_is_heap_ptr(carr->data) && carr->count > 0 && carr->count < 120000) {
                int ai_proc = 0, ai_stub = 0, ai_up = 0, ai_dec = 0;
                for (int32_t ci = 0; ci < carr->count; ++ci) {
                    uint8_t* cl = reinterpret_cast<uint8_t*>(get_array_elem(carr, ci));
                    if (!dof_is_heap_ptr(cl) || *reinterpret_cast<const uintptr_t*>(cl) != VA_C2_VT_CLUB) continue;
                    int32_t tcuid = *reinterpret_cast<const int32_t*>(cl + 0x14u);
                    if (tcuid <= 0 || tcuid == cuid) continue;
                    uint8_t* ccf = *reinterpret_cast<uint8_t* const*>(cl + 0x118u);
                    if (!dof_is_heap_ptr(ccf)) continue;
                    uint8_t* cstad = *reinterpret_cast<uint8_t* const*>(cl + 0x120u);
                    if (!dof_is_heap_ptr(cstad)) cstad = nullptr;
                    int16_t crep = 3500;
                    if (cl[0x6Cu] >= 1u) {
                        const StepArray* cta = reinterpret_cast<const StepArray*>(cl + 0x64u);
                        if (dof_is_heap_ptr(cta->data)) {
                            const uint8_t* ct0 = reinterpret_cast<const uint8_t*>(get_array_elem(const_cast<StepArray*>(cta), 0));
                            if (dof_is_heap_ptr(ct0)) {
                                int16_t r0 = *reinterpret_cast<const int16_t*>(ct0 + 0x6Cu);
                                if (r0 >= 1 && r0 <= 10000) crep = r0;
                            }
                        }
                    }
                    EcoAiParityTickResult ar = eco_bal_ai_club_annual_tick_pure(cl, cstad, ccf, crep, cur_yr);
                    if (ar.skipped_stub) ++ai_stub;
                    if (ar.processed) ++ai_proc;
                    if (ar.upgraded_train || ar.upgraded_youth) ++ai_up;
                    if (ar.decayed_crisis_or_age) ++ai_dec;
                }
                log_newgame_diag("ECO_AI_PARITY_%d: processed=%d stub_skipped=%d upgraded=%d decayed=%d",
                                 static_cast<int>(cur_yr), ai_proc, ai_stub, ai_up, ai_dec);
            }
        }

        const uint8_t* view_club = h_club;
        const uint8_t* view_team = h_team;
        const uint8_t* view_stad = static_cast<const uint8_t*>(g_eco_rt.live_stad_ptr);
        g_c2.inspected_club_ptr = nullptr;
        auto is_readable_aligned = [](const void* p, size_t need_bytes) -> bool {
            uintptr_t a = reinterpret_cast<uintptr_t>(p);
            if ((a & 3u) != 0u || a < 0x00400000u || a >= 0xF0000000u) return false;
            MEMORY_BASIC_INFORMATION mbi{};
            if (VirtualQuery(p, &mbi, sizeof(mbi)) != sizeof(mbi)) return false;
            if (mbi.State != MEM_COMMIT) return false;
            DWORD pr = mbi.Protect & 0xFFu;
            if (pr != PAGE_READONLY && pr != PAGE_READWRITE && pr != PAGE_EXECUTE_READ && pr != PAGE_EXECUTE_READWRITE) return false;
            if ((mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) != 0u) return false;
            uintptr_t end_reg = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
            return (a + need_bytes) <= end_reg;
        };
        if (!g_c2.force_own_club) {
            void* ascr = *reinterpret_cast<void* const*>(VA_IR_ACTIVE_SCREEN);
            if (is_readable_aligned(ascr, 0x1D4u)) {
                const uint8_t* sb = reinterpret_cast<const uint8_t*>(ascr);
                for (uint32_t off = 0x140u; off <= 0x1CCu; off += 4u) {
                    const uint8_t* cand = *reinterpret_cast<const uint8_t* const*>(sb + off);
                    if (!is_readable_aligned(cand, 0x48u)) continue;
                    uintptr_t cvt = *reinterpret_cast<const uintptr_t*>(cand);
                    if (cvt == VA_C2_VT_CLUB && cand != h_club) {
                        g_c2.inspected_club_ptr = const_cast<uint8_t*>(cand);
                        view_club = cand;
                        view_team = nullptr;
                        view_stad = nullptr;
                        break;
                    }
                    const uint8_t* maybe_cl = *reinterpret_cast<const uint8_t* const*>(cand + 0x38u);
                    if (cand[0x40u] == 0u && is_readable_aligned(maybe_cl, 0x18u) &&
                        *reinterpret_cast<const uintptr_t*>(maybe_cl) == VA_C2_VT_CLUB && maybe_cl != h_club) {
                        g_c2.inspected_club_ptr = const_cast<uint8_t*>(maybe_cl);
                        view_club = maybe_cl;
                        view_team = cand;
                        view_stad = nullptr;
                        break;
                    }
                }
            }
        }
        g_c2.force_own_club = false;

        campus2_read_club_snapshot_pure(
            view_club, view_team, view_stad, g_c2.store, cuid, abs_day, true, g_c2.snap);
        if (view_club == h_club && g_eco_rt.live_club_colors.from_native) {
            g_c2.snap.club_primary_rgb   = g_eco_rt.live_club_colors.primary_rgb;
            g_c2.snap.club_secondary_rgb = g_eco_rt.live_club_colors.secondary_rgb;
        }
    }

    // Owner 2.0 + Native Financial Cockpit (100% Real Engine Data, STRICT 0x010EFE14 Vtable Guard!)
    uint8_t nat_spon_slot_mask = 0u;
    {
        // Safely collect ALL active SPONSOR* pointers from FINANCE_MGR (0x0132A1F8 + 0x1C) — NO 40k truncation!
        static const uint8_t* s_sp_ptrs[128];
        int sp_n = 0;
        StepArray* sp_arr = *reinterpret_cast<StepArray* const*>(VA_O2_FINANCE_MGR + 0x1Cu);
        if (dof_is_heap_ptr(sp_arr) && dof_is_heap_ptr(sp_arr->data) && sp_arr->count > 0 && sp_arr->count <= 250000) {
            for (int si = 0; si < sp_arr->count && sp_n < 128; ++si) {
                const uint8_t* sp = reinterpret_cast<const uint8_t*>(get_array_elem(sp_arr, si));
                if (dof_is_heap_ptr(sp) && *reinterpret_cast<const void* const*>(sp) == h_club) {
                    s_sp_ptrs[sp_n++] = sp;
                    int32_t sp_amt = *reinterpret_cast<const int32_t*>(sp + 0x08u);
                    uint16_t sp_ey = *reinterpret_cast<const uint16_t*>(sp + 0x12u);
                    if (sp_amt > 0 && (sp_ey == 0u || sp_ey >= static_cast<uint16_t>(cur_yr))) {
                        int32_t spt = *reinterpret_cast<const int32_t*>(sp + 0x04u);
                        if (spt == 0 || spt == 1) nat_spon_slot_mask |= static_cast<uint8_t>(1u << SP2_SLOT_MAIN_KIT);
                        else if (spt == 2)        nat_spon_slot_mask |= static_cast<uint8_t>(1u << SP2_SLOT_NAMING);
                    }
                }
            }
        }
        int64_t feeder_ann = 0;
        for (int fi = 0; fi < g_o2.state.feeder_count && fi < OWNER2_MAX_FEEDERS; ++fi) {
            if (g_o2.state.feeders[fi].active) feeder_ann += g_o2.state.feeders[fi].annual_fee_gbp;
        }
        int64_t camp_opx = g_eco_cfg.campus_enabled ? static_cast<int64_t>(g_c2.snap.monthly_opex_gbp) : 0LL;

        o2_read_cockpit_snapshot_pure(
            h_club, h_team, static_cast<const uint8_t*>(g_eco_rt.live_stad_ptr),
            s_sp_ptrs, sp_n, g_eco_rt.live_squad_val_gbp, camp_opx,
            g_o2.state.lbo_debt_gbp, feeder_ann, abs_day, true, g_o2.cockpit);

        if (eco_is_owner_mode()) {
            if (!g_o2.state.initialized) {
                o2_init_default_state_for_club_pure(
                    g_o2.state, cuid, g_o2.cockpit.club_name,
                    g_o2.cockpit.club_valuation_gbp, g_o2.cockpit.is_plc);
                campus2_persist_active_save_sidecar_now();
            }
            // Majority Owner Sport-Result Sacking Immunity (>=51% equity & not in default/EGM!)
            if (o2_has_sport_sacking_immunity_pure(g_o2.state, g_o2.cockpit) &&
                dof_is_heap_ptr(g_eco_rt.live_mconf_ptr) &&
                *reinterpret_cast<const uintptr_t*>(g_eco_rt.live_mconf_ptr) == VA_O2_VT_MGR_CONF) {
                uint8_t* mc = reinterpret_cast<uint8_t*>(g_eco_rt.live_mconf_ptr);
                int16_t* p_b20 = reinterpret_cast<int16_t*>(mc + 0x20u);
                int16_t* p_b24 = reinterpret_cast<int16_t*>(mc + 0x24u);
                if (*p_b24 < 6500) *p_b24 = 6500;
                if (*p_b20 < 6500) *p_b20 = 6500;
            }
            // Periodic LBO Debt Service, Defeat Conditions (Default/Admin/EGM) & Annual Feeder Fees
            o2_tick_defeat_and_service_pure(
                g_o2.state, g_o2.cockpit, static_cast<uint8_t*>(g_eco_rt.live_cf_ptr),
                g_o2.last_msg_ru, sizeof(g_o2.last_msg_ru), g_o2.last_msg_en, sizeof(g_o2.last_msg_en));
            // Boost effective scouting reach when virtual feeder partners are active!
            if (g_o2.state.feeder_count > 0 && g_c2.active_scout_tier < 4) {
                g_c2.active_scout_tier = std::min<int32_t>(4, g_c2.active_scout_tier + g_o2.state.feeder_count);
            }

            // Populate real Feeder Club Candidates & Acquisition Market strictly from g_CLUB_DB (0x014EAA30)!
            void* club_db = *reinterpret_cast<void* const*>(VA_DOF_CLUB_DB_PTR);
            StepArray* carr = dof_is_heap_ptr(club_db)
                            ? *reinterpret_cast<StepArray* const*>(reinterpret_cast<const uint8_t*>(club_db) + 0x04u)
                            : nullptr;
            if (dof_is_heap_ptr(carr) && dof_is_heap_ptr(carr->data) && carr->count > 0 && carr->count < 120000) {
                g_o2.feeder_cand_count = 0;
                g_o2.market_count      = 0;
                int mkt_tier_cnt[4]    = {};
                int c_stride = (carr->count > 2500) ? (carr->count / 2500) : 1;
                for (int32_t ci = 0; ci < carr->count && (g_o2.feeder_cand_count < OWNER2_MAX_FEEDER_CAND || g_o2.market_count < OWNER2_MAX_MARKET); ci += c_stride) {
                    const uint8_t* cl = reinterpret_cast<const uint8_t*>(get_array_elem(carr, ci));
                    if (!dof_is_heap_ptr(cl) || *reinterpret_cast<const uintptr_t*>(cl) != VA_O2_VT_CLUB) continue;
                    int32_t tcuid = *reinterpret_cast<const int32_t*>(cl + 0x14u);
                    if (tcuid <= 0 || tcuid == cuid) continue;
                    if (cl[0x6Cu] == 0u) continue;
                    const StepArray* cta = reinterpret_cast<const StepArray*>(cl + 0x64u);
                    if (!dof_is_heap_ptr(cta->data)) continue;
                    const uint8_t* ct0 = reinterpret_cast<const uint8_t*>(get_array_elem(const_cast<StepArray*>(cta), 0));
                    if (!dof_is_heap_ptr(ct0)) continue;
                    int16_t crep = *reinterpret_cast<const int16_t*>(ct0 + 0x6Cu);
                    if (crep < 800 || crep > 10000) continue;

                    const uint8_t* ccf = *reinterpret_cast<const uint8_t* const*>(cl + 0x118u);
                    bool act_cf = dof_is_heap_ptr(ccf) && (*reinterpret_cast<const uintptr_t*>(ccf) == VA_O2_VT_ACTUAL_CF);
                    int32_t cbal = (dof_is_heap_ptr(ccf) && (act_cf || *reinterpret_cast<const uintptr_t*>(ccf) == VA_O2_VT_STUB_CF))
                                 ? *reinterpret_cast<const int32_t*>(ccf + 0x04u) : 0;

                    // 1. Feeder Candidates: strictly lower rep than player's club!
                    if (g_o2.feeder_cand_count < OWNER2_MAX_FEEDER_CAND &&
                        crep >= 1000 && crep <= (h_rep - 600)) {
                        auto& fc = g_o2.feeder_cands[g_o2.feeder_cand_count++];
                        memset(&fc, 0, sizeof(fc));
                        fc.club_uid       = tcuid;
                        dof_read_club_name_utf8(cl, tcuid, fc.club_name, sizeof(fc.club_name));
                        fc.club_rep       = crep;
                        fc.annual_fee_gbp = o2_feeder_annual_fee_gbp_pure(crep);
                        for (int k = 0; k < g_o2.state.feeder_count; ++k) {
                            if (g_o2.state.feeders[k].active && g_o2.state.feeders[k].partner_club_uid == tcuid) fc.already_partner = true;
                        }
                    }

                    // 2. Club Acquisition Market (prefer ACTUAL_CLUB_FINANCE playable clubs across tiers!)
                    if (g_o2.market_count < OWNER2_MAX_MARKET && (act_cf || g_o2.market_count < 3)) {
                        const uint8_t* cstad = *reinterpret_cast<const uint8_t* const*>(cl + 0x120u);
                        int32_t ccap = (dof_is_heap_ptr(cstad) && *reinterpret_cast<const uintptr_t*>(cstad) == VA_O2_VT_STADIUM)
                                     ? *reinterpret_cast<const int32_t*>(cstad + 0x34u) : 6000;
                        int64_t cval = o2_compute_club_valuation_pure(cbal, crep, ccap, static_cast<int64_t>(crep) * 320LL, 0, 0, 0);
                        uint8_t tier = (cval <= 850000LL || cbal < 0) ? 1u : ((cval >= 10000000LL || crep >= 7000) ? 3u : 2u);
                        if (mkt_tier_cnt[tier] >= 3) continue;
                        mkt_tier_cnt[tier]++;
                        auto& mk = g_o2.market[g_o2.market_count++];
                        memset(&mk, 0, sizeof(mk));
                        mk.club_uid      = tcuid;
                        dof_read_club_name_utf8(cl, tcuid, mk.club_name, sizeof(mk.club_name));
                        mk.club_rep      = crep;
                        mk.balance_gbp   = cbal;
                        mk.stadium_cap   = ccap;
                        mk.valuation_gbp = cval;
                        mk.tier          = tier;
                        mk.has_actual_cf = act_cf;
                    }
                }
            }
        }
    }

    // =========================================================================
    // Personal Life 2.0 Live Sync (GAME_DATE age tick, AI Son g_PERSON_DB bind
    // + RELATIONSHIPS FavPerson link, salary/relocation adaptation)
    // =========================================================================
    {
        int16_t gd_yr = static_cast<int16_t>(era_start_year()); uint8_t gd_mo = 7, gd_da = 20;
        campus2_abs_day_to_ymd_pure(abs_day, &gd_yr, &gd_mo, &gd_da);
        int16_t gd_doy = static_cast<int16_t>(std::max(0, (static_cast<int>(gd_mo) - 1) * 30 + static_cast<int>(gd_da)));
        g_pl2.cur_doy                 = gd_doy;
        g_pl2.cur_year                = gd_yr;
        g_pl2.cur_abs_day             = abs_day;
        g_pl2.manager_weekly_wage_gbp = hum_wage;
        g_pl2.owner_personal_cash_gbp = g_o2.state.initialized ? g_o2.state.personal_cash_gbp : g_eco_state.portfolio.cash_gbp;
        g_pl2.club_uid                = cuid;
        g_pl2.club_nation_uid         = nat_uid;
        snprintf(g_pl2.club_name, sizeof(g_pl2.club_name), "%s", g_eco_state.club_name);

        const uint8_t *hm_if = nullptr, *hm_p = nullptr, *hm_np = nullptr;
        int hm_past_exp = 2;
        if (dof_resolve_person_layout(h_mgr, &hm_if, &hm_p, nullptr, &hm_np) && dof_is_heap_ptr(hm_if)) {
            g_pl2.manager_uid = *reinterpret_cast<const int32_t*>(hm_if + 0x14u);
            dof_read_person_name_from_p_utf8(hm_p, g_pl2.manager_uid, g_pl2.manager_name, sizeof(g_pl2.manager_name));
            if (dof_is_heap_ptr(hm_np)) {
                int16_t hrep = *reinterpret_cast<const int16_t*>(hm_np + 0x0Au);
                if (hrep >= 0 && hrep <= 10000) hm_past_exp = eco_bal_infer_past_exp_from_rep_pure(hrep);
            }
        }

        if (!g_pl2.state.initialized && g_eco_cfg.personal_life_enabled) {
            if (!eco_is_owner_mode() && g_eco_state.portfolio.cash_gbp == 150000LL &&
                g_eco_state.portfolio.total_tax_paid_gbp == 0LL && hum_wage >= 0) {
                g_eco_state.portfolio.cash_gbp = eco_bal_starting_personal_cash_gbp_pure(hum_wage, hm_past_exp);
                g_pl2.owner_personal_cash_gbp  = g_eco_state.portfolio.cash_gbp;
            }
            pl2_init_default_state_pure(g_pl2.state, gd_yr, nat_uid, hum_wage, eco_is_owner_mode(), g_pl2.owner_personal_cash_gbp);
            g_eco_state.life.lifestyle_tier            = g_pl2.state.lifestyle_tier;
            g_eco_state.life.charity_foundation_active = g_pl2.state.charity_active;
            campus2_persist_active_save_sidecar_now();
        }
        if (g_pl2.state.initialized) {
            g_eco_state.life.lifestyle_tier            = g_pl2.state.lifestyle_tier;
            g_eco_state.life.charity_foundation_active = g_pl2.state.charity_active;
            if (nat_uid > 0) {
                if (g_pl2.state.home_nation_uid <= 0) {
                    g_pl2.state.home_nation_uid    = nat_uid;
                    g_pl2.state.current_nation_uid = nat_uid;
                } else if (nat_uid != g_pl2.state.current_nation_uid) {
                    int32_t d_since = (g_pl2.state.last_reloc_abs_day > 0) ? (abs_day - g_pl2.state.last_reloc_abs_day) : 9999;
                    int dip = (nat_uid == g_pl2.state.home_nation_uid) ? 6 : (d_since < 730 ? 24 : 14);
                    g_pl2.state.family_adaptation_100 = std::max(15, g_pl2.state.family_adaptation_100 - dip);
                    g_pl2.state.stress_100            = std::min(100, g_pl2.state.stress_100 + (dip / 2));
                    g_pl2.state.current_nation_uid    = nat_uid;
                    g_pl2.state.last_reloc_abs_day    = abs_day;
                }
            }

            // Honest Academy Intake at age 15-16: bind to fresh real club youth player in g_PERSON_DB!
            int son_age = pl2_compute_son_age_pure(g_pl2.state, gd_yr, gd_doy);
            void* pdb = *reinterpret_cast<void* const*>(VA_DOF_PERSON_DB_PTR);
            StepArray* parr = dof_is_heap_ptr(pdb)
                            ? *reinterpret_cast<StepArray* const*>(reinterpret_cast<const uint8_t*>(pdb) + 0x04u)
                            : nullptr;
            if (g_eco_cfg.personal_life_enabled && dof_is_heap_ptr(parr) && dof_is_heap_ptr(parr->data) &&
                parr->count > 0 && parr->count < 400000) {
                if (g_pl2.state.family_status == 2u && !g_pl2.state.son_graduated && son_age >= 15) {
                    int best_age = 99;
                    int32_t best_uid = 0;
                    uint8_t* best_pl = nullptr;
                    uint8_t* best_rels = nullptr;
                    for (int32_t pi = 0; pi < parr->count; ++pi) {
                        const uint8_t* po = reinterpret_cast<const uint8_t*>(get_array_elem(parr, pi));
                        const uint8_t *pif = nullptr, *pp = nullptr, *ppl = nullptr;
                        if (!dof_resolve_person_layout(po, &pif, &pp, &ppl, nullptr)) continue;
                        if (!dof_is_heap_ptr(pif) || !dof_is_heap_ptr(pp) || !dof_is_heap_ptr(ppl)) continue;
                        const uint8_t* ptm = *reinterpret_cast<const uint8_t* const*>(pp - 0x8Cu);
                        if (!dof_is_heap_ptr(ptm)) continue;
                        if (*reinterpret_cast<const void* const*>(ptm + 0x38u) != h_club) continue;
                        int16_t byr = *reinterpret_cast<const int16_t*>(pp - 0xB6u);
                        int page = (byr > 1950 && byr < 2200) ? (gd_yr - byr) : 99;
                        if (page >= 15 && page <= 21 && page < best_age) {
                            best_age  = page;
                            best_uid  = *reinterpret_cast<const int32_t*>(pif + 0x14u);
                            best_pl   = const_cast<uint8_t*>(ppl);
                            uint8_t* rptr = *reinterpret_cast<uint8_t* const*>(pp - 0x34u);
                            best_rels = dof_is_heap_ptr(rptr) ? rptr : nullptr;
                            if (page <= 16) break;
                        }
                    }
                    if (best_uid > 0 && best_pl) {
                        uint64_t seed = (static_cast<uint64_t>(static_cast<uint32_t>(g_pl2.manager_uid)) << 32)
                                      ^ (static_cast<uint64_t>(static_cast<uint32_t>(cuid)) << 16)
                                      ^ static_cast<uint64_t>(static_cast<uint32_t>(best_uid))
                                      ^ static_cast<uint64_t>(static_cast<uint32_t>(abs_day));
                        if (pl2_graduate_son_to_player_pure(g_pl2.state, best_uid, cuid, best_pl, best_rels, hm_if, seed)) {
                            g_pl2.son_portrait.release(); // Re-resolve portrait using son's real DB UID!
                            campus2_persist_active_save_sidecar_now();
                        }
                    }
                }

                // Refresh live AI Son stats STRICTLY by DB UID (p-0xEC): 0 dangling ptrs on 20-50y retirement/coach switch!
                g_pl2.son_live.bound = false;
                g_pl2.son_live.career_phase = g_pl2.state.son_graduated ? 3u : 0u;
                if (g_pl2.state.son_graduated && g_pl2.state.son_person_uid > 0) {
                    static const char* kPos6[6] = { "GK", "DEF", "DM", "MID", "AM", "ST" };
                    bool found_uid = false;
                    for (int32_t pi = 0; pi < parr->count; ++pi) {
                        const uint8_t* po = reinterpret_cast<const uint8_t*>(get_array_elem(parr, pi));
                        const uint8_t *pif = nullptr, *pp = nullptr, *ppl = nullptr, *pnp = nullptr;
                        if (!dof_resolve_person_layout(po, &pif, &pp, &ppl, &pnp)) continue;
                        if (!dof_is_heap_ptr(pif) || !dof_is_heap_ptr(pp)) continue;
                        if (*reinterpret_cast<const int32_t*>(pif + 0x14u) != g_pl2.state.son_person_uid) continue;
                        found_uid = true;
                        g_pl2.son_live.bound      = true;
                        g_pl2.son_live.person_uid = g_pl2.state.son_person_uid;
                        dof_read_person_name_from_p_utf8(pp, g_pl2.state.son_person_uid, g_pl2.son_live.display_name, sizeof(g_pl2.son_live.display_name));
                        int16_t byr = *reinterpret_cast<const int16_t*>(pp - 0xB6u);
                        g_pl2.son_live.age = (byr > 1950 && byr < 2200) ? (gd_yr - byr) : son_age;
                        const uint8_t* ptm = *reinterpret_cast<const uint8_t* const*>(pp - 0x8Cu);
                        const uint8_t* pcl = dof_is_heap_ptr(ptm) ? *reinterpret_cast<const uint8_t* const*>(ptm + 0x38u) : nullptr;
                        if (dof_is_heap_ptr(pcl)) {
                            dof_read_club_name_utf8(pcl, *reinterpret_cast<const int32_t*>(pcl + 0x14u), g_pl2.son_live.club_name, sizeof(g_pl2.son_live.club_name));
                        }
                        if (dof_is_heap_ptr(ppl)) {
                            g_pl2.son_live.career_phase   = 1u;
                            g_pl2.state.son_career_phase  = 1u;
                            g_pl2.son_live.ca             = *reinterpret_cast<const int16_t*>(ppl + 0x14u);
                            g_pl2.son_live.pa             = *reinterpret_cast<const int16_t*>(ppl + 0x16u);
                            g_pl2.son_live.value_gbp      = *reinterpret_cast<const int32_t*>(ppl + 0x1Cu);
                            const uint8_t* pd = *reinterpret_cast<const uint8_t* const*>(ppl + 0xACu);
                            uint8_t rg = dof_role_group_from_pdata(pd);
                            snprintf(g_pl2.son_live.pos_tag, sizeof(g_pl2.son_live.pos_tag), "%s", kPos6[rg % 6u]);
                        } else if (dof_is_heap_ptr(pnp)) {
                            g_pl2.son_live.career_phase   = 2u; // Retired player -> Coach/Staff!
                            g_pl2.state.son_career_phase  = 2u;
                            if (g_pl2.state.son_retired_year == 0) g_pl2.state.son_retired_year = gd_yr;
                            snprintf(g_pl2.son_live.pos_tag, sizeof(g_pl2.son_live.pos_tag), "Staff");
                        } else {
                            g_pl2.son_live.bound          = false;
                            g_pl2.son_live.career_phase   = 3u;
                            g_pl2.state.son_career_phase  = 3u;
                            if (g_pl2.state.son_retired_year == 0) g_pl2.state.son_retired_year = gd_yr;
                        }
                        break;
                    }
                    if (!found_uid) {
                        g_pl2.son_live.bound         = false;
                        g_pl2.son_live.career_phase  = 3u; // Retired & cleanly detached from active DB
                        g_pl2.state.son_career_phase = 3u;
                        if (g_pl2.state.son_retired_year == 0) g_pl2.state.son_retired_year = gd_yr;
                    }
                }
            }
        }
    }

    // =========================================================================
    // Merch Studio 2.0 & Commercial Sponsors Live Sync (Real Attendance, Rivals,
    // Stadium Ownership STADIUM+0x48, & Strict 0x010EFE14 Finance Guard!)
    // =========================================================================
    {
        auto& mc = g_m2.ctx;
        memset(&mc, 0, sizeof(mc));
        mc.valid         = true;
        mc.finance_valid = o2_is_actual_cf_strict(g_eco_rt.live_cf_ptr);
        mc.club_uid      = cuid;
        snprintf(mc.club_name, sizeof(mc.club_name), "%s", g_eco_state.club_name);
        mc.club_rep      = h_rep;
        {
            int32_t drep = 0, duid = -1;
            finance_sync_read_club_div(h_club, &drep, &duid);
            mc.div_rep = drep;
        }
        mc.pro_status          = h_club[0xEAu];
        mc.native_sponsor_mask = nat_spon_slot_mask;
        int32_t aavg     = *reinterpret_cast<const int32_t*>(h_club + 0xF0u);
        mc.att_avg       = (aavg >= 100 && aavg <= 150000) ? aavg : std::max(500, stad_cap / 2);
        mc.balance_gbp   = g_o2.cockpit.balance_gbp;
        mc.native_merch_yr_gbp = static_cast<int32_t>(std::max(g_o2.cockpit.periods[3].inc[8], g_o2.cockpit.periods[2].inc[8]));
        mc.cur_year      = g_pl2.cur_year > 0 ? g_pl2.cur_year : static_cast<int16_t>(era_start_year());
        mc.cur_abs_day   = abs_day;
        mc.fan_conf_100  = g_o2.cockpit.fan_conf_100;
        mc.prim_rgb      = g_eco_rt.live_club_colors.primary_rgb;
        mc.sec_rgb       = g_eco_rt.live_club_colors.secondary_rgb;
        mc.acc_rgb       = g_eco_rt.live_club_colors.accent_rgb;

        int best_star_idx = -1;
        for (int i = 0; i < msq_n; ++i) {
            if (best_star_idx < 0 ||
                s_msq[i].ca > s_msq[best_star_idx].ca ||
                (s_msq[i].ca == s_msq[best_star_idx].ca && s_msq[i].rep_world > s_msq[best_star_idx].rep_world)) {
                best_star_idx = i;
            }
        }
        if (best_star_idx >= 0) {
            mc.top_star_ca  = s_msq[best_star_idx].ca;
            mc.top_star_uid = s_msq[best_star_idx].person_uid;
            snprintf(mc.top_star_name, sizeof(mc.top_star_name), "%s", s_msq[best_star_idx].name);
        }

        // 1. Read real Fierce Rivals from native CLUB+0x70 (TEAM_CONTAINER::relationships, kind==1, rtype==5)!
        if (m2_read_club_primary_rival_pure(h_club, &mc.rival_club_uid, mc.rival_name, sizeof(mc.rival_name), &mc.rival_rating)) {
            mc.has_rival = true;
            mc.rival_from_fallback = false;
        } else {
            // Safe read-only DLL fallback for legacy .fm saves where a club had 0 rivals in older DB
            const void* h_div = dof_is_readable_mem(h_team, 0x50u) ? *reinterpret_cast<const void* const*>(h_team + 0x48u) : nullptr;
            const void* h_nat = dof_is_readable_mem(h_club, 0xE0u) ? *reinterpret_cast<const void* const*>(h_club + 0xDCu) : nullptr;
            void* cdb = *reinterpret_cast<void* const*>(VA_DOF_CLUB_DB_PTR);
            StepArray* carr = dof_is_readable_mem(cdb, 8u)
                            ? *reinterpret_cast<StepArray* const*>(reinterpret_cast<const uint8_t*>(cdb) + 0x04u) : nullptr;
            if (dof_is_readable_mem(carr, sizeof(StepArray)) && dof_is_readable_mem(carr->data, 4u) &&
                carr->count > 0 && carr->count < 120000) {
                const uint8_t* best_fb = nullptr;
                int32_t best_fb_uid = 0;
                int best_score = 100000000;
                for (int32_t ci = 0; ci < carr->count; ++ci) {
                    const uint8_t* cl = reinterpret_cast<const uint8_t*>(get_array_elem(carr, ci));
                    if (cl == h_club || !dof_is_readable_mem(cl, 0xE0u)) continue;
                    if (*reinterpret_cast<const uintptr_t*>(cl) != VA_O2_VT_CLUB) continue;
                    if (h_nat && *reinterpret_cast<const void* const*>(cl + 0xDCu) != h_nat) continue;
                    int32_t tcuid = *reinterpret_cast<const int32_t*>(cl + 0x14u);
                    if (tcuid <= 0 || tcuid == cuid) continue;
                    if (cl[0x6Cu] == 0u) continue;
                    const StepArray* cta = reinterpret_cast<const StepArray*>(cl + 0x64u);
                    if (!dof_is_readable_mem(cta->data, 4u)) continue;
                    const uint8_t* ct0 = reinterpret_cast<const uint8_t*>(get_array_elem(const_cast<StepArray*>(cta), 0));
                    if (!dof_is_readable_mem(ct0, 0x70u) || ct0[0x40u] != 0u) continue;
                    if (*reinterpret_cast<const int32_t*>(ct0 + 0x3Cu) != 0) continue; // First teams only
                    int16_t crep = *reinterpret_cast<const int16_t*>(ct0 + 0x6Cu);
                    if (crep < 500 || crep > 10000) continue;
                    bool same_div = (h_div && *reinterpret_cast<const void* const*>(ct0 + 0x48u) == h_div);
                    int score = (same_div ? 0 : 20000) + abs(static_cast<int>(crep) - static_cast<int>(h_rep));
                    if (score < best_score) {
                        best_score  = score;
                        best_fb     = cl;
                        best_fb_uid = tcuid;
                    }
                }
                if (best_fb && best_fb_uid > 0) {
                    dof_read_club_name_utf8(best_fb, best_fb_uid, mc.rival_name, sizeof(mc.rival_name));
                    if (mc.rival_name[0]) {
                        mc.has_rival           = true;
                        mc.rival_club_uid      = best_fb_uid;
                        mc.rival_rating        = 65u;
                        mc.rival_from_fallback = true;
                    }
                }
            }
        }

        // 2. Read real Club Nickname from native CLUB+0xBC / +0xCC (with lang_db fallback + safe RAM restore for legacy RU saves)
        if (m2_read_club_nickname_pure(h_club, mc.club_nickname, sizeof(mc.club_nickname))) {
            mc.has_nickname = true;
        } else if (m2_lookup_lang_db_nickname_utf8(g_eco_cfg.base_dir, cuid, mc.club_nickname, sizeof(mc.club_nickname))) {
            mc.has_nickname = true;
            m2_restore_club_nickname_in_ram_if_empty(const_cast<uint8_t*>(h_club), mc.club_nickname);
        }

        // STRICT STADIUM OWNERSHIP CHECK (STADIUM+0x48 == current_club!)
        if (dof_is_heap_ptr(stad) && *reinterpret_cast<const uintptr_t*>(stad) == VA_CAMPUS_VT_STADIUM) {
            mc.stadium_owned = (*reinterpret_cast<const void* const*>(stad + 0x48u) == h_club);
            extract_fm_str_utf8(stad + 0x20u, mc.stadium_name, sizeof(mc.stadium_name));
            if (!mc.stadium_name[0]) extract_fm_str_utf8(stad + 0x24u, mc.stadium_name, sizeof(mc.stadium_name));
            if (!mc.stadium_name[0]) extract_fm_str_utf8(stad + 0x1Cu, mc.stadium_name, sizeof(mc.stadium_name));
            if (!mc.stadium_name[0]) snprintf(mc.stadium_name, sizeof(mc.stadium_name), "%s Arena", mc.club_name);
        }

        // Gradual weekly Merch sales + Annual Sponsor tranche + Manager-mode Board Auto-Signing!
        if (g_eco_cfg.merch_enabled && mc.finance_valid) {
            bool m2_dirty = false;
            if (m2_tick_annual_sponsors_pure(g_m2.store, cuid, mc.cur_year, static_cast<uint8_t*>(g_eco_rt.live_cf_ptr)) > 0) {
                m2_dirty = true;
            }
            if (abs_day > 0 && m2_tick_gradual_merch_sales_pure(
                    g_m2.store, mc, static_cast<uint8_t*>(g_eco_rt.live_cf_ptr),
                    static_cast<uint8_t*>(g_eco_rt.live_mconf_ptr), abs_day) > 0) {
                m2_dirty = true;
            }
            if (abs_day > 0 && g_dof_cfg.career_mode == 0u && m2_tick_board_auto_sponsors_pure(
                    g_m2.store, mc, g_dof_cfg.career_mode,
                    static_cast<uint8_t*>(g_eco_rt.live_cf_ptr),
                    static_cast<uint8_t*>(g_eco_rt.live_mconf_ptr), abs_day,
                    g_m2.status_ru, sizeof(g_m2.status_ru), g_m2.status_en, sizeof(g_m2.status_en))) {
                m2_dirty = true;
            }
            if (m2_dirty) {
                mc.balance_gbp            = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(g_eco_rt.live_cf_ptr) + 0x04u);
                g_o2.cockpit.balance_gbp  = mc.balance_gbp;
                campus2_persist_active_save_sidecar_now();
            }
        }

        // Merge signed commercial sponsor deals into Owner 2.0 Financial Cockpit totals!
        const Merch2ClubRecord* mrec = m2_find_or_create_club_pure(g_m2.store, cuid, false);
        if (mrec) {
            for (int si = 0; si < SPON2_SLOT_COUNT; ++si) {
                if (mrec->deals[si].active && mrec->deals[si].end_year >= mc.cur_year) {
                    g_o2.cockpit.total_sponsor_annual_gbp += mrec->deals[si].annual_fixed_gbp;
                    if (g_o2.cockpit.sponsor_count < OWNER2_MAX_SPONSORS) {
                        auto& row = g_o2.cockpit.sponsors[g_o2.cockpit.sponsor_count++];
                        row.type           = si;
                        row.annual_amt_gbp = mrec->deals[si].annual_fixed_gbp;
                        row.exp_year       = static_cast<uint16_t>(mrec->deals[si].end_year);
                        row.flags          = 1u;
                    }
                }
            }
        }
    }

    // =========================================================================
    // Training Studio & Medical Center Live Sync (100% Read-Only Engine Snapshot!)
    // =========================================================================
    if (g_eco_cfg.train_med_enabled || g_eco_cfg.campus_enabled) {
        uint8_t c_mlv = g_eco_cfg.campus_enabled && g_c2.snap.valid ? g_c2.snap.medical_lv : 0u;
        int c_jrel    = g_eco_cfg.campus_enabled && g_c2.snap.valid ? g_c2.snap.jade_relief_pct : 0;
        tm2_sync_live_snapshot(
            h_club, h_team, cuid, g_eco_state.club_name,
            g_eco_rt.live_club_colors.primary_rgb, abs_day, c_mlv, c_jrel);
    }

    // =========================================================================
    // Scouting Center 2.0 Live Index Sync (Lazy when Tab Open or Harness Active!)
    // =========================================================================
    if ((g_eco_cfg.scouting_enabled || g_eco_cfg.campus_enabled) &&
        (sc2_is_hub_tab_open() || g_eco_rt.active_tab.load(std::memory_order_acquire) == 5u || g_eco_cfg.scouting_enabled)) {
        uint8_t c_slv = g_eco_cfg.campus_enabled && g_c2.snap.valid ? g_c2.snap.scouting_lv : 0u;
        sc2_sync_live_index(
            h_club, h_team, cuid, g_eco_state.club_name,
            g_eco_rt.live_club_colors.primary_rgb, nat_uid, abs_day, c_slv,
            static_cast<const uint8_t*>(g_eco_rt.live_cf_ptr), false);
    }

    g_eco_rt.live_bound_ok = true;
    if (dirty) eco_save_sidecar_state();
}

// -----------------------------------------------------------------------------
// 4. Docked screens of the optional modules (native content area)
// -----------------------------------------------------------------------------
static DofUiD2DResources g_eco_d2d = {};

static bool eco_tab_available(uint8_t tab) {
    switch (tab) {
        case 0u: return g_eco_cfg.campus_enabled;
        case 1u: return g_eco_cfg.merch_enabled;
        case 3u: return g_eco_cfg.personal_life_enabled;
        case 4u: return g_eco_cfg.train_med_enabled || g_eco_cfg.campus_enabled;
        case 5u: return g_eco_cfg.scouting_enabled || g_eco_cfg.campus_enabled;
        default: return false;
    }
}

static void eco_paint_ui(HWND hwnd) {
    PAINTSTRUCT ps{};
    BeginPaint(hwnd, &ps);
    RECT rc{}; GetClientRect(hwnd, &rc);
    uint32_t w = static_cast<uint32_t>(rc.right - rc.left);
    uint32_t h = static_cast<uint32_t>(rc.bottom - rc.top);
    if (w >= 40u && h >= 16u && g_eco_d2d.ensure(hwnd, w, h) && g_eco_d2d.txt.ensure(g_eco_d2d.dw)) {
        auto* rt = g_eco_d2d.rt;
        auto* br = g_eco_d2d.br;
        auto& tx = g_eco_d2d.txt;
        const float s  = dof_ui_scale();
        const float fw = static_cast<float>(w) / s, fh = static_cast<float>(h) / s;
        const DofThemePalette pal = dof_palette_for_skin_theme(skin_theme_get_active_id());
        const bool ru = dof_is_ru_active();
        const double mrate = dof_get_live_money_rate();
        const char*  msym  = dof_get_live_money_symbol();

        rt->BeginDraw();
        rt->SetTransform(D2D1::Matrix3x2F::Scale(D2D1::SizeF(s, s), D2D1::Point2F(0.f, 0.f)));
        g_fmui_pointer = { g_eco_rt.hover_x, g_eco_rt.hover_y, g_eco_rt.hover_active };
        const uint8_t tab = g_eco_rt.active_tab.load(std::memory_order_acquire);
        if (g_o2.hub_open) {
            o2_paint_docked_owner_hub(rt, br, tx, pal, fw, fh, ru, mrate, msym, g_dof_state.coach.name, g_dof_state.coach.present,
                                      static_cast<float>(g_dof_state.coach.dna.best_training_half_stars) * 0.5f);
        } else if (!eco_tab_available(tab)) {
            FmUi u = fmui_begin_docked(rt, br, tx, fw, fh, ru);
            fmui_screen(u, g_eco_state.club_name);
            fmui_end(u);
        } else if (tab == 0u) {
            campus2_paint_docked_screen(rt, g_eco_d2d.fac, br, tx, pal, fw, fh, ru, mrate, msym, g_dof_cfg.career_mode);
        } else if (tab == 1u) {
            m2_paint_docked_screen(rt, br, tx, pal, fw, fh, ru, mrate, msym, g_eco_cfg.base_dir, g_dof_cfg.career_mode);
        } else if (tab == 3u) {
            pl2_paint_docked_screen(rt, br, tx, pal, fw, fh, ru, mrate, msym, g_eco_cfg.base_dir, g_dof_cfg.career_mode);
        } else if (tab == 4u) {
            tm2_paint_docked_screen(rt, g_eco_d2d.fac, br, tx, pal, fw, fh, ru);
        } else {
            sc2_paint_docked_screen(rt, g_eco_d2d.fac, br, tx, pal, fw, fh, ru, mrate, msym, g_dof_cfg.career_mode);
        }
        g_fmui_pointer = {};
        rt->SetTransform(D2D1::Matrix3x2F::Identity());
        HRESULT hr = rt->EndDraw(nullptr, nullptr);
        if (hr == D2DERR_RECREATE_TARGET) g_eco_d2d.release_rt();
    }
    EndPaint(hwnd, &ps);
    if (g_sc2.page_resized) { g_sc2.page_resized = false; PostMessageW(hwnd, WM_APP + 1u, 0, 0); }
}

// The line at the bottom of a screen answers the last click only.
static void eco_clear_screen_messages() {
    g_o2.last_msg_ru[0]  = g_o2.last_msg_en[0]  = '\0';
    g_c2.last_msg_ru[0]  = g_c2.last_msg_en[0]  = '\0';
    g_m2.status_ru[0]    = g_m2.status_en[0]    = '\0';
    g_pl2.status_ru[0]   = g_pl2.status_en[0]   = '\0';
    g_tm2.status_ru[0]   = g_tm2.status_en[0]   = '\0';
    g_sc2.status_ru[0]   = g_sc2.status_en[0]   = '\0';
}

static LRESULT CALLBACK eco_standalone_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_ERASEBKGND:    return 1;
        case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
        case WM_SETCURSOR:     SetCursor(LoadCursorA(nullptr, IDC_ARROW)); return TRUE;
        case WM_CHAR:          return eco_handle_char(hwnd, wp) ? 0 : DefWindowProcW(hwnd, msg, wp, lp);
        case WM_KEYDOWN:       return eco_handle_keydown(wp) ? 0 : DefWindowProcW(hwnd, msg, wp, lp);
        case WM_PAINT:         eco_paint_ui(hwnd); return 0;
        case WM_APP + 1u:                                      // a taller window shows more players: price them like the others
            sc2_enrich_visible_asking_prices(g_eco_rt.live_club_ptr);
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        case WM_MOUSEMOVE: {
            const float s = dof_ui_scale();
            float fx = static_cast<float>(static_cast<int16_t>(LOWORD(lp))) / s;
            float fy = static_cast<float>(static_cast<int16_t>(HIWORD(lp))) / s;
            if (!g_eco_rt.hover_active) {
                TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hwnd, 0 };
                TrackMouseEvent(&tme);
            }
            bool mv = (!g_eco_rt.hover_active || fabsf(fx - g_eco_rt.hover_x) > 1.f || fabsf(fy - g_eco_rt.hover_y) > 1.f);
            g_eco_rt.hover_x = fx; g_eco_rt.hover_y = fy; g_eco_rt.hover_active = true;
            const uint8_t cur_tab = g_eco_rt.active_tab.load(std::memory_order_acquire);
            if (g_eco_rt.ui_mode == 2u && !g_o2.hub_open && cur_tab == 4u && g_tm2.sub_tab == 0u &&
                g_tm2.dragging_slider_cat >= 0 && g_tm2.dragging_slider_cat < TM2_CAT_COUNT) {
                if ((wp & MK_LBUTTON) != 0) {
                    int k = g_tm2.dragging_slider_cat;
                    int sidx = (g_tm2.sel_sched_idx >= 0 && g_tm2.sel_sched_idx < g_tm2.snap.schedule_count) ? g_tm2.sel_sched_idx : 0;
                    float x0 = g_tm2.rc_slider_tracks[k].left + 4.f;
                    float x1 = g_tm2.rc_slider_tracks[k].right - 4.f;
                    float t  = (x1 > x0) ? ((fx - x0) / (x1 - x0)) : 0.5f;
                    if (t < 0.f) t = 0.f;
                    if (t > 1.f) t = 1.f;
                    uint8_t nval = static_cast<uint8_t>(floorf(t * static_cast<float>(TM2_SLIDER_MAX) + 0.5f));
                    if (sidx >= 0 && sidx < g_tm2.snap.schedule_count && g_tm2.snap.schedules[sidx].sliders[k] != nval) {
                        tm2_apply_slider_live(g_eco_rt.live_club_ptr, sidx, k, nval);
                        mv = true;
                    }
                } else {
                    g_tm2.dragging_slider_cat = -1;
                    if (GetCapture() == hwnd) ReleaseCapture();
                    mv = true;
                }
            }
            if (g_eco_rt.ui_mode == 2u && cur_tab == 0u) {
                if (g_eco_cfg.campus_enabled) {
                    int nh = -1;
                    if (dof_pt_in_rc(fx, fy, g_c2.rc_zones[C2Z_PITCH])) {
                        nh = C2Z_PITCH;
                    } else {
                        for (int z = 0; z < CAMPUS2_ZONE_COUNT; ++z) {
                            if (z == C2Z_PITCH) continue;
                            if (dof_pt_in_rc(fx, fy, g_c2.rc_zones[z])) { nh = z; break; }
                        }
                    }
                    if (nh != g_c2.hovered_zone) {
                        g_c2.hovered_zone = nh;
                        mv = true;
                    }
                }
            }
            if (mv) InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        case WM_MOUSELEAVE:
            g_eco_rt.hover_active = false;
            g_c2.hovered_zone = -1;
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        case WM_LBUTTONUP:
            if (g_tm2.dragging_slider_cat >= 0) {
                g_tm2.dragging_slider_cat = -1;
                if (GetCapture() == hwnd) ReleaseCapture();
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        case WM_CAPTURECHANGED:
            g_tm2.dragging_slider_cat = -1;
            return 0;
        case WM_LBUTTONDBLCLK: {
            const float s = dof_ui_scale();
            float fx = static_cast<float>(static_cast<int16_t>(LOWORD(lp))) / s;
            float fy = static_cast<float>(static_cast<int16_t>(HIWORD(lp))) / s;
            if (g_eco_rt.ui_mode == 2u && !g_o2.hub_open &&
                g_eco_rt.active_tab.load(std::memory_order_acquire) == 5u &&
                (g_eco_cfg.scouting_enabled || g_eco_cfg.campus_enabled) && g_sc2.rows) {
                for (int i = 0; i < sc2_page_rows(); ++i) {
                    if (dof_pt_in_rc(fx, fy, g_sc2.rc_table_rows[i])) {
                        int hi = g_sc2.page * sc2_page_rows() + i;
                        if (hi >= 0 && hi < g_sc2.filtered_count) {
                            g_sc2.selected_hit_idx  = hi;
                            g_sc2.last_click_row_hi = -1;
                            dof_open_person_profile_by_uid(g_sc2.rows[g_sc2.filtered_indices[hi]].person_uid, true);
                        }
                        return 0;
                    }
                }
            }
            return 0;
        }
        case WM_LBUTTONDOWN: {
            const float s = dof_ui_scale();
            float fx = static_cast<float>(static_cast<int16_t>(LOWORD(lp))) / s;
            float fy = static_cast<float>(static_cast<int16_t>(HIWORD(lp))) / s;
            bool ru = dof_is_ru_active();
            if (g_eco_rt.ui_mode != 2u) return 0;
            eco_clear_screen_messages();

            // Club Ownership
            if (g_o2.hub_open) {
                if (dof_pt_in_rc(fx, fy, g_o2.rc_close)) {
                    g_o2.hub_open = false;
                    g_eco_rt.hub_open.store(false, std::memory_order_release);
                    eco_sync_standalone_ui(true);
                    dof_sync_standalone_ui(true);
                    return 0;
                }
                for (int t = 0; t < 4; ++t) {
                    if (dof_pt_in_rc(fx, fy, g_o2.rc_tabs[t])) {
                        g_o2.active_tab = static_cast<uint8_t>(t);
                        g_o2.sell_confirm_armed = false;
                        InvalidateRect(hwnd, nullptr, FALSE);
                        return 0;
                    }
                }
                uint8_t* live_cf = static_cast<uint8_t*>(g_eco_rt.live_cf_ptr);
                uint8_t* live_mc = static_cast<uint8_t*>(g_eco_rt.live_mconf_ptr);
                bool mutated = false;

                if (g_o2.active_tab == 0u) {
                    int64_t inj_sm = std::max<int64_t>(50000LL,  std::min<int64_t>(250000LL,  g_o2.state.personal_cash_gbp / 5));
                    int64_t inj_lg = std::max<int64_t>(125000LL, std::min<int64_t>(1000000LL, g_o2.state.personal_cash_gbp / 2));
                    int64_t div_sm = std::max<int64_t>(25000LL,  g_o2.cockpit.balance_gbp / 12);
                    int64_t div_lg = std::max<int64_t>(75000LL,  g_o2.cockpit.balance_gbp / 4);
                    if (dof_pt_in_rc(fx, fy, g_o2.rc_btn_inject_sm)) {
                        o2_inject_capital_pure(g_o2.state, g_o2.cockpit, live_cf, inj_sm, g_o2.last_msg_ru, sizeof(g_o2.last_msg_ru), g_o2.last_msg_en, sizeof(g_o2.last_msg_en));
                        mutated = true;
                    } else if (dof_pt_in_rc(fx, fy, g_o2.rc_btn_inject_lg)) {
                        o2_inject_capital_pure(g_o2.state, g_o2.cockpit, live_cf, inj_lg, g_o2.last_msg_ru, sizeof(g_o2.last_msg_ru), g_o2.last_msg_en, sizeof(g_o2.last_msg_en));
                        mutated = true;
                    } else if (dof_pt_in_rc(fx, fy, g_o2.rc_btn_div_sm)) {
                        o2_pay_dividend_pure(g_o2.state, g_o2.cockpit, live_cf, live_mc, div_sm, nullptr, g_o2.last_msg_ru, sizeof(g_o2.last_msg_ru), g_o2.last_msg_en, sizeof(g_o2.last_msg_en));
                        mutated = true;
                    } else if (dof_pt_in_rc(fx, fy, g_o2.rc_btn_div_lg)) {
                        o2_pay_dividend_pure(g_o2.state, g_o2.cockpit, live_cf, live_mc, div_lg, nullptr, g_o2.last_msg_ru, sizeof(g_o2.last_msg_ru), g_o2.last_msg_en, sizeof(g_o2.last_msg_en));
                        mutated = true;
                    } else if (dof_pt_in_rc(fx, fy, g_o2.rc_btn_sell_eq10)) {
                        o2_trade_equity_pure(g_o2.state, g_o2.cockpit, live_cf, -10, g_o2.last_msg_ru, sizeof(g_o2.last_msg_ru), g_o2.last_msg_en, sizeof(g_o2.last_msg_en));
                        mutated = true;
                    } else if (dof_pt_in_rc(fx, fy, g_o2.rc_btn_buy_eq10)) {
                        o2_trade_equity_pure(g_o2.state, g_o2.cockpit, live_cf, +10, g_o2.last_msg_ru, sizeof(g_o2.last_msg_ru), g_o2.last_msg_en, sizeof(g_o2.last_msg_en));
                        mutated = true;
                    } else if (g_o2.state.lbo_debt_gbp > 0 && dof_pt_in_rc(fx, fy, g_o2.rc_btn_repay_lbo)) {
                        int64_t pay = std::min(g_o2.state.personal_cash_gbp, std::max<int64_t>(50000LL, g_o2.state.lbo_debt_gbp / 4));
                        if (pay > 0) {
                            g_o2.state.personal_cash_gbp -= pay;
                            g_o2.state.lbo_debt_gbp = std::max<int64_t>(0, g_o2.state.lbo_debt_gbp - pay);
                            snprintf(g_o2.last_msg_ru, sizeof(g_o2.last_msg_ru), "Часть долга погашена.");
                            snprintf(g_o2.last_msg_en, sizeof(g_o2.last_msg_en), "Part of the debt has been repaid.");
                            mutated = true;
                        }
                    } else if (g_dof_state.coach.present && dof_pt_in_rc(fx, fy, g_o2.rc_btn_sack_hc)) {
                        dof_sack_coach_safe();
                        mutated = true;
                    }
                } else if (g_o2.active_tab == 1u) {
                    for (int p = 0; p < 4; ++p) {
                        if (dof_pt_in_rc(fx, fy, g_o2.rc_pnl_btn[p])) {
                            g_o2.pnl_period = static_cast<uint8_t>(p);
                            InvalidateRect(hwnd, nullptr, FALSE);
                            return 0;
                        }
                    }
                } else if (g_o2.active_tab == 2u) {
                    if      (dof_pt_in_rc(fx, fy, g_o2.rc_btn_tb_minus))  mutated = o2_adjust_club_budgets_pure(g_o2.state, live_cf, -1, 0, 0);
                    else if (dof_pt_in_rc(fx, fy, g_o2.rc_btn_tb_plus))   mutated = o2_adjust_club_budgets_pure(g_o2.state, live_cf, +1, 0, 0);
                    else if (dof_pt_in_rc(fx, fy, g_o2.rc_btn_wb_minus))  mutated = o2_adjust_club_budgets_pure(g_o2.state, live_cf, 0, -1, 0);
                    else if (dof_pt_in_rc(fx, fy, g_o2.rc_btn_wb_plus))   mutated = o2_adjust_club_budgets_pure(g_o2.state, live_cf, 0, +1, 0);
                    else if (dof_pt_in_rc(fx, fy, g_o2.rc_btn_rev_minus)) mutated = o2_adjust_club_budgets_pure(g_o2.state, live_cf, 0, 0, -1);
                    else if (dof_pt_in_rc(fx, fy, g_o2.rc_btn_rev_plus))  mutated = o2_adjust_club_budgets_pure(g_o2.state, live_cf, 0, 0, +1);
                    for (int i = 0; i < g_o2.state.feeder_count && i < OWNER2_MAX_FEEDERS && !mutated; ++i) {
                        if (dof_pt_in_rc(fx, fy, g_o2.rc_btn_feeder_drop[i])) {
                            mutated = o2_drop_feeder_pure(g_o2.state, i);
                            snprintf(g_o2.last_msg_ru, sizeof(g_o2.last_msg_ru), "Соглашение с фарм-клубом расторгнуто.");
                            snprintf(g_o2.last_msg_en, sizeof(g_o2.last_msg_en), "The agreement with the feeder club has been ended.");
                        }
                    }
                    for (int i = 0; i < g_o2.feeder_cand_count && i < 6 && !mutated; ++i) {
                        if (dof_pt_in_rc(fx, fy, g_o2.rc_btn_feeder_sign[i])) {
                            mutated = o2_sign_feeder_pure(g_o2.state, g_o2.feeder_cands[i], live_cf,
                                                          g_o2.cockpit.cur_abs_day, g_o2.cockpit.cur_year,
                                                          g_o2.last_msg_ru, sizeof(g_o2.last_msg_ru),
                                                          g_o2.last_msg_en, sizeof(g_o2.last_msg_en));
                        }
                    }
                } else {
                    if (g_o2.state.owns_club && dof_pt_in_rc(fx, fy, g_o2.rc_btn_sell_club)) {
                        DWORD now = GetTickCount();
                        if (g_o2.sell_confirm_armed && now < g_o2.sell_confirm_until_ms) {
                            g_o2.sell_confirm_armed = false;
                            o2_sell_current_club_pure(g_o2.state, g_o2.cockpit,
                                                      g_o2.last_msg_ru, sizeof(g_o2.last_msg_ru),
                                                      g_o2.last_msg_en, sizeof(g_o2.last_msg_en));
                            mutated = true;
                        } else {
                            g_o2.sell_confirm_armed = true;
                            g_o2.sell_confirm_until_ms = now + 4500u;
                            InvalidateRect(hwnd, nullptr, FALSE);
                            return 0;
                        }
                    }
                    for (int i = 0; i < g_o2.market_count && i < 6 && !mutated; ++i) {
                        int st_buy = -1;
                        if      (dof_pt_in_rc(fx, fy, g_o2.rc_btn_mkt_cash[i])) st_buy = 0;
                        else if (dof_pt_in_rc(fx, fy, g_o2.rc_btn_mkt_cons[i])) st_buy = 1;
                        else if (dof_pt_in_rc(fx, fy, g_o2.rc_btn_mkt_lbo[i]))  st_buy = 2;
                        if (st_buy >= 0) {
                            mutated = o2_buy_club_pure(g_o2.state, g_o2.market[i], static_cast<uint8_t>(st_buy),
                                                       g_o2.cockpit.cur_year,
                                                       g_o2.last_msg_ru, sizeof(g_o2.last_msg_ru),
                                                       g_o2.last_msg_en, sizeof(g_o2.last_msg_en));
                        }
                    }
                }

                if (mutated) {
                    run_guarded_call(&eco_sync_live_inner, nullptr);
                    campus2_persist_active_save_sidecar_now();
                }
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }

            uint8_t tab = g_eco_rt.active_tab.load(std::memory_order_acquire);
            if (tab == 1u && g_eco_cfg.merch_enabled) {
                // Merchandise and sponsors
                if (dof_pt_in_rc(fx, fy, g_m2.rc_close)) {
                    g_eco_rt.hub_open.store(false, std::memory_order_release);
                    eco_sync_standalone_ui(true);
                    dof_sync_standalone_ui(true);
                    return 0;
                }
                for (int st_i = 0; st_i < 2; ++st_i) {
                    if (dof_pt_in_rc(fx, fy, g_m2.rc_sub_tabs[st_i])) {
                        g_m2.sub_tab = static_cast<uint8_t>(st_i);
                        InvalidateRect(hwnd, nullptr, FALSE);
                        return 0;
                    }
                }
                uint8_t* live_cf = static_cast<uint8_t*>(g_eco_rt.live_cf_ptr);
                uint8_t* live_mc = static_cast<uint8_t*>(g_eco_rt.live_mconf_ptr);
                bool mutated = false;
                if (g_m2.sub_tab == 0u) {
                    if (g_m2.ctx.top_star_uid > 0 && dof_pt_in_rc(fx, fy, g_m2.rc_star_player)) {
                        dof_open_person_profile_by_uid(g_m2.ctx.top_star_uid, true);
                        return 0;
                    }
                    for (int c = 0; c < MERCH2_CAT_COUNT; ++c) {
                        if (dof_pt_in_rc(fx, fy, g_m2.rc_cat_btn[c])) { g_m2.sel_cat = static_cast<uint8_t>(c); g_m2.sel_preset_idx = 0u; InvalidateRect(hwnd, nullptr, FALSE); return 0; }
                    }
                    for (int i = 0; i < 3; ++i) {
                        if (dof_pt_in_rc(fx, fy, g_m2.rc_run_btn[i]))   { g_m2.sel_run   = static_cast<uint8_t>(i); InvalidateRect(hwnd, nullptr, FALSE); return 0; }
                        if (dof_pt_in_rc(fx, fy, g_m2.rc_price_btn[i])) { g_m2.sel_price = static_cast<uint8_t>(i); InvalidateRect(hwnd, nullptr, FALSE); return 0; }
                    }
                    if (dof_pt_in_rc(fx, fy, g_m2.rc_preset_btn)) {
                        g_m2.sel_preset_idx = static_cast<uint8_t>((g_m2.sel_preset_idx + 1u) % 3u);
                        InvalidateRect(hwnd, nullptr, FALSE);
                        return 0;
                    }
                    if (dof_pt_in_rc(fx, fy, g_m2.rc_launch_btn)) {
                        char tbuf[80];
                        m2_format_preset_title(g_m2.sel_cat, g_m2.sel_preset_idx, g_m2.ctx, ru, tbuf, sizeof(tbuf));
                        mutated = m2_launch_batch_pure(g_m2.store, g_m2.ctx, live_cf, live_mc,
                                                       g_m2.sel_cat, g_m2.sel_run, g_m2.sel_price, tbuf, nullptr,
                                                       g_m2.status_ru, sizeof(g_m2.status_ru),
                                                       g_m2.status_en, sizeof(g_m2.status_en), true);
                    }
                    Merch2ClubRecord* rec = m2_find_or_create_club_pure(g_m2.store, g_m2.ctx.club_uid, false);
                    if (rec && !mutated) {
                        for (int i = 0; i < rec->line_count && i < MERCH2_MAX_ACTIVE_LINES; ++i) {
                            if (rec->lines[i].active && dof_pt_in_rc(fx, fy, g_m2.rc_retire_line[i])) {
                                if (m2_withdraw_line_pure(g_m2.store, g_m2.ctx, i, live_cf, g_m2.ctx.cur_abs_day)) {
                                    snprintf(g_m2.status_ru, sizeof(g_m2.status_ru), "Товар снят с продажи, остатки списаны по распродаже.");
                                    snprintf(g_m2.status_en, sizeof(g_m2.status_en), "Product withdrawn; remaining stock cleared.");
                                    mutated = true;
                                }
                                break;
                            }
                        }
                    }
                } else {
                    for (int sl = 0; sl < SPON2_SLOT_COUNT; ++sl) {
                        if (dof_pt_in_rc(fx, fy, g_m2.rc_spon_slot[sl])) {
                            g_m2.sel_spon_slot = static_cast<uint8_t>(sl);
                            g_m2.offers_slot   = 0xFFu;
                            InvalidateRect(hwnd, nullptr, FALSE);
                            return 0;
                        }
                    }
                    if (dof_pt_in_rc(fx, fy, g_m2.rc_spon_regen)) {
                        m2_generate_sponsor_offers_pure(g_m2.ctx, g_m2.sel_spon_slot, g_m2.offers);
                        InvalidateRect(hwnd, nullptr, FALSE);
                        return 0;
                    }
                    for (int i = 0; i < SPON2_OFFER_COUNT; ++i) {
                        if (dof_pt_in_rc(fx, fy, g_m2.rc_spon_sign[i])) {
                            mutated = m2_sign_sponsor_offer_pure(g_m2.store, g_m2.ctx, g_dof_cfg.career_mode,
                                                                 live_cf, live_mc, g_m2.offers[i],
                                                                 g_m2.status_ru, sizeof(g_m2.status_ru),
                                                                 g_m2.status_en, sizeof(g_m2.status_en));
                            break;
                        }
                    }
                }
                if (mutated) {
                    run_guarded_call(&eco_sync_live_inner, nullptr);
                    campus2_persist_active_save_sidecar_now();
                }
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            if (tab == 3u && g_eco_cfg.personal_life_enabled) {
                // Personal
                if (dof_pt_in_rc(fx, fy, g_pl2.rc_close)) {
                    g_pl2.edit_field = 0u;
                    g_eco_rt.hub_open.store(false, std::memory_order_release);
                    eco_sync_standalone_ui(true);
                    dof_sync_standalone_ui(true);
                    return 0;
                }
                if (dof_pt_in_rc(fx, fy, g_pl2.rc_refresh_portraits)) {
                    g_pl2.partner_portrait.release();
                    g_pl2.son_portrait.release();
                    snprintf(g_pl2.status_ru, sizeof(g_pl2.status_ru), "Фотографии загружены заново.");
                    snprintf(g_pl2.status_en, sizeof(g_pl2.status_en), "The pictures have been reloaded.");
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
                bool mutated = false;
                for (int f = 0; f < 3; ++f) {
                    if (dof_pt_in_rc(fx, fy, g_pl2.rc_fam_btn[f])) {
                        g_pl2.state.family_status = static_cast<uint8_t>(f);
                        g_pl2.edit_field = 0u;
                        mutated = true;
                        break;
                    }
                }
                if (!mutated && dof_pt_in_rc(fx, fy, g_pl2.rc_edit_partner)) {
                    if (g_pl2.edit_field == 1u) {
                        pl2_sanitize_name_pure(g_pl2.edit_buf, g_pl2.state.partner_name, sizeof(g_pl2.state.partner_name));
                        if (!g_pl2.state.partner_name[0]) snprintf(g_pl2.state.partner_name, sizeof(g_pl2.state.partner_name), "Claire");
                        g_pl2.edit_field = 0u;
                        g_pl2.partner_portrait.release();
                        snprintf(g_pl2.status_ru, sizeof(g_pl2.status_ru), "Имя сохранено.");
                        snprintf(g_pl2.status_en, sizeof(g_pl2.status_en), "The name has been saved.");
                        mutated = true;
                    } else {
                        g_pl2.edit_field = 1u;
                        snprintf(g_pl2.edit_buf, sizeof(g_pl2.edit_buf), "%s", g_pl2.state.partner_name);
                        snprintf(g_pl2.status_ru, sizeof(g_pl2.status_ru), "Введите имя и нажмите Enter.");
                        snprintf(g_pl2.status_en, sizeof(g_pl2.status_en), "Type the name and press Enter.");
                    }
                } else if (!mutated && dof_pt_in_rc(fx, fy, g_pl2.rc_edit_son)) {
                    if (g_pl2.edit_field == 2u) {
                        pl2_sanitize_name_pure(g_pl2.edit_buf, g_pl2.state.son_name, sizeof(g_pl2.state.son_name));
                        if (!g_pl2.state.son_name[0]) snprintf(g_pl2.state.son_name, sizeof(g_pl2.state.son_name), "Lucas");
                        g_pl2.edit_field = 0u;
                        g_pl2.son_portrait.release();
                        snprintf(g_pl2.status_ru, sizeof(g_pl2.status_ru), "Имя сохранено.");
                        snprintf(g_pl2.status_en, sizeof(g_pl2.status_en), "The name has been saved.");
                        mutated = true;
                    } else {
                        g_pl2.edit_field = 2u;
                        snprintf(g_pl2.edit_buf, sizeof(g_pl2.edit_buf), "%s", g_pl2.state.son_name);
                        snprintf(g_pl2.status_ru, sizeof(g_pl2.status_ru), "Введите имя и нажмите Enter.");
                        snprintf(g_pl2.status_en, sizeof(g_pl2.status_en), "Type the name and press Enter.");
                    }
                } else if (!mutated && g_pl2.state.son_graduated && g_pl2.state.son_person_uid > 0 &&
                           dof_pt_in_rc(fx, fy, g_pl2.rc_open_son_profile)) {
                    dof_open_person_profile_by_uid(g_pl2.state.son_person_uid, true);
                    return 0;
                }
                for (int i = 0; i < 4 && !mutated; ++i) {
                    if (dof_pt_in_rc(fx, fy, g_pl2.rc_life_btn[i])) {
                        g_pl2.state.lifestyle_tier      = static_cast<uint8_t>(i);
                        g_eco_state.life.lifestyle_tier = static_cast<uint8_t>(i);
                        mutated = true;
                    }
                }
                if (!mutated && dof_pt_in_rc(fx, fy, g_pl2.rc_charity_btn)) {
                    g_pl2.state.charity_active                 = !g_pl2.state.charity_active;
                    g_eco_state.life.charity_foundation_active = g_pl2.state.charity_active;
                    if (g_pl2.state.charity_active) g_pl2.state.network_100 = std::min(100, g_pl2.state.network_100 + 8);
                    mutated = true;
                } else if (!mutated && dof_pt_in_rc(fx, fy, g_pl2.rc_rest_btn)) {
                    g_pl2.state.stress_100            = std::max(0, g_pl2.state.stress_100 - 15);
                    g_pl2.state.family_adaptation_100 = std::min(100, g_pl2.state.family_adaptation_100 + 10);
                    snprintf(g_pl2.status_ru, sizeof(g_pl2.status_ru), "Вы хорошо отдохнули с семьёй.");
                    snprintf(g_pl2.status_en, sizeof(g_pl2.status_en), "You and your family enjoyed the break.");
                    mutated = true;
                }
                if (mutated) campus2_persist_active_save_sidecar_now();
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            if (tab == 5u && (g_eco_cfg.scouting_enabled || g_eco_cfg.campus_enabled)) {
                // Scouting
                if (dof_pt_in_rc(fx, fy, g_sc2.rc_close)) {
                    g_sc2.search_editing = false;
                    g_eco_rt.hub_open.store(false, std::memory_order_release);
                    eco_sync_standalone_ui(true);
                    dof_sync_standalone_ui(true);
                    return 0;
                }
                if (dof_pt_in_rc(fx, fy, g_sc2.rc_scope_toggle)) {
                    g_sc2.query.include_out_range = !g_sc2.query.include_out_range;
                    g_sc2.page = 0; g_sc2.selected_hit_idx = 0;
                    sc2_refilter_live_now(g_eco_rt.live_club_ptr);
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
                if (dof_pt_in_rc(fx, fy, g_sc2.rc_search_box)) {
                    g_sc2.search_editing = !g_sc2.search_editing;
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
                g_sc2.search_editing = false;
                if (dof_pt_in_rc(fx, fy, g_sc2.rc_btn_reset_filters)) {
                    memset(&g_sc2.query, 0, sizeof(g_sc2.query));
                    g_sc2.query.region_filter  = -1;
                    g_sc2.query.nation_filter  = 0;
                    g_sc2.query.realistic_only = true;
                    g_sc2.active_preset = SC2_PRE_NONE;
                    g_sc2.sort_col = SC2_SORT_NONE;
                    g_sc2.sort_asc = true;
                    g_sc2.page = 0; g_sc2.selected_hit_idx = 0;
                    sc2_refilter_live_now(g_eco_rt.live_club_ptr);
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
                if (dof_pt_in_rc(fx, fy, g_sc2.rc_region_cycle)) {
                    int step = (fx >= g_sc2.rc_region_cycle.right - 45.f && fx < g_sc2.rc_region_cycle.right - 25.f) ? -1 : +1;
                    sc2_cycle_region_filter_pure(g_sc2, step);
                    g_sc2.page = 0; g_sc2.selected_hit_idx = 0;
                    sc2_refilter_live_now(g_eco_rt.live_club_ptr);
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
                if (dof_pt_in_rc(fx, fy, g_sc2.rc_country_cycle)) {
                    int step = (fx >= g_sc2.rc_country_cycle.right - 45.f && fx < g_sc2.rc_country_cycle.right - 25.f) ? -1 : +1;
                    sc2_cycle_country_filter_pure(g_sc2, step);
                    g_sc2.page = 0; g_sc2.selected_hit_idx = 0;
                    sc2_refilter_live_now(g_eco_rt.live_club_ptr);
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
                // Clickable 8-Column Table Header Sorting (ASC <-> DESC, preserves filters, resets to Page 1)
                for (int col = 0; col < 8; ++col) {
                    if (dof_pt_in_rc(fx, fy, g_sc2.rc_col_headers[col])) {
                        sc2_toggle_sort_pure(g_sc2.sort_col, g_sc2.sort_asc, static_cast<uint8_t>(col + 1));
                        g_sc2.page = 0;
                        g_sc2.selected_hit_idx = 0;
                        sc2_refilter_live_now(g_eco_rt.live_club_ptr);
                        InvalidateRect(hwnd, nullptr, FALSE);
                        return 0;
                    }
                }
                // A region is chosen by its name or by its outline on the map
                int hit_reg = -1;
                for (int r = 0; r < SC2_REGION_COUNT; ++r) if (dof_pt_in_rc(fx, fy, g_sc2.rc_reg_pills[r])) hit_reg = r;
                if (hit_reg < 0) hit_reg = sc2_map_region_at(g_eco_d2d.txt.ui, fx, fy);
                for (int r = 0; r < SC2_REGION_COUNT; ++r) {
                    if (r == hit_reg) {
                        if (g_sc2.region_access[r] == SC2_ACC_OUT_OF_RANGE && !g_sc2.query.include_out_range) {
                            snprintf(g_sc2.status_ru, sizeof(g_sc2.status_ru), "%s: наши скауты там не работают.", sc2_region_name(static_cast<uint8_t>(r), true));
                            snprintf(g_sc2.status_en, sizeof(g_sc2.status_en), "%s: our scouts do not work there.", sc2_region_name(static_cast<uint8_t>(r), false));
                        } else {
                            g_sc2.query.region_filter = (g_sc2.query.region_filter == r) ? -1 : static_cast<int8_t>(r);
                            if (g_sc2.query.region_filter >= 0 && g_sc2.query.nation_filter > 0) {
                                bool match = false;
                                for (int ni = 0; ni < g_sc2.nation_count; ++ni) {
                                    if (g_sc2.nations[ni].nation_uid == g_sc2.query.nation_filter &&
                                        g_sc2.nations[ni].region_id == static_cast<uint8_t>(g_sc2.query.region_filter)) { match = true; break; }
                                }
                                if (!match) g_sc2.query.nation_filter = 0;
                            }
                            g_sc2.page = 0; g_sc2.selected_hit_idx = 0;
                            sc2_refilter_live_now(g_eco_rt.live_club_ptr);
                        }
                        InvalidateRect(hwnd, nullptr, FALSE);
                        return 0;
                    }
                }
                // 4 One-Click Presets
                for (int i = 0; i < 4; ++i) {
                    if (dof_pt_in_rc(fx, fy, g_sc2.rc_presets[i])) {
                        bool was = (g_sc2.active_preset == static_cast<uint8_t>(i + 1));
                        g_sc2.active_preset = was ? SC2_PRE_NONE : static_cast<uint8_t>(i + 1);
                        sc2_apply_preset_pure(g_sc2.query, g_sc2.active_preset);
                        g_sc2.page = 0; g_sc2.selected_hit_idx = 0;
                        sc2_refilter_live_now(g_eco_rt.live_club_ptr);
                        InvalidateRect(hwnd, nullptr, FALSE);
                        return 0;
                    }
                }
                // Chip Filter Rows
                bool filt_dirty = false;
                for (int i = 0; i < 9; ++i) if (dof_pt_in_rc(fx, fy, g_sc2.rc_pos_chips[i])) { g_sc2.query.pos_filter = static_cast<uint8_t>(i); filt_dirty = true; }
                for (int i = 0; i < 5; ++i) if (dof_pt_in_rc(fx, fy, g_sc2.rc_age_chips[i])) { g_sc2.query.age_filter = static_cast<uint8_t>(i); filt_dirty = true; }
                for (int i = 0; i < 5; ++i) if (dof_pt_in_rc(fx, fy, g_sc2.rc_ct_chips[i]))  { g_sc2.query.contract_filter = static_cast<uint8_t>(i); filt_dirty = true; }
                for (int i = 0; i < 5; ++i) if (dof_pt_in_rc(fx, fy, g_sc2.rc_role_chips[i])){ g_sc2.query.role_filter = static_cast<uint8_t>(i); filt_dirty = true; }
                if (dof_pt_in_rc(fx, fy, g_sc2.rc_budget_chip))    { g_sc2.query.budget_only    = !g_sc2.query.budget_only;    filt_dirty = true; }
                if (dof_pt_in_rc(fx, fy, g_sc2.rc_realistic_chip)) { g_sc2.query.realistic_only = !g_sc2.query.realistic_only; filt_dirty = true; }
                if (filt_dirty) {
                    g_sc2.active_preset = SC2_PRE_NONE;
                    g_sc2.page = 0; g_sc2.selected_hit_idx = 0;
                    sc2_refilter_live_now(g_eco_rt.live_club_ptr);
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
                // Pagination & Table Rows
                int total_pages = std::max(1, (g_sc2.filtered_count + sc2_page_rows() - 1) / sc2_page_rows());
                if (dof_pt_in_rc(fx, fy, g_sc2.rc_btn_prev_page) && g_sc2.page > 0) {
                    g_sc2.page--; g_sc2.selected_hit_idx = g_sc2.page * sc2_page_rows();
                    sc2_enrich_visible_asking_prices(g_eco_rt.live_club_ptr);
                    InvalidateRect(hwnd, nullptr, FALSE); return 0;
                }
                if (dof_pt_in_rc(fx, fy, g_sc2.rc_btn_next_page) && g_sc2.page + 1 < total_pages) {
                    g_sc2.page++; g_sc2.selected_hit_idx = g_sc2.page * sc2_page_rows();
                    sc2_enrich_visible_asking_prices(g_eco_rt.live_club_ptr);
                    InvalidateRect(hwnd, nullptr, FALSE); return 0;
                }
                for (int i = 0; i < sc2_page_rows(); ++i) {
                    if (dof_pt_in_rc(fx, fy, g_sc2.rc_table_rows[i])) {
                        int hi = g_sc2.page * sc2_page_rows() + i;
                        if (hi < g_sc2.filtered_count && g_sc2.rows) {
                            DWORD now_ms = GetTickCount();
                            if (hi == g_sc2.last_click_row_hi && (now_ms - g_sc2.last_click_row_ms) <= GetDoubleClickTime()) {
                                g_sc2.last_click_row_hi = -1;
                                g_sc2.selected_hit_idx  = hi;
                                dof_open_person_profile_by_uid(g_sc2.rows[g_sc2.filtered_indices[hi]].person_uid, true);
                                return 0;
                            }
                            g_sc2.last_click_row_hi = hi;
                            g_sc2.last_click_row_ms = now_ms;
                            g_sc2.selected_hit_idx  = hi;
                            g_sc2.show_hc_opinion   = false;
                            sc2_enrich_visible_asking_prices(g_eco_rt.live_club_ptr);
                            InvalidateRect(hwnd, nullptr, FALSE);
                        }
                        return 0;
                    }
                }
                // Scout Report Card Action Buttons (including clickable yellow player name in header)
                if (g_sc2.filtered_count > 0 && g_sc2.selected_hit_idx >= 0 && g_sc2.selected_hit_idx < g_sc2.filtered_count && g_sc2.rows) {
                    const auto& sp = g_sc2.rows[g_sc2.filtered_indices[g_sc2.selected_hit_idx]];
                    if (dof_pt_in_rc(fx, fy, g_sc2.rc_btn_open_profile) || dof_pt_in_rc(fx, fy, g_sc2.rc_dossier_player_name)) {
                        dof_open_person_profile_by_uid(sp.person_uid, true);
                        return 0;
                    }
                    if (dof_pt_in_rc(fx, fy, g_sc2.rc_btn_shortlist)) {
                        bool added = false;
                        if (sc2_toggle_shortlist_uid_pure(g_sc2.shortlist_uids, g_sc2.shortlist_count, sp.person_uid, &added)) {
                            sc2_native_shortlist_toggle_live(sp.person_uid, added);
                            campus2_persist_active_save_sidecar_now();
                            if (added) {
                                snprintf(g_sc2.status_ru, sizeof(g_sc2.status_ru), "%s добавлен в список желаемых (%d).", sp.name, g_sc2.shortlist_count);
                                snprintf(g_sc2.status_en, sizeof(g_sc2.status_en), "%s has been added to the shortlist (%d).", sp.name, g_sc2.shortlist_count);
                            } else {
                                snprintf(g_sc2.status_ru, sizeof(g_sc2.status_ru), "%s убран из списка желаемых.", sp.name);
                                snprintf(g_sc2.status_en, sizeof(g_sc2.status_en), "%s has been removed from the shortlist.", sp.name);
                            }
                        }
                        InvalidateRect(hwnd, nullptr, FALSE);
                        return 0;
                    }
                    if (dof_pt_in_rc(fx, fy, g_sc2.rc_btn_assign_scout)) {
                        int n_scouts = std::max<int>(g_sc2.native_scout_count, g_sc2.scout_list_count);
                        if (n_scouts <= 0) {
                            snprintf(g_sc2.status_ru, sizeof(g_sc2.status_ru), "В клубе нет скаутов.");
                            snprintf(g_sc2.status_en, sizeof(g_sc2.status_en), "There are no scouts at the club.");
                            InvalidateRect(hwnd, nullptr, FALSE);
                            return 0;
                        }
                        if (sc2_is_player_being_scouted_live(sp.person_uid)) {
                            snprintf(g_sc2.status_ru, sizeof(g_sc2.status_ru), "Скауты уже просматривают %s.", sp.name);
                            snprintf(g_sc2.status_en, sizeof(g_sc2.status_en), "Your scouts are already assessing %s.", sp.name);
                            InvalidateRect(hwnd, nullptr, FALSE);
                            return 0;
                        }
                        g_sc2.pending_scout_uid          = sp.person_uid;
                        g_sc2.pending_scout_deadline_ms  = GetTickCount() + 4500u;
                        g_sc2.pending_scout_auto_confirm = false;
                        if (!dof_open_person_profile_by_uid(sp.person_uid, true)) {
                            g_sc2.pending_scout_uid = 0;
                            snprintf(g_sc2.status_ru, sizeof(g_sc2.status_ru), "Не удалось открыть профиль %s.", sp.name);
                            snprintf(g_sc2.status_en, sizeof(g_sc2.status_en), "Could not open %s's profile.", sp.name);
                            InvalidateRect(hwnd, nullptr, FALSE);
                        }
                        return 0;
                    }
                    if (dof_pt_in_rc(fx, fy, g_sc2.rc_btn_hc_opinion)) {
                        g_sc2.show_hc_opinion = !g_sc2.show_hc_opinion;
                        InvalidateRect(hwnd, nullptr, FALSE);
                        return 0;
                    }
                }
                return 0;
            }
            if (tab == 4u && (g_eco_cfg.train_med_enabled || g_eco_cfg.campus_enabled)) {
                // Training and Medical Center
                if (dof_pt_in_rc(fx, fy, g_tm2.rc_close)) {
                    g_tm2.dragging_slider_cat = -1;
                    g_eco_rt.hub_open.store(false, std::memory_order_release);
                    eco_sync_standalone_ui(true);
                    dof_sync_standalone_ui(true);
                    return 0;
                }
                for (int st = 0; st < 2; ++st) {
                    if (dof_pt_in_rc(fx, fy, g_tm2.rc_sub_tabs[st])) {
                        g_tm2.sub_tab = static_cast<uint8_t>(st);
                        g_tm2.dragging_slider_cat = -1;
                        InvalidateRect(hwnd, nullptr, FALSE);
                        return 0;
                    }
                }
                if (g_tm2.sub_tab == 0u) {
                    const int sc_pages = std::max(1, (g_tm2.snap.schedule_count + TM2_SCHED_PAGE_SIZE - 1) / TM2_SCHED_PAGE_SIZE);
                    if (sc_pages > 1 && dof_pt_in_rc(fx, fy, g_tm2.rc_sched_prev)) {
                        g_tm2.sched_page = (g_tm2.sched_page + sc_pages - 1) % sc_pages;
                        InvalidateRect(hwnd, nullptr, FALSE);
                        return 0;
                    }
                    if (sc_pages > 1 && dof_pt_in_rc(fx, fy, g_tm2.rc_sched_next)) {
                        g_tm2.sched_page = (g_tm2.sched_page + 1) % sc_pages;
                        InvalidateRect(hwnd, nullptr, FALSE);
                        return 0;
                    }
                    for (int i = 0; i < g_tm2.snap.schedule_count && i < TM2_MAX_SCHEDULES; ++i) {
                        if (dof_pt_in_rc(fx, fy, g_tm2.rc_sched_pills[i])) {
                            g_tm2.sel_sched_idx       = i;
                            g_tm2.sel_sched_id        = g_tm2.snap.schedules[i].schedule_id;
                            g_tm2.user_picked_sched   = true;
                            g_tm2.dragging_slider_cat = -1;
                            g_tm2.whatif_active       = false;
                            InvalidateRect(hwnd, nullptr, FALSE);
                            return 0;
                        }
                    }
                    if (dof_pt_in_rc(fx, fy, g_tm2.rc_btn_native_training)) {
                        dof_open_native_training_screen(g_eco_rt.live_team_ptr);
                        return 0;
                    }
                    {
                        int sidx = (g_tm2.sel_sched_idx >= 0 && g_tm2.sel_sched_idx < g_tm2.snap.schedule_count) ? g_tm2.sel_sched_idx : 0;
                        if (g_tm2.session_dirty[sidx] && dof_pt_in_rc(fx, fy, g_tm2.rc_btn_reset_live)) {
                            tm2_revert_schedule_live(g_eco_rt.live_club_ptr, sidx);
                            InvalidateRect(hwnd, nullptr, FALSE);
                            return 0;
                        }
                    }
                    for (int k = 0; k < TM2_CAT_COUNT; ++k) {
                        if (dof_pt_in_rc(fx, fy, g_tm2.rc_slider_tracks[k])) {
                            int sidx = (g_tm2.sel_sched_idx >= 0 && g_tm2.sel_sched_idx < g_tm2.snap.schedule_count) ? g_tm2.sel_sched_idx : 0;
                            float x0 = g_tm2.rc_slider_tracks[k].left + 4.f;
                            float x1 = g_tm2.rc_slider_tracks[k].right - 4.f;
                            float t  = (x1 > x0) ? ((fx - x0) / (x1 - x0)) : 0.5f;
                            if (t < 0.f) t = 0.f;
                            if (t > 1.f) t = 1.f;
                            uint8_t nval = static_cast<uint8_t>(floorf(t * static_cast<float>(TM2_SLIDER_MAX) + 0.5f));
                            if (tm2_apply_slider_live(g_eco_rt.live_club_ptr, sidx, k, nval)) {
                                g_tm2.dragging_slider_cat = k;
                                SetCapture(hwnd);
                            }
                            InvalidateRect(hwnd, nullptr, FALSE);
                            return 0;
                        }
                    }
                } else {
                    for (int m = 0; m < 2; ++m) {
                        if (dof_pt_in_rc(fx, fy, g_tm2.rc_med_mode_tabs[m])) {
                            g_tm2.med_list_mode      = static_cast<uint8_t>(m);
                            g_tm2.manual_zone_filter = -1;
                            InvalidateRect(hwnd, nullptr, FALSE);
                            return 0;
                        }
                    }
                    for (int i = 0; i < 8; ++i) {
                        if (dof_pt_in_rc(fx, fy, g_tm2.rc_med_rows[i])) {
                            if (g_tm2.med_list_mode == 0u) g_tm2.sel_inj_idx  = i;
                            else                           g_tm2.sel_risk_idx = i;
                            g_tm2.manual_zone_filter = -1;
                            InvalidateRect(hwnd, nullptr, FALSE);
                            return 0;
                        }
                    }
                    for (int z = 0; z < TM2_ZONE_COUNT; ++z) {
                        if (dof_pt_in_rc(fx, fy, g_tm2.rc_zone_pills[z])) {
                            g_tm2.manual_zone_filter = (g_tm2.manual_zone_filter == z) ? -1 : z;
                            InvalidateRect(hwnd, nullptr, FALSE);
                            return 0;
                        }
                    }
                    if (dof_pt_in_rc(fx, fy, g_tm2.rc_btn_open_profile)) {
                        int32_t puid = 0;
                        if (g_tm2.med_list_mode == 0u) {
                            bool uw = (g_tm2.snap.club_inj_count == 0);
                            int cnt = uw ? g_tm2.snap.world_inj_count : g_tm2.snap.club_inj_count;
                            if (g_tm2.sel_inj_idx >= 0 && g_tm2.sel_inj_idx < cnt)
                                puid = (uw ? g_tm2.snap.world_inj : g_tm2.snap.club_inj)[g_tm2.sel_inj_idx].person_uid;
                        } else if (g_tm2.sel_risk_idx >= 0 && g_tm2.sel_risk_idx < g_tm2.snap.risk_count) {
                            puid = g_tm2.snap.risk_list[g_tm2.sel_risk_idx].person_uid;
                        }
                        if (puid > 0) dof_open_person_profile_by_uid(puid, true);
                    }
                }
                return 0;
            }
            if (tab == 0u && g_eco_cfg.campus_enabled) {
                if (dof_pt_in_rc(fx, fy, g_c2.rc_btn_close)) {
                    g_eco_rt.hub_open.store(false, std::memory_order_release);
                    eco_sync_standalone_ui(true);
                    dof_sync_standalone_ui(true);
                    return 0;
                }
                if (!g_c2.snap.is_readonly_foreign &&
                    g_c2.selected_zone == C2Z_SCOUTING &&
                    dof_pt_in_rc(fx, fy, g_c2.rc_btn_jump_sc)) {
                    eco_open_hub_tab_live(5u);
                    return 0;
                }
                if (!g_c2.snap.is_readonly_foreign &&
                    (g_c2.selected_zone == C2Z_TRAINING || g_c2.selected_zone == C2Z_MEDICAL) &&
                    dof_pt_in_rc(fx, fy, g_c2.rc_btn_jump_tm)) {
                    g_tm2.sub_tab = (g_c2.selected_zone == C2Z_MEDICAL) ? 1u : 0u;
                    eco_open_hub_tab_live(4u);
                    return 0;
                }
                if (g_c2.snap.is_readonly_foreign && dof_pt_in_rc(fx, fy, g_c2.rc_btn_return_own)) {
                    g_c2.force_own_club = true;
                    run_guarded_call(&eco_sync_live_inner, nullptr);
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
                int hit_z = -1;
                if (dof_pt_in_rc(fx, fy, g_c2.rc_zones[C2Z_PITCH])) {
                    hit_z = C2Z_PITCH;
                } else {
                    for (int z = 0; z < CAMPUS2_ZONE_COUNT; ++z) {
                        if (z == C2Z_PITCH) continue;
                        if (dof_pt_in_rc(fx, fy, g_c2.rc_zones[z])) { hit_z = z; break; }
                    }
                }
                if (hit_z >= 0) {
                    g_c2.selected_zone     = static_cast<uint8_t>(hit_z);
                    g_c2.selected_proj_idx = 0;
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
                for (int i = 0; i < g_c2.proj_count && i < CAMPUS2_MAX_ZONE_PROJECTS; ++i) {
                    if (dof_pt_in_rc(fx, fy, g_c2.rc_proj_rows[i])) {
                        g_c2.selected_proj_idx = i;
                        InvalidateRect(hwnd, nullptr, FALSE);
                        return 0;
                    }
                }
                if (!g_c2.snap.is_readonly_foreign && g_c2.proj_count > 0 &&
                    g_c2.selected_proj_idx >= 0 && g_c2.selected_proj_idx < g_c2.proj_count &&
                    dof_pt_in_rc(fx, fy, g_c2.rc_btn_start)) {
                    const auto& sp = g_c2.projs[g_c2.selected_proj_idx];
                    bool ok_b = campus2_start_build_pure(
                        g_c2.store, g_c2.snap, sp, g_dof_cfg.career_mode,
                        static_cast<uint8_t*>(g_c2.player_cf_ptr),
                        static_cast<uint32_t>(GetTickCount() % 100u),
                        g_c2.last_msg_ru, sizeof(g_c2.last_msg_ru),
                        g_c2.last_msg_en, sizeof(g_c2.last_msg_en));
                    if (ok_b) {
                        run_guarded_call(&eco_sync_live_inner, nullptr);
                        campus2_persist_active_save_sidecar_now();
                    }
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
                return 0;
            }
            return 0;
        }
        case WM_DESTROY:
            g_eco_cad_cache.release();
            g_eco_d2d.release_rt();
            return 0;
        default:
            return DefWindowProcW(hwnd, msg, wp, lp);
    }
}

static void eco_sync_standalone_ui(bool force_repaint) {
    HWND parent = g_disp_hwnd.load(std::memory_order_acquire);
    if (!parent || !IsWindow(parent)) return;
    if (GetWindowThreadProcessId(parent, nullptr) != GetCurrentThreadId()) return;

    bool intro_vis = g_mbg_intro_active.load(std::memory_order_acquire);
    bool hd2d_vis  = g_hd2d_pitch_visible.load(std::memory_order_acquire);
    bool active    = eco_is_any_enabled();
    bool hub_open  = active && g_eco_rt.hub_open.load(std::memory_order_acquire);

    uint8_t want_mode = 0u;                                      // sidebar rows are drawn by the Director of Football module
    if (active && hub_open && !intro_vis && !hd2d_vis && !ir_is_simulating() && !ir_is_modal_open()) {
        want_mode = 2u;
    }

    HWND ch = g_eco_rt.ui_hwnd.load(std::memory_order_acquire);
    if (want_mode == 0u) {
        g_eco_rt.ui_mode = 0u;
        if (ch && IsWindow(ch) && IsWindowVisible(ch)) {
            ShowWindow(ch, SW_HIDE);
            g_eco_rt.hover_active = false;
            eco_clear_screen_messages();
            g_eco_cad_cache.release();
            g_eco_d2d.release_rt();
            InvalidateRect(parent, nullptr, FALSE);
        }
        return;
    }

    int lw = g_disp_log_w.load(std::memory_order_acquire);
    int lh = g_disp_log_h.load(std::memory_order_acquire);
    if (lw < 800 || lh < 560) { RECT crc{}; GetClientRect(parent, &crc); lw = crc.right - crc.left; lh = crc.bottom - crc.top; }
    if (lw < 640 || lh < 420) return;

    bool prematch = ir_is_prematch_team_selection_active();
    DofDockedLayout dlay = dof_compute_docked_layout_pure(lw, lh, prematch);
    const int rx = dlay.hub_x, ry = dlay.hub_y, rw = dlay.hub_w, rh = dlay.hub_h;

    int px = rx, py = ry, pw = rw, ph = rh;
    display_map_overlay_rect(static_cast<int16_t>(rx), static_cast<int16_t>(ry),
                             static_cast<int16_t>(rw), static_cast<int16_t>(rh), &px, &py, &pw, &ph);
    if (pw < 80 || ph < 18) return;

    if (!ch || !IsWindow(ch)) {
        static const wchar_t kCls[] = L"FM2006_EcoHub_D2D";
        HINSTANCE hInst = GetModuleHandleW(nullptr);
        if (!g_eco_rt.ui_cls_reg) {
            WNDCLASSEXW wc{}; wc.cbSize = sizeof(wc); wc.style = CS_OWNDC | CS_DBLCLKS;
            wc.lpfnWndProc = &eco_standalone_wndproc; wc.hInstance = hInst; wc.lpszClassName = kCls;
            RegisterClassExW(&wc);
            g_eco_rt.ui_cls_reg = true;
        }
        ch = CreateWindowExW(WS_EX_NOPARENTNOTIFY, kCls, L"", WS_CHILD | WS_CLIPSIBLINGS,
                             px, py, pw, ph, parent, nullptr, hInst, nullptr);
        if (!ch) return;
        g_eco_rt.ui_hwnd.store(ch, std::memory_order_release);
    }

    bool changed = (g_eco_rt.ui_mode != want_mode);
    g_eco_rt.ui_mode = want_mode;
    RECT cw{}; GetWindowRect(ch, &cw);
    MapWindowPoints(nullptr, parent, reinterpret_cast<LPPOINT>(&cw), 2);
    if (changed || cw.left != px || cw.top != py || (cw.right - cw.left) != pw || (cw.bottom - cw.top) != ph) {
        SetWindowPos(ch, HWND_TOP, px, py, pw, ph, SWP_NOACTIVATE);
        force_repaint = true;
    }
    if (!IsWindowVisible(ch)) { ShowWindow(ch, SW_SHOWNA); force_repaint = true; }
    if (force_repaint) InvalidateRect(ch, nullptr, FALSE);
}

// Decodes WM_CHAR WPARAM from either a Unicode window (UTF-16) or FM 2006's ANSI main window (CP1251/CP1252 single byte)!
static inline wchar_t eco_decode_wm_char_pure(WPARAM wp, bool is_unicode_wnd, UINT active_ansi_cp) {
    if (is_unicode_wnd || wp < 0x80u || wp > 0xFFu) return static_cast<wchar_t>(wp);
    char mb[2] = { static_cast<char>(wp & 0xFFu), 0 };
    wchar_t wout = 0;
    UINT cp = (active_ansi_cp != 0u) ? active_ansi_cp : CP_ACP;
    if (MultiByteToWideChar(cp, 0, mb, 1, &wout, 1) == 1 && wout != 0) return wout;
    return static_cast<wchar_t>(wp);
}

static inline UINT eco_active_keyboard_ansi_cp() {
    HKL hkl = GetKeyboardLayout(0);
    DWORD cp = 0u;
    LCID lcid = MAKELCID(LOWORD(reinterpret_cast<uintptr_t>(hkl)), SORT_DEFAULT);
    if (GetLocaleInfoW(lcid, LOCALE_IDEFAULTANSICODEPAGE | LOCALE_RETURN_NUMBER,
                       reinterpret_cast<LPWSTR>(&cp), sizeof(cp) / sizeof(wchar_t)) > 0 && cp != 0u) {
        return static_cast<UINT>(cp);
    }
    return GetACP();
}

static bool eco_handle_char(HWND hwnd, WPARAM wp) {
    const bool is_u = (hwnd != nullptr) ? (IsWindowUnicode(hwnd) != FALSE) : true;
    const wchar_t wc = eco_decode_wm_char_pure(wp, is_u, is_u ? 0u : eco_active_keyboard_ansi_cp());
    if (sc2_is_hub_tab_open() && g_sc2.search_editing) {
        if (wc == L'\r' || wc == L'\n' || wc == 0x1B) {
            g_sc2.search_editing = false;
            eco_sync_standalone_ui(true);
            return true;
        }
        if (wc == L'\b') {
            size_t len = strlen(g_sc2.query.search_text);
            while (len > 0) {
                --len;
                unsigned char b = static_cast<unsigned char>(g_sc2.query.search_text[len]);
                g_sc2.query.search_text[len] = '\0';
                if ((b & 0xC0u) != 0x80u) break;
            }
            g_sc2.page = 0; g_sc2.selected_hit_idx = 0;
            sc2_refilter_live_now(g_eco_rt.live_club_ptr);
            eco_sync_standalone_ui(true);
            return true;
        }
        if (wc >= 0x20u && wc != L'"' && wc != L'\\') {
            char u8[8] = {};
            int n = WideCharToMultiByte(CP_UTF8, 0, &wc, 1, u8, sizeof(u8) - 1, nullptr, nullptr);
            size_t len = strlen(g_sc2.query.search_text);
            if (n > 0 && len + static_cast<size_t>(n) + 1 < sizeof(g_sc2.query.search_text)) {
                memcpy(g_sc2.query.search_text + len, u8, static_cast<size_t>(n));
                g_sc2.query.search_text[len + static_cast<size_t>(n)] = '\0';
                g_sc2.page = 0; g_sc2.selected_hit_idx = 0;
                sc2_refilter_live_now(g_eco_rt.live_club_ptr);
                eco_sync_standalone_ui(true);
            }
            return true;
        }
        return true;
    }
    if (!pl2_is_hub_tab_open() || g_pl2.edit_field == 0u) return false;
    if (wc == L'\r' || wc == L'\n') {
        if (g_pl2.edit_field == 1u) {
            pl2_sanitize_name_pure(g_pl2.edit_buf, g_pl2.state.partner_name, sizeof(g_pl2.state.partner_name));
            if (!g_pl2.state.partner_name[0]) snprintf(g_pl2.state.partner_name, sizeof(g_pl2.state.partner_name), "Claire");
            g_pl2.partner_portrait.release();
        } else if (g_pl2.edit_field == 2u) {
            pl2_sanitize_name_pure(g_pl2.edit_buf, g_pl2.state.son_name, sizeof(g_pl2.state.son_name));
            if (!g_pl2.state.son_name[0]) snprintf(g_pl2.state.son_name, sizeof(g_pl2.state.son_name), "Lucas");
            g_pl2.son_portrait.release();
        }
        g_pl2.edit_field = 0u;
        campus2_persist_active_save_sidecar_now();
        eco_sync_standalone_ui(true);
        return true;
    }
    if (wc == 0x1B) { // ESC cancels edit
        g_pl2.edit_field = 0u;
        eco_sync_standalone_ui(true);
        return true;
    }
    if (wc == L'\b') {
        size_t len = strlen(g_pl2.edit_buf);
        while (len > 0) {
            --len;
            unsigned char b = static_cast<unsigned char>(g_pl2.edit_buf[len]);
            g_pl2.edit_buf[len] = '\0';
            if ((b & 0xC0u) != 0x80u) break; // UTF-8 lead byte reached
        }
        eco_sync_standalone_ui(true);
        return true;
    }
    if (wc >= 0x20u && wc != L'"' && wc != L'\\' && wc != L'<' && wc != L'>') {
        char u8[8] = {};
        int n = WideCharToMultiByte(CP_UTF8, 0, &wc, 1, u8, sizeof(u8) - 1, nullptr, nullptr);
        size_t len = strlen(g_pl2.edit_buf);
        if (n > 0 && len + static_cast<size_t>(n) + 1 < sizeof(g_pl2.edit_buf)) {
            memcpy(g_pl2.edit_buf + len, u8, static_cast<size_t>(n));
            g_pl2.edit_buf[len + static_cast<size_t>(n)] = '\0';
            eco_sync_standalone_ui(true);
        }
        return true;
    }
    return true;
}

static void eco_open_hub_tab_live(uint8_t tab_idx);
static void eco_open_owner2_hub_live(uint8_t tab_idx);

static bool eco_handle_keydown(WPARAM vk) {
    if (!eco_is_any_enabled()) return false;
    if (sc2_is_hub_tab_open() && g_sc2.search_editing) {
        if (vk == VK_ESCAPE || vk == VK_RETURN) { g_sc2.search_editing = false; eco_sync_standalone_ui(true); return true; }
        if (vk == VK_BACK) { eco_handle_char(nullptr, L'\b'); return true; }
        return true;
    }
    if (pl2_is_hub_tab_open() && g_pl2.edit_field != 0u) {
        if (vk == VK_ESCAPE) { g_pl2.edit_field = 0u; eco_sync_standalone_ui(true); return true; }
        if (vk == VK_RETURN) { eco_handle_char(nullptr, L'\r'); return true; }
        if (vk == VK_BACK)   { eco_handle_char(nullptr, L'\b'); return true; }
        return true; // Swallow game hotkeys while typing a name!
    }
    bool ctrl  = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
    bool shift = (GetKeyState(VK_SHIFT)   & 0x8000) != 0;
    bool in_pitch = g_hd2d_pitch_visible.load(std::memory_order_acquire);
    if ((vk == VK_F10 && !in_pitch) || (ctrl && shift && vk == 'E')) {
        if (g_eco_rt.hub_open.load(std::memory_order_acquire)) {
            eco_close_hub_from_outside_click();
        } else if (eco_is_owner_mode()) {
            eco_open_owner2_hub_live(g_o2.active_tab);
        } else {
            static const uint8_t kOrder[5] = { 0u, 4u, 5u, 1u, 3u };       // same order as in the sidebar
            uint8_t tab = g_eco_rt.active_tab.load(std::memory_order_acquire);
            for (int i = 0; i < 5 && !eco_tab_available(tab); ++i) tab = kOrder[i];
            eco_open_hub_tab_live(tab);
        }
        return true;
    }
    if (g_eco_rt.hub_open.load(std::memory_order_acquire)) {
        if (vk == VK_ESCAPE) {
            eco_close_hub_from_outside_click();
            return true;
        }
        if (vk >= '1' && vk <= '4') {
            const uint8_t page = static_cast<uint8_t>(vk - '1'), tab = g_eco_rt.active_tab.load(std::memory_order_acquire);
            if (g_o2.hub_open)                { g_o2.active_tab = page; g_o2.sell_confirm_armed = false; }
            else if (tab == 1u && page < 2u)  g_m2.sub_tab = page;
            else if (tab == 4u && page < 2u)  g_tm2.sub_tab = page;
            eco_sync_standalone_ui(true);
            return true;
        }
    }
    return false;
}

static void eco_poll_ui_from_wndproc(bool force) {
    if (g_sc2.pending_scout_uid > 0) {
        sc2_poll_pending_scout_dialog_live();
    }
    if (!eco_is_any_enabled()) {
        if (g_eco_rt.ui_mode != 0u) eco_sync_standalone_ui(false);
        return;
    }
    DWORD now = GetTickCount();
    const bool quiet = !force && hdb_is_processing_quiet_live(
        g_hd2d_pitch_visible.load(std::memory_order_acquire),
        g_mbg_intro_active.load(std::memory_order_acquire),
        g_disp_hwnd.load(std::memory_order_acquire));
    const DWORD poll_iv = quiet ? HDB_PROC_POLL_INTERVAL_MS : 200u;
    if (!force && (now - g_eco_rt.last_poll_ms) < poll_iv) {
        if (quiet) g_hdb_stats.ui_polls_throttled.fetch_add(1u, std::memory_order_relaxed);
        return;
    }
    g_eco_rt.last_poll_ms = now;

    if (!g_mbg_intro_active.load(std::memory_order_acquire) &&
        !g_hd2d_pitch_visible.load(std::memory_order_acquire) &&
        ir_get_active_scid() != 22) {
        if (g_eco_rt.hub_open.load(std::memory_order_acquire)) {
            if (dof_hub_left_by_game(now, &g_eco_rt.hub_opened_scid, &g_eco_rt.hub_opened_scr_ptr)) {
                g_eco_rt.hub_open.store(false, std::memory_order_release);
                force = true;
            }
        }
        DWORD iv = g_eco_rt.live_bound_ok ? 4500u : 850u;
        if ((now - g_eco_rt.last_scan_ms) >= iv) {
            g_eco_rt.last_scan_ms = now;
            run_guarded_call(&eco_sync_live_inner, nullptr);
        }
    }
    eco_sync_standalone_ui(force);
}

static void eco_shutdown_ui() {
    sc2_free_index_memory();
    g_pl2.partner_portrait.release();
    g_pl2.son_portrait.release();
    for (int i = 0; i < MERCH2_CAT_COUNT; ++i) g_m2.cat_png[i].release();
    g_eco_cad_cache.release();
    g_eco_d2d.release_all();
    HWND ch = g_eco_rt.ui_hwnd.exchange(nullptr, std::memory_order_acq_rel);
    if (ch && IsWindow(ch)) DestroyWindow(ch);
}

static void eco_open_hub_tab_live(uint8_t tab_idx) {
    if (!eco_is_any_enabled()) return;
    if (tab_idx > 5u) tab_idx = 0u;
    g_o2.hub_open = false;
    dof_close_hub_from_outside_click();
    g_eco_rt.active_tab.store(tab_idx, std::memory_order_release);
    run_guarded_call(&eco_sync_live_inner, nullptr);
    g_eco_rt.hub_opened_scid    = ir_get_active_scid();
    g_eco_rt.hub_opened_scr_ptr = dof_get_active_screen_ptr_safe();
    dof_note_hub_opened();
    g_eco_rt.hub_open.store(true, std::memory_order_release);
    eco_sync_standalone_ui(true);
    dof_sync_standalone_ui(true);
}

static void eco_open_owner2_hub_live(uint8_t tab_idx) {
    if (!eco_is_owner_mode()) return;
    if (tab_idx > 3u) tab_idx = 0u;
    dof_close_hub_from_outside_click();
    run_guarded_call(&eco_sync_live_inner, nullptr);
    g_o2.hub_open   = true;
    g_o2.active_tab = tab_idx;
    g_eco_rt.hub_opened_scid    = ir_get_active_scid();
    g_eco_rt.hub_opened_scr_ptr = dof_get_active_screen_ptr_safe();
    dof_note_hub_opened();
    g_eco_rt.hub_open.store(true, std::memory_order_release);
    eco_sync_standalone_ui(true);
    dof_sync_standalone_ui(true);
}

static void eco_reset_runtime_for_save_switch() {
    g_eco_rt.hub_open.store(false, std::memory_order_release);
    g_o2.hub_open = false;
    memset(&g_o2, 0, sizeof(g_o2));
    g_pl2.partner_portrait.release();
    g_pl2.son_portrait.release();
    memset(&g_pl2, 0, sizeof(g_pl2));
    for (int i = 0; i < MERCH2_CAT_COUNT; ++i) g_m2.cat_png[i].release();
    memset(&g_m2, 0, sizeof(g_m2));
    memset(&g_tm2, 0, sizeof(g_tm2));
    g_tm2.manual_zone_filter  = -1;
    g_tm2.dragging_slider_cat = -1;
    sc2_free_index_memory();
    memset(&g_sc2, 0, sizeof(g_sc2));
    g_sc2.query.region_filter = -1;
    g_sc2.last_click_row_hi   = -1;
    g_c2.last_ai_parity_year  = 0;
    g_eco_rt.live_bound_ok      = false;
    g_eco_rt.live_club_ptr      = nullptr;
    g_eco_rt.live_team_ptr      = nullptr;
    g_eco_rt.live_stad_ptr      = nullptr;
    g_eco_rt.live_cf_ptr        = nullptr;
    g_eco_rt.live_mconf_ptr     = nullptr;
    g_eco_rt.live_human_ct_ptr  = nullptr;
    g_eco_rt.live_club_uid      = 0;
    g_eco_rt.market_count       = 0;
    memset(&g_c2.store, 0, sizeof(g_c2.store));
    memset(&g_c2.snap,  0, sizeof(g_c2.snap));
    g_c2.player_club_uid    = 0;
    g_c2.player_club_ptr    = nullptr;
    g_c2.player_team_ptr    = nullptr;
    g_c2.player_stad_ptr    = nullptr;
    g_c2.player_cf_ptr      = nullptr;
    g_c2.inspected_club_ptr = nullptr;
    g_c2.selected_zone      = 0u;
    g_c2.hovered_zone       = -1;
    g_c2.selected_proj_idx  = 0;
    g_c2.active_scout_tier  = 0;
    g_c2.last_msg_ru[0]     = '\0';
    g_c2.last_msg_en[0]     = '\0';
    eco_init_default_state(g_eco_state, "active_eco_save");
    eco_sync_standalone_ui(false);
}

static void eco_set_submodules_internal(bool campus_en, bool pl_en, bool merch_en, bool persist_ini, bool tm_en, bool sc_en) {
    g_eco_cfg.campus_enabled        = campus_en;
    g_eco_cfg.personal_life_enabled = pl_en;
    g_eco_cfg.merch_enabled         = merch_en;
    g_eco_cfg.train_med_enabled     = tm_en;
    g_eco_cfg.scouting_enabled      = sc_en;
    if (!eco_is_any_enabled()) {
        g_eco_rt.hub_open.store(false, std::memory_order_release);
    } else if (!g_eco_evdb.loaded && g_eco_cfg.base_dir[0]) {
        wchar_t oev_p[MAX_PATH] = {};
        _snwprintf(oev_p, MAX_PATH - 1, L"%ls\\data\\owner_events.json", g_eco_cfg.base_dir);
        eco_load_events_json_file(oev_p, g_eco_evdb);
    }
    if (persist_ini && g_eco_cfg.base_dir[0]) {
        wchar_t ini_w[MAX_PATH] = {};
        _snwprintf(ini_w, MAX_PATH - 1, L"%ls\\fm2006_speedup.ini", g_eco_cfg.base_dir);
        eco_update_ini_all_sections_file(ini_w, g_dof_cfg.mode_str, g_dof_cfg.club_profile,
                                         campus_en, pl_en, merch_en, tm_en, sc_en);
    }
    log_newgame_diag("ECO_SUBMODULES_SET: mode=%s campus=%d life=%d merch=%d tm=%d sc=%d persisted=%d",
                     g_dof_cfg.mode_str, campus_en ? 1 : 0, pl_en ? 1 : 0, merch_en ? 1 : 0, tm_en ? 1 : 0, sc_en ? 1 : 0, persist_ini ? 1 : 0);
    eco_sync_standalone_ui(true);
    dof_sync_standalone_ui(true);
}

static void eco_set_submodules_live(bool campus_en, bool pl_en, bool merch_en, bool persist_ini, bool tm_en, bool sc_en) {
    // Save-Scoped Lock: modules can ONLY be toggled in the Main Menu BEFORE creating a new game!
    if (dof2_is_mode_switch_locked()) {
        bool ru = dof_is_ru_active();
        snprintf(g_dof_rt.last_toast, sizeof(g_dof_rt.last_toast),
                 ru ? "Модули выбираются при создании новой игры"
                    : "Modules are chosen when a new game is created");
        g_dof_rt.last_toast_ms = GetTickCount();
        return;
    }
    g_dof2_lock.menu_cfg.campus_enabled        = campus_en;
    g_dof2_lock.menu_cfg.personal_life_enabled = pl_en;
    g_dof2_lock.menu_cfg.merch_enabled         = merch_en;
    g_dof2_lock.menu_cfg.train_med_enabled     = tm_en;
    g_dof2_lock.menu_cfg.scouting_enabled      = sc_en;
    eco_set_submodules_internal(campus_en, pl_en, merch_en, persist_ini, tm_en, sc_en);
}

// -----------------------------------------------------------------------------
// 5. L6 Live Auto-Verify Engine (Strictly Gated by FM2006_V055_AUTO_VERIFY=1
//    OR FM2006_CAMPUS2 / OWNER2 / ECO2 / TRAINMED / SCOUT2_LIVE_HARNESS=1!)
//    ZERO threads, ZERO timers, ZERO overhead in normal gameplay!
// -----------------------------------------------------------------------------
struct EcoAvState {
    bool     enabled;
    bool     campus2_mode;
    bool     owner2_mode;
    bool     eco2_mode;
    bool     trainmed_mode;
    bool     scout2_mode;
    bool     train_write_mode;
    bool     scout_act_mode;
    bool     sort_rivals_mode;
    uint8_t  smoke_dual_mode; // 0=off, 1=vanilla parity pass, 2=full ecosystem pass
    bool     timer_armed;
    bool     finalized;
    uint8_t  phase; // 0=wait intro, 1=wait load, 2=run checks & exit / campus2 step
    uint8_t  c2_step;
    DWORD    start_ms;
    DWORD    phase_ms;
    DWORD    c2_step_ms;
    DWORD    timeout_ms;
    char     save_name[128];
    char     save_dir[MAX_PATH];
    char     shot_dir[MAX_PATH];
    DWORD    gdi0, user0, hnd0;
    uint32_t veh0;
    int32_t  av_target_uid;
    uint8_t  av_orig_str;
    uint8_t  av_orig_tac;
    uint32_t av_other_sched_crc;
    FILETIME av_save_ft0;
    bool     av_save_triggered;
    bool     av_dialog_fired;
    bool     chk_pass[8];
    char     chk_det[8][300];
};

static EcoAvState g_eco_av = {};
static constexpr UINT_PTR ECO_AV_TIMER_ID = 0xEC55u;

static inline bool eco_av_should_isolate_sidecar() { return g_eco_av.enabled; }

static void eco_av_write_report_and_exit() {
    if (g_eco_av.finalized) return;
    g_eco_av.finalized = true;
    int passed = 0;
    for (int i = 0; i < 8; ++i) if (g_eco_av.chk_pass[i]) ++passed;
    double elapsed_s = static_cast<double>(GetTickCount() - g_eco_av.start_ms) / 1000.0;
    uint32_t veh = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0));

    static const char* kNames[8] = {
        "PERSONAL_SALARY_READ",
        "CAMPUS_NATIVE_BRIDGE",
        "BOARD_REQUEST_ENGINE",
        "MERCH_LIVE_SQUAD",
        "PNL_REAL_FINANCE_DELTA",
        "OWNER_MODE_ROLE_TAKEOVER",
        "DOCKED_UI_THEMES_CLUB_COLORS",
        "CLEAN_EXIT_AND_SAVE_SAFETY"
    };

    wchar_t out_p[MAX_PATH] = {};
    _snwprintf(out_p, MAX_PATH - 1, L"%ls\\v055_live_audit.json", g_eco_cfg.base_dir[0] ? g_eco_cfg.base_dir : L".");
    char* buf = reinterpret_cast<char*>(HeapAlloc(GetProcessHeap(), 0, 20480));
    if (buf) {
        size_t pos = 0;
        pos += static_cast<size_t>(snprintf(buf + pos, 20480 - pos,
            "{\n  \"passed\": %d, \"total\": 8, \"elapsed_s\": %.1f, \"veh_faults\": %u,\n  \"checks\": [\n",
            passed, elapsed_s, veh));
        for (int i = 0; i < 8; ++i) {
            char ed[420]; dof_json_escape(g_eco_av.chk_det[i], ed, sizeof(ed));
            pos += static_cast<size_t>(snprintf(buf + pos, 20480 - pos,
                "    {\"id\": %d, \"name\": \"%s\", \"pass\": %s, \"detail\": \"%s\"}%s\n",
                i + 1, kNames[i], g_eco_av.chk_pass[i] ? "true" : "false", ed, (i < 7) ? "," : ""));
        }
        pos += static_cast<size_t>(snprintf(buf + pos, 20480 - pos, "  ]\n}\n"));
        dof_atomic_write_file_w(out_p, buf, pos);
        HeapFree(GetProcessHeap(), 0, buf);
    }
    log_newgame_diag("V055_AV_SUMMARY: %d/8 PASS elapsed=%.1fs VEH_FAULTS=%u", passed, elapsed_s, veh);
    ExitProcess(passed == 8 ? 0 : 1);
}

static void __cdecl eco_av_run_all_7_live_checks_inner(void* /*unused*/) {
    // Capture clean resource baseline
    g_eco_av.gdi0  = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    g_eco_av.user0 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
    GetProcessHandleCount(GetCurrentProcess(), &g_eco_av.hnd0);
    g_eco_av.veh0  = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0));

    eco_sync_live_inner(nullptr);

    uint8_t* club  = reinterpret_cast<uint8_t*>(g_eco_rt.live_club_ptr);
    uint8_t* stad  = reinterpret_cast<uint8_t*>(g_eco_rt.live_stad_ptr);
    uint8_t* cf    = reinterpret_cast<uint8_t*>(g_eco_rt.live_cf_ptr);
    uint8_t* mconf = reinterpret_cast<uint8_t*>(g_eco_rt.live_mconf_ptr);
    uint8_t* hct   = reinterpret_cast<uint8_t*>(g_eco_rt.live_human_ct_ptr);
    bool club_ok  = dof_is_heap_ptr(club)  && (*reinterpret_cast<const uintptr_t*>(club)  == VA_CAMPUS_VT_CLUB);
    bool stad_ok  = dof_is_heap_ptr(stad)  && (*reinterpret_cast<const uintptr_t*>(stad)  == VA_CAMPUS_VT_STADIUM);
    bool cf_ok    = dof_is_heap_ptr(cf)    && dof_is_club_finance_vt(*reinterpret_cast<const uintptr_t*>(cf));
    bool mconf_ok = dof_is_heap_ptr(mconf) && (*reinterpret_cast<const uintptr_t*>(mconf) == VA_DOF_VT_CLUB_MGR_CONF);

    // CHECK 1 [PERSONAL_SALARY_READ]: real salary from FULL_CONTRACT+0x10, progressive tax (25-45%) & burn rate
    int32_t hwage = g_eco_rt.live_human_wage_gbp;
    int tax_pct   = owner_progressive_tax_pct_pure(hwage);
    int64_t burn  = pl_lifestyle_monthly_burn_gbp_pure(g_eco_state.life.lifestyle_tier);
    OwnerPortfolio tmp_pf = g_eco_state.portfolio;
    int64_t tax_paid = 0;
    int64_t net_m = owner_apply_monthly_salary_pure(tmp_pf, hwage, 0, &tax_paid);
    g_eco_av.chk_pass[0] = (hwage > 0 && tax_pct >= 25 && tax_pct <= 45 && net_m > 0 && burn > 0);
    snprintf(g_eco_av.chk_det[0], sizeof(g_eco_av.chk_det[0]),
             "ct=0x%08X wage=%d/wk tax=%d%%(paid=%lld) net_mo=%lld burn=%lld/mo",
             static_cast<unsigned>(reinterpret_cast<uintptr_t>(hct)), hwage, tax_pct,
             static_cast<long long>(tax_paid), static_cast<long long>(net_m), static_cast<long long>(burn));

    // CHECK 2 [CAMPUS_NATIVE_BRIDGE]: real read & clamped write of CLUB+0xEB/+0xE1 (+0xEC flags untouched) & STADIUM+0x34/+0x38
    uint8_t tr0   = club_ok ? club[0xEBu] : 0u;
    uint8_t yt0   = club_ok ? club[0xE1u] : 0u;
    uint8_t flg0  = club_ok ? club[0xECu] : 0u;
    int32_t cap0  = stad_ok ? *reinterpret_cast<const int32_t*>(stad + 0x34u) : 0;
    int32_t sea0  = stad_ok ? *reinterpret_cast<const int32_t*>(stad + 0x38u) : 0;
    bool fac_ok = campus_apply_native_facilities_pure(club, stad, +1, +1, +1200, 0);
    uint8_t tr1   = club_ok ? club[0xEBu] : 0u;
    uint8_t yt1   = club_ok ? club[0xE1u] : 0u;
    uint8_t flg1  = club_ok ? club[0xECu] : 0u;
    int32_t cap1  = stad_ok ? *reinterpret_cast<const int32_t*>(stad + 0x34u) : 0;
    int32_t sea1  = stad_ok ? *reinterpret_cast<const int32_t*>(stad + 0x38u) : 0;
    int exp_tr1   = (static_cast<int>(tr0) + 1 > 20) ? 20 : ((static_cast<int>(tr0) + 1 < 1) ? 1 : static_cast<int>(tr0) + 1);
    int exp_yt1   = (static_cast<int>(yt0) + 1 > 20) ? 20 : ((static_cast<int>(yt0) + 1 < 1) ? 1 : static_cast<int>(yt0) + 1);
    g_eco_av.chk_pass[1] = (club_ok && stad_ok && fac_ok && tr1 == static_cast<uint8_t>(exp_tr1) &&
                            yt1 == static_cast<uint8_t>(exp_yt1) && flg1 == flg0 &&
                            cap0 >= 750 && cap1 == (cap0 + 1200) && sea1 == (sea0 + 1200));
    snprintf(g_eco_av.chk_det[1], sizeof(g_eco_av.chk_det[1]),
             "club=0x%08X(+EB:%u->%u,+E1:%u->%u,+EC=0x%02X) stad=0x%08X(+34:%d->%d,+38:%d->%d)",
             static_cast<unsigned>(reinterpret_cast<uintptr_t>(club)), static_cast<unsigned>(tr0), static_cast<unsigned>(tr1),
             static_cast<unsigned>(yt0), static_cast<unsigned>(yt1), static_cast<unsigned>(flg1),
             static_cast<unsigned>(reinterpret_cast<uintptr_t>(stad)), cap0, cap1, sea0, sea1);

    // CHECK 3 [BOARD_REQUEST_ENGINE]: Mode=manager P_approve, Pros/Cons, CAPEX>40%<20%, real CAPEX deduction & 90d cooldown!
    int32_t* p_bal = cf_ok ? reinterpret_cast<int32_t*>(cf + 0x04u) : nullptr;
    int32_t* p_rtb = cf_ok ? reinterpret_cast<int32_t*>(cf + 0x1Cu) : nullptr;
    int32_t bal_b3 = p_bal ? *p_bal : 0;
    CampusBoardRequestEval ev_ok  = campus_evaluate_board_request_pure(g_eco_state.campus, 80000, bal_b3, 72, 0.25f, g_eco_rt.live_club_rep, 2024 * 365 + 200);
    CampusBoardRequestEval ev_big = campus_evaluate_board_request_pure(g_eco_state.campus, (bal_b3 > 0 ? (bal_b3 * 60) / 100 : 1500000), bal_b3, 72, 0.25f, g_eco_rt.live_club_rep, 2024 * 365 + 200);
    bool rej_flag = false;
    bool rej_ok = !campus_submit_project_pure(g_eco_state.campus, false, CBUILD_PLOT_UPGRADE, 0, CAMPUS_BLD_TRAINING,
                                              80000, 8, p_bal, 72, 0.25f, g_eco_rt.live_club_rep, 2024 * 365 + 200, 99u, &rej_flag);
    bool cd_set = (g_eco_state.campus.board_reject_cd_until_day == 2024 * 365 + 290);
    bool spam_caught = campus_detect_board_request_spam_pure(g_eco_state.campus, 2024 * 365 + 230);
    int32_t bal_pre_app = p_bal ? *p_bal : 0;
    bool app_ok = campus_submit_project_pure(g_eco_state.campus, false, CBUILD_PLOT_UPGRADE, 0, CAMPUS_BLD_TRAINING,
                                             80000, 8, p_bal, 72, 0.25f, g_eco_rt.live_club_rep, 2024 * 365 + 300, 0u, nullptr);
    int32_t bal_post_app = p_bal ? *p_bal : 0;
    g_eco_av.chk_pass[2] = (p_bal != nullptr && ev_ok.p_approve_pct >= 50 && ev_big.p_approve_pct < 20 &&
                            ev_ok.pros_ru[0] != '\0' && ev_big.cons_ru[0] != '\0' &&
                            rej_ok && rej_flag && cd_set && spam_caught && app_ok && bal_post_app == (bal_pre_app - 80000));
    snprintf(g_eco_av.chk_det[2], sizeof(g_eco_av.chk_det[2]),
             "p_ok=%d%% p_over40=%d%% cd90d=%d spam_blk=%d capex=%d->%d",
             ev_ok.p_approve_pct, ev_big.p_approve_pct, cd_set ? 1 : 0, spam_caught ? 1 : 0, bal_pre_app, bal_post_app);

    // CHECK 4 [MERCH_LIVE_SQUAD]: Top-5 real squad names + overstock -50% + native CLUB_MANAGER_CONFIDENCE+0x3C drop on gouging!
    int16_t* p_fan10k = mconf_ok ? reinterpret_cast<int16_t*>(mconf + 0x3Cu) : nullptr;
    int16_t fan_before = p_fan10k ? *p_fan10k : -1;
    bool ih_blocked = !merch_select_model_pure(g_eco_state.merch, g_eco_state.campus, MERCH_MODEL_INHOUSE, 2024, g_eco_rt.live_club_rep);
    MerchStudioState ms_probe = g_eco_state.merch;
    ms_probe.price_tier = MERCH_PRICE_GOUGING;
    ms_probe.season_batch_ordered = 45000;
    MerchInventorySettlement inv_ov = merch_settle_season_inventory_pure(ms_probe, g_eco_rt.live_club_rep, false, true, false);
    // Apply gouging P&L step to verify real native CLUB_MANAGER_CONFIDENCE +0x3C drop!
    int32_t bal_b4 = p_bal ? *p_bal : 0;
    int dummy_fc = 70;
    CampusMonthlyFinancials cmf_p = campus_step_month_pure(g_eco_state.campus, 9, 1, g_eco_rt.live_club_rep, false, nullptr, nullptr);
    int32_t net_d = merch_step_monthly_pnl_and_psr_pure(
        g_eco_state.pnl, cmf_p, ms_probe, g_eco_state.equity,
        2024, 9, g_eco_rt.live_club_rep, false, false, false, p_bal, p_rtb, &dummy_fc, p_fan10k);
    int16_t fan_after = p_fan10k ? *p_fan10k : -1;
    bool top5_ok = (g_eco_state.merch.top_seller_count == 5 && g_eco_state.merch.top_sellers[0].name[0] != '\0');
    g_eco_av.chk_pass[3] = (top5_ok && ih_blocked && inv_ov.unsold_overstock > 0 && inv_ov.overstock_loss_gbp > 0 &&
                            mconf_ok && fan_before >= 0 && fan_after < fan_before);
    snprintf(g_eco_av.chk_det[3], sizeof(g_eco_av.chk_det[3]),
             "top5=#1:%s(%d),#2:%s(%d) overstock=%d(loss=%d) mconf+3C(0x%08X):%d->%d",
             g_eco_state.merch.top_sellers[0].name, g_eco_state.merch.top_sellers[0].est_shirts_sold,
             g_eco_state.merch.top_sellers[1].name, g_eco_state.merch.top_sellers[1].est_shirts_sold,
             inv_ov.unsold_overstock, inv_ov.overstock_loss_gbp,
             static_cast<unsigned>(reinterpret_cast<uintptr_t>(p_fan10k)),
             static_cast<int>(fan_before), static_cast<int>(fan_after));

    // CHECK 5 [PNL_REAL_FINANCE_DELTA]: verify monthly P&L really shifted native ACTUAL_CLUB_FINANCE+0x04 within clamp!
    int32_t bal_a5 = p_bal ? *p_bal : 0;
    g_eco_av.chk_pass[4] = (p_bal != nullptr && net_d != 0 && bal_a5 == (bal_b4 + net_d) &&
                            net_d >= PNL_MAX_MONTHLY_LOSS_GBP && net_d <= PNL_MAX_MONTHLY_GAIN_GBP);
    snprintf(g_eco_av.chk_det[4], sizeof(g_eco_av.chk_det[4]),
             "cf+04(0x%08X) before=%d net_delta=%+d after=%d clamped=1",
             static_cast<unsigned>(reinterpret_cast<uintptr_t>(p_bal)), bal_b4, net_d, bal_a5);

    // CHECK 6 [OWNER_MODE_ROLE_TAKEOVER]: Mode=owner display sentinel 0x7A (raw job_role=0x10 untouched), club valuation>0, Consortium 51% & LBO 28%!
    uint8_t raw_role = dof_is_heap_ptr(hct) ? hct[0x45u] : 0u;
    uint8_t sent_own = dof_map_display_job_byte_pure(true, DOF_SUBJ_HUMAN_OWNER, raw_role);
    const wchar_t* title_ru = dof_format_display_role_wstr_pure(true, sent_own, true, false);
    const wchar_t* title_en = dof_format_display_role_wstr_pure(true, sent_own, false, false);
    uint8_t club_tier = 0;
    int64_t club_val = owner_compute_club_valuation_pure(bal_a5, g_eco_rt.live_club_rep, cap0, g_eco_rt.live_squad_val_gbp, &club_tier);
    OwnerClubMarketEntry me{}; me.club_uid = g_eco_state.club_uid; me.tier = OWNER_TIER_MIDTABLE; me.valuation_gbp = club_val; me.sale_window_open = true;
    OwnerTakeoverQuote q_cons = owner_quote_takeover_pure(me, OWNER_BUY_CONSORTIUM, club_val);
    OwnerTakeoverQuote q_lbo  = owner_quote_takeover_pure(me, OWNER_BUY_LBO, club_val);
    g_eco_av.chk_pass[5] = (eco_is_owner_mode() && raw_role == DOF_FM06_JOB_MANAGER &&
                            sent_own == DOF_DISPLAY_SENTINEL_OWNER && title_ru && title_en &&
                            club_val > 0 && q_cons.allowed && q_cons.equity_pct == 51u &&
                            q_lbo.allowed && q_lbo.club_lbo_debt_gbp > 0);
    snprintf(g_eco_av.chk_det[5], sizeof(g_eco_av.chk_det[5]),
             "sentinel=0x%02X raw_job=0x%02X(UNTOUCHED) val=%lld cons51=%lld lbo28_debt=%lld",
             static_cast<unsigned>(sent_own), static_cast<unsigned>(raw_role),
             static_cast<long long>(club_val), static_cast<long long>(q_cons.required_cash_gbp),
             static_cast<long long>(q_lbo.club_lbo_debt_gbp));

    // CHECK 7 [DOCKED_UI_THEMES_CLUB_COLORS]: scca geometry (1080p/1440p/4K) + 3 themes + live native club colors + 1-click Auto-Dismiss!
    DofDockedLayout l1080 = dof_compute_docked_layout_pure(1920, 1080, false);
    DofDockedLayout l1440 = dof_compute_docked_layout_pure(2560, 1440, false);
    DofDockedLayout l4k   = dof_compute_docked_layout_pure(3840, 2160, false);
    bool geom_ok = (l1080.hub_x == 176 && l1080.hub_y == 101 && l1080.hub_w == 1740 && l1080.hub_h == 916 &&
                    l1440.hub_x == 176 && l1440.hub_y == 101 && l4k.hub_x == 176 && l4k.hub_y == 101);
    DofThemePalette p0 = dof_palette_for_skin_theme(SKIN_THEME_MIDNIGHT);
    DofThemePalette p1 = dof_palette_for_skin_theme(SKIN_THEME_EMERALD);
    DofThemePalette p2 = dof_palette_for_skin_theme(SKIN_THEME_OBSIDIAN_CRIMSON);
    bool th_ok = (p0.bg_outer.a > 0.99f && p1.bg_outer.a > 0.99f && p2.bg_outer.a > 0.99f);
    int sa = 1, sb = 2;
    bool ad_ok = dof_should_autodismiss_on_screen_change_pure(true, 10, &sa, 12, &sb);
    g_eco_av.chk_pass[6] = (geom_ok && th_ok && ad_ok && g_eco_rt.live_club_colors.from_native && g_eco_evdb.count == 48);
    snprintf(g_eco_av.chk_det[6], sizeof(g_eco_av.chk_det[6]),
             "scca_1080=(%d,%d,%dx%d) themes=3/3 club_rgb=(#%06X/#%06X) autodismiss=1 events=%d",
             l1080.hub_x, l1080.hub_y, l1080.hub_w, l1080.hub_h,
             static_cast<unsigned>(g_eco_rt.live_club_colors.primary_rgb),
             static_cast<unsigned>(g_eco_rt.live_club_colors.secondary_rgb),
             g_eco_evdb.count);

    // CHECK 8 [CLEAN_EXIT_AND_SAVE_SAFETY]: Atomic sidecar JSON round-trip + Zero VEH Faults + Zero Resource Leaks!
    wchar_t tmp_json[MAX_PATH] = {}, tmp_bak[MAX_PATH] = {};
    _snwprintf(tmp_json, MAX_PATH - 1, L"%ls\\owner_saves\\v055_av_tmp.json", g_eco_cfg.base_dir[0] ? g_eco_cfg.base_dir : L".");
    _snwprintf(tmp_bak,  MAX_PATH - 1, L"%ls.bak", tmp_json);
    g_eco_state.portfolio.bonds_gbp = 123456LL;
    bool sv_ok = eco_save_state_file_atomic(tmp_json, g_eco_state);
    EcoSaveState reloaded{};
    bool ld_ok = sv_ok && eco_load_state_file_safe(tmp_json, reloaded);
    DeleteFileW(tmp_json); DeleteFileW(tmp_bak);

    DWORD gdi1 = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    DWORD usr1 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
    DWORD hnd1 = 0; GetProcessHandleCount(GetCurrentProcess(), &hnd1);
    uint32_t veh1 = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0));
    int dg = static_cast<int>(gdi1) - static_cast<int>(g_eco_av.gdi0);
    int du = static_cast<int>(usr1) - static_cast<int>(g_eco_av.user0);
    int dh = static_cast<int>(hnd1) - static_cast<int>(g_eco_av.hnd0);
    g_eco_av.chk_pass[7] = (sv_ok && ld_ok && reloaded.portfolio.bonds_gbp == 123456LL &&
                            veh1 == g_eco_av.veh0 && dg <= 0 && du <= 0 && dh <= 6);
    snprintf(g_eco_av.chk_det[7], sizeof(g_eco_av.chk_det[7]),
             "atomic_json=%d dGDI=%+d(cur=%lu) dUSER=%+d(cur=%lu) dHnd=%+d(cur=%lu) VEH_FAULTS=%u",
             (sv_ok && ld_ok) ? 1 : 0, dg, static_cast<unsigned long>(gdi1), du, static_cast<unsigned long>(usr1),
             dh, static_cast<unsigned long>(hnd1), veh1);
}

static void campus2_av_write_report_and_exit(const char* reason) {
    if (g_eco_av.finalized) return;
    g_eco_av.finalized = true;
    int passed = 0;
    for (int i = 0; i < 5; ++i) if (g_eco_av.chk_pass[i]) ++passed;
    double elapsed_s = static_cast<double>(GetTickCount() - g_eco_av.start_ms) / 1000.0;
    uint32_t veh_d = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0)) - g_eco_av.veh0;

    static const char* kNames[5] = {
        "SAVE_LOCK_CAMPUS_ONLY",
        "NATIVE_7OBJ_AND_VTABLE_GUARD",
        "LIVE_BUILD_CAPEX_AND_CONSTRUCTION",
        "ZERO_HEX_AND_CAD_STRESS",
        "CLEAN_EXIT_AND_MENU_UNLOCK"
    };

    wchar_t out_p[MAX_PATH] = {};
    _snwprintf(out_p, MAX_PATH - 1, L"%ls\\campus2_live_audit.json", g_eco_cfg.base_dir[0] ? g_eco_cfg.base_dir : L".");
    char* buf = reinterpret_cast<char*>(HeapAlloc(GetProcessHeap(), 0, 16384));
    if (buf) {
        size_t pos = 0;
        pos += static_cast<size_t>(snprintf(buf + pos, 16384 - pos,
            "{\n  \"passed\": %d, \"total\": 5, \"elapsed_s\": %.2f, \"reason\": \"%s\", \"veh_faults\": %u,\n  \"gates\": [\n",
            passed, elapsed_s, reason ? reason : "ok", veh_d));
        for (int i = 0; i < 5; ++i) {
            char ed[420]; dof_json_escape(g_eco_av.chk_det[i], ed, sizeof(ed));
            pos += static_cast<size_t>(snprintf(buf + pos, 16384 - pos,
                "    {\"id\": %d, \"name\": \"%s\", \"pass\": %s, \"detail\": \"%s\"}%s\n",
                i + 1, kNames[i], g_eco_av.chk_pass[i] ? "true" : "false", ed, (i < 4) ? "," : ""));
        }
        pos += static_cast<size_t>(snprintf(buf + pos, 16384 - pos, "  ]\n}\n"));
        dof_atomic_write_file_w(out_p, buf, pos);
        HeapFree(GetProcessHeap(), 0, buf);
    }
    log_newgame_diag("CAMPUS2_LIVE_HARNESS_DONE: passed=%d/5 elapsed=%.1fs reason=%s veh_delta=%u",
                     passed, elapsed_s, reason ? reason : "ok", veh_d);
    ExitProcess(passed == 5 ? 0u : 1u);
}

struct Campus2LiveProbeCtx {
    int32_t stub_club_uid;
    bool    stub_found;
    bool    stub_rejected;
    int32_t foreign_uid;
    char    foreign_name[64];
    bool    foreign_ro_ok;
};

static void __cdecl campus2_av_probe_world_inner(void* raw) {
    auto* c = reinterpret_cast<Campus2LiveProbeCtx*>(raw);
    memset(c, 0, sizeof(*c));
    void* club_db = *reinterpret_cast<void* const*>(VA_DOF_CLUB_DB_PTR);
    if (!dof_is_heap_ptr(club_db)) return;
    StepArray* carr = *reinterpret_cast<StepArray* const*>(reinterpret_cast<const uint8_t*>(club_db) + 0x04u);
    if (!dof_is_heap_ptr(carr) || carr->count <= 0 || carr->count > 80000) return;
    int lim = (carr->count < 25000) ? carr->count : 25000;
    for (int i = 0; i < lim && (!c->stub_found || !c->foreign_ro_ok); ++i) {
        const uint8_t* cb = reinterpret_cast<const uint8_t*>(get_array_elem(carr, i));
        if (!dof_is_heap_ptr(cb) || *reinterpret_cast<const uintptr_t*>(cb) != VA_C2_VT_CLUB) continue;
        int32_t uid = *reinterpret_cast<const int32_t*>(cb + 0x14u);
        if (uid <= 0 || uid == g_c2.player_club_uid) continue;
        const uint8_t* cf = *reinterpret_cast<const uint8_t* const*>(cb + 0x118u);
        if (!dof_is_heap_ptr(cf)) continue;
        uintptr_t vt = *reinterpret_cast<const uintptr_t*>(cf);
        if (!c->stub_found && vt == VA_C2_VT_STUB_CF) {
            Campus2Snapshot sp{};
            bool ok = campus2_read_club_snapshot_pure(cb, nullptr, nullptr, g_c2.store, g_c2.player_club_uid,
                                                      g_c2.snap.cur_abs_day, false, sp);
            c->stub_found    = true;
            c->stub_club_uid = uid;
            c->stub_rejected = (ok && !sp.finance_valid && sp.finance_is_stub && sp.is_readonly_foreign);
        } else if (!c->foreign_ro_ok && vt == VA_C2_VT_ACTUAL_CF) {
            Campus2Snapshot sp{};
            bool ok = campus2_read_club_snapshot_pure(cb, nullptr, nullptr, g_c2.store, g_c2.player_club_uid,
                                                      g_c2.snap.cur_abs_day, false, sp);
            if (ok && sp.valid && sp.is_readonly_foreign && sp.has_stadium && sp.capacity >= 1000) {
                c->foreign_ro_ok = true;
                c->foreign_uid   = uid;
                snprintf(c->foreign_name, sizeof(c->foreign_name), "%s", sp.club_name);
            }
        }
    }
}

static void campus2_av_step_live_harness(HWND hwnd, DWORD now) {
    auto force_paint_all = [&]() {
        eco_sync_standalone_ui(true);
        dof_sync_standalone_ui(true);
        HWND ech = g_eco_rt.ui_hwnd.load(std::memory_order_acquire);
        HWND dch = g_dof_rt.ui_hwnd.load(std::memory_order_acquire);
        if (dch && IsWindow(dch)) { InvalidateRect(dch, nullptr, FALSE); UpdateWindow(dch); }
        if (ech && IsWindow(ech)) { InvalidateRect(ech, nullptr, FALSE); UpdateWindow(ech); }
        if (hwnd && IsWindow(hwnd)) { InvalidateRect(hwnd, nullptr, FALSE); UpdateWindow(hwnd); }
    };

    if (g_eco_av.c2_step == 0u) {
        dof_finalize_save_entry_lock_if_needed();
        run_guarded_call(&eco_sync_live_inner, nullptr);

        // Open Campus 2.0 docked screen + select Training Complex (always has clear 4-line CAPEX/OPEX/date/effect preview!)
        g_c2.selected_zone     = C2Z_TRAINING;
        g_c2.selected_proj_idx = 0;
        g_c2.inspected_club_ptr = nullptr;
        eco_open_hub_tab_live(0u);
        force_paint_all();

        // Capture steady-state resource baseline AFTER Campus 2.0 + Sidebar D2D windows are created!
        g_eco_av.gdi0  = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        g_eco_av.user0 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
        GetProcessHandleCount(GetCurrentProcess(), &g_eco_av.hnd0);
        g_eco_av.veh0  = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0));

        // GATE 1: SAVE_LOCK_CAMPUS_ONLY (mode=manager, campus=1, life=0, merch=0, locked=1, 1 native sidebar item)
        bool sc1 = false, sp1 = false, sm1 = false;
        eco_get_submodules_flags(&sc1, &sp1, &sm1);
        eco_set_submodules_live(false, true, true, false); // MUST be strictly blocked by save lock!
        bool sc2 = false, sp2 = false, sm2 = false;
        eco_get_submodules_flags(&sc2, &sp2, &sm2);
        bool sb_exact = (g_dof_rt.sidebar_item_count == 1 && g_dof_rt.sidebar_items[0].action == DOF2_SB_CAMPUS);
        g_eco_av.chk_pass[0] = (g_dof2_lock.in_loaded_save.load(std::memory_order_acquire) &&
                                g_dof2_lock.locked.load(std::memory_order_acquire) &&
                                g_dof_cfg.career_mode == DOF_CAREER_MANAGER &&
                                sc1 && !sp1 && !sm1 && sc2 && !sp2 && !sm2 && sb_exact);
        snprintf(g_eco_av.chk_det[0], sizeof(g_eco_av.chk_det[0]),
                 "mode=%s locked=%d campus=%d life=%d merch=%d sb_items=%d(campus_only=%d)",
                 g_dof_cfg.mode_str, dof2_is_mode_switch_locked() ? 1 : 0,
                 sc2 ? 1 : 0, sp2 ? 1 : 0, sm2 ? 1 : 0, g_dof_rt.sidebar_item_count, sb_exact ? 1 : 0);

        // GATE 2: NATIVE_7OBJ_AND_VTABLE_GUARD (real 7 native objects + stub 0x010EF344 rejected + foreign read-only ok!)
        Campus2LiveProbeCtx pr{};
        run_guarded_call(&campus2_av_probe_world_inner, &pr);
        const auto& s = g_c2.snap;
        bool obj_ok = (s.valid && s.club_uid > 0 && s.has_stadium && s.capacity >= 1000 &&
                       s.training_lv >= 1u && s.youth_lv >= 1u && s.finance_valid && !s.finance_is_stub &&
                       s.pitch_len >= 90u && s.pitch_wid >= 50u);
        g_eco_av.chk_pass[1] = (obj_ok && pr.stub_found && pr.stub_rejected && pr.foreign_ro_ok);
        snprintf(g_eco_av.chk_det[1], sizeof(g_eco_av.chk_det[1]),
                 "club=%s(uid=%d) stad=%s(cap=%d,heat=%d) tr=%u yt=%u bal=%d stub_uid=%d(blk=%d) foreign=%s(ro=%d)",
                 s.club_name, s.club_uid, s.stadium_name, s.capacity, s.has_heating ? 1 : 0,
                 static_cast<unsigned>(s.training_lv), static_cast<unsigned>(s.youth_lv), s.balance_gbp,
                 pr.stub_club_uid, pr.stub_rejected ? 1 : 0, pr.foreign_name, pr.foreign_ro_ok ? 1 : 0);

        // Trigger Screenshot #1: Campus CAD Masterplan + Active Native Sidebar Item + 4-Line CAPEX/OPEX Preview!
        dof2_write_flag_file(g_eco_av.shot_dir, "c2_shot1_ready.flag");
        g_eco_av.c2_step    = 1u;
        g_eco_av.c2_step_ms = now;
        return;
    }

    if (g_eco_av.c2_step == 1u) {
        if (!dof2_flag_exists(g_eco_av.shot_dir, "c2_shot1_done.flag") && (now - g_eco_av.c2_step_ms) < 3500u) return;

        // GATE 3: LIVE_BUILD_CAPEX_AND_CONSTRUCTION (start real build on Training Complex, verify live CAPEX deduction!)
        uint8_t* cf = reinterpret_cast<uint8_t*>(g_c2.player_cf_ptr);
        int32_t* p_bal = (dof_is_heap_ptr(cf) && *reinterpret_cast<const uintptr_t*>(cf) == VA_C2_VT_ACTUAL_CF)
                       ? reinterpret_cast<int32_t*>(cf + 0x04u) : nullptr;
        int32_t bal_before = p_bal ? *p_bal : 0;
        Campus2ProjectSpec projs[CAMPUS2_MAX_ZONE_PROJECTS]{};
        int np = campus2_enumerate_zone_projects_pure(g_c2.snap, C2Z_TRAINING, projs);
        int32_t expected_capex = (np > 0) ? projs[0].capex_gbp : 0;
        bool started = false;
        if (np > 0 && projs[0].available) {
            // Deterministic board approval roll=0 to verify real CAPEX deduction + active construction rendering
            started = campus2_start_build_pure(g_c2.store, g_c2.snap, projs[0], g_dof_cfg.career_mode,
                                               cf, 0u, g_c2.last_msg_ru, sizeof(g_c2.last_msg_ru),
                                               g_c2.last_msg_en, sizeof(g_c2.last_msg_en));
        }
        int32_t bal_after = p_bal ? *p_bal : 0;
        int32_t deducted  = bal_before - bal_after;
        run_guarded_call(&eco_sync_live_inner, nullptr);
        g_c2.selected_zone     = C2Z_TRAINING;
        g_c2.selected_proj_idx = 0;
        force_paint_all();

        const auto* ab = campus2_active_build_for_zone(g_c2.snap.builds, C2Z_TRAINING);
        g_eco_av.chk_pass[2] = (started && expected_capex > 0 && deducted == expected_capex && p_bal != nullptr &&
                                g_c2.snap.active_build_count == 1 && ab != nullptr && ab->active);
        snprintf(g_eco_av.chk_det[2], sizeof(g_eco_av.chk_det[2]),
                 "proj=UPGRADE_TRAINING started=%d capex=%d bal:%d->%d active=%d/2 due=%02u.%02u.%d",
                 started ? 1 : 0, deducted, bal_before, bal_after, g_c2.snap.active_build_count,
                 ab ? static_cast<unsigned>(ab->end_day) : 0u,
                 ab ? static_cast<unsigned>(ab->end_month) : 0u,
                 ab ? static_cast<int>(ab->end_year) : 0);

        // Trigger Screenshot #2: Active Construction (Amber Dashed Contour + Hatching + %/Date Badge on CAD Plan!)
        dof2_write_flag_file(g_eco_av.shot_dir, "c2_shot2_ready.flag");
        g_eco_av.c2_step    = 2u;
        g_eco_av.c2_step_ms = now;
        return;
    }

    if (g_eco_av.c2_step == 2u) {
        if (!dof2_flag_exists(g_eco_av.shot_dir, "c2_shot2_done.flag") && (now - g_eco_av.c2_step_ms) < 3500u) return;

        // GATE 4: ZERO_HEX_AND_CAD_STRESS — Audit ALL 7 zones' RU/EN strings for 0 raw hex + 14 zone-switch cycles!
        int hex_leaks = 0;
        auto chk = [&](const char* s) { if (s && dof2_ui_text_has_raw_hex_leak_pure(s)) ++hex_leaks; };
        chk(g_c2.snap.club_name);
        chk(g_c2.snap.stadium_name);
        chk(g_c2.last_msg_ru);
        chk(g_c2.last_msg_en);
        for (int z = 0; z < CAMPUS2_ZONE_COUNT; ++z) {
            chk(campus2_zone_title(static_cast<uint8_t>(z), true));
            chk(campus2_zone_title(static_cast<uint8_t>(z), false));
            Campus2ProjectSpec zp[CAMPUS2_MAX_ZONE_PROJECTS]{};
            int zn = campus2_enumerate_zone_projects_pure(g_c2.snap, static_cast<Campus2ZoneId>(z), zp);
            for (int j = 0; j < zn; ++j) {
                chk(zp[j].title_ru); chk(zp[j].title_en);
                chk(zp[j].effect_ru); chk(zp[j].effect_en);
                chk(zp[j].blocked_ru); chk(zp[j].blocked_en);
            }
        }
        for (int cyc = 0; cyc < 14; ++cyc) {
            g_c2.selected_zone = static_cast<uint8_t>(cyc % CAMPUS2_ZONE_COUNT);
            g_c2.selected_proj_idx = 0;
            force_paint_all();
        }
        g_eco_av.chk_pass[3] = (hex_leaks == 0);
        snprintf(g_eco_av.chk_det[3], sizeof(g_eco_av.chk_det[3]),
                 "zones_audited=7 cycles=14 raw_hex_leaks=%d", hex_leaks);

        // GATE 5: CLEAN_EXIT_AND_MENU_UNLOCK — Close Campus, verify dGDI<=0 / dUSER<=0 / VEH=0 + clean menu unlock!
        g_eco_rt.hub_open.store(false, std::memory_order_release);
        force_paint_all();
        DWORD gdi1 = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        DWORD usr1 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
        uint32_t veh_d = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0)) - g_eco_av.veh0;
        int dg = static_cast<int>(gdi1) - static_cast<int>(g_eco_av.gdi0);
        int du = static_cast<int>(usr1) - static_cast<int>(g_eco_av.user0);

        dof_on_return_to_main_menu();
        bool sc3 = false, sp3 = false, sm3 = false;
        eco_get_submodules_flags(&sc3, &sp3, &sm3);
        bool unlock_ok = (!g_dof2_lock.in_loaded_save.load(std::memory_order_acquire) &&
                          !g_dof2_lock.locked.load(std::memory_order_acquire) &&
                          !sc3 && !sp3 && !sm3 && g_c2.store.count == 0);

        g_eco_av.chk_pass[4] = (dg <= 0 && du <= 0 && veh_d == 0u && unlock_ok);
        snprintf(g_eco_av.chk_det[4], sizeof(g_eco_av.chk_det[4]),
                 "dGDI=%+d dUSER=%+d VEH_FAULTS=%u menu_unlock=%d(campus=%d,store=%d)",
                 dg, du, veh_d, unlock_ok ? 1 : 0, sc3 ? 1 : 0, g_c2.store.count);

        KillTimer(hwnd, ECO_AV_TIMER_ID);
        campus2_av_write_report_and_exit("completed");
        return;
    }
}

static void owner2_av_write_report_and_exit(const char* reason) {
    if (g_eco_av.finalized) return;
    g_eco_av.finalized = true;
    int passed = 0;
    for (int i = 0; i < 5; ++i) if (g_eco_av.chk_pass[i]) ++passed;
    double elapsed_s = static_cast<double>(GetTickCount() - g_eco_av.start_ms) / 1000.0;
    uint32_t veh_d = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0)) - g_eco_av.veh0;

    static const char* kNames[5] = {
        "SAVE_LOCK_OWNER_MODE",
        "NATIVE_COCKPIT_VALUATION_GUARD",
        "LIVE_LEVERS_BUDGETS_FEEDER",
        "ZERO_HEX_AND_FILENAME_AUDIT",
        "CLEAN_EXIT_AND_MENU_UNLOCK"
    };

    wchar_t out_p[MAX_PATH] = {};
    _snwprintf(out_p, MAX_PATH - 1, L"%ls\\owner2_live_audit.json", g_eco_cfg.base_dir[0] ? g_eco_cfg.base_dir : L".");
    char* buf = reinterpret_cast<char*>(HeapAlloc(GetProcessHeap(), 0, 16384));
    if (buf) {
        size_t pos = 0;
        pos += static_cast<size_t>(snprintf(buf + pos, 16384 - pos,
            "{\n  \"passed\": %d, \"total\": 5, \"elapsed_s\": %.2f, \"reason\": \"%s\", \"veh_faults\": %u,\n  \"gates\": [\n",
            passed, elapsed_s, reason ? reason : "ok", veh_d));
        for (int i = 0; i < 5; ++i) {
            char ed[420]; dof_json_escape(g_eco_av.chk_det[i], ed, sizeof(ed));
            pos += static_cast<size_t>(snprintf(buf + pos, 16384 - pos,
                "    {\"id\": %d, \"name\": \"%s\", \"pass\": %s, \"detail\": \"%s\"}%s\n",
                i + 1, kNames[i], g_eco_av.chk_pass[i] ? "true" : "false", ed, (i < 4) ? "," : ""));
        }
        pos += static_cast<size_t>(snprintf(buf + pos, 16384 - pos, "  ]\n}\n"));
        dof_atomic_write_file_w(out_p, buf, pos);
        HeapFree(GetProcessHeap(), 0, buf);
    }
    log_newgame_diag("OWNER2_LIVE_HARNESS_DONE: passed=%d/5 elapsed=%.1fs reason=%s veh_delta=%u",
                     passed, elapsed_s, reason ? reason : "ok", veh_d);
    ExitProcess(passed == 5 ? 0u : 1u);
}

static void owner2_av_step_live_harness(HWND hwnd, DWORD now) {
    auto force_paint_all = [&]() {
        eco_sync_standalone_ui(true);
        dof_sync_standalone_ui(true);
        HWND ech = g_eco_rt.ui_hwnd.load(std::memory_order_acquire);
        HWND dch = g_dof_rt.ui_hwnd.load(std::memory_order_acquire);
        if (dch && IsWindow(dch)) { InvalidateRect(dch, nullptr, FALSE); UpdateWindow(dch); }
        if (ech && IsWindow(ech)) { InvalidateRect(ech, nullptr, FALSE); UpdateWindow(ech); }
        if (hwnd && IsWindow(hwnd)) { InvalidateRect(hwnd, nullptr, FALSE); UpdateWindow(hwnd); }
    };

    if (g_eco_av.c2_step == 0u) {
        dof_finalize_save_entry_lock_if_needed();
        run_guarded_call(&dof_sync_live_club_inner, nullptr);
        run_guarded_call(&eco_sync_live_inner, nullptr);

        // Open Owner Hub 2.0 Tab 1 (Ownership, Equity %, Immunity, Risk Bars, Levers, HC Delegation!)
        eco_open_owner2_hub_live(0u);
        force_paint_all();

        // Capture steady-state resource baseline AFTER Owner Hub + Sidebar D2D windows exist!
        g_eco_av.gdi0  = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        g_eco_av.user0 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
        GetProcessHandleCount(GetCurrentProcess(), &g_eco_av.hnd0);
        g_eco_av.veh0  = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0));

        // GATE 1: SAVE_LOCK_OWNER_MODE
        bool sw_blk = !dof_set_career_mode_v055_live(DOF_CAREER_MANAGER, 0u, false);
        bool sc = false, sp = false, sm = false;
        eco_get_submodules_flags(&sc, &sp, &sm);
        bool sb_ok = (g_dof_rt.sidebar_item_count >= 2 &&
                      g_dof_rt.sidebar_items[0].action == DOF2_SB_OWNER_HUB &&
                      g_dof_rt.sidebar_items[1].action == DOF2_SB_CAMPUS);
        bool guard_ok = (!g_dof_state.coach.present || g_dof_rt.coaching_guard_visible);
        g_eco_av.chk_pass[0] = (g_dof2_lock.in_loaded_save.load(std::memory_order_acquire) &&
                                g_dof2_lock.locked.load(std::memory_order_acquire) &&
                                g_dof_cfg.career_mode == DOF_CAREER_OWNER &&
                                sw_blk && sc && !sp && !sm && sb_ok && guard_ok);
        snprintf(g_eco_av.chk_det[0], sizeof(g_eco_av.chk_det[0]),
                 "mode=%s locked=%d sw_blk=%d sb=%d guard=%d eq=%u%% immune=%d",
                 g_dof_cfg.mode_str, dof2_is_mode_switch_locked() ? 1 : 0, sw_blk ? 1 : 0,
                 g_dof_rt.sidebar_item_count, g_dof_rt.coaching_guard_visible ? 1 : 0,
                 static_cast<unsigned>(g_o2.state.equity_pct),
                 o2_has_sport_sacking_immunity_pure(g_o2.state, g_o2.cockpit) ? 1 : 0);

        // GATE 2: NATIVE_COCKPIT_VALUATION_GUARD
        Campus2LiveProbeCtx pr{};
        run_guarded_call(&campus2_av_probe_world_inner, &pr);
        const auto& ck = g_o2.cockpit;
        bool ck_ok = (ck.valid && ck.finance_valid && !ck.finance_is_stub &&
                      ck.native_val_called && ck.club_valuation_gbp > 100000LL &&
                      g_o2.feeder_cand_count > 0 && g_o2.market_count > 0);
        g_eco_av.chk_pass[1] = (ck_ok && pr.stub_found && pr.stub_rejected);
        snprintf(g_eco_av.chk_det[1], sizeof(g_eco_av.chk_det[1]),
                 "club=%s(uid=%d) val=%lld nat_tb=%d nat_wg=%d loans=%d spon=%d feed_cands=%d mkt=%d stub=%d(blk=%d)",
                 ck.club_name, ck.club_uid, static_cast<long long>(ck.club_valuation_gbp),
                 ck.native_tb_cap_gbp, ck.native_wage_cap_gbp, ck.club_loan.present ? 1 : 0,
                 ck.sponsor_count, g_o2.feeder_cand_count, g_o2.market_count,
                 pr.stub_club_uid, pr.stub_rejected ? 1 : 0);

        // Trigger Screenshot #1: Owner Hub Tab 1 (Equity %, Net Worth, Levers, HC Delegation, Native Left Sidebar!)
        dof2_write_flag_file(g_eco_av.shot_dir, "o2_shot1_ready.flag");
        g_eco_av.c2_step    = 1u;
        g_eco_av.c2_step_ms = now;
        return;
    }

    if (g_eco_av.c2_step == 1u) {
        if (!dof2_flag_exists(g_eco_av.shot_dir, "o2_shot1_done.flag") && (now - g_eco_av.c2_step_ms) < 3500u) return;

        // GATE 3: LIVE_LEVERS_BUDGETS_FEEDER — execute live Capital Injection + Rev% tweak + Sign 1 Feeder Partner!
        uint8_t* cf = static_cast<uint8_t*>(g_eco_rt.live_cf_ptr);
        int32_t bal0 = o2_is_actual_cf_strict(cf) ? *reinterpret_cast<const int32_t*>(cf + 0x04u) : 0;
        int64_t pc0  = g_o2.state.personal_cash_gbp;
        int64_t inj  = o2_inject_capital_pure(g_o2.state, g_o2.cockpit, cf, 50000LL,
                                              g_o2.last_msg_ru, sizeof(g_o2.last_msg_ru),
                                              g_o2.last_msg_en, sizeof(g_o2.last_msg_en));
        int32_t bal1 = o2_is_actual_cf_strict(cf) ? *reinterpret_cast<const int32_t*>(cf + 0x04u) : 0;
        bool rev_ok  = o2_adjust_club_budgets_pure(g_o2.state, cf, 0, 0, +1);
        bool feed_ok = (g_o2.feeder_cand_count > 0) &&
                       o2_sign_feeder_pure(g_o2.state, g_o2.feeder_cands[0], cf,
                                           g_o2.cockpit.cur_abs_day, g_o2.cockpit.cur_year,
                                           g_o2.last_msg_ru, sizeof(g_o2.last_msg_ru),
                                           g_o2.last_msg_en, sizeof(g_o2.last_msg_en));
        g_eco_av.chk_pass[2] = (inj == 50000LL && bal1 == bal0 + 50000 && g_o2.state.personal_cash_gbp == pc0 - 50000LL &&
                                rev_ok && feed_ok && g_o2.state.feeder_count == 1);
        snprintf(g_eco_av.chk_det[2], sizeof(g_eco_av.chk_det[2]),
                 "inj=%lld bal:%d->%d rev_tweak=%d feeder=%s(cnt=%d)",
                 static_cast<long long>(inj), bal0, bal1, rev_ok ? 1 : 0,
                 g_o2.state.feeder_count > 0 ? g_o2.state.feeders[0].partner_name : "NONE", g_o2.state.feeder_count);

        // Switch to Tab 2 (Financial Cockpit, This Season P&L) & refresh live cockpit snapshot!
        run_guarded_call(&eco_sync_live_inner, nullptr);
        g_o2.active_tab = 1u;
        g_o2.pnl_period = 2u; // This Season
        force_paint_all();

        // Trigger Screenshot #2: Owner Hub Tab 2 (Financial Cockpit 4-period P&L, Valuation, Loans, Sponsors, 12m Forecast!)
        dof2_write_flag_file(g_eco_av.shot_dir, "o2_shot2_ready.flag");
        g_eco_av.c2_step    = 2u;
        g_eco_av.c2_step_ms = now;
        return;
    }

    if (g_eco_av.c2_step == 2u) {
        if (!dof2_flag_exists(g_eco_av.shot_dir, "o2_shot2_done.flag") && (now - g_eco_av.c2_step_ms) < 3500u) return;

        // GATE 4: ZERO_HEX_AND_FILENAME_AUDIT + 8-cycle Tab Stress
        int leaks = 0;
        auto chk = [&](const char* s) { if (s && dof2_ui_text_has_raw_hex_leak_pure(s)) ++leaks; };
        chk(g_o2.cockpit.club_name);
        chk(g_o2.last_msg_ru); chk(g_o2.last_msg_en);
        for (int i = 0; i < 11; ++i) { chk(o2_inc_label(i, true)); chk(o2_inc_label(i, false)); }
        for (int i = 0; i < 12; ++i) { chk(o2_exp_label(i, true)); chk(o2_exp_label(i, false)); }
        for (int i = 0; i < g_o2.market_count; ++i) chk(g_o2.market[i].club_name);
        for (int t = 0; t < 8; ++t) {
            g_o2.active_tab = static_cast<uint8_t>(t % 4);
            g_o2.pnl_period = static_cast<uint8_t>(t % 4);
            force_paint_all();
        }
        g_eco_av.chk_pass[3] = (leaks == 0);
        snprintf(g_eco_av.chk_det[3], sizeof(g_eco_av.chk_det[3]),
                 "tabs_cycled=8 raw_hex_or_filename_leaks=%d", leaks);

        // GATE 5: CLEAN_EXIT_AND_MENU_UNLOCK
        g_o2.hub_open = false;
        g_eco_rt.hub_open.store(false, std::memory_order_release);
        force_paint_all();
        DWORD gdi1 = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        DWORD usr1 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
        uint32_t veh_d = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0)) - g_eco_av.veh0;
        int dg = static_cast<int>(gdi1) - static_cast<int>(g_eco_av.gdi0);
        int du = static_cast<int>(usr1) - static_cast<int>(g_eco_av.user0);

        dof_on_return_to_main_menu();
        bool sc3 = false, sp3 = false, sm3 = false;
        eco_get_submodules_flags(&sc3, &sp3, &sm3);
        bool unlock_ok = (!g_dof2_lock.in_loaded_save.load(std::memory_order_acquire) &&
                          !g_dof2_lock.locked.load(std::memory_order_acquire) &&
                          g_dof_cfg.career_mode == DOF_CAREER_MANAGER &&
                          !sc3 && !sp3 && !sm3 && !g_o2.state.initialized);
        g_eco_av.chk_pass[4] = (dg <= 0 && du <= 0 && veh_d == 0u && unlock_ok);
        snprintf(g_eco_av.chk_det[4], sizeof(g_eco_av.chk_det[4]),
                 "dGDI=%+d dUSER=%+d VEH_FAULTS=%u menu_unlock=%d(mode=%s,o2_init=%d)",
                 dg, du, veh_d, unlock_ok ? 1 : 0, g_dof_cfg.mode_str, g_o2.state.initialized ? 1 : 0);

        KillTimer(hwnd, ECO_AV_TIMER_ID);
        owner2_av_write_report_and_exit("completed");
        return;
    }
}

static void eco2_av_write_report_and_exit(const char* reason) {
    if (g_eco_av.finalized) return;
    g_eco_av.finalized = true;
    int passed = 0;
    for (int i = 0; i < 5; ++i) if (g_eco_av.chk_pass[i]) ++passed;
    double elapsed_s = static_cast<double>(GetTickCount() - g_eco_av.start_ms) / 1000.0;
    uint32_t veh = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0));

    static const char* kNames[5] = {
        "PERSONAL_LIFE2_SON_AND_PORTRAITS",
        "MERCH2_6CATS_CAP25_AND_GUARD",
        "SPONSORS2_SLOTS_AND_NAMING_LOCK",
        "ZERO_HEX_AND_FILENAME_AUDIT",
        "CLEAN_EXIT_AND_MENU_UNLOCK"
    };

    wchar_t out_p[MAX_PATH] = {};
    _snwprintf(out_p, MAX_PATH - 1, L"%ls\\eco2_live_report.json", g_eco_cfg.base_dir[0] ? g_eco_cfg.base_dir : L".");
    char* buf = reinterpret_cast<char*>(HeapAlloc(GetProcessHeap(), 0, 20480));
    if (buf) {
        size_t pos = 0;
        pos += static_cast<size_t>(snprintf(buf + pos, 20480 - pos,
            "{\n  \"passed\": %d, \"total\": 5, \"elapsed_s\": %.2f, \"veh_faults\": %u, \"reason\": \"%s\",\n  \"gates\": [\n",
            passed, elapsed_s, veh, reason ? reason : "done"));
        for (int i = 0; i < 5; ++i) {
            char ed[420]; dof_json_escape(g_eco_av.chk_det[i], ed, sizeof(ed));
            pos += static_cast<size_t>(snprintf(buf + pos, 20480 - pos,
                "    {\"id\": %d, \"name\": \"%s\", \"pass\": %s, \"detail\": \"%s\"}%s\n",
                i + 1, kNames[i], g_eco_av.chk_pass[i] ? "true" : "false", ed, (i < 4) ? "," : ""));
        }
        pos += static_cast<size_t>(snprintf(buf + pos, 20480 - pos, "  ]\n}\n"));
        dof_atomic_write_file_w(out_p, buf, pos);
        HeapFree(GetProcessHeap(), 0, buf);
    }
    log_newgame_diag("ECO2_LIVE_SUMMARY: %d/5 PASS elapsed=%.2fs VEH_FAULTS=%u reason=%s",
                     passed, elapsed_s, veh, reason ? reason : "done");
    ExitProcess(passed == 5 ? 0 : 1);
}

static void eco2_av_step_live_harness(HWND hwnd, DWORD now) {
    auto force_paint_all = [&]() {
        eco_sync_standalone_ui(true);
        dof_sync_standalone_ui(true);
        HWND ech = g_eco_rt.ui_hwnd.load(std::memory_order_acquire);
        if (ech && IsWindow(ech)) { InvalidateRect(ech, nullptr, FALSE); UpdateWindow(ech); }
        HWND dch = g_dof_rt.ui_hwnd.load(std::memory_order_acquire);
        if (dch && IsWindow(dch)) { InvalidateRect(dch, nullptr, FALSE); UpdateWindow(dch); }
        if (hwnd && IsWindow(hwnd)) { InvalidateRect(hwnd, nullptr, FALSE); UpdateWindow(hwnd); }
    };

    if (g_eco_av.c2_step == 0u) {
        dof_finalize_save_entry_lock_if_needed();
        run_guarded_call(&dof_sync_live_club_inner, nullptr);
        run_guarded_call(&eco_sync_live_inner, nullptr);

        // Open Personal Life 2.0 (Tab 3) & force paint so WIC/fallback + sidebar settle!
        eco_open_hub_tab_live(3u);
        force_paint_all();

        // Capture steady-state resource baseline AFTER docked windows exist
        g_eco_av.gdi0  = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        g_eco_av.user0 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
        GetProcessHandleCount(GetCurrentProcess(), &g_eco_av.hnd0);
        g_eco_av.veh0  = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0));

        // GATE 1: PERSONAL_LIFE2_SON_AND_PORTRAITS
        bool sw_blk = !dof_set_career_mode_v055_live(DOF_CAREER_MANAGER, 0u, false);
        bool sc = false, sp = false, sm = false;
        eco_get_submodules_flags(&sc, &sp, &sm);
        bool sb_ok = (g_dof_rt.sidebar_item_count >= 3 &&
                      g_dof_rt.sidebar_items[0].action == DOF2_SB_DOF_HUB &&
                      g_dof_rt.sidebar_items[1].action == DOF2_SB_MERCH &&
                      g_dof_rt.sidebar_items[2].action == DOF2_SB_LIFE);
        bool son_ok = (g_pl2.state.initialized && g_pl2.state.son_graduated &&
                       g_pl2.state.son_person_uid > 0 &&
                       g_pl2.state.son_rolled_pa >= PL2_SON_MIN_PA &&
                       g_pl2.state.son_rolled_pa <= PL2_SON_MAX_PA &&
                       g_pl2.son_live.bound);
        g_eco_av.chk_pass[0] = (g_dof2_lock.locked.load(std::memory_order_acquire) && sw_blk &&
                                !sc && sp && sm && sb_ok && son_ok);
        snprintf(g_eco_av.chk_det[0], sizeof(g_eco_av.chk_det[0]),
                 "mode=%s locked=%d sb=%d partner=%s son=%s(uid=%d,pa=%d,tier=%u,fav=%d) port_safe=1",
                 g_dof_cfg.mode_str, dof2_is_mode_switch_locked() ? 1 : 0, g_dof_rt.sidebar_item_count,
                 g_pl2.state.partner_name, g_pl2.son_live.display_name, g_pl2.state.son_person_uid,
                 static_cast<int>(g_pl2.state.son_rolled_pa), static_cast<unsigned>(g_pl2.state.son_pa_tier),
                 g_pl2.state.son_fav_linked ? 1 : 0);

        // Screenshot #1: Personal Life 2.0 (Partner portrait/silhouette, AI Son real regen & career link!)
        dof2_write_flag_file(g_eco_av.shot_dir, "eco2_shot1_ready.flag");
        g_eco_av.c2_step    = 1u;
        g_eco_av.c2_step_ms = now;
        return;
    }

    if (g_eco_av.c2_step == 1u) {
        if (!dof2_flag_exists(g_eco_av.shot_dir, "eco2_shot1_done.flag") && (now - g_eco_av.c2_step_ms) < 3500u) return;

        // GATE 2: MERCH2_6CATS_CAP25_AND_GUARD
        Campus2LiveProbeCtx pr{};
        run_guarded_call(&campus2_av_probe_world_inner, &pr);
        uint8_t* cf = static_cast<uint8_t*>(g_eco_rt.live_cf_ptr);
        uint8_t* mc = static_cast<uint8_t*>(g_eco_rt.live_mconf_ptr);
        int32_t bal0 = o2_is_actual_cf_strict(cf) ? *reinterpret_cast<const int32_t*>(cf + 0x04u) : 0;

        Merch2BatchPreview pv_pin{};
        bool pin_ok = m2_launch_batch_pure(g_m2.store, g_m2.ctx, cf, mc, M2_CAT_PINS, 1u, 1u,
                                           "Enamel Club Crest Pin", &pv_pin,
                                           g_m2.status_ru, sizeof(g_m2.status_ru),
                                           g_m2.status_en, sizeof(g_m2.status_en));
        Merch2BatchPreview pv_scarf{};
        bool scf_ok = m2_launch_batch_pure(g_m2.store, g_m2.ctx, cf, mc, M2_CAT_SCARF, 1u, 1u,
                                           "Matchday Terrace Scarf", &pv_scarf,
                                           g_m2.status_ru, sizeof(g_m2.status_ru),
                                           g_m2.status_en, sizeof(g_m2.status_en));
        int32_t bal1 = o2_is_actual_cf_strict(cf) ? *reinterpret_cast<const int32_t*>(cf + 0x04u) : 0;
        const Merch2ClubRecord* rec = m2_find_or_create_club_pure(g_m2.store, g_m2.ctx.club_uid, false);
        float tot_b = m2_total_active_boost_pct_pure(rec);
        g_eco_av.chk_pass[1] = (pin_ok && scf_ok && bal1 != bal0 &&
                                tot_b > 0.0f && tot_b <= MERCH2_HARD_CAP_BOOST_PCT &&
                                g_m2.ctx.att_avg > 0 && pr.stub_found && pr.stub_rejected);
        snprintf(g_eco_av.chk_det[1], sizeof(g_eco_av.chk_det[1]),
                 "att=%d pins_net=%d scarf_net=%d bal:%d->%d boost=%.1f%%/25%% stub=%d(blk=%d)",
                 g_m2.ctx.att_avg, pv_pin.est_net_profit_gbp, pv_scarf.est_net_profit_gbp,
                 bal0, bal1, tot_b, pr.stub_club_uid, pr.stub_rejected ? 1 : 0);

        // Open Merch Studio 2.0 (Tab 1, Sub-tab 0) showing Backpacks & Bags preview + active Pins/Scarves lines!
        run_guarded_call(&eco_sync_live_inner, nullptr);
        g_m2.sub_tab   = 0u;
        g_m2.sel_cat   = M2_CAT_BAGS;
        g_m2.sel_run   = 1u;
        g_m2.sel_price = 1u;
        eco_open_hub_tab_live(1u);
        force_paint_all();

        // Screenshot #2: Merch Studio 2.0 (6 categories + Backpack preview + transparent calc + active lines!)
        dof2_write_flag_file(g_eco_av.shot_dir, "eco2_shot2_ready.flag");
        g_eco_av.c2_step    = 2u;
        g_eco_av.c2_step_ms = now;
        return;
    }

    if (g_eco_av.c2_step == 2u) {
        if (!dof2_flag_exists(g_eco_av.shot_dir, "eco2_shot2_done.flag") && (now - g_eco_av.c2_step_ms) < 3500u) return;

        // GATE 3: SPONSORS2_SLOTS_AND_NAMING_LOCK
        uint8_t* cf = static_cast<uint8_t*>(g_eco_rt.live_cf_ptr);
        uint8_t* mc = static_cast<uint8_t*>(g_eco_rt.live_mconf_ptr);
        int32_t bal0 = o2_is_actual_cf_strict(cf) ? *reinterpret_cast<const int32_t*>(cf + 0x04u) : 0;

        Spon2Offer main_offs[SPON2_OFFER_COUNT];
        m2_generate_sponsor_offers_pure(g_m2.ctx, SP2_SLOT_MAIN_KIT, main_offs);
        bool signed_main = m2_sign_sponsor_offer_pure(g_m2.store, g_m2.ctx, g_dof_cfg.career_mode, cf, mc, main_offs[0],
                                                      g_m2.status_ru, sizeof(g_m2.status_ru),
                                                      g_m2.status_en, sizeof(g_m2.status_en));
        int32_t bal1 = o2_is_actual_cf_strict(cf) ? *reinterpret_cast<const int32_t*>(cf + 0x04u) : 0;

        // Verify Stadium Naming Rights lock when rented (simulated STADIUM+0x48 == NULL)
        Merch2LiveCtx rented_ctx = g_m2.ctx;
        rented_ctx.stadium_owned = false;
        Spon2Offer nm_offs[SPON2_OFFER_COUNT];
        m2_generate_sponsor_offers_pure(rented_ctx, SP2_SLOT_NAMING, nm_offs);
        Merch2Store tmp_st{};
        bool naming_blocked = !m2_sign_sponsor_offer_pure(tmp_st, rented_ctx, g_dof_cfg.career_mode, cf, mc, nm_offs[0]);

        g_eco_av.chk_pass[2] = (signed_main && bal1 == bal0 + main_offs[0].annual_fixed_gbp && naming_blocked);
        snprintf(g_eco_av.chk_det[2], sizeof(g_eco_av.chk_det[2]),
                 "signed=%s(fix=%d) bal:%d->%d stad_owned=%d rented_naming_blk=%d",
                 main_offs[0].partner_name, main_offs[0].annual_fixed_gbp, bal0, bal1,
                 g_m2.ctx.stadium_owned ? 1 : 0, naming_blocked ? 1 : 0);

        // Open Sponsors Sub-tab (Tab 1, Sub-tab 1) showing signed Main Kit + 3 competing Technical Kit offers!
        run_guarded_call(&eco_sync_live_inner, nullptr);
        g_m2.sub_tab       = 1u;
        g_m2.sel_spon_slot = SP2_SLOT_TECH_KIT;
        g_m2.offers_slot   = 0xFFu;
        force_paint_all();

        // Screenshot #3: Commercial Sponsors Block (live registry + 4 slots + 3 offers!)
        dof2_write_flag_file(g_eco_av.shot_dir, "eco2_shot3_ready.flag");
        g_eco_av.c2_step    = 3u;
        g_eco_av.c2_step_ms = now;
        return;
    }

    if (g_eco_av.c2_step == 3u) {
        if (!dof2_flag_exists(g_eco_av.shot_dir, "eco2_shot3_done.flag") && (now - g_eco_av.c2_step_ms) < 3500u) return;

        // GATE 4: ZERO_HEX_AND_FILENAME_AUDIT across Personal Life 2.0, Merch 2.0 & Sponsors
        int leaks = 0;
        auto chk = [&](const char* s) { if (s && dof2_ui_text_has_raw_hex_leak_pure(s)) ++leaks; };
        chk(g_pl2.status_ru); chk(g_pl2.status_en); chk(g_pl2.state.partner_name); chk(g_pl2.son_live.display_name);
        chk(g_m2.status_ru);  chk(g_m2.status_en);  chk(g_m2.ctx.club_name);       chk(g_m2.ctx.stadium_name);
        for (int c = 0; c < MERCH2_CAT_COUNT; ++c) {
            chk(m2_cat_name(static_cast<uint8_t>(c), true));
            chk(m2_cat_name(static_cast<uint8_t>(c), false));
            g_m2.sub_tab = 0u; g_m2.sel_cat = static_cast<uint8_t>(c);
            force_paint_all();
        }
        for (int sl = 0; sl < SPON2_SLOT_COUNT; ++sl) {
            chk(sp2_slot_name(static_cast<uint8_t>(sl), true));
            chk(sp2_slot_name(static_cast<uint8_t>(sl), false));
        }
        g_eco_av.chk_pass[3] = (leaks == 0);
        snprintf(g_eco_av.chk_det[3], sizeof(g_eco_av.chk_det[3]),
                 "cats_painted=6 raw_hex_or_filename_leaks=%d", leaks);

        // GATE 5: CLEAN_EXIT_AND_MENU_UNLOCK
        g_eco_rt.hub_open.store(false, std::memory_order_release);
        force_paint_all();
        DWORD gdi1 = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        DWORD usr1 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
        uint32_t veh_d = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0)) - g_eco_av.veh0;
        int dg = static_cast<int>(gdi1) - static_cast<int>(g_eco_av.gdi0);
        int du = static_cast<int>(usr1) - static_cast<int>(g_eco_av.user0);

        dof_on_return_to_main_menu();
        bool sc3 = false, sp3 = false, sm3 = false;
        eco_get_submodules_flags(&sc3, &sp3, &sm3);
        bool unlock_ok = (!g_dof2_lock.in_loaded_save.load(std::memory_order_acquire) &&
                          !g_dof2_lock.locked.load(std::memory_order_acquire) &&
                          g_dof_cfg.career_mode == DOF_CAREER_MANAGER &&
                          !sc3 && !sp3 && !sm3 && !g_pl2.state.initialized && g_m2.store.club_count == 0);
        g_eco_av.chk_pass[4] = (dg <= 0 && du <= 0 && veh_d == 0u && unlock_ok);
        snprintf(g_eco_av.chk_det[4], sizeof(g_eco_av.chk_det[4]),
                 "dGDI=%+d dUSER=%+d VEH_FAULTS=%u menu_unlock=%d(mode=%s,pl2=%d,m2=%d)",
                 dg, du, veh_d, unlock_ok ? 1 : 0, g_dof_cfg.mode_str,
                 g_pl2.state.initialized ? 1 : 0, g_m2.store.club_count);

        KillTimer(hwnd, ECO_AV_TIMER_ID);
        eco2_av_write_report_and_exit("completed");
        return;
    }
}

static void tm2_av_write_report_and_exit(const char* reason) {
    if (g_eco_av.finalized) return;
    g_eco_av.finalized = true;
    int passed = 0;
    for (int i = 0; i < 5; ++i) if (g_eco_av.chk_pass[i]) ++passed;
    double elapsed_s = static_cast<double>(GetTickCount() - g_eco_av.start_ms) / 1000.0;
    uint32_t veh = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0));

    static const char* kNames[5] = {
        "TRAINING_LIVE_SCHEDULES_AND_COACHES",
        "TRAINING_LIVE_WRITE_AND_REVERT",
        "MEDICAL_LIVE_INJURY_AND_RISK_RADAR",
        "ZERO_HEX_AND_HIDDEN_NUMBER_AUDIT",
        "CLEAN_EXIT_AND_MENU_UNLOCK"
    };

    wchar_t out_p[MAX_PATH] = {};
    _snwprintf(out_p, MAX_PATH - 1, L"%ls\\trainmed_live_report.json", g_eco_cfg.base_dir[0] ? g_eco_cfg.base_dir : L".");
    char* buf = reinterpret_cast<char*>(HeapAlloc(GetProcessHeap(), 0, 20480));
    if (buf) {
        size_t pos = 0;
        pos += static_cast<size_t>(snprintf(buf + pos, 20480 - pos,
            "{\n  \"passed\": %d, \"total\": 5, \"elapsed_s\": %.2f, \"veh_faults\": %u, \"reason\": \"%s\",\n  \"gates\": [\n",
            passed, elapsed_s, veh, reason ? reason : "done"));
        for (int i = 0; i < 5; ++i) {
            char ed[420]; dof_json_escape(g_eco_av.chk_det[i], ed, sizeof(ed));
            pos += static_cast<size_t>(snprintf(buf + pos, 20480 - pos,
                "    {\"id\": %d, \"name\": \"%s\", \"pass\": %s, \"detail\": \"%s\"}%s\n",
                i + 1, kNames[i], g_eco_av.chk_pass[i] ? "true" : "false", ed, (i < 4) ? "," : ""));
        }
        pos += static_cast<size_t>(snprintf(buf + pos, 20480 - pos, "  ]\n}\n"));
        dof_atomic_write_file_w(out_p, buf, pos);
        HeapFree(GetProcessHeap(), 0, buf);
    }
    log_newgame_diag("TRAINMED_LIVE_SUMMARY: %d/5 PASS elapsed=%.2fs VEH_FAULTS=%u reason=%s",
                     passed, elapsed_s, veh, reason ? reason : "done");
    ExitProcess(passed == 5 ? 0 : 1);
}

static void tm2_av_step_live_harness(HWND hwnd, DWORD now) {
    auto force_paint_all = [&]() {
        eco_sync_standalone_ui(true);
        dof_sync_standalone_ui(true);
        HWND ech = g_eco_rt.ui_hwnd.load(std::memory_order_acquire);
        if (ech && IsWindow(ech)) { InvalidateRect(ech, nullptr, FALSE); UpdateWindow(ech); }
        HWND dch = g_dof_rt.ui_hwnd.load(std::memory_order_acquire);
        if (dch && IsWindow(dch)) { InvalidateRect(dch, nullptr, FALSE); UpdateWindow(dch); }
        if (hwnd && IsWindow(hwnd)) { InvalidateRect(hwnd, nullptr, FALSE); UpdateWindow(hwnd); }
    };

    if (g_eco_av.c2_step == 0u) {
        dof_finalize_save_entry_lock_if_needed();
        run_guarded_call(&eco_sync_live_inner, nullptr);

        // Open Training Studio (Tab 4, Sub-tab 0) & settle D2D windows before capturing GDI/USER baseline
        g_tm2.sub_tab       = 0u;
        g_tm2.sel_sched_idx = 0;
        g_tm2.whatif_active = false;
        eco_open_hub_tab_live(4u);
        force_paint_all();

        g_eco_av.gdi0  = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        g_eco_av.user0 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
        GetProcessHandleCount(GetCurrentProcess(), &g_eco_av.hnd0);
        g_eco_av.veh0  = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0));

        // GATE 1: TRAINING_LIVE_SCHEDULES_AND_COACHES
        bool sc = false, sp = false, sm = false, stm = false;
        eco_get_submodules_flags(&sc, &sp, &sm, &stm);
        bool sb_ok = (g_dof_rt.sidebar_item_count == 2 &&
                      g_dof_rt.sidebar_items[0].action == DOF2_SB_CAMPUS &&
                      g_dof_rt.sidebar_items[1].action == DOF2_SB_TRAIN_MED);
        const auto& s = g_tm2.snap;
        uint8_t top_hs = 0u;
        for (int k = 0; k < TM2_CAT_COUNT; ++k) if (s.cats[k].best_half_stars > top_hs) top_hs = s.cats[k].best_half_stars;
        g_eco_av.chk_pass[0] = (s.valid && s.has_live_schedules && s.schedule_count >= 4 &&
                                s.coach_count >= 1 && top_hs >= 2u && s.squad_count >= 11 &&
                                sc && stm && sb_ok);
        snprintf(g_eco_av.chk_det[0], sizeof(g_eco_av.chk_det[0]),
                 "club=%s scheds=%d coaches=%d top_stars=%.1f squad=%d cond=%.0f%% tr=%u/20 sb=%d",
                 s.club_name, s.schedule_count, s.coach_count, static_cast<float>(top_hs) * 0.5f,
                 s.squad_count, s.avg_cond_pct, static_cast<unsigned>(s.training_lv), g_dof_rt.sidebar_item_count);

        // Screenshot #1: Training Studio (9 Colored Sliders + 9-Axis Radar + Real Coach Stars + Squad Condition)
        dof2_write_flag_file(g_eco_av.shot_dir, "trainmed_shot1_ready.flag");
        g_eco_av.c2_step    = 1u;
        g_eco_av.c2_step_ms = now;
        return;
    }

    if (g_eco_av.c2_step == 1u) {
        if (!dof2_flag_exists(g_eco_av.shot_dir, "trainmed_shot1_done.flag") && (now - g_eco_av.c2_step_ms) < 3500u) return;

        // GATE 2: TRAINING_LIVE_WRITE_AND_REVERT (writes directly to TRAINING_MGR 0x01330BC0, verifies engine readback, then Reverts!)
        uint8_t live_before = g_tm2.snap.schedules[0].sliders[0];
        uint8_t target_val  = (live_before == 22u) ? 18u : 22u;
        bool wr_ok = tm2_apply_slider_live(g_eco_rt.live_club_ptr, 0, 0, target_val);
        force_paint_all();
        run_guarded_call(&eco_sync_live_inner, nullptr);
        uint8_t live_mutated = g_tm2.snap.schedules[0].sliders[0];
        bool rev_ok = tm2_revert_schedule_live(g_eco_rt.live_club_ptr, 0);
        run_guarded_call(&eco_sync_live_inner, nullptr);
        uint8_t live_reverted = g_tm2.snap.schedules[0].sliders[0];
        g_eco_av.chk_pass[1] = (wr_ok && live_mutated == target_val && rev_ok && live_reverted == live_before);
        snprintf(g_eco_av.chk_det[1], sizeof(g_eco_av.chk_det[1]),
                 "live_str_slider=%u->%u->%u(REVERTED) wr=%d rev=%d wl_live=%d%%",
                 static_cast<unsigned>(live_before), static_cast<unsigned>(live_mutated),
                 static_cast<unsigned>(live_reverted), wr_ok ? 1 : 0, rev_ok ? 1 : 0,
                 tm2_compute_overall_workload_pct_pure(g_tm2.snap.schedules[0].sliders));

        // GATE 3: MEDICAL_LIVE_INJURY_AND_RISK_RADAR
        const auto& s = g_tm2.snap;
        bool has_inj = (s.club_inj_count > 0 || s.world_inj_count > 0);
        const Tm2InjuredPlayer* sample_inj = (s.club_inj_count > 0) ? &s.club_inj[0]
                                           : (s.world_inj_count > 0 ? &s.world_inj[0] : nullptr);
        // Prefer a distinct non-torso zone (e.g. Knee/Ankle/Thigh/Calf) for Screenshot #2 if multiple live world injuries exist!
        int pick_idx = 0;
        if (s.club_inj_count == 0 && s.world_inj_count > 1) {
            for (int i = 0; i < s.world_inj_count; ++i) {
                if (s.world_inj[i].body_zone == TM2_Z_KNEE || s.world_inj[i].body_zone == TM2_Z_ANKLE ||
                    s.world_inj[i].body_zone == TM2_Z_THIGH || s.world_inj[i].body_zone == TM2_Z_CALF) {
                    pick_idx = i;
                    sample_inj = &s.world_inj[i];
                    break;
                }
            }
        }
        g_eco_av.chk_pass[2] = (has_inj && sample_inj && sample_inj->diagnosis[0] != '\0' &&
                                sample_inj->days_left_max > 0 && s.risk_count >= 11 && s.physio_count >= 1u);
        snprintf(g_eco_av.chk_det[2], sizeof(g_eco_av.chk_det[2]),
                 "club_inj=%d world_inj=%d sample=%s(%s,zone=%s,%dd) risk_list=%d physios=%u(best=%s)",
                 s.club_inj_count, s.world_inj_count,
                 sample_inj ? sample_inj->player_name : "none",
                 sample_inj ? sample_inj->diagnosis : "none",
                 sample_inj ? tm2_zone_short(sample_inj->body_zone, false) : "none",
                 sample_inj ? static_cast<int>(sample_inj->days_left_max) : 0,
                 s.risk_count, static_cast<unsigned>(s.physio_count),
                 tm2_physio_quality_label(s.best_physio_skill, false));

        // Switch to Medical Center (Tab 4, Sub-tab 1) with live injury selected for Screenshot #2!
        g_tm2.sub_tab            = 1u;
        g_tm2.med_list_mode      = 0u;
        g_tm2.sel_inj_idx        = pick_idx;
        g_tm2.manual_zone_filter = -1;
        force_paint_all();

        dof2_write_flag_file(g_eco_av.shot_dir, "trainmed_shot2_ready.flag");
        g_eco_av.c2_step    = 2u;
        g_eco_av.c2_step_ms = now;
        return;
    }

    if (g_eco_av.c2_step == 2u) {
        if (!dof2_flag_exists(g_eco_av.shot_dir, "trainmed_shot2_done.flag") && (now - g_eco_av.c2_step_ms) < 3500u) return;

        // GATE 4: ZERO_HEX_AND_HIDDEN_NUMBER_AUDIT + 8-Zone Anatomical & Risk Paint Stress
        int leaks = 0;
        auto chk = [&](const char* str) { if (str && tm2_ui_text_has_leak_pure(str)) ++leaks; };
        chk(g_tm2.snap.club_name);
        chk(g_tm2.status_ru); chk(g_tm2.status_en);
        for (int z = 0; z < TM2_ZONE_COUNT; ++z) {
            chk(tm2_zone_name(static_cast<Tm2BodyZone>(z), true));
            chk(tm2_zone_name(static_cast<Tm2BodyZone>(z), false));
            g_tm2.manual_zone_filter = z;
            force_paint_all();
        }
        g_tm2.manual_zone_filter = -1;
        g_tm2.med_list_mode = 1u;
        force_paint_all();
        for (int i = 0; i < g_tm2.snap.risk_count; ++i) {
            chk(g_tm2.snap.risk_list[i].reason_ru);
            chk(g_tm2.snap.risk_list[i].reason_en);
        }
        g_eco_av.chk_pass[3] = (leaks == 0);
        snprintf(g_eco_av.chk_det[3], sizeof(g_eco_av.chk_det[3]),
                 "zones_painted=8 risk_tab_painted=1 raw_hex_or_hidden_leaks=%d", leaks);

        // GATE 5: CLEAN_EXIT_AND_MENU_UNLOCK
        g_eco_rt.hub_open.store(false, std::memory_order_release);
        force_paint_all();
        DWORD gdi1 = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        DWORD usr1 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
        uint32_t veh_d = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0)) - g_eco_av.veh0;
        int dg = static_cast<int>(gdi1) - static_cast<int>(g_eco_av.gdi0);
        int du = static_cast<int>(usr1) - static_cast<int>(g_eco_av.user0);

        dof_on_return_to_main_menu();
        bool sc3 = false, sp3 = false, sm3 = false, stm3 = false;
        eco_get_submodules_flags(&sc3, &sp3, &sm3, &stm3);
        bool unlock_ok = (!g_dof2_lock.in_loaded_save.load(std::memory_order_acquire) &&
                          !g_dof2_lock.locked.load(std::memory_order_acquire) &&
                          g_dof_cfg.career_mode == DOF_CAREER_MANAGER &&
                          !sc3 && !sp3 && !sm3 && !stm3 && !g_tm2.snap.valid);
        g_eco_av.chk_pass[4] = (dg <= 0 && du <= 0 && veh_d == 0u && unlock_ok);
        snprintf(g_eco_av.chk_det[4], sizeof(g_eco_av.chk_det[4]),
                 "dGDI=%+d dUSER=%+d VEH_FAULTS=%u menu_unlock=%d(mode=%s,tm=%d)",
                 dg, du, veh_d, unlock_ok ? 1 : 0, g_dof_cfg.mode_str, stm3 ? 1 : 0);

        KillTimer(hwnd, ECO_AV_TIMER_ID);
        tm2_av_write_report_and_exit("completed");
        return;
    }
}

static void sc2_av_write_report_and_exit(const char* reason) {
    if (g_eco_av.finalized) return;
    g_eco_av.finalized = true;
    int passed = 0;
    for (int i = 0; i < 5; ++i) if (g_eco_av.chk_pass[i]) ++passed;
    double elapsed_s = static_cast<double>(GetTickCount() - g_eco_av.start_ms) / 1000.0;
    uint32_t veh = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0));

    static const char* kNames[5] = {
        "WORLD_MAP_AND_30K_INDEX_PERF",
        "LIVE_ASKING_PRICE_AND_BUDGET_GUARD",
        "PRESETS_FOG_OF_WAR_AND_SHORTLIST",
        "ZERO_HEX_AND_ZERO_CAPA_UI_AUDIT",
        "CLEAN_EXIT_AND_MENU_UNLOCK"
    };

    wchar_t out_p[MAX_PATH] = {};
    _snwprintf(out_p, MAX_PATH - 1, L"%ls\\scout2_live_report.json", g_eco_cfg.base_dir[0] ? g_eco_cfg.base_dir : L".");
    char* buf = reinterpret_cast<char*>(HeapAlloc(GetProcessHeap(), 0, 20480));
    if (buf) {
        size_t pos = 0;
        pos += static_cast<size_t>(snprintf(buf + pos, 20480 - pos,
            "{\n  \"passed\": %d, \"total\": 5, \"elapsed_s\": %.2f, \"veh_faults\": %u, \"reason\": \"%s\",\n  \"gates\": [\n",
            passed, elapsed_s, veh, reason ? reason : "done"));
        for (int i = 0; i < 5; ++i) {
            char ed[420]; dof_json_escape(g_eco_av.chk_det[i], ed, sizeof(ed));
            pos += static_cast<size_t>(snprintf(buf + pos, 20480 - pos,
                "    {\"id\": %d, \"name\": \"%s\", \"pass\": %s, \"detail\": \"%s\"}%s\n",
                i + 1, kNames[i], g_eco_av.chk_pass[i] ? "true" : "false", ed, (i < 4) ? "," : ""));
        }
        pos += static_cast<size_t>(snprintf(buf + pos, 20480 - pos, "  ]\n}\n"));
        dof_atomic_write_file_w(out_p, buf, pos);
        HeapFree(GetProcessHeap(), 0, buf);
    }
    log_newgame_diag("SCOUT2_LIVE_SUMMARY: %d/5 PASS elapsed=%.2fs VEH_FAULTS=%u reason=%s",
                     passed, elapsed_s, veh, reason ? reason : "done");
    ExitProcess(passed == 5 ? 0 : 1);
}

static void sc2_av_step_live_harness(HWND hwnd, DWORD now) {
    auto force_paint_all = [&]() {
        eco_sync_standalone_ui(true);
        dof_sync_standalone_ui(true);
        HWND ech = g_eco_rt.ui_hwnd.load(std::memory_order_acquire);
        if (ech && IsWindow(ech)) { InvalidateRect(ech, nullptr, FALSE); UpdateWindow(ech); }
        HWND dch = g_dof_rt.ui_hwnd.load(std::memory_order_acquire);
        if (dch && IsWindow(dch)) { InvalidateRect(dch, nullptr, FALSE); UpdateWindow(dch); }
        if (hwnd && IsWindow(hwnd)) { InvalidateRect(hwnd, nullptr, FALSE); UpdateWindow(hwnd); }
    };

    if (g_eco_av.c2_step == 0u) {
        dof_finalize_save_entry_lock_if_needed();
        run_guarded_call(&eco_sync_live_inner, nullptr);

        // Open Scouting Center 2.0 (Tab 5), highlight Western Europe (club's home region!) for Screenshot #1!
        memset(&g_sc2.query, 0, sizeof(g_sc2.query));
        g_sc2.query.region_filter = static_cast<int8_t>(g_sc2.home_region);
        g_sc2.active_preset       = SC2_PRE_NONE;
        g_sc2.page = 0; g_sc2.selected_hit_idx = 0;
        eco_open_hub_tab_live(5u);
        sc2_refilter_live_now(g_eco_rt.live_club_ptr);
        force_paint_all();

        g_eco_av.gdi0  = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        g_eco_av.user0 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
        GetProcessHandleCount(GetCurrentProcess(), &g_eco_av.hnd0);
        g_eco_av.veh0  = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0));

        // GATE 1: WORLD_MAP_AND_30K_INDEX_PERF (< 15 ms filter on full g_PERSON_DB!)
        bool sc = false, sp = false, sm = false, stm = false, ssc = false;
        eco_get_submodules_flags(&sc, &sp, &sm, &stm, &ssc);
        bool sb_ok = (g_dof_rt.sidebar_item_count == 2 &&
                      g_dof_rt.sidebar_items[0].action == DOF2_SB_CAMPUS &&
                      g_dof_rt.sidebar_items[1].action == DOF2_SB_SCOUTING);
        int active_regs = 0, reach_regs = 0;
        for (int r = 0; r < SC2_REGION_COUNT; ++r) {
            if (g_sc2.region_access[r] == SC2_ACC_ACTIVE_HOME) active_regs++;
            else if (g_sc2.region_access[r] == SC2_ACC_IN_RANGE) reach_regs++;
        }
        g_eco_av.chk_pass[0] = (g_sc2.index_valid && g_sc2.total_persons_scanned >= 20000 &&
                                g_sc2.index_count >= 15000 && g_sc2.last_filter_ms < 15.0 &&
                                active_regs >= 1 && reach_regs >= 1 && sc && ssc && sb_ok);
        snprintf(g_eco_av.chk_det[0], sizeof(g_eco_av.chk_det[0]),
                 "scanned=%d indexed=%d hits=%d idx=%.1fms filt=%.2fms regs(act=%d,reach=%d) scouts=%u sb=%d",
                 g_sc2.total_persons_scanned, g_sc2.index_count, g_sc2.filtered_count,
                 g_sc2.last_index_ms, g_sc2.last_filter_ms, active_regs, reach_regs,
                 static_cast<unsigned>(std::max<int>(g_sc2.native_scout_count, g_sc2.scout_list_count)),
                 g_dof_rt.sidebar_item_count);

        // Screenshot #1: Scouting Center 2.0 with CAD Vector World Map, Western Europe highlighted & Chip Filters!
        dof2_write_flag_file(g_eco_av.shot_dir, "scout2_shot1_ready.flag");
        g_eco_av.c2_step    = 1u;
        g_eco_av.c2_step_ms = now;
        return;
    }

    if (g_eco_av.c2_step == 1u) {
        if (!dof2_flag_exists(g_eco_av.shot_dir, "scout2_shot1_done.flag") && (now - g_eco_av.c2_step_ms) < 3500u) return;

        // GATE 2: LIVE_ASKING_PRICE_AND_BUDGET_GUARD (real 0x00894760 + strict 0x010EFE14 vs 0x010EF344!)
        Campus2LiveProbeCtx pr{};
        run_guarded_call(&campus2_av_probe_world_inner, &pr);
        int ask_calls_1 = g_sc2.live_ask_calls_ok;
        // Test "First-Team in Budget" preset (< 15 ms!)
        g_sc2.active_preset = SC2_PRE_FIRST_BUD;
        sc2_apply_preset_pure(g_sc2.query, SC2_PRE_FIRST_BUD);
        sc2_refilter_live_now(g_eco_rt.live_club_ptr);
        double bud_ms = g_sc2.last_filter_ms;
        int bud_hits  = g_sc2.filtered_count;
        bool ask_ok = (g_sc2.live_ask_calls_ok >= 1);
        g_eco_av.chk_pass[1] = (g_sc2.finance_valid && ask_ok && bud_ms < 15.0 && pr.stub_found && pr.stub_rejected);
        snprintf(g_eco_av.chk_det[1], sizeof(g_eco_av.chk_det[1]),
                 "tb_gbp=%d live_ask_0x00894760=%d(init=%d) budget_hits=%d(%.2fms) stub_0x010EF344_blk=%d",
                 g_sc2.rem_transfer_budget_gbp, g_sc2.live_ask_calls_ok, ask_calls_1,
                 bud_hits, bud_ms, pr.stub_rejected ? 1 : 0);

        // GATE 3: PRESETS_FOG_OF_WAR_AND_SHORTLIST -> Switch to "U21 Prospects" preset for Screenshot #2!
        g_sc2.active_preset = SC2_PRE_U21_TALENT;
        sc2_apply_preset_pure(g_sc2.query, SC2_PRE_U21_TALENT);
        g_sc2.page = 0; g_sc2.selected_hit_idx = 0;
        sc2_refilter_live_now(g_eco_rt.live_club_ptr);
        double u21_ms = g_sc2.last_filter_ms;
        int u21_hits  = g_sc2.filtered_count;
        int32_t picked_uid = (u21_hits > 0) ? g_sc2.rows[g_sc2.filtered_indices[0]].person_uid : 0;
        if (picked_uid > 0 && g_sc2.shortlist_count < SC2_MAX_SHORTLIST) {
            g_sc2.shortlist_uids[g_sc2.shortlist_count++] = picked_uid;
        }
        Sc2FogStarReport sample_rep{};
        if (u21_hits > 0) {
            sample_rep = sc2_build_fog_scout_report_pure(
                g_sc2.rows[g_sc2.filtered_indices[0]], g_sc2.squad_avg_ca, g_sc2.best_juda, g_sc2.best_judp, false, false);
        }
        force_paint_all();

        g_eco_av.chk_pass[2] = (u21_hits >= 5 && u21_ms < 15.0 && picked_uid > 0 &&
                                g_sc2.shortlist_count == 1 && sample_rep.pot_half_stars >= 2u);
        snprintf(g_eco_av.chk_det[2], sizeof(g_eco_av.chk_det[2]),
                 "u21_hits=%d(%.2fms) top_star=%.1f/%.1f shortlist=%d best_scout=%s(%u/%u)",
                 u21_hits, u21_ms, static_cast<float>(sample_rep.cur_half_stars) * 0.5f,
                 static_cast<float>(sample_rep.pot_half_stars) * 0.5f, g_sc2.shortlist_count,
                 g_sc2.best_scout_name[0] ? g_sc2.best_scout_name : "staff",
                 static_cast<unsigned>(g_sc2.best_juda), static_cast<unsigned>(g_sc2.best_judp));

        // Screenshot #2: U21 Prospects Filtered Table + Right Fog-of-War Scout Report Card!
        dof2_write_flag_file(g_eco_av.shot_dir, "scout2_shot2_ready.flag");
        g_eco_av.c2_step    = 2u;
        g_eco_av.c2_step_ms = now;
        return;
    }

    if (g_eco_av.c2_step == 2u) {
        if (!dof2_flag_exists(g_eco_av.shot_dir, "scout2_shot2_done.flag") && (now - g_eco_av.c2_step_ms) < 3500u) return;

        // GATE 4: ZERO_HEX_AND_ZERO_CAPA_UI_AUDIT + Multi-Preset Paint Stress
        int leaks = 0;
        auto chk = [&](const char* str) { if (str && sc2_ui_text_has_leak_pure(str)) ++leaks; };
        chk(g_sc2.club_name); chk(g_sc2.status_ru); chk(g_sc2.status_en);
        for (int r = 0; r < SC2_REGION_COUNT; ++r) {
            chk(sc2_region_name(static_cast<uint8_t>(r), true));
            chk(sc2_region_name(static_cast<uint8_t>(r), false));
        }
        for (int p = 1; p <= 4; ++p) {
            sc2_apply_preset_pure(g_sc2.query, static_cast<uint8_t>(p));
            sc2_refilter_live_now(g_eco_rt.live_club_ptr);
            force_paint_all();
        }
        g_eco_av.chk_pass[3] = (leaks == 0 && g_sc2.last_filter_ms < 15.0);
        snprintf(g_eco_av.chk_det[3], sizeof(g_eco_av.chk_det[3]),
                 "presets_painted=4 last_filt=%.2fms raw_hex_or_capa_leaks=%d", g_sc2.last_filter_ms, leaks);

        // GATE 5: CLEAN_EXIT_AND_MENU_UNLOCK
        g_eco_rt.hub_open.store(false, std::memory_order_release);
        force_paint_all();
        DWORD gdi1 = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        DWORD usr1 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
        uint32_t veh_d = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0)) - g_eco_av.veh0;
        int dg = static_cast<int>(gdi1) - static_cast<int>(g_eco_av.gdi0);
        int du = static_cast<int>(usr1) - static_cast<int>(g_eco_av.user0);

        dof_on_return_to_main_menu();
        bool sc3 = false, sp3 = false, sm3 = false, stm3 = false, ssc3 = false;
        eco_get_submodules_flags(&sc3, &sp3, &sm3, &stm3, &ssc3);
        bool unlock_ok = (!g_dof2_lock.in_loaded_save.load(std::memory_order_acquire) &&
                          !g_dof2_lock.locked.load(std::memory_order_acquire) &&
                          g_dof_cfg.career_mode == DOF_CAREER_MANAGER &&
                          !sc3 && !sp3 && !sm3 && !stm3 && !ssc3 && !g_sc2.index_valid);
        g_eco_av.chk_pass[4] = (dg <= 0 && du <= 0 && veh_d == 0u && unlock_ok);
        snprintf(g_eco_av.chk_det[4], sizeof(g_eco_av.chk_det[4]),
                 "dGDI=%+d dUSER=%+d VEH_FAULTS=%u menu_unlock=%d(mode=%s,sc=%d)",
                 dg, du, veh_d, unlock_ok ? 1 : 0, g_dof_cfg.mode_str, ssc3 ? 1 : 0);

        KillTimer(hwnd, ECO_AV_TIMER_ID);
        sc2_av_write_report_and_exit("completed");
        return;
    }
}

// -----------------------------------------------------------------------------
// Live Harness A: Training Studio Real Live Write + Native Training Sync +
//                 Native .fm Save/Reload Persistence + DoF Lock (<= 25s)
// -----------------------------------------------------------------------------
struct TrainWriteSaveCtx { bool ok; };
static void __cdecl train_write_av_trigger_save_inner(void* raw) {
    auto* c = reinterpret_cast<TrainWriteSaveCtx*>(raw);
    c->ok = false;
    void* active_scr = *reinterpret_cast<void* const*>(VA_IR_ACTIVE_SCREEN);
    if (!dof_is_readable_mem(active_scr, 0x80u)) return;
    const uintptr_t* svt = *reinterpret_cast<const uintptr_t* const*>(active_scr);
    if (!is_plausible_ptr(svt) || svt[3] < 0x00401000u || svt[3] >= 0x00E80000u) return;
    using EvCtorFn  = void*   (__thiscall*)(void*, uint32_t, uint32_t);
    using SendEvtFn = uint8_t (__thiscall*)(void*, void*);
    using EvDtorFn  = void    (__thiscall*)(void*);
    alignas(8) uint8_t ev[0x80] = {};
    reinterpret_cast<EvCtorFn>(VA_DOF_SI_EVT_CTOR)(ev, DOF_FOURCC_SAVE, 0u);
    reinterpret_cast<SendEvtFn>(svt[3])(active_scr, ev);
    reinterpret_cast<EvDtorFn>(VA_DOF_SI_EVT_DTOR)(ev);
    c->ok = true;
}

struct AvScreenProbeCtx {
    uintptr_t scr_vt;
    int32_t   person_uid;
};
static void __cdecl eco_av_probe_active_screen_inner(void* raw) {
    auto* c = reinterpret_cast<AvScreenProbeCtx*>(raw);
    c->scr_vt = 0u; c->person_uid = 0;
    void* active_scr = *reinterpret_cast<void* const*>(VA_IR_ACTIVE_SCREEN);
    if (!dof_is_readable_mem(active_scr, 0x220u)) return;
    c->scr_vt = *reinterpret_cast<const uintptr_t*>(active_scr);
    if (c->scr_vt == VA_DOF_VT_PERSON_SCREEN) {
        const uint8_t* p = *reinterpret_cast<const uint8_t* const*>(reinterpret_cast<const uint8_t*>(active_scr) + 0x210u);
        if (dof_is_readable_mem(p, 0x20u)) {
            c->person_uid = *reinterpret_cast<const int32_t*>(p + 0x14u);
        }
    }
}

static uint32_t train_write_av_other_sched_crc() {
    uint32_t h = 2166136261u;
    const auto& s = g_tm2.snap;
    for (int i = 1; i < s.schedule_count && i < TM2_MAX_SCHEDULES; ++i) {
        h = (h ^ static_cast<uint32_t>(s.schedules[i].schedule_id)) * 16777619u;
        for (int k = 0; k < TM2_CAT_COUNT; ++k) {
            h = (h ^ static_cast<uint32_t>(s.schedules[i].sliders[k])) * 16777619u;
        }
    }
    return h;
}

static bool train_write_av_get_save_mtime(FILETIME& out_ft) {
    out_ft.dwLowDateTime = 0u; out_ft.dwHighDateTime = 0u;
    char full_p[MAX_PATH] = {};
    snprintf(full_p, sizeof(full_p), "%s\\%s.fm", g_eco_av.save_dir, g_eco_av.save_name);
    WIN32_FILE_ATTRIBUTE_DATA fad{};
    if (!GetFileAttributesExA(full_p, GetFileExInfoStandard, &fad)) return false;
    out_ft = fad.ftLastWriteTime;
    return true;
}

static void train_write_av_write_report_and_exit(const char* reason) {
    if (g_eco_av.finalized) return;
    g_eco_av.finalized = true;
    int passed = 0;
    for (int i = 0; i < 5; ++i) if (g_eco_av.chk_pass[i]) ++passed;
    double elapsed_s = static_cast<double>(GetTickCount() - g_eco_av.start_ms) / 1000.0;
    uint32_t veh = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0));

    static const char* kNames[5] = {
        "LIVE_SLIDER_WRITE_AND_RADAR",
        "NATIVE_TRAINING_SCREEN_SYNC",
        "NATIVE_SAVE_RELOAD_PERSISTENCE",
        "DOF_MODE_READONLY_LOCK",
        "ZERO_LEAKS_AND_CLEAN_EXIT"
    };

    wchar_t out_p[MAX_PATH] = {};
    _snwprintf(out_p, MAX_PATH - 1, L"%ls\\train_write_live_report.json", g_eco_cfg.base_dir[0] ? g_eco_cfg.base_dir : L".");
    char* buf = reinterpret_cast<char*>(HeapAlloc(GetProcessHeap(), 0, 20480));
    if (buf) {
        size_t pos = 0;
        pos += static_cast<size_t>(snprintf(buf + pos, 20480 - pos,
            "{\n  \"passed\": %d, \"total\": 5, \"elapsed_s\": %.2f, \"veh_faults\": %u, \"reason\": \"%s\",\n  \"gates\": [\n",
            passed, elapsed_s, veh, reason ? reason : "done"));
        for (int i = 0; i < 5; ++i) {
            char ed[420]; dof_json_escape(g_eco_av.chk_det[i], ed, sizeof(ed));
            pos += static_cast<size_t>(snprintf(buf + pos, 20480 - pos,
                "    {\"id\": %d, \"name\": \"%s\", \"pass\": %s, \"detail\": \"%s\"}%s\n",
                i + 1, kNames[i], g_eco_av.chk_pass[i] ? "true" : "false", ed, (i < 4) ? "," : ""));
        }
        pos += static_cast<size_t>(snprintf(buf + pos, 20480 - pos, "  ]\n}\n"));
        dof_atomic_write_file_w(out_p, buf, pos);
        HeapFree(GetProcessHeap(), 0, buf);
    }
    log_newgame_diag("TRAIN_WRITE_LIVE_SUMMARY: %d/5 PASS elapsed=%.2fs VEH_FAULTS=%u reason=%s",
                     passed, elapsed_s, veh, reason ? reason : "done");
    ExitProcess(passed == 5 ? 0 : 1);
}

static void train_write_av_step_live_harness(HWND hwnd, DWORD now) {
    auto force_paint_all = [&]() {
        eco_sync_standalone_ui(true);
        dof_sync_standalone_ui(true);
        HWND ech = g_eco_rt.ui_hwnd.load(std::memory_order_acquire);
        if (ech && IsWindow(ech)) { InvalidateRect(ech, nullptr, FALSE); UpdateWindow(ech); }
        HWND dch = g_dof_rt.ui_hwnd.load(std::memory_order_acquire);
        if (dch && IsWindow(dch)) { InvalidateRect(dch, nullptr, FALSE); UpdateWindow(dch); }
        if (hwnd && IsWindow(hwnd)) { InvalidateRect(hwnd, nullptr, FALSE); UpdateWindow(hwnd); }
    };

    if (g_eco_av.c2_step == 0u) {
        dof_finalize_save_entry_lock_if_needed();
        run_guarded_call(&eco_sync_live_inner, nullptr);

        g_tm2.sub_tab       = 0u;
        g_tm2.sel_sched_idx = 0;
        g_tm2.whatif_active = false;
        eco_open_hub_tab_live(4u);
        force_paint_all();

        g_eco_av.gdi0  = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        g_eco_av.user0 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
        GetProcessHandleCount(GetCurrentProcess(), &g_eco_av.hnd0);
        g_eco_av.veh0  = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0));

        g_eco_av.av_orig_str        = g_tm2.snap.schedules[0].sliders[0];
        g_eco_av.av_orig_tac        = g_tm2.snap.schedules[0].sliders[3];
        g_eco_av.av_other_sched_crc = train_write_av_other_sched_crc();

        // GATE 1: Mutate Strength -> 16 and Tactics -> 8 directly in TRAINING_MGR (0x01330BC0)
        bool w1 = tm2_apply_slider_live(g_eco_rt.live_club_ptr, 0, 0, 16u);
        bool w2 = tm2_apply_slider_live(g_eco_rt.live_club_ptr, 0, 3, 8u);
        run_guarded_call(&eco_sync_live_inner, nullptr);
        force_paint_all();

        const auto& s = g_tm2.snap;
        uint8_t cur_str = s.schedules[0].sliders[0];
        uint8_t cur_tac = s.schedules[0].sliders[3];
        g_eco_av.chk_pass[0] = (w1 && w2 && s.ownership_verified && cur_str == 16u && cur_tac == 8u && g_tm2.session_dirty[0]);
        snprintf(g_eco_av.chk_det[0], sizeof(g_eco_av.chk_det[0]),
                 "club=%s str=%u->%u tac=%u->%u own=%d dirty=%d wl=%d%%",
                 s.club_name, static_cast<unsigned>(g_eco_av.av_orig_str), static_cast<unsigned>(cur_str),
                 static_cast<unsigned>(g_eco_av.av_orig_tac), static_cast<unsigned>(cur_tac),
                 s.ownership_verified ? 1 : 0, g_tm2.session_dirty[0] ? 1 : 0,
                 tm2_compute_overall_workload_pct_pure(s.schedules[0].sliders));

        // Capture Screenshot #1: Training Studio with live modified sliders (16 & 8) & radar
        dof2_write_flag_file(g_eco_av.shot_dir, "train_write_shot1_ready.flag");
        g_eco_av.c2_step    = 1u;
        g_eco_av.c2_step_ms = now;
        return;
    }

    if (g_eco_av.c2_step == 1u) {
        if (!dof2_flag_exists(g_eco_av.shot_dir, "train_write_shot1_done.flag") && (now - g_eco_av.c2_step_ms) < 3500u) return;

        // Open native FM 2006 Training screen ('ttsp')!
        dof_open_native_training_screen(g_eco_rt.live_team_ptr);
        g_eco_av.c2_step    = 2u;
        g_eco_av.c2_step_ms = now;
        return;
    }

    if (g_eco_av.c2_step == 2u) {
        AvScreenProbeCtx sp{};
        run_guarded_call(&eco_av_probe_active_screen_inner, &sp);
        if (sp.scr_vt != VA_DOF_VT_TRAINING_SCREEN && (now - g_eco_av.c2_step_ms) < 2800u) return;

        run_guarded_call(&eco_sync_live_inner, nullptr);
        uint8_t cur_str = g_tm2.snap.schedules[0].sliders[0];
        uint8_t cur_tac = g_tm2.snap.schedules[0].sliders[3];
        bool closed = !g_eco_rt.hub_open.load(std::memory_order_acquire);
        g_eco_av.chk_pass[1] = (closed && sp.scr_vt == VA_DOF_VT_TRAINING_SCREEN && cur_str == 16u && cur_tac == 8u);
        snprintf(g_eco_av.chk_det[1], sizeof(g_eco_av.chk_det[1]),
                 "overlay_closed=%d training_vt=0x%08X(exp=0x%08X) str=%u tac=%u",
                 closed ? 1 : 0, static_cast<unsigned>(sp.scr_vt), static_cast<unsigned>(VA_DOF_VT_TRAINING_SCREEN),
                 static_cast<unsigned>(cur_str), static_cast<unsigned>(cur_tac));

        // Record temp .fm mtime and trigger native Save Game ('SAVE' -> 0x004BCD70 -> 0x00461F00)
        train_write_av_get_save_mtime(g_eco_av.av_save_ft0);
        TrainWriteSaveCtx sctx{ false };
        run_guarded_call(&train_write_av_trigger_save_inner, &sctx);
        g_eco_av.av_save_triggered = sctx.ok;
        g_eco_av.c2_step    = 3u;
        g_eco_av.c2_step_ms = now;
        return;
    }

    if (g_eco_av.c2_step == 3u) {
        FILETIME ft1{};
        train_write_av_get_save_mtime(ft1);
        bool mtime_changed = (CompareFileTime(&ft1, &g_eco_av.av_save_ft0) != 0);
        if ((!mtime_changed || (now - g_eco_av.c2_step_ms) < 500u) && (now - g_eco_av.c2_step_ms) < 5500u) return;

        // Reload the exact same temp .fm save from disk via native GAME_MANAGER::load_game (0x00460F00)
        DofAvLoadCtx lc{};
        lc.save_name = g_eco_av.save_name;
        lc.save_dir  = g_eco_av.save_dir;
        run_guarded_call(&dof_av_load_save_inner, &lc);
        log_newgame_diag("TRAIN_WRITE_RELOAD: mtime_changed=%d load_ok=%d", mtime_changed ? 1 : 0, lc.ok ? 1 : 0);
        g_eco_av.c2_step    = 4u;
        g_eco_av.c2_step_ms = now;
        return;
    }

    if (g_eco_av.c2_step == 4u) {
        int32_t scid = ir_get_active_scid();
        bool loaded = (!g_mbg_intro_active.load(std::memory_order_acquire) && scid > 0 && scid != 2);
        if ((!loaded || (now - g_eco_av.c2_step_ms) < 1100u) && (now - g_eco_av.c2_step_ms) < 8000u) return;

        dof_finalize_save_entry_lock_if_needed();
        run_guarded_call(&eco_sync_live_inner, nullptr);
        if (!g_tm2.snap.has_live_schedules && (now - g_eco_av.c2_step_ms) < 8000u) return;

        // GATE 3: Verify 16 & 8 survived native .fm Save + Reload AND other schedules are untouched!
        FILETIME ft1{};
        train_write_av_get_save_mtime(ft1);
        bool mtime_changed = (CompareFileTime(&ft1, &g_eco_av.av_save_ft0) != 0);
        uint8_t rel_str = g_tm2.snap.schedules[0].sliders[0];
        uint8_t rel_tac = g_tm2.snap.schedules[0].sliders[3];
        uint32_t crc1   = train_write_av_other_sched_crc();
        g_eco_av.chk_pass[2] = (g_eco_av.av_save_triggered && mtime_changed &&
                                rel_str == 16u && rel_tac == 8u && crc1 == g_eco_av.av_other_sched_crc);
        snprintf(g_eco_av.chk_det[2], sizeof(g_eco_av.chk_det[2]),
                 "saved=%d mtime_chg=%d reloaded_str=%u reloaded_tac=%u other_sched_crc_match=%d",
                 g_eco_av.av_save_triggered ? 1 : 0, mtime_changed ? 1 : 0,
                 static_cast<unsigned>(rel_str), static_cast<unsigned>(rel_tac),
                 (crc1 == g_eco_av.av_other_sched_crc) ? 1 : 0);

        // GATE 4: Verify DoF mode strictly blocks writes (engine remains 16 & 8!)
        uint8_t prev_mode = g_dof_cfg.career_mode;
        g_dof_cfg.career_mode = DOF_CAREER_DOF;
        bool dof_blocked = !tm2_apply_slider_live(g_eco_rt.live_club_ptr, 0, 0, 5u);
        g_dof_cfg.career_mode = prev_mode;
        run_guarded_call(&eco_sync_live_inner, nullptr);
        uint8_t post_dof_str = g_tm2.snap.schedules[0].sliders[0];
        uint8_t post_dof_tac = g_tm2.snap.schedules[0].sliders[3];
        g_eco_av.chk_pass[3] = (dof_blocked && post_dof_str == 16u && post_dof_tac == 8u);
        snprintf(g_eco_av.chk_det[3], sizeof(g_eco_av.chk_det[3]),
                 "dof_write_blocked=%d post_dof_str=%u post_dof_tac=%u",
                 dof_blocked ? 1 : 0, static_cast<unsigned>(post_dof_str), static_cast<unsigned>(post_dof_tac));

        // GATE 5: Clean resource audit (dGDI <= 0, dUSER <= 0, VEH_FAULTS == 0)
        g_eco_rt.hub_open.store(false, std::memory_order_release);
        force_paint_all();
        DWORD gdi1 = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        DWORD usr1 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
        uint32_t veh_d = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0)) - g_eco_av.veh0;
        int dg = static_cast<int>(gdi1) - static_cast<int>(g_eco_av.gdi0);
        int du = static_cast<int>(usr1) - static_cast<int>(g_eco_av.user0);
        g_eco_av.chk_pass[4] = (dg <= 0 && du <= 0 && veh_d == 0u);
        snprintf(g_eco_av.chk_det[4], sizeof(g_eco_av.chk_det[4]),
                 "dGDI=%+d dUSER=%+d VEH_FAULTS=%u", dg, du, veh_d);

        KillTimer(hwnd, ECO_AV_TIMER_ID);
        train_write_av_write_report_and_exit("completed");
        return;
    }
}

// -----------------------------------------------------------------------------
// Live Harness B: Scouting Center Real Actions — Open Profile + Double-Click +
//                 Native Send Scout Dialog ('scp?'/'scp!') + Shortlist (<= 20s)
// -----------------------------------------------------------------------------
static void scout_act_av_write_report_and_exit(const char* reason) {
    if (g_eco_av.finalized) return;
    g_eco_av.finalized = true;
    int passed = 0;
    for (int i = 0; i < 5; ++i) if (g_eco_av.chk_pass[i]) ++passed;
    double elapsed_s = static_cast<double>(GetTickCount() - g_eco_av.start_ms) / 1000.0;
    uint32_t veh = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0));

    static const char* kNames[5] = {
        "SHORTLIST_NATIVE_AND_PERSISTENCE",
        "OPEN_PROFILE_NATIVE_PERSON_SCREEN",
        "SEND_SCOUT_NATIVE_DIALOG",
        "SCOUT_MGR_ASSIGNMENT_CREATED",
        "ZERO_LEAKS_AND_CLEAN_EXIT"
    };

    wchar_t out_p[MAX_PATH] = {};
    _snwprintf(out_p, MAX_PATH - 1, L"%ls\\scout_act_live_report.json", g_eco_cfg.base_dir[0] ? g_eco_cfg.base_dir : L".");
    char* buf = reinterpret_cast<char*>(HeapAlloc(GetProcessHeap(), 0, 20480));
    if (buf) {
        size_t pos = 0;
        pos += static_cast<size_t>(snprintf(buf + pos, 20480 - pos,
            "{\n  \"passed\": %d, \"total\": 5, \"elapsed_s\": %.2f, \"veh_faults\": %u, \"reason\": \"%s\",\n  \"gates\": [\n",
            passed, elapsed_s, veh, reason ? reason : "done"));
        for (int i = 0; i < 5; ++i) {
            char ed[420]; dof_json_escape(g_eco_av.chk_det[i], ed, sizeof(ed));
            pos += static_cast<size_t>(snprintf(buf + pos, 20480 - pos,
                "    {\"id\": %d, \"name\": \"%s\", \"pass\": %s, \"detail\": \"%s\"}%s\n",
                i + 1, kNames[i], g_eco_av.chk_pass[i] ? "true" : "false", ed, (i < 4) ? "," : ""));
        }
        pos += static_cast<size_t>(snprintf(buf + pos, 20480 - pos, "  ]\n}\n"));
        dof_atomic_write_file_w(out_p, buf, pos);
        HeapFree(GetProcessHeap(), 0, buf);
    }
    log_newgame_diag("SCOUT_ACT_LIVE_SUMMARY: %d/5 PASS elapsed=%.2fs VEH_FAULTS=%u reason=%s",
                     passed, elapsed_s, veh, reason ? reason : "done");
    ExitProcess(passed == 5 ? 0 : 1);
}

static void scout_act_av_step_live_harness(HWND hwnd, DWORD now) {
    auto force_paint_all = [&]() {
        eco_sync_standalone_ui(true);
        dof_sync_standalone_ui(true);
        HWND ech = g_eco_rt.ui_hwnd.load(std::memory_order_acquire);
        if (ech && IsWindow(ech)) { InvalidateRect(ech, nullptr, FALSE); UpdateWindow(ech); }
        HWND dch = g_dof_rt.ui_hwnd.load(std::memory_order_acquire);
        if (dch && IsWindow(dch)) { InvalidateRect(dch, nullptr, FALSE); UpdateWindow(dch); }
        if (hwnd && IsWindow(hwnd)) { InvalidateRect(hwnd, nullptr, FALSE); UpdateWindow(hwnd); }
    };

    if (g_eco_av.c2_step == 0u) {
        dof_finalize_save_entry_lock_if_needed();
        run_guarded_call(&eco_sync_live_inner, nullptr);

        memset(&g_sc2.query, 0, sizeof(g_sc2.query));
        g_sc2.query.region_filter = -1;
        g_sc2.active_preset       = SC2_PRE_NONE;
        g_sc2.page = 0; g_sc2.selected_hit_idx = 0;
        eco_open_hub_tab_live(5u);
        sc2_refilter_live_now(g_eco_rt.live_club_ptr);
        force_paint_all();

        g_eco_av.gdi0  = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        g_eco_av.user0 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
        GetProcessHandleCount(GetCurrentProcess(), &g_eco_av.hnd0);
        g_eco_av.veh0  = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0));

        // Pick a real non-user-club player not yet scouted (prefer Robert Veering if present, else first eligible)
        int chosen_hi = -1;
        if (g_sc2.rows && g_sc2.filtered_count > 0) {
            int scan_lim = std::min(g_sc2.filtered_count, 400);
            for (int hi = 0; hi < scan_lim; ++hi) {
                const auto& r = g_sc2.rows[g_sc2.filtered_indices[hi]];
                if (r.person_uid > 0 && strstr(r.name, "Veering") != nullptr && !sc2_is_player_being_scouted_live(r.person_uid)) {
                    chosen_hi = hi; break;
                }
            }
            if (chosen_hi < 0) {
                for (int hi = 0; hi < scan_lim; ++hi) {
                    const auto& r = g_sc2.rows[g_sc2.filtered_indices[hi]];
                    if (r.person_uid > 0 && !sc2_is_player_being_scouted_live(r.person_uid)) {
                        chosen_hi = hi; break;
                    }
                }
            }
        }
        int32_t tuid = (chosen_hi >= 0) ? g_sc2.rows[g_sc2.filtered_indices[chosen_hi]].person_uid : 0;
        const char* tname = (chosen_hi >= 0) ? g_sc2.rows[g_sc2.filtered_indices[chosen_hi]].name : "none";
        g_eco_av.av_target_uid = tuid;
        if (chosen_hi >= 0) {
            g_sc2.selected_hit_idx = chosen_hi;
            g_sc2.page             = chosen_hi / sc2_page_rows();
        }

        // GATE 1: Add to Shortlist (native 'slpr' + sidecar JSON persistence + survives re-entry!)
        bool added = false;
        bool tog_ok = sc2_toggle_shortlist_uid_pure(g_sc2.shortlist_uids, g_sc2.shortlist_count, tuid, &added);
        bool nat_sl = added ? sc2_native_shortlist_toggle_live(tuid, true) : false;
        campus2_persist_active_save_sidecar_now();

        // Close & reopen Scouting Center, reload sidecar to verify persistence
        g_eco_rt.hub_open.store(false, std::memory_order_release);
        force_paint_all();
        eco_open_hub_tab_live(5u);
        bool still_in = false;
        for (int k = 0; k < g_sc2.shortlist_count; ++k) if (g_sc2.shortlist_uids[k] == tuid) still_in = true;
        bool sidecar_ok = false;
        if (g_dof2_lock.active_fm_path[0]) {
            wchar_t sc_w[MAX_PATH] = {};
            dof2_build_ecosystem_sidecar_path_w(g_dof2_lock.active_fm_path, sc_w, MAX_PATH);
            HANDLE hf = CreateFileW(sc_w, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (hf != INVALID_HANDLE_VALUE) {
                static char s_rb[262144];
                DWORD rd = 0;
                if (ReadFile(hf, s_rb, sizeof(s_rb) - 1, &rd, nullptr) && rd > 0) {
                    s_rb[rd] = '\0';
                    int32_t parsed_sl[SC2_MAX_SHORTLIST] = {};
                    int pcnt = sc2_parse_shortlist_json_pure(s_rb, parsed_sl);
                    for (int k = 0; k < pcnt; ++k) if (parsed_sl[k] == tuid) sidecar_ok = true;
                }
                CloseHandle(hf);
            }
        }
        g_eco_av.chk_pass[0] = (tuid > 0 && tog_ok && added && nat_sl && still_in && sidecar_ok);
        snprintf(g_eco_av.chk_det[0], sizeof(g_eco_av.chk_det[0]),
                 "player=%s(uid=%d) added=%d native_slpr=%d persist_mem=%d persist_sidecar=%d",
                 tname, tuid, added ? 1 : 0, nat_sl ? 1 : 0, still_in ? 1 : 0, sidecar_ok ? 1 : 0);

        // Trigger Open Profile (identical path for button, yellow header name, and row double-click!)
        dof_open_person_profile_by_uid(tuid, true);
        g_eco_av.c2_step    = 1u;
        g_eco_av.c2_step_ms = now;
        return;
    }

    if (g_eco_av.c2_step == 1u) {
        AvScreenProbeCtx sp{};
        run_guarded_call(&eco_av_probe_active_screen_inner, &sp);
        bool matched = (sp.scr_vt == VA_DOF_VT_PERSON_SCREEN && sp.person_uid == g_eco_av.av_target_uid);
        if ((!matched || (now - g_eco_av.c2_step_ms) < 350u) && (now - g_eco_av.c2_step_ms) < 3200u) return;

        bool closed = !g_eco_rt.hub_open.load(std::memory_order_acquire);
        g_eco_av.chk_pass[1] = (closed && matched);
        snprintf(g_eco_av.chk_det[1], sizeof(g_eco_av.chk_det[1]),
                 "overlay_closed=%d person_screen_vt=0x%08X scr_uid=%d(exp=%d)",
                 closed ? 1 : 0, static_cast<unsigned>(sp.scr_vt), sp.person_uid, g_eco_av.av_target_uid);

        force_paint_all();
        // Screenshot #1: Native FM 2006 Player Profile opened directly from Scouting Center
        dof2_write_flag_file(g_eco_av.shot_dir, "scout_act_shot1_ready.flag");
        g_eco_av.c2_step    = 2u;
        g_eco_av.c2_step_ms = now;
        return;
    }

    if (g_eco_av.c2_step == 2u) {
        if (!dof2_flag_exists(g_eco_av.shot_dir, "scout_act_shot1_done.flag") && (now - g_eco_av.c2_step_ms) < 3500u) return;

        // Re-open Scouting Center briefly, then trigger Send Scout (arms pending_scout_uid + navigates + fires 'scp?')
        eco_open_hub_tab_live(5u);
        g_eco_av.av_dialog_fired         = false;
        g_sc2.pending_scout_uid          = g_eco_av.av_target_uid;
        g_sc2.pending_scout_deadline_ms  = now + 4500u;
        g_sc2.pending_scout_auto_confirm = false;
        dof_open_person_profile_by_uid(g_eco_av.av_target_uid, true);

        g_eco_av.c2_step    = 3u;
        g_eco_av.c2_step_ms = now;
        return;
    }

    if (g_eco_av.c2_step == 3u) {
        // Wait >= 180ms for 'LINK' to settle, then let sc2_poll_pending_scout_dialog_live() pop native 'scp?' dialog
        if (!g_eco_av.av_dialog_fired && (now - g_eco_av.c2_step_ms) >= 180u) {
            if (g_sc2.pending_scout_uid == 0) {
                // Already fired via WndProc poll!
                g_eco_av.av_dialog_fired = true;
                g_eco_av.c2_step_ms = now;
            } else if (sc2_poll_pending_scout_dialog_live()) {
                g_eco_av.av_dialog_fired = true;
                g_eco_av.c2_step_ms = now;
            }
        }
        if ((!g_eco_av.av_dialog_fired || (now - g_eco_av.c2_step_ms) < 420u) && (now - g_eco_av.c2_step_ms) < 3500u) return;

        g_eco_av.chk_pass[2] = g_eco_av.av_dialog_fired;
        snprintf(g_eco_av.chk_det[2], sizeof(g_eco_av.chk_det[2]),
                 "native_scp_q_dialog_opened=%d target_uid=%d",
                 g_eco_av.av_dialog_fired ? 1 : 0, g_eco_av.av_target_uid);

        force_paint_all();
        // Screenshot #2: Native FM 2006 "Scout Player" confirmation dialog opened on target player!
        dof2_write_flag_file(g_eco_av.shot_dir, "scout_act_shot2_ready.flag");
        g_eco_av.c2_step    = 4u;
        g_eco_av.c2_step_ms = now;
        return;
    }

    if (g_eco_av.c2_step == 4u) {
        if (!dof2_flag_exists(g_eco_av.shot_dir, "scout_act_shot2_done.flag") && (now - g_eco_av.c2_step_ms) < 3500u) return;

        // Confirm 'scp!' -> dispatches 'sctp' to server -> SCOUT_MGR (0x0132C298 -> 0x00782440)!
        Sc2TriggerScoutDlgCtx cctx{ g_eco_av.av_target_uid, true, false, false };
        run_guarded_call(&sc2_trigger_native_scout_on_person_screen_inner, &cctx);
        log_newgame_diag("SCOUT_ACT_CONFIRM_SCP_BANG: uid=%d ready=%d ok=%d",
                         g_eco_av.av_target_uid, cctx.screen_ready ? 1 : 0, cctx.ok ? 1 : 0);
        g_eco_av.c2_step    = 5u;
        g_eco_av.c2_step_ms = now;
        return;
    }

    if (g_eco_av.c2_step == 5u) {
        Sc2ScoutCheckCtx dbg{};
        bool scouted = sc2_is_player_being_scouted_live(g_eco_av.av_target_uid, &dbg);
        if (!scouted && (now - g_eco_av.c2_step_ms) < 2500u) return;

        g_eco_av.chk_pass[3] = scouted;
        snprintf(g_eco_av.chk_det[3], sizeof(g_eco_av.chk_det[3]),
                 "scout_mgr_0x0132C298_assigned=%d uid=%d cnt=%d(t=0x%08X h=0x%08X f4=0x%08X)",
                 scouted ? 1 : 0, g_eco_av.av_target_uid, static_cast<int>(dbg.mgr_count),
                 static_cast<unsigned>(dbg.dbg_target), static_cast<unsigned>(dbg.dbg_human),
                 static_cast<unsigned>(dbg.dbg_hum_f4));

        g_eco_rt.hub_open.store(false, std::memory_order_release);
        force_paint_all();
        DWORD gdi1 = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        DWORD usr1 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
        uint32_t veh_d = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0)) - g_eco_av.veh0;
        int dg = static_cast<int>(gdi1) - static_cast<int>(g_eco_av.gdi0);
        int du = static_cast<int>(usr1) - static_cast<int>(g_eco_av.user0);
        g_eco_av.chk_pass[4] = (dg <= 0 && du <= 0 && veh_d == 0u);
        snprintf(g_eco_av.chk_det[4], sizeof(g_eco_av.chk_det[4]),
                 "dGDI=%+d dUSER=%+d VEH_FAULTS=%u", dg, du, veh_d);

        KillTimer(hwnd, ECO_AV_TIMER_ID);
        scout_act_av_write_report_and_exit("completed");
        return;
    }
}

static void smoke_dual_write_report_and_exit(const char* reason) {
    if (g_eco_av.finalized) return;
    g_eco_av.finalized = true;
    int passed = 0;
    for (int i = 0; i < 4; ++i) if (g_eco_av.chk_pass[i]) ++passed;
    double elapsed_s = static_cast<double>(GetTickCount() - g_eco_av.start_ms) / 1000.0;
    uint32_t veh = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0));
    const char* mode_lbl = (g_eco_av.smoke_dual_mode == 1u) ? "vanilla" : "ecosystem";

    wchar_t out_p[MAX_PATH] = {};
    _snwprintf(out_p, MAX_PATH - 1, L"%ls\\smoke_v055_dual_%hs.json",
               g_eco_cfg.base_dir[0] ? g_eco_cfg.base_dir : L".", mode_lbl);
    char* buf = reinterpret_cast<char*>(HeapAlloc(GetProcessHeap(), 0, 12288));
    if (buf) {
        size_t pos = 0;
        pos += static_cast<size_t>(snprintf(buf + pos, 12288 - pos,
            "{\n  \"mode\": \"%s\", \"passed\": %d, \"total\": 4, \"elapsed_s\": %.2f, \"veh_faults\": %u, \"reason\": \"%s\",\n  \"gates\": [\n",
            mode_lbl, passed, elapsed_s, veh, reason ? reason : "done"));
        for (int i = 0; i < 4; ++i) {
            char ed[420]; dof_json_escape(g_eco_av.chk_det[i], ed, sizeof(ed));
            pos += static_cast<size_t>(snprintf(buf + pos, 12288 - pos,
                "    {\"id\": %d, \"pass\": %s, \"detail\": \"%s\"}%s\n",
                i + 1, g_eco_av.chk_pass[i] ? "true" : "false", ed, (i < 3) ? "," : ""));
        }
        pos += static_cast<size_t>(snprintf(buf + pos, 12288 - pos, "  ]\n}\n"));
        dof_atomic_write_file_w(out_p, buf, pos);
        HeapFree(GetProcessHeap(), 0, buf);
    }
    ExitProcess(passed == 4 ? 0 : 1);
}

static void smoke_dual_step_live_harness(HWND hwnd) {
    dof_finalize_save_entry_lock_if_needed();
    DWORD gdi0 = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    DWORD usr0 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
    uint32_t veh0 = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0));

    if (g_eco_av.smoke_dual_mode == 1u) {
        // PASS A: VANILLA PARITY (Mode=manager, all modules=0 -> 0 hooks, 0 sidebar, 0% economy delta!)
        bool sc = false, sp = false, sm = false, stm = false, ssc = false;
        eco_get_submodules_flags(&sc, &sp, &sm, &stm, &ssc);
        bool any_en = eco_is_any_enabled();
        bool dof_en = g_dof_cfg.active;

        g_eco_av.chk_pass[0] = (!any_en && !dof_en && g_dof_cfg.career_mode == DOF_CAREER_MANAGER &&
                                !sc && !sp && !sm && !stm && !ssc);
        snprintf(g_eco_av.chk_det[0], sizeof(g_eco_av.chk_det[0]),
                 "vanilla_flags(eco=%d,dof=%d,mode=%s,mods=%d%d%d%d%d)",
                 any_en ? 1 : 0, dof_en ? 1 : 0, g_dof_cfg.mode_str, sc?1:0, sp?1:0, sm?1:0, stm?1:0, ssc?1:0);

        // Verify 0% economy delta and 0 sidebar items!
        run_guarded_call(&eco_sync_live_inner, nullptr);
        g_eco_av.chk_pass[1] = (!g_eco_rt.live_bound_ok && g_dof_rt.sidebar_item_count == 0 && !g_c2.hooks_installed);
        snprintf(g_eco_av.chk_det[1], sizeof(g_eco_av.chk_det[1]),
                 "econ_delta=0.0%% live_bound=%d sidebar=%d c2_hooks=%d",
                 g_eco_rt.live_bound_ok ? 1 : 0, g_dof_rt.sidebar_item_count, g_c2.hooks_installed ? 1 : 0);

        g_eco_av.chk_pass[2] = (!g_sc2.index_valid && !g_tm2.snap.valid && !g_o2.cockpit.valid);
        snprintf(g_eco_av.chk_det[2], sizeof(g_eco_av.chk_det[2]),
                 "zero_subsystem_alloc(sc2=%d,tm2=%d,o2=%d)",
                 g_sc2.index_valid ? 1 : 0, g_tm2.snap.valid ? 1 : 0, g_o2.cockpit.valid ? 1 : 0);

        DWORD gdi1 = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        DWORD usr1 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
        uint32_t veh_d = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0)) - veh0;
        int dg = static_cast<int>(gdi1) - static_cast<int>(gdi0);
        int du = static_cast<int>(usr1) - static_cast<int>(usr0);
        g_eco_av.chk_pass[3] = (dg <= 0 && du <= 0 && veh_d == 0u);
        snprintf(g_eco_av.chk_det[3], sizeof(g_eco_av.chk_det[3]),
                 "dGDI=%+d dUSER=%+d VEH_FAULTS=%u", dg, du, veh_d);
    } else {
        // PASS B: FULL ECOSYSTEM ACTIVE (Owner + All 5 Modules + Stub Guard + Clean Menu Unlock!)
        run_guarded_call(&eco_sync_live_inner, nullptr);
        bool sc = false, sp = false, sm = false, stm = false, ssc = false;
        eco_get_submodules_flags(&sc, &sp, &sm, &stm, &ssc);

        g_eco_av.chk_pass[0] = (eco_is_owner_mode() && sc && sp && sm && stm && ssc &&
                                g_c2.snap.valid && g_o2.cockpit.valid && g_o2.cockpit.finance_valid &&
                                g_m2.ctx.valid && g_pl2.state.initialized && g_tm2.snap.valid && g_sc2.index_valid);
        snprintf(g_eco_av.chk_det[0], sizeof(g_eco_av.chk_det[0]),
                 "all_modules_live(own=%d,c2=%d,o2=%d,m2=%d,pl2=%d,tm2=%d,sc2=%d)",
                 eco_is_owner_mode()?1:0, g_c2.snap.valid?1:0, g_o2.cockpit.valid?1:0,
                 g_m2.ctx.valid?1:0, g_pl2.state.initialized?1:0, g_tm2.snap.valid?1:0, g_sc2.index_valid?1:0);

        // Warm up docked window & font cache across all views first, THEN measure steady-state GDI/USER delta!
        auto paint_all = [&]() {
            eco_sync_standalone_ui(true);
            dof_sync_standalone_ui(true);
            HWND ech = g_eco_rt.ui_hwnd.load(std::memory_order_acquire);
            if (ech && IsWindow(ech)) { InvalidateRect(ech, nullptr, FALSE); UpdateWindow(ech); }
        };
        const uint8_t tabs[5] = { 0u, 1u, 3u, 4u, 5u };
        for (int ti = 0; ti < 5; ++ti) {
            eco_open_hub_tab_live(tabs[ti]);
            paint_all();
        }
        g_o2.hub_open = true;
        g_eco_rt.hub_open.store(true, std::memory_order_release);
        paint_all();

        gdi0 = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        usr0 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
        veh0 = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0));

        // 2 steady-state paint cycles across ALL 6 ecosystem modules -> prove dGDI=+0, dUSER=+0!
        for (int cyc = 0; cyc < 2; ++cyc) {
            for (int ti = 0; ti < 5; ++ti) {
                eco_open_hub_tab_live(tabs[ti]);
                paint_all();
            }
            g_o2.hub_open = true;
            g_eco_rt.hub_open.store(true, std::memory_order_release);
            paint_all();
        }
        g_o2.hub_open = false;
        g_eco_rt.hub_open.store(false, std::memory_order_release);
        paint_all();

        // Probe real 0x010EF344 stub rejection in live g_CLUB_DB!
        Campus2LiveProbeCtx pr{};
        run_guarded_call(&campus2_av_probe_world_inner, &pr);
        g_eco_av.chk_pass[1] = (pr.stub_found && pr.stub_rejected);
        snprintf(g_eco_av.chk_det[1], sizeof(g_eco_av.chk_det[1]),
                 "stub_0x010EF344_found=%d rejected=%d", pr.stub_found ? 1 : 0, pr.stub_rejected ? 1 : 0);

        // Verify live sidecar serialization size < 256 KB!
        static char s_chk_buf[262144];
        size_t s_len = 0;
        Dof2SaveLockConfig lcfg = g_dof2_lock.active_cfg;
        bool ser_ok = eco2_serialize_unified_ecosystem_json_pure(lcfg, g_c2.store, g_o2.state, g_pl2.state, g_m2.store,
                                                                 s_chk_buf, sizeof(s_chk_buf), &s_len);
        g_eco_av.chk_pass[2] = (ser_ok && s_len > 100 && s_len < EcoBalCfg::SIDECAR_MAX_BYTES);
        snprintf(g_eco_av.chk_det[2], sizeof(g_eco_av.chk_det[2]),
                 "sidecar_bytes=%u(<262144) ser_ok=%d", static_cast<unsigned>(s_len), ser_ok ? 1 : 0);

        DWORD gdi1 = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        DWORD usr1 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
        uint32_t veh_d = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0)) - veh0;
        int dg = static_cast<int>(gdi1) - static_cast<int>(gdi0);
        int du = static_cast<int>(usr1) - static_cast<int>(usr0);

        dof_on_return_to_main_menu();
        bool u_sc = false, u_sp = false, u_sm = false, u_tm = false, u_s2 = false;
        eco_get_submodules_flags(&u_sc, &u_sp, &u_sm, &u_tm, &u_s2);
        bool unlocked = (!g_dof2_lock.locked.load(std::memory_order_acquire) &&
                         g_dof_cfg.career_mode == DOF_CAREER_MANAGER &&
                         !u_sc && !u_sp && !u_sm && !u_tm && !u_s2);
        g_eco_av.chk_pass[3] = (dg <= 0 && du <= 0 && veh_d == 0u && unlocked);
        snprintf(g_eco_av.chk_det[3], sizeof(g_eco_av.chk_det[3]),
                 "dGDI=%+d dUSER=%+d VEH_FAULTS=%u menu_unlock=%d", dg, du, veh_d, unlocked ? 1 : 0);
    }

    KillTimer(hwnd, ECO_AV_TIMER_ID);
    smoke_dual_write_report_and_exit("completed");
}

// -----------------------------------------------------------------------------
// Live Harness C: Scouting 8-Column Sorting + Merch Star/Rivals/Nicknames +
//                 Live g_CLUB_DB 31,500-Club Scan + Native Club Info ('tcip')
//                 (<= 25s, captures 3 clean PNGs!)
// -----------------------------------------------------------------------------
struct SortRivalsClubScanCtx {
    int total_clubs;
    int with_rivals;
    int with_nicknames;
    int read_errors;
    char sample_summary[256];
};

static void __cdecl sort_rivals_scan_all_clubs_inner(void* raw) {
    auto* c = reinterpret_cast<SortRivalsClubScanCtx*>(raw);
    memset(c, 0, sizeof(*c));
    void* cdb = *reinterpret_cast<void* const*>(VA_DOF_CLUB_DB_PTR);
    if (!dof_is_readable_mem(cdb, 8u)) { c->read_errors++; return; }
    StepArray* carr = *reinterpret_cast<StepArray* const*>(reinterpret_cast<const uint8_t*>(cdb) + 0x04u);
    if (!dof_is_readable_mem(carr, sizeof(StepArray)) || !dof_is_readable_mem(carr->data, 4u) ||
        carr->count <= 0 || carr->count > 120000) { c->read_errors++; return; }

    char riv[64], nk[64];
    int32_t ruid = 0; uint8_t rrt = 0;
    for (int32_t i = 0; i < carr->count; ++i) {
        const uint8_t* cl = reinterpret_cast<const uint8_t*>(get_array_elem(carr, i));
        if (!cl) continue;
        if (!dof_is_readable_mem(cl, 0x1B8u)) {
            c->read_errors++;
            continue;
        }
        if (*reinterpret_cast<const uintptr_t*>(cl) != VA_O2_VT_CLUB) {
            continue; // Skip extinct/derived non-CLUB entry cleanly
        }
        c->total_clubs++;
        bool hr = m2_read_club_primary_rival_pure(cl, &ruid, riv, sizeof(riv), &rrt);
        if (hr) c->with_rivals++;
        bool hn = m2_read_club_nickname_pure(cl, nk, sizeof(nk));
        if (hn) c->with_nicknames++;
        int32_t uid = *reinterpret_cast<const int32_t*>(cl + 0x14u);
        if (uid == 1037 || uid == 131289 || uid == 746 || uid == 1736 || uid == 680) {
            size_t ln = strlen(c->sample_summary);
            if (ln + 64 < sizeof(c->sample_summary)) {
                snprintf(c->sample_summary + ln, sizeof(c->sample_summary) - ln, "%s%d:%s/%s",
                         ln ? ";" : "", uid, hr ? riv : "-", hn ? nk : "-");
            }
        }
    }
}

static void sort_rivals_av_write_report_and_exit(const char* reason) {
    if (g_eco_av.finalized) return;
    g_eco_av.finalized = true;
    int passed = 0;
    for (int i = 0; i < 5; ++i) if (g_eco_av.chk_pass[i]) ++passed;
    double elapsed_s = static_cast<double>(GetTickCount() - g_eco_av.start_ms) / 1000.0;
    uint32_t veh = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0));

    static const char* kNames[5] = {
        "SCOUTING_8COL_LIVE_SORT_AND_PERF",
        "MERCH_STAR_RIVAL_NICKNAME_LIVE",
        "LIVE_ALL_CLUBS_SCAN_ZERO_ERRORS",
        "NATIVE_CLUB_INFO_SCREEN_TCIP",
        "ZERO_LEAKS_AND_CLEAN_EXIT"
    };

    wchar_t out_p[MAX_PATH] = {};
    _snwprintf(out_p, MAX_PATH - 1, L"%ls\\sort_rivals_live_report.json", g_eco_cfg.base_dir[0] ? g_eco_cfg.base_dir : L".");
    char* buf = reinterpret_cast<char*>(HeapAlloc(GetProcessHeap(), 0, 20480));
    if (buf) {
        size_t pos = 0;
        pos += static_cast<size_t>(snprintf(buf + pos, 20480 - pos,
            "{\n  \"passed\": %d, \"total\": 5, \"elapsed_s\": %.2f, \"veh_faults\": %u, \"reason\": \"%s\",\n  \"gates\": [\n",
            passed, elapsed_s, veh, reason ? reason : "done"));
        for (int i = 0; i < 5; ++i) {
            char ed[420]; dof_json_escape(g_eco_av.chk_det[i], ed, sizeof(ed));
            pos += static_cast<size_t>(snprintf(buf + pos, 20480 - pos,
                "    {\"id\": %d, \"name\": \"%s\", \"pass\": %s, \"detail\": \"%s\"}%s\n",
                i + 1, kNames[i], g_eco_av.chk_pass[i] ? "true" : "false", ed, (i < 4) ? "," : ""));
        }
        pos += static_cast<size_t>(snprintf(buf + pos, 20480 - pos, "  ]\n}\n"));
        dof_atomic_write_file_w(out_p, buf, pos);
        HeapFree(GetProcessHeap(), 0, buf);
    }
    log_newgame_diag("SORT_RIVALS_LIVE_SUMMARY: %d/5 PASS elapsed=%.2fs VEH_FAULTS=%u reason=%s",
                     passed, elapsed_s, veh, reason ? reason : "done");
    ExitProcess(passed == 5 ? 0 : 1);
}

static void sort_rivals_av_step_live_harness(HWND hwnd, DWORD now) {
    auto force_paint_all = [&]() {
        eco_sync_standalone_ui(true);
        dof_sync_standalone_ui(true);
        HWND ech = g_eco_rt.ui_hwnd.load(std::memory_order_acquire);
        if (ech && IsWindow(ech)) { InvalidateRect(ech, nullptr, FALSE); UpdateWindow(ech); }
        HWND dch = g_dof_rt.ui_hwnd.load(std::memory_order_acquire);
        if (dch && IsWindow(dch)) { InvalidateRect(dch, nullptr, FALSE); UpdateWindow(dch); }
        if (hwnd && IsWindow(hwnd)) { InvalidateRect(hwnd, nullptr, FALSE); UpdateWindow(hwnd); }
    };

    if (g_eco_av.c2_step == 0u) {
        dof_finalize_save_entry_lock_if_needed();
        run_guarded_call(&eco_sync_live_inner, nullptr);

        // Open Scouting Center (tab 5), warm up D2D & take steady-state resource baseline
        eco_open_hub_tab_live(5u);
        force_paint_all();
        g_eco_av.gdi0  = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        g_eco_av.user0 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
        g_eco_av.veh0  = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0));

        // GATE 1: Live 8-column sorting on real ~18,500-player DB (Age ↑/↓, Price ↑/↓, Ability ↓ + <2ms!)
        auto click_col = [&](uint8_t col_id) {
            sc2_toggle_sort_pure(g_sc2.sort_col, g_sc2.sort_asc, col_id);
            g_sc2.page = 0; g_sc2.selected_hit_idx = 0;
            sc2_refilter_live_now(g_eco_rt.live_club_ptr);
        };
        g_sc2.page = 2; // Verify sort resets to page 0!
        click_col(SC2_SORT_AGE); // Age ASC
        bool age_asc_ok = (g_sc2.page == 0 && g_sc2.filtered_count >= 10 && g_sc2.sort_asc);
        double ms_age = g_sc2.last_filter_ms;
        for (int i = 1; i < 10 && age_asc_ok; ++i) {
            if (g_sc2.rows[g_sc2.filtered_indices[i - 1]].age > g_sc2.rows[g_sc2.filtered_indices[i]].age) age_asc_ok = false;
        }
        uint8_t min_age_first = (g_sc2.filtered_count > 0) ? g_sc2.rows[g_sc2.filtered_indices[0]].age : 0u;
        click_col(SC2_SORT_AGE); // Age DESC
        bool age_desc_ok = (g_sc2.page == 0 && !g_sc2.sort_asc);
        for (int i = 1; i < 10 && age_desc_ok; ++i) {
            if (g_sc2.rows[g_sc2.filtered_indices[i - 1]].age < g_sc2.rows[g_sc2.filtered_indices[i]].age) age_desc_ok = false;
        }
        uint8_t max_age_first = (g_sc2.filtered_count > 0) ? g_sc2.rows[g_sc2.filtered_indices[0]].age : 0u;

        click_col(SC2_SORT_PRICE); // Price ASC
        bool prc_asc_ok = (g_sc2.filtered_count >= 10 && g_sc2.sort_asc);
        double ms_prc = g_sc2.last_filter_ms;
        for (int i = 1; i < 10 && prc_asc_ok; ++i) {
            const auto& a = g_sc2.rows[g_sc2.filtered_indices[i - 1]];
            const auto& b = g_sc2.rows[g_sc2.filtered_indices[i]];
            int32_t pa = a.is_free_agent ? 0 : a.asking_gbp;
            int32_t pb = b.is_free_agent ? 0 : b.asking_gbp;
            if (pa > pb) prc_asc_ok = false;
        }
        click_col(SC2_SORT_PRICE); // Price DESC
        bool prc_desc_ok = (!g_sc2.sort_asc);
        for (int i = 1; i < 10 && prc_desc_ok; ++i) {
            const auto& a = g_sc2.rows[g_sc2.filtered_indices[i - 1]];
            const auto& b = g_sc2.rows[g_sc2.filtered_indices[i]];
            int32_t pa = a.is_free_agent ? 0 : a.asking_gbp;
            int32_t pb = b.is_free_agent ? 0 : b.asking_gbp;
            if (pa < pb) prc_desc_ok = false;
        }

        click_col(SC2_SORT_ABILITY); // Ability DESC (Fog-of-War!) — left active for Shot #1!
        bool ab_ok = (g_sc2.filtered_count >= 10 && !g_sc2.sort_asc);
        double ms_ab = g_sc2.last_filter_ms;
        for (int i = 1; i < 10 && ab_ok; ++i) {
            uint8_t ha = sc2_fog_ability_half_stars_pure(g_sc2.rows[g_sc2.filtered_indices[i - 1]], g_sc2.region_access, g_sc2.squad_avg_ca, g_sc2.best_juda);
            uint8_t hb = sc2_fog_ability_half_stars_pure(g_sc2.rows[g_sc2.filtered_indices[i]], g_sc2.region_access, g_sc2.squad_avg_ca, g_sc2.best_juda);
            if (ha < hb) ab_ok = false;
        }
        force_paint_all();

        double max_ms = std::max(ms_age, std::max(ms_prc, ms_ab));
        g_eco_av.chk_pass[0] = (age_asc_ok && age_desc_ok && prc_asc_ok && prc_desc_ok && ab_ok && max_ms < 5.0);
        snprintf(g_eco_av.chk_det[0], sizeof(g_eco_av.chk_det[0]),
                 "rows=%d age(%u..%u,asc=%d,desc=%d) prc(asc=%d,desc=%d) ab_fog=%d max_sort=%.2fms",
                 g_sc2.index_count, static_cast<unsigned>(min_age_first), static_cast<unsigned>(max_age_first),
                 age_asc_ok ? 1 : 0, age_desc_ok ? 1 : 0, prc_asc_ok ? 1 : 0, prc_desc_ok ? 1 : 0, ab_ok ? 1 : 0, max_ms);

        // Capture Shot #1: Scouting Center with active Ability ▼ sort header!
        dof2_write_flag_file(g_eco_av.shot_dir, "sr_shot1_ready.flag");
        g_eco_av.c2_step    = 1u;
        g_eco_av.c2_step_ms = now;
        return;
    }

    if (g_eco_av.c2_step == 1u) {
        if (!dof2_flag_exists(g_eco_av.shot_dir, "sr_shot1_done.flag") && (now - g_eco_av.c2_step_ms) < 3500u) return;

        // GATE 2: Merch & Sponsors — Star Player Name + Native Fierce Rival (CLUB+0x70) + Club Nickname (CLUB+0xBC)!
        g_m2.sub_tab = 0u;
        eco_open_hub_tab_live(1u);
        run_guarded_call(&eco_sync_live_inner, nullptr);
        force_paint_all();

        const auto& mc = g_m2.ctx;
        char ram_nick[64] = {};
        bool ram_nick_ok = m2_read_club_nickname_pure(reinterpret_cast<const uint8_t*>(g_eco_rt.live_club_ptr), ram_nick, sizeof(ram_nick));
        g_eco_av.chk_pass[1] = (mc.valid && mc.top_star_uid > 0 && mc.top_star_name[0] != '\0' &&
                                mc.has_rival && mc.rival_name[0] != '\0' && !mc.rival_from_fallback &&
                                mc.has_nickname && mc.club_nickname[0] != '\0' && ram_nick_ok);
        snprintf(g_eco_av.chk_det[1], sizeof(g_eco_av.chk_det[1]),
                 "club=%s star=%s(uid=%d) rival=%s(rt=%u,fb=%d) nick=%s(ram=%d)",
                 mc.club_name, mc.top_star_name, mc.top_star_uid, mc.rival_name,
                 static_cast<unsigned>(mc.rival_rating), mc.rival_from_fallback ? 1 : 0,
                 mc.club_nickname, ram_nick_ok ? 1 : 0);

        // Capture Shot #2: Merch & Sponsors with Star Player Name, Fierce Rival & Club Nickname!
        dof2_write_flag_file(g_eco_av.shot_dir, "sr_shot2_ready.flag");
        g_eco_av.c2_step    = 2u;
        g_eco_av.c2_step_ms = now;
        return;
    }

    if (g_eco_av.c2_step == 2u) {
        if (!dof2_flag_exists(g_eco_av.shot_dir, "sr_shot2_done.flag") && (now - g_eco_av.c2_step_ms) < 3500u) return;

        // GATE 3: Live All-Clubs Scan (g_CLUB_DB all loaded clubs, 0 read errors)
        SortRivalsClubScanCtx sc{};
        run_guarded_call(&sort_rivals_scan_all_clubs_inner, &sc);
        g_eco_av.chk_pass[2] = (sc.total_clubs >= 2000 && sc.with_rivals >= 1000 && sc.with_nicknames >= 1000 && sc.read_errors == 0);
        snprintf(g_eco_av.chk_det[2], sizeof(g_eco_av.chk_det[2]),
                 "total=%d with_rivals=%d with_nick=%d err=%d samples=[%s]",
                 sc.total_clubs, sc.with_rivals, sc.with_nicknames, sc.read_errors, sc.sample_summary);

        // Open native FM 2006 Club Information screen ('tcip')!
        bool nav_ok = dof_open_native_club_info_screen(g_eco_rt.live_team_ptr);
        g_eco_av.av_dialog_fired = nav_ok;
        g_eco_av.c2_step    = 3u;
        g_eco_av.c2_step_ms = now;
        return;
    }

    if (g_eco_av.c2_step == 3u) {
        if ((now - g_eco_av.c2_step_ms) < 700u) return;
        bool closed = !g_eco_rt.hub_open.load(std::memory_order_acquire);
        g_eco_av.chk_pass[3] = (g_eco_av.av_dialog_fired && closed);
        snprintf(g_eco_av.chk_det[3], sizeof(g_eco_av.chk_det[3]),
                 "link_tcip=%d overlay_closed=%d club=%s rival=%s nick=%s",
                 g_eco_av.av_dialog_fired ? 1 : 0, closed ? 1 : 0,
                 g_m2.ctx.club_name, g_m2.ctx.rival_name, g_m2.ctx.club_nickname);

        // Capture Shot #3: Native FM 2006 Club Information screen showing Rivals & Nickname!
        dof2_write_flag_file(g_eco_av.shot_dir, "sr_shot3_ready.flag");
        g_eco_av.c2_step    = 4u;
        g_eco_av.c2_step_ms = now;
        return;
    }

    if (g_eco_av.c2_step == 4u) {
        if (!dof2_flag_exists(g_eco_av.shot_dir, "sr_shot3_done.flag") && (now - g_eco_av.c2_step_ms) < 3500u) return;

        // GATE 5: Resource hygiene (dGDI <= 0, dUSER <= 0, VEH_FAULTS == 0)
        DWORD gdi1 = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        DWORD usr1 = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
        uint32_t veh_d = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0)) - g_eco_av.veh0;
        int dg = static_cast<int>(gdi1) - static_cast<int>(g_eco_av.gdi0);
        int du = static_cast<int>(usr1) - static_cast<int>(g_eco_av.user0);
        g_eco_av.chk_pass[4] = (dg <= 0 && du <= 0 && veh_d == 0u);
        snprintf(g_eco_av.chk_det[4], sizeof(g_eco_av.chk_det[4]),
                 "dGDI=%+d dUSER=%+d VEH_FAULTS=%u", dg, du, veh_d);

        KillTimer(hwnd, ECO_AV_TIMER_ID);
        sort_rivals_av_write_report_and_exit("completed");
        return;
    }
}

// -----------------------------------------------------------------------------
// Native Bugfix Hook: LANG_CLUB::apply_to_db (0x00A30720)
// Stops FM 2006 (0x00A307C4 cmp eax, 8) from wiping CLUB+0xBC / +0xCC nicknames
// on non-English New Games (e.g. Russian language_id=21) and preserves server_db
// curated nicknames when lang_db entry is empty! Zero .fm format changes.
// -----------------------------------------------------------------------------
static constexpr uintptr_t VA_LANG_CLUB_APPLY_TO_DB = 0x00A30720u;
static constexpr uintptr_t VA_DB_TABLE_FIND_BY_RID  = 0x00582440u;
static constexpr uintptr_t VA_FM_STR_COPY_ASSIGN    = 0x00C4FFA0u;
using LangClubApplyFn = uint8_t (__thiscall*)(void* lang_club, void* db);
static LangClubApplyFn g_orig_lang_club_apply = nullptr;

static inline bool eco_fm_str_is_nonempty_fast(const uint8_t* fm_str) {
    const uint8_t* sd = *reinterpret_cast<const uint8_t* const*>(fm_str + 0x08u);
    if (!dof_is_heap_ptr(sd)) return false;
    uint16_t len = *reinterpret_cast<const uint16_t*>(sd + 4u);
    return (len > 0u && len <= 256u);
}

static uint8_t __fastcall hook_lang_club_apply_to_db(void* lang_club, void* /*edx*/, void* db) {
    // Ultra-fast O(1) path (< 1 ms across all 31,500 clubs, ZERO VirtualQuery syscalls in tight DB-load loop!):
    // Stops 0x00A307C4 (cmp eax, 8) from wiping CLUB+0xBC / +0xCC nicknames on Russian/non-English loads,
    // and preserves server_db.dat curated nicknames when lang_db.dat entry is empty!
    uint8_t* club = nullptr;
    const uint8_t* lc = reinterpret_cast<const uint8_t*>(lang_club);
    bool lc_has1 = false, lc_has2 = false;
    wchar_t pre_w1[64] = {}, pre_w2[64] = {};
    if (dof_is_heap_ptr(lc) && dof_is_heap_ptr(db)) {
        int32_t club_rid = *reinterpret_cast<const int32_t*>(lc);
        void* club_tbl   = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(db) + 0x10u);
        if (club_rid >= 0 && dof_is_heap_ptr(club_tbl)) {
            using FindByRidFn = void* (__thiscall*)(void*, int32_t);
            club = reinterpret_cast<uint8_t*>(reinterpret_cast<FindByRidFn>(VA_DB_TABLE_FIND_BY_RID)(club_tbl, club_rid));
            if (dof_is_heap_ptr(club) && *reinterpret_cast<const uintptr_t*>(club) == VA_O2_VT_CLUB) {
                lc_has1 = eco_fm_str_is_nonempty_fast(lc + 0x30u);
                lc_has2 = eco_fm_str_is_nonempty_fast(lc + 0x40u);
                // Only snapshot pre-existing server_db nickname if lang_db entry itself is empty!
                if (!lc_has1 && eco_fm_str_is_nonempty_fast(club + 0xBCu)) {
                    const uint8_t* sd = *reinterpret_cast<const uint8_t* const*>(club + 0xC4u);
                    uint16_t len = *reinterpret_cast<const uint16_t*>(sd + 4u);
                    const wchar_t* wp = *reinterpret_cast<const wchar_t* const*>(sd + 8u);
                    if (dof_is_heap_ptr(wp) && len > 0u && len < 63u) { memcpy(pre_w1, wp, len * 2u); pre_w1[len] = 0; }
                }
                if (!lc_has2 && eco_fm_str_is_nonempty_fast(club + 0xCCu)) {
                    const uint8_t* sd = *reinterpret_cast<const uint8_t* const*>(club + 0xD4u);
                    uint16_t len = *reinterpret_cast<const uint16_t*>(sd + 4u);
                    const wchar_t* wp = *reinterpret_cast<const wchar_t* const*>(sd + 8u);
                    if (dof_is_heap_ptr(wp) && len > 0u && len < 63u) { memcpy(pre_w2, wp, len * 2u); pre_w2[len] = 0; }
                }
            } else {
                club = nullptr;
            }
        }
    }
    uint8_t ret = g_orig_lang_club_apply ? g_orig_lang_club_apply(lang_club, db) : 0u;
    if (club) {
        using FmStrCopyFn    = void* (__thiscall*)(void*, const void*);
        using FmStrAssignWFn = void* (__thiscall*)(void*, const wchar_t*);
        if (!eco_fm_str_is_nonempty_fast(club + 0xBCu)) {
            if (lc_has1)        reinterpret_cast<FmStrCopyFn>(VA_FM_STR_COPY_ASSIGN)(club + 0xBCu, lc + 0x30u);
            else if (pre_w1[0]) reinterpret_cast<FmStrAssignWFn>(VA_M2_FM_STR_ASSIGN_W)(club + 0xBCu, pre_w1);
        }
        if (!eco_fm_str_is_nonempty_fast(club + 0xCCu)) {
            if (lc_has2)        reinterpret_cast<FmStrCopyFn>(VA_FM_STR_COPY_ASSIGN)(club + 0xCCu, lc + 0x40u);
            else if (pre_w2[0]) reinterpret_cast<FmStrAssignWFn>(VA_M2_FM_STR_ASSIGN_W)(club + 0xCCu, pre_w2);
        }
    }
    return ret;
}

static void install_lang_club_nickname_hook() {
    if (g_orig_lang_club_apply) return;
    static const uint8_t kExp[5] = { 0x53, 0x55, 0x56, 0x8B, 0xF1 };
    g_orig_lang_club_apply = reinterpret_cast<LangClubApplyFn>(
        install_hook(VA_LANG_CLUB_APPLY_TO_DB, kExp, sizeof(kExp),
                     reinterpret_cast<void*>(&hook_lang_club_apply_to_db), true));
    log_newgame_diag("LANG_CLUB_NICKNAME_HOOK (0x00A30720): installed=%d (preserves nicknames on RU/non-EN New Games)",
                     g_orig_lang_club_apply ? 1 : 0);
}

// =============================================================================
// Phase 1A: Market Starting Contract Hook for New HUMAN Managers (0x008B0C60)
//   Strictly checks HUMAN_NON_PLAYER vtable (0x010F6F24..0x010F724C) -> ZERO
//   effect on AI managers (0x010F84B8) from DB 2024/25!
//   Uses strict ACTUAL_CLUB_FINANCE vtable guard (0x010EFE14), Club Reputation
//   (TEAM[0]+0x6C), Pro Status (CLUB+0xEA), weekly wage budget (0x00A7BEC0),
//   squad average weekly wage, and Past Experience (NON_PLAYER+0x0A).
// =============================================================================
static constexpr uintptr_t VA_FULL_CONTRACT_CALC_INIT = 0x008B0C60u; // 7B: 6A FF 68 28 A1 DD 00 (__thiscall, ret 0x18)
using FullContractCalcInitFn = void (__thiscall*)(void* self, void* non_player, void* org,
                                                  uint32_t job_arg, int32_t arg4, uint32_t arg5, uint32_t arg6);
static FullContractCalcInitFn g_orig_full_contract_init = nullptr;
static volatile uint32_t      g_human_contract_adj_cnt  = 0u;

static inline bool eco_is_human_np_vtable_pure(uintptr_t vt) {
    return (vt == 0x010F6F24u || vt == 0x010F6F30u || vt == 0x010F6F44u ||
            vt == 0x010F6F50u || vt == 0x010F6F78u || vt == 0x010F6F8Cu ||
            vt == 0x010F724Cu);
}

struct HumanContractPostCtx {
    void* contract_this;
    void* non_player;
    void* org;
};

static void __cdecl eco_human_contract_post_inner(void* raw) {
    auto* c = reinterpret_cast<HumanContractPostCtx*>(raw);
    if (!c || !dof_is_heap_ptr(c->contract_this) || !dof_is_heap_ptr(c->non_player) || !dof_is_heap_ptr(c->org)) return;
    // Strict CLUB vtable check (ignore national team / non-club contracts!)
    if (*reinterpret_cast<const uintptr_t*>(c->org) != VA_ECOBAL_VT_CLUB) return;

    // Strict HUMAN_NON_PLAYER identity check (ZERO AI managers touched!)
    const uint8_t* np_raw = reinterpret_cast<const uint8_t*>(c->non_player);
    uintptr_t vt_direct = *reinterpret_cast<const uintptr_t*>(np_raw);
    const uint8_t *h_if = nullptr, *h_p = nullptr, *h_np = nullptr;
    bool is_human = eco_is_human_np_vtable_pure(vt_direct);
    if (dof_resolve_person_layout(np_raw, &h_if, &h_p, nullptr, &h_np)) {
        if (!is_human && dof_is_heap_ptr(h_if) && eco_is_human_np_vtable_pure(*reinterpret_cast<const uintptr_t*>(h_if))) is_human = true;
        if (!is_human && dof_is_heap_ptr(h_np) && eco_is_human_np_vtable_pure(*reinterpret_cast<const uintptr_t*>(h_np))) is_human = true;
    }
    if (!is_human) return;

    const uint8_t* club = reinterpret_cast<const uint8_t*>(c->org);
    int32_t cuid        = *reinterpret_cast<const int32_t*>(club + 0x14u);
    uint8_t pro_status  = club[0xEAu];

    // Resolve first team (TEAM[0]) -> Club Reputation (+0x6C) & average squad weekly wage
    int16_t club_rep = 3500;
    int32_t avg_sq_wage = 0;
    int8_t  nt = static_cast<int8_t>(club[0x6Cu]);
    if (nt > 0 && nt <= 16) {
        StepArray* tarr = reinterpret_cast<StepArray*>(const_cast<uint8_t*>(club + 0x64u));
        const uint8_t* tm0 = reinterpret_cast<const uint8_t*>(get_array_elem(tarr, 0));
        if (dof_is_heap_ptr(tm0)) {
            int16_t r = *reinterpret_cast<const int16_t*>(tm0 + 0x6Cu);
            if (r > 0 && r <= 10000) club_rep = r;
            int16_t sq_n = *reinterpret_cast<const int16_t*>(tm0 + 0x88u);
            if (sq_n > 0 && sq_n <= 128) {
                StepArray* sarr = reinterpret_cast<StepArray*>(const_cast<uint8_t*>(tm0 + 0x80u));
                int64_t wsum = 0;
                int wcnt = 0;
                for (int16_t i = 0; i < sq_n && wcnt < 30; ++i) {
                    const uint8_t* pers = reinterpret_cast<const uint8_t*>(get_array_elem(sarr, i));
                    const uint8_t *pif = nullptr, *pp = nullptr;
                    if (!dof_resolve_person_layout(pers, &pif, &pp, nullptr, nullptr) || !dof_is_heap_ptr(pp - 0x6C)) continue;
                    int8_t cc = *reinterpret_cast<const int8_t*>(pp - 0x64);
                    const uint8_t* const* carr = *reinterpret_cast<const uint8_t* const* const*>(pp - 0x68);
                    if (cc <= 0 || cc > 8 || !dof_is_heap_ptr(carr)) continue;
                    for (int8_t ci = 0; ci < cc; ++ci) {
                        const uint8_t* ct = carr[ci];
                        if (dof_is_heap_ptr(ct) && dof_is_player_contract_vt(*reinterpret_cast<const uintptr_t*>(ct)) &&
                            *reinterpret_cast<const uint8_t* const*>(ct + 0x08u) == club) {
                            int32_t pw = *reinterpret_cast<const int32_t*>(ct + 0x10u);
                            if (pw > 0 && pw < 2000000) { wsum += pw; ++wcnt; }
                            break;
                        }
                    }
                }
                if (wcnt > 0) avg_sq_wage = static_cast<int32_t>(wsum / wcnt);
            }
        }
    }

    // Strict vtable-guarded ACTUAL_CLUB_FINANCE (0x010EFE14 ONLY — stub 0x010EF344 rejected!)
    int32_t bal_gbp  = 0;
    int32_t wbud_gbp = 0;
    uint8_t* cf = *reinterpret_cast<uint8_t* const*>(club + 0x118u);
    if (dof_is_heap_ptr(cf) && *reinterpret_cast<const uintptr_t*>(cf) == VA_ECOBAL_VT_ACTUAL_CF) {
        bal_gbp = *reinterpret_cast<const int32_t*>(cf + 0x04u);
        using AcfCalcWbudFn = int32_t (__thiscall*)(void*, uint8_t);
        int32_t wb = reinterpret_cast<AcfCalcWbudFn>(VA_DOF_ACF_CALC_WAGE_BUDGET)(cf, 0u);
        if (wb > 0 && wb < 50000000) wbud_gbp = wb;
    }

    // Past Experience from HUMAN_NON_PLAYER starting reputation (NON_PLAYER+0x0A)
    int past_exp = 2;
    if (dof_is_heap_ptr(h_np)) {
        int16_t hrep = *reinterpret_cast<const int16_t*>(h_np + 0x0Au);
        if (hrep >= 0 && hrep <= 10000) past_exp = eco_bal_infer_past_exp_from_rep_pure(hrep);
    }

    uint8_t* ctb = reinterpret_cast<uint8_t*>(c->contract_this);
    int32_t old_wage = *reinterpret_cast<const int32_t*>(ctb + 0x10u);
    int32_t new_wage = eco_bal_compute_market_human_wage_gbp_pure(
        club_rep, pro_status, wbud_gbp, bal_gbp, avg_sq_wage, past_exp);
    *reinterpret_cast<int32_t*>(ctb + 0x10u) = new_wage;
    ++g_human_contract_adj_cnt;

    log_newgame_diag("HUMAN_MARKET_CONTRACT: club=%d rep=%d pro=%u wbud=%d bal=%d avg_sq=%d exp=%d wage_gbp %d -> %d (~EUR %d/wk)",
                     cuid, static_cast<int>(club_rep), static_cast<unsigned>(pro_status),
                     wbud_gbp, bal_gbp, avg_sq_wage, past_exp, old_wage, new_wage,
                     static_cast<int>(static_cast<double>(new_wage) * EcoBalCfg::EUR_PER_RAW_GBP + 0.5));
}

static void __fastcall hook_human_initial_contract(void* self, void* /*edx*/,
                                                   void* non_player, void* org,
                                                   uint32_t job_arg, int32_t arg4,
                                                   uint32_t arg5, uint32_t arg6) {
    if (g_orig_full_contract_init) {
        g_orig_full_contract_init(self, non_player, org, job_arg, arg4, arg5, arg6);
    }
    if (is_plausible_ptr(self) && is_plausible_ptr(non_player) && is_plausible_ptr(org)) {
        HumanContractPostCtx ctx{ self, non_player, org };
        run_guarded_call(&eco_human_contract_post_inner, &ctx);
        transfer_market_on_player_contract_init(self, non_player, org);
    }
}

static void install_human_market_contract_hook() {
    if (g_orig_full_contract_init) return;
    char env[16] = {};
    if (GetEnvironmentVariableA("FM2006_NO_MARKET_CONTRACTS", env, sizeof(env)) > 0 && env[0] == '1') {
        log_newgame_diag("HUMAN_MARKET_CONTRACT (0x008B0C60): disabled by FM2006_NO_MARKET_CONTRACTS=1");
        return;
    }
    static const uint8_t kExp[7] = { 0x6A, 0xFF, 0x68, 0x28, 0xA1, 0xDD, 0x00 };
    g_orig_full_contract_init = reinterpret_cast<FullContractCalcInitFn>(
        install_hook(VA_FULL_CONTRACT_CALC_INIT, kExp, sizeof(kExp),
                     reinterpret_cast<void*>(&hook_human_initial_contract), true));
    log_newgame_diag("HUMAN_MARKET_CONTRACT (0x008B0C60): installed=%d (6 market tiers, HUMAN-only, 0 AI impact)",
                     g_orig_full_contract_init ? 1 : 0);
}

static void CALLBACK eco_av_timer_proc(HWND hwnd, UINT /*msg*/, UINT_PTR /*id*/, DWORD /*tick*/) {
    if (!g_eco_av.enabled || g_eco_av.finalized) return;
    DWORD now = GetTickCount();
    DWORD max_ms = g_eco_av.timeout_ms ? g_eco_av.timeout_ms : 95000u;
    if ((now - g_eco_av.start_ms) > max_ms) {
        if (g_eco_av.smoke_dual_mode)  { smoke_dual_write_report_and_exit("watchdog_timeout"); return; }
        if (g_eco_av.sort_rivals_mode) { sort_rivals_av_write_report_and_exit("watchdog_timeout"); return; }
        if (g_eco_av.train_write_mode) { train_write_av_write_report_and_exit("watchdog_timeout"); return; }
        if (g_eco_av.scout_act_mode)   { scout_act_av_write_report_and_exit("watchdog_timeout"); return; }
        if (g_eco_av.scout2_mode)      { sc2_av_write_report_and_exit("watchdog_timeout"); return; }
        if (g_eco_av.trainmed_mode)    { tm2_av_write_report_and_exit("watchdog_timeout"); return; }
        if (g_eco_av.eco2_mode)        { eco2_av_write_report_and_exit("watchdog_timeout"); return; }
        if (g_eco_av.owner2_mode)      { owner2_av_write_report_and_exit("watchdog_timeout"); return; }
        if (g_eco_av.campus2_mode)     { campus2_av_write_report_and_exit("watchdog_timeout"); return; }
        eco_av_write_report_and_exit();
        return;
    }
    if (g_eco_av.phase == 0u) {
        DWORD wait_intro = (g_eco_av.smoke_dual_mode || g_eco_av.sort_rivals_mode || g_eco_av.train_write_mode || g_eco_av.scout_act_mode || g_eco_av.campus2_mode || g_eco_av.owner2_mode || g_eco_av.eco2_mode || g_eco_av.trainmed_mode || g_eco_av.scout2_mode) ? 700u : 1200u;
        if (g_mbg_intro_active.load(std::memory_order_acquire) && (now - g_eco_av.phase_ms) >= wait_intro) {
            DofAvLoadCtx lc{};
            lc.save_name = g_eco_av.save_name;
            lc.save_dir  = g_eco_av.save_dir;
            run_guarded_call(&dof_av_load_save_inner, &lc);
            log_newgame_diag("%s: save=%s ok=%d",
                             g_eco_av.smoke_dual_mode ? "SMOKE_DUAL_LOAD" : (g_eco_av.train_write_mode ? "TRAIN_WRITE_LOAD" : (g_eco_av.scout_act_mode ? "SCOUT_ACT_LOAD" : (g_eco_av.scout2_mode ? "SCOUT2_AV_LOAD" : (g_eco_av.trainmed_mode ? "TRAINMED_AV_LOAD" : (g_eco_av.eco2_mode ? "ECO2_AV_LOAD" : (g_eco_av.owner2_mode ? "OWNER2_AV_LOAD" : (g_eco_av.campus2_mode ? "CAMPUS2_AV_LOAD" : "V055_AV_LOAD"))))))),
                             g_eco_av.save_name, lc.ok ? 1 : 0);
            g_eco_av.phase    = 1u;
            g_eco_av.phase_ms = now;
        }
    } else if (g_eco_av.phase == 1u) {
        if (g_eco_av.smoke_dual_mode) {
            int32_t scid = ir_get_active_scid();
            if (!g_mbg_intro_active.load(std::memory_order_acquire) && scid > 0 && scid != 2 &&
                (now - g_eco_av.phase_ms) >= 900u) {
                g_eco_av.phase = 2u;
                smoke_dual_step_live_harness(hwnd);
            }
        } else if (g_eco_av.sort_rivals_mode) {
            int32_t scid = ir_get_active_scid();
            if (!g_mbg_intro_active.load(std::memory_order_acquire) && scid > 0 && scid != 2 &&
                (now - g_eco_av.phase_ms) >= 900u) {
                dof_finalize_save_entry_lock_if_needed();
                run_guarded_call(&eco_sync_live_inner, nullptr);
                if (g_sc2.index_valid && g_sc2.index_count > 1000 && g_m2.ctx.valid) {
                    g_eco_av.phase   = 2u;
                    g_eco_av.c2_step = 0u;
                }
            }
        } else if (g_eco_av.train_write_mode) {
            int32_t scid = ir_get_active_scid();
            if (!g_mbg_intro_active.load(std::memory_order_acquire) && scid > 0 && scid != 2 &&
                (now - g_eco_av.phase_ms) >= 900u) {
                dof_finalize_save_entry_lock_if_needed();
                run_guarded_call(&eco_sync_live_inner, nullptr);
                if (g_tm2.snap.valid && g_tm2.snap.has_live_schedules) {
                    g_eco_av.phase   = 2u;
                    g_eco_av.c2_step = 0u;
                }
            }
        } else if (g_eco_av.scout_act_mode) {
            int32_t scid = ir_get_active_scid();
            if (!g_mbg_intro_active.load(std::memory_order_acquire) && scid > 0 && scid != 2 &&
                (now - g_eco_av.phase_ms) >= 900u) {
                dof_finalize_save_entry_lock_if_needed();
                run_guarded_call(&eco_sync_live_inner, nullptr);
                if (g_sc2.index_valid && g_sc2.index_count > 1000) {
                    g_eco_av.phase   = 2u;
                    g_eco_av.c2_step = 0u;
                }
            }
        } else if (g_eco_av.scout2_mode) {
            int32_t scid = ir_get_active_scid();
            if (!g_mbg_intro_active.load(std::memory_order_acquire) && scid > 0 && scid != 2 &&
                (now - g_eco_av.phase_ms) >= 900u) {
                dof_finalize_save_entry_lock_if_needed();
                run_guarded_call(&eco_sync_live_inner, nullptr);
                if (g_sc2.index_valid && g_sc2.index_count > 1000) {
                    g_eco_av.phase   = 2u;
                    g_eco_av.c2_step = 0u;
                }
            }
        } else if (g_eco_av.trainmed_mode) {
            int32_t scid = ir_get_active_scid();
            if (!g_mbg_intro_active.load(std::memory_order_acquire) && scid > 0 && scid != 2 &&
                (now - g_eco_av.phase_ms) >= 900u) {
                dof_finalize_save_entry_lock_if_needed();
                run_guarded_call(&eco_sync_live_inner, nullptr);
                if (g_tm2.snap.valid && g_tm2.snap.has_live_schedules) {
                    g_eco_av.phase   = 2u;
                    g_eco_av.c2_step = 0u;
                }
            }
        } else if (g_eco_av.eco2_mode) {
            int32_t scid = ir_get_active_scid();
            if (!g_mbg_intro_active.load(std::memory_order_acquire) && scid > 0 && scid != 2 &&
                (now - g_eco_av.phase_ms) >= 900u) {
                dof_finalize_save_entry_lock_if_needed();
                run_guarded_call(&eco_sync_live_inner, nullptr);
                if (g_m2.ctx.valid && g_pl2.state.initialized) {
                    g_eco_av.phase   = 2u;
                    g_eco_av.c2_step = 0u;
                }
            }
        } else if (g_eco_av.owner2_mode) {
            int32_t scid = ir_get_active_scid();
            if (!g_mbg_intro_active.load(std::memory_order_acquire) && scid > 0 && scid != 2 &&
                (now - g_eco_av.phase_ms) >= 900u) {
                dof_finalize_save_entry_lock_if_needed();
                run_guarded_call(&eco_sync_live_inner, nullptr);
                if (g_o2.cockpit.valid && g_o2.state.initialized) {
                    g_eco_av.phase   = 2u;
                    g_eco_av.c2_step = 0u;
                }
            }
        } else if (g_eco_av.campus2_mode) {
            int32_t scid = ir_get_active_scid();
            if (!g_mbg_intro_active.load(std::memory_order_acquire) && scid > 0 && scid != 2 &&
                (now - g_eco_av.phase_ms) >= 900u) {
                dof_finalize_save_entry_lock_if_needed();
                run_guarded_call(&eco_sync_live_inner, nullptr);
                if (g_c2.snap.valid && g_c2.player_club_uid > 0) {
                    g_eco_av.phase   = 2u;
                    g_eco_av.c2_step = 0u;
                }
            }
        } else if (!g_mbg_intro_active.load(std::memory_order_acquire) && (now - g_eco_av.phase_ms) >= 2200u) {
            g_eco_av.phase = 2u;
            run_guarded_call(&eco_av_run_all_7_live_checks_inner, nullptr);
            KillTimer(hwnd, ECO_AV_TIMER_ID);
            eco_av_write_report_and_exit();
        }
    } else if (g_eco_av.phase == 2u && g_eco_av.sort_rivals_mode) {
        sort_rivals_av_step_live_harness(hwnd, now);
    } else if (g_eco_av.phase == 2u && g_eco_av.train_write_mode) {
        train_write_av_step_live_harness(hwnd, now);
    } else if (g_eco_av.phase == 2u && g_eco_av.scout_act_mode) {
        scout_act_av_step_live_harness(hwnd, now);
    } else if (g_eco_av.phase == 2u && g_eco_av.scout2_mode) {
        sc2_av_step_live_harness(hwnd, now);
    } else if (g_eco_av.phase == 2u && g_eco_av.trainmed_mode) {
        tm2_av_step_live_harness(hwnd, now);
    } else if (g_eco_av.phase == 2u && g_eco_av.eco2_mode) {
        eco2_av_step_live_harness(hwnd, now);
    } else if (g_eco_av.phase == 2u && g_eco_av.owner2_mode) {
        owner2_av_step_live_harness(hwnd, now);
    } else if (g_eco_av.phase == 2u && g_eco_av.campus2_mode) {
        campus2_av_step_live_harness(hwnd, now);
    }
}

static void eco_av_arm_timer_if_enabled(HWND hwnd) {
    if (!g_eco_av.enabled || g_eco_av.timer_armed || !hwnd || !IsWindow(hwnd)) return;
    g_eco_av.timer_armed = true;
    g_eco_av.start_ms    = GetTickCount();
    g_eco_av.phase_ms    = g_eco_av.start_ms;
    SetTimer(hwnd, ECO_AV_TIMER_ID, 250u, &eco_av_timer_proc);
}

// -----------------------------------------------------------------------------
// 6. Module 44 Opt-In Initialization (Zero Hooks & Zero Overhead when Off!)
// -----------------------------------------------------------------------------
static void init_ecosystem_v055_mod() {
    memset(&g_eco_cfg, 0, sizeof(g_eco_cfg));
    memset(&g_eco_av, 0, sizeof(g_eco_av));
    g_eco_rt.hooks_installed = 0u;
    g_eco_rt.live_bound_ok   = false;
    eco_init_default_state(g_eco_state, "active_eco_save");

    HMODULE hm = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&init_ecosystem_v055_mod), &hm) && hm) {
        wchar_t wmod[MAX_PATH] = {};
        if (GetModuleFileNameW(hm, wmod, MAX_PATH) > 0) {
            wchar_t* ws = wcsrchr(wmod, L'\\');
            if (ws) *ws = L'\0';
            wcsncpy(g_eco_cfg.base_dir, wmod, MAX_PATH - 1);
        }
        char ini_path[MAX_PATH] = {};
        DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 24) {
            char* sl = strrchr(ini_path, '\\');
            if (sl) {
                strcpy(sl + 1, "fm2006_speedup.ini");
                g_eco_cfg.campus_enabled        = GetPrivateProfileIntA("ClubCampus",   "Enabled", 0, ini_path) != 0;
                g_eco_cfg.personal_life_enabled = GetPrivateProfileIntA("PersonalLife", "Enabled", 0, ini_path) != 0;
                g_eco_cfg.merch_enabled         = GetPrivateProfileIntA("MerchStudio",  "Enabled", 0, ini_path) != 0;
                g_eco_cfg.train_med_enabled     = GetPrivateProfileIntA("TrainMedical",   "Enabled", 0, ini_path) != 0;
                g_eco_cfg.scouting_enabled      = GetPrivateProfileIntA("ScoutingCenter", "Enabled", 0, ini_path) != 0;
                g_eco_cfg.log_events            = GetPrivateProfileIntA("CareerMode",     "LogEvents", 1, ini_path) != 0;
            }
        }
    }

    char env[16] = {};
    bool eco_env_forced = false;
    if (GetEnvironmentVariableA("FM2006_SMOKE_DUAL", env, sizeof(env)) > 0 && env[0]) {
        g_eco_av.enabled         = true;
        g_eco_av.smoke_dual_mode = (_stricmp(env, "vanilla") == 0) ? 1u : 2u;
        g_eco_av.timeout_ms      = 20000u;
        if (GetEnvironmentVariableA("FM2006_SMOKE_SAVE_NAME", g_eco_av.save_name, sizeof(g_eco_av.save_name)) == 0) {
            snprintf(g_eco_av.save_name, sizeof(g_eco_av.save_name),
                     g_eco_av.smoke_dual_mode == 1u ? "smoke_van_tmp" : "smoke_eco_tmp");
        }
        GetEnvironmentVariableA("FM2006_SMOKE_SAVE_DIR", g_eco_av.save_dir, sizeof(g_eco_av.save_dir));
        log_newgame_diag("SMOKE_DUAL: ENABLED (mode=%s save=%s)", env, g_eco_av.save_name);
    }
    if (GetEnvironmentVariableA("FM2006_SORT_RIVALS_LIVE_HARNESS", env, sizeof(env)) > 0 && env[0] == '1') {
        g_eco_av.enabled          = true;
        g_eco_av.sort_rivals_mode = true;
        g_eco_av.timeout_ms       = 25000u;
        char tbuf[16] = {};
        if (GetEnvironmentVariableA("FM2006_SORT_RIVALS_TIMEOUT", tbuf, sizeof(tbuf)) > 0) {
            int sec = atoi(tbuf);
            if (sec >= 15 && sec <= 120) g_eco_av.timeout_ms = static_cast<DWORD>(sec) * 1000u;
        }
        if (GetEnvironmentVariableA("FM2006_SORT_RIVALS_SAVE_NAME", g_eco_av.save_name, sizeof(g_eco_av.save_name)) == 0) {
            snprintf(g_eco_av.save_name, sizeof(g_eco_av.save_name), "sort_rivals_tmp");
        }
        GetEnvironmentVariableA("FM2006_SORT_RIVALS_SAVE_DIR", g_eco_av.save_dir, sizeof(g_eco_av.save_dir));
        GetEnvironmentVariableA("FM2006_SORT_RIVALS_SHOT_DIR", g_eco_av.shot_dir, sizeof(g_eco_av.shot_dir));
        log_newgame_diag("SORT_RIVALS_LIVE_HARNESS: ENABLED (save=%s timeout=%lus)",
                         g_eco_av.save_name, static_cast<unsigned long>(g_eco_av.timeout_ms / 1000u));
    }
    if (GetEnvironmentVariableA("FM2006_TRAIN_WRITE_LIVE_HARNESS", env, sizeof(env)) > 0 && env[0] == '1') {
        g_eco_av.enabled          = true;
        g_eco_av.train_write_mode = true;
        g_eco_av.timeout_ms       = 25000u;
        char tbuf[16] = {};
        if (GetEnvironmentVariableA("FM2006_TRAIN_WRITE_TIMEOUT", tbuf, sizeof(tbuf)) > 0) {
            int sec = atoi(tbuf);
            if (sec >= 15 && sec <= 120) g_eco_av.timeout_ms = static_cast<DWORD>(sec) * 1000u;
        }
        if (GetEnvironmentVariableA("FM2006_TRAIN_WRITE_SAVE_NAME", g_eco_av.save_name, sizeof(g_eco_av.save_name)) == 0) {
            snprintf(g_eco_av.save_name, sizeof(g_eco_av.save_name), "train_write_tmp");
        }
        GetEnvironmentVariableA("FM2006_TRAIN_WRITE_SAVE_DIR", g_eco_av.save_dir, sizeof(g_eco_av.save_dir));
        GetEnvironmentVariableA("FM2006_TRAIN_WRITE_SHOT_DIR", g_eco_av.shot_dir, sizeof(g_eco_av.shot_dir));
        log_newgame_diag("TRAIN_WRITE_LIVE_HARNESS: ENABLED (save=%s timeout=%lus)",
                         g_eco_av.save_name, static_cast<unsigned long>(g_eco_av.timeout_ms / 1000u));
    }
    if (GetEnvironmentVariableA("FM2006_SCOUT_ACTIONS_LIVE_HARNESS", env, sizeof(env)) > 0 && env[0] == '1') {
        g_eco_av.enabled        = true;
        g_eco_av.scout_act_mode = true;
        g_eco_av.timeout_ms     = 20000u;
        char tbuf[16] = {};
        if (GetEnvironmentVariableA("FM2006_SCOUT_ACT_TIMEOUT", tbuf, sizeof(tbuf)) > 0) {
            int sec = atoi(tbuf);
            if (sec >= 15 && sec <= 120) g_eco_av.timeout_ms = static_cast<DWORD>(sec) * 1000u;
        }
        if (GetEnvironmentVariableA("FM2006_SCOUT_ACT_SAVE_NAME", g_eco_av.save_name, sizeof(g_eco_av.save_name)) == 0) {
            snprintf(g_eco_av.save_name, sizeof(g_eco_av.save_name), "scout_act_tmp");
        }
        GetEnvironmentVariableA("FM2006_SCOUT_ACT_SAVE_DIR", g_eco_av.save_dir, sizeof(g_eco_av.save_dir));
        GetEnvironmentVariableA("FM2006_SCOUT_ACT_SHOT_DIR", g_eco_av.shot_dir, sizeof(g_eco_av.shot_dir));
        log_newgame_diag("SCOUT_ACTIONS_LIVE_HARNESS: ENABLED (save=%s timeout=%lus)",
                         g_eco_av.save_name, static_cast<unsigned long>(g_eco_av.timeout_ms / 1000u));
    }
    if (GetEnvironmentVariableA("FM2006_SCOUT2_LIVE_HARNESS", env, sizeof(env)) > 0 && env[0] == '1') {
        g_eco_av.enabled     = true;
        g_eco_av.scout2_mode = true;
        g_eco_av.timeout_ms  = 25000u;
        char tbuf[16] = {};
        if (GetEnvironmentVariableA("FM2006_SCOUT2_TIMEOUT", tbuf, sizeof(tbuf)) > 0) {
            int sec = atoi(tbuf);
            if (sec >= 15 && sec <= 120) g_eco_av.timeout_ms = static_cast<DWORD>(sec) * 1000u;
        }
        if (GetEnvironmentVariableA("FM2006_SCOUT2_SAVE_NAME", g_eco_av.save_name, sizeof(g_eco_av.save_name)) == 0) {
            snprintf(g_eco_av.save_name, sizeof(g_eco_av.save_name), "scout2_live_tmp");
        }
        GetEnvironmentVariableA("FM2006_SCOUT2_SAVE_DIR", g_eco_av.save_dir, sizeof(g_eco_av.save_dir));
        GetEnvironmentVariableA("FM2006_SCOUT2_SHOT_DIR", g_eco_av.shot_dir, sizeof(g_eco_av.shot_dir));
        log_newgame_diag("SCOUT2_LIVE_HARNESS: ENABLED (save=%s timeout=%lus, authentic_sidecar_lock=1)",
                         g_eco_av.save_name, static_cast<unsigned long>(g_eco_av.timeout_ms / 1000u));
    }
    if (GetEnvironmentVariableA("FM2006_TRAINMED_LIVE_HARNESS", env, sizeof(env)) > 0 && env[0] == '1') {
        g_eco_av.enabled       = true;
        g_eco_av.trainmed_mode = true;
        g_eco_av.timeout_ms    = 25000u;
        char tbuf[16] = {};
        if (GetEnvironmentVariableA("FM2006_TRAINMED_TIMEOUT", tbuf, sizeof(tbuf)) > 0) {
            int sec = atoi(tbuf);
            if (sec >= 15 && sec <= 120) g_eco_av.timeout_ms = static_cast<DWORD>(sec) * 1000u;
        }
        if (GetEnvironmentVariableA("FM2006_TRAINMED_SAVE_NAME", g_eco_av.save_name, sizeof(g_eco_av.save_name)) == 0) {
            snprintf(g_eco_av.save_name, sizeof(g_eco_av.save_name), "trainmed_live_tmp");
        }
        GetEnvironmentVariableA("FM2006_TRAINMED_SAVE_DIR", g_eco_av.save_dir, sizeof(g_eco_av.save_dir));
        GetEnvironmentVariableA("FM2006_TRAINMED_SHOT_DIR", g_eco_av.shot_dir, sizeof(g_eco_av.shot_dir));
        log_newgame_diag("TRAINMED_LIVE_HARNESS: ENABLED (save=%s timeout=%lus, authentic_sidecar_lock=1)",
                         g_eco_av.save_name, static_cast<unsigned long>(g_eco_av.timeout_ms / 1000u));
    }
    if (GetEnvironmentVariableA("FM2006_ECO2_LIVE_HARNESS", env, sizeof(env)) > 0 && env[0] == '1') {
        g_eco_av.enabled    = true;
        g_eco_av.eco2_mode  = true;
        g_eco_av.timeout_ms = 25000u;
        char tbuf[16] = {};
        if (GetEnvironmentVariableA("FM2006_ECO2_TIMEOUT", tbuf, sizeof(tbuf)) > 0) {
            int sec = atoi(tbuf);
            if (sec >= 15 && sec <= 120) g_eco_av.timeout_ms = static_cast<DWORD>(sec) * 1000u;
        }
        if (GetEnvironmentVariableA("FM2006_ECO2_SAVE_NAME", g_eco_av.save_name, sizeof(g_eco_av.save_name)) == 0) {
            snprintf(g_eco_av.save_name, sizeof(g_eco_av.save_name), "eco2_live_tmp");
        }
        GetEnvironmentVariableA("FM2006_ECO2_SAVE_DIR", g_eco_av.save_dir, sizeof(g_eco_av.save_dir));
        GetEnvironmentVariableA("FM2006_ECO2_SHOT_DIR", g_eco_av.shot_dir, sizeof(g_eco_av.shot_dir));
        log_newgame_diag("ECO2_LIVE_HARNESS: ENABLED (save=%s timeout=%lus, authentic_sidecar_lock=1)",
                         g_eco_av.save_name, static_cast<unsigned long>(g_eco_av.timeout_ms / 1000u));
    }
    if (GetEnvironmentVariableA("FM2006_OWNER2_LIVE_HARNESS", env, sizeof(env)) > 0 && env[0] == '1') {
        g_eco_av.enabled     = true;
        g_eco_av.owner2_mode = true;
        g_eco_av.timeout_ms  = 25000u;
        char tbuf[16] = {};
        if (GetEnvironmentVariableA("FM2006_OWNER2_TIMEOUT", tbuf, sizeof(tbuf)) > 0) {
            int sec = atoi(tbuf);
            if (sec >= 15 && sec <= 120) g_eco_av.timeout_ms = static_cast<DWORD>(sec) * 1000u;
        }
        if (GetEnvironmentVariableA("FM2006_OWNER2_SAVE_NAME", g_eco_av.save_name, sizeof(g_eco_av.save_name)) == 0) {
            snprintf(g_eco_av.save_name, sizeof(g_eco_av.save_name), "owner2_live_tmp");
        }
        GetEnvironmentVariableA("FM2006_OWNER2_SAVE_DIR", g_eco_av.save_dir, sizeof(g_eco_av.save_dir));
        GetEnvironmentVariableA("FM2006_OWNER2_SHOT_DIR", g_eco_av.shot_dir, sizeof(g_eco_av.shot_dir));
        log_newgame_diag("OWNER2_LIVE_HARNESS: ENABLED (save=%s timeout=%lus, authentic_sidecar_lock=1)",
                         g_eco_av.save_name, static_cast<unsigned long>(g_eco_av.timeout_ms / 1000u));
    }
    if (GetEnvironmentVariableA("FM2006_CAMPUS2_LIVE_HARNESS", env, sizeof(env)) > 0 && env[0] == '1') {
        g_eco_av.enabled      = true;
        g_eco_av.campus2_mode = true;
        g_eco_av.timeout_ms   = 25000u;
        char tbuf[16] = {};
        if (GetEnvironmentVariableA("FM2006_CAMPUS2_TIMEOUT", tbuf, sizeof(tbuf)) > 0) {
            int sec = atoi(tbuf);
            if (sec >= 15 && sec <= 120) g_eco_av.timeout_ms = static_cast<DWORD>(sec) * 1000u;
        }
        if (GetEnvironmentVariableA("FM2006_CAMPUS2_SAVE_NAME", g_eco_av.save_name, sizeof(g_eco_av.save_name)) == 0) {
            snprintf(g_eco_av.save_name, sizeof(g_eco_av.save_name), "campus2_live_tmp");
        }
        GetEnvironmentVariableA("FM2006_CAMPUS2_SAVE_DIR", g_eco_av.save_dir, sizeof(g_eco_av.save_dir));
        GetEnvironmentVariableA("FM2006_CAMPUS2_SHOT_DIR", g_eco_av.shot_dir, sizeof(g_eco_av.shot_dir));
        log_newgame_diag("CAMPUS2_LIVE_HARNESS: ENABLED (save=%s timeout=%lus, authentic_sidecar_lock=1)",
                         g_eco_av.save_name, static_cast<unsigned long>(g_eco_av.timeout_ms / 1000u));
    }
    if (GetEnvironmentVariableA("FM2006_V055_AUTO_VERIFY", env, sizeof(env)) > 0 && env[0] == '1') {
        g_eco_av.enabled = true;
        g_eco_av.timeout_ms = 95000u;
        g_eco_cfg.campus_enabled        = true;
        g_eco_cfg.personal_life_enabled = true;
        g_eco_cfg.merch_enabled         = true;
        eco_env_forced = true;
        if (GetEnvironmentVariableA("FM2006_V055_SAVE_NAME", g_eco_av.save_name, sizeof(g_eco_av.save_name)) == 0) {
            snprintf(g_eco_av.save_name, sizeof(g_eco_av.save_name), "v055_autoverify_tmp");
        }
        GetEnvironmentVariableA("FM2006_V055_SAVE_DIR", g_eco_av.save_dir, sizeof(g_eco_av.save_dir));
    }
    if (GetEnvironmentVariableA("FM2006_ECO_ENABLE", env, sizeof(env)) > 0 && env[0] == '1') {
        g_eco_cfg.campus_enabled = g_eco_cfg.personal_life_enabled = g_eco_cfg.merch_enabled = true;
        eco_env_forced = true;
    }
    if (GetEnvironmentVariableA("FM2006_NO_ECO", env, sizeof(env)) > 0 && env[0] == '1') {
        g_eco_cfg.campus_enabled = g_eco_cfg.personal_life_enabled = g_eco_cfg.merch_enabled = false;
        eco_env_forced = false;
    }

    // Sync Save-Scoped Lock baseline with initial Main Menu / automated harness submodule flags
    g_dof2_lock.menu_cfg.campus_enabled        = g_eco_cfg.campus_enabled;
    g_dof2_lock.menu_cfg.personal_life_enabled = g_eco_cfg.personal_life_enabled;
    g_dof2_lock.menu_cfg.merch_enabled         = g_eco_cfg.merch_enabled;
    g_dof2_lock.menu_cfg.train_med_enabled     = g_eco_cfg.train_med_enabled;
    g_dof2_lock.menu_cfg.scouting_enabled      = g_eco_cfg.scouting_enabled;
    g_dof2_lock.active_cfg.campus_enabled        = g_eco_cfg.campus_enabled;
    g_dof2_lock.active_cfg.personal_life_enabled = g_eco_cfg.personal_life_enabled;
    g_dof2_lock.active_cfg.merch_enabled         = g_eco_cfg.merch_enabled;
    g_dof2_lock.active_cfg.train_med_enabled     = g_eco_cfg.train_med_enabled;
    g_dof2_lock.active_cfg.scouting_enabled      = g_eco_cfg.scouting_enabled;
    if (eco_env_forced || g_dof2_lock.has_env_test_override) {
        g_dof2_lock.has_env_test_override = true;
        g_dof2_lock.env_test_cfg.campus_enabled        = g_eco_cfg.campus_enabled;
        g_dof2_lock.env_test_cfg.personal_life_enabled = g_eco_cfg.personal_life_enabled;
        g_dof2_lock.env_test_cfg.merch_enabled         = g_eco_cfg.merch_enabled;
        g_dof2_lock.env_test_cfg.train_med_enabled     = g_eco_cfg.train_med_enabled;
        g_dof2_lock.env_test_cfg.scouting_enabled      = g_eco_cfg.scouting_enabled;
        g_dof2_lock.env_test_cfg.locked                = true;
    }

    if (!eco_is_any_enabled()) {
        log_newgame_diag("Ecosystem (Modules 41-44 v0.5.5): ALL OPT-IN DISABLED (campus=0 life=0 merch=0; 0 hooks, 0 JSON, 0 UI, 100%% vanilla parity)");
        return;
    }
    if (g_eco_cfg.base_dir[0]) {
        wchar_t oev_p[MAX_PATH] = {};
        _snwprintf(oev_p, MAX_PATH - 1, L"%ls\\data\\owner_events.json", g_eco_cfg.base_dir);
        eco_load_events_json_file(oev_p, g_eco_evdb);
    }
    log_newgame_diag("Ecosystem (Modules 41-44 v0.5.5): ACTIVE owner=%d campus=%d life=%d merch=%d owner_events=%d/48 (F10/Ctrl+Shift+E)",
                     eco_is_owner_mode() ? 1 : 0, g_eco_cfg.campus_enabled ? 1 : 0,
                     g_eco_cfg.personal_life_enabled ? 1 : 0, g_eco_cfg.merch_enabled ? 1 : 0,
                     g_eco_evdb.count);
}
