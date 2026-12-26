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

#include "owner_takeover_mod.h"
#include "owner_events_mod.h"
#include "personal_life_mod.h"
#include "club_campus_mod.h"
#include "merch_studio_mod.h"
#include "ecosystem_gfx_mod.h"

struct EcoConfig {
    bool    campus_enabled;        // [ClubCampus] Enabled=0 (default)
    bool    personal_life_enabled; // [PersonalLife] Enabled=0 (default)
    bool    merch_enabled;         // [MerchStudio] Enabled=0 (default)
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

    // Clickable rects
    D2D1_RECT_F rc_sb_entry;
    D2D1_RECT_F rc_close;
    D2D1_RECT_F rc_tabs[4];
    // Tab 0 (Campus CAD Blueprint)
    D2D1_RECT_F rc_bp_layers[3];        // 0=Masterplan, 1=P&L Heatmap, 2=Wear & Maint
    D2D1_RECT_F rc_bp_stadium;
    D2D1_RECT_F rc_bp_plots[CAMPUS_MAX_PLOTS];
    D2D1_RECT_F rc_bp_heatmap;
    D2D1_RECT_F rc_bp_action_primary;   // Buy Land / Build / Request Board
    D2D1_RECT_F rc_bp_action_secondary; // Ultimatum / Cycle Spec / Stand Style
    D2D1_RECT_F rc_bp_spec_btns[3];
    D2D1_RECT_F rc_bp_maint_btn;
    D2D1_RECT_F rc_bp_roof_btn;
    D2D1_RECT_F rc_bp_naming_btn;
    // Tab 1 (Merch Studio & P&L/PSR)
    D2D1_RECT_F rc_mc_kit_slot[3];
    D2D1_RECT_F rc_mc_kit_card[3];
    D2D1_RECT_F rc_mc_pat_btn;
    D2D1_RECT_F rc_mc_col_btn;
    D2D1_RECT_F rc_mc_acc_btn;
    D2D1_RECT_F rc_mc_model[3];
    D2D1_RECT_F rc_mc_price_btn;
    D2D1_RECT_F rc_mc_drop[3];
    // Tab 2 (Wealth & Takeover)
    D2D1_RECT_F rc_wl_buy[4];
    D2D1_RECT_F rc_wl_sell[4];
    D2D1_RECT_F rc_wl_inject;
    D2D1_RECT_F rc_wl_mkt_buy[6];
    D2D1_RECT_F rc_wl_mkt_cons[6];
    D2D1_RECT_F rc_wl_mkt_lbo[6];
    // Tab 3 (Personal Life)
    D2D1_RECT_F rc_pl_fam[3];
    D2D1_RECT_F rc_pl_life[4];
    D2D1_RECT_F rc_pl_deleg;
    D2D1_RECT_F rc_pl_vac;
    D2D1_RECT_F rc_pl_reloc;
    D2D1_RECT_F rc_pl_charity;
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
    return eco_is_owner_mode() || g_eco_cfg.campus_enabled || g_eco_cfg.personal_life_enabled || g_eco_cfg.merch_enabled;
}
static inline void eco_get_submodules_flags(bool* out_campus, bool* out_life, bool* out_merch) {
    if (out_campus) *out_campus = g_eco_cfg.campus_enabled;
    if (out_life)   *out_life   = g_eco_cfg.personal_life_enabled;
    if (out_merch)  *out_merch  = g_eco_cfg.merch_enabled;
}
static inline bool eco_is_hub_open() {
    return eco_is_any_enabled() && g_eco_rt.hub_open.load(std::memory_order_acquire);
}
static inline void eco_close_hub_from_outside_click() {
    if (g_eco_rt.hub_open.exchange(false, std::memory_order_acq_rel)) {
        eco_sync_standalone_ui(true);
    }
}

static inline void eco_init_default_state(EcoSaveState& st, const char* save_id) {
    memset(&st, 0, sizeof(st));
    snprintf(st.save_id, sizeof(st.save_id), "%s", (save_id && save_id[0]) ? save_id : "active_eco_save");
    snprintf(st.club_name, sizeof(st.club_name), "Active Club");
    st.portfolio.cash_gbp = 150000LL; // Modest starting savings (~€420k scaled)
    pl_init_default(st.life, 0);
    merch_init_default_pure(st.merch, 2024, 4500);
}

// -----------------------------------------------------------------------------
// 1. Atomic INI Updater for [CareerMode] + [ClubCampus] + [PersonalLife] + [MerchStudio]
// -----------------------------------------------------------------------------
static bool eco_update_ini_all_sections_file(const wchar_t* ini_wpath,
                                             const char* mode_str, uint8_t club_profile,
                                             bool campus_en, bool pl_en, bool merch_en) {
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

    enum SecKind { SEC_OTHER = 0, SEC_CM, SEC_CAMPUS, SEC_PL, SEC_MERCH };
    SecKind cur_sec = SEC_OTHER;
    bool seen[5] = {};
    bool wrote_mode = false, wrote_prof = false;
    bool wrote_en[5] = {};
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
                else if (tlen >= 13 && _strnicmp(tr, "[MerchStudio]",  13) == 0) cur_sec = SEC_MERCH;
                seen[cur_sec] = true;
                emit(p, static_cast<size_t>(next - p));
            } else if (cur_sec == SEC_CM && tlen >= 5 && _strnicmp(tr, "Mode=", 5) == 0) {
                char b[64]; snprintf(b, sizeof(b), "Mode=%s%s", mode_str, (*eol == '\n') ? nl : "");
                emit_c(b); wrote_mode = true;
            } else if (cur_sec == SEC_CM && tlen >= 12 && _strnicmp(tr, "ClubProfile=", 12) == 0) {
                char b[64]; snprintf(b, sizeof(b), "ClubProfile=%s%s", prof_val, (*eol == '\n') ? nl : "");
                emit_c(b); wrote_prof = true;
            } else if ((cur_sec == SEC_CAMPUS || cur_sec == SEC_PL || cur_sec == SEC_MERCH) &&
                       tlen >= 8 && _strnicmp(tr, "Enabled=", 8) == 0) {
                int v = (cur_sec == SEC_CAMPUS) ? (campus_en ? 1 : 0) : ((cur_sec == SEC_PL) ? (pl_en ? 1 : 0) : (merch_en ? 1 : 0));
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
    int16_t cur_yr = 2024; int cur_mon = 8, cur_dom = 1; int32_t abs_day = 0;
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

    // Read native ACTUAL_CLUB_FINANCE* from [CLUB + 0x118]
    uint8_t* cf = *reinterpret_cast<uint8_t* const*>(h_club + 0x118u);
    int32_t* p_bal = nullptr;
    int32_t* p_rtb = nullptr;
    if (dof_is_heap_ptr(cf) && dof_is_club_finance_vt(*reinterpret_cast<const uintptr_t*>(cf))) {
        g_eco_rt.live_cf_ptr = cf;
        p_bal = reinterpret_cast<int32_t*>(cf + 0x04u);
        p_rtb = reinterpret_cast<int32_t*>(cf + 0x1Cu);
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

    // Idempotent Monthly & Quarterly Ticks (Salary, Personal Life, Investments, Campus, Merch & P&L/PSR!)
    int32_t mkey = static_cast<int32_t>(cur_yr) * 12 + cur_mon;
    int32_t qkey = static_cast<int32_t>(cur_yr) * 4 + ((cur_mon - 1) / 3);
    bool dirty = false;

    if (g_eco_state.portfolio.last_salary_month_key == 0) {
        g_eco_state.portfolio.last_salary_month_key = mkey;
        g_eco_state.portfolio.last_quarter_key      = qkey;
        g_eco_state.pnl.last_pnl_month_key          = mkey;
    } else if (mkey != g_eco_state.portfolio.last_salary_month_key) {
        g_eco_state.portfolio.last_salary_month_key = mkey;
        if (g_eco_cfg.personal_life_enabled || eco_is_owner_mode()) {
            owner_apply_monthly_salary_pure(g_eco_state.portfolio, hum_wage, 0);
            pl_step_month_pure(g_eco_state.life, g_eco_state.portfolio, hum_wage > 0, cur_mon,
                               g_dof_state.winless_streak, false, g_dof_state.board_pressure < 45);
        }
        if (qkey != g_eco_state.portfolio.last_quarter_key) {
            g_eco_state.portfolio.last_quarter_key = qkey;
            owner_step_quarter_investments_pure(g_eco_state.portfolio, static_cast<uint32_t>(qkey * 7919 + cuid));
        }
        if (g_eco_cfg.campus_enabled || g_eco_cfg.merch_enabled || eco_is_owner_mode()) {
            g_eco_state.pnl.last_pnl_month_key = mkey;
            bool has_mega = campus_has_building_pure(g_eco_state.campus, CAMPUS_BLD_MUSEUM_MEGASTORE, 1u);
            CampusMonthlyFinancials cmf{};
            if (g_eco_cfg.campus_enabled || eco_is_owner_mode()) {
                cmf = campus_step_month_pure(g_eco_state.campus, cur_mon, g_dof_hof.trophies_won, h_rep,
                                             false, h_club, static_cast<uint8_t*>(g_eco_rt.live_stad_ptr));
            }
            merch_step_monthly_pnl_and_psr_pure(
                g_eco_state.pnl, cmf, g_eco_state.merch, g_eco_state.equity,
                cur_yr, cur_mon, h_rep, false, false, has_mega,
                p_bal, p_rtb, &g_dof_state.fan_confidence, p_nat_fan_10k);
        }
        dirty = true;
    }

    g_eco_rt.live_bound_ok = true;
    if (dirty) eco_save_sidecar_state();
}

// -----------------------------------------------------------------------------
// 4. Unified Direct2D Docked UI (Blueprint Canvas + Kit Preview + Wealth + Life)
//    Zero leaks, exact fm2006_modern_wide v3.2 flat theme across all 3 skins!
// -----------------------------------------------------------------------------
static DofUiD2DResources g_eco_d2d = {};

static inline D2D1_COLOR_F eco_rgb(uint32_t rgb, float a = 1.0f) {
    return d2d_rgba(((rgb >> 16) & 0xFFu) / 255.f, ((rgb >> 8) & 0xFFu) / 255.f, (rgb & 0xFFu) / 255.f, a);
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
        float fw = static_cast<float>(w), fh = static_cast<float>(h);
        const DofThemePalette pal = dof_palette_for_skin_theme(skin_theme_get_active_id());
        const bool ru = dof_is_ru_active();
        const double mrate = dof_get_live_money_rate();
        const char*  msym  = dof_get_live_money_symbol();
        const bool is_own  = eco_is_owner_mode() || g_eco_state.equity.is_owner;

        rt->BeginDraw();
        rt->Clear(pal.bg_outer);

        if (g_eco_rt.ui_mode == 1u) {
            // Organic Left Sidebar Menu Item in skin v3.2 style
            br->SetColor(&pal.border_subtle);
            rt->DrawLine(D2D1::Point2F(2.f, 0.5f), D2D1::Point2F(fw - 2.f, 0.5f), br, 1.0f);
            g_eco_rt.rc_sb_entry = d2d_rc(0.f, 2.f, fw, fh);
            bool hov = g_eco_rt.hover_active && dof_pt_in_rc(g_eco_rt.hover_x, g_eco_rt.hover_y, g_eco_rt.rc_sb_entry);
            D2D1_COLOR_F bg = hov ? pal.bg_btn_hover : pal.bg_card;
            br->SetColor(&bg); rt->FillRectangle(g_eco_rt.rc_sb_entry, br);
            D2D1_COLOR_F ind = is_own ? pal.gold_sel : (hov ? pal.accent : pal.border_main);
            br->SetColor(&ind); rt->FillRectangle(d2d_rc(0.f, 2.f, 3.f, fh), br);
            dof_draw_text_utf8(rt, br, tx.f_sub,
                               is_own ? (ru ? "Кабинет Владельца" : "Owner Hub")
                                      : (ru ? "Экосистема клуба"  : "Club Ecosystem"),
                               d2d_rc(9.f, 2.f, fw - 6.f, fh), hov ? pal.gold_sel : pal.text_primary);
        } else if (g_eco_rt.ui_mode == 2u) {
            // Docked Central Content Area (exact scca container, flat skin v3.2!)
            br->SetColor(&pal.bg_outer);      rt->FillRectangle(d2d_rc(0.f, 0.f, fw, fh), br);
            br->SetColor(&pal.border_subtle); rt->DrawRectangle(d2d_rc(0.5f, 0.5f, fw - 0.5f, fh - 0.5f), br, 1.0f, nullptr);

            // Header bar
            dof_draw_card(rt, br, d2d_rc(8.f, 6.f, fw - 8.f, 52.f), pal);
            g_eco_rt.rc_close = d2d_rc(fw - 88.f, 12.f, fw - 14.f, 36.f);
            char hdr[200];
            snprintf(hdr, sizeof(hdr),
                     is_own ? (ru ? "КАБИНЕТ ВЛАДЕЛЬЦА (v0.5.5)  |  %s  (%u%% акций)" : "CLUB OWNER SUITE (v0.5.5)  |  %s  (%u%% Equity)")
                            : (ru ? "ЭКОСИСТЕМА КЛУБА И КАРЬЕРЫ (v0.5.5)  |  %s"      : "CLUB & CAREER ECOSYSTEM (v0.5.5)  |  %s"),
                     g_eco_state.club_name, static_cast<unsigned>(g_eco_state.equity.equity_pct ? g_eco_state.equity.equity_pct : 100u));
            dof_draw_text_utf8(rt, br, tx.f_hdr, hdr, d2d_rc(16.f, 8.f, fw - 96.f, 30.f), pal.gold_sel);

            char s_nw[32], s_cash[32], s_pnl[32];
            dof_format_money_scaled(owner_net_worth_pure(g_eco_state.portfolio), mrate, msym, false, s_nw, sizeof(s_nw));
            dof_format_money_scaled(g_eco_state.portfolio.cash_gbp, mrate, msym, false, s_cash, sizeof(s_cash));
            dof_format_money_scaled(g_eco_state.pnl.last_month_net_delta_gbp, mrate, msym, true, s_pnl, sizeof(s_pnl));
            char sub[240];
            snprintf(sub, sizeof(sub),
                     ru ? "Личный капитал: %s (кэш %s)  |  P&L мес.: %s  |  Выгорание: %d/100  |  Стадион: %d"
                        : "Personal Net Worth: %s (Cash %s)  |  Monthly P&L: %s  |  Burnout: %d/100  |  Stadium: %d",
                     s_nw, s_cash, s_pnl, g_eco_state.life.burnout, campus_effective_stadium_cap_pure(g_eco_state.campus));
            dof_draw_text_utf8(rt, br, tx.f_body, sub, d2d_rc(16.f, 30.f, fw - 96.f, 48.f), pal.text_secondary);
            dof_draw_pill(rt, br, tx.f_btn, g_eco_rt.rc_close,
                          d2d_rgba(0.32f, 0.13f, 0.15f, 1.f), d2d_rgba(0.74f, 0.34f, 0.36f, 0.9f),
                          ru ? "Закрыть" : "Close");

            // 4 Flat Tabs
            const char* kTabs[4] = {
                ru ? "1. Кампус (Генплан)"     : "1. Campus Blueprint",
                ru ? "2. Мерч и P&L / PSR"     : "2. Merch & P&L / PSR",
                ru ? "3. Капитал и Покупка"    : "3. Wealth & Takeover",
                ru ? "4. Личная жизнь"         : "4. Personal Life"
            };
            uint8_t tab = g_eco_rt.active_tab.load(std::memory_order_acquire);
            float tw = (fw - 34.f) / 4.0f;
            for (int t = 0; t < 4; ++t) {
                g_eco_rt.rc_tabs[t] = d2d_rc(8.f + t * (tw + 6.f), 58.f, 8.f + t * (tw + 6.f) + tw, 84.f);
                bool sel = (tab == static_cast<uint8_t>(t));
                dof_draw_pill(rt, br, tx.f_btn, g_eco_rt.rc_tabs[t],
                              sel ? pal.bg_btn_active : pal.bg_card, sel ? pal.gold_sel : pal.border_subtle,
                              kTabs[t], sel ? pal.gold_sel : pal.text_secondary);
            }

            float y0 = 92.f;
            float bot = fh - 32.f;

            if (tab == 0u) {
                // TAB 1: HIGH-DETAIL PROCEDURAL ARCHITECTURAL CAD MASTERPLAN (Cached ID2D1BitmapRenderTarget!)
                float bp_w = (fw - 24.f) * 0.62f;
                const EcoClubColors& cc = g_eco_rt.live_club_colors.from_native
                                        ? g_eco_rt.live_club_colors
                                        : EcoClubColors{ 0x1D4E89u, 0xF2F5F9u, 0xDEC060u, false };
                // 3-Layer Architectural Switcher Bar above CAD Canvas
                const char* kLay[3] = {
                    ru ? "[Генплан CAD]"        : "[CAD Masterplan]",
                    ru ? "[Тепловая карта P&L]" : "[P&L Heatmap]",
                    ru ? "[Износ и ТО]"         : "[Wear & Maint]"
                };
                float lbw = (bp_w - 12.f) / 3.f;
                for (int l = 0; l < 3; ++l) {
                    g_eco_rt.rc_bp_layers[l] = d2d_rc(8.f + l * (lbw + 6.f), y0, 8.f + l * (lbw + 6.f) + lbw, y0 + 24.f);
                    bool sel = (g_eco_state.campus.view_layer == static_cast<uint8_t>(l));
                    dof_draw_pill(rt, br, tx.f_small, g_eco_rt.rc_bp_layers[l],
                                  sel ? pal.bg_btn_active : pal.bg_card,
                                  sel ? pal.gold_sel      : pal.border_subtle,
                                  kLay[l], sel ? pal.gold_sel : pal.text_secondary);
                }
                g_eco_rt.rc_bp_heatmap = g_eco_rt.rc_bp_layers[1];

                EcoCadLayout cad_L = ecogfx_compute_cad_layout(d2d_rc(8.f, y0 + 28.f, 8.f + bp_w, bot));
                g_eco_rt.live_cad_layout = cad_L;
                g_eco_rt.rc_bp_stadium   = cad_L.rc_stadium;
                for (int i = 0; i < CAMPUS_MAX_PLOTS; ++i) g_eco_rt.rc_bp_plots[i] = cad_L.rc_plots[i];

                int hov_idx = g_eco_state.campus.hovered_plot;
                ecogfx_draw_campus_masterplan_cached(
                    rt, g_eco_d2d.fac, br, tx, g_eco_cad_cache, cad_L,
                    g_eco_state.campus, cc, pal, skin_theme_get_active_id(),
                    g_eco_state.club_name, g_dof_hof.trophies_won, g_eco_rt.live_club_rep,
                    ru, hov_idx, g_eco_state.campus.selected_plot);

                // Right Hover / Selection Inspector Panel
                float ix = 16.f + bp_w, iw = fw - ix - 8.f;
                dof_draw_card(rt, br, d2d_rc(ix, y0, ix + iw, bot), pal);
                // Thin club-color vertical accent bar on inspector edge
                D2D1_COLOR_F ca_bar = ecogfx_rgb(cc.primary_rgb, 0.90f);
                br->SetColor(&ca_bar); rt->FillRectangle(d2d_rc(ix, y0, ix + 3.f, bot), br);

                CampusSynergyFlags syn = campus_compute_synergies_pure(g_eco_state.campus, g_dof_hof.trophies_won, g_eco_rt.live_club_rep);
                char inf1[180];
                snprintf(inf1, sizeof(inf1),
                         ru ? "Нативно: Тренир. %u/20 | Юнош. %u/20 | Стройки: %d/2"
                            : "Native: Training %u/20 | Youth %u/20 | Builds: %d/2",
                         static_cast<unsigned>(g_eco_state.campus.native_training_lv),
                         static_cast<unsigned>(g_eco_state.campus.native_youth_lv),
                         campus_active_build_count_pure(g_eco_state.campus));
                dof_draw_text_utf8(rt, br, tx.f_sub, inf1, d2d_rc(ix + 10.f, y0 + 8.f, ix + iw - 8.f, y0 + 28.f), pal.accent);

                char syn_l[180];
                snprintf(syn_l, sizeof(syn_l),
                         ru ? "Синергии (%d/4): Хаб[%d] Таланты[%d] Туризм[%d] Энерго[-%d%% OPEX]"
                            : "Synergies (%d/4): Hub[%d] Talent[%d] Tourist[%d] Energy[-%d%% OPEX]",
                         syn.active_count, syn.european_hub ? 1 : 0, syn.talent_pipeline ? 1 : 0,
                         syn.tourist_magnet ? 1 : 0, syn.opex_discount_pct);
                dof_draw_text_utf8(rt, br, tx.f_small, syn_l, d2d_rc(ix + 10.f, y0 + 30.f, ix + iw - 8.f, y0 + 48.f), pal.gold_sel);

                int insp = (hov_idx >= -1 && hov_idx < CAMPUS_MAX_PLOTS) ? hov_idx : g_eco_state.campus.selected_plot;
                int32_t est_capex = 0;
                uint8_t est_mo = 8u;
                char sel_hdr[160] = {};
                if (insp >= 0 && insp < CAMPUS_MAX_PLOTS) {
                    const auto& pl = g_eco_state.campus.plots[insp];
                    if (!pl.land_owned) {
                        est_capex = campus_land_plot_cost_gbp_pure(insp, g_eco_rt.live_club_rep);
                        snprintf(sel_hdr, sizeof(sel_hdr), ru ? "Участок #%d (земля города — выкуп)" : "Plot #%d (City Land — Purchase)", insp + 1);
                    } else {
                        uint8_t next_b = (pl.building == CAMPUS_BLD_EMPTY) ? static_cast<uint8_t>(CAMPUS_BLD_MUSEUM_MEGASTORE + (insp % 6)) : pl.building;
                        est_capex = campus_project_capex_gbp_pure(CBUILD_PLOT_UPGRADE, next_b, static_cast<uint8_t>(pl.level + 1), g_eco_rt.live_club_rep);
                        est_mo    = campus_project_duration_months_pure(CBUILD_PLOT_UPGRADE, next_b, static_cast<uint8_t>(pl.level + 1));
                        snprintf(sel_hdr, sizeof(sel_hdr), "%s #%d: %s (Lv %u/4, %u %s)",
                                 ru ? "Участок" : "Plot", insp + 1, campus_bld_name(pl.building, ru),
                                 static_cast<unsigned>(pl.level), static_cast<unsigned>(est_mo), ru ? "мес." : "mo");
                    }
                } else {
                    est_capex = campus_project_capex_gbp_pure(CBUILD_STAND, STAND_STYLE_VIP_SKYBOX, 2, g_eco_rt.live_club_rep);
                    est_mo    = campus_project_duration_months_pure(CBUILD_STAND, STAND_STYLE_VIP_SKYBOX, 2);
                    snprintf(sel_hdr, sizeof(sel_hdr), ru ? "Стадион (%d | Срок трибуны: %u мес.)" : "Stadium (%d | Stand Build: %u mo)",
                             campus_effective_stadium_cap_pure(g_eco_state.campus), static_cast<unsigned>(est_mo));
                }
                dof_draw_text_utf8(rt, br, tx.f_sub, sel_hdr, d2d_rc(ix + 10.f, y0 + 56.f, ix + iw - 8.f, y0 + 78.f), pal.text_primary);

                char s_cpx[32]; dof_format_money_scaled(est_capex, mrate, msym, false, s_cpx, sizeof(s_cpx));
                int32_t live_bal = g_dof_state.balance_gbp;
                if (dof_is_heap_ptr(g_eco_rt.live_cf_ptr)) live_bal = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(g_eco_rt.live_cf_ptr) + 0x04u);
                CampusBoardRequestEval brev = campus_evaluate_board_request_pure(
                    g_eco_state.campus, est_capex, live_bal, g_dof_state.board_pressure, 0.35f, g_eco_rt.live_club_rep, 0);

                if (!is_own) {
                    char p_txt[160];
                    snprintf(p_txt, sizeof(p_txt),
                             ru ? "Запрос Совету: CAPEX %s | Шанс: %d%%"
                                : "Board Request: CAPEX %s | Chance: %d%%", s_cpx, brev.p_approve_pct);
                    dof_draw_text_utf8(rt, br, tx.f_sub, p_txt, d2d_rc(ix + 10.f, y0 + 82.f, ix + iw - 8.f, y0 + 102.f),
                                       brev.p_approve_pct < 20 ? d2d_rgba(0.95f, 0.44f, 0.42f, 1.f) : pal.gold_sel);
                    dof_draw_text_utf8(rt, br, tx.f_small, ru ? brev.pros_ru : brev.pros_en, d2d_rc(ix + 10.f, y0 + 104.f, ix + iw - 8.f, y0 + 122.f), d2d_rgba(0.45f, 0.86f, 0.62f, 1.f));
                    dof_draw_text_utf8(rt, br, tx.f_small, ru ? brev.cons_ru : brev.cons_en, d2d_rc(ix + 10.f, y0 + 122.f, ix + iw - 8.f, y0 + 142.f), d2d_rgba(0.92f, 0.56f, 0.42f, 1.f));
                } else {
                    char o_txt[140];
                    snprintf(o_txt, sizeof(o_txt), ru ? "Решение Владельца: CAPEX %s (%u мес.)" : "Owner Approval: CAPEX %s (%u mo)", s_cpx, static_cast<unsigned>(est_mo));
                    dof_draw_text_utf8(rt, br, tx.f_sub, o_txt, d2d_rc(ix + 10.f, y0 + 86.f, ix + iw - 8.f, y0 + 108.f), d2d_rgba(0.45f, 0.86f, 0.62f, 1.f));
                }

                g_eco_rt.rc_bp_action_primary   = d2d_rc(ix + 10.f, y0 + 150.f, ix + iw - 10.f, y0 + 182.f);
                g_eco_rt.rc_bp_action_secondary = d2d_rc(ix + 10.f, y0 + 188.f, ix + iw - 10.f, y0 + 216.f);
                g_eco_rt.rc_bp_maint_btn        = d2d_rc(ix + 10.f, y0 + 224.f, ix + iw * 0.5f - 4.f, y0 + 252.f);
                g_eco_rt.rc_bp_roof_btn         = d2d_rc(ix + iw * 0.5f + 4.f, y0 + 224.f, ix + iw - 10.f, y0 + 252.f);
                g_eco_rt.rc_bp_naming_btn       = d2d_rc(ix + 10.f, y0 + 258.f, ix + iw - 10.f, y0 + 284.f);

                dof_draw_pill(rt, br, tx.f_btn, g_eco_rt.rc_bp_action_primary, pal.bg_btn_active, pal.gold_sel,
                              is_own ? (ru ? "Утвердить и построить / выкупить" : "Approve & Build / Buy Land")
                                     : (ru ? "Запросить у Совета директоров" : "Submit Board Request"));
                dof_draw_pill(rt, br, tx.f_small, g_eco_rt.rc_bp_action_secondary, pal.bg_btn, pal.border_main,
                              is_own ? (ru ? "Сменить специализацию / стиль трибуны" : "Cycle Specialization / Stand Style")
                                     : (ru ? "Настоять / Ультиматум Совету (риск доверия)" : "Insist / Board Ultimatum (Trust Risk)"));
                char mnt_l[64];
                snprintf(mnt_l, sizeof(mnt_l), ru ? "ТО кампуса: Ур.%u" : "Maintenance: Lv%u", static_cast<unsigned>(g_eco_state.campus.maintenance_level));
                dof_draw_pill(rt, br, tx.f_small, g_eco_rt.rc_bp_maint_btn, pal.bg_outer, pal.border_subtle, mnt_l);
                dof_draw_pill(rt, br, tx.f_small, g_eco_rt.rc_bp_roof_btn, pal.bg_outer, pal.border_subtle,
                              ru ? "Крыша (14 мес.)" : "Roof (14 mo)");
                dof_draw_pill(rt, br, tx.f_small, g_eco_rt.rc_bp_naming_btn, pal.bg_outer,
                              g_eco_state.campus.naming_rights_sold ? pal.text_muted : d2d_rgba(0.90f, 0.54f, 0.34f, 0.9f),
                              g_eco_state.campus.naming_rights_sold
                              ? (ru ? "Нейминг арены продан" : "Arena Naming Rights Sold")
                              : (ru ? "Продать нейминг арены (-9% доверие фанатов)" : "Sell Naming Rights (-9% Fan Trust)"));

                if (g_eco_state.campus.last_board_msg_en[0]) {
                    dof_draw_text_utf8(rt, br, tx.f_body_wrap,
                                       ru ? g_eco_state.campus.last_board_msg_ru : g_eco_state.campus.last_board_msg_en,
                                       d2d_rc(ix + 10.f, y0 + 292.f, ix + iw - 10.f, bot - 8.f), pal.gold_sel);
                }
            } else if (tab == 1u) {
                // TAB 2: VECTOR MERCH STUDIO (3 Detailed Club Jerseys + Limited Drop Preview) & P&L / PSR
                float lw2 = (fw - 24.f) * 0.56f;
                const EcoClubColors& cc = g_eco_rt.live_club_colors.from_native
                                        ? g_eco_rt.live_club_colors
                                        : EcoClubColors{ 0x1D4E89u, 0xF2F5F9u, 0xDEC060u, false };
                dof_draw_card(rt, br, d2d_rc(8.f, y0, 8.f + lw2, bot), pal);
                dof_draw_text_utf8(rt, br, tx.f_sub, ru ? "КЛУБНАЯ МЕРЧ-СТУДИЯ (3 КОМПЛЕКТА В ЦВЕТАХ КЛУБА И ДРОПЫ)" : "CLUB MERCH STUDIO (3 CLUB KITS & DROPS)",
                                   d2d_rc(16.f, y0 + 8.f, 8.f + lw2 - 10.f, y0 + 26.f), pal.gold_sel);

                const char* kSlots[3] = { ru ? "Домашняя" : "Home", ru ? "Гостевая" : "Away", ru ? "Третья" : "Third" };
                float kc_w = (lw2 - 32.f) / 3.f;
                float j_scale = (kc_w / 172.f);
                if (j_scale > 1.15f) j_scale = 1.15f;
                if (j_scale < 0.68f) j_scale = 0.68f;
                for (int s = 0; s < 3; ++s) {
                    float kx0 = 16.f + s * (kc_w + 8.f);
                    D2D1_RECT_F kcard = d2d_rc(kx0, y0 + 30.f, kx0 + kc_w, y0 + 204.f);
                    g_eco_rt.rc_mc_kit_slot[s] = kcard;
                    g_eco_rt.rc_mc_kit_card[s] = kcard;
                    bool sel = (g_eco_state.merch.active_kit_slot == static_cast<uint8_t>(s));
                    D2D1_COLOR_F kbg = sel ? ecogfx_lerp(pal.bg_outer, pal.gold_sel, 0.08f) : pal.bg_outer;
                    br->SetColor(&kbg); rt->FillRectangle(kcard, br);
                    br->SetColor(sel ? &pal.gold_sel : &pal.border_subtle); rt->DrawRectangle(kcard, br, sel ? 1.8f : 0.9f);
                    ecogfx_draw_detailed_jersey(rt, g_eco_d2d.fac, br, tx, g_eco_state.merch.kits[s],
                                                (kcard.left + kcard.right) * 0.5f, kcard.top + 80.f, j_scale,
                                                kSlots[s], sel, pal);
                }

                // Controls strip: Pattern (6) / Collar (3) / Palette / Price Tier
                float bw4 = (lw2 - 34.f) / 4.f;
                g_eco_rt.rc_mc_pat_btn   = d2d_rc(16.f,                 y0 + 210.f, 16.f + bw4,              y0 + 236.f);
                g_eco_rt.rc_mc_col_btn   = d2d_rc(22.f + bw4,           y0 + 210.f, 22.f + bw4 * 2.f,        y0 + 236.f);
                g_eco_rt.rc_mc_acc_btn   = d2d_rc(28.f + bw4 * 2.f,     y0 + 210.f, 28.f + bw4 * 3.f,        y0 + 236.f);
                g_eco_rt.rc_mc_price_btn = d2d_rc(34.f + bw4 * 3.f,     y0 + 210.f, lw2 - 2.f,               y0 + 236.f);
                dof_draw_pill(rt, br, tx.f_small, g_eco_rt.rc_mc_pat_btn,   pal.bg_btn,   pal.border_main, ru ? "Паттерн (6)" : "Pattern (6)");
                dof_draw_pill(rt, br, tx.f_small, g_eco_rt.rc_mc_col_btn,   pal.bg_btn,   pal.border_main, ru ? "Воротник (3)" : "Collar (3)");
                dof_draw_pill(rt, br, tx.f_small, g_eco_rt.rc_mc_acc_btn,   pal.bg_btn,   pal.border_main, ru ? "Цвета" : "Palette");
                dof_draw_pill(rt, br, tx.f_small, g_eco_rt.rc_mc_price_btn, pal.bg_outer, pal.gold_sel,    merch_price_name(g_eco_state.merch.price_tier, ru));

                // 3 Production Models
                for (int m = 0; m < 3; ++m) {
                    float my = y0 + 244.f + m * 28.f;
                    g_eco_rt.rc_mc_model[m] = d2d_rc(16.f, my, lw2 - 2.f, my + 24.f);
                    bool sel = (g_eco_state.merch.model == static_cast<uint8_t>(m));
                    dof_draw_pill(rt, br, tx.f_small, g_eco_rt.rc_mc_model[m],
                                  sel ? pal.bg_btn_active : pal.bg_outer, sel ? pal.gold_sel : pal.border_subtle,
                                  merch_model_name(static_cast<uint8_t>(m), ru));
                }

                // Limited Drops Buttons + Vector Drop Mini-Preview!
                const char* kDr[3] = { ru ? "Ретро-дроп" : "Retro Drop", ru ? "Чемпион. капсула" : "Champions Drop", ru ? "Дерби-шарф" : "Derby Scarf" };
                float dw = (lw2 - 26.f) / 3.f;
                for (int d = 0; d < 3; ++d) {
                    g_eco_rt.rc_mc_drop[d] = d2d_rc(16.f + d * (dw + 4.f), y0 + 332.f, 16.f + d * (dw + 4.f) + dw, y0 + 356.f);
                    dof_draw_pill(rt, br, tx.f_small, g_eco_rt.rc_mc_drop[d], pal.bg_btn, pal.border_main, kDr[d]);
                }
                if (bot - (y0 + 362.f) >= 54.f) {
                    ecogfx_draw_limited_drop_preview(rt, br, tx, d2d_rc(16.f, y0 + 362.f, lw2 - 2.f, bot - 8.f),
                                                     g_eco_state.merch.active_drop, cc, pal, ru);
                }

                // Right Column: Top-5 Real Squad Sellers (with volume bars) + P&L / 3-Year PSR Meter
                float rx2 = 16.f + lw2, rw2 = fw - rx2 - 8.f;
                dof_draw_card(rt, br, d2d_rc(rx2, y0, rx2 + rw2, y0 + 216.f), pal);
                dof_draw_text_utf8(rt, br, tx.f_sub, ru ? "ТОП-5 ПРОДАВАЕМЫХ ИГРОКОВ СОСТАВА:" : "TOP-5 SHIRT SELLERS (LIVE SQUAD):",
                                   d2d_rc(rx2 + 10.f, y0 + 8.f, rx2 + rw2 - 10.f, y0 + 28.f), pal.accent);
                int32_t max_sh = (g_eco_state.merch.top_seller_count > 0 && g_eco_state.merch.top_sellers[0].est_shirts_sold > 0)
                               ? g_eco_state.merch.top_sellers[0].est_shirts_sold : 1;
                for (int i = 0; i < g_eco_state.merch.top_seller_count && i < 5; ++i) {
                    const auto& ts = g_eco_state.merch.top_sellers[i];
                    float ry = y0 + 32.f + i * 35.f;
                    if (i & 1) { br->SetColor(&pal.bg_zebra); rt->FillRectangle(d2d_rc(rx2 + 8.f, ry, rx2 + rw2 - 8.f, ry + 32.f), br); }
                    char ln[160];
                    snprintf(ln, sizeof(ln), ru ? "%d. %s [%s]  —  ~%d шт." : "%d. %s [%s]  —  ~%d shirts",
                             i + 1, ts.name, ts.pos_tag, ts.est_shirts_sold);
                    dof_draw_text_utf8(rt, br, tx.f_small, ln, d2d_rc(rx2 + 12.f, ry, rx2 + rw2 - 12.f, ry + 18.f), pal.text_primary);
                    float bw = (rw2 - 24.f) * (static_cast<float>(ts.est_shirts_sold) / static_cast<float>(max_sh));
                    D2D1_COLOR_F bbg = pal.bg_outer, bfg = ecogfx_rgb(cc.primary_rgb, 0.85f);
                    br->SetColor(&bbg); rt->FillRectangle(d2d_rc(rx2 + 12.f, ry + 20.f, rx2 + rw2 - 12.f, ry + 27.f), br);
                    br->SetColor(&bfg); rt->FillRectangle(d2d_rc(rx2 + 12.f, ry + 20.f, rx2 + 12.f + bw, ry + 27.f), br);
                }

                // P&L & PSR Card
                float py2 = y0 + 224.f;
                dof_draw_card(rt, br, d2d_rc(rx2, py2, rx2 + rw2, bot), pal);
                dof_draw_text_utf8(rt, br, tx.f_sub, ru ? "ЕЖЕМЕСЯЧНЫЙ P&L И 3-ЛЕТНИЙ КОНТУР PSR / FFP:" : "MONTHLY P&L & 3-YEAR ROLLING PSR / FFP:",
                                   d2d_rc(rx2 + 10.f, py2 + 8.f, rx2 + rw2 - 10.f, py2 + 28.f), pal.gold_sel);
                char sc[28], sm[28], so[28], sd[28], stx[28], sn[28], s3y[28];
                dof_format_money_scaled(g_eco_state.pnl.last_month_campus_rev_gbp, mrate, msym, true, sc, sizeof(sc));
                dof_format_money_scaled(g_eco_state.pnl.last_month_merch_rev_gbp,  mrate, msym, true, sm, sizeof(sm));
                dof_format_money_scaled(-g_eco_state.pnl.last_month_opex_gbp,      mrate, msym, true, so, sizeof(so));
                dof_format_money_scaled(-g_eco_state.pnl.last_month_debt_svc_gbp,  mrate, msym, true, sd, sizeof(sd));
                dof_format_money_scaled(-g_eco_state.pnl.last_month_tax_gbp,       mrate, msym, true, stx, sizeof(stx));
                dof_format_money_scaled(g_eco_state.pnl.last_month_net_delta_gbp,  mrate, msym, true, sn, sizeof(sn));
                int64_t r3 = g_eco_state.pnl.psr_season_net_gbp[0] + g_eco_state.pnl.psr_season_net_gbp[1] + g_eco_state.pnl.psr_season_net_gbp[2];
                dof_format_money_scaled(r3, mrate, msym, true, s3y, sizeof(s3y));

                char pl1[220], pl2[220];
                snprintf(pl1, sizeof(pl1), ru ? "Кампус: %s | Мерч: %s | OPEX: %s | Долг: %s | Налог: %s"
                                              : "Campus: %s | Merch: %s | OPEX: %s | Debt: %s | Tax: %s", sc, sm, so, sd, stx);
                snprintf(pl2, sizeof(pl2), ru ? "Чистая дельта -> баланс: %s  |  PSR (3г): %s (%s)"
                                              : "Net Delta -> Balance: %s  |  PSR (3-Yr): %s (%s)",
                         sn, s3y,
                         g_eco_state.pnl.psr_status == 0 ? (ru ? "НОРМА" : "COMPLIANT")
                         : (g_eco_state.pnl.psr_status == 1 ? (ru ? "РИСК" : "WARNING") : (ru ? "САНКЦИЯ!" : "SANCTION!")));
                dof_draw_text_utf8(rt, br, tx.f_small, pl1, d2d_rc(rx2 + 10.f, py2 + 34.f, rx2 + rw2 - 10.f, py2 + 54.f), pal.text_primary);
                dof_draw_text_utf8(rt, br, tx.f_sub,   pl2, d2d_rc(rx2 + 10.f, py2 + 58.f, rx2 + rw2 - 10.f, py2 + 80.f),
                                   g_eco_state.pnl.psr_status == 2 ? d2d_rgba(0.94f, 0.36f, 0.38f, 1.f) : d2d_rgba(0.46f, 0.88f, 0.62f, 1.f));
                if (bot - (py2 + 88.f) >= 42.f) {
                    dof_draw_gauge(rt, br, tx, pal, rx2 + 10.f, py2 + 86.f, rw2 - 20.f,
                                   ru ? "Лояльность фанатов (CLUB_MANAGER_CONFIDENCE +0x3C)" : "Fan Loyalty (CLUB_MANAGER_CONFIDENCE +0x3C)",
                                   g_dof_state.fan_confidence);
                }
            } else if (tab == 2u) {
                // TAB 3: PERSONAL WEALTH (4 Asset Classes) & 3-TIER CLUB TAKEOVER MARKET
                float lw3 = (fw - 24.f) * 0.44f;
                dof_draw_card(rt, br, d2d_rc(8.f, y0, 8.f + lw3, bot), pal);
                char swg[32]; dof_format_money_scaled(g_eco_state.portfolio.last_weekly_wage_gbp, mrate, msym, false, swg, sizeof(swg));
                char wh[160];
                snprintf(wh, sizeof(wh), ru ? "ПОРТФЕЛЬ (з/п %s/нед, налог %d%%):" : "PORTFOLIO (Wage %s/wk, Tax %d%%):",
                         swg, owner_progressive_tax_pct_pure(g_eco_state.portfolio.last_weekly_wage_gbp));
                dof_draw_text_utf8(rt, br, tx.f_sub, wh, d2d_rc(16.f, y0 + 8.f, lw3, y0 + 28.f), pal.gold_sel);

                const char* kAss[4] = {
                    ru ? "Облигации (+3.5%, 0 риск)"     : "Bonds (+3.5%, 0 Drawdown)",
                    ru ? "Индексный фонд (+8%/-18%)"    : "Index Fund (+8% / -18%)",
                    ru ? "Недвижимость (+6% кэшфлоу)"   : "Real Estate (+6% Yield)",
                    ru ? "Венчур (x2.5 или списание)"   : "Venture (x2.5 or Write-off)"
                };
                int64_t vals[4] = { g_eco_state.portfolio.bonds_gbp, g_eco_state.portfolio.index_fund_gbp,
                                    g_eco_state.portfolio.real_estate_gbp, g_eco_state.portfolio.venture_gbp };
                for (int a = 0; a < 4; ++a) {
                    float ay = y0 + 36.f + a * 52.f;
                    char av[28]; dof_format_money_scaled(vals[a], mrate, msym, false, av, sizeof(av));
                    char al[120]; snprintf(al, sizeof(al), "%s: %s", kAss[a], av);
                    dof_draw_text_utf8(rt, br, tx.f_body, al, d2d_rc(16.f, ay, lw3, ay + 20.f), pal.text_primary);
                    g_eco_rt.rc_wl_buy[a]  = d2d_rc(16.f,  ay + 22.f, 126.f, ay + 44.f);
                    g_eco_rt.rc_wl_sell[a] = d2d_rc(134.f, ay + 22.f, 244.f, ay + 44.f);
                    dof_draw_pill(rt, br, tx.f_small, g_eco_rt.rc_wl_buy[a],  pal.bg_btn,   pal.border_main,   ru ? "Вложить 25%" : "Invest 25%");
                    dof_draw_pill(rt, br, tx.f_small, g_eco_rt.rc_wl_sell[a], pal.bg_outer, pal.border_subtle, ru ? "Вывести 50%" : "Sell 50%");
                }
                if (is_own) {
                    int64_t rem_psr = OWNER_PSR_3YR_INJECT_CAP_GBP - owner_get_3yr_injected_gbp_pure(g_eco_state.equity);
                    char sr[28]; dof_format_money_scaled(rem_psr > 0 ? rem_psr : 0, mrate, msym, false, sr, sizeof(sr));
                    g_eco_rt.rc_wl_inject = d2d_rc(16.f, y0 + 256.f, lw3 - 2.f, y0 + 286.f);
                    char ij[120]; snprintf(ij, sizeof(ij), ru ? "Акционерный заём в клуб (лимит PSR: %s)" : "Shareholder Loan -> Club (PSR Cap: %s)", sr);
                    dof_draw_pill(rt, br, tx.f_small, g_eco_rt.rc_wl_inject, pal.bg_btn_active, pal.gold_sel, ij);
                }

                // Right Column: 3-Tier Club Takeover Market
                float rx3 = 16.f + lw3, rw3 = fw - rx3 - 8.f;
                dof_draw_card(rt, br, d2d_rc(rx3, y0, rx3 + rw3, bot), pal);
                dof_draw_text_utf8(rt, br, tx.f_sub, ru ? "РЫНОК ПОКУПКИ КЛУБОВ (3 ТИРА ВХОДА):" : "CLUB TAKEOVER MARKET (3 ENTRY TIERS):",
                                   d2d_rc(rx3 + 10.f, y0 + 8.f, rx3 + rw3 - 10.f, y0 + 28.f), pal.accent);
                for (int m = 0; m < g_eco_rt.market_count && m < 6; ++m) {
                    const auto& mk = g_eco_rt.market[m];
                    float my = y0 + 34.f + m * 46.f;
                    if (my + 44.f > bot) break;
                    if (m & 1) { br->SetColor(&pal.bg_zebra); rt->FillRectangle(d2d_rc(rx3 + 6.f, my, rx3 + rw3 - 6.f, my + 42.f), br); }
                    char sv[24]; dof_format_money_scaled(mk.valuation_gbp, mrate, msym, false, sv, sizeof(sv));
                    char ml[160];
                    snprintf(ml, sizeof(ml), "T%u | %s (%s) | Rep %d%s",
                             static_cast<unsigned>(mk.tier), mk.club_name, sv, static_cast<int>(mk.club_rep),
                             mk.insider_tip ? (ru ? " [ИНСАЙД]" : " [INSIDER]") : (!mk.sale_window_open ? (ru ? " [ЗАКРЫТО]" : " [CLOSED]") : ""));
                    dof_draw_text_utf8(rt, br, tx.f_body, ml, d2d_rc(rx3 + 10.f, my + 2.f, rx3 + rw3 - 10.f, my + 20.f),
                                       mk.sale_window_open ? pal.text_primary : pal.text_muted);
                    g_eco_rt.rc_wl_mkt_buy[m]  = d2d_rc(rx3 + 10.f,  my + 21.f, rx3 + 110.f, my + 40.f);
                    g_eco_rt.rc_wl_mkt_cons[m] = d2d_rc(rx3 + 116.f, my + 21.f, rx3 + 236.f, my + 40.f);
                    g_eco_rt.rc_wl_mkt_lbo[m]  = d2d_rc(rx3 + 242.f, my + 21.f, rx3 + 348.f, my + 40.f);
                    dof_draw_pill(rt, br, tx.f_small, g_eco_rt.rc_wl_mkt_buy[m],  pal.bg_btn,   pal.border_main,   ru ? "100% Кэш" : "100% Cash");
                    dof_draw_pill(rt, br, tx.f_small, g_eco_rt.rc_wl_mkt_cons[m], pal.bg_outer, pal.border_subtle, ru ? "Консорц. 51%" : "Consortium 51%");
                    dof_draw_pill(rt, br, tx.f_small, g_eco_rt.rc_wl_mkt_lbo[m],  pal.bg_outer, pal.border_subtle, ru ? "LBO 28%" : "LBO 28%");
                }
            } else {
                // TAB 4: ADULT PERSONAL LIFE (NO SIMS!)
                float cw4 = (fw - 24.f) * 0.5f;
                // Card 1: Family & Relocation Friction
                dof_draw_card(rt, br, d2d_rc(8.f, y0, 8.f + cw4, y0 + 165.f), pal);
                dof_draw_text_utf8(rt, br, tx.f_sub, ru ? "1. СЕМЬЯ И ЦЕНА ПЕРЕЕЗДОВ" : "1. FAMILY & RELOCATION FRICTION",
                                   d2d_rc(16.f, y0 + 8.f, cw4, y0 + 28.f), pal.gold_sel);
                float fbw = (cw4 - 26.f) / 3.f;
                for (int f = 0; f < 3; ++f) {
                    g_eco_rt.rc_pl_fam[f] = d2d_rc(16.f + f * (fbw + 4.f), y0 + 34.f, 16.f + f * (fbw + 4.f) + fbw, y0 + 60.f);
                    bool sel = (g_eco_state.life.family_status == static_cast<uint8_t>(f));
                    dof_draw_pill(rt, br, tx.f_small, g_eco_rt.rc_pl_fam[f], sel ? pal.bg_btn_active : pal.bg_outer,
                                  sel ? pal.gold_sel : pal.border_subtle, pl_family_name(static_cast<uint8_t>(f), ru));
                }
                dof_draw_gauge(rt, br, tx, pal, 16.f, y0 + 68.f, cw4 - 18.f,
                               ru ? "Семейное напряжение" : "Relocation Strain", g_eco_state.life.family_strain);
                g_eco_rt.rc_pl_vac   = d2d_rc(16.f, y0 + 112.f, 16.f + (cw4 - 24.f) * 0.5f, y0 + 142.f);
                g_eco_rt.rc_pl_reloc = d2d_rc(22.f + (cw4 - 24.f) * 0.5f, y0 + 112.f, cw4, y0 + 142.f);
                dof_draw_pill(rt, br, tx.f_small, g_eco_rt.rc_pl_vac,   pal.bg_btn, pal.border_main, ru ? "Отпуск (снять стресс)" : "Take Break");
                dof_draw_pill(rt, br, tx.f_small, g_eco_rt.rc_pl_reloc, pal.bg_btn, pal.border_main, ru ? "Релокац. пакет" : "Relocation Package");

                // Card 2: Burnout & Health
                float rx4 = 16.f + cw4;
                dof_draw_card(rt, br, d2d_rc(rx4, y0, fw - 8.f, y0 + 165.f), pal);
                dof_draw_text_utf8(rt, br, tx.f_sub, ru ? "2. ВЫГОРАНИЕ И ЗДОРОВЬЕ (БОЛЬНИЧНЫЙ >=90)" : "2. BURNOUT & HEALTH (MEDICAL LEAVE >=90)",
                                   d2d_rc(rx4 + 10.f, y0 + 8.f, fw - 14.f, y0 + 28.f), pal.gold_sel);
                dof_draw_gauge(rt, br, tx, pal, rx4 + 10.f, y0 + 36.f, cw4 - 26.f,
                               ru ? "Уровень выгорания" : "Burnout Level", g_eco_state.life.burnout);
                g_eco_rt.rc_pl_deleg = d2d_rc(rx4 + 10.f, y0 + 82.f, fw - 16.f, y0 + 112.f);
                char dl[96];
                snprintf(dl, sizeof(dl), ru ? "Делегирование штабу: Ур.%d/2 (клик — сменить)" : "Staff Delegation: Lv%d/2 (click to cycle)", g_eco_state.life.delegation_level);
                dof_draw_pill(rt, br, tx.f_small, g_eco_rt.rc_pl_deleg, pal.bg_btn, pal.border_main, dl);
                char mlv[120];
                snprintf(mlv, sizeof(mlv),
                         ru ? "Эфф. вес на переговорах: %+d | Больничный: %d дн." : "Effective Negotiation Weight: %+d | Medical Leave: %d d",
                         pl_effective_negotiation_score_pure(g_eco_state.life), g_eco_state.life.medical_leave_days_left);
                dof_draw_text_utf8(rt, br, tx.f_body, mlv, d2d_rc(rx4 + 10.f, y0 + 122.f, fw - 16.f, y0 + 148.f), pal.accent);

                // Card 3: Lifestyle Tiers
                float y4b = y0 + 174.f;
                dof_draw_card(rt, br, d2d_rc(8.f, y4b, 8.f + cw4, bot), pal);
                dof_draw_text_utf8(rt, br, tx.f_sub, ru ? "3. УРОВЕНЬ ЖИЗНИ (4 ТИРА — BURN RATE vs ВЕС)" : "3. LIFESTYLE TIER (BURN RATE vs NEGOTIATION)",
                                   d2d_rc(16.f, y4b + 8.f, cw4, y4b + 28.f), pal.gold_sel);
                for (int t = 0; t < 4; ++t) {
                    float ty = y4b + 34.f + t * 28.f;
                    g_eco_rt.rc_pl_life[t] = d2d_rc(16.f, ty, cw4, ty + 24.f);
                    bool sel = (g_eco_state.life.lifestyle_tier == static_cast<uint8_t>(t));
                    char sb[24]; dof_format_money_scaled(pl_lifestyle_monthly_burn_gbp_pure(static_cast<uint8_t>(t)), mrate, msym, false, sb, sizeof(sb));
                    char tl[120];
                    snprintf(tl, sizeof(tl), "%s  |  %s/%s  |  %+d %s",
                             pl_lifestyle_name(static_cast<uint8_t>(t), ru), sb, ru ? "мес" : "mo",
                             pl_lifestyle_negotiation_bonus_pure(static_cast<uint8_t>(t)), ru ? "перег." : "neg.");
                    dof_draw_pill(rt, br, tx.f_small, g_eco_rt.rc_pl_life[t], sel ? pal.bg_btn_active : pal.bg_outer,
                                  sel ? pal.gold_sel : pal.border_subtle, tl);
                }

                // Card 4: Public Image & Insider Network
                dof_draw_card(rt, br, d2d_rc(rx4, y4b, fw - 8.f, bot), pal);
                dof_draw_text_utf8(rt, br, tx.f_sub, ru ? "4. ИМИДЖ, ФОНД И СЕТЬ КОНТАКТОВ" : "4. PUBLIC IMAGE, CHARITY & NETWORK",
                                   d2d_rc(rx4 + 10.f, y4b + 8.f, fw - 14.f, y4b + 28.f), pal.gold_sel);
                dof_draw_gauge(rt, br, tx, pal, rx4 + 10.f, y4b + 36.f, cw4 - 26.f,
                               ru ? "Сеть контактов (инсайды >=50)" : "Insider Network (Tips >=50)", g_eco_state.life.network_level);
                g_eco_rt.rc_pl_charity = d2d_rc(rx4 + 10.f, y4b + 80.f, fw - 16.f, y4b + 110.f);
                dof_draw_pill(rt, br, tx.f_small, g_eco_rt.rc_pl_charity,
                              g_eco_state.life.charity_foundation_active ? pal.bg_btn_active : pal.bg_btn, pal.gold_sel,
                              g_eco_state.life.charity_foundation_active
                              ? (ru ? "Благотворительный фонд города: АКТИВЕН" : "City Charity Foundation: ACTIVE")
                              : (ru ? "Основать благотворительный фонд города" : "Launch City Charity Foundation"));
                char s_son[140];
                snprintf(s_son, sizeof(s_son),
                         ru ? "Стаж карьеры: %d сез. | Наследие (10+ сез.): %s" : "Career Tenure: %d yrs | Legacy (10+ yrs): %s",
                         g_eco_state.life.seasons_in_career,
                         g_eco_state.life.academy_son_triggered ? g_eco_state.life.academy_son_name : (ru ? "ожидание" : "pending"));
                dof_draw_text_utf8(rt, br, tx.f_body, s_son, d2d_rc(rx4 + 10.f, y4b + 118.f, fw - 16.f, y4b + 144.f), pal.text_secondary);
            }

            if (g_eco_rt.last_toast[0]) {
                dof_draw_text_utf8(rt, br, tx.f_body, g_eco_rt.last_toast,
                                   d2d_rc(12.f, fh - 28.f, fw - 12.f, fh - 6.f), pal.gold_sel);
            }
        }

        HRESULT hr = rt->EndDraw(nullptr, nullptr);
        if (hr == D2DERR_RECREATE_TARGET) g_eco_d2d.release_rt();
    }
    EndPaint(hwnd, &ps);
}

static LRESULT CALLBACK eco_standalone_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_ERASEBKGND:    return 1;
        case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
        case WM_SETCURSOR:     SetCursor(LoadCursorA(nullptr, IDC_HAND)); return TRUE;
        case WM_PAINT:         eco_paint_ui(hwnd); return 0;
        case WM_MOUSEMOVE: {
            float fx = static_cast<float>(static_cast<int16_t>(LOWORD(lp)));
            float fy = static_cast<float>(static_cast<int16_t>(HIWORD(lp)));
            if (!g_eco_rt.hover_active) {
                TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hwnd, 0 };
                TrackMouseEvent(&tme);
            }
            bool mv = (!g_eco_rt.hover_active || fabsf(fx - g_eco_rt.hover_x) > 2.f || fabsf(fy - g_eco_rt.hover_y) > 2.f);
            g_eco_rt.hover_x = fx; g_eco_rt.hover_y = fy; g_eco_rt.hover_active = true;
            if (g_eco_rt.ui_mode == 2u && g_eco_rt.active_tab.load(std::memory_order_acquire) == 0u) {
                int nh = -2;
                for (int s = 0; s < 4; ++s) {
                    if (dof_pt_in_rc(fx, fy, g_eco_rt.live_cad_layout.rc_stands[s])) { nh = 10 + s; break; }
                }
                if (nh == -2 && dof_pt_in_rc(fx, fy, g_eco_rt.rc_bp_stadium)) nh = -1;
                if (nh == -2) {
                    for (int i = 0; i < CAMPUS_MAX_PLOTS; ++i) {
                        if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_bp_plots[i])) { nh = i; break; }
                    }
                }
                if (nh != g_eco_state.campus.hovered_plot) {
                    g_eco_state.campus.hovered_plot = nh;
                    mv = true;
                }
            }
            if (mv) InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        case WM_MOUSELEAVE:
            g_eco_rt.hover_active = false;
            g_eco_state.campus.hovered_plot = -2;
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        case WM_LBUTTONDOWN: {
            float fx = static_cast<float>(static_cast<int16_t>(LOWORD(lp)));
            float fy = static_cast<float>(static_cast<int16_t>(HIWORD(lp)));
            bool ru = dof_is_ru_active();
            bool is_own = eco_is_owner_mode() || g_eco_state.equity.is_owner;
            int32_t* p_bal = (dof_is_heap_ptr(g_eco_rt.live_cf_ptr) && dof_is_club_finance_vt(*reinterpret_cast<const uintptr_t*>(g_eco_rt.live_cf_ptr)))
                           ? reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(g_eco_rt.live_cf_ptr) + 0x04u) : nullptr;
            int32_t* p_rtb = (dof_is_heap_ptr(g_eco_rt.live_cf_ptr) && dof_is_club_finance_vt(*reinterpret_cast<const uintptr_t*>(g_eco_rt.live_cf_ptr)))
                           ? reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(g_eco_rt.live_cf_ptr) + 0x1Cu) : nullptr;

            if (g_eco_rt.ui_mode == 1u) {
                if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_sb_entry)) {
                    dof_close_hub_from_outside_click();
                    run_guarded_call(&eco_sync_live_inner, nullptr);
                    g_eco_rt.hub_opened_scid    = ir_get_active_scid();
                    g_eco_rt.hub_opened_scr_ptr = dof_get_active_screen_ptr_safe();
                    g_eco_rt.hub_open.store(true, std::memory_order_release);
                    eco_sync_standalone_ui(true);
                }
                return 0;
            }
            if (g_eco_rt.ui_mode != 2u) return 0;

            if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_close)) {
                g_eco_rt.hub_open.store(false, std::memory_order_release);
                eco_sync_standalone_ui(true);
                return 0;
            }
            for (int t = 0; t < 4; ++t) {
                if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_tabs[t])) {
                    g_eco_rt.active_tab.store(static_cast<uint8_t>(t), std::memory_order_release);
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
            }

            uint8_t tab = g_eco_rt.active_tab.load(std::memory_order_acquire);
            if (tab == 0u) {
                for (int l = 0; l < 3; ++l) {
                    if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_bp_layers[l])) {
                        g_eco_state.campus.view_layer   = static_cast<uint8_t>(l);
                        g_eco_state.campus.heatmap_mode = (l == 1);
                        InvalidateRect(hwnd, nullptr, FALSE);
                        return 0;
                    }
                }
                if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_bp_stadium)) {
                    g_eco_state.campus.selected_plot = -1;
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
                for (int i = 0; i < CAMPUS_MAX_PLOTS; ++i) {
                    if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_bp_plots[i])) {
                        g_eco_state.campus.selected_plot = i;
                        InvalidateRect(hwnd, nullptr, FALSE);
                        return 0;
                    }
                }
                if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_bp_action_primary)) {
                    int sp = g_eco_state.campus.selected_plot;
                    uint32_t gdate = g_orig_ir_mc_tick ? *reinterpret_cast<const uint32_t*>(VA_DOF_GAME_DATE_U32) : 0u;
                    int32_t aday = 0; dof_decode_fm_date(gdate, nullptr, nullptr, nullptr, &aday);
                    if (sp >= 0 && sp < CAMPUS_MAX_PLOTS && !g_eco_state.campus.plots[sp].land_owned) {
                        bool ok = campus_buy_land_plot_pure(g_eco_state.campus, sp, g_eco_rt.live_club_rep, p_bal);
                        snprintf(g_eco_rt.last_toast, sizeof(g_eco_rt.last_toast),
                                 ok ? (ru ? "Земельный участок выкуплен у города!" : "Municipal land plot purchased!")
                                    : (ru ? "Недостаточно средств клуба для выкупа земли." : "Insufficient club funds for land purchase."));
                    } else if (sp >= 0 && sp < CAMPUS_MAX_PLOTS) {
                        auto& pl = g_eco_state.campus.plots[sp];
                        uint8_t nb = (pl.building == CAMPUS_BLD_EMPTY) ? static_cast<uint8_t>(CAMPUS_BLD_MUSEUM_MEGASTORE + (sp % 6)) : pl.building;
                        uint8_t nlv = static_cast<uint8_t>(pl.level + 1);
                        int32_t cpx = campus_project_capex_gbp_pure(CBUILD_PLOT_UPGRADE, nb, nlv, g_eco_rt.live_club_rep);
                        uint8_t dmo = campus_project_duration_months_pure(CBUILD_PLOT_UPGRADE, nb, nlv);
                        campus_submit_project_pure(g_eco_state.campus, is_own, CBUILD_PLOT_UPGRADE, static_cast<uint8_t>(sp), nb,
                                                   cpx, dmo, p_bal, g_dof_state.board_pressure, 0.35f, g_eco_rt.live_club_rep,
                                                   aday, static_cast<uint32_t>(GetTickCount() % 100u));
                        snprintf(g_eco_rt.last_toast, sizeof(g_eco_rt.last_toast), "%s",
                                 ru ? g_eco_state.campus.last_board_msg_ru : g_eco_state.campus.last_board_msg_en);
                    } else {
                        int32_t cpx = campus_project_capex_gbp_pure(CBUILD_STAND, STAND_STYLE_VIP_SKYBOX, 2, g_eco_rt.live_club_rep);
                        uint8_t dmo = campus_project_duration_months_pure(CBUILD_STAND, STAND_STYLE_VIP_SKYBOX, 2);
                        campus_submit_project_pure(g_eco_state.campus, is_own, CBUILD_STAND, 0, STAND_STYLE_VIP_SKYBOX,
                                                   cpx, dmo, p_bal, g_dof_state.board_pressure, 0.35f, g_eco_rt.live_club_rep,
                                                   aday, static_cast<uint32_t>(GetTickCount() % 100u));
                        snprintf(g_eco_rt.last_toast, sizeof(g_eco_rt.last_toast), "%s",
                                 ru ? g_eco_state.campus.last_board_msg_ru : g_eco_state.campus.last_board_msg_en);
                    }
                    eco_save_sidecar_state();
                    InvalidateRect(hwnd, nullptr, FALSE);
                } else if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_bp_action_secondary)) {
                    if (!is_own) {
                        campus_insist_ultimatum_pure(g_eco_state.campus, &g_dof_state.board_pressure, static_cast<uint32_t>(GetTickCount() % 100u));
                        snprintf(g_eco_rt.last_toast, sizeof(g_eco_rt.last_toast), "%s",
                                 ru ? g_eco_state.campus.last_board_msg_ru : g_eco_state.campus.last_board_msg_en);
                    } else if (g_eco_state.campus.selected_plot >= 0) {
                        auto& pl = g_eco_state.campus.plots[g_eco_state.campus.selected_plot];
                        pl.specialization = static_cast<uint8_t>((pl.specialization % 3u) + 1u);
                    }
                    eco_save_sidecar_state();
                    InvalidateRect(hwnd, nullptr, FALSE);
                } else if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_bp_maint_btn)) {
                    g_eco_state.campus.maintenance_level = static_cast<uint8_t>((g_eco_state.campus.maintenance_level + 1u) % 3u);
                    eco_save_sidecar_state();
                    InvalidateRect(hwnd, nullptr, FALSE);
                } else if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_bp_roof_btn)) {
                    int32_t cpx = campus_project_capex_gbp_pure(CBUILD_ROOF, 0, 1, g_eco_rt.live_club_rep);
                    campus_submit_project_pure(g_eco_state.campus, is_own, CBUILD_ROOF, 0, 0, cpx, 14, p_bal,
                                               g_dof_state.board_pressure, 0.35f, g_eco_rt.live_club_rep, 0, static_cast<uint32_t>(GetTickCount() % 100u));
                    snprintf(g_eco_rt.last_toast, sizeof(g_eco_rt.last_toast), "%s",
                             ru ? g_eco_state.campus.last_board_msg_ru : g_eco_state.campus.last_board_msg_en);
                    eco_save_sidecar_state();
                    InvalidateRect(hwnd, nullptr, FALSE);
                } else if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_bp_naming_btn)) {
                    int16_t* p_nf = dof_is_heap_ptr(g_eco_rt.live_mconf_ptr)
                                  ? reinterpret_cast<int16_t*>(reinterpret_cast<uint8_t*>(g_eco_rt.live_mconf_ptr) + 0x3Cu) : nullptr;
                    if (campus_sell_naming_rights_pure(g_eco_state.campus, g_eco_rt.live_club_rep, p_nf, &g_dof_state.fan_confidence)) {
                        snprintf(g_eco_rt.last_toast, sizeof(g_eco_rt.last_toast),
                                 ru ? "Нейминг арены продан! Доход добавлен в P&L, доверие фанатов снизилось (-9%%)."
                                    : "Arena naming rights sold! Income added to P&L, fan trust dropped (-9%%).");
                        eco_save_sidecar_state();
                        InvalidateRect(hwnd, nullptr, FALSE);
                    }
                }
            } else if (tab == 1u) {
                for (int s = 0; s < 3; ++s) {
                    if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_mc_kit_slot[s])) {
                        g_eco_state.merch.active_kit_slot = static_cast<uint8_t>(s);
                        InvalidateRect(hwnd, nullptr, FALSE);
                        return 0;
                    }
                }
                auto& kit = g_eco_state.merch.kits[g_eco_state.merch.active_kit_slot % 3];
                if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_mc_pat_btn)) { kit.pattern = static_cast<uint8_t>((kit.pattern + 1u) % KIT_PAT_COUNT); eco_save_sidecar_state(); InvalidateRect(hwnd, nullptr, FALSE); }
                else if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_mc_col_btn)) { kit.collar = static_cast<uint8_t>((kit.collar + 1u) % 3u); eco_save_sidecar_state(); InvalidateRect(hwnd, nullptr, FALSE); }
                else if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_mc_acc_btn)) {
                    static const uint32_t kPal[5] = { 0x1D4E89u, 0x9E1B32u, 0x1E6B43u, 0x1A1E26u, 0xD4A017u };
                    int next_c = 0; for (int i = 0; i < 5; ++i) if (kit.primary_rgb == kPal[i]) { next_c = (i + 1) % 5; break; }
                    kit.primary_rgb = kPal[next_c]; eco_save_sidecar_state(); InvalidateRect(hwnd, nullptr, FALSE);
                } else if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_mc_price_btn)) {
                    g_eco_state.merch.price_tier = static_cast<uint8_t>((g_eco_state.merch.price_tier + 1u) % 4u);
                    eco_save_sidecar_state(); InvalidateRect(hwnd, nullptr, FALSE);
                }
                for (int m = 0; m < 3; ++m) {
                    if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_mc_model[m])) {
                        const char *eru = nullptr, *een = nullptr;
                        if (!merch_select_model_pure(g_eco_state.merch, g_eco_state.campus, static_cast<uint8_t>(m),
                                                     g_dof_state.season_year, g_eco_rt.live_club_rep, &eru, &een)) {
                            snprintf(g_eco_rt.last_toast, sizeof(g_eco_rt.last_toast), "%s", ru ? (eru ? eru : "") : (een ? een : ""));
                        } else {
                            snprintf(g_eco_rt.last_toast, sizeof(g_eco_rt.last_toast), "%s", merch_model_name(static_cast<uint8_t>(m), ru));
                            eco_save_sidecar_state();
                        }
                        InvalidateRect(hwnd, nullptr, FALSE);
                    }
                }
                for (int d = 0; d < 3; ++d) {
                    if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_mc_drop[d])) {
                        int32_t dr = merch_launch_drop_pure(g_eco_state.merch, static_cast<uint8_t>(d + 1), g_eco_rt.live_club_rep, g_dof_hof.trophies_won > 0);
                        snprintf(g_eco_rt.last_toast, sizeof(g_eco_rt.last_toast),
                                 dr > 0 ? (ru ? "Лимитированный дроп запущен — выручка попадёт в P&L!" : "Limited drop launched — revenue queued for P&L!")
                                        : (ru ? "Чемпионская капсула требует выигранного трофея!" : "Champions Capsule requires a trophy!"));
                        eco_save_sidecar_state(); InvalidateRect(hwnd, nullptr, FALSE);
                    }
                }
            } else if (tab == 2u) {
                for (int a = 0; a < 4; ++a) {
                    if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_wl_buy[a])) {
                        int64_t amt = g_eco_state.portfolio.cash_gbp / 4LL;
                        if (amt > 0 && owner_allocate_asset_pure(g_eco_state.portfolio, a, amt)) { eco_save_sidecar_state(); InvalidateRect(hwnd, nullptr, FALSE); }
                    } else if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_wl_sell[a])) {
                        int64_t cur = (a == 0) ? g_eco_state.portfolio.bonds_gbp : (a == 1 ? g_eco_state.portfolio.index_fund_gbp : (a == 2 ? g_eco_state.portfolio.real_estate_gbp : g_eco_state.portfolio.venture_gbp));
                        if (cur > 0 && owner_allocate_asset_pure(g_eco_state.portfolio, a, -(cur / 2LL))) { eco_save_sidecar_state(); InvalidateRect(hwnd, nullptr, FALSE); }
                    }
                }
                if (is_own && dof_pt_in_rc(fx, fy, g_eco_rt.rc_wl_inject)) {
                    int64_t req = g_eco_state.portfolio.cash_gbp / 2LL;
                    int64_t got = owner_inject_shareholder_loan_pure(g_eco_state.portfolio, g_eco_state.equity, g_dof_state.season_year, req, p_bal, p_rtb);
                    snprintf(g_eco_rt.last_toast, sizeof(g_eco_rt.last_toast),
                             got > 0 ? (ru ? "Акционерный заём зачислен (в пределах лимита PSR)." : "Shareholder loan injected (within PSR cap).")
                                     : (ru ? "Лимит PSR/FFP исчерпан или нет личных средств!" : "PSR/FFP cap reached or insufficient personal cash!"));
                    eco_save_sidecar_state(); InvalidateRect(hwnd, nullptr, FALSE);
                }
                for (int m = 0; m < g_eco_rt.market_count && m < 6; ++m) {
                    int act = -1;
                    if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_wl_mkt_buy[m]))       act = OWNER_BUY_DIRECT;
                    else if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_wl_mkt_cons[m])) act = OWNER_BUY_CONSORTIUM;
                    else if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_wl_mkt_lbo[m]))  act = OWNER_BUY_LBO;
                    if (act >= 0) {
                        OwnerTakeoverQuote q{};
                        if (owner_execute_takeover_pure(g_eco_state.portfolio, g_eco_state.equity, g_eco_rt.market[m], static_cast<OwnerBuyStructure>(act), &q)) {
                            snprintf(g_eco_rt.last_toast, sizeof(g_eco_rt.last_toast),
                                     ru ? "Сделка закрыта! Вы владелец %s (%u%% акций)!" : "Takeover complete! You own %s (%u%% equity)!",
                                     g_eco_rt.market[m].club_name, static_cast<unsigned>(q.equity_pct));
                            eco_save_sidecar_state();
                        } else {
                            snprintf(g_eco_rt.last_toast, sizeof(g_eco_rt.last_toast), "%s",
                                     ru ? (q.reject_reason_ru ? q.reject_reason_ru : "") : (q.reject_reason_en ? q.reject_reason_en : ""));
                        }
                        InvalidateRect(hwnd, nullptr, FALSE);
                        break;
                    }
                }
            } else {
                for (int f = 0; f < 3; ++f) {
                    if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_pl_fam[f])) { g_eco_state.life.family_status = static_cast<uint8_t>(f); eco_save_sidecar_state(); InvalidateRect(hwnd, nullptr, FALSE); }
                }
                for (int t = 0; t < 4; ++t) {
                    if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_pl_life[t])) { g_eco_state.life.lifestyle_tier = static_cast<uint8_t>(t); eco_save_sidecar_state(); InvalidateRect(hwnd, nullptr, FALSE); }
                }
                if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_pl_deleg))   { g_eco_state.life.delegation_level = (g_eco_state.life.delegation_level + 1) % 3; eco_save_sidecar_state(); InvalidateRect(hwnd, nullptr, FALSE); }
                if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_pl_vac))     { pl_take_vacation_or_reloc_pkg_pure(g_eco_state.life, g_eco_state.portfolio, false); eco_save_sidecar_state(); InvalidateRect(hwnd, nullptr, FALSE); }
                if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_pl_reloc))   { pl_take_vacation_or_reloc_pkg_pure(g_eco_state.life, g_eco_state.portfolio, true);  eco_save_sidecar_state(); InvalidateRect(hwnd, nullptr, FALSE); }
                if (dof_pt_in_rc(fx, fy, g_eco_rt.rc_pl_charity)) { g_eco_state.life.charity_foundation_active = !g_eco_state.life.charity_foundation_active; eco_save_sidecar_state(); InvalidateRect(hwnd, nullptr, FALSE); }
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

    uint8_t want_mode = 0u;
    if (active && !intro_vis && !hd2d_vis && !ir_is_simulating() && !ir_is_modal_open()) {
        if (hub_open) want_mode = 2u;
        else if (!dof_is_hub_open()) want_mode = 1u;
    }

    HWND ch = g_eco_rt.ui_hwnd.load(std::memory_order_acquire);
    if (want_mode == 0u) {
        g_eco_rt.ui_mode = 0u;
        if (ch && IsWindow(ch) && IsWindowVisible(ch)) {
            ShowWindow(ch, SW_HIDE);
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
    int rx = dlay.sb_x, ry = dlay.sb_y, rw = dlay.sb_w, rh = 26;
    if (want_mode == 1u) {
        // Place neatly above DoF sidebar item if DoF is also active — ZERO overlap!
        ry = g_dof_cfg.active ? (dlay.sb_y - 30) : dlay.sb_y;
        if (ry < 330) ry = 330;
    } else {
        rx = dlay.hub_x; ry = dlay.hub_y; rw = dlay.hub_w; rh = dlay.hub_h;
    }

    int px = rx, py = ry, pw = rw, ph = rh;
    display_map_overlay_rect(static_cast<int16_t>(rx), static_cast<int16_t>(ry),
                             static_cast<int16_t>(rw), static_cast<int16_t>(rh), &px, &py, &pw, &ph);
    if (pw < 80 || ph < 18) return;

    if (!ch || !IsWindow(ch)) {
        static const wchar_t kCls[] = L"FM2006_EcoHub_D2D";
        HINSTANCE hInst = GetModuleHandleW(nullptr);
        if (!g_eco_rt.ui_cls_reg) {
            WNDCLASSEXW wc{}; wc.cbSize = sizeof(wc); wc.style = CS_OWNDC;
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

static bool eco_handle_keydown(WPARAM vk) {
    if (!eco_is_any_enabled()) return false;
    bool ctrl  = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
    bool shift = (GetKeyState(VK_SHIFT)   & 0x8000) != 0;
    bool in_pitch = g_hd2d_pitch_visible.load(std::memory_order_acquire);
    if ((vk == VK_F10 && !in_pitch) || (ctrl && shift && vk == 'E')) {
        bool next = !g_eco_rt.hub_open.load(std::memory_order_acquire);
        if (next) {
            dof_close_hub_from_outside_click();
            run_guarded_call(&eco_sync_live_inner, nullptr);
            g_eco_rt.hub_opened_scid    = ir_get_active_scid();
            g_eco_rt.hub_opened_scr_ptr = dof_get_active_screen_ptr_safe();
        }
        g_eco_rt.hub_open.store(next, std::memory_order_release);
        eco_sync_standalone_ui(true);
        return true;
    }
    if (g_eco_rt.hub_open.load(std::memory_order_acquire)) {
        if (vk == VK_ESCAPE) {
            g_eco_rt.hub_open.store(false, std::memory_order_release);
            eco_sync_standalone_ui(true);
            return true;
        }
        if (vk >= '1' && vk <= '4') {
            g_eco_rt.active_tab.store(static_cast<uint8_t>(vk - '1'), std::memory_order_release);
            eco_sync_standalone_ui(true);
            return true;
        }
    }
    return false;
}

static void eco_poll_ui_from_wndproc(bool force) {
    if (!eco_is_any_enabled()) {
        if (g_eco_rt.ui_mode != 0u) eco_sync_standalone_ui(false);
        return;
    }
    DWORD now = GetTickCount();
    if (!force && (now - g_eco_rt.last_poll_ms) < 200u) return;
    g_eco_rt.last_poll_ms = now;

    if (!g_mbg_intro_active.load(std::memory_order_acquire) && !g_hd2d_pitch_visible.load(std::memory_order_acquire)) {
        if (g_eco_rt.hub_open.load(std::memory_order_acquire)) {
            int32_t cur_scid    = ir_get_active_scid();
            const void* cur_scr = dof_get_active_screen_ptr_safe();
            if (dof_should_autodismiss_on_screen_change_pure(true, g_eco_rt.hub_opened_scid, g_eco_rt.hub_opened_scr_ptr,
                                                             cur_scid, cur_scr)) {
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
    g_eco_cad_cache.release();
    g_eco_d2d.release_all();
    HWND ch = g_eco_rt.ui_hwnd.exchange(nullptr, std::memory_order_acq_rel);
    if (ch && IsWindow(ch)) DestroyWindow(ch);
}

static void eco_set_submodules_live(bool campus_en, bool pl_en, bool merch_en, bool persist_ini) {
    g_eco_cfg.campus_enabled        = campus_en;
    g_eco_cfg.personal_life_enabled = pl_en;
    g_eco_cfg.merch_enabled         = merch_en;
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
                                         campus_en, pl_en, merch_en);
    }
    log_newgame_diag("ECO_SUBMODULES_SET: mode=%s campus=%d life=%d merch=%d persisted=%d",
                     g_dof_cfg.mode_str, campus_en ? 1 : 0, pl_en ? 1 : 0, merch_en ? 1 : 0, persist_ini ? 1 : 0);
    eco_sync_standalone_ui(true);
}

// -----------------------------------------------------------------------------
// 5. L6 Live Auto-Verify Engine (Strictly Gated by FM2006_V055_AUTO_VERIFY=1!)
//    ZERO threads, ZERO timers, ZERO overhead in normal gameplay!
// -----------------------------------------------------------------------------
struct EcoAvState {
    bool     enabled;
    bool     timer_armed;
    bool     finalized;
    uint8_t  phase; // 0=wait intro, 1=wait load, 2=run checks & exit
    DWORD    start_ms;
    DWORD    phase_ms;
    char     save_name[128];
    char     save_dir[MAX_PATH];
    DWORD    gdi0, user0, hnd0;
    uint32_t veh0;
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

static void CALLBACK eco_av_timer_proc(HWND hwnd, UINT /*msg*/, UINT_PTR /*id*/, DWORD /*tick*/) {
    if (!g_eco_av.enabled || g_eco_av.finalized) return;
    DWORD now = GetTickCount();
    if ((now - g_eco_av.start_ms) > 95000u) {
        eco_av_write_report_and_exit();
        return;
    }
    if (g_eco_av.phase == 0u) {
        if (g_mbg_intro_active.load(std::memory_order_acquire) && (now - g_eco_av.phase_ms) >= 1200u) {
            DofAvLoadCtx lc{};
            lc.save_name = g_eco_av.save_name;
            lc.save_dir  = g_eco_av.save_dir;
            run_guarded_call(&dof_av_load_save_inner, &lc);
            log_newgame_diag("V055_AV_LOAD: save=%s ok=%d", g_eco_av.save_name, lc.ok ? 1 : 0);
            g_eco_av.phase    = 1u;
            g_eco_av.phase_ms = now;
        }
    } else if (g_eco_av.phase == 1u) {
        if (!g_mbg_intro_active.load(std::memory_order_acquire) && (now - g_eco_av.phase_ms) >= 2200u) {
            g_eco_av.phase = 2u;
            run_guarded_call(&eco_av_run_all_7_live_checks_inner, nullptr);
            KillTimer(hwnd, ECO_AV_TIMER_ID);
            eco_av_write_report_and_exit();
        }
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
                g_eco_cfg.log_events            = GetPrivateProfileIntA("CareerMode",   "LogEvents", 1, ini_path) != 0;
            }
        }
    }

    char env[16] = {};
    if (GetEnvironmentVariableA("FM2006_V055_AUTO_VERIFY", env, sizeof(env)) > 0 && env[0] == '1') {
        g_eco_av.enabled = true;
        g_eco_cfg.campus_enabled        = true;
        g_eco_cfg.personal_life_enabled = true;
        g_eco_cfg.merch_enabled         = true;
        if (GetEnvironmentVariableA("FM2006_V055_SAVE_NAME", g_eco_av.save_name, sizeof(g_eco_av.save_name)) == 0) {
            snprintf(g_eco_av.save_name, sizeof(g_eco_av.save_name), "v055_autoverify_tmp");
        }
        GetEnvironmentVariableA("FM2006_V055_SAVE_DIR", g_eco_av.save_dir, sizeof(g_eco_av.save_dir));
    }
    if (GetEnvironmentVariableA("FM2006_ECO_ENABLE", env, sizeof(env)) > 0 && env[0] == '1') {
        g_eco_cfg.campus_enabled = g_eco_cfg.personal_life_enabled = g_eco_cfg.merch_enabled = true;
    }
    if (GetEnvironmentVariableA("FM2006_NO_ECO", env, sizeof(env)) > 0 && env[0] == '1') {
        g_eco_cfg.campus_enabled = g_eco_cfg.personal_life_enabled = g_eco_cfg.merch_enabled = false;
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
