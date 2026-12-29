// Dev tool: draws sprites on the CPU into a PNG in build/tmp, to judge the art without the app.
//   dev_sheet anims [view] | dirs 0 [animation] | heads | goal | map [hour * 10 + weather] [turf]
#include <cstdio>
#include <chrono>
#include "../src/png.h"
#include "../src/sprite_forge.h"
#include "../src/stadium.h"
#include "../src/goal.h"
#include "../src/grounds.h"
using namespace px;

static void put(ImageRgba& c, const Image8& s, int dx, int dy, const Palette& p) {
    for (int y = 0; y < s.h; ++y) for (int x = 0; x < s.w; ++x) {
        const uint8_t v = s.get(x, y); const int X = dx + x, Y = dy + y;
        if (v && X >= 0 && Y >= 0 && X < c.w && Y < c.h) c.px[c.at(X, Y)] = p[v] | 0xFF000000u;
    }
}
static void man(ImageRgba& c, const SpriteBank& b, int a, int f, int d, int style, int x, int y, const Palette& p) {
    const SpriteFrame& s = b.get(a, f, d);
    for (int j = -3; j <= 2; ++j) for (int i = -8; i <= 8; ++i)
        if (i * i / 64.0f + j * j / 9.0f <= 1.0f) { uint32_t& t = c.px[c.at(x + i, y + j)]; t = rgba8(mul(from_rgba8(t), 0.72f)); }
    put(c, s.img, x + s.ox, y + s.oy, p);
    put(c, make_head(style, d), x + s.head_x, y + s.head_y, p);
}
static ImageRgba up(const ImageRgba& s, int z) {
    ImageRgba o(s.w * z, s.h * z);
    for (int y = 0; y < o.h; ++y) for (int x = 0; x < o.w; ++x) o.px[o.at(x, y)] = s.px[s.at(x / z, y / z)];
    return o;
}
int main(int argc, char** argv) {
    const auto t0 = std::chrono::steady_clock::now();
    Atlas atlas; SpriteBank bank; bank.build(atlas);
    const auto t1 = std::chrono::steady_clock::now();
    std::printf("forge %.1f ms, atlas used to y=%d overflow=%d\n", std::chrono::duration<double, std::milli>(t1 - t0).count(), atlas.pen_y + atlas.shelf, atlas.overflow);
    Kit red; red.shirt = tame(hex(0xD42A2A)); red.trim = tame(hex(0xFFFFFF)); red.shorts = tame(hex(0xFFFFFF)); red.socks = red.shirt; red.pattern = KitPattern::Stripes;
    Kit gk; gk.shirt = tame(hex(0xF2C020)); gk.trim = tame(hex(0x202020)); gk.shorts = tame(hex(0x202020)); gk.socks = gk.shirt; gk.keeper = true;
    const std::string mode = argc > 1 ? argv[1] : "anims";
    const int dir = argc > 2 ? std::atoi(argv[2]) : 0;
    const uint32_t grass = rgba8(hex(0x6B9A4E));
    if (mode == "anims") { // every animation in one direction
        ImageRgba c(kMaxFrames * 44, A_COUNT * 40, grass);
        for (int a = 0; a < A_COUNT; ++a) {
            const bool keeper = (a >= A_GK_READY && a <= A_GK_CATCH) || (a >= A_GK_LEAP && a <= A_GK_THROW) || (a >= A_GK_LOW_L && a <= A_GK_CLAIM);
            const Palette p = make_player_palette(keeper ? gk : red, { static_cast<uint8_t>(a % 6), static_cast<uint8_t>((a * 5 + 3) % 6), 0, 0 }, {});
            for (int f = 0; f < kFrameCount[a]; ++f) man(c, bank, a, f, dir, 1 + a % 6, 22 + f * 44, a * 40 + 34, p);
        }
        write_png(L"build/tmp/dev_anims.png", up(c, 4));
    } else if (mode == "dirs") { // one animation in all directions
        const int a = argc > 3 ? std::atoi(argv[3]) : A_RUN;
        ImageRgba c(8 * 40, kFrameCount[a] * 40, grass);
        const Palette p = make_player_palette(red, { 1, 2, 0, 0 }, {});
        for (int d = 0; d < 8; ++d) for (int f = 0; f < kFrameCount[a]; ++f) man(c, bank, a, f, d, HS_SHORT, 20 + d * 40, f * 40 + 34, p);
        write_png(L"build/tmp/dev_dirs.png", up(c, 4));
    } else if (mode == "heads") {
        ImageRgba c(8 * 20, HS_COUNT * 20, grass);
        for (int h = 0; h < HS_COUNT; ++h) for (int d = 0; d < 8; ++d) {
            const Palette p = make_player_palette(red, { static_cast<uint8_t>(h % 6), static_cast<uint8_t>((h * 2) % 6), 0, 0 }, {});
            put(c, make_head(h, d), 3 + d * 20, 3 + h * 20, p);
        }
        write_png(L"build/tmp/dev_heads.png", up(c, 6));
    }
    else if (mode == "goal") { // the net after a shot, and the post after a hit below
        ImageRgba c(6 * 72, 240, grass);
        const Palette pp = make_props_palette({}, false, false);
        for (int row = 0; row < 2; ++row) for (int i = 0; i < 6; ++i) {
            GoalNet n;
            if (row) { n.knock(GoalNet::kHalf, 1.1f, 24.0f); n.advance(0.017f * static_cast<float>(i)); } else { n.strike(1.4f, 1.4f, 24.0f); n.advance(0.04f + 0.09f * static_cast<float>(i)); }
            Image8 b, f; n.draw(false, b, f);
            const int x = i * 72 + 34, y = row * 120 + 78;
            for (int k = -60; k < 40; ++k) for (int j = -1; j < 1; ++j) c.px[c.at(x + j, y + k)] = rgba8(hex(0xF1ECDC));
            auto blend = [&](const Image8& s) { for (int v = 0; v < s.h; ++v) for (int u = 0; u < s.w; ++u) if (const uint8_t q = s.get(u, v)) {
                const int X = x - GoalNet::kAx + u, Y = y - GoalNet::kAy + v; if (X < 0 || Y < 0 || X >= c.w || Y >= c.h) continue;
                uint32_t& t = c.px[c.at(X, Y)]; const float a = static_cast<float>(pp[q] >> 24) / 255.0f * (q == PX_SHADE_SOFT ? 0.35f : 1.0f); t = rgba8(mix(from_rgba8(t), from_rgba8(pp[q]), a)); } };
            blend(b);
            man(c, bank, A_GK_READY, 0, 4, HS_SHORT, x - 9, y, make_player_palette(gk, { 1, 0, 0, 0 }, {}));
            blend(f);
        }
        write_png(L"build/tmp/dev_goal.png", up(c, 5));
    }
    else if (mode == "map") { // the painted ground under one ambience
        const auto m0 = std::chrono::steady_clock::now();
        Stadium st; st.build(105.0f, 68.0f, plan_of(ground_for(25000, 18000), 640, 360, cloth_of(Line("PIXELTON")), cloth_of(Line("BYTEHAM"))));
        const Ambience am = make_ambience(static_cast<Daytime>(dir / 10), static_cast<uint8_t>(dir % 10));
        const Image8 li = bake_light(st, am);
        const auto pal = bake_ground_palette(ground_colors(argc > 3 ? static_cast<Turf>(std::atoi(argv[3])) : Turf::Good, hex(0xC03030), am.snow), am);
        std::printf("map %dx%d built in %.1f ms, seats %zu\n", st.map.w, st.map.h, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - m0).count(), st.seats.size());
        ImageRgba c(st.map.w, st.map.h);
        for (size_t i = 0; i < c.px.size(); ++i) c.px[i] = pal[static_cast<size_t>(li.px[i]) * 256u + st.map.px[i]];
        write_png(L"build/tmp/dev_map.png", up(c, 2));
    }
    return 0;
}
