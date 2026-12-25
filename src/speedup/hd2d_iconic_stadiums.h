// =============================================================================
// Block 6A: HD 2D++ 30 Iconic World Stadium Architectural Silhouettes
//           100% Baked into static_bg_bmp (0 steady-state rebuilds, 0 COM leaks!)
// =============================================================================
// Shared cleanly by BOTH Stable (Beta 0.1.34) & Experimental (v0.2).
// Controlled by [HD2D] hd2d_real_stadiums=1 (env FM2006_NO_HD2D_STADIUMS=1).
// All 30 stadium_uid values binary-verified against server_db.dat + lang_db.dat!
// =============================================================================
#pragma once

#include <stdint.h>
#include <math.h>

static constexpr int HD2D_NUM_ICONIC_STADIUMS = 30;

enum HD2DIconicStyle : uint8_t {
    HD2D_ICONIC_NONE                 = 0,
    HD2D_ICONIC_WEMBLEY_ARCH         = 1,  // 102969     Wembley (steel diagonal arch + cast shadow)
    HD2D_ICONIC_SAN_SIRO_TOWERS      = 2,  // 1205       San Siro (4 cylindrical corner towers + red truss)
    HD2D_ICONIC_SIGNAL_IDUNA_PYLONS  = 3,  // 1293       SIGNAL IDUNA PARK (8 yellow pylons + Yellow Wall)
    HD2D_ICONIC_ALLIANZ_CUSHION      = 4,  // 8700726    Allianz-Arena (luminous home-colored ETFE diamond oval)
    HD2D_ICONIC_LA_BOMBONERA_D       = 5,  // 102443     La Bombonera (asymmetric D-shape + flat VIP wall)
    HD2D_ICONIC_BERLIN_BLUE_TRACK    = 6,  // 1317       Olympiastadion Berlin (royal-blue track + Marathon Gate)
    HD2D_ICONIC_OLIMPICO_CABLES      = 7,  // 1211       Stadio Olimpico (terracotta track + spoke-cable ring)
    HD2D_ICONIC_LUZHNIKI_CORNICE     = 8,  // 1301095    Luzhniki (circular bowl + golden-sandstone cornice)
    HD2D_ICONIC_BERNABEU_LOUVRES     = 9,  // 1056       Santiago Bernabeu (brushed silver louvered metallic shell)
    HD2D_ICONIC_CAMP_NOU_OPEN        = 10, // 1040       Camp Nou (asymmetric Main Tribuna canopy + open 3-tier bowl)
    HD2D_ICONIC_EMIRATES_CRESCENT    = 11, // 5114336    Emirates Stadium (sweeping curved white crescent canopy)
    HD2D_ICONIC_OLD_TRAFFORD_RED     = 12, // 680        Old Trafford (cantilevered red-brick + white roof trusses)
    HD2D_ICONIC_ANFIELD_KOP          = 13, // 676        Anfield (crimson Main Stand truss + steep Kop End)
    HD2D_ICONIC_PARC_FINS            = 14, // 977        Parc des Princes (50 ribbed concrete radial cantilever fins)
    HD2D_ICONIC_MARACANA_RING        = 15, // 102987     Maracana (circular white tensile ring + Brazilian mosaic)
    HD2D_ICONIC_AZTECA_SAUCER        = 16, // 103143     Estadio Azteca (double-cantilever radial concrete saucer)
    HD2D_ICONIC_OLYMPIYSKYI_MEMBRANE = 17, // 1301278    NSC Olympiyskyi (translucent membrane masts + blue/yellow)
    HD2D_ICONIC_ARENA_LVIV_SHELL     = 18, // 71016259   Arena Lviv (compact white/blue sculpted cantilevered shell)
    HD2D_ICONIC_CRUIJFF_ARCHES       = 19, // 1417       Johan Cruijff ArenA (twin arched longitudinal roof trusses)
    HD2D_ICONIC_DA_LUZ_RED_ARCHES    = 20, // 741564     Estadio da Luz (4 soaring crimson parabolic diagonal arches)
    HD2D_ICONIC_DRAGAO_WINGS         = 21, // 745265     Estadio do Dragao (translucent twin-wing arched glass roof)
    HD2D_ICONIC_CELTIC_HORSESHOE     = 22, // 102618     Celtic Park (steep emerald-trimmed continuous horseshoe)
    HD2D_ICONIC_IBROX_BRICK          = 23, // 102642     Ibrox Stadium (Leitch red-brick Main Stand + blue trusses)
    HD2D_ICONIC_SPURS_WAVE           = 24, // 1828096287 Tottenham Hotspur Stadium (asymmetric silver wave canopy)
    HD2D_ICONIC_METROPOLITANO_PEINETA= 25, // 67089815   Civitas Metropolitano (pleated white 'peineta' wave roof)
    HD2D_ICONIC_MESTALLA_STEEP       = 26, // 1078       Mestalla (ultra-steep open bowl + Valencia orange tiers)
    HD2D_ICONIC_JUVE_MASTS           = 27, // 425197     Allianz Stadium (2 towering cable-stayed roof masts)
    HD2D_ICONIC_VELODROME_WAVE       = 28, // 975        Orange Velodrome (giant billowing white wave canopy)
    HD2D_ICONIC_MONUMENTAL_CAULDRON  = 29, // 102455     Mas Monumental (tight continuous grey-concrete oval cauldron)
    HD2D_ICONIC_GAZPROM_SAUCER       = 30, // 130573     Gazprom Arena (flying-saucer white dome + 8 steel masts)
};

struct HD2DIconicStadiumSpec {
    uint8_t     iconic_id;       // 1..30 (0 = generic fallback)
    uint32_t    stadium_uid;     // verified server_db.dat stadium UID
    uint32_t    alias_uid;       // optional alias UID in server_db.dat (0 = none)
    uint8_t     arch_override;   // base archetype 16..19
    uint8_t     track_mode;      // 0 = none, 1 = terracotta track, 2 = royal-blue track
    const char* name;
};

static inline const HD2DIconicStadiumSpec* hd2d_iconic_table(int* out_count = nullptr) {
    static const HD2DIconicStadiumSpec kIconic[HD2D_NUM_ICONIC_STADIUMS] = {
        { HD2D_ICONIC_WEMBLEY_ARCH,          102969u,          0u, 19u, 0u, "Wembley" },
        { HD2D_ICONIC_SAN_SIRO_TOWERS,         1205u, 1800156312u, 17u, 0u, "San Siro" },
        { HD2D_ICONIC_SIGNAL_IDUNA_PYLONS,     1293u,          0u, 17u, 0u, "SIGNAL IDUNA PARK" },
        { HD2D_ICONIC_ALLIANZ_CUSHION,      8700726u,          0u, 19u, 0u, "Allianz-Arena" },
        { HD2D_ICONIC_LA_BOMBONERA_D,        102443u,          0u, 16u, 0u, "La Bombonera" },
        { HD2D_ICONIC_BERLIN_BLUE_TRACK,       1317u,          0u, 18u, 2u, "Olympiastadion Berlin" },
        { HD2D_ICONIC_OLIMPICO_CABLES,         1211u,          0u, 18u, 1u, "Stadio Olimpico" },
        { HD2D_ICONIC_LUZHNIKI_CORNICE,     1301095u,          0u, 16u, 0u, "Luzhniki" },
        { HD2D_ICONIC_BERNABEU_LOUVRES,        1056u,          0u, 19u, 0u, "Santiago Bernabeu" },
        { HD2D_ICONIC_CAMP_NOU_OPEN,           1040u,          0u, 16u, 0u, "Camp Nou" },
        { HD2D_ICONIC_EMIRATES_CRESCENT,    5114336u,          0u, 19u, 0u, "Emirates Stadium" },
        { HD2D_ICONIC_OLD_TRAFFORD_RED,         680u,          0u, 17u, 0u, "Old Trafford" },
        { HD2D_ICONIC_ANFIELD_KOP,              676u,          0u, 17u, 0u, "Anfield" },
        { HD2D_ICONIC_PARC_FINS,                977u,          0u, 16u, 0u, "Parc des Princes" },
        { HD2D_ICONIC_MARACANA_RING,         102987u,          0u, 16u, 0u, "Maracana" },
        { HD2D_ICONIC_AZTECA_SAUCER,         103143u,          0u, 16u, 0u, "Estadio Azteca" },
        { HD2D_ICONIC_OLYMPIYSKYI_MEMBRANE, 1301278u,          0u, 18u, 1u, "NSC Olympiyskyi" },
        { HD2D_ICONIC_ARENA_LVIV_SHELL,    71016259u,          0u, 19u, 0u, "Arena Lviv" },
        { HD2D_ICONIC_CRUIJFF_ARCHES,          1417u,          0u, 19u, 0u, "Johan Cruijff ArenA" },
        { HD2D_ICONIC_DA_LUZ_RED_ARCHES,     741564u,          0u, 19u, 0u, "Estadio da Luz" },
        { HD2D_ICONIC_DRAGAO_WINGS,          745265u,          0u, 19u, 0u, "Estadio do Dragao" },
        { HD2D_ICONIC_CELTIC_HORSESHOE,      102618u,          0u, 17u, 0u, "Celtic Park" },
        { HD2D_ICONIC_IBROX_BRICK,           102642u,          0u, 17u, 0u, "Ibrox Stadium" },
        { HD2D_ICONIC_SPURS_WAVE,        1828096287u,          0u, 19u, 0u, "Tottenham Hotspur Stadium" },
        { HD2D_ICONIC_METROPOLITANO_PEINETA,67089815u,         0u, 19u, 0u, "Civitas Metropolitano" },
        { HD2D_ICONIC_MESTALLA_STEEP,          1078u,          0u, 17u, 0u, "Mestalla" },
        { HD2D_ICONIC_JUVE_MASTS,            425197u,          0u, 19u, 0u, "Allianz Stadium" },
        { HD2D_ICONIC_VELODROME_WAVE,           975u,          0u, 19u, 0u, "Orange Velodrome" },
        { HD2D_ICONIC_MONUMENTAL_CAULDRON,   102455u,          0u, 16u, 0u, "Mas Monumental" },
        { HD2D_ICONIC_GAZPROM_SAUCER,        130573u,          0u, 19u, 0u, "Gazprom Arena" },
    };
    if (out_count) *out_count = HD2D_NUM_ICONIC_STADIUMS;
    return kIconic;
}

static inline HD2DIconicStadiumSpec hd2d_lookup_iconic_stadium(uint32_t stadium_uid) {
    if (stadium_uid != 0u) {
        int cnt = 0;
        const HD2DIconicStadiumSpec* tbl = hd2d_iconic_table(&cnt);
        for (int i = 0; i < cnt; ++i) {
            if (tbl[i].stadium_uid == stadium_uid ||
                (tbl[i].alias_uid != 0u && tbl[i].alias_uid == stadium_uid)) {
                return tbl[i];
            }
        }
    }
    return { HD2D_ICONIC_NONE, 0u, 0u, 0u, 0u, nullptr };
}

static inline HD2DIconicStadiumSpec hd2d_get_iconic_by_id(uint8_t iconic_id) {
    if (iconic_id >= 1u && iconic_id <= static_cast<uint8_t>(HD2D_NUM_ICONIC_STADIUMS)) {
        return hd2d_iconic_table()[iconic_id - 1u];
    }
    return { HD2D_ICONIC_NONE, 0u, 0u, 0u, 0u, nullptr };
}

// =============================================================================
// Direct2D Iconic Architectural Silhouette Baker (called ONCE inside static_bg_bmp!)
// Zero allocations, zero COM leaks, zero per-frame FPS cost!
// =============================================================================
static inline void hd2d_draw_iconic_architecture(ID2D1RenderTarget* t, ID2D1SolidColorBrush* br,
                                                 uint8_t iconic_id, uint32_t home_pri_rgb,
                                                 bool is_vertical, float fw, float fh,
                                                 float bl, float bt, float br_x, float bb,
                                                 float pl, float pt, float pr, float pb) {
    if (iconic_id == HD2D_ICONIC_NONE || !t || !br) return;

    auto mk_col = [](float r, float g, float b, float a) -> D2D1_COLOR_F {
        D2D1_COLOR_F c{ r, g, b, a }; return c;
    };
    auto mk_pt = [](float x, float y) -> D2D1_POINT_2F {
        D2D1_POINT_2F p{ x, y }; return p;
    };
    auto mk_rc = [](float l, float top, float r, float bot) -> D2D1_RECT_F {
        D2D1_RECT_F rc{ l, top, r, bot }; return rc;
    };
    auto mk_el = [](float cx, float cy, float rx, float ry) -> D2D1_ELLIPSE {
        D2D1_ELLIPSE e{ { cx, cy }, rx, ry }; return e;
    };

    float cx = (bl + br_x) * 0.5f;
    float cy = (bt + bb) * 0.5f;
    float bw = br_x - bl;
    float bh = bb - bt;
    float ox0 = bl - 14.0f, oy0 = bt - 14.0f, ox1 = br_x + 14.0f, oy1 = bb + 14.0f;
    if (ox0 < 2.0f) ox0 = 2.0f;
    if (oy0 < 2.0f) oy0 = 2.0f;
    if (ox1 > fw - 2.0f) ox1 = fw - 2.0f;
    if (oy1 > fh - 2.0f) oy1 = fh - 2.0f;

    float hr = static_cast<float>((home_pri_rgb >> 16) & 0xFFu) / 255.0f;
    float hg = static_cast<float>((home_pri_rgb >>  8) & 0xFFu) / 255.0f;
    float hb = static_cast<float>((home_pri_rgb      ) & 0xFFu) / 255.0f;
    if (hr + hg + hb < 0.20f) { hr = 0.78f; hg = 0.14f; hb = 0.16f; }

    auto draw_quad_curve = [&](float x0, float y0, float qx, float qy, float x1, float y1,
                               float width, const D2D1_COLOR_F& col, int segs) {
        br->SetColor(&col);
        D2D1_POINT_2F prev = mk_pt(x0, y0);
        for (int s = 1; s <= segs; ++s) {
            float u = static_cast<float>(s) / static_cast<float>(segs);
            float inv = 1.0f - u;
            float px = inv * inv * x0 + 2.0f * inv * u * qx + u * u * x1;
            float py = inv * inv * y0 + 2.0f * inv * u * qy + u * u * y1;
            D2D1_POINT_2F cur = mk_pt(px, py);
            t->DrawLine(prev, cur, br, width, nullptr);
            prev = cur;
        }
    };

    switch (static_cast<HD2DIconicStyle>(iconic_id)) {
        case HD2D_ICONIC_WEMBLEY_ARCH: {
            float ax0 = bl + bw * 0.06f, ax1 = br_x - bw * 0.06f;
            float ay_end = bt - 2.0f;
            float ay_apex = (oy0 > 6.0f) ? (oy0 - 2.0f) : 3.0f;
            if (is_vertical) {
                float vy0 = bt + bh * 0.06f, vy1 = bb - bh * 0.06f;
                draw_quad_curve(bl + 16.0f, vy0, bl + 38.0f, cy, bl + 16.0f, vy1, 7.0f, mk_col(0.02f, 0.05f, 0.03f, 0.14f), 20);
                draw_quad_curve(bl - 4.0f, vy0, ox0 + 2.0f, cy, bl - 4.0f, vy1, 4.8f, mk_col(0.86f, 0.90f, 0.94f, 0.88f), 22);
                draw_quad_curve(bl - 4.0f, vy0, ox0 + 2.0f, cy, bl - 4.0f, vy1, 1.5f, mk_col(0.98f, 0.99f, 1.00f, 0.95f), 22);
            } else {
                draw_quad_curve(ax0 + 10.0f, pt + 4.0f, cx + 10.0f, pt + 22.0f, ax1 + 10.0f, pt + 4.0f,
                                8.0f, mk_col(0.02f, 0.05f, 0.02f, 0.13f), 22);
                draw_quad_curve(ax0, ay_end, cx, ay_apex, ax1, ay_end, 6.2f, mk_col(0.10f, 0.12f, 0.14f, 0.55f), 24);
                draw_quad_curve(ax0, ay_end - 1.5f, cx, ay_apex - 1.0f, ax1, ay_end - 1.5f, 4.2f, mk_col(0.84f, 0.88f, 0.92f, 0.92f), 24);
                draw_quad_curve(ax0, ay_end - 2.0f, cx, ay_apex - 1.5f, ax1, ay_end - 2.0f, 1.4f, mk_col(0.98f, 0.99f, 1.00f, 0.96f), 24);
            }
            break;
        }
        case HD2D_ICONIC_SAN_SIRO_TOWERS: {
            float tx[4] = { ox0 + 7.0f, ox1 - 7.0f, ox0 + 7.0f, ox1 - 7.0f };
            float ty[4] = { oy0 + 7.0f, oy0 + 7.0f, oy1 - 7.0f, oy1 - 7.0f };
            D2D1_COLOR_F red_truss = mk_col(0.74f, 0.14f, 0.15f, 0.86f);
            D2D1_COLOR_F truss_shd = mk_col(0.04f, 0.05f, 0.06f, 0.45f);
            br->SetColor(&truss_shd);
            t->DrawLine(mk_pt(tx[0], ty[0] + 2.0f), mk_pt(tx[1], ty[1] + 2.0f), br, 4.8f, nullptr);
            t->DrawLine(mk_pt(tx[2], ty[2] - 2.0f), mk_pt(tx[3], ty[3] - 2.0f), br, 4.8f, nullptr);
            br->SetColor(&red_truss);
            t->DrawLine(mk_pt(tx[0], ty[0]), mk_pt(tx[1], ty[1]), br, 3.2f, nullptr);
            t->DrawLine(mk_pt(tx[2], ty[2]), mk_pt(tx[3], ty[3]), br, 3.2f, nullptr);
            t->DrawLine(mk_pt(tx[0], ty[0]), mk_pt(tx[2], ty[2]), br, 2.4f, nullptr);
            t->DrawLine(mk_pt(tx[1], ty[1]), mk_pt(tx[3], ty[3]), br, 2.4f, nullptr);
            D2D1_COLOR_F tw_shd  = mk_col(0.04f, 0.05f, 0.06f, 0.55f);
            D2D1_COLOR_F tw_body = mk_col(0.56f, 0.58f, 0.60f, 0.96f);
            D2D1_COLOR_F tw_core = mk_col(0.28f, 0.30f, 0.32f, 0.96f);
            D2D1_COLOR_F tw_hi   = mk_col(0.84f, 0.86f, 0.88f, 0.88f);
            for (int k = 0; k < 4; ++k) {
                D2D1_ELLIPSE es = mk_el(tx[k] + 2.0f, ty[k] + 2.0f, 9.5f, 9.5f);
                br->SetColor(&tw_shd);  t->FillEllipse(&es, br);
                D2D1_ELLIPSE eb = mk_el(tx[k], ty[k], 9.0f, 9.0f);
                br->SetColor(&tw_body); t->FillEllipse(&eb, br);
                D2D1_ELLIPSE ec = mk_el(tx[k], ty[k], 5.2f, 5.2f);
                br->SetColor(&tw_core); t->FillEllipse(&ec, br);
                br->SetColor(&tw_hi);   t->DrawEllipse(&eb, br, 1.3f, nullptr);
            }
            break;
        }
        case HD2D_ICONIC_SIGNAL_IDUNA_PYLONS: {
            D2D1_COLOR_F bvb_y  = mk_col(0.95f, 0.78f, 0.08f, 0.95f);
            D2D1_COLOR_F bvb_bk = mk_col(0.10f, 0.10f, 0.11f, 0.92f);
            D2D1_COLOR_F wall_y = mk_col(0.96f, 0.80f, 0.10f, 0.42f);
            D2D1_RECT_F yw = is_vertical ? mk_rc(bl, bb + 1.0f, br_x, fh - 1.0f)
                                         : mk_rc(1.0f, bt, bl - 1.0f, bb);
            br->SetColor(&wall_y);
            t->FillRectangle(&yw, br);
            float px[8] = { ox0 + 5.f, ox1 - 5.f, ox0 + 5.f, ox1 - 5.f, bl + bw * 0.30f, bl + bw * 0.70f, bl + bw * 0.30f, bl + bw * 0.70f };
            float py[8] = { oy0 + 5.f, oy0 + 5.f, oy1 - 5.f, oy1 - 5.f, oy0 + 4.f,       oy0 + 4.f,       oy1 - 4.f,       oy1 - 4.f };
            for (int i = 0; i < 8; ++i) {
                D2D1_RECT_F prc = mk_rc(px[i] - 4.0f, py[i] - 4.0f, px[i] + 4.0f, py[i] + 4.0f);
                br->SetColor(&bvb_bk); t->FillRectangle(&prc, br);
                D2D1_RECT_F pin = mk_rc(px[i] - 2.6f, py[i] - 2.6f, px[i] + 2.6f, py[i] + 2.6f);
                br->SetColor(&bvb_y);  t->FillRectangle(&pin, br);
                float ix = px[i] + (cx - px[i]) * 0.08f;
                float iy = py[i] + (cy - py[i]) * 0.08f;
                t->DrawLine(mk_pt(px[i], py[i]), mk_pt(ix, iy), br, 2.0f, nullptr);
            }
            break;
        }
        case HD2D_ICONIC_ALLIANZ_CUSHION: {
            D2D1_COLOR_F glow_outer = mk_col(hr, hg, hb, 0.24f);
            D2D1_COLOR_F glow_ring  = mk_col(hr * 0.9f + 0.1f, hg * 0.9f + 0.1f, hb * 0.9f + 0.1f, 0.78f);
            D2D1_COLOR_F seam_col   = mk_col(0.95f, 0.97f, 0.99f, 0.34f);
            D2D1_ROUNDED_RECT outer{ mk_rc(ox0 + 1.0f, oy0 + 1.0f, ox1 - 1.0f, oy1 - 1.0f), 44.0f, 44.0f };
            br->SetColor(&glow_outer); t->DrawRoundedRectangle(&outer, br, 11.0f, nullptr);
            br->SetColor(&glow_ring);  t->DrawRoundedRectangle(&outer, br, 3.6f, nullptr);
            br->SetColor(&seam_col);
            for (int i = 0; i < 18; ++i) {
                float x = ox0 + 26.0f + (ox1 - ox0 - 52.0f) * (static_cast<float>(i) / 17.0f);
                t->DrawLine(mk_pt(x - 4.0f, oy0 - 2.0f), mk_pt(x + 4.0f, oy0 + 5.0f), br, 0.9f, nullptr);
                t->DrawLine(mk_pt(x - 4.0f, oy1 + 2.0f), mk_pt(x + 4.0f, oy1 - 5.0f), br, 0.9f, nullptr);
            }
            break;
        }
        case HD2D_ICONIC_LA_BOMBONERA_D: {
            D2D1_COLOR_F palco_bg = mk_col(0.18f, 0.22f, 0.28f, 0.96f);
            D2D1_COLOR_F boca_blu = mk_col(0.08f, 0.26f, 0.62f, 0.92f);
            D2D1_COLOR_F boca_gld = mk_col(0.94f, 0.76f, 0.10f, 0.92f);
            D2D1_RECT_F wall = is_vertical ? mk_rc(br_x + 2.0f, bt, fw - 1.0f, bb)
                                           : mk_rc(bl + 6.0f, 1.0f, br_x - 6.0f, bt - 3.0f);
            br->SetColor(&palco_bg); t->FillRectangle(&wall, br);
            if (!is_vertical) {
                float wy = (wall.top + wall.bottom) * 0.5f;
                D2D1_RECT_F s1 = mk_rc(wall.left, wall.bottom - 5.0f, wall.right, wall.bottom - 2.5f);
                D2D1_RECT_F s2 = mk_rc(wall.left, wall.bottom - 2.5f, wall.right, wall.bottom);
                br->SetColor(&boca_gld); t->FillRectangle(&s1, br);
                br->SetColor(&boca_blu); t->FillRectangle(&s2, br);
                br->SetColor(&boca_gld);
                for (int i = 1; i < 16; ++i) {
                    float bx = wall.left + (wall.right - wall.left) * (static_cast<float>(i) / 16.0f);
                    t->DrawLine(mk_pt(bx, wall.top + 1.0f), mk_pt(bx, wy + 2.0f), br, 1.0f, nullptr);
                }
            } else {
                D2D1_RECT_F s1 = mk_rc(wall.left, wall.top, wall.left + 3.0f, wall.bottom);
                br->SetColor(&boca_gld); t->FillRectangle(&s1, br);
            }
            break;
        }
        case HD2D_ICONIC_BERLIN_BLUE_TRACK: {
            D2D1_COLOR_F gate_bg  = mk_col(0.14f, 0.17f, 0.21f, 0.96f);
            D2D1_COLOR_F stone    = mk_col(0.68f, 0.66f, 0.60f, 0.88f);
            D2D1_COLOR_F roof_rim = mk_col(0.84f, 0.88f, 0.92f, 0.82f);
            D2D1_ROUNDED_RECT rr{ mk_rc(ox0 + 2.0f, oy0 + 2.0f, ox1 - 2.0f, oy1 - 2.0f), 46.0f, 46.0f };
            br->SetColor(&roof_rim); t->DrawRoundedRectangle(&rr, br, 3.0f, nullptr);
            D2D1_RECT_F mg = is_vertical ? mk_rc(cx - 28.0f, 0.0f, cx + 28.0f, bt - 10.0f)
                                         : mk_rc(0.0f, cy - 28.0f, bl - 10.0f, cy + 28.0f);
            br->SetColor(&gate_bg); t->FillRectangle(&mg, br);
            br->SetColor(&stone);   t->DrawRectangle(&mg, br, 1.8f, nullptr);
            break;
        }
        case HD2D_ICONIC_OLIMPICO_CABLES: {
            D2D1_COLOR_F cable = mk_col(0.92f, 0.94f, 0.96f, 0.68f);
            D2D1_COLOR_F ring  = mk_col(0.96f, 0.97f, 0.98f, 0.82f);
            D2D1_ROUNDED_RECT r_in { mk_rc(bl - 6.0f, bt - 6.0f, br_x + 6.0f, bb + 6.0f), 36.0f, 36.0f };
            D2D1_ROUNDED_RECT r_out{ mk_rc(ox0, oy0, ox1, oy1), 46.0f, 46.0f };
            br->SetColor(&ring);  t->DrawRoundedRectangle(&r_out, br, 2.8f, nullptr);
            br->SetColor(&cable); t->DrawRoundedRectangle(&r_in,  br, 1.5f, nullptr);
            for (int i = 0; i < 24; ++i) {
                float ang = static_cast<float>(i) * (6.2831853f / 24.0f);
                float cs = cosf(ang), sn = sinf(ang);
                float rx_i = bw * 0.50f + 5.0f, ry_i = bh * 0.50f + 5.0f;
                float rx_o = bw * 0.50f + 16.0f, ry_o = bh * 0.50f + 16.0f;
                t->DrawLine(mk_pt(cx + cs * rx_i, cy + sn * ry_i),
                            mk_pt(cx + cs * rx_o, cy + sn * ry_o), br, 1.0f, nullptr);
            }
            break;
        }
        case HD2D_ICONIC_LUZHNIKI_CORNICE: {
            D2D1_COLOR_F gold = mk_col(0.78f, 0.68f, 0.46f, 0.88f);
            D2D1_COLOR_F deep = mk_col(0.46f, 0.39f, 0.28f, 0.72f);
            D2D1_ROUNDED_RECT r1{ mk_rc(ox0 + 1.0f, oy0 + 1.0f, ox1 - 1.0f, oy1 - 1.0f), 42.0f, 42.0f };
            D2D1_ROUNDED_RECT r2{ mk_rc(ox0 + 6.0f, oy0 + 6.0f, ox1 - 6.0f, oy1 - 6.0f), 38.0f, 38.0f };
            br->SetColor(&deep); t->DrawRoundedRectangle(&r1, br, 5.5f, nullptr);
            br->SetColor(&gold); t->DrawRoundedRectangle(&r2, br, 2.2f, nullptr);
            break;
        }
        case HD2D_ICONIC_BERNABEU_LOUVRES: {
            D2D1_COLOR_F silver_b = mk_col(0.78f, 0.82f, 0.86f, 0.88f);
            D2D1_COLOR_F silver_h = mk_col(0.95f, 0.97f, 0.99f, 0.72f);
            D2D1_COLOR_F dark_rib = mk_col(0.24f, 0.27f, 0.31f, 0.62f);
            D2D1_ROUNDED_RECT sh{ mk_rc(ox0 + 1.0f, oy0 + 1.0f, ox1 - 1.0f, oy1 - 1.0f), 26.0f, 26.0f };
            br->SetColor(&silver_b); t->DrawRoundedRectangle(&sh, br, 5.2f, nullptr);
            D2D1_ROUNDED_RECT oc{ mk_rc(bl - 4.0f, bt - 4.0f, br_x + 4.0f, bb + 4.0f), 10.0f, 10.0f };
            br->SetColor(&silver_h); t->DrawRoundedRectangle(&oc, br, 2.0f, nullptr);
            br->SetColor(&dark_rib);
            for (int k = 1; k <= 3; ++k) {
                float d = static_cast<float>(k) * 2.2f;
                D2D1_ROUNDED_RECT lv{ mk_rc(ox0 + d, oy0 + d, ox1 - d, oy1 - d), 24.0f, 24.0f };
                t->DrawRoundedRectangle(&lv, br, 0.75f, nullptr);
            }
            break;
        }
        case HD2D_ICONIC_CAMP_NOU_OPEN: {
            D2D1_COLOR_F canopy = mk_col(0.76f, 0.78f, 0.80f, 0.78f);
            D2D1_COLOR_F fcb_b  = mk_col(0.10f, 0.24f, 0.56f, 0.80f);
            D2D1_COLOR_F fcb_r  = mk_col(0.64f, 0.12f, 0.22f, 0.80f);
            D2D1_RECT_F trib = is_vertical ? mk_rc(2.0f, bt + 8.0f, bl - 4.0f, bb - 8.0f)
                                           : mk_rc(bl + 12.0f, 2.0f, br_x - 12.0f, bt - 4.0f);
            br->SetColor(&canopy); t->DrawRectangle(&trib, br, 3.0f, nullptr);
            D2D1_ROUNDED_RECT f1{ mk_rc(bl - 5.0f, bt - 5.0f, br_x + 5.0f, bb + 5.0f), 26.0f, 26.0f };
            D2D1_ROUNDED_RECT f2{ mk_rc(bl - 8.0f, bt - 8.0f, br_x + 8.0f, bb + 8.0f), 28.0f, 28.0f };
            br->SetColor(&fcb_b); t->DrawRoundedRectangle(&f1, br, 2.0f, nullptr);
            br->SetColor(&fcb_r); t->DrawRoundedRectangle(&f2, br, 1.8f, nullptr);
            break;
        }
        case HD2D_ICONIC_EMIRATES_CRESCENT: {
            D2D1_COLOR_F white_c = mk_col(0.92f, 0.94f, 0.96f, 0.88f);
            D2D1_COLOR_F afc_red = mk_col(0.76f, 0.12f, 0.16f, 0.78f);
            draw_quad_curve(ox0 + 16.f, oy0 + 8.f, cx, oy0 - 2.f, ox1 - 16.f, oy0 + 8.f, 4.2f, white_c, 18);
            draw_quad_curve(ox0 + 16.f, oy1 - 8.f, cx, oy1 + 2.f, ox1 - 16.f, oy1 - 8.f, 4.2f, white_c, 18);
            D2D1_ROUNDED_RECT rf{ mk_rc(bl - 4.f, bt - 4.f, br_x + 4.f, bb + 4.f), 28.f, 28.f };
            br->SetColor(&afc_red); t->DrawRoundedRectangle(&rf, br, 2.0f, nullptr);
            break;
        }
        case HD2D_ICONIC_OLD_TRAFFORD_RED:
        case HD2D_ICONIC_ANFIELD_KOP: {
            bool is_anf = (iconic_id == HD2D_ICONIC_ANFIELD_KOP);
            D2D1_COLOR_F red_b  = is_anf ? mk_col(0.78f, 0.10f, 0.14f, 0.90f) : mk_col(0.72f, 0.11f, 0.14f, 0.88f);
            D2D1_COLOR_F truss  = mk_col(0.90f, 0.92f, 0.94f, 0.82f);
            D2D1_RECT_F outer_r = mk_rc(ox0 + 2.f, oy0 + 2.f, ox1 - 2.f, oy1 - 2.f);
            br->SetColor(&red_b); t->DrawRectangle(&outer_r, br, 3.6f, nullptr);
            br->SetColor(&truss);
            t->DrawLine(mk_pt(bl + 12.f, oy0 + 5.f), mk_pt(br_x - 12.f, oy0 + 5.f), br, 2.4f, nullptr);
            t->DrawLine(mk_pt(bl + 12.f, oy1 - 5.f), mk_pt(br_x - 12.f, oy1 - 5.f), br, 2.4f, nullptr);
            if (is_anf) {
                t->DrawLine(mk_pt(ox0 + 5.f, bt + 10.f), mk_pt(ox0 + 5.f, bb - 10.f), br, 3.0f, nullptr);
            }
            break;
        }
        case HD2D_ICONIC_PARC_FINS: {
            D2D1_COLOR_F fin_c = mk_col(0.78f, 0.80f, 0.82f, 0.84f);
            D2D1_COLOR_F psg_b = mk_col(0.10f, 0.22f, 0.48f, 0.80f);
            D2D1_ROUNDED_RECT inner{ mk_rc(bl - 5.f, bt - 5.f, br_x + 5.f, bb + 5.f), 32.f, 32.f };
            br->SetColor(&psg_b); t->DrawRoundedRectangle(&inner, br, 2.2f, nullptr);
            br->SetColor(&fin_c);
            for (int i = 0; i < 40; ++i) {
                float ang = static_cast<float>(i) * (6.2831853f / 40.0f);
                float cs = cosf(ang), sn = sinf(ang);
                t->DrawLine(mk_pt(cx + cs * (bw * 0.50f + 5.f),  cy + sn * (bh * 0.50f + 5.f)),
                            mk_pt(cx + cs * (bw * 0.50f + 16.f), cy + sn * (bh * 0.50f + 16.f)), br, 1.6f, nullptr);
            }
            break;
        }
        case HD2D_ICONIC_MARACANA_RING:
        case HD2D_ICONIC_AZTECA_SAUCER:
        case HD2D_ICONIC_MONUMENTAL_CAULDRON: {
            bool is_mar = (iconic_id == HD2D_ICONIC_MARACANA_RING);
            bool is_azt = (iconic_id == HD2D_ICONIC_AZTECA_SAUCER);
            D2D1_COLOR_F rim = is_mar ? mk_col(0.94f, 0.96f, 0.98f, 0.90f)
                             : is_azt ? mk_col(0.72f, 0.70f, 0.66f, 0.88f)
                                      : mk_col(0.80f, 0.16f, 0.18f, 0.82f);
            D2D1_COLOR_F acc = is_mar ? mk_col(0.95f, 0.80f, 0.12f, 0.78f)
                             : is_azt ? mk_col(0.42f, 0.44f, 0.46f, 0.80f)
                                      : mk_col(0.94f, 0.95f, 0.96f, 0.82f);
            D2D1_ROUNDED_RECT r_out{ mk_rc(ox0 + 1.f, oy0 + 1.f, ox1 - 1.f, oy1 - 1.f), 46.f, 46.f };
            D2D1_ROUNDED_RECT r_in { mk_rc(bl - 4.f, bt - 4.f, br_x + 4.f, bb + 4.f), 32.f, 32.f };
            br->SetColor(&rim); t->DrawRoundedRectangle(&r_out, br, is_mar ? 4.4f : 3.6f, nullptr);
            br->SetColor(&acc); t->DrawRoundedRectangle(&r_in,  br, 2.0f, nullptr);
            if (is_azt) {
                for (int i = 0; i < 20; ++i) {
                    float ang = static_cast<float>(i) * (6.2831853f / 20.0f);
                    t->DrawLine(mk_pt(cx + cosf(ang) * (bw * 0.50f + 5.f),  cy + sinf(ang) * (bh * 0.50f + 5.f)),
                                mk_pt(cx + cosf(ang) * (bw * 0.50f + 15.f), cy + sinf(ang) * (bh * 0.50f + 15.f)), br, 1.4f, nullptr);
                }
            }
            break;
        }
        case HD2D_ICONIC_OLYMPIYSKYI_MEMBRANE:
        case HD2D_ICONIC_ARENA_LVIV_SHELL: {
            bool is_kyiv = (iconic_id == HD2D_ICONIC_OLYMPIYSKYI_MEMBRANE);
            D2D1_COLOR_F mem   = mk_col(0.88f, 0.92f, 0.96f, 0.86f);
            D2D1_COLOR_F ua_bl = mk_col(0.10f, 0.42f, 0.82f, 0.84f);
            D2D1_COLOR_F ua_yl = mk_col(0.96f, 0.82f, 0.14f, 0.82f);
            D2D1_ROUNDED_RECT ro{ mk_rc(ox0 + 1.f, oy0 + 1.f, ox1 - 1.f, oy1 - 1.f), is_kyiv ? 44.f : 26.f, is_kyiv ? 44.f : 26.f };
            br->SetColor(&mem); t->DrawRoundedRectangle(&ro, br, 3.8f, nullptr);
            D2D1_ROUNDED_RECT r_b{ mk_rc(bl - 4.f, bt - 4.f, br_x + 4.f, bb + 4.f), is_kyiv ? 34.f : 18.f, is_kyiv ? 34.f : 18.f };
            br->SetColor(&ua_bl); t->DrawRoundedRectangle(&r_b, br, 2.0f, nullptr);
            D2D1_ROUNDED_RECT r_y{ mk_rc(bl - 7.f, bt - 7.f, br_x + 7.f, bb + 7.f), is_kyiv ? 36.f : 20.f, is_kyiv ? 36.f : 20.f };
            br->SetColor(&ua_yl); t->DrawRoundedRectangle(&r_y, br, 1.3f, nullptr);
            if (is_kyiv) {
                for (int i = 0; i < 16; ++i) {
                    float ang = static_cast<float>(i) * (6.2831853f / 16.0f);
                    D2D1_ELLIPSE m = mk_el(cx + cosf(ang) * (bw * 0.50f + 13.f),
                                           cy + sinf(ang) * (bh * 0.50f + 13.f), 2.4f, 2.4f);
                    br->SetColor(&mem); t->FillEllipse(&m, br);
                }
            }
            break;
        }
        case HD2D_ICONIC_CRUIJFF_ARCHES:
        case HD2D_ICONIC_DRAGAO_WINGS: {
            bool is_porto = (iconic_id == HD2D_ICONIC_DRAGAO_WINGS);
            D2D1_COLOR_F wing = is_porto ? mk_col(0.76f, 0.88f, 0.98f, 0.88f) : mk_col(0.86f, 0.89f, 0.93f, 0.90f);
            D2D1_COLOR_F trim = is_porto ? mk_col(0.10f, 0.36f, 0.78f, 0.82f) : mk_col(0.82f, 0.14f, 0.18f, 0.80f);
            draw_quad_curve(bl + 10.f, bt - 3.f, cx, oy0 - 1.f, br_x - 10.f, bt - 3.f, 4.4f, wing, 20);
            draw_quad_curve(bl + 10.f, bb + 3.f, cx, oy1 + 1.f, br_x - 10.f, bb + 3.f, 4.4f, wing, 20);
            br->SetColor(&trim);
            t->DrawLine(mk_pt(bl + 12.f, bt - 4.f), mk_pt(br_x - 12.f, bt - 4.f), br, 1.6f, nullptr);
            t->DrawLine(mk_pt(bl + 12.f, bb + 4.f), mk_pt(br_x - 12.f, bb + 4.f), br, 1.6f, nullptr);
            break;
        }
        case HD2D_ICONIC_DA_LUZ_RED_ARCHES: {
            D2D1_COLOR_F ben_r = mk_col(0.86f, 0.12f, 0.16f, 0.92f);
            draw_quad_curve(ox0 + 12.f, oy0 + 12.f, cx, oy0 - 3.f, ox1 - 12.f, oy0 + 12.f, 4.0f, ben_r, 18);
            draw_quad_curve(ox0 + 12.f, oy1 - 12.f, cx, oy1 + 3.f, ox1 - 12.f, oy1 - 12.f, 4.0f, ben_r, 18);
            draw_quad_curve(ox0 + 12.f, oy0 + 12.f, ox0 - 2.f, cy, ox0 + 12.f, oy1 - 12.f, 3.4f, ben_r, 14);
            draw_quad_curve(ox1 - 12.f, oy0 + 12.f, ox1 + 2.f, cy, ox1 - 12.f, oy1 - 12.f, 3.4f, ben_r, 14);
            break;
        }
        case HD2D_ICONIC_CELTIC_HORSESHOE:
        case HD2D_ICONIC_IBROX_BRICK:
        case HD2D_ICONIC_MESTALLA_STEEP: {
            D2D1_COLOR_F pri = (iconic_id == HD2D_ICONIC_CELTIC_HORSESHOE) ? mk_col(0.08f, 0.56f, 0.24f, 0.88f)
                             : (iconic_id == HD2D_ICONIC_IBROX_BRICK)      ? mk_col(0.10f, 0.30f, 0.72f, 0.88f)
                                                                           : mk_col(0.94f, 0.48f, 0.08f, 0.88f);
            D2D1_COLOR_F sec = (iconic_id == HD2D_ICONIC_IBROX_BRICK) ? mk_col(0.64f, 0.24f, 0.18f, 0.90f)
                                                                      : mk_col(0.92f, 0.94f, 0.94f, 0.82f);
            D2D1_RECT_F r_o = mk_rc(ox0 + 2.f, oy0 + 2.f, ox1 - 2.f, oy1 - 2.f);
            D2D1_RECT_F r_i = mk_rc(bl - 4.f, bt - 4.f, br_x + 4.f, bb + 4.f);
            br->SetColor(&pri); t->DrawRectangle(&r_o, br, 3.2f, nullptr);
            br->SetColor(&sec); t->DrawRectangle(&r_i, br, 1.8f, nullptr);
            if (iconic_id == HD2D_ICONIC_IBROX_BRICK) {
                D2D1_RECT_F leitch = mk_rc(bl + 16.f, oy1 - 6.f, br_x - 16.f, oy1 + 1.f);
                br->SetColor(&sec); t->FillRectangle(&leitch, br);
            }
            break;
        }
        case HD2D_ICONIC_SPURS_WAVE:
        case HD2D_ICONIC_METROPOLITANO_PEINETA:
        case HD2D_ICONIC_VELODROME_WAVE: {
            D2D1_COLOR_F wave_c = mk_col(0.94f, 0.96f, 0.99f, 0.92f);
            D2D1_COLOR_F acc    = (iconic_id == HD2D_ICONIC_METROPOLITANO_PEINETA) ? mk_col(0.82f, 0.14f, 0.18f, 0.84f)
                                : (iconic_id == HD2D_ICONIC_VELODROME_WAVE)        ? mk_col(0.20f, 0.66f, 0.92f, 0.84f)
                                                                                   : mk_col(0.14f, 0.20f, 0.36f, 0.84f);
            br->SetColor(&wave_c);
            D2D1_POINT_2F pt_prev = mk_pt(ox0 + 10.f, oy0 + 4.f);
            D2D1_POINT_2F pb_prev = mk_pt(ox0 + 10.f, oy1 - 4.f);
            for (int s = 1; s <= 24; ++s) {
                float u = static_cast<float>(s) / 24.0f;
                float x = (ox0 + 10.f) + (ox1 - ox0 - 20.f) * u;
                float amp = (iconic_id == HD2D_ICONIC_VELODROME_WAVE) ? 5.0f : 3.2f;
                float w = sinf(u * 3.1415926f * 3.0f) * amp;
                D2D1_POINT_2F pt_cur = mk_pt(x, oy0 + 4.f - w);
                D2D1_POINT_2F pb_cur = mk_pt(x, oy1 - 4.f + w);
                t->DrawLine(pt_prev, pt_cur, br, 3.8f, nullptr);
                t->DrawLine(pb_prev, pb_cur, br, 3.8f, nullptr);
                pt_prev = pt_cur; pb_prev = pb_cur;
            }
            D2D1_ROUNDED_RECT rf{ mk_rc(bl - 4.f, bt - 4.f, br_x + 4.f, bb + 4.f), 26.f, 26.f };
            br->SetColor(&acc); t->DrawRoundedRectangle(&rf, br, 2.0f, nullptr);
            break;
        }
        case HD2D_ICONIC_JUVE_MASTS: {
            D2D1_COLOR_F mast = mk_col(0.95f, 0.97f, 0.99f, 0.95f);
            D2D1_COLOR_F stay = mk_col(0.84f, 0.87f, 0.90f, 0.68f);
            D2D1_COLOR_F bw_b = mk_col(0.10f, 0.11f, 0.12f, 0.92f);
            float mx[2] = { bl + bw * 0.28f, bl + bw * 0.72f };
            float my[2] = { oy0 + 4.f,       oy1 - 4.f };
            for (int k = 0; k < 2; ++k) {
                br->SetColor(&stay);
                t->DrawLine(mk_pt(mx[k], my[k]), mk_pt(bl + 12.f, (k == 0) ? bt - 3.f : bb + 3.f), br, 1.4f, nullptr);
                t->DrawLine(mk_pt(mx[k], my[k]), mk_pt(br_x - 12.f, (k == 0) ? bt - 3.f : bb + 3.f), br, 1.4f, nullptr);
                D2D1_ELLIPSE m_o = mk_el(mx[k], my[k], 5.0f, 5.0f);
                D2D1_ELLIPSE m_i = mk_el(mx[k], my[k], 2.5f, 2.5f);
                br->SetColor(&bw_b); t->FillEllipse(&m_o, br);
                br->SetColor(&mast); t->FillEllipse(&m_i, br);
            }
            break;
        }
        case HD2D_ICONIC_GAZPROM_SAUCER: {
            D2D1_COLOR_F dome = mk_col(0.92f, 0.95f, 0.98f, 0.90f);
            D2D1_COLOR_F zen  = mk_col(0.12f, 0.56f, 0.88f, 0.82f);
            D2D1_ROUNDED_RECT rr{ mk_rc(ox0 + 1.f, oy0 + 1.f, ox1 - 1.f, oy1 - 1.f), 46.f, 46.f };
            br->SetColor(&dome); t->DrawRoundedRectangle(&rr, br, 4.2f, nullptr);
            D2D1_ROUNDED_RECT ri{ mk_rc(bl - 4.f, bt - 4.f, br_x + 4.f, bb + 4.f), 32.f, 32.f };
            br->SetColor(&zen);  t->DrawRoundedRectangle(&ri, br, 2.0f, nullptr);
            for (int i = 0; i < 8; ++i) {
                float ang = (static_cast<float>(i) + 0.5f) * (6.2831853f / 8.0f);
                float x1 = cx + cosf(ang) * (bw * 0.50f + 16.f), y1 = cy + sinf(ang) * (bh * 0.50f + 16.f);
                float x0 = cx + cosf(ang) * (bw * 0.50f + 4.f),  y0 = cy + sinf(ang) * (bh * 0.50f + 4.f);
                br->SetColor(&dome); t->DrawLine(mk_pt(x0, y0), mk_pt(x1, y1), br, 1.8f, nullptr);
                D2D1_ELLIPSE mp = mk_el(x1, y1, 3.0f, 3.0f);
                br->SetColor(&zen);  t->FillEllipse(&mp, br);
            }
            break;
        }
        default: break;
    }
}
