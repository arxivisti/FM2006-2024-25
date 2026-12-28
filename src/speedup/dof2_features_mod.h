// =============================================================================
// Module 40B: DoF 2.0 Core Pure Engines (v0.5.5) — Save-Scoped Lock, Board
// Dossier, Coach Tactical DNA & Soft Influence (FD 27), Smart Bosman Fog-of-War
// =============================================================================
// Clean-Room (CC0 1.0). Zero local paths. Zero raw hex in user-facing UI text.
// All live FM 2006 (6.0.2f72973) offsets verified by Deep Engine Recon:
//   - CLUB (vt 0x010EFFCC): +0xFC Chairman*, +0x100 Directors*[] (+0x108 u8 cnt),
//     +0x118 CLUB_FINANCE* (STRICT vtable guard 0x010EFE14; reject stub 0x010EF344!)
//   - ACTUAL_CLUB_FINANCE (vt 0x010EFE14): +0x04 bal, +0x0C sugar_daddy u8,
//     +0x1C rem_tb, +0x20 season_tb, +0x24 transfer_rev_pct, +0x88 wage_bud,
//     +0x90 cur_wages, +0x17C ThisSeason FINANCE_RECORD, +0x1E0 LastSeason FINANCE_RECORD
//   - ACTUAL_NON_PLAYER (vt 0x010F87DC): +0x0E CA i16, +0x10 PA i16,
//     +0x12..+0x15 preferred/2nd/att/def formations (1..35), +0x3C NON_PLAYING_DATA*
//   - NON_PLAYING_DATA (vt 0x0108D3D4, +0x1C..+0x43):
//       Raw 1..20: +0x1C Attacking, +0x1D Business, +0x1E CoachingStyle,
//       +0x1F Directness, +0x20 Discipline, +0x21 Flamboyancy, +0x22 Interference,
//       +0x23 Marking, +0x24 Offside, +0x25 Patience, +0x26 Pressing,
//       +0x27 Resources, +0x28 Youngsters, +0x29 Determination, +0x2E Tempo,
//       +0x30 UseOfSubs, +0x31 Width, +0x33 HardnessOfTraining, +0x35 SquadRotation
//       CA-scaled int8 (0x00A67E80): +0x37 GK, +0x38 JudA, +0x39 JudP,
//       +0x3A ManM, +0x3B Motivating, +0x3C Physio, +0x3D TacK,
//       +0x3E..+0x43 Coaching (Att, Def, Fit, Men, Tec, Tac)
//   - PERSON_DATA ([p-0x38], vt 0x010B697C): +0x1C..+0x23
//       (Adaptability, Ambition, Loyalty, Pressure, Professionalism, Sportsmanship,
//        Temperament, Controversy)
//   - ACTUAL_PLAYER (vt 0x010F12F4): +0x08 cond, +0x0A match_fit, +0x0C jadedness i16,
//     +0x14 CA, +0x16 PA, +0x1C value, +0x28 morale u8, +0xAC PLAYING_DATA*
//   - PLAYING_DATA (vt 0x010BA73C, 0..100 -> (raw+2)*0.2):
//       +0x5E Dirtiness, +0x61 Consistency, +0x64 ImportantMatches,
//       +0x65 InjuryProneness, +0x66 Versatility
//   - RELATIONSHIPS ([p-0x34], StepArray of 8B entries: +0x00 target*, +0x05 type, +0x06 str):
//       1=FavPerson, 2=DislPerson, 3=FavClub, 4=DislClub
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <atomic>
#include <algorithm>

static constexpr uintptr_t VA_DOF2_VT_ACTUAL_CF_STRICT = 0x010EFE14u;
static constexpr uintptr_t VA_DOF2_VT_STUB_CF          = 0x010EF344u;
static constexpr uintptr_t VA_DOF2_VT_CLUB             = 0x010EFFCCu;

// Strict CLUB_FINANCE vtable guard: ALWAYS rejects inactive-league stub 0x010EF344!
static inline bool dof2_is_actual_cf_vt_strict(uintptr_t vt, bool allow_legacy_mock = false) {
    if (vt == VA_DOF2_VT_STUB_CF) return false;
    if (vt == VA_DOF2_VT_ACTUAL_CF_STRICT) return true;
    return allow_legacy_mock && (vt == 0x010EFE20u);
}

// Authentic FM 2006 0x00A67E80 (PERSON::vt[+0x260]) CA-scaled non-player attribute formula!
static inline uint8_t dof2_scale_np_attr_pure(int16_t ca, uint8_t raw_u8) {
    if (ca < 1) ca = 1;
    if (ca > 200) ca = 200;
    int raw_i8 = (raw_u8 >= 128u) ? (static_cast<int>(raw_u8) - 256) : static_cast<int>(raw_u8);
    double t = (static_cast<double>(ca) + 2.0 * static_cast<double>(raw_i8)) * 0.05 + 10.0;
    int v = static_cast<int>(floor(t * (0.1 * t + 1.0) / 3.0 + 0.5));
    if (v < 1) v = 1;
    if (v > 20) v = 20;
    return static_cast<uint8_t>(v);
}

// Authentic FM 2006 PLAYING_DATA hidden attribute scaling (0..100 raw -> 1..20)
static inline uint8_t dof2_scale_pl_hidden_pure(uint8_t raw_u8) {
    int v = static_cast<int>((static_cast<double>(raw_u8) + 2.0) * 0.2);
    if (v < 1) v = 1;
    if (v > 20) v = 20;
    return static_cast<uint8_t>(v);
}

// =============================================================================
// 1. SAVE-SCOPED MODE & MODULE LOCK (<save_name>.fm.ecosystem.json)
// =============================================================================
struct Dof2SaveLockConfig {
    bool    locked;                // true once bound to a save (blocks all in-save switching!)
    uint8_t career_mode;           // 0=manager, 1=dof, 2=owner
    uint8_t club_profile;          // 0=standard, 1=selling_club, 2=youth_project
    bool    campus_enabled;
    bool    personal_life_enabled;
    bool    merch_enabled;
    bool    train_med_enabled;
    bool    scouting_enabled;
    char    save_name[128];        // UTF-8 stem/filename for diagnostics & status display
};

struct Dof2SaveLockRuntime {
    std::atomic<bool> in_loaded_save{ false };
    std::atomic<bool> locked{ false };
    std::atomic<uint32_t> load_gen{ 0u };
    Dof2SaveLockConfig active_cfg; // Active save's locked config
    Dof2SaveLockConfig menu_cfg;   // User's Main Menu selection (used ONLY for new games!)
    wchar_t active_fm_path[MAX_PATH];
    wchar_t pending_fm_path[MAX_PATH];
    uint32_t applied_load_gen;
    bool     has_env_test_override;
    Dof2SaveLockConfig env_test_cfg;
};

static Dof2SaveLockRuntime g_dof2_lock = {};

static inline void dof2_build_ecosystem_sidecar_path_w(const wchar_t* fm_path, wchar_t* out_path, size_t cap) {
    if (!out_path || cap == 0) return;
    out_path[0] = L'\0';
    if (!fm_path || !fm_path[0]) return;
    _snwprintf(out_path, cap - 1, L"%ls.ecosystem.json", fm_path);
    out_path[cap - 1] = L'\0';
}

static inline const char* dof2_mode_str_en(uint8_t mode) {
    if (mode == 1u) return "Director of Football";
    if (mode == 2u) return "Club Owner";
    return "Manager";
}

static inline const char* dof2_mode_str_ru(uint8_t mode) {
    if (mode == 1u) return "Спортивный директор";
    if (mode == 2u) return "Владелец клуба";
    return "Менеджер";
}

static inline const char* dof2_mode_ini_token(uint8_t mode) {
    if (mode == 1u) return "dof";
    if (mode == 2u) return "owner";
    return "manager";
}

static inline bool dof2_serialize_save_lock_json(const Dof2SaveLockConfig& cfg, char* buf, size_t cap, size_t* out_len) {
    if (!buf || cap < 256) return false;
    const char* prof = (cfg.club_profile == 1u) ? "selling_club"
                     : ((cfg.club_profile == 2u) ? "youth_project" : "standard");
    int n = snprintf(buf, cap,
        "{\n"
        "  \"schema\": \"fm2006_ecosystem_lock_v1\",\n"
        "  \"locked\": %s,\n"
        "  \"mode\": \"%s\",\n"
        "  \"club_profile\": \"%s\",\n"
        "  \"campus\": %s,\n"
        "  \"personal_life\": %s,\n"
        "  \"merch\": %s,\n"
        "  \"train_med\": %s,\n"
        "  \"scouting\": %s\n"
        "}\n",
        cfg.locked ? "true" : "false",
        dof2_mode_ini_token(cfg.career_mode),
        prof,
        cfg.campus_enabled ? "true" : "false",
        cfg.personal_life_enabled ? "true" : "false",
        cfg.merch_enabled ? "true" : "false",
        cfg.train_med_enabled ? "true" : "false",
        cfg.scouting_enabled ? "true" : "false");
    if (n <= 0 || static_cast<size_t>(n) >= cap) return false;
    if (out_len) *out_len = static_cast<size_t>(n);
    return true;
}

static inline bool dof2_parse_save_lock_json(const char* buf, Dof2SaveLockConfig& out) {
    if (!buf || !buf[0]) return false;
    Dof2SaveLockConfig tmp{};
    tmp.locked = true;
    bool saw_mode = false, saw_locked = false;

    auto find_val = [&](const char* key) -> const char* {
        char pat[64];
        snprintf(pat, sizeof(pat), "\"%s\"", key);
        const char* p = strstr(buf, pat);
        if (!p) return nullptr;
        p += strlen(pat);
        while (*p == ' ' || *p == '\t' || *p == ':' || *p == '\r' || *p == '\n') ++p;
        return p;
    };

    if (const char* v = find_val("locked")) {
        saw_locked = true;
        tmp.locked = (_strnicmp(v, "true", 4) == 0 || *v == '1');
    }
    if (const char* v = find_val("mode")) {
        saw_mode = true;
        if (*v == '"') ++v;
        if (_strnicmp(v, "dof", 3) == 0)        tmp.career_mode = 1u;
        else if (_strnicmp(v, "owner", 5) == 0) tmp.career_mode = 2u;
        else                                    tmp.career_mode = 0u;
    }
    if (const char* v = find_val("club_profile")) {
        if (*v == '"') ++v;
        if (_strnicmp(v, "selling_club", 12) == 0)       tmp.club_profile = 1u;
        else if (_strnicmp(v, "youth_project", 13) == 0) tmp.club_profile = 2u;
        else                                             tmp.club_profile = 0u;
    }
    if (const char* v = find_val("campus"))        tmp.campus_enabled        = (_strnicmp(v, "true", 4) == 0 || *v == '1');
    if (const char* v = find_val("personal_life")) tmp.personal_life_enabled = (_strnicmp(v, "true", 4) == 0 || *v == '1');
    if (const char* v = find_val("merch"))         tmp.merch_enabled         = (_strnicmp(v, "true", 4) == 0 || *v == '1');
    if (const char* v = find_val("train_med"))     tmp.train_med_enabled     = (_strnicmp(v, "true", 4) == 0 || *v == '1');
    if (const char* v = find_val("scouting"))      tmp.scouting_enabled      = (_strnicmp(v, "true", 4) == 0 || *v == '1');

    if (!saw_mode && !saw_locked) return false;
    out = tmp;
    return true;
}

static inline bool dof2_write_save_lock_atomic_w(const wchar_t* sidecar_path, const Dof2SaveLockConfig& cfg) {
    if (!sidecar_path || !sidecar_path[0]) return false;
    char json_buf[1024] = {};
    size_t len = 0;
    if (!dof2_serialize_save_lock_json(cfg, json_buf, sizeof(json_buf), &len)) return false;

    wchar_t tmp_path[MAX_PATH] = {};
    _snwprintf(tmp_path, MAX_PATH - 1, L"%ls.tmp", sidecar_path);
    HANDLE h = CreateFileW(tmp_path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD wr = 0;
    BOOL ok = WriteFile(h, json_buf, static_cast<DWORD>(len), &wr, nullptr) && (wr == static_cast<DWORD>(len));
    if (ok) FlushFileBuffers(h);
    CloseHandle(h);
    if (!ok) { DeleteFileW(tmp_path); return false; }
    if (!MoveFileExW(tmp_path, sidecar_path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(tmp_path);
        return false;
    }
    return true;
}

static inline bool dof2_read_save_lock_safe_w(const wchar_t* sidecar_path, Dof2SaveLockConfig& out) {
    if (!sidecar_path || !sidecar_path[0]) return false;
    HANDLE h = CreateFileW(sidecar_path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    char buf[2048] = {};
    DWORD rd = 0;
    BOOL ok = ReadFile(h, buf, sizeof(buf) - 1, &rd, nullptr);
    CloseHandle(h);
    if (!ok || rd == 0) return false;
    buf[rd] = '\0';
    return dof2_parse_save_lock_json(buf, out);
}

// Pure Save-Scoped Lock Resolution:
//   * Existing save WITH valid sidecar -> exact locked config from sidecar (ZERO leakage!).
//   * Existing save WITHOUT sidecar -> pure vanilla Manager (locked=true, all modules=0),
//     unless an explicit automated harness env override is active.
static inline Dof2SaveLockConfig dof2_resolve_loaded_save_lock_pure(
    bool has_sidecar, const Dof2SaveLockConfig& sidecar_cfg,
    bool has_env_override, const Dof2SaveLockConfig& env_cfg) {
    if (has_sidecar) {
        Dof2SaveLockConfig c = sidecar_cfg;
        c.locked = true;
        return c;
    }
    if (has_env_override) {
        Dof2SaveLockConfig c = env_cfg;
        c.locked = true;
        return c;
    }
    Dof2SaveLockConfig vanilla{};
    vanilla.locked                = true;
    vanilla.career_mode           = 0u; // Pure vanilla Manager
    vanilla.club_profile          = 0u;
    vanilla.campus_enabled        = false;
    vanilla.personal_life_enabled = false;
    vanilla.merch_enabled         = false;
    return vanilla;
}

static inline bool dof2_is_mode_switch_locked() {
    return g_dof2_lock.in_loaded_save.load(std::memory_order_acquire) &&
           g_dof2_lock.locked.load(std::memory_order_acquire);
}

static inline bool dof2_is_active_dof_save_strict() {
    return g_dof2_lock.in_loaded_save.load(std::memory_order_acquire) &&
           g_dof2_lock.active_cfg.career_mode == 1u;
}

// =============================================================================
// 2. STRICT ACTUAL_CLUB_FINANCE (0x010EFE14) & FINANCE COCKPIT
// =============================================================================
struct Dof2FinanceSummary {
    bool    valid_actual_cf;
    int32_t balance_gbp;
    int32_t rem_tb_gbp;
    int32_t season_tb_gbp;
    int32_t transfer_rev_pct;      // CF+0x24 (0..100%)
    int32_t wage_budget_gbp;       // CF+0x88
    int32_t current_wages_gbp;     // CF+0x90
    uint8_t sugar_daddy;           // CF+0x0C
    int8_t  fin_status;            // CF+0x84 (-2..+3)
    uint8_t in_admin;              // CF+0x85
    uint8_t pfa_embargo;           // CF+0x265
    int64_t season_turnover_gbp;   // Non-transfer operating income (ThisSeason / LastSeason)
    int64_t season_wages_gbp;      // Total wages paid in period (or cur_wages * 52 fallback)
    float   wage_to_turnover_pct;  // 0..300%
};

static inline int64_t dof2_sum_finrec_operating_income(const uint8_t* rec) {
    // 10 operating income items inside FINANCE_RECORD (all 11 income items EXCEPT +0x58 Players Sold!)
    static const uint32_t kOpIncOffs[10] = {
        0x34u, 0x38u, 0x3Cu, 0x40u, 0x44u, 0x48u, 0x4Cu, 0x50u, 0x54u, 0x5Cu
    };
    int64_t s = 0;
    for (int i = 0; i < 10; ++i) {
        int32_t v = *reinterpret_cast<const int32_t*>(rec + kOpIncOffs[i]);
        if (v > 0 && v < 1000000000) s += v;
    }
    return s;
}

static inline bool dof2_read_finance_summary_pure(const void* cf_ptr, bool allow_legacy_mock, Dof2FinanceSummary& out) {
    memset(&out, 0, sizeof(out));
    if (!cf_ptr) return false;
    uintptr_t vt = *reinterpret_cast<const uintptr_t*>(cf_ptr);
    if (!dof2_is_actual_cf_vt_strict(vt, allow_legacy_mock)) {
        // Stub CLUB_FINANCE (0x010EF344): NEVER read past +0x04!
        out.valid_actual_cf = false;
        if (vt == VA_DOF2_VT_STUB_CF) {
            out.balance_gbp = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(cf_ptr) + 0x04u);
        }
        return false;
    }
    const uint8_t* cf = reinterpret_cast<const uint8_t*>(cf_ptr);
    out.valid_actual_cf   = true;
    out.balance_gbp       = *reinterpret_cast<const int32_t*>(cf + 0x04u);
    out.sugar_daddy       = cf[0x0Cu];
    out.rem_tb_gbp        = *reinterpret_cast<const int32_t*>(cf + 0x1Cu);
    out.season_tb_gbp     = *reinterpret_cast<const int32_t*>(cf + 0x20u);
    int32_t rpct          = *reinterpret_cast<const int32_t*>(cf + 0x24u);
    out.transfer_rev_pct  = (rpct >= 0 && rpct <= 100) ? rpct : 50;
    out.fin_status        = static_cast<int8_t>(cf[0x84u]);
    out.in_admin          = cf[0x85u];
    out.wage_budget_gbp   = *reinterpret_cast<const int32_t*>(cf + 0x88u);
    out.current_wages_gbp = *reinterpret_cast<const int32_t*>(cf + 0x90u);
    out.pfa_embargo       = cf[0x265u];

    int64_t inc_this = dof2_sum_finrec_operating_income(cf + 0x17Cu);
    int64_t inc_last = dof2_sum_finrec_operating_income(cf + 0x1E0u);
    int32_t w_this   = *reinterpret_cast<const int32_t*>(cf + 0x17Cu + 0x14u);
    int32_t w_last   = *reinterpret_cast<const int32_t*>(cf + 0x1E0u + 0x14u);

    if (inc_this >= inc_last && inc_this > 0) {
        out.season_turnover_gbp = inc_this;
        out.season_wages_gbp    = (w_this > 0) ? static_cast<int64_t>(w_this) : (static_cast<int64_t>(out.current_wages_gbp) * 52LL);
    } else if (inc_last > 0) {
        out.season_turnover_gbp = inc_last;
        out.season_wages_gbp    = (w_last > 0) ? static_cast<int64_t>(w_last) : (static_cast<int64_t>(out.current_wages_gbp) * 52LL);
    } else {
        out.season_turnover_gbp = 0;
        out.season_wages_gbp    = static_cast<int64_t>(out.current_wages_gbp) * 52LL;
    }

    if (out.season_turnover_gbp > 0 && out.season_wages_gbp > 0) {
        float ratio = (static_cast<float>(out.season_wages_gbp) / static_cast<float>(out.season_turnover_gbp)) * 100.0f;
        if (ratio < 0.0f) ratio = 0.0f;
        if (ratio > 300.0f) ratio = 300.0f;
        out.wage_to_turnover_pct = ratio;
    }
    return true;
}

// =============================================================================
// 3. LIVE BOARD & CHAIRMAN DOSSIER (CLUB+0xFC / CLUB+0x100)
// =============================================================================
struct Dof2BoardDossier {
    bool    has_chairman;
    int32_t chairman_uid;
    uint8_t chairman_job_role;     // 0x04 Chairman (or 0x06/0x08/0x0A director fallback)
    char    chairman_name[80];
    int     director_count;        // Number of Directors in CLUB+0x100
    // Real NON_PLAYING_DATA attributes (1..20)
    uint8_t business;              // +0x1D
    uint8_t interference;          // +0x22
    uint8_t patience;              // +0x25
    uint8_t resources;             // +0x27
    // Real PERSON_DATA hidden attributes (1..20)
    uint8_t ambition;              // +0x1D
    uint8_t loyalty;               // +0x1E
    uint8_t controversy;           // +0x23
    // From ACTUAL_CLUB_FINANCE (strict 0x010EFE14 guard)
    uint8_t sugar_daddy;           // CF+0x0C
};

enum Dof2BoardReqKind : uint8_t {
    DOF2_BREQ_BUDGET   = 0,        // Extra transfer budget
    DOF2_BREQ_REV_PCT  = 1,        // Higher % transfer revenue retained (CF+0x24)
    DOF2_BREQ_SCOUTING = 2,        // Expand scouting network
};

struct Dof2BoardReqResult {
    bool    approved;
    int     chance_pct;            // 5..95%
    int32_t budget_delta_gbp;      // For DOF2_BREQ_BUDGET
    int     rev_pct_delta;         // For DOF2_BREQ_REV_PCT (+5..+15%)
    int     board_delta;           // Impact on board trust/pressure
    char    reason_ru[180];
    char    reason_en[180];
};

static inline const char* dof2_attr_tier_ru(uint8_t v, bool is_resources) {
    if (is_resources) {
        if (v >= 16u) return "Большие";
        if (v >= 12u) return "Хорошие";
        if (v >= 8u)  return "Средние";
        return "Скромные";
    }
    if (v >= 16u) return "Очень высокое";
    if (v >= 12u) return "Высокое";
    if (v >= 8u)  return "Среднее";
    return "Низкое";
}

static inline const char* dof2_attr_tier_en(uint8_t v, bool is_resources) {
    if (is_resources) {
        if (v >= 16u) return "Ample";
        if (v >= 12u) return "Good";
        if (v >= 8u)  return "Average";
        return "Limited";
    }
    if (v >= 16u) return "Very high";
    if (v >= 12u) return "High";
    if (v >= 8u)  return "Moderate";
    return "Low";
}

// Patience multiplier on losing-streak board pressure (1..20 -> 1.45x harsh .. 0.65x forgiving)
static inline float dof2_patience_pressure_mult_pure(uint8_t patience) {
    int p = (patience >= 1u && patience <= 20u) ? static_cast<int>(patience) : 10;
    if (p <= 6)  return 1.45f;
    if (p <= 9)  return 1.20f;
    if (p <= 13) return 1.00f;
    if (p <= 16) return 0.80f;
    return 0.65f;
}

// Patience adjustment on End-of-Season Verdict score (impatient chairman demands higher score!)
static inline int dof2_patience_review_adj_pure(uint8_t patience) {
    int p = (patience >= 1u && patience <= 20u) ? static_cast<int>(patience) : 10;
    return (p - 10) / 2; // -4 for Patience 2, +5 for Patience 20
}

// Deterministic Board Request evaluation strictly driven by REAL Chairman Patience/Resources/Business/Interference!
static inline Dof2BoardReqResult dof2_eval_board_request_pure(
    const Dof2BoardDossier& bd, int board_conf_100, int32_t balance_gbp,
    int32_t cur_rev_pct, Dof2BoardReqKind kind, uint32_t deterministic_roll_0_99) {
    Dof2BoardReqResult r{};
    int res_v = (bd.resources    >= 1u && bd.resources    <= 20u) ? static_cast<int>(bd.resources)    : 10;
    int bus_v = (bd.business     >= 1u && bd.business     <= 20u) ? static_cast<int>(bd.business)     : 10;
    int int_v = (bd.interference >= 1u && bd.interference <= 20u) ? static_cast<int>(bd.interference) : 10;
    int amb_v = (bd.ambition     >= 1u && bd.ambition     <= 20u) ? static_cast<int>(bd.ambition)     : 10;

    int chance = 22 + (board_conf_100 - 50) / 2;
    if (kind == DOF2_BREQ_BUDGET) {
        chance += (res_v - 10) * 3 + (amb_v - 10) * 2 - (int_v - 10) + (bd.sugar_daddy ? 22 : 0);
        if (balance_gbp <= 0 && !bd.sugar_daddy) chance -= 28;
        else if (balance_gbp > 2000000) chance += 10;
    } else if (kind == DOF2_BREQ_REV_PCT) {
        chance += (res_v - 10) * 2 + (bus_v - 10) * 2 - (cur_rev_pct > 75 ? 18 : 0) + (bd.sugar_daddy ? 12 : 0);
        if (cur_rev_pct >= 95) chance = 5;
    } else {
        chance += (bus_v - 10) * 3 + (amb_v - 10) * 2 + (res_v - 10);
    }
    if (chance < 5)  chance = 5;
    if (chance > 95) chance = 95;
    r.chance_pct = chance;
    r.approved   = (static_cast<int>(deterministic_roll_0_99 % 100u) < chance);

    if (r.approved) {
        r.board_delta = -2;
        if (kind == DOF2_BREQ_BUDGET) {
            int64_t base_b = (balance_gbp > 100000) ? (balance_gbp / 8) : 50000;
            int64_t boost  = (base_b * (60 + res_v * 4)) / 100;
            if (bd.sugar_daddy) boost = (boost * 145) / 100;
            if (boost < 25000) boost = 25000;
            if (boost > 15000000) boost = 15000000;
            r.budget_delta_gbp = static_cast<int32_t>(boost);
            snprintf(r.reason_ru, sizeof(r.reason_ru), "Совет директоров выделил дополнительные деньги на трансферы.", chance, res_v);
            snprintf(r.reason_en, sizeof(r.reason_en), "The board has made more money available for transfers.", chance, res_v);
        } else if (kind == DOF2_BREQ_REV_PCT) {
            int step = (res_v >= 15 || bd.sugar_daddy) ? 15 : ((res_v >= 10) ? 10 : 5);
            if (cur_rev_pct + step > 95) step = (95 - cur_rev_pct > 0) ? (95 - cur_rev_pct) : 0;
            r.rev_pct_delta = step;
            snprintf(r.reason_ru, sizeof(r.reason_ru), "Совет директоров увеличил долю от продаж.", step, chance);
            snprintf(r.reason_en, sizeof(r.reason_en), "The board has increased your share of transfer revenue.", step, chance);
        } else {
            snprintf(r.reason_ru, sizeof(r.reason_ru), "Совет директоров согласился расширить скаутский штаб.", bus_v);
            snprintf(r.reason_en, sizeof(r.reason_en), "The board has agreed to expand the scouting staff.", bus_v);
        }
    } else {
        r.board_delta = (int_v >= 14) ? -6 : -3;
        snprintf(r.reason_ru, sizeof(r.reason_ru),
                 "Совет директоров отклонил запрос.", chance, res_v, int_v);
        snprintf(r.reason_en, sizeof(r.reason_en),
                 "The board has turned down your request.", chance, res_v, int_v);
    }
    return r;
}

// =============================================================================
// 4. COACH TACTICAL DNA PASSPORT & ANTI-ARCADE SOFT INFLUENCE (FD 27)
// =============================================================================
struct Dof2CoachDna {
    uint8_t form_pref;             // +0x12
    uint8_t form_second;           // +0x13
    uint8_t form_attacking;        // +0x14
    uint8_t form_defensive;        // +0x15
    int16_t ca;                    // +0x0E
    // Raw 1..20 NON_PLAYING_DATA tendencies
    uint8_t attacking;             // +0x1C
    uint8_t directness;            // +0x1F
    uint8_t discipline;            // +0x20
    uint8_t pressing;              // +0x26
    uint8_t youngsters;            // +0x28
    uint8_t determination;         // +0x29
    uint8_t tempo;                 // +0x2E
    uint8_t use_of_subs;           // +0x30
    uint8_t width;                 // +0x31
    uint8_t training_hardness;     // +0x33
    uint8_t squad_rotation;        // +0x35
    // CA-scaled (0x00A67E80) professional attributes
    uint8_t coaching_gk;           // +0x37
    uint8_t jud_ability;           // +0x38
    uint8_t jud_potential;         // +0x39
    uint8_t man_management;        // +0x3A
    uint8_t motivating;            // +0x3B
    uint8_t tactical_knowledge;    // +0x3D
    uint8_t coach_att;             // +0x3E
    uint8_t coach_def;             // +0x3F
    uint8_t coach_fit;             // +0x40
    uint8_t coach_men;             // +0x41
    uint8_t coach_tec;             // +0x42
    uint8_t coach_tac;             // +0x43
    // Hidden PERSON_DATA ([p-0x38])
    uint8_t pd_ambition;           // +0x1D
    uint8_t pd_loyalty;            // +0x1E
    uint8_t pd_temperament;        // +0x22
    // Authentic FM06 coaching star rating (0.5 .. 5.0 in half-stars -> 1..10 half-stars)
    uint8_t best_training_half_stars;
};

static inline uint8_t dof2_compute_training_half_stars_pure(const Dof2CoachDna& d) {
    // Authentic FM 2006 0x00887640 style weighting: primary category attr * 9 + (Det + Disc + Mot) * 2
    uint8_t best_cat = std::max({ d.coach_att, d.coach_def, d.coach_fit, d.coach_men, d.coach_tec, d.coach_tac, d.coaching_gk });
    int ddm = static_cast<int>(d.determination) + static_cast<int>(d.discipline) + static_cast<int>(d.motivating);
    int score = static_cast<int>(best_cat) * 9 + ddm * 2; // Max = 180 + 120 = 300
    int hs = (score * 10 + 140) / 285;
    if (hs < 1) hs = 1;
    if (hs > 10) hs = 10;
    return static_cast<uint8_t>(hs);
}

static inline void dof2_fill_coach_dna_from_buffers_pure(
    const uint8_t* np_hdr_20, const uint8_t* npd_44, const uint8_t* pdata_24, Dof2CoachDna& out) {
    memset(&out, 0, sizeof(out));
    auto c20 = [](uint8_t v, uint8_t fb) -> uint8_t { return (v >= 1u && v <= 20u) ? v : fb; };
    if (np_hdr_20) {
        int16_t ca = *reinterpret_cast<const int16_t*>(np_hdr_20 + 0x0Eu);
        out.ca             = (ca >= 1 && ca <= 200) ? ca : 100;
        out.form_pref      = np_hdr_20[0x12u];
        out.form_second    = np_hdr_20[0x13u];
        out.form_attacking = np_hdr_20[0x14u];
        out.form_defensive = np_hdr_20[0x15u];
    } else {
        out.ca = 100; out.form_pref = 3u;
    }
    if (npd_44) {
        out.attacking         = c20(npd_44[0x1Cu], 11u);
        out.directness        = c20(npd_44[0x1Fu], 10u);
        out.discipline        = c20(npd_44[0x20u], 11u);
        out.pressing          = c20(npd_44[0x26u], 11u);
        out.youngsters        = c20(npd_44[0x28u], 11u);
        out.determination     = c20(npd_44[0x29u], 11u);
        out.tempo             = c20(npd_44[0x2Eu], 10u);
        out.use_of_subs       = c20(npd_44[0x30u], 11u);
        out.width             = c20(npd_44[0x31u], 10u);
        out.training_hardness = c20(npd_44[0x33u], 11u);
        out.squad_rotation    = c20(npd_44[0x35u], 10u);

        out.coaching_gk        = dof2_scale_np_attr_pure(out.ca, npd_44[0x37u]);
        out.jud_ability        = dof2_scale_np_attr_pure(out.ca, npd_44[0x38u]);
        out.jud_potential      = dof2_scale_np_attr_pure(out.ca, npd_44[0x39u]);
        out.man_management     = dof2_scale_np_attr_pure(out.ca, npd_44[0x3Au]);
        out.motivating         = dof2_scale_np_attr_pure(out.ca, npd_44[0x3Bu]);
        out.tactical_knowledge = dof2_scale_np_attr_pure(out.ca, npd_44[0x3Du]);
        out.coach_att          = dof2_scale_np_attr_pure(out.ca, npd_44[0x3Eu]);
        out.coach_def          = dof2_scale_np_attr_pure(out.ca, npd_44[0x3Fu]);
        out.coach_fit          = dof2_scale_np_attr_pure(out.ca, npd_44[0x40u]);
        out.coach_men          = dof2_scale_np_attr_pure(out.ca, npd_44[0x41u]);
        out.coach_tec          = dof2_scale_np_attr_pure(out.ca, npd_44[0x42u]);
        out.coach_tac          = dof2_scale_np_attr_pure(out.ca, npd_44[0x43u]);
    } else {
        out.attacking = out.pressing = out.discipline = out.youngsters = out.determination = 11u;
        out.directness = out.tempo = out.use_of_subs = out.width = out.training_hardness = out.squad_rotation = 10u;
        out.coaching_gk = out.jud_ability = out.jud_potential = out.man_management = out.motivating = out.tactical_knowledge = 10u;
        out.coach_att = out.coach_def = out.coach_fit = out.coach_men = out.coach_tec = out.coach_tac = 10u;
    }
    if (pdata_24) {
        out.pd_ambition    = c20(pdata_24[0x1Du], 10u);
        out.pd_loyalty     = c20(pdata_24[0x1Eu], 10u);
        out.pd_temperament = c20(pdata_24[0x22u], 10u);
    } else {
        out.pd_ambition = out.pd_loyalty = out.pd_temperament = 10u;
    }
    out.best_training_half_stars = dof2_compute_training_half_stars_pure(out);
}

// Soft Influence #1: Request Minutes for U21/Project Prospect (30-day cooldown)
struct Dof2ProspectReqResult {
    bool agreed;
    int  score;
    int  promise_matches;
    int  trust_delta;
    char reason_ru[180];
    char reason_en[180];
};

static inline Dof2ProspectReqResult dof2_eval_prospect_minutes_request_pure(
    const Dof2CoachDna& hc, int coach_trust_100, int rel_strength_signed, uint8_t prospect_age) {
    Dof2ProspectReqResult r{};
    // Positive rel_strength_signed (+1..+100) = HC likes player; negative (-1..-100) = HC dislikes player
    int score = 0;
    score += (static_cast<int>(hc.youngsters) - 10) * 4;
    score -= (static_cast<int>(hc.discipline) - 10) * 2;
    score += (static_cast<int>(hc.pd_temperament) - 10) * 2;
    score += (coach_trust_100 - 50) / 2;
    score += (rel_strength_signed / 4);
    if (prospect_age <= 21u) score += 6;
    else if (prospect_age > 23u) score -= 12;

    r.score  = score;
    r.agreed = (score >= 4);
    if (r.agreed) {
        r.promise_matches = 5;
        r.trust_delta     = -1;
        snprintf(r.reason_ru, sizeof(r.reason_ru),
                 "главный тренер обещает дать ему сыграть в ближайших пяти матчах.", hc.youngsters);
        snprintf(r.reason_en, sizeof(r.reason_en),
                 "the head coach will use him in the next five matches.", hc.youngsters);
    } else {
        r.promise_matches = 0;
        r.trust_delta     = (hc.pd_temperament <= 8u) ? -5 : -2;
        if (rel_strength_signed < -20) {
            snprintf(r.reason_ru, sizeof(r.reason_ru), "тренер отказал, у него плохие отношения с игроком.");
            snprintf(r.reason_en, sizeof(r.reason_en), "the coach refused, he does not get on with the player.");
        } else if (hc.discipline >= 15u) {
            snprintf(r.reason_ru, sizeof(r.reason_ru), "тренер отказал, место в составе нужно заслужить.", hc.discipline);
            snprintf(r.reason_en, sizeof(r.reason_en), "the coach refused, a place in the team has to be earned.", hc.discipline);
        } else {
            snprintf(r.reason_ru, sizeof(r.reason_ru), "тренер отказал, он предпочитает опытных игроков.", hc.youngsters, coach_trust_100);
            snprintf(r.reason_en, sizeof(r.reason_en), "the coach refused, he prefers experienced players.", hc.youngsters, coach_trust_100);
        }
    }
    return r;
}

// Check whether HC revokes an active prospect promise after poor match performances
static inline bool dof2_check_prospect_promise_revoke_pure(
    bool& io_promise_active, int& io_promise_matches_left, int& io_poor_match_count,
    float last_match_rating, uint8_t hc_discipline) {
    if (!io_promise_active) return false;
    if (last_match_rating > 0.1f && last_match_rating < 6.0f) {
        io_poor_match_count++;
    }
    if (io_promise_matches_left > 0) io_promise_matches_left--;
    int revoke_thresh = (hc_discipline >= 14u) ? 1 : 2;
    if (io_poor_match_count >= revoke_thresh) {
        io_promise_active       = false;
        io_promise_matches_left = 0;
        return true; // Revoked due to poor form!
    }
    if (io_promise_matches_left <= 0) {
        io_promise_active = false;
    }
    return false;
}

// Soft Influence #2: Ask Head Coach Opinion on Target or Outgoing Offer
struct Dof2CoachOpinion {
    int  fit_score_0_100;
    bool recommends;
    char verdict_ru[200];
    char verdict_en[200];
};

static inline bool dof2_formation_uses_role_pure(uint8_t form_enum, uint8_t role_group) {
    if (role_group == 0u || role_group == 1u || role_group == 5u) return true; // GK, DEF, ST always used
    if (role_group == 2u) { // DM
        return (form_enum == 7u || form_enum == 18u || form_enum == 19u || form_enum == 20u ||
                form_enum == 21u || form_enum == 22u || form_enum == 23u || form_enum == 25u);
    }
    if (role_group == 4u) { // AM
        return (form_enum == 4u || form_enum == 10u || form_enum == 11u || form_enum == 12u ||
                form_enum == 14u || form_enum == 16u || form_enum == 18u || form_enum == 19u ||
                form_enum == 21u || form_enum == 25u);
    }
    return true; // Central Midfield
}

static inline Dof2CoachOpinion dof2_consult_coach_on_target_pure(
    const Dof2CoachDna& hc, uint8_t role_group, int16_t target_ca, int16_t squad_avg_ca,
    bool is_outgoing_sale, int dressing_room_100) {
    Dof2CoachOpinion op{};
    bool form_fit = dof2_formation_uses_role_pure(hc.form_pref, role_group);
    int diff = static_cast<int>(target_ca) - static_cast<int>(squad_avg_ca);

    if (is_outgoing_sale) {
        bool key_player = (diff >= 10);
        op.fit_score_0_100 = key_player ? 20 : (form_fit ? 48 : 82);
        op.recommends      = !key_player && (!form_fit || diff < 0);
        if (key_player) {
            snprintf(op.verdict_ru, sizeof(op.verdict_ru),
                     "тренер против продажи, это ключевой игрок. Команда будет недовольна.", dressing_room_100);
            snprintf(op.verdict_en, sizeof(op.verdict_en),
                     "the coach is against the sale of a key player. The squad would be unhappy.", dressing_room_100);
        } else if (!form_fit) {
            snprintf(op.verdict_ru, sizeof(op.verdict_ru),
                     "тренер не возражает против продажи.");
            snprintf(op.verdict_en, sizeof(op.verdict_en),
                     "the coach has no objection to the sale.");
        } else {
            snprintf(op.verdict_ru, sizeof(op.verdict_ru),
                     "тренер согласен на продажу, если найдётся замена.");
            snprintf(op.verdict_en, sizeof(op.verdict_en),
                     "the coach agrees to sell if a replacement is found.");
        }
    } else {
        int fit = 55 + (form_fit ? 20 : -22) + (diff * 2);
        if (fit < 5) fit = 5;
        if (fit > 98) fit = 98;
        op.fit_score_0_100 = fit;
        op.recommends      = (fit >= 62);
        if (form_fit && diff >= 6) {
            snprintf(op.verdict_ru, sizeof(op.verdict_ru),
                     "тренер в восторге, игрок подходит на %d%% и сразу усилит основу.", fit);
            snprintf(op.verdict_en, sizeof(op.verdict_en),
                     "the coach is delighted. The player is a %d%% match and would start at once.", fit);
        } else if (form_fit) {
            snprintf(op.verdict_ru, sizeof(op.verdict_ru),
                     "тренер согласен, игрок подходит на %d%% и пригодится в составе.", fit);
            snprintf(op.verdict_en, sizeof(op.verdict_en),
                     "the coach approves. The player is a %d%% match and would add depth.", fit);
        } else {
            snprintf(op.verdict_ru, sizeof(op.verdict_ru),
                     "тренер сомневается, игрок подходит лишь на %d%%.", fit);
            snprintf(op.verdict_en, sizeof(op.verdict_en),
                     "the coach has doubts. The player is only a %d%% match.", fit);
        }
    }
    return op;
}

// Soft Influence #3: Persuade Manager (Diplomacy during conflict; failure backfires!)
struct Dof2PersuadeResult {
    bool succeeded;
    int  chance_pct;
    int  trust_delta;
    int  dressing_delta;
    char msg_ru[180];
    char msg_en[180];
};

static inline Dof2PersuadeResult dof2_eval_persuade_manager_pure(
    const Dof2CoachDna& hc, int coach_trust_100, uint32_t roll_0_99) {
    Dof2PersuadeResult r{};
    int ch = 42 + (static_cast<int>(hc.pd_temperament) - 10) * 3
                + (static_cast<int>(hc.pd_loyalty) - 10) * 2
                - (static_cast<int>(hc.discipline) - 10)
                + (coach_trust_100 - 50) / 3;
    if (ch < 15) ch = 15;
    if (ch > 88) ch = 88;
    r.chance_pct = ch;
    r.succeeded  = (static_cast<int>(roll_0_99 % 100u) < ch);
    if (r.succeeded) {
        r.trust_delta    = 12;
        r.dressing_delta = 3;
        snprintf(r.msg_ru, sizeof(r.msg_ru), "Разговор удался, тренер с вами согласен.", ch);
        snprintf(r.msg_en, sizeof(r.msg_en), "The talk went well and the coach agrees with you.", ch);
    } else {
        r.trust_delta    = -8;
        r.dressing_delta = -4;
        snprintf(r.msg_ru, sizeof(r.msg_ru), "Разговор не удался, тренер воспринял его как давление.", ch);
        snprintf(r.msg_en, sizeof(r.msg_en), "The talk went badly. The coach felt he was being put under pressure.", ch);
    }
    return r;
}

// Anti-Arcade Mid-Season Coach Sacking Cohesion Penalty (4..6 matches)
static inline int dof2_calc_sacking_cohesion_penalty_matches_pure(int dressing_room_100, int board_pressure_100) {
    if (dressing_room_100 >= 70) return 6; // Popular coach sacked -> deeper dressing-room shock
    if (board_pressure_100 <= 35) return 4; // Crisis sacking -> shorter shock
    return 5;
}

// =============================================================================
// 5. SMART BOSMAN RADAR: POSITIONAL BENCHMARK + FOG-OF-WAR HIDDEN RISKS
// =============================================================================
enum Dof2PosTier : uint8_t {
    DOF2_TIER_ROTATION = 0,
    DOF2_TIER_PROSPECT = 1,
    DOF2_TIER_STARTER  = 2,
    DOF2_TIER_STAR     = 3,
};

static inline const char* dof2_pos_tier_tag(uint8_t tier, bool ru) {
    switch (tier) {
        case DOF2_TIER_STAR:     return ru ? "Звезда"       : "Star";
        case DOF2_TIER_STARTER:  return ru ? "Основа"       : "First Team";
        case DOF2_TIER_PROSPECT: return ru ? "Талант" : "Prospect";
        default:                 return ru ? "Ротация"      : "Rotation";
    }
}

static inline Dof2PosTier dof2_classify_positional_tier_pure(
    int16_t target_ca, uint8_t target_age, int16_t role_top1_ca, int16_t role_starter_avg_ca, int16_t squad_avg_ca) {
    int16_t base_start = (role_starter_avg_ca > 0) ? role_starter_avg_ca : (squad_avg_ca > 0 ? squad_avg_ca : 90);
    int16_t base_top   = (role_top1_ca > 0) ? role_top1_ca : static_cast<int16_t>(base_start + 10);
    if (target_ca >= base_top + 4 || target_ca >= base_start + 14) return DOF2_TIER_STAR;
    if (target_ca >= base_start - 3) return DOF2_TIER_STARTER;
    if (target_age <= 21u) return DOF2_TIER_PROSPECT;
    return DOF2_TIER_ROTATION;
}

struct Dof2ScoutHiddenRaw {
    uint8_t dirtiness_20;          // PLAYING_DATA+0x5E (scaled 1..20)
    uint8_t consistency_20;        // PLAYING_DATA+0x61 (scaled 1..20)
    uint8_t important_matches_20;  // PLAYING_DATA+0x64 (scaled 1..20)
    uint8_t injury_proneness_20;   // PLAYING_DATA+0x65 (scaled 1..20)
    int16_t jadedness;             // ACTUAL_PLAYER+0x0C
    int8_t  club_rel_signed;       // +str (FavClub type=3), -str (DislClub type=4)
    int8_t  coach_rel_signed;      // +str (FavPerson type=1), -str (DislPerson type=2)
};

struct Dof2ScoutFogReport {
    bool limited_report;
    bool flag_injury_prone;
    bool flag_big_matches;
    bool flag_inconsistent;
    bool flag_jaded;
    bool flag_dirty;
    bool flag_likes_us;
    bool flag_dislikes_us;
    char tags_ru[140];
    char tags_en[140];
};

// Fog-of-War Scout Tag Evaluator (NEVER exposes raw CA/PA; precision scales with best scout's JudA / JudP!)
static inline Dof2ScoutFogReport dof2_evaluate_scout_fog_tags_pure(
    const Dof2ScoutHiddenRaw& h, uint8_t scout_juda, uint8_t scout_judp, int32_t player_uid) {
    Dof2ScoutFogReport r{};
    uint8_t skill = (scout_juda > scout_judp) ? scout_juda : static_cast<uint8_t>((scout_juda * 2 + scout_judp) / 3);
    if (skill < 1u) skill = 6u;
    uint32_t det_hash = (static_cast<uint32_t>(player_uid) * 2654435761u) % 100u;

    // Public relationship affinity (strong fav/dislike is easier to hear about)
    if (h.club_rel_signed >= 50 || h.coach_rel_signed >= 50) {
        if (skill >= 8u || h.club_rel_signed >= 80) r.flag_likes_us = true;
    } else if (h.club_rel_signed <= -50 || h.coach_rel_signed <= -50) {
        if (skill >= 8u || h.club_rel_signed <= -80) r.flag_dislikes_us = true;
    }

    if (skill < 9u) {
        r.limited_report = true;
        if (h.injury_proneness_20 >= 17u) r.flag_injury_prone = true;
        if (h.jadedness >= 450)           r.flag_jaded        = true;
    } else if (skill <= 13u) {
        // Medium scout: spots strong signals, occasional miss (det_hash >= 78)
        bool sees = (det_hash < 78u);
        if (sees && h.injury_proneness_20 >= 15u)  r.flag_injury_prone = true;
        if (sees && h.important_matches_20 >= 15u) r.flag_big_matches  = true;
        if (sees && h.consistency_20 > 0u && h.consistency_20 <= 7u) r.flag_inconsistent = true;
        if (h.jadedness >= 300)                    r.flag_jaded        = true;
        if (sees && h.dirtiness_20 >= 16u)         r.flag_dirty        = true;
    } else {
        // Elite scout (JudA >= 14): full accurate risk & big-match tagging!
        if (h.injury_proneness_20 >= 14u)  r.flag_injury_prone = true;
        if (h.important_matches_20 >= 14u) r.flag_big_matches  = true;
        if (h.consistency_20 > 0u && h.consistency_20 <= 8u) r.flag_inconsistent = true;
        if (h.jadedness >= 220)            r.flag_jaded        = true;
        if (h.dirtiness_20 >= 15u)         r.flag_dirty        = true;
    }

    auto add_tag = [](char* dst, size_t cap, const char* tag) {
        size_t cur = strlen(dst);
        if (cur > 0 && cur + 3 < cap) { strcat(dst, ", "); cur += 3; }
        if (cur + strlen(tag) + 1 < cap) strcat(dst, tag);
    };

    if (r.flag_likes_us)     { add_tag(r.tags_ru, sizeof(r.tags_ru), "Симпатизирует нам"); add_tag(r.tags_en, sizeof(r.tags_en), "Likes our club"); }
    if (r.flag_dislikes_us)  { add_tag(r.tags_ru, sizeof(r.tags_ru), "Не любит наш клуб");     add_tag(r.tags_en, sizeof(r.tags_en), "Dislikes our club"); }
    if (r.flag_big_matches)  { add_tag(r.tags_ru, sizeof(r.tags_ru), "Хорош в важных матчах");       add_tag(r.tags_en, sizeof(r.tags_en), "Rises to big matches"); }
    if (r.flag_injury_prone) { add_tag(r.tags_ru, sizeof(r.tags_ru), "Склонен к травмам");         add_tag(r.tags_en, sizeof(r.tags_en), "Injury prone"); }
    if (r.flag_jaded)        { add_tag(r.tags_ru, sizeof(r.tags_ru), "Устал");           add_tag(r.tags_en, sizeof(r.tags_en), "Tired"); }
    if (r.flag_inconsistent) { add_tag(r.tags_ru, sizeof(r.tags_ru), "Играет нестабильно");          add_tag(r.tags_en, sizeof(r.tags_en), "Plays inconsistently"); }
    if (r.flag_dirty)        { add_tag(r.tags_ru, sizeof(r.tags_ru), "Играет грубо");         add_tag(r.tags_en, sizeof(r.tags_en), "Plays dirty"); }

    if (!r.tags_ru[0]) {
        if (r.limited_report) {
            snprintf(r.tags_ru, sizeof(r.tags_ru), "Мало сведений");
            snprintf(r.tags_en, sizeof(r.tags_en), "Little is known");
        } else {
            snprintf(r.tags_ru, sizeof(r.tags_ru), "Недостатков не замечено");
            snprintf(r.tags_en, sizeof(r.tags_en), "No weaknesses found");
        }
    }
    return r;
}

// =============================================================================
// 6. UNIFIED NATIVE SIDEBAR MENU + DOF COACHING GUARDRAIL + ZERO-RAW-HEX CHECK
// =============================================================================
enum Dof2SidebarAction : uint8_t {
    DOF2_SB_NONE       = 0,
    DOF2_SB_DOF_HUB    = 1,
    DOF2_SB_OWNER_HUB  = 2,
    DOF2_SB_CAMPUS     = 3,
    DOF2_SB_MERCH      = 4,
    DOF2_SB_LIFE       = 5,
    DOF2_SB_IR_HC      = 6,
    DOF2_SB_WATCH_BOX  = 7,
    DOF2_SB_TRAIN_MED  = 8,
    DOF2_SB_SCOUTING   = 9,
};

struct Dof2SidebarItem {
    Dof2SidebarAction action;
    char              label_ru[48];
    char              label_en[48];
    bool              has_alert;
    bool              is_match_action;
};

static constexpr int DOF2_MAX_SIDEBAR_ITEMS = 9;

static inline int dof2_build_sidebar_menu_pure(
    uint8_t career_mode, bool campus_en, bool life_en, bool merch_en,
    bool has_dof_event, bool prematch, Dof2SidebarItem out_items[DOF2_MAX_SIDEBAR_ITEMS],
    bool train_med_en = false, bool scouting_en = false) {
    int n = 0;
    auto push = [&](Dof2SidebarAction act, const char* ru, const char* en, bool alert, bool mact) {
        if (n >= DOF2_MAX_SIDEBAR_ITEMS) return;
        out_items[n].action          = act;
        out_items[n].has_alert       = alert;
        out_items[n].is_match_action = mact;
        snprintf(out_items[n].label_ru, sizeof(out_items[n].label_ru), "%s", ru);
        snprintf(out_items[n].label_en, sizeof(out_items[n].label_en), "%s", en);
        n++;
    };
    if (career_mode == 1u) {
        push(DOF2_SB_DOF_HUB, "Спортивный директор", "Director of Football", has_dof_event, false);
    } else if (career_mode == 2u) {
        push(DOF2_SB_OWNER_HUB, "Владение клубом", "Club Ownership", has_dof_event, false);
    }
    if (campus_en)    push(DOF2_SB_CAMPUS,    "Кампус клуба",           "Club Campus",           false, false);
    if (train_med_en) push(DOF2_SB_TRAIN_MED, "Тренировки, медицина", "Training & Medical",   false, false);
    if (scouting_en)  push(DOF2_SB_SCOUTING,  "Скаутинг",      "Scouting Center",  false, false);
    if (merch_en)     push(DOF2_SB_MERCH,     "Мерч и спонсоры",  "Merch & Sponsors", false, false);
    if (life_en)      push(DOF2_SB_LIFE,      "Личная жизнь",     "Personal Life",    false, false);
    if ((career_mode == 1u || career_mode == 2u) && prematch) {
        push(DOF2_SB_IR_HC,     "Мгновенный результат", "Instant Result", false, true);
        push(DOF2_SB_WATCH_BOX, "Смотреть из ложи",  "Watch From Box",      false, true);
    }
    return n;
}

// L3 Hygiene Detector: verifies a UI text buffer contains ZERO raw memory hex/struct or internal filename leaks!
static inline bool dof2_ui_text_has_raw_hex_leak_pure(const char* s) {
    if (!s || !s[0]) return false;
    if (strstr(s, "0x") || strstr(s, "0X") || strstr(s, "+0x") || strstr(s, "+0X")) return true;
    if (strstr(s, "CLUB+") || strstr(s, "TEAM+") || strstr(s, "STADIUM+") ||
        strstr(s, "NON_PLAYER+") || strstr(s, "CLUB_MANAGER_CONFIDENCE") ||
        strstr(s, "ACTUAL_CLUB_FINANCE") || strstr(s, ".json") || strstr(s, ".dat") || strstr(s, ".ini")) return true;
    return false;
}
