// =============================================================================
// sheet.h - the sprites as four pictures: every movement, every kind of man, and what 2005 looked like.
// CC0-1.0.
// =============================================================================
#pragma once

#include "scene.h"

namespace px {

// page 0: movements. page 1: figures, haircuts, beards, tones, shirts, the crowd. page 2: saves, falls, near misses, turf and light.
// page 3: acrobats, joy, hair and shirts in the wind, headbands, armbands, boots and ball of 2005 to 2014 beside those of today.
inline void draw_sprite_sheet(Gpu& gpu, Scene& s, int view_w, int view_h, int z, int page = 0) {
    std::vector<Inst> list;
    Painter           p{ list, view_w, view_h, z, 0, 0, true };
    const Ambience    day = make_ambience(Daytime::Day, 0);
    gpu.update_palette(ROW_PROPS, make_props_palette(day.grade, false, false));

    struct Style { Kit kit; Look look; int number; };
    auto kit = [](uint32_t shirt, uint32_t trim, uint32_t shorts, uint32_t socks, KitPattern pat, bool sleeves, bool keeper = false) {
        Kit k;
        k.shirt = tame(hex(shirt)); k.trim = tame(hex(trim)); k.shorts = tame(hex(shorts)); k.socks = tame(hex(socks));
        k.number = tame(hex(trim)); k.pattern = pat; k.contrast_sleeves = sleeves; k.keeper = keeper;
        return k;
    };
    Style st[] = {
        { kit(0xD8262A, 0xF8F6F0, 0x26242E, 0xD8262A, KitPattern::Stripes, false), { 1, HC_BROWN, HS_QUIFF, 0.0f, BD_STUBBLE, HC_BROWN }, 7 },
        { kit(0x2F63C9, 0xF4F1E6, 0xF4F1E6, 0x2F63C9, KitPattern::Plain, true), { 5, HC_BLACK, HS_AFRO, 0.2f, BD_NONE, HC_BLACK }, 10 },
        { kit(0x1E8A5A, 0xF4F1E6, 0xF4F1E6, 0x1E8A5A, KitPattern::Hoops, false), { 0, HC_RED, HS_MEDIUM, 0.0f, BD_NONE, HC_RED }, 9 },
        { kit(0xF0B429, 0x5A2A6E, 0x5A2A6E, 0xF0B429, KitPattern::Halves, false), { 4, HC_BLACK, HS_LONG, 0.0f, BD_NONE, HC_BLACK }, 11 },
        { kit(0xF4F1E6, 0xC8323A, 0x2B3E63, 0xF4F1E6, KitPattern::Sash, false), { 7, HC_BLACK, HS_BAND, 0.0f, BD_NONE, HC_BLACK }, 4 },
        { kit(0xF4C321, 0x26242E, 0x26242E, 0xF4C321, KitPattern::Plain, false, true), { 1, HC_BLOND, HS_SHORT, 0.0f, BD_NONE, HC_BLOND }, 1 },
        { kit(0x9AA7B4, 0x26242E, 0x26242E, 0x9AA7B4, KitPattern::Plain, false), { 2, HC_LIGHT, HS_BALD, 0.0f, BD_FULL, HC_LIGHT }, 5 },
        { kit(0x9AA7B4, 0x26242E, 0x26242E, 0x9AA7B4, KitPattern::Plain, false), { 1, HC_BROWN, HS_BUZZ, 0.0f, BD_NONE, HC_BROWN }, 5 },
        { kit(0x3A3842, 0xC8D24A, 0x26242E, 0x26242E, KitPattern::Plain, true), { 1, HC_BROWN, HS_SHORT, 0.0f, BD_NONE, HC_BROWN }, 0 }, // the officials
        { kit(0xD8262A, 0xF8F6F0, 0x26242E, 0xD8262A, KitPattern::Stripes, false), { 6, HC_BLACK, HS_CURLY, 0.0f, BD_GOATEE, HC_BLACK }, 9 }, // a team mate of the first
    };
    constexpr int n_styles = static_cast<int>(sizeof(st) / sizeof(st[0]));
    for (int i = 0; i < n_styles; ++i) {
        st[i].kit.number = i == 0 ? tame(hex(0x26242E)) : st[i].kit.number;
        gpu.update_palette(ROW_SHEET + i, make_player_palette(st[i].kit, st[i].look, day.grade));
    }

    const uint32_t ink = rgba8(hex(0xF4ECD9)), dim = rgba8(hex(0xC9D2A8));
    p.fill(0, 0, view_w, view_h, rgba8(hex(0x6B8F4B)));
    const int aw = view_w / z, ah = view_h / z;
    for (int y = 0; y < ah; y += 16) for (int x = 0; x < aw; x += 16) if (((x + y) / 16) & 1) p.fill(x * z, y * z, 16 * z, 16 * z, rgba8(hex(0x719650)));
    p.fill(0, 0, view_w, 13 * z, rgba8(hex(0x2A2430)));
    s.hud.text(p, page == 3 ? "FM2006 PIXEL 2.5D  -  ACROBATS, JOY AND THE YEARS UP TO 2014" : page == 2 ? "FM2006 PIXEL 2.5D  -  SAVES, FALLS AND NEAR MISSES" : (page ? "FM2006 PIXEL 2.5D  -  WHO IS WHO" : "FM2006 PIXEL 2.5D  -  ORIGINAL SPRITES"), 6 * z, 3 * z, z, ink);
    int poses = 0;
    for (int n : kFrameCount) poses += n;
    char legend[80];
    if (page == 1) std::snprintf(legend, sizeof(legend), "%d FIGURES  %d HAIRCUTS  %d BEARDS", kBuilds, static_cast<int>(HS_COUNT), static_cast<int>(BD_COUNT) - 1);
    else std::snprintf(legend, sizeof(legend), "%d MOVEMENTS  %d POSES  8 VIEWS", static_cast<int>(A_COUNT), poses);
    s.hud.text(p, legend, view_w - (text_width(legend) + 6) * z, 3 * z, z, dim);

    auto body = [&](const Look& look, uint16_t row, int anim, int frame, int dir, int x, int y, int number = 0, float lift = 0.0f) {
        const SpriteFrame& f   = s.people.get(anim, frame, dir, look.build);
        const int          up  = iround(lift);
        const bool         lying = is_lying(anim, frame);
        const AtlasRect&   sh  = lying ? s.props.shadow_long : s.props.shadow_man;
        const int          sx  = lying ? f.ox + f.img.w / 2 : 0;
        p.at(sh, (x + sx - sh.w / 2) * z, (y - sh.h / 2) * z, z, ROW_PROPS, 0x57FFFFFFu);
        p.at({ f.atlas_x, f.atlas_y, f.img.w, f.img.h }, (x + f.ox) * z, (y + f.oy - up) * z, z, row, 0xFFFFFFFFu);
        if (number && f.back_visible) {
            const int bx = iround(f.back.x), by = iround(f.back.y) - 2;
            if (number < 10) p.at(s.props.digits[number], (x + bx - 1) * z, (y + by) * z, z, row, 0xFFFFFFFFu);
            else { p.at(s.props.digits[number / 10], (x + bx - 3) * z, (y + by) * z, z, row, 0xFFFFFFFFu); p.at(s.props.digits[number % 10], (x + bx + 1) * z, (y + by) * z, z, row, 0xFFFFFFFFu); }
        }
        p.at(s.people.head(look, dir, hair_flies(anim, frame)), (x + f.head_x) * z, (y + f.head_y - up) * z, z, row, 0xFFFFFFFFu);
    };
    auto man = [&](int style, int anim, int frame, int dir, int x, int y, bool number = false, float lift = 0.0f) {
        body(st[style].look, static_cast<uint16_t>(ROW_SHEET + style), anim, frame, dir, x, y, number ? st[style].number : 0, lift);
    };
    auto ball = [&](int x, int y, int phase, int height = 0) {
        const AtlasRect& sh = s.props.shadow_ball[clampv(height / 12, 0, 3)];
        p.at(sh, (x - sh.w / 2) * z, (y - sh.h / 2) * z, z, ROW_PROPS, 0x5CFFFFFFu);
        p.at(s.props.ball[0][0][phase % kBallPhases], (x - 3) * z, (y - 5 - height) * z, z, ROW_PROPS, 0xFFFFFFFFu);
    };
    auto label = [&](const char* t, int x, int y) { s.hud.text(p, t, x * z, y * z, z, ink); };
    auto under = [&](const char* t, int x, int y) { s.hud.text(p, t, (x - text_width(t) / 2) * z, y * z, z, dim); };
    auto in_hand = [&](const AtlasRect& r, int anim, int frame, int dir, int x, int y, int ox, int oy) {
        const SpriteFrame& f = s.people.get(anim, frame, dir);
        p.at(r, (x + iround(f.hand_r.x) + ox) * z, (y + iround(f.hand_r.y) + oy) * z, z, ROW_PROPS, 0xFFFFFFFFu);
    };

    if (page == 0) {
        constexpr int row = 43;
        int y = 53, x; // feet of the first row; labels sit above the heads
        label("RUN", 6, y - 38);        for (int i = 0; i < 8; ++i) man(0, A_RUN, i, 0, 16 + i * 23, y);
        label("SPRINT", 206, y - 38);   for (int i = 0; i < 8; ++i) man(1, A_SPRINT, i, 0, 220 + i * 26, y);
        label("DRIBBLE", 430, y - 38);  for (int i = 0; i < 8; ++i) {
            const float u = static_cast<float>(i) / 8.0f + 0.5f - std::floor(static_cast<float>(i) / 8.0f + 0.5f);
            man(3, A_DRIBBLE, i, 0, 438 + i * 25, y);
            ball(438 + i * 25 + 7 + iround(3.4f * 4.0f * u * (1.0f - u)), y, i * 2);
        }
        y += row;
        label("WALK", 6, y - 38);       for (int i = 0; i < 8; ++i) man(4, A_WALK, i, 0, 16 + i * 21, y);
        label("BREATH", 188, y - 38);   for (int i = 0; i < 3; ++i) man(6, A_IDLE, i * 2, 1, 198 + i * 21, y);
        label("OUT OF BREATH", 262, y - 38); for (int i = 0; i < 2; ++i) { man(6, A_TIRED, i * 2, 2, 272 + i * 25, y); man(3, A_BENT, i * 2, i ? 0 : 2, 326 + i * 24, y); }
        label("EIGHT VIEWS", 380, y - 38); for (int d = 0; d < 8; ++d) man(0, A_RUN, 1, d, 392 + d * 26, y, true);
        y += row;
        label("PASS", 6, y - 38);       for (int i = 0; i < 6; ++i) { man(2, A_PASS, i, 0, 18 + i * 26, y); if (i < 4) ball(18 + i * 26 + 9, y, 1); }
        label("HARD SHOT", 176, y - 38); for (int i = 0; i < 7; ++i) { man(0, A_KICK, i, 0, 190 + i * 30, y); if (i < 4) ball(190 + i * 30 + 10, y, 3); }
        label("VOLLEY", 412, y - 38);   for (int i = 0; i < 6; ++i) { static constexpr int up[5] = { 25, 19, 13, 7, 13 }; man(4, A_VOLLEY, i, 0, 424 + i * 32, y); if (i < 5) ball(424 + i * 32 + (i == 4 ? 20 : 11), y, 4 + i, up[i]); }
        y += row;
        label("HEADER", 6, y - 38);     for (int i = 0; i < 6; ++i) { static constexpr int up[6] = { 0, 3, 7, 8, 5, 0 }; man(1, A_HEADER, i, 0, 20 + i * 28, y, false, static_cast<float>(up[i])); if (i == 3) ball(20 + i * 28 + 11, y, 7, 31); }
        label("DUEL", 186, y - 38);     man(1, A_HEADER, 3, 0, 218, y, false, 8.0f); man(9, A_HEADER, 2, 4, 236, y, false, 5.0f); ball(228, y, 5, 37);
        label("SLIDING TACKLE", 262, y - 38); for (int i = 0; i < 5; ++i) man(0, A_SLIDE, i, 0, 272 + i * 34, y);
        label("THROW IN", 442, y - 38); for (int i = 0; i < 5; ++i) { man(2, A_THROW, i, 1, 456 + i * 27, y); if (i < 2) { const SpriteFrame& f = s.people.get(A_THROW, i, 1); ball(456 + i * 27 + iround(f.hands.x), y, i, -iround(f.hands.y) - 2); } }
        label("JOY", 584, y - 38);      man(0, A_CELEB_JUMP, 2, 2, 620, y);
        y += row;
        label("KEEPER", 6, y - 38);     man(5, A_GK_READY, 0, 0, 20, y); man(5, A_GK_READY, 1, 2, 46, y);
        label("DIVE LEFT", 76, y - 38); for (int i = 0; i < 6; ++i) man(5, A_GK_DIVE_L, i, 0, 86 + i * 36, y - 2);
        label("DIVE RIGHT", 304, y - 38); for (int i = 0; i < 6; ++i) man(5, A_GK_DIVE_R, i, 2, 322 + i * 38, y - 2);
        label("LEAP", 556, y - 38);     for (int i = 0; i < 2; ++i) man(5, A_GK_LEAP, i * 2, 2, 570 + i * 38, y, false, i ? 8.0f : 0.0f);
        y += row;
        label("PUNCH", 6, y - 38);      for (int i = 0; i < 4; ++i) { static constexpr int up[4] = { 0, 4, 6, 2 }; man(5, A_GK_PUNCH, i, 0, 20 + i * 30, y, false, static_cast<float>(up[i])); if (i == 2) ball(20 + i * 30 + 13, y, 3, 33); }
        label("CATCH", 136, y - 38);    for (int i = 0; i < 4; ++i) { man(5, A_GK_CATCH, i, 2, 148 + i * 24, y); if (i > 1) { const SpriteFrame& f = s.people.get(A_GK_CATCH, i, 2); ball(148 + i * 24 + iround(f.hands.x), y, 2, -iround(f.hands.y) - 3); } }
        label("BALL IN HIS ARMS", 242, y - 38); for (int i = 0; i < 6; ++i) { const SpriteFrame& f = s.people.get(A_GK_CARRY, i, 0); man(5, A_GK_CARRY, i, 0, 254 + i * 24, y); ball(254 + i * 24 + iround(f.hands.x) + 1, y, 2, -iround(f.hands.y) - 3); }
        label("OUT OF THE HANDS", 396, y - 38); for (int i = 0; i < 6; ++i) { static constexpr int up[4] = { 11, 9, 6, 4 }; man(5, A_GK_PUNT, i, 0, 408 + i * 28, y); if (i < 4) ball(408 + i * 28 + 9, y, i, up[i]); }
        label("ROLL", 580, y - 38);     man(5, A_GK_THROW, 1, 0, 588, y); man(5, A_GK_THROW, 2, 0, 614, y); ball(626, y, 1, 3);
        y += row;
        label("KNEE SLIDE", 6, y - 38); for (int i = 0; i < 4; ++i) man(0, A_KNEES, i, i < 2 ? 0 : 2, 20 + i * 32, y);
        label("AEROPLANE", 142, y - 38); for (int i = 0; i < 5; ++i) man(3, A_PLANE, i, i < 3 ? 2 : 1, 158 + i * 34, y);
        label("FISTS UP", 326, y - 38); for (int i = 0; i < 4; ++i) man(4, A_FISTS, i, 2, 338 + i * 25, y);
        label("RUN TO HIM", 434, y - 38); for (int i = 0; i < 4; ++i) man(9, A_CELEB_RUN, i * 2, i < 2 ? 2 : 0, 450 + i * 30, y);
        label("HUG", 566, y - 38);      man(9, A_HUG, 1, 4, 600, y - 1); man(0, A_HUG, 0, 0, 586, y);
        y += row;
        label("GOAL AGAINST", 6, y - 38); for (int i = 0; i < 5; ++i) man(1, A_DOWN, i, 2, 18 + i * 27, y);
        label("CARDS", 154, y - 38);    for (int i = 0; i < 3; ++i) { man(8, A_SIGNAL, i, 2, 166 + i * 28, y); if (i) in_hand(s.props.card[i - 1], A_SIGNAL, i, 2, 166 + i * 28, y, -3, -8); }
        label("POINTING", 250, y - 38); for (int i = 0; i < 2; ++i) man(8, A_POINT, i, i ? 0 : 1, 264 + i * 30, y);
        label("LINESMAN", 322, y - 38);
        for (int i = 0; i < 3; ++i) { // along the line, whose throw-in it is, offside
            static constexpr int kAnim[3] = { A_RUN, A_POINT, A_SIGNAL }, kFrame[3] = { 1, 1, 2 }, kDir[3] = { 0, 0, 2 }, kPenny[3] = { 0, 2, 1 }, kAt[3] = { 336, 368, 416 };
            man(8, kAnim[i], kFrame[i], kDir[i], kAt[i], y);
            in_hand(s.props.penny[kPenny[i]][0], kAnim[i], kFrame[i], kDir[i], kAt[i], y, -kPennyX, -kPennyY);
        }
        label("CORNER FLAG", 446, y - 38); for (int i = 0; i < 4; ++i) p.at(s.props.flag[1][i * 2], (450 + i * 17) * z, (y - 23) * z, z, ROW_PROPS, 0xFFFFFFFFu);
        x = 536;
        label("BALL", x, y - 38);       for (int i = 0; i < kBallPhases / 2; ++i) p.at(s.props.ball[0][0][i], (x + i * 13) * z, (y - 12) * z, z, ROW_PROPS, 0xFFFFFFFFu);
        gpu.draw({ 0, 0, z, 0, 0 }, list);
        return;
    }

    if (page == 2) {
        int y = 62;
        label("ALONG THE GRASS", 6, y - 47); for (int i = 0; i < 5; ++i) man(5, A_GK_LOW_R, i, 4, 22 + i * 40, y); ball(150, y - 3, 1);
        label("A DIVE BETWEEN", 216, y - 47); for (int i = 0; i < 5; ++i) man(5, A_GK_DIVE_R, i, 4, 232 + i * 38, y);
        label("COMES FOR A CROSS AND HOLDS IT", 420, y - 47);
        for (int i = 0; i < 5; ++i) { static constexpr float up[5] = { 0, 3, 8, 3, 0 }; const SpriteFrame& f = s.people.get(A_GK_CLAIM, i, 2); man(5, A_GK_CLAIM, i, 2, 434 + i * 38, y, false, up[i]); if (i > 1) ball(434 + i * 38 + iround(f.hands.x), y, 3, iround(up[i] - f.hands.y) - 3); }
        y += 62;
        label("INTO THE TOP CORNER, DOWN ON THE SHOULDER AND OVER", 6, y - 57);
        for (int i = 0; i < 8; ++i) { static constexpr float up[8] = { 0, 5, 13, 14, 4, 0, 0, 0 }; man(5, A_GK_HIGH_R, i, 4, 24 + i * 44, y, false, up[i]); } ball(98, y, 7, 38);
        label("PUNCHES THE OTHER ONE AWAY", 420, y - 57); for (int i = 0; i < 4; ++i) { static constexpr float up[4] = { 0, 4, 6, 2 }; man(5, A_GK_PUNCH, i, 0, 434 + i * 38, y, false, up[i]); } ball(434 + 2 * 38 + 13, y, 3, 33);
        y += 48;
        label("DIGS HIS HEELS IN", 6, y - 41); for (int i = 0; i < 3; ++i) man(1, A_BRAKE, i, 0, 20 + i * 32, y);
        label("ROUND A CORNER", 122, y - 41); for (int i = 0; i < 2; ++i) { man(3, A_LEAN_L, i, 0, 134 + i * 28, y); man(3, A_LEAN_R, i, 0, 192 + i * 28, y); }
        label("SO CLOSE", 256, y - 41); for (int i = 0; i < 3; ++i) man(0, A_HEADHOLD, i, 2, 268 + i * 28, y); man(9, A_HEADHOLD, 1, 1, 354, y); man(9, A_HEADHOLD, 2, 3, 384, y);
        label("BROUGHT DOWN AND UP AGAIN", 420, y - 41); for (int i = 0; i < 7; ++i) { static constexpr int at[7] = { 0, 26, 62, 98, 134, 164, 190 }; man(2, A_FALL, i, 0, 430 + at[i], y); }
        y += 48;
        // What is only there for a moment, twice as large.
        label("SPARKS AND CAMERAS", 6, y - 34); for (int i = 0; i < 3; ++i) p.at(s.props.spark[i], (8 + i * 24) * z, (y - 22) * z, z * 2, ROW_PROPS, 0xFFFFFFFFu);
        label("BEHIND A HARD SHOT", 122, y - 34); for (int i = 3; i >= 0; --i) { static constexpr uint32_t a[4] = { 0x75FFFFFFu, 0x52FFFFFFu, 0x33FFFFFFu, 0x1CFFFFFFu }; p.at(s.props.ghost[i], (124 + (3 - i) * 14) * z, (y - 16 - i) * z, z * 2, ROW_PROPS, a[i]); } p.at(s.props.ball[0][0][2], (182) * z, (y - 20) * z, z * 2, ROW_PROPS, 0xFFFFFFFFu);
        label("GRASS   WATER   SNOW   DUST", 256, y - 34);
        for (int k = 0; k < 3; ++k) for (int i = 0; i < 3; ++i) p.at(s.props.bit[k][i], (258 + k * 42 + i * 9) * z, (y - 14 - (i & 1) * 7) * z, z * 2, ROW_PROPS, 0xFFFFFFFFu);
        for (int i = 0; i < 3; ++i) p.at(s.props.dust[i], (382 + i * 22) * z, (y - 20) * z, z * 2, ROW_PROPS, 0xE0FFFFFFu);
        // The lettering of the banners, accents and all.
        y += 14;
        label("LETTERS FOR THE BANNERS", 6, y - 4);
        static constexpr const wchar_t* kWords[] = { L"EST. 1912", L"DIE LÖWEN", L"ŁÓDŹ", L"ŽĎÁR", L"SØNDER", L"ÇİĞDEM", L"NIÑOS", L"ÂGE D'OR", L"ĀBOLI", L"ŐRSÉG", L"ÅLESUND", L"ŞTEFĂNEŞTI", L"ĄĘ", L"ЛЬВІВ" };
        int x = 6, line = y + 8;
        for (int i = 0; i < static_cast<int>(sizeof(kWords) / sizeof(kWords[0])); ++i) {
            const Line t = cloth_text(reinterpret_cast<const uint16_t*>(kWords[i]));
            const int  w = cloth_width(t.c_str()) + 11;
            if (x + w > 634) { x = 6; line += 15; }
            const uint32_t a = rgba8(i & 1 ? hex(0x3A62A8) : hex(0xB8383C)), b = rgba8(hex(0xF4ECD9));
            p.fill(x * z, line * z, w * z, 9 * z, a); p.fill(x * z, line * z, 2 * z, 9 * z, b); p.fill((x + w - 2) * z, line * z, 2 * z, 9 * z, b);
            draw_cloth(t.c_str(), x + 6, line + 1, [&](int px_, int py_) { p.fill(px_ * z, py_ * z, z, z, b); });
            x += w + 7;
        }
        // The net after a shot and the post after a hit. Every one of these pictures is made at its own moment; here they
        // lie side by side where a match keeps the lines on the grass.
        y = line + 20;
        label("THE NET, A TENTH OF A SECOND AFTER THE OTHER", 6, y); label("AGAINST THE POST", 411, y);
        constexpr int kTop = 44, kStep = 45;
        Image8 all(kStep * 13, GoalNet::kH - kTop);
        auto goal_at = [&](const GoalNet& n, int at) {
            Image8 back, front; n.draw(false, back, front);
            for (const Image8* img : { &back, &front }) for (int j = kTop; j < GoalNet::kH; ++j) for (int i = 0; i < kStep - 2; ++i) if (const uint8_t v = img->get(i, j)) all.set(at * kStep + i, j - kTop, v);
        };
        for (int i = 0; i < 9; ++i) { GoalNet n; n.strike(0.4f, 1.2f, 26.0f); n.advance(0.02f + 0.10f * static_cast<float>(i)); goal_at(n, i); }
        for (int i = 0; i < 4; ++i) { GoalNet n; n.knock(GoalNet::kHalf, 1.1f, 26.0f); n.advance(i < 3 ? 0.005f + GoalNet::kJolt * static_cast<float>(i) : 2.5f); goal_at(n, 9 + i); }
        const AtlasRect& place = s.chalk_layer().place;
        gpu.update_atlas(place.x, place.y, all);
        p.at({ place.x, place.y, kStep * 13, GoalNet::kH - kTop }, 6 * z, (y + 9) * z, z, ROW_PROPS, 0xFFFFFFFFu);
        for (int i = 0; i < 2; ++i) p.at(s.props.spark[1 - i], (6 + (9 + i) * kStep + GoalNet::kAx - 4) * z, (y + 9 + GoalNet::kAy - kTop + iround(GoalNet::kHalf * kPxY - 1.1f * kPxZ) - 4) * z, z, ROW_PROPS, 0xFFFFFFFFu);
        gpu.draw({ 0, 0, z, 0, 0 }, list);
        return;
    }

    int row_at = ROW_MEN; // nobody plays while the sheet is drawn: the rows of the men are free
    auto paint = [&](const Kit& k, const Look& l) { gpu.update_palette(row_at, make_player_palette(k, l, day.grade)); return static_cast<uint16_t>(row_at++); };
    if (page == 3) {
        const Look flowing{ 1, HC_BROWN, HS_LONG, 0.0f, BD_NONE, HC_BROWN };
        Kit k = st[0].kit;
        k.captain = true; k.armband = armband_on(k);
        const uint16_t star = paint(k, flowing);
        auto strip = [&](const char* name, int id, int dir, int x, int y, int step, uint16_t row, const Look& l) {
            label(name, x - 8, y - 43);
            for (int f = 0; f < kFrameCount[id]; ++f) body(l, row, id, f, dir, x + f * step, y, 0);
        };
        int y = 58;
        strip("DIVING HEADER", A_DIVE_HEAD, 0, 16, y, 38, star, flowing); strip("OVERHEAD KICK", A_BICYCLE, 0, 340, y, 37, star, flowing);
        ball(16 + 2 * 38 + 19, y - 3, 2, 15); ball(340 + 3 * 37 - 1, y - 3, 1, 27);
        y += 52;
        strip("ARMS WIDE", A_WIDE, 2, 16, y, 34, star, flowing); strip("FIST PUMP", A_PUMP, 1, 156, y, 26, star, flowing);
        strip("STAR", A_GK_STAR, 2, 276, y, 36, ROW_SHEET + 5, st[5].look); strip("SCOOP", A_GK_SCOOP, 0, 424, y, 28, ROW_SHEET + 5, st[5].look);
        for (int f = 1; f < 5; ++f) { const SpriteFrame& q = s.people.get(A_GK_SCOOP, f, 0); ball(424 + f * 28 + iround(q.hands.x) + 1, y, f, std::max(0, -iround(q.hands.y) - 3)); }
        label("CATCH", 568, y - 43); for (int f = 0; f < 3; ++f) man(5, A_GK_CATCH, f, 0, 574 + f * 25, y);
        y += 52;
        label("HAIR AND SHIRT IN FULL SPRINT", 8, y - 43);
        for (int f = 0; f < 8; ++f) body(flowing, star, A_SPRINT, f, 0, 18 + f * 27, y, 0);
        label("TOGETHER", 232, y - 43); // a ring of six, those behind first
        const uint16_t mates[3] = { static_cast<uint16_t>(ROW_SHEET), star, static_cast<uint16_t>(ROW_SHEET + 9) };
        for (int f = 0; f < 3; ++f) {
            struct At { int x, y, who, dir; } ring[6];
            for (int i = 0; i < 6; ++i) { const float a = kTau * (static_cast<float>(i) + 0.5f) / 6.0f; ring[i] = { 288 + f * 56 + iround(13.0f * std::cos(a)), y - 9 + iround(10.4f * std::sin(a)), i, (static_cast<int>(std::floor((a + kPi) / (kPi / 4.0f) + 0.5f))) & 7 }; }
            std::sort(ring, ring + 6, [](const At& a, const At& b) { return a.y != b.y ? a.y < b.y : a.x < b.x; });
            for (const At& a : ring) { const Look& l = a.who % 3 == 0 ? st[0].look : (a.who % 3 == 1 ? flowing : st[9].look); body(l, mates[a.who % 3], A_HUDDLE, f, a.dir, a.x, a.y, 0); }
        }
        label("ARMBANDS", 440, y - 43);
        for (int i = 0; i < 6; ++i) { Kit q = st[i].kit; q.captain = true; q.armband = armband_on(q); const uint16_t row = paint(q, st[i].look); body(st[i].look, row, A_IDLE, 0, 2, 450 + i * 32, y, 0); }
        y += 24;
        // What the years up to 2014 have of their own: cuts, headbands, boots and the ball.
        label("STIFF WITH GEL, CURLS TO THE SHOULDERS, PARTED IN THE MIDDLE", 8, y); label("THE SAME WITH A HEADBAND", 388, y);
        static constexpr uint8_t kThen[3] = { HS_SPIKY, HS_LONGCURL, HS_CURTAIN }, kColour[3] = { HC_BLACK, HC_BROWN, HC_BLOND }, kTone[3] = { 2, 1, 1 };
        for (int band = 0; band < 2; ++band) for (int i = 0; i < 3; ++i) {
            Look l{ kTone[i], kColour[i], kThen[i], 0.0f, BD_NONE, kColour[i] };
            l.band = band != 0;
            const uint16_t row = paint(st[0].kit, l);
            for (int v = 0; v < (band ? 3 : 5); ++v) { static constexpr int kView[5] = { 2, 1, 0, 7, 6 }; p.at(s.people.head(l, kView[v]), (8 + band * 380 + i * (band ? 82 : 122) + v * (band ? 25 : 23)) * z, (y + 8) * z, z, row, 0xFFFFFFFFu); }
        }
        y += 74;
        label("BOOTS OF 2005 TO 2014", 8, y - 43); label("OF TODAY", 380, y - 43);
        const Season was = s.season;
        for (int e = 0; e < 2; ++e) {
            s.season = { e ? 2024 : 2006, Season::Asked };
            std::vector<uint32_t> shown;
            for (uint32_t u = 1; u < 400 && static_cast<int>(shown.size()) < (e ? 4 : 6); ++u) { // one pair of every kind
                Man m; m.uid = u; m.role = FM3D_ROLE_ACTIVE; m.kit_shirt = 0xD8262AFFu; m.kit_trim = m.kit_number = 0xF8F6F0FFu; m.kit_shorts = 0xF8F6F0FFu; m.kit_socks = 0xF8F6F0FFu;
                const Kit q = s.dress(m);
                const uint32_t key = rgba8(q.boots) ^ rgba8(q.boot_trim) * 31u;
                if (std::find(shown.begin(), shown.end(), key) != shown.end()) continue;
                const int x = (e ? 390 : 18) + static_cast<int>(shown.size()) * 58;
                shown.push_back(key);
                const uint16_t row = paint(q, st[0].look);
                body(st[0].look, row, A_IDLE, 0, 2, x, y, 0); body(st[0].look, row, A_KICK, 4, 0, x + 23, y, 0);
            }
        }
        s.season = was;
        y += 22;
        label("THE BALL OF THOSE YEARS", 8, y - 4); label("AND OF TODAY", 388, y - 4);
        for (int e = 0; e < 2; ++e) for (int i = 0; i < kBallPhases; ++i) p.at(s.props.ball[e == 0][0][i], (8 + e * 380 + i * (e ? 20 : 30)) * z, (y + 6) * z, z * 2, ROW_PROPS, 0xFFFFFFFFu);
        y += 66;
        // Since version 2.3: three men of a wall, somebody who has done nothing at all, a substitute in his bib, and the ball on its way up.
        label("THE WALL", 8, y - 41);
        for (int f = 0; f < 3; ++f) for (int i = 0; i < 3; ++i) body(st[i * 4].look, static_cast<uint16_t>(ROW_SHEET), A_WALL, f, 1, 18 + f * 60 + i * 13, y - 4 + i * 3, 0, f == 2 ? 8 : 0);
        strip("WHO, ME?", A_PLEAD, 2, 214, y, 34, ROW_SHEET + 9, st[9].look);
        Kit bib = st[1].kit; bib.pattern = KitPattern::Plain; bib.trim = bib.shirt; bib.shirt = WarmUp::bib(st[0].kit.shirt, st[1].kit.shirt); bib.contrast_sleeves = true;
        const uint16_t spare = paint(bib, st[8].look);
        strip("WARMING UP", A_STRETCH, 1, 302, y, 34, spare, st[8].look);
        label("HIGHER AND HIGHER", 420, y - 41);
        for (int i = 0; i < 4; ++i) {
            const AtlasRect &b = i > 1 ? s.props.ball_up[0][i - 2][0][3] : s.props.ball[0][0][3], &q = s.props.shadow_ball[i];
            const int x = 432 + i * 34, up = i * 9 - (i ? 2 : 0);
            p.at(q, (x - q.w / 2) * z, (y + 2 - q.h / 2) * z, z, ROW_PROPS, 0x90FFFFFFu);
            p.at(b, (x - b.w / 2) * z, (y + 2 - 5 - up) * z, z, ROW_PROPS, 0xFFFFFFFFu);
        }
        gpu.draw({ 0, 0, z, 0, 0 }, list);
        return;
    }
    int y = 58;
    label("HEIGHT AND WEIGHT", 6, y - 42);
    static constexpr int kSize[12][2] = { { 165, 54 }, { 169, 65 }, { 172, 78 }, { 175, 62 }, { 176, 72 }, { 181, 68 }, { 183, 78 }, { 182, 90 }, { 187, 73 }, { 189, 92 }, { 194, 86 }, { 201, 94 } };
    for (int i = 0; i < 12; ++i) {
        const Look l{ 1, HC_BROWN, HS_SHORT, 0.0f, BD_NONE, HC_BROWN, build_of(kSize[i][0], kSize[i][1], 1u, false) };
        char t[16];
        std::snprintf(t, sizeof(t), "%d/%d", kSize[i][0], kSize[i][1]);
        body(l, paint(st[i % 2 ? 1 : 0].kit, l), A_IDLE, 0, 2, 30 + i * 52, y, 0);
        under(t, 30 + i * 52, y + 5);
    }
    y += 30;
    label("HAIRCUTS", 6, y - 6);
    static constexpr const char* kCut[HS_COUNT] = { "BALD", "SHORT", "MEDIUM", "LONG", "AFRO", "BAND", "BUZZ", "RECEDE", "QUIFF", "CURLY", "BUN", "DREADS", "MOHAWK", "SPIKY", "CURLS", "PARTED" };
    static constexpr uint8_t kCutSkin[HS_COUNT] = { 2, 1, 1, 0, 6, 4, 5, 1, 1, 2, 3, 7, 1, 2, 1, 1 }, kCutHair[HS_COUNT] = { HC_BROWN, HC_LIGHT, HC_DARK, HC_BLOND, HC_BLACK, HC_BLACK, HC_BLACK, HC_GREY, HC_BROWN, HC_DARK, HC_BLACK, HC_BLACK, HC_RED, HC_BLACK, HC_BROWN, HC_LIGHT };
    const int wide = 39;
    for (int h = 0; h < HS_COUNT; ++h) {
        const Look l{ kCutSkin[h], kCutHair[h], static_cast<uint8_t>(h), 0.0f, BD_NONE, kCutHair[h] };
        const uint16_t row = paint(st[0].kit, l);
        for (int v = 0; v < 3; ++v) { static constexpr int kView[3] = { 2, 0, 6 }; p.at(s.people.heads[h][0][0][0][kView[v]], (4 + h * wide + v * 12) * z, (y + 3 + (v == 1 ? 14 : 0)) * z, z, row, 0xFFFFFFFFu); }
        under(kCut[h], 4 + h * wide + 20, y + 35);
    }
    y += 47;
    label("BEARDS", 6, y - 4); // twice as large
    static constexpr const char* kBeard[BD_COUNT] = { "NONE", "STUBBLE", "MOUSTACHE", "GOATEE", "FULL", "LONG" };
    for (int b = 0; b < BD_COUNT; ++b) {
        for (int k = 0; k < 2; ++k) { // the same on fair and on dark skin
            const Look l{ static_cast<uint8_t>(k ? 6 : 1), static_cast<uint8_t>(k ? HC_BLACK : HC_BROWN), static_cast<uint8_t>(k ? HS_BUZZ : HS_QUIFF), 0.0f, static_cast<uint8_t>(b), static_cast<uint8_t>(k ? HC_BLACK : HC_BROWN) };
            const uint16_t row = paint(st[0].kit, l);
            for (int v = 0; v < 2; ++v) p.at(s.people.head(l, v ? 1 : 2), (4 + b * 106 + k * 48 + v * 13) * z, (y + 4 + v * 30) * z, z * 2, row, 0xFFFFFFFFu);
        }
        under(kBeard[b], 4 + b * 106 + 42, y + 68);
    }
    y += 88;
    label("SKIN", 6, y - 4);
    for (int i = 0; i < kSkinTones; ++i) { const Look l{ static_cast<uint8_t>(i), static_cast<uint8_t>(i < 2 ? HC_LIGHT : (i < 4 ? HC_DARK : HC_BLACK)), HS_BUZZ, 0.0f, BD_NONE, HC_BLACK }; p.at(s.people.head(l, 2), (8 + i * 21) * z, (y + 6) * z, z, paint(st[0].kit, l), 0xFFFFFFFFu); }
    label("HAIR", 196, y - 4);
    for (int i = 0; i < HC_COUNT; ++i) { static constexpr uint8_t kOrder[HC_COUNT] = { HC_BLACK, HC_DARK, HC_BROWN, HC_LIGHT, HC_BLOND, HC_RED, HC_PLATINUM, HC_GREY, HC_WHITE }; const Look l{ 1, kOrder[i], HS_MEDIUM, 0.0f, BD_NONE, kOrder[i] }; p.at(s.people.head(l, 2), (198 + i * 21) * z, (y + 6) * z, z, paint(st[0].kit, l), 0xFFFFFFFFu); }
    label("STRIPES  SLEEVES  HOOPS  HALVES  SASH", 404, y - 4);
    for (int i = 0; i < 5; ++i) { man(i, A_IDLE, 0, 2, 416 + i * 46, y + 41); man(i, A_IDLE, 0, 6, 437 + i * 46, y + 41, true); }
    y += 88;

    label("SUPPORTERS", 6, y - 38);
    for (int i = 0; i < kFanPalettes; ++i) gpu.update_palette(ROW_FANS + i, make_fan_palette(i, st[0].kit, st[1].kit, day.grade));
    gpu.update_palette(ROW_CLOTH, make_cloth_palette(st[0].kit, day.grade)); gpu.update_palette(ROW_CLOTH + 1, make_cloth_palette(st[1].kit, day.grade));
    gpu.update_palette(ROW_STEWARD, make_steward_palette(0, day.grade));
    for (int i = 0; i < 18; ++i) { // home, away, in everyday clothes; calm, clapping, arms up; from the front and from behind
        const int who = i % 3 == 0 ? i : (i % 3 == 1 ? 24 + i % 16 : 40 + i);
        p.at(s.fans.fan[i < 12 ? 0 : 1][(i / 2) % 3][(i * 7 / 3) % 3], (8 + i * 14) * z, (y - 15) * z, z, static_cast<uint16_t>(ROW_FANS + who), 0xFFFFFFFFu);
    }
    label("STEWARD", 268, y - 38);
    for (int v = 0; v < 2; ++v) p.at(s.fans.fan[v][0][0], (272 + v * 16) * z, (y - 15) * z, z, ROW_STEWARD, 0xFFFFFFFFu);
    label("SCARVES  PENNANTS  FLAGS", 326, y - 38);
    for (int i = 0; i < 3; ++i) p.at(s.fans.scarf[i % kScarfFrames], (328 + (i % 2) * 22) * z, (y - 22 + i * 8) * z, z, static_cast<uint16_t>(ROW_CLOTH + (i & 1)), 0xFFFFFFFFu);
    for (int i = 0; i < 2; ++i) p.at(s.fans.pennant[i][i % kFlagLeans][i], (376 + i * 26) * z, (y - 22) * z, z, static_cast<uint16_t>(ROW_CLOTH + i), 0xFFFFFFFFu);
    for (int i = 0; i < kFlagDesigns; ++i) p.at(s.fans.flag[i][i % kFlagLeans][i % kFlagWaves], (432 + i * 40) * z, (y - 32) * z, z, static_cast<uint16_t>(ROW_CLOTH + (i & 1)), 0xFFFFFFFFu);
    gpu.draw({ 0, 0, z, 0, 0 }, list);
}

} // namespace px
