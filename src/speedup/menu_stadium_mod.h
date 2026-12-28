// =============================================================================
// Main menu picture: a small stadium from above, the way the match module draws it
// =============================================================================
// The menu shows the same turf, stands, boards, goals, players and ball as a live
// HD 2D++ match, because it is drawn by the same renderer. Only the renderer's
// picture parts are used: no match data, no analytics, no hooks, no sound. The play
// itself is the endless 16 second move from menu_bg_eval_frame().
// The stands are painted once per window size, after that a frame is one picture
// and some thirty small sprites.
// =============================================================================
#pragma once

struct MenuStadium {
    HD2DRenderer     r;
    HD2DTickSnapshot s;
    double           ref_x, ref_y;               // the referee follows play at his own pace
    bool             ref_set;
};

static constexpr double MENU_PITCH_LEN = 1100.0, MENU_PITCH_WID = 750.0;      // tenths of a yard, like the match engine

// The renderer's own release also clears the live match overlays, which belong to the match thread.
static void menu_stadium_release_target(HD2DRenderer& r) {
    auto drop = [](auto*& p) { if (p) { p->Release(); p = nullptr; } };
    for (int i = 0; i < HD2DRenderer::HD2D_SPRITE_POOL; ++i) {
        drop(r.tok_pool_bmp[i]);  r.tok_pool_key[i] = 0u;
        drop(r.name_pool_bmp[i]); r.name_pool_key[i] = 0u;
    }
    for (int i = 0; i < 8; ++i) { drop(r.ptr_bead_bmp[i]); r.ptr_bead_key[i] = 0u; }
    for (int i = 0; i < 2; ++i) { drop(r.goal_over_bmp[i]); r.goal_over_key[i] = 0u; }
    r.tok_pool_next = r.name_pool_next = r.ptr_bead_next = 0;
    drop(r.lay_crowd_bmp); drop(r.wx_tile_brush); drop(r.wx_tile_bmp);
    drop(r.bmp_shadow_sprite); drop(r.static_bg_bmp);
    drop(r.brush_highlight); drop(r.brush_shadow); drop(r.brush_solid);
    drop(r.rt);
    r.bound_hwnd = nullptr; r.rt_w = r.rt_h = 0u; r.static_key_valid = false;
}

static void menu_stadium_release_all(HD2DRenderer& r) {
    menu_stadium_release_target(r);
    r.release_text_layouts();
    if (r.turf_scratch_buf) { HeapFree(GetProcessHeap(), 0, r.turf_scratch_buf); r.turf_scratch_buf = nullptr; r.turf_scratch_cap = 0u; }
    IUnknown* all[] = { r.geom_pointer, r.stroke_round, r.fmt_var_hint, r.fmt_var_reason, r.fmt_var_title, r.fmt_var_badge, r.fmt_toast,
                        r.fmt_crowd, r.fmt_name, r.fmt_bench_num, r.fmt_number, r.dw_factory, r.d2d_factory };
    for (IUnknown* p : all) if (p) p->Release();
    r = {};
}

// Brushes the players and shadows need, on a target that already exists
static bool menu_stadium_make_brushes(HD2DRenderer& r) {
    const D2D1_COLOR_F white = d2d_rgba(1.f, 1.f, 1.f, 1.f);
    if (FAILED(r.rt->CreateSolidColorBrush(&white, nullptr, &r.brush_solid)) || !r.brush_solid) return false;
    auto radial = [&](const D2D1_GRADIENT_STOP* st, D2D1_POINT_2F off, ID2D1RadialGradientBrush** out) {
        ID2D1GradientStopCollection* c = nullptr;
        if (FAILED(r.rt->CreateGradientStopCollection(st, 3, D2D1_GAMMA_2_2, D2D1_EXTEND_MODE_CLAMP, &c)) || !c) return;
        D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES p{ { 0.f, 0.f }, off, 1.f, 1.f };
        r.rt->CreateRadialGradientBrush(&p, nullptr, c, out);
        c->Release();
    };
    const D2D1_GRADIENT_STOP shade[3] = { { 0.f, d2d_rgba(0.02f, 0.04f, 0.02f, 0.46f) }, { 0.56f, d2d_rgba(0.02f, 0.04f, 0.02f, 0.18f) }, { 1.f, d2d_rgba(0.02f, 0.04f, 0.02f, 0.f) } };
    const D2D1_GRADIENT_STOP depth[3] = { { 0.f, d2d_rgba(1.f, 1.f, 1.f, 0.11f) }, { 0.55f, d2d_rgba(1.f, 1.f, 1.f, 0.f) }, { 1.f, d2d_rgba(0.f, 0.f, 0.f, 0.12f) } };
    radial(shade, { 0.f, 0.f }, &r.brush_shadow);
    radial(depth, { -0.30f, -0.35f }, &r.brush_highlight);
    r.rt->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
    r.rt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    return r.brush_shadow != nullptr;
}

static bool menu_stadium_open(HD2DRenderer& r, HWND hwnd, uint32_t w, uint32_t h) {
    if (r.rt && r.bound_hwnd == hwnd && r.rt_w == w && r.rt_h == h) return true;
    menu_stadium_release_target(r);
    if (!r.init_factories()) return false;
    D2D1_RENDER_TARGET_PROPERTIES p{};
    p.pixelFormat = { DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE };
    p.dpiX = p.dpiY = 96.f;
    D2D1_HWND_RENDER_TARGET_PROPERTIES hp{};
    hp.hwnd = hwnd; hp.pixelSize = { w, h }; hp.presentOptions = D2D1_PRESENT_OPTIONS_IMMEDIATELY;
    if (FAILED(r.d2d_factory->CreateHwndRenderTarget(&p, &hp, &r.rt)) || !r.rt) return false;
    r.bound_hwnd = hwnd; r.rt_w = w; r.rt_h = h;
    if (menu_stadium_make_brushes(r)) return true;
    menu_stadium_release_target(r);
    return false;
}

// Where the pitch lies in the picture and what kind of ground it is: a full, compact four-stand stadium on a dry afternoon
static void menu_stadium_ground(HD2DTickSnapshot& s, uint32_t w, uint32_t h) {
    HD2DPitchGeom& g = s.geom;
    g = {};
    g.ww = static_cast<int16_t>(w); g.wh = static_cast<int16_t>(h);
    const double by_h = h * 0.80 / MENU_PITCH_WID, by_w = w * 0.80 / MENU_PITCH_LEN;
    g.scale = by_h < by_w ? by_h : by_w;
    g.x_off       = static_cast<int16_t>((w - MENU_PITCH_LEN * g.scale) * 0.5 + 0.5);
    g.y_off_horiz = static_cast<int16_t>((h - MENU_PITCH_WID * g.scale) * 0.5 + 0.5);
    g.y_off_vert  = static_cast<int16_t>(h);
    g.world_len = MENU_PITCH_LEN; g.world_wid = MENU_PITCH_WID; g.goal_depth_w = 18.0;
    g.icon_px = static_cast<int16_t>(h * 0.031f + 5.f); g.ball_px = static_cast<int16_t>(h * 0.012f + 4.f);
    g.crowd_valid = 1u; g.stadium_cap = 31500; g.attendance = 30400; g.home_club_rep = 7200u;
    g.stadium_uid = 31u;                                            // a closed bowl: its stands reach every edge of the picture
    g.time_valid = 1u; g.kickoff_hour = 15u; g.match_month = 9u;
    g.cur_slice = -1;
    s.kits[0] = { 0xFF1B4A8Cu, 0xFFE9EEF4u, 0xFFFFFFFFu, 0xFFE9EEF4u, 0u };
    s.kits[1] = { 0xFF3F9A46u, 0xFFE9EEF4u, 0xFFFFFFFFu, 0xFFE9EEF4u, 0u };
    s.kits[2] = { 0xFFB02A34u, 0xFFF2F2F2u, 0xFFFFFFFFu, 0xFFF2F2F2u, 0u };
    s.kits[3] = { 0xFFD98A2Bu, 0xFF20242Au, 0xFFFFFFFFu, 0xFF20242Au, 0u };
}

// Puts one moment of the endless move into the form the match renderer reads
static void menu_stadium_play(MenuStadium& m, double sec, float dt) {
    MenuAnimFrame f{};
    menu_bg_eval_frame(sec, &f);
    HD2DTickSnapshot& s = m.s;
    s.player_count = 25;
    double last_home = 1.0, last_away = 0.0;                       // the linesmen keep level with the last defender
    for (int i = 0; i < 22; ++i) {
        const MenuAnimPlayer& p = f.players[i];
        HD2DPlayerSnap& o = s.players[i];
        const bool gk = p.num == 1u;
        const HD2DKitColors& k = s.kits[(p.team ? 2 : 0) + (gk ? 1 : 0)];
        o.x = p.ny * MENU_PITCH_WID; o.y = p.nx * MENU_PITCH_LEN; o.z = 0.0;
        o.angle_deg = fmodf(p.heading * 57.2957795f + 450.f, 360.f);
        o.team_idx = (p.team ? 2 : 0) + (gk ? 1 : 0);
        o.primary_argb = k.primary_argb; o.secondary_argb = k.secondary_argb; o.text_argb = k.text_argb;
        o.kind = HD2D_ENT_PLAYER; o.is_bench = 0u; o.show_name = 0u; o.valid = 1u;
        swprintf(o.shirt, 6, L"%d", static_cast<int>(p.num));
        if (!gk && !p.team && p.nx < last_home) last_home = p.nx;
        if (!gk && p.team && p.nx > last_away)  last_away = p.nx;
    }
    const double tx = 0.5 + (f.ball_nx - 0.5) * 0.72 - 0.05, ty = 0.5 + (f.ball_ny - 0.5) * 0.45;
    const double a = m.ref_set ? (dt * 0.9 < 1.0 ? dt * 0.9 : 1.0) : 1.0;
    m.ref_x += (tx - m.ref_x) * a; m.ref_y += (ty - m.ref_y) * a; m.ref_set = true;
    const double off[3][2] = { { m.ref_x, m.ref_y }, { last_home, 1.022 }, { last_away, -0.022 } };
    for (int i = 0; i < 3; ++i) {
        HD2DPlayerSnap& o = s.players[22 + i];
        o = {};
        o.y = off[i][0] * MENU_PITCH_LEN; o.x = off[i][1] * MENU_PITCH_WID;
        o.angle_deg = fmodf(static_cast<float>(atan2(f.ball_ny - off[i][1], f.ball_nx - off[i][0])) * 57.2957795f + 450.f, 360.f);
        o.team_idx = 4; o.kind = i == 0 ? HD2D_ENT_REFEREE : HD2D_ENT_LINESMAN; o.valid = 1u;
    }
    s.ball = { f.ball_ny * MENU_PITCH_WID, f.ball_nx * MENU_PITCH_LEN, f.ball_z * 0.8, 0u, 0xFFFFFFFFu, 1u };
}

static void menu_stadium_draw(MenuStadium& m, float dt) {
    HD2DRenderer& r = m.r;
    if (!r.static_bg_bmp) return;
    const HD2DTickSnapshot& s = m.s;
    const HD2DPitchGeom& g = s.geom;
    float pl, pt, pr, pb;
    hd2d_world_to_local(0.0, 0.0, g, &pl, &pt);
    hd2d_world_to_local(g.world_wid, g.world_len, g, &pr, &pb);
    const D2D1_RECT_F full = d2d_rc(0.f, 0.f, static_cast<float>(r.rt_w), static_cast<float>(r.rt_h));
    const HD2DSurroundLayout lay = hd2d_compute_surround_layout(full.right, full.bottom, pl, pt, pr, pb, g.scale, false, g.bench_side,
                                                                r.static_key_valid ? r.static_key.archetype_id : 16u);
    r.anim_time_s += dt;
    r.draw_goals_under_layer(g, pl, pt, pr, pb, lay.goal_depth);
    const float base_r = static_cast<float>(g.icon_px) * 0.56f;
    float x[HD2D_MAX_PLAYERS], y[HD2D_MAX_PLAYERS];
    for (int i = 0; i < s.player_count; ++i) {
        const HD2DPlayerSnap& p = s.players[i];
        hd2d_world_to_local(p.x, p.y, g, &x[i], &y[i]);
        const float e = HD2DRenderer::entity_radius(p, base_r), rx = e * 1.12f, ry = rx * 0.88f;
        r.brush_shadow->SetOpacity(0.84f);
        r.brush_shadow->SetCenter(d2d_pt(x[i] + e * 0.20f, y[i] + e * 0.26f));
        r.brush_shadow->SetRadiusX(rx); r.brush_shadow->SetRadiusY(ry);
        const D2D1_ELLIPSE se = d2d_el(x[i] + e * 0.20f, y[i] + e * 0.26f, rx, ry);
        r.rt->FillEllipse(&se, r.brush_shadow);
    }
    for (int i = 0; i < s.player_count; ++i) r.draw_player_decor_pre(s.players[i], x[i], y[i], s.players[i].angle_deg, base_r, false);
    for (int i = 0; i < s.player_count; ++i) r.draw_player_disc_sprite(i, s.players[i], x[i], y[i], s.players[i].angle_deg, base_r);
    float bx, by;
    hd2d_world_to_local(s.ball.x, s.ball.y, g, &bx, &by);
    r.draw_ball(s.ball, bx, by, static_cast<float>(s.ball.z), g, false);
    r.draw_goals_over_layer(g, pl, pt, pr, pb, lay.goal_depth);
}

// A whole frame on the open target
static HRESULT menu_stadium_frame(MenuStadium& m, double sec, float dt) {
    HD2DRenderer& r = m.r;
    menu_stadium_ground(m.s, r.rt_w, r.rt_h);
    menu_stadium_play(m, sec, dt);
    float pl, pt, pr, pb;
    hd2d_world_to_local(0.0, 0.0, m.s.geom, &pl, &pt);
    hd2d_world_to_local(MENU_PITCH_WID, MENU_PITCH_LEN, m.s.geom, &pr, &pb);
    r.ensure_static_bg_bitmap(m.s, pl, pt, pr, pb);                // painted once per window size
    if (!r.static_bg_bmp) return E_FAIL;
    const D2D1_RECT_F full = d2d_rc(0.f, 0.f, static_cast<float>(r.rt_w), static_cast<float>(r.rt_h));
    const D2D1_RECT_F line = d2d_rc(0.5f, 0.5f, full.right - 0.5f, full.bottom - 0.5f);
    const D2D1_COLOR_F edge = fmui_rgb(0x3A5068u);
    r.rt->BeginDraw();
    r.rt->DrawBitmap(r.static_bg_bmp, &full, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR, nullptr);
    menu_stadium_draw(m, dt);
    r.brush_solid->SetColor(&edge);                                // the same thin line that frames the skin's boxes
    r.rt->DrawRectangle(&line, r.brush_solid, 1.0f, nullptr);
    return r.rt->EndDraw(nullptr, nullptr);
}

struct MenuStadiumCall { MenuStadium* m; HWND hwnd; uint32_t w, h; double sec; float dt; HRESULT hr; };

static void __cdecl menu_stadium_frame_inner(void* raw) {
    MenuStadiumCall& c = *static_cast<MenuStadiumCall*>(raw);
    MenuStadium& m = *c.m;
    HD2DRenderer& r = m.r;
    if (!menu_stadium_open(r, c.hwnd, c.w, c.h)) { c.hr = E_FAIL; return; }
    c.hr = menu_stadium_frame(m, c.sec, c.dt);
}

static DWORD WINAPI menu_bg_render_thread(LPVOID) {
    static MenuStadium m = {};
    LARGE_INTEGER fq{}, t0{}, last{};
    QueryPerformanceFrequency(&fq);
    QueryPerformanceCounter(&t0);
    last = t0;
    int faults = 0;
    while (g_mbg_thread_run.load(std::memory_order_acquire) && faults < 5) {
        const HWND ch = g_mbg_child_hwnd.load(std::memory_order_acquire);
        RECT rc{};
        if (!g_mbg_enabled || !g_mbg_intro_active.load(std::memory_order_acquire) || !ch || !IsWindow(ch) || !IsWindowVisible(ch) ||
            !GetClientRect(ch, &rc) || rc.right < 200 || rc.bottom < 120) {
            if (m.r.rt) menu_stadium_release_target(m.r);          // nothing is kept while the menu is out of sight
            Sleep(50);
            continue;
        }
        LARGE_INTEGER now{};
        QueryPerformanceCounter(&now);
        float dt = static_cast<float>(static_cast<double>(now.QuadPart - last.QuadPart) / static_cast<double>(fq.QuadPart));
        if (dt > 0.1f) dt = 0.016f;
        last = now;
        MenuStadiumCall c{ &m, ch, static_cast<uint32_t>(rc.right), static_cast<uint32_t>(rc.bottom),
                           static_cast<double>(now.QuadPart - t0.QuadPart) / static_cast<double>(fq.QuadPart), dt, E_FAIL };
        if (!run_guarded_call(&menu_stadium_frame_inner, &c) || FAILED(c.hr)) {
            if (c.hr != static_cast<HRESULT>(D2DERR_RECREATE_TARGET)) ++faults;
            menu_stadium_release_target(m.r);
            Sleep(30);
            continue;
        }
        faults = 0;
        Sleep(16);
    }
    menu_stadium_release_all(m.r);
    return 0;
}
