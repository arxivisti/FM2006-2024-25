// =============================================================================
// chair_live_verify_mod.h — Env-Gated Live Mouse-Click Verification Harness
//   Strictly inactive (0 hooks, 0 threads, 0 overhead) unless
//   FM2006_CHAIRMAN_CLICK_LIVE=1 is set in the environment!
//   Used by verify_chairman_click_live.py to prove real OS mouse clicks on
//   Chairman (Club Info 'tcip') and Director (Staff 'tcsp') natively open
//   PERSON_SCREEN (vtable 0x00EAC244) with the exact person UID.
// CC0-1.0.
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <atomic>

static constexpr uintptr_t VA_CLV_TABLE_GET_CELL   = 0x00C8FF20u; // void* __thiscall(table*, int col, int row)
static constexpr uintptr_t VA_CLV_VT_PERSON_BUTTON = 0x00E85D04u; // PERSON_BUTTON vtable
static constexpr uint32_t  CLV_FOURCC_TCSP         = 0x74637370u; // 'tcsp' (Team Container Staff Panel)
static constexpr uint32_t  CLV_FOURCC_TCIP         = 0x74636970u; // 'tcip' (Team Information Panel)
static constexpr uint32_t  CLV_FOURCC_PLTB         = 0x706C7462u; // 'pltb' (person_list_table on tcsp)
static constexpr uint32_t  CLV_FOURCC_T_CH         = 0x545F6368u; // 'T_ch' (Chairman person_button on tcip)

struct ClvState {
    bool     enabled;
    int      stage;
    DWORD    stage_enter_ms;
    char     dir[MAX_PATH];
    char     save_name[128];
    char     save_dir[MAX_PATH];
    void*    club_ptr;
    void*    team_ptr;
    int32_t  club_uid;
    char     club_name[64];
    int32_t  expected_chair_uid;
    char     chair_name[64];
    int32_t  expected_dir_uid;
    uint8_t  expected_dir_job;
    char     dir_name[64];
    int      chair_x, chair_y, chair_w, chair_h;
    int      dir_x, dir_y, dir_w, dir_h;
    uint32_t chair_after_vt;
    int32_t  chair_after_uid;
    uint32_t dir_after_vt;
    int32_t  dir_after_uid;
    DWORD    gdi_base, user_base;
};

static ClvState g_clv = {};

static void clv_write_status(const char* phase) {
    char p[MAX_PATH] = {};
    snprintf(p, sizeof(p), "%s\\clv_status.json", g_clv.dir);
    char tmp[MAX_PATH] = {};
    snprintf(tmp, sizeof(tmp), "%s\\clv_status.tmp", g_clv.dir);
    FILE* f = fopen(tmp, "wb");
    if (!f) return;
    HWND hw = g_disp_hwnd.load(std::memory_order_acquire);
    uint32_t veh = static_cast<uint32_t>(InterlockedCompareExchange(&g_total_veh_faults, 0, 0));
    DWORD gdi = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    DWORD usr = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
    fprintf(f,
        "{\n"
        "  \"phase\": \"%s\",\n"
        "  \"hwnd\": %u,\n"
        "  \"club_uid\": %d,\n"
        "  \"club_name\": \"%s\",\n"
        "  \"expected_chair_uid\": %d,\n"
        "  \"chair_rect\": [%d, %d, %d, %d],\n"
        "  \"chair_after_vt\": \"0x%08X\",\n"
        "  \"chair_after_uid\": %d,\n"
        "  \"expected_dir_uid\": %d,\n"
        "  \"expected_dir_job\": %u,\n"
        "  \"dir_rect\": [%d, %d, %d, %d],\n"
        "  \"dir_after_vt\": \"0x%08X\",\n"
        "  \"dir_after_uid\": %d,\n"
        "  \"is_link_hits\": %u,\n"
        "  \"unlock_hits\": %u,\n"
        "  \"null_blocks\": %u,\n"
        "  \"veh_faults\": %u,\n"
        "  \"gdi_base\": %u, \"gdi_now\": %u,\n"
        "  \"user_base\": %u, \"user_now\": %u\n"
        "}\n",
        phase,
        static_cast<unsigned>(reinterpret_cast<uintptr_t>(hw)),
        g_clv.club_uid, g_clv.club_name,
        g_clv.expected_chair_uid,
        g_clv.chair_x, g_clv.chair_y, g_clv.chair_w, g_clv.chair_h,
        g_clv.chair_after_vt, g_clv.chair_after_uid,
        g_clv.expected_dir_uid, static_cast<unsigned>(g_clv.expected_dir_job),
        g_clv.dir_x, g_clv.dir_y, g_clv.dir_w, g_clv.dir_h,
        g_clv.dir_after_vt, g_clv.dir_after_uid,
        g_lf_chairman_is_link_hits.load(std::memory_order_relaxed),
        g_lf_chairman_unlock_hits.load(std::memory_order_relaxed),
        g_lf_chairman_null_blocks.load(std::memory_order_relaxed),
        veh,
        static_cast<unsigned>(g_clv.gdi_base), static_cast<unsigned>(gdi),
        static_cast<unsigned>(g_clv.user_base), static_cast<unsigned>(usr));
    fclose(f);
    MoveFileExA(tmp, p, MOVEFILE_REPLACE_EXISTING);
}

static bool clv_consume_cmd(const char* name) {
    char p[MAX_PATH] = {};
    snprintf(p, sizeof(p), "%s\\cmd_%s.flag", g_clv.dir, name);
    if (GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES) {
        DeleteFileA(p);
        return true;
    }
    return false;
}

// Find a real club that has BOTH a Chairman (CLUB+0xFC) AND at least 1 Director (CLUB+0x100) + a valid Team (CLUB+0x60)!
struct ClvFindClubCtx {
    void*   club_ptr;
    void*   team_ptr;
    int32_t club_uid;
    int32_t chair_uid;
    int32_t dir_uid;
    uint8_t dir_job;
    char    club_name[64];
};

static bool clv_inspect_club_for_board(const uint8_t* cl, ClvFindClubCtx* out) {
    if (!lf_vq_readable_range(cl, 0x120u)) return false;
    if (*reinterpret_cast<const uintptr_t*>(cl) != 0x010EFFCCu) return false;
    // Chairman at CLUB+0xFC
    void* ch_np = *reinterpret_cast<void* const*>(cl + 0xFCu);
    void* ch_p  = lf_resolve_non_player_to_person_guarded(ch_np);
    if (!ch_p) return false;
    int32_t ch_uid = safe_get_uid(ch_p);
    if (ch_uid <= 0) return false;

    // Directors vector at CLUB+0x100 (vt+0x28 get_at, count byte at CLUB+0x108)
    int8_t dcnt = *reinterpret_cast<const int8_t*>(cl + 0x108u);
    if (dcnt <= 0 || dcnt > 32) return false;
    void* const* dvec_vt = *reinterpret_cast<void* const* const*>(cl + 0x100u);
    if (!lf_vq_readable_range(dvec_vt, 0x30u)) return false;
    using VecAtFn = void* (__thiscall*)(void*, int32_t);
    auto fn_at = reinterpret_cast<VecAtFn>(dvec_vt[0x28u / 4u]);
    int32_t found_dir_uid = 0;
    uint8_t found_dir_job = 0;
    for (int i = 0; i < dcnt; ++i) {
        void* d_np = fn_at(const_cast<uint8_t*>(cl + 0x100u), i);
        void* d_p  = lf_resolve_non_player_to_person_guarded(d_np);
        if (!d_p) continue;
        int32_t du = safe_get_uid(d_p);
        if (du <= 0 || du == ch_uid) continue;
        const uintptr_t* dvt = *reinterpret_cast<const uintptr_t* const*>(d_p);
        if (!lf_vq_readable_range(dvt, 0x100u)) continue;
        uint8_t job = reinterpret_cast<uint8_t (__thiscall*)(void*)>(dvt[0xF8u / 4u])(d_p);
        uint8_t j = job & 0xFEu;
        if (j == 6u || j == 8u || j == 0x0Au || j == 0x18u) {
            found_dir_uid = du;
            found_dir_job = job;
            break;
        }
    }
    if (found_dir_uid <= 0) return false;

    // Senior team pointer via native CLUB::get_team(0) (0x009DDEE0)
    using ClubGetTeamFn = void* (__thiscall*)(void*, uint8_t);
    void* team = reinterpret_cast<ClubGetTeamFn>(0x009DDEE0u)(const_cast<uint8_t*>(cl), 0u);
    if (!lf_vq_readable_range(team, 0x40u)) return false;

    out->club_ptr  = const_cast<uint8_t*>(cl);
    out->team_ptr  = team;
    out->club_uid  = safe_get_uid(const_cast<uint8_t*>(cl));
    out->chair_uid = ch_uid;
    out->dir_uid   = found_dir_uid;
    out->dir_job   = found_dir_job;
    out->club_name[0] = '\0';
    extract_fm_str_utf8(cl + 0x30u, out->club_name, sizeof(out->club_name));
    if (!out->club_name[0]) extract_fm_str_utf8(cl + 0x20u, out->club_name, sizeof(out->club_name));
    return true;
}

static void __cdecl clv_find_club_inner(void* raw) {
    auto* out = reinterpret_cast<ClvFindClubCtx*>(raw);
    memset(out, 0, sizeof(*out));
    void* cdb = *reinterpret_cast<void* const*>(VA_DOF_CLUB_DB_PTR);
    if (!lf_vq_readable_range(cdb, 8u)) return;
    StepArray* carr = *reinterpret_cast<StepArray* const*>(reinterpret_cast<const uint8_t*>(cdb) + 0x04u);
    if (!lf_vq_readable_range(carr, sizeof(StepArray)) || !lf_vq_readable_range(carr->data, 4u) ||
        carr->count <= 0 || carr->count > 120000) return;

    // Prefer iconic clubs (Real Madrid 1736, Heracles 1013, Ajax 996, Barcelona 1708, Man Utd 680, Bayern 915), else first club with both Chairman & Director!
    static const int32_t kPrefUids[6] = { 1736, 1013, 996, 1708, 680, 915 };
    ClvFindClubCtx fallback{};
    for (int32_t i = 0; i < carr->count; ++i) {
        const uint8_t* cp = reinterpret_cast<const uint8_t*>(get_array_elem(carr, i));
        if (!lf_vq_readable_range(cp, 0x120u)) continue;
        if (*reinterpret_cast<const uintptr_t*>(cp) != VA_O2_VT_CLUB) continue;
        int32_t uid = *reinterpret_cast<const int32_t*>(cp + 0x14u);
        bool is_pref = false;
        for (int k = 0; k < 6; ++k) if (uid == kPrefUids[k]) is_pref = true;
        if (is_pref) {
            if (clv_inspect_club_for_board(cp, out)) return;
        } else if (!fallback.club_ptr && uid > 0) {
            clv_inspect_club_for_board(cp, &fallback);
        }
    }
    if (fallback.club_ptr) *out = fallback;
}

static bool clv_open_team_section(void* team_ptr, uint32_t section_fourcc) {
    if (!lf_vq_readable_range(team_ptr, 0x20u)) return false;
    DofOpenLinkCtx ctx{ team_ptr, 0, section_fourcc, false };
    return run_guarded_call(&dof_dispatch_native_link_inner, &ctx) && ctx.ok;
}

// Compute real Win32 client coords of any FM widget (including Display HiDPI scale if any)
static bool clv_widget_client_rect(void* w, int* ox, int* oy, int* ow, int* oh) {
    if (!lf_vq_readable_range(w, 0x34u)) return false;
    const uint8_t* wb = reinterpret_cast<const uint8_t*>(w);
    if ((wb[0x20u] & 0x02u) == 0u) return false; // hidden
    int16_t lx = *reinterpret_cast<const int16_t*>(wb + 0x28u);
    int16_t ly = *reinterpret_cast<const int16_t*>(wb + 0x2Au);
    int16_t lw = *reinterpret_cast<const int16_t*>(wb + 0x2Cu);
    int16_t lh = *reinterpret_cast<const int16_t*>(wb + 0x2Eu);
    if (lw <= 4 || lh <= 4 || lx < 0 || ly < 0 || lx > 4000 || ly > 3000) return false;
    int rx = lx, ry = ly, rw = lw, rh = lh;
    display_map_overlay_rect(lx, ly, lw, lh, &rx, &ry, &rw, &rh);
    *ox = rx; *oy = ry; *ow = rw; *oh = rh;
    return true;
}

struct ClvLocateChairBtnCtx {
    int      x, y, w, h;
    uint16_t flags1c;
    uint8_t  is_clickable;
    uint8_t  is_link;
    uint8_t  has_clke;
    uintptr_t cli_vt;
    bool     found;
};
static void __cdecl clv_locate_chair_btn_inner(void* raw) {
    auto* c = reinterpret_cast<ClvLocateChairBtnCtx*>(raw);
    memset(c, 0, sizeof(*c));
    void* active_scr = *reinterpret_cast<void* const*>(VA_IR_ACTIVE_SCREEN);
    if (!lf_vq_readable_range(active_scr, 0x80u)) return;
    void* tcip = widget_find_child(active_scr, CLV_FOURCC_TCIP);
    void* btn  = widget_find_child(tcip ? tcip : active_scr, CLV_FOURCC_T_CH);
    if (!btn) return;
    c->found = clv_widget_client_rect(btn, &c->x, &c->y, &c->w, &c->h);
    if (lf_vq_readable_range(btn, 0xE8u)) {
        // [btn + 0xDC] is context menu pointer set right after 'clke' in OBJ_BTN_UPDATE (0x00CB75E5)
        void* conx_ptr = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(btn) + 0xDCu);
        c->has_clke = (conx_ptr != nullptr) ? 1u : 0u;
        void* cli_obj = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(btn) + 0xCCu);
        if (lf_vq_readable_range(cli_obj, 0x20u)) {
            c->cli_vt = *reinterpret_cast<const uintptr_t*>(cli_obj);
            uint8_t* pers = reinterpret_cast<uint8_t*>(cli_obj) - 0x10u;
            if (lf_chairman_should_block_fastcall(pers) == 0u) {
                c->flags1c = *reinterpret_cast<const uint16_t*>(pers + 0x1Cu);
                const uintptr_t* pvt = *reinterpret_cast<const uintptr_t* const*>(pers);
                if (lf_vq_readable_range(pvt, 0xC4u)) {
                    c->is_clickable = reinterpret_cast<uint8_t (__thiscall*)(void*)>(pvt[0x38u / 4u])(pers);
                    c->is_link      = reinterpret_cast<uint8_t (__thiscall*)(void*)>(pvt[0xBCu / 4u])(pers);
                }
            }
        }
    }
}

struct ClvLocateDirBtnCtx {
    int32_t target_uid;
    int32_t found_uid;
    uint8_t found_job;
    uint8_t has_clke;
    int     x, y, w, h;
    int     cells_seen;
    bool    found;
};
static void __cdecl clv_locate_dir_btn_inner(void* raw) {
    auto* c = reinterpret_cast<ClvLocateDirBtnCtx*>(raw);
    c->found = false;
    c->cells_seen = 0;
    void* active_scr = *reinterpret_cast<void* const*>(VA_IR_ACTIVE_SCREEN);
    if (!lf_vq_readable_range(active_scr, 0x80u)) return;
    void* tcsp = widget_find_child(active_scr, CLV_FOURCC_TCSP);
    void* pltb = widget_find_child(tcsp ? tcsp : active_scr, CLV_FOURCC_PLTB);
    if (!lf_vq_readable_range(pltb, 0x80u)) return;
    using TableGetCellFn = void* (__thiscall*)(void*, int32_t, int32_t);
    using CprJobFn       = uint8_t (__thiscall*)(void*);
    using CprDshaFn      = int32_t (__thiscall*)(void*);
    auto fn_cell = reinterpret_cast<TableGetCellFn>(VA_CLV_TABLE_GET_CELL);

    // Grab g_PERSON_DB array for resolving CLIENT_PERSON_ROW dsha -> PERSON* -> UID
    StepArray* parr = nullptr;
    void* pdb = *reinterpret_cast<void* const*>(VA_DOF_PERSON_DB_PTR);
    if (lf_vq_readable_range(pdb, 8u)) {
        StepArray* pa = *reinterpret_cast<StepArray* const*>(reinterpret_cast<const uint8_t*>(pdb) + 0x04u);
        if (lf_vq_readable_range(pa, sizeof(StepArray)) && lf_vq_readable_range(pa->data, 4u) &&
            pa->count > 0 && pa->count < 600000) {
            parr = pa;
        }
    }

    for (int row = 0; row < 48; ++row) {
        for (int col = 0; col < 6; ++col) {
            void* cell = fn_cell(pltb, col, row);
            if (!lf_vq_readable_range(cell, 0xE0u)) continue;
            if (*reinterpret_cast<const uintptr_t*>(cell) != VA_CLV_VT_PERSON_BUTTON) continue;
            void* cli_obj = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(cell) + 0xCCu);
            if (!lf_vq_readable_range(cli_obj, 0x20u)) continue;
            c->cells_seen++;

            uint8_t job = 0u;
            int32_t uid = 0;
            uintptr_t cli_vt = *reinterpret_cast<const uintptr_t*>(cli_obj);

            // Case 1: Direct PERSON+0x10
            uint8_t* direct_pers = reinterpret_cast<uint8_t*>(cli_obj) - 0x10u;
            bool resolved = false;
            if (lf_vq_readable_range(direct_pers, 0x20u)) {
                uintptr_t pvt_val = *reinterpret_cast<const uintptr_t*>(direct_pers);
                if (pvt_val == 0x010F851Cu || pvt_val == 0x0110ABF4u || pvt_val == 0x010E4D6Cu ||
                    pvt_val == 0x010F6F8Cu || pvt_val == 0x00E32DF4u || pvt_val == 0x010DF1C4u) {
                    const uintptr_t* pvt = reinterpret_cast<const uintptr_t*>(pvt_val);
                    job = reinterpret_cast<uint8_t (__thiscall*)(void*)>(pvt[0xF8u / 4u])(direct_pers);
                    uid = safe_get_uid(direct_pers);
                    resolved = (uid > 0);
                }
            }
            // Case 2: Staff PERSON_LIST_TABLE CLIENT_PERSON_ROW+0x0C (vt+0xC == 0x006ABC00)
            if (!resolved && lf_vq_readable_range(reinterpret_cast<const uint8_t*>(cli_obj) - 0x0Cu, 0x30u)) {
                uint8_t* cpr = reinterpret_cast<uint8_t*>(cli_obj) - 0x0Cu;
                int32_t dsha = reinterpret_cast<CprDshaFn>(0x006AA900u)(cpr);
                if (parr && dsha >= 0 && dsha < parr->count) {
                    void* p = get_array_elem(parr, dsha);
                    if (lf_vq_readable_range(p, 0x20u)) {
                        uid = safe_get_uid(p);
                        const uintptr_t* pvt = *reinterpret_cast<const uintptr_t* const*>(p);
                        if (lf_vq_readable_range(pvt, 0x100u)) {
                            job = reinterpret_cast<uint8_t (__thiscall*)(void*)>(pvt[0xF8u / 4u])(p);
                        }
                        resolved = (uid > 0);
                    }
                }
            }

            void* conx_ptr = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(cell) + 0xDCu);
            uint8_t hclke = (conx_ptr != nullptr) ? 1u : 0u;
            if (c->cells_seen <= 8) {
                int tx = 0, ty = 0, tw = 0, th = 0;
                clv_widget_client_rect(cell, &tx, &ty, &tw, &th);
                log_newgame_diag("CLV_STAFF_ROW[%d,%d]: cli_vt=0x%08X job=0x%02X uid=%d clke=%u rect=(%d,%d %dx%d)",
                                 row, col, static_cast<unsigned>(cli_vt), static_cast<unsigned>(job),
                                 uid, static_cast<unsigned>(hclke), tx, ty, tw, th);
            }

            uint8_t j = job & 0xFEu;
            if (resolved && (j == 6u || j == 8u || j == 0x0Au || j == 0x18u)) {
                int x, y, w, h;
                if (clv_widget_client_rect(cell, &x, &y, &w, &h)) {
                    c->found_uid = uid;
                    c->found_job = job;
                    c->has_clke  = hclke;
                    c->x = x; c->y = y; c->w = w; c->h = h;
                    c->found = true;
                    return;
                }
            }
        }
    }
}

static bool clv_is_enabled() { return g_clv.enabled; }
static bool g_clv_timer_armed = false;
static void clv_arm_timer_if_needed(HWND hwnd) {
    if (!g_clv.enabled || g_clv_timer_armed || !hwnd) return;
    g_clv_timer_armed = true;
    SetTimer(hwnd, 0xC1A1u, 120u, nullptr);
}

static void clv_init_if_enabled() {
    char env[16] = {};
    if (GetEnvironmentVariableA("FM2006_CHAIRMAN_CLICK_LIVE", env, sizeof(env)) == 0 || env[0] != '1') return;
    g_clv.enabled = true;
    g_clv.stage = -2;
    g_clv.stage_enter_ms = GetTickCount();
    g_clv.gdi_base  = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    g_clv.user_base = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
    if (GetEnvironmentVariableA("FM2006_CLV_DIR", g_clv.dir, sizeof(g_clv.dir)) == 0 || !g_clv.dir[0]) {
        GetCurrentDirectoryA(sizeof(g_clv.dir), g_clv.dir);
    }
    GetEnvironmentVariableA("FM2006_CLV_SAVE_NAME", g_clv.save_name, sizeof(g_clv.save_name));
    GetEnvironmentVariableA("FM2006_CLV_SAVE_DIR",  g_clv.save_dir,  sizeof(g_clv.save_dir));
    log_newgame_diag("CLV: live chairman/director click verifier ENABLED (dir=%s save=%s)", g_clv.dir, g_clv.save_name);
    clv_write_status("BOOT");
}

static void clv_tick_on_game_thread() {
    if (!g_clv.enabled) return;
    static DWORD last_tick = 0;
    DWORD now = GetTickCount();
    if (now - last_tick < 120u) return;
    last_tick = now;

    if (clv_consume_cmd("exit")) {
        clv_write_status("DONE_EXIT");
        ExitProcess(0);
    }

    // Stage -2: Wait for Main Menu, then autoload temporary save!
    if (g_clv.stage == -2) {
        if (g_clv.save_name[0] && g_mbg_intro_active.load(std::memory_order_acquire) &&
            (now - g_clv.stage_enter_ms) >= 700u) {
            DofAvLoadCtx lc{};
            lc.save_name = g_clv.save_name;
            lc.save_dir  = g_clv.save_dir;
            run_guarded_call(&dof_av_load_save_inner, &lc);
            log_newgame_diag("CLV_LOAD_SAVE: save=%s ok=%d", g_clv.save_name, lc.ok ? 1 : 0);
            g_clv.stage = -1;
            g_clv.stage_enter_ms = now;
            clv_write_status("LOADING_SAVE");
        }
        return;
    }

    // Stage -1: Wait until save finishes loading!
    if (g_clv.stage == -1) {
        int32_t scid = ir_get_active_scid();
        if (!g_mbg_intro_active.load(std::memory_order_acquire) && scid > 0 && scid != 2 &&
            (now - g_clv.stage_enter_ms) >= 900u) {
            g_clv.gdi_base  = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
            g_clv.user_base = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
            g_clv.stage = 0;
            g_clv.stage_enter_ms = now;
            clv_write_status("SAVE_LOADED");
        }
        return;
    }

    // Stage 0: Find a real club with BOTH Chairman & Director, open Club Information ('tcip')!
    if (g_clv.stage == 0) {
        if (clv_consume_cmd("start") || (now - g_clv.stage_enter_ms) >= 400u) {
            ClvFindClubCtx fc{};
            if (run_guarded_call(&clv_find_club_inner, &fc) && fc.club_ptr && fc.team_ptr) {
                g_clv.club_ptr           = fc.club_ptr;
                g_clv.team_ptr           = fc.team_ptr;
                g_clv.club_uid           = fc.club_uid;
                g_clv.expected_chair_uid = fc.chair_uid;
                g_clv.expected_dir_uid   = fc.dir_uid;
                g_clv.expected_dir_job   = fc.dir_job;
                snprintf(g_clv.club_name, sizeof(g_clv.club_name), "%s", fc.club_name);
                log_newgame_diag("CLV: selected club=%s (uid=%d) chair_uid=%d dir_uid=%d(job=0x%02X)",
                                 g_clv.club_name, g_clv.club_uid, g_clv.expected_chair_uid,
                                 g_clv.expected_dir_uid, static_cast<unsigned>(g_clv.expected_dir_job));
                clv_open_team_section(g_clv.team_ptr, CLV_FOURCC_TCIP);
                g_clv.stage = 1;
                g_clv.stage_enter_ms = now;
                clv_write_status("OPENING_TCIP");
            } else {
                clv_write_status("ERR_NO_CLUB_WITH_BOARD");
            }
        }
        return;
    }

    if (g_clv.stage == 1) {
        if (now - g_clv.stage_enter_ms < 700u) return;
        ClvLocateChairBtnCtx lc{};
        if (run_guarded_call(&clv_locate_chair_btn_inner, &lc) && lc.found) {
            g_clv.chair_x = lc.x; g_clv.chair_y = lc.y; g_clv.chair_w = lc.w; g_clv.chair_h = lc.h;
            log_newgame_diag("CLV: TCIP T_ch rect=(%d,%d %dx%d) expected_chair_uid=%d flags1c=0x%04X is_click=%u is_link=%u clke=%u cli_vt=0x%08X",
                             lc.x, lc.y, lc.w, lc.h, g_clv.expected_chair_uid,
                             static_cast<unsigned>(lc.flags1c), static_cast<unsigned>(lc.is_clickable),
                             static_cast<unsigned>(lc.is_link), static_cast<unsigned>(lc.has_clke),
                             static_cast<unsigned>(lc.cli_vt));
            g_clv.stage = 2;
            g_clv.stage_enter_ms = now;
            clv_write_status("READY_CLICK_CHAIR");
        } else if (now - g_clv.stage_enter_ms > 5000u) {
            clv_write_status("ERR_NO_T_CH_BTN");
        }
        return;
    }

    if (g_clv.stage == 2) {
        // Wait for Python to perform REAL mouse click and drop cmd_check_chair.flag
        if (clv_consume_cmd("check_chair")) {
            AvScreenProbeCtx sp{};
            run_guarded_call(&eco_av_probe_active_screen_inner, &sp);
            g_clv.chair_after_vt  = static_cast<uint32_t>(sp.scr_vt);
            g_clv.chair_after_uid = sp.person_uid;
            log_newgame_diag("CLV: AFTER_CHAIR_CLICK scr_vt=0x%08X person_uid=%d (expected=%d)",
                             g_clv.chair_after_vt, g_clv.chair_after_uid, g_clv.expected_chair_uid);
            clv_write_status("CHAIR_CLICKED");
            g_clv.stage = 3;
            g_clv.stage_enter_ms = now;
        }
        return;
    }

    if (g_clv.stage == 3) {
        if (clv_consume_cmd("open_staff")) {
            clv_open_team_section(g_clv.team_ptr, CLV_FOURCC_TCSP);
            g_clv.stage = 4;
            g_clv.stage_enter_ms = now;
            clv_write_status("OPENING_TCSP");
        }
        return;
    }

    if (g_clv.stage == 4) {
        if (now - g_clv.stage_enter_ms < 800u) return;
        ClvLocateDirBtnCtx ld{};
        ld.target_uid = g_clv.expected_dir_uid;
        if (run_guarded_call(&clv_locate_dir_btn_inner, &ld) && ld.found) {
            g_clv.expected_dir_uid = ld.found_uid;
            g_clv.expected_dir_job = ld.found_job;
            g_clv.dir_x = ld.x; g_clv.dir_y = ld.y; g_clv.dir_w = ld.w; g_clv.dir_h = ld.h;
            log_newgame_diag("CLV: TCSP Director btn rect=(%d,%d %dx%d) expected_dir_uid=%d job=0x%02X",
                             ld.x, ld.y, ld.w, ld.h, ld.found_uid, static_cast<unsigned>(ld.found_job));
            g_clv.stage = 5;
            g_clv.stage_enter_ms = now;
            clv_write_status("READY_CLICK_DIR");
        } else if (now - g_clv.stage_enter_ms > 5000u) {
            clv_write_status("ERR_NO_DIR_BTN");
        }
        return;
    }

    if (g_clv.stage == 5) {
        if (clv_consume_cmd("check_dir")) {
            AvScreenProbeCtx sp{};
            run_guarded_call(&eco_av_probe_active_screen_inner, &sp);
            g_clv.dir_after_vt  = static_cast<uint32_t>(sp.scr_vt);
            g_clv.dir_after_uid = sp.person_uid;
            log_newgame_diag("CLV: AFTER_DIR_CLICK scr_vt=0x%08X person_uid=%d (expected=%d)",
                             g_clv.dir_after_vt, g_clv.dir_after_uid, g_clv.expected_dir_uid);
            clv_write_status("DIR_CLICKED");
            g_clv.stage = 6;
            g_clv.stage_enter_ms = now;
        }
        return;
    }
}
