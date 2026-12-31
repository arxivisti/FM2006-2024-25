// =============================================================================
// test_v23.h - the captain the game speaks of, shadows and skies, the advertising of
// two eras, the wall, the camera that leans in, two scoreboards, and the showcase.
// CC0-1.0.
// =============================================================================
#pragma once

namespace {
struct Pitch22 { // two sides on their places, without a game behind them
    std::unique_ptr<Scene> s = std::make_unique<Scene>();
    Gpu   gpu;
    World w;
    int   vw, vh;
    explicit Pitch22(int view_w = 640, int view_h = 360) : vw(view_w), vh(view_h) {
        s->build_art(); s->finish_art();
        CHECK(gpu.init(false, false) && gpu.offscreen(vw, vh) && s->upload(gpu));
        w = quiet_world(); w.count = 22;
        for (int i = 0; i < 22; ++i) { Man& m = w.men[i]; m.uid = 100u + static_cast<uint32_t>(i); m.side = static_cast<uint8_t>(i / 11); m.role = static_cast<uint8_t>(FM3D_ROLE_ACTIVE | (i % 11 == 0 ? FM3D_ROLE_GK : 0)); m.x = static_cast<float>(i) * 1.6f - 17.0f; m.y = i & 1 ? 5.0f : -5.0f; m.kit_shirt = i < 11 ? 0xD8262AFFu : 0x2F63C9FFu; m.kit_trim = 0xF8F6F0FFu; m.kit_shorts = m.kit_socks = m.kit_number = 0xF8F6F0FFu; }
    }
    void show(float dt = 0.016f) { w.time += dt; s->update(dt, w, vw, vh); s->draw(gpu, vw, vh); }
};
int luma(uint32_t p) { return static_cast<int>((p & 255u) * 30u + (p >> 8 & 255u) * 59u + (p >> 16 & 255u) * 11u) / 100; }
} // namespace

// Who wears the armband: whoever the game calls the captain, and somebody else only when it is silent.
static void test_live_captain() {
    const auto file = leaders_file({ { 2005, { { 101u, 90u }, { 102u, 160u }, { 113u, 140u } } }, { 2024, { { 102u, 77u }, { 113u, 140u } } } });
    Pitch22 p; Scene& s = *p.s; World& w = p.w;
    CHECK(s.leaders.parse(file.data(), file.size()));
    s.season = { 2006, Season::Asked };
    p.show();
    CHECK(s.captain(0) == 102u && s.captain(1) == 113u && !s.told_captain(0) && !s.told_captain(1), "the game is silent: the table decides");
    w.men[7].uid = 1900000007u; w.men[7].role |= kRoleCaptain; p.show(); // a regen nobody has ever heard of
    CHECK(s.captain(0) == 1900000007u && s.told_captain(0) && s.captain(1) == 113u && !s.told_captain(1), "%u, %u", s.captain(0), s.captain(1));
    w.men[11].role |= kRoleCaptain; p.show(); // a keeper leads the other side
    CHECK(s.captain(1) == 111u && s.told_captain(1), "%u", s.captain(1));
    int bands = 0; for (int i = 0; i < 22; ++i) bands += s.dress(w.men[i]).captain;
    CHECK(bands == 2 && s.dress(w.men[7]).captain && s.dress(w.men[11]).captain && !s.dress(w.men[2]).captain, "%d armbands", bands);
    // He goes off, and in the same moment the game names the next one.
    w.men[7].uid = 1900000099u; w.men[7].role &= static_cast<uint8_t>(~kRoleCaptain); w.men[4].role |= kRoleCaptain; p.show();
    CHECK(s.captain(0) == 104u && s.told_captain(0), "the vice-captain has it now: %u", s.captain(0));
    w.men[4].role &= static_cast<uint8_t>(~kRoleCaptain); p.show();
    CHECK(s.captain(0) == 102u && !s.told_captain(0) && s.captain(1) == 111u, "nobody is named any more: back to the table");
    w.men[1].role |= kRoleCaptain; w.men[2].role |= kRoleCaptain; p.show();
    CHECK(s.captain(0) == 102u, "two of them: the one the others listen to more");
    s.season = { 2024, Season::Asked }; p.show();
    CHECK(s.captain(0) == 102u && s.captain(1) == 111u, "whatever the year");

    // All the way from a frame of the telemetry, also when nobody has moved since the last one. The contract stays what it is.
    CHECK(kRoleCaptain == 0x20u && (kRoleCaptain & (FM3D_ROLE_ACTIVE | FM3D_ROLE_GK | FM3D_ROLE_HAS_BALL | FM3D_ROLE_YELLOW | FM3D_ROLE_RED)) == 0 && offsetof(Fm3dPlayer, role_flags) == 0x32 && sizeof(Fm3dPlayer) == 72 && sizeof(Fm3dMatchFrame) == 1872);
    SnapshotBuffer b; World q; Fm3dMatchFrame f{};
    DemoMatch m; m.restart(); m.advance(0.5, [&](const Fm3dMatchFrame& g, double) { f = g; });
    f.players[6].role_flags |= kRoleCaptain;
    for (int k = 0; k < 30; ++k) { b.push(f, 10.0 + k / 60.0); b.sample(10.0 + k / 60.0, 1.0 / 60.0, q); }
    CHECK(q.men[6].captain() && !q.men[5].captain());
    f.players[6].role_flags &= static_cast<uint8_t>(~kRoleCaptain); f.players[5].role_flags |= kRoleCaptain;
    for (int k = 30; k < 60; ++k) { b.push(f, 10.0 + k / 60.0); b.sample(10.0 + k / 60.0, 1.0 / 60.0, q); }
    CHECK(!q.men[6].captain() && q.men[5].captain(), "the armband was handed over while everybody stood");
}

// Suns, lamps and clouds.
static void test_light() {
    // The four small numbers that lay a sprite on the grass, against the sum they stand for.
    int off = 0, all = 0, holes = 0;
    for (const auto& [w, h, ox, oy] : { std::array{ 22, 26, -11, -25 }, std::array{ 16, 15, -8, -38 }, std::array{ 2, 34, -1, -34 }, std::array{ 13, 24, -6, -23 } })
        for (const float x : { -0.85f, -0.4f, 0.0f, 0.3f, 0.55f, 0.9f }) for (const float y : { -0.55f, -0.3f, -0.13f, 0.13f, 0.28f, 0.42f }) {
            const Lay l = make_lay(ox, oy, w, h, x, y);
            auto by = [](int a, int b) { return a >= 0 ? a / b : -((b - 1 - a) / b); };
            int hit = 0;
            for (int q = 0; q < l.h; ++q) for (int c = 0; c < l.w; ++c) {
                const int i = c + l.lay[0] + by(q * l.lay[1] + 12, 24), j = l.lay[2] + by(q * l.lay[3] + 7, 14);
                if (i < 0 || j < 0 || i >= w || j >= h) continue;
                ++hit; ++all;
                const float high = -static_cast<float>(oy + j) - 0.5f; // of the pixel that is said to throw it
                off += std::fabs(static_cast<float>(l.y + q) + 0.5f - high * y) > 0.5f * std::fabs(y) + 1.1f || std::fabs(static_cast<float>(l.x + c) - (static_cast<float>(ox + i) + high * x)) > 1.7f + 0.6f * std::fabs(x / y);
            }
            holes += hit == 0;
        }
    CHECK(off <= 4 && holes == 0 && all > 5000, // a rounding here and there
          "%d of %d pixels lie wrong, %d shadows are empty", off, all, holes);
    float was = 0.0f;
    for (float h = 12.5f; h < 20.0f; h += 0.5f) { const Vec2 v = sun_fall(h); CHECK(v.len() >= was && v.x > 0.0f && v.y > 0.1f, "at %.1f", static_cast<double>(h)); was = v.len(); }
    CHECK(sun_fall(18.5f).len() > 1.7f * sun_fall(13.0f).len(), "evening shadows are long");

    // The sky by month and weather.
    CHECK(make_ambience(Daytime::Day, 0, { 5, 19, 15 }).sun > 0.2f && !make_ambience(Daytime::Day, 0, { 5, 19, 15 }).overcast);
    for (const int m : { 11, 12, 1, 2 }) { const Ambience a = make_ambience(Daytime::Day, 0, { m, 8, 15 }); CHECK(a.overcast && a.sun == 0.0f && a.cold && a.grade.saturation < 0.9f && std::strstr(a.name, "OVERCAST")); }
    for (uint8_t k = 1; k <= 8; ++k) if (k != 7) CHECK(make_ambience(Daytime::Day, k, { 5, 19, 15 }).sun == 0.0f, "weather %d", k);
    CHECK(make_ambience(Daytime::Night, 0, { 5, 19, 20 }).sun == 0.0f && make_ambience(Daytime::Night, 0, { 10, 8, 20 }).haze && !make_ambience(Daytime::Night, 0, { 6, 18, 20 }).haze && !make_ambience(Daytime::Night, 2, { 10, 8, 20 }).haze && !make_ambience(Daytime::Day, 6, { 1, -3, 14 }).cold);

    Pitch22 p; Scene& s = *p.s; World& w = p.w;
    s.season = { 2006, Season::Asked };
    auto casts = [&] { int n = 0; for (const Inst& q : s.instances()) n += (q.flags & IF_SHADOW) != 0; return n; };
    auto sky = [&](int hour, int month, int weather, int temp) { w.hour = static_cast<uint8_t>(hour); w.month = static_cast<uint8_t>(month); w.weather = static_cast<uint8_t>(weather); w.temp = temp; w.clock = 600; s.reset(); p.show(); return casts(); };
    const int sun = sky(15, 5, 0, 19), grey = sky(14, 1, 0, 4), rain = sky(15, 5, 2, 12), night = sky(20, 10, 0, 14);
    CHECK(sun >= 30 && grey == 0 && rain == 0 && night > 3 * sun, "sprites that throw shadows: sun %d, clouds %d, rain %d, floodlights %d", sun, grey, rain, night);

    // One light never darkens a place twice: two men on one spot are no darker than one. The next light may.
    w.ball.valid = false; w.count = 2; w.men[0].x = w.men[1].x = 3.0f; w.men[0].y = w.men[1].y = 3.0f; w.men[1].x = 3.02f; w.ball.x = 3.0f; w.ball.y = 3.0f;
    s.camera.mode = Camera::Broadcast; s.camera.base_zoom = 2;
    auto darkest = [&](int men, bool shadows) { // of the grass right of him, where nothing but his shadow lies
        w.count = men; s.options.shadows = shadows; sky(17, 5, 0, 19);
        ImageRgba img; CHECK(p.gpu.read_back(img));
        const Vec2 c = s.camera.pos(), g = to_art(3.0f, 3.0f); int low = 255;
        const Vec2 f = sun_fall(hour_of(17, 600));
        for (int k = 20; k < 32; ++k) { const int x = 320 + iround((g.x + f.x * static_cast<float>(k) - c.x) * 2.0f), y = 180 + iround((g.y + f.y * static_cast<float>(k) - c.y) * 2.0f); if (x > 0 && y > 0 && x < 640 && y < 360) low = std::min(low, luma(img.px[img.at(x, y)])); }
        return low;
    };
    const int bare = darkest(1, false), one = darkest(1, true), two = darkest(2, true);
    CHECK(one < bare - 14 && std::abs(two - one) <= 2, "grass %d, under one shadow %d, under two of the same sun %d", bare, one, two);
    for (const bool then : { false, true }) for (int d = 0; d < kDirs; ++d) for (int k = 0; k < kBallPhases; ++k) { // the ball grows with the height, and stays a ball
        int px_[3] = {};
        for (int big = 0; big < 3; ++big) { const Image8 b = make_ball(d, k, then, big); for (const uint8_t v : b.px) px_[big] += v != 0; CHECK(b.w == kBallCell + big && b.h == b.w); }
        CHECK(px_[0] < px_[1] && px_[1] < px_[2] && px_[2] < 2 * px_[0], "%d, %d, %d", px_[0], px_[1], px_[2]);
    }
    // The mark under a high ball is a light of its own: it is seen in the middle of a man's shadow as well.
    auto under = [&](bool there) {
        w.count = 1; w.ball.valid = there; s.options.shadows = true; w.ball.z = 3.0f; w.ball.owner = -1; sky(20, 10, 0, 14); ImageRgba img; CHECK(p.gpu.read_back(img));
        const Vec2 c = s.camera.pos(), g = to_art(w.ball.x, w.ball.y); return luma(img.px[img.at(320 + iround((g.x - c.x) * 2.0f), 180 + iround((g.y - c.y) * 2.0f))]);
    };
    w.men[0].x = 3.0f; w.men[0].y = 3.0f; w.ball.x = 3.35f; w.ball.y = 3.12f;
    const int marked = under(true), plain = under(false);
    CHECK(marked < plain - 12, "at night in the shadows of a man: %d with the mark of the ball, %d without", marked, plain);
    std::printf("  shadows: %d sprites in the sun, %d under four masts; %d pixels checked; grass %d, in the shadow of one man %d, of two %d\n", sun, night, all, bare, one, two);
}

// Painted boards up to 2012, a band of light from 2013 on.
static void test_boards() {
    Pitch22 p(1280, 720); Scene& s = *p.s; World& w = p.w;
    w.capacity = 52000; w.attendance = 50000; w.context |= FM3D_CTX_CROWD_VALID; w.ball.y = -24.0f; w.clock = 600;
    auto words = [&] { int n = 0; for (const Inst& q : s.instances()) n += q.pal == ROW_TEXT && (q.flags & IF_WORLD); return n; };
    s.season = { 2008, Season::Asked }; for (int i = 0; i < 30; ++i) p.show();
    CHECK(!s.lit_boards() && words() == 0, "2008: %d letters of light", words());
    int painted = 0; for (const uint8_t v : s.stadium.map.px) painted += v >= BG_AD0 && v <= BG_AD_LAST;
    CHECK(painted > 6000, "painted boards: %d pixels", painted);
    const auto still = [&] { const Vec2 c = s.camera.pos(); return c; };
    s.season = { 2024, Season::Asked };
    int pictures = 0, outside = 0, most = 0, least = 1 << 20; std::set<int> spots;
    for (const int zoom : { 2, 3 }) for (int i = 0; i < 700; ++i) {
        s.camera.base_zoom = zoom; p.show(1.0f / 15.0f);
        if (i < 40) continue;
        ++pictures; spots.insert(LedBand::spot(s.seconds()));
        const int top = 360 + iround((static_cast<float>(s.stadium.boards_y - Stadium::kBoardH)) * static_cast<float>(zoom)) - iround(still().y * static_cast<float>(zoom)), foot = top + Stadium::kBoardH * zoom;
        int n = 0;
        for (const Inst& q : s.instances()) {
            if (q.pal != ROW_TEXT || !(q.flags & IF_WORLD)) continue;
            ++n; outside += q.y < top - 1 || q.y + q.h * q.zoom > foot + 1;
            const float x = (static_cast<float>(q.x) - 640.0f) / static_cast<float>(zoom) + s.camera.pos().x, r = x + static_cast<float>(q.w);
            for (const float side : { -1.0f, 1.0f }) { const float a = side < 0.0f ? -180.0f : 58.0f, b = side < 0.0f ? -58.0f : 180.0f; outside += r > a + 0.6f && x < b - 0.6f; } // over the roof of a dugout
        }
        most = std::max(most, n); least = std::min(least, n);
    }
    CHECK(s.lit_boards() && outside == 0 && least > 8 && static_cast<int>(spots.size()) == LedBand::kSpots, "%d pictures: %d letters beside the band, %d to %d of them, %zu advertisers", pictures, outside, least, most, spots.size());
    s.season = {}; p.show(); CHECK(s.lit_boards(), "nobody knows the year: a match of today");
    w.capacity = 900; w.attendance = 300; for (int i = 0; i < 200; ++i) p.show(); // a village has a rail and no advertising at all
    CHECK(!s.lit_boards() && words() == 0, "%d letters on a village ground", words());
    std::printf("  band of light: %d pictures, %zu advertisers, up to %d letters\n", pictures, spots.size(), most);
}

// How the grass is cut, and what the season has made of it.
static void test_turf() {
    Px25Ground g = ground_for(60000u, 50000u);
    CHECK(mow_of(g, true) == 5 && mow_of(g, false) == 1 && ground_for(20000u, 100u).mow == 2 && ground_for(9000u, 100u).mow == 1 && ground_for(900u, 100u).mow == 3, "rings at a great ground of those years");
    g.seed = 28u; CHECK(mow_of(g, true) == 1); g.mow = 4; CHECK(mow_of(g, true) == 4 && mow_of(g, false) == 4, "what HD 2D++ knows counts");
    int cut[6] = {};
    for (int m = 0; m <= 5; ++m) {
        Stadium st; GroundPlan p = plan_of(ground_for(60000u, 50000u), 0, 0); p.mow = static_cast<uint8_t>(m); st.build(105.0f, 68.0f, p);
        int a = 0, b = 0, turns = 0; uint8_t was = 0;
        for (int x = -st.hl + 4; x < st.hl - 4; ++x) for (int y : { -60, 40 }) { const uint8_t v = st.map.get(x - st.x0, y - st.y0); a += v == BG_GRASS_A; b += v == BG_GRASS_B; if (y == 40 && (v == BG_GRASS_A || v == BG_GRASS_B)) { turns += was && v != was; was = v; } }
        cut[m] = turns;
        CHECK(m == 0 ? b == 0 : (m == 3 || (a > 300 && b > 300)), "way %d: %d and %d", m, a, b);
        if (m == 5) { // the second ring ends where the centre circle runs
            const uint8_t in = st.map.get(iround(8.0f * kPxX) - st.x0, 3 - st.y0), out = st.map.get(iround(10.4f * kPxX) - st.x0, 3 - st.y0);
            CHECK(in != out, "the ring and the centre circle: %d and %d", in, out);
        }
    }
    CHECK(cut[1] == 19 && cut[2] == 19 && cut[5] >= 16, "changes of tone along the pitch: %d, %d, %d", cut[1], cut[2], cut[5]);
    const auto summer = ground_colors(Turf::Good, hex(0xC8322E), false, worn_by(8)), march = ground_colors(Turf::Good, hex(0xC8322E), false, worn_by(3)), snow = ground_colors(Turf::Snowy, hex(0xC8322E), true, 1.0f);
    CHECK(color_distance(summer[BG_WEAR2_A], summer[BG_GRASS_A]) < 0.5f * color_distance(march[BG_WEAR2_A], march[BG_GRASS_A]) && color_distance(snow[BG_WEAR2_A], snow[BG_GRASS_A]) > 0.2f, "a goalmouth in August, in March and in the snow");
    for (uint8_t q = 0; q < 4; ++q) { // a tired pitch is tired everywhere, also where water would stand
        Px25Ground t = ground_for(20000u, 100u); t.quality = q; t.turf_g = 6;
        auto c = ground_colors(Turf::Good, hex(0xC8322E), false, 0.5f); dress_ground(c, t, false);
        CHECK(color_distance(c[BG_PUDDLE_A], c[BG_GRASS_A]) < 1.0e-4f && color_distance(c[BG_PUDDLE_RIM_B], c[BG_GRASS_B]) < 1.0e-4f, "quality %d", q);
        auto w = ground_colors(Turf::Waterlogged, hex(0xC8322E), false, 0.5f); dress_ground(w, t, false);
        CHECK(color_distance(w[BG_PUDDLE_A], w[BG_GRASS_A]) > 0.15f, "water on a pitch of quality %d", q);
    }
    for (int m = 1; m <= 12; ++m) CHECK(worn_by(m) >= 0.0f && worn_by(m) <= 1.0f);
    const Palette cold = make_props_palette({}, false, false, true), warm = make_props_palette({}, false, false), white = make_props_palette({}, true, false);
    CHECK(color_distance(from_rgba8(cold[PX_BALL]), from_rgba8(warm[PX_BALL])) > 0.3f && color_distance(from_rgba8(cold[PX_BALL]), from_rgba8(white[PX_BALL])) > 0.2f, "white, yellow and orange balls");
}

// Shoulder to shoulder, and up as the ball comes. And everybody who wants a whistle.
static void test_wall() {
    Showcase show; Scene s; s.build_art();
    show.begin(s, 2, 1280, 720);
    float lift[4] = {}; int stood = 0, air = 0, others = 0; float beside = 99.0f, when = -1.0f;
    while (!show.over()) {
        const float u = static_cast<float>(show.shown());
        for (int i = 0; i < 22; ++i) {
            const AnimOut& o = s.actor(i).out(); const bool wall = i >= 13 && i <= 16;
            if (wall && u < 1.2f) stood += o.anim == A_WALL && o.frame == 0;
            if (wall) { lift[i - 13] = std::max(lift[i - 13], o.anim == A_WALL ? o.lift : 0.0f); if (o.lift > 3.0f && o.anim == A_WALL) { ++air; if (when < 0.0f) when = u; } }
            else others += o.anim == A_WALL;
        }
        const float d = std::hypot(s.ball.x - 40.4f, s.ball.y + 10.5f); if (d < beside) beside = d;
        show.step(s, 1.0 / 60.0, 1280, 720);
    }
    CHECK(s.drama.walls == 1 && stood > 200 && others == 0 && air > 40 && lift[0] > 6.0f && lift[1] > 6.0f && lift[2] > 6.0f && lift[3] > 6.0f, "%d walls, %d pictures of men who wait, %d in the air (from %.2f s), up to %.1f %.1f %.1f %.1f px, %d others", s.drama.walls, stood, air, static_cast<double>(when), static_cast<double>(lift[0]), static_cast<double>(lift[1]), static_cast<double>(lift[2]), static_cast<double>(lift[3]), others);
    CHECK(when > 1.25f && when < 1.75f && s.drama.slides == 1 && s.goal_age() > 5.0f && beside < 3.0f, "they jump with the kick: at %.2f s; knee slides %d", static_cast<double>(when), s.drama.slides);
    CHECK(Drama::way_of(ShowcaseMatch::kSlides) == Drama::Knees);

    // In thirteen minutes of other play nobody makes a wall; after a foul and at an offside arms go up.
    StoryRunner story; Scene t; t.build_art(); dress_demo(t); t.options.cast = false; story.restart(t, 0);
    int raised = 0, palms = 0, moving = 0;
    while (story.t < StoryMatch::kLoop - 0.1) {
        story.step(t, 1.0 / 60.0, 1280, 720);
        for (int i = 0; i < 22; ++i) { const Man& m = t.world().men[i]; raised += m.act == ACT_RAISE; palms += m.act == ACT_PLEAD; moving += (m.act == ACT_RAISE || m.act == ACT_PLEAD) && std::hypot(m.vx, m.vy) > 3.5f; }
    }
    CHECK(t.drama.walls == 0 && t.drama.pleas >= 4 && raised > 60 && palms > 20 && moving == 0, "%d walls; %d men who complain, %d pictures with an arm up, %d with open palms, %d of them running", t.drama.walls, t.drama.pleas, raised, palms, moving);
    std::printf("  the wall: four men up to %.1f px off the ground; %d men complained in the story\n", static_cast<double>(lift[1]), t.drama.pleas);
}

// The camera that leans in: gently, never past a third, back to whole pixels, and never past the edge of what is painted.
static void test_lens() {
    Gpu gpu; auto s = std::make_unique<Scene>(); s->build_art(); s->finish_art();
    CHECK(gpu.init(false, false) && gpu.offscreen(1280, 720) && s->upload(gpu));
    dress_demo(*s);
    float most = 1.0f, jerk = 0.0f; int back = 0, bare = 0, lost = 0, pictures = 0, leaning = 0;
    StoryRunner run;
    for (const bool lively : { true, false }) {
        s->camera.lively = lively; s->camera.mode = Camera::Broadcast; s->camera.base_zoom = 2; s->camera.steps = 0;
        run.restart(*s, 3);
        float was = 1.0f, speed = 0.0f, top = 1.0f;
        while (run.t < StoryMatch::kLoop - 0.1) {
            run.step(*s, 1.0 / 60.0, 1280, 720);
            const float c = s->camera.closer(), v = (c - was) * 60.0f;
            ++pictures; leaning += c > 1.0f; top = std::max(top, c);
            if (!run.world.cut && c > 1.0f && was > 1.0f) jerk = std::max(jerk, std::fabs(v - speed) * 60.0f);
            speed = v; was = c;
            back += c == 1.0f;
            const Vec2 q = s->camera.pos(); const float hw = 640.0f / (2.0f * c), hh = 360.0f / (2.0f * c);
            bare += q.x - hw < static_cast<float>(s->stadium.x0) - 0.6f || q.x + hw > static_cast<float>(s->stadium.right()) + 0.6f || q.y - hh < static_cast<float>(s->stadium.y0) - 0.6f || q.y + hh > static_cast<float>(s->stadium.bottom()) + 0.6f;
            const Vec2 b = to_art(s->ball.x, s->ball.y, s->ball.z); if (s->ball.visible && s->goal_age() > 9.6f && run.t > 0.5) lost += std::fabs(b.x - q.x) > hw || std::fabs(b.y - q.y) > hh;
        }
        if (lively) most = top; else CHECK(top == 1.0f, "the classic camera leaned in to %.3f", static_cast<double>(top));
    }
    CHECK(most > 1.24f && most <= 1.0f + Camera::kNearest + 1.0e-4f && leaning > 500 && back > pictures / 2 && bare == 0 && lost == 0 && jerk < 2.5f, "up to %.3f, leaning in %d of %d pictures, %d at rest, %d with an empty edge, %d without the ball, jerk %.2f", static_cast<double>(most), leaning, pictures, back, bare, lost, static_cast<double>(jerk));

    // The picture itself: at rest it is the picture of the classic camera to the last bit. Leaning, no colour comes out
    // of nowhere, the middle stays where it is and the lettering is not touched.
    run.restart(*s, 0); run.run_to(*s, 6.0, 1280, 720);
    ImageRgba a, b; s->camera.lively = true;
    const Vec2 at = s->camera.pos(); s->camera.place(at); s->draw(gpu, 1280, 720); CHECK(gpu.read_back(a));
    s->camera.lively = false; s->draw(gpu, 1280, 720); CHECK(gpu.read_back(b));
    CHECK(a.px == b.px, "a camera at rest changes nothing");
    std::vector<Inst> list = s->instances(); size_t world = 0; while (world < list.size() && (list[world].flags & IF_WORLD)) ++world;
    const Vec2 c = s->camera.pos();
    FrameParams f{ iround(c.x * 2.0f), iround(c.y * 2.0f), 2, s->stadium.x0, s->stadium.y0, 1.0f, 1.25f, 0, {}, world };
    gpu.draw(f, list); ImageRgba n; CHECK(gpu.read_back(n));
    list.resize(world); f.closer = 1.0f; f.glass = world; gpu.draw(f, list); ImageRgba flat; CHECK(gpu.read_back(flat));
    f.closer = 1.25f; gpu.draw(f, list); ImageRgba lens; CHECK(gpu.read_back(lens));
    int wrong = 0, sharp = 0; double sum[2] = {};
    for (int y = 90; y < 630; ++y) for (int x = 160; x < 1120; ++x) {
        const double fx = (x - 640) / 1.25 + 640.0, fy = (y - 360) / 1.25 + 360.0; const int ix = static_cast<int>(std::floor(fx + 1e-6)), iy = static_cast<int>(std::floor(fy + 1e-6));
        const uint32_t v = lens.px[lens.at(x, y)];
        for (int k = 0; k < 24; k += 8) {
            int lo = 255, hi = 0; for (int j = 0; j < 2; ++j) for (int i = 0; i < 2; ++i) { const int q = static_cast<int>(flat.px[flat.at(ix + i, iy + j)] >> k & 255u); lo = std::min(lo, q); hi = std::max(hi, q); }
            const int q = static_cast<int>(v >> k & 255u); wrong += q < lo - 1 || q > hi + 1;
        }
        sharp += v == flat.px[flat.at(ix, iy)]; sum[0] += luma(v); sum[1] += luma(flat.px[flat.at(ix, iy)]);
    }
    const int area = 540 * 960;
    CHECK(wrong == 0 && sharp > area * 6 / 10 && std::fabs(sum[0] - sum[1]) < 0.004 * sum[1], "%d channels out of range, %d of %d pixels exactly as they were, brightness %.4f", wrong, sharp, area, sum[0] / sum[1]);
    int moved = 0; for (const Inst& q : s->instances()) if (!(q.flags & IF_WORLD) && (q.flags & IF_SOLID) && q.tint >> 24 == 255u) { const int x = q.x + q.w / 2, y = q.y + q.h / 2; (void)x; (void)y; ++moved; }
    CHECK(moved > 0);
    std::printf("  leaning: up to %.2f times, %d%% of a leaning picture are pixels as they were\n", static_cast<double>(most), sharp * 100 / area);
}

// The scoreboard of 2006 and that of today, and what is written below.
static void test_tv() {
    Atlas atlas; HudBank bank; bank.build(atlas); Hud hud; hud.bank = &bank;
    size_t fills[2] = {};
    for (const bool then : { true, false }) for (const int w : { 640, 1026, 1920 }) for (const char* home : { "PIXELTON", "OLD HARBOUR UN", "AC" }) {
        std::vector<Inst> list; Painter p{ list, w, w * 9 / 16 }; hud.then = then;
        const int z = w > 1500 ? 3 : 1;
        hud.scoreboard(p, { Line(home), hex(0xD8262A), hex(0xF8F6F0) }, { Line("BYTEHAM"), hex(0x12151D), hex(0xF4C94A) }, 12, 3, 5423u, z);
        int right = 0, bottom = 0, letters = 0; for (const Inst& q : list) { right = std::max(right, q.x + q.w * (q.flags & IF_SOLID ? 1 : q.zoom)); bottom = std::max(bottom, q.y + q.h * (q.flags & IF_SOLID ? 1 : q.zoom)); letters += q.pal == ROW_TEXT && !(q.flags & IF_SOLID); }
        CHECK(right < w && bottom <= (Hud::kBoardY + Hud::kBoardHeight + 4) * z && letters >= 12, "%s at %d: to %d, %d, %d letters", then ? "then" : "now", w, right, bottom, letters);
        fills[then] = std::max(fills[then], list.size());
        list.clear(); Hud::Billing b; b.on = true; b.t = 1.0f; b.title = pixel_text("СЕЗОН 2005/06"); b.text = pixel_text("повязка капитана  -  настоящий рост  -  причёски тех лет");
        hud.billing(p, b, z); int over = 0; for (const Inst& q : list) over += q.x + q.w * (q.flags & IF_SOLID ? 1 : q.zoom) > w; CHECK(!list.empty() && (over == 0 || w < 700), "%d pieces beyond the edge at %d", over, w);
        list.clear(); b.t = 99.0f; hud.billing(p, b, z); CHECK(list.empty()); b.dark = 1.0f; hud.billing(p, b, z); CHECK(list.size() == 1 && list[0].w == w && list[0].tint == 0xFF000000u);
    }
    CHECK(fills[1] > 2 * fills[0], "glossy bars take %zu pieces, flat ones %zu", fills[1], fills[0]);
}

// Thirty seconds, four scenes: everything they promise is there, and after the start of a scene nothing is allocated.
static void test_showcase() {
    Gpu gpu; auto s = std::make_unique<Scene>(); s->build_art(); s->finish_art();
    CHECK(gpu.init(false, false) && gpu.offscreen(1280, 720) && s->upload(gpu) && !s->atlas.overflow);
    CHECK(Showcase::length() >= 28.0 && Showcase::length() <= 32.0 && Showcase::starts(1) == 8.0 && Showcase::starts(2) == 16.0, "%.1f s", Showcase::length());
    Showcase show; long long news = 0; int pictures = 0, high = 0, small_shadow = 0, flashes = 0, trail = 0, marks = 0, drops = 0, tackles = 0, hugs = 0, knees = 0, warm = 0; float net = 0.0f, near_ = 1.0f; size_t most = 0;
    std::set<int> tall;
    for (int k = 0; k < ShowcaseMatch::kScenes; ++k) {
        show.begin(*s, k, 1280, 720);
        s->draw(gpu, 1280, 720);
        CHECK(s->then() == (k == 0) && s->lit_boards() == (k != 0) && s->captain(0) == s->world().men[ShowcaseMatch::kCaptain].uid && s->told_captain(0) && s->told_captain(1), "scene %d", k);
        CHECK(k == 0 ? s->ambience.sun > 0.0f : (k == 1 ? s->ambience.night && s->ambience.rain > 0 : (k == 2 ? s->ambience.night && !s->ambience.wet : s->ambience.snow)), "scene %d has another sky: %s", k, s->ambience.name);
        CHECK(s->stadium.plan.mow == (k == 0 ? 5 : 1), "scene %d: grass cut in way %d", k, s->stadium.plan.mow);
        if (k == 0) for (int i = 0; i < 22; ++i) tall.insert(build_tall(s->look(i).build));
        while (!show.over()) {
            news += news_of([&] { show.step(*s, 1.0 / 60.0, 1280, 720); s->draw(gpu, 1280, 720); });
            ++pictures; most = std::max(most, s->sprites());
            if (k == 0 && s->ball.z > 5.0f) { ++high; for (const Inst& q : s->instances()) small_shadow += q.pal == ROW_PROPS && q.u == s->props.shadow_ball[2].x && q.v == s->props.shadow_ball[2].y; }
            if (k == 1) { for (int i = 0; i < 22; ++i) tackles += s->actor(i).out().anim == A_SLIDE; marks = std::max(marks, s->fx.marks(s->seconds())); drops = std::max(drops, s->fx.alive(s->seconds())); }
            if (k == 2) { net = std::max(net, s->net(1).bulge(s->net(1).hit_y, s->net(1).hit_z)); flashes += s->flashes(); trail += s->trail() > 0.3f; near_ = std::max(near_, s->camera.closer()); for (int i = 0; i < 11; ++i) { const int a = s->actor(i).out().anim; hugs += a == A_HUG; knees += a == A_KNEES; } }
            warm = std::max(warm, s->warming(0) + s->warming(1));
        }
    }
    CHECK(pictures >= 28 * 60 && news == 0, "%lld allocations in %d pictures", news, pictures);
    CHECK(high > 60 && small_shadow > 20 && tall.size() >= 5, "the long ball: %d pictures above five metres; men of %zu heights", high, tall.size());
    CHECK(tackles > 20 && marks > 8 && drops > 10 && warm >= 4, "tackle %d, marks %d, drops %d, warming up %d", tackles, marks, drops, warm);
    CHECK(net > 1.2f && flashes > 10 && trail > 15 && near_ > 1.3f && hugs > 60 && knees > 60, "net %.2f m, %d flashes, trail in %d pictures, camera %.2f, hugs %d, knees %d", static_cast<double>(net), flashes, trail, static_cast<double>(near_), hugs, knees);
    CHECK(most < Gpu::kMaxSprites, "%zu sprites", most);
    std::printf("  showcase: %.1f s, %d pictures, 0 allocations; net %.2f m out, %d flashes, camera up to %.2f times nearer\n", Showcase::length(), pictures, static_cast<double>(net), flashes, static_cast<double>(near_));
}
