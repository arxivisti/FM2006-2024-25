// =============================================================================
// test_juice.h - the small things that make a match alive, measured: the ripple of
// the net and the jolt of a post, three kinds of save, turf in the air, cameras in
// the stand, a man who brakes, falls or holds his head, the zoom, the real words on
// the banners, and a crowd in the box in which everybody can still be told apart.
//
// Part of test_main.cpp, which brings the helpers.
// CC0-1.0.
// =============================================================================
#pragma once

static std::unique_ptr<Scene> stage_scene(bool cast = false) { auto s = std::make_unique<Scene>(); s->build_art(); dress_demo(*s); s->options.cast = cast; return s; }
static World quiet_world() { World w; w.live = true; w.time = 10.0; w.capacity = 52000; w.attendance = 48900; w.context = 15; w.score_valid = true; w.hour = 15; w.month = 5; w.ball = { 0, 0, 0, 0, 0, 0, -1, true }; return w; }
static uint64_t file_reads() { IO_COUNTERS c{}; GetProcessIoCounters(GetCurrentProcess(), &c); return c.ReadOperationCount; }
static std::vector<uint8_t> whole_file(const std::wstring& path) {
    std::vector<uint8_t> b;
    const HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    LARGE_INTEGER n{}; DWORD got = 0;
    if (h == INVALID_HANDLE_VALUE) return b;
    if (GetFileSizeEx(h, &n)) { b.resize(static_cast<size_t>(n.QuadPart)); if (!ReadFile(h, b.data(), static_cast<DWORD>(b.size()), &got, nullptr)) b.clear(); }
    CloseHandle(h);
    return b;
}
static bool is_sprite(const Inst& q, const AtlasRect& r) { return !(q.flags & IF_SOLID) && q.u == r.x && q.v == r.y && q.w == r.w && q.h == r.h; }

// -----------------------------------------------------------------------------
static void test_woodwork() {
    { // a shot into the net: a dent where it struck, a few swings that die away, and at the far post hardly anything
        GoalNet n;
        CHECK(!n.moving() && n.bulge(0.6f, 1.2f) == 0.0f);
        n.strike(0.6f, 1.2f, 24.0f);
        std::vector<float> peaks;
        float was = 0.0f, before = 0.0f, near_ = 0.0f, far_ = 0.0f;
        for (int i = 0; i < static_cast<int>(GoalNet::kSwing * 120.0f) + 12; ++i) {
            const float b = n.bulge(0.6f, 1.2f);
            if (was > before && was >= b && was > 0.06f) peaks.push_back(was); // half a pixel and more
            near_ = std::max(near_, std::fabs(b)); far_ = std::max(far_, std::fabs(n.bulge(-3.4f, 1.2f)));
            before = was; was = b;
            n.advance(1.0f / 120.0f);
        }
        CHECK(peaks.size() >= 3 && peaks.size() <= 5, "%zu swings", peaks.size());
        for (size_t k = 1; k < peaks.size(); ++k) CHECK(peaks[k] < 0.7f * peaks[k - 1], "swing %zu: %.2f m after %.2f m", k, static_cast<double>(peaks[k]), static_cast<double>(peaks[k - 1]));
        CHECK(near_ > 0.6f && far_ < 0.12f * near_, "%.2f m where it struck, %.2f m at the far post", static_cast<double>(near_), static_cast<double>(far_));
        CHECK(!n.moving() && n.bulge(0.6f, 1.2f) == 0.0f, "it comes to rest");
        std::printf("  the net: %zu swings, %.2f, %.2f, %.2f m deep\n", peaks.size(), static_cast<double>(peaks[0]), static_cast<double>(peaks[1]), static_cast<double>(peaks[2]));
    }
    for (const bool left : { false, true }) { // against the post: three swings of one pixel within a tenth of a second; the foot never leaves the line
        GoalNet n; Image8 b0, f0, b, f;
        n.draw(left, b0, f0);
        n.knock(GoalNet::kHalf, 1.1f, 26.0f);
        const int foot = GoalNet::kAy + iround(GoalNet::kHalf * kPxY) - 3, high = foot - iround(1.9f * kPxZ);
        auto post_at = [&](const Image8& img, int y) { for (int x = GoalNet::kAx - 3; x < GoalNet::kAx + 3; ++x) { const uint8_t v = img.get(left ? GoalNet::kW - 1 - x : x, y); if (v == PX_POST || v == PX_POST_D) return x; } return -1; };
        int shown = 0, swings = 0, last = 0, wrong = 0, loose = 0; std::set<std::vector<uint8_t>> nets;
        for (int i = 0; i < static_cast<int>(GoalNet::kSwing * 60.0f) + 6; ++i) {
            const int j = n.jolt();
            shown += j != 0; swings += j != 0 && j != last; last = j;
            n.draw(left, b, f);
            wrong += post_at(f, high) != post_at(f0, high) + j;
            loose += post_at(f, foot) != post_at(f0, foot);
            nets.insert(f.px);
            n.advance(1.0f / 60.0f);
        }
        CHECK(swings == 3 && shown >= 5 && shown <= 7, "%d swings in %d pictures", swings, shown);
        CHECK(wrong == 0 && loose == 0, "%d pictures with the post elsewhere, %d with a loose foot", wrong, loose);
        n.draw(left, b, f);
        CHECK(nets.size() > 12 && b.px == b0.px && f.px == f0.px, "%zu pictures of the net, and at the end the one from the beginning", nets.size());
    }
    { // the ball itself says that it was the post: once in the story, never in the attack
        auto s = stage_scene();
        Gpu gpu; CHECK(gpu.init(false, false) && gpu.offscreen(640, 360) && s->upload(gpu));
        StoryRunner run; run.restart(*s, 0);
        double at = 0.0; int seen = 0, sparks = 0, astray = 0;
        while (run.t < StoryMatch::kLoop - 0.1) {
            run.step(*s, 1.0 / 60.0, 640, 360);
            const Drama& d = s->drama;
            if (d.knocks > seen) { seen = d.knocks; at = run.world.time; CHECK(d.knock.goal == 1 && !d.knock.bar && std::fabs(d.knock.y - GoalNet::kHalf) < 0.01f && d.knock.z > 0.7f && d.knock.z < 1.5f, "%d %d %.2f %.2f", d.knock.goal, d.knock.bar, static_cast<double>(d.knock.y), static_cast<double>(d.knock.z)); }
            if (run.t < 56.2 || run.t > 56.8) continue;
            s->camera.place({ 52.5f * kPxX, 0.0f });
            s->draw(gpu, 640, 360);
            const int z = s->camera.zoom(s->stadium, 640, 360);
            bool lit = false;
            for (const Inst& q : s->instances()) for (int k = 0; k < 2; ++k) if (is_sprite(q, s->props.spark[k])) {
                lit = true;
                const Vec2 to = to_art(52.5f, d.knock.y, d.knock.z);
                astray += std::abs(q.x + q.w * z / 2 - (320 + iround((to.x - 52.5f * kPxX) * static_cast<float>(z)))) > 2 * z || std::abs(q.y + q.h * z / 2 - (180 + iround(to.y * static_cast<float>(z)))) > 2 * z;
            }
            sparks += lit;
        }
        CHECK(seen == 1 && std::fabs(at - (StoryMatch::kStart[StoryMatch::Chances] + StoryMatch::kPostAt)) < 0.09, "%d times, at %.2f", seen, at);
        CHECK(sparks >= 3 && sparks <= 8 && astray == 0, "a flash in %d pictures, %d of them elsewhere", sparks, astray);
        DemoRunner demo; demo.restart(*s, 0); demo.run_to(*s, 14.8, 640, 360);
        CHECK(s->drama.knocks == 0, "%d in an attack that never touches the frame", s->drama.knocks);
        for (const double rate : { 24.0, 30.0, 37.0, 50.0, 75.0, 144.0 }) { // however many pictures a second there are, and wherever they fall
            StoryRunner q; q.restart(*s, 0);
            while (q.t < StoryMatch::kLoop - 0.1) q.step(*s, 1.0 / rate, 640, 360);
            CHECK(s->drama.knocks == 1 && s->drama.knock.goal == 1 && !s->drama.knock.bar && s->drama.sighs >= 1 && s->drama.falls == 2 && s->drama.punches == 1, "at %.0f pictures a second: post %d, heads in hands %d, falls %d, fists %d", rate, s->drama.knocks, s->drama.sighs, s->drama.falls, s->drama.punches);
        }
    }
    for (const float y : { -2.0f, 0.4f, 2.9f }) for (const double rate : { 30.0, 60.0 }) { // against the bar, and down again; the same without a bar is a header
        for (const int who : { 0, 1 }) {
            auto s = stage_scene();
            World w = quiet_world(); w.count = 1; w.men[0].uid = 9; w.men[0].role = FM3D_ROLE_ACTIVE; w.men[0].x = who ? 51.9f : 30.0f; w.men[0].y = y;
            const float dt = static_cast<float>(1.0 / rate);
            for (float t = 0.0f; t < 1.0f; t += dt) {
                const float k = t - 0.5f;
                w.ball = k < 0.0f ? BallState{ 52.4f + 24.0f * k, y, 2.44f + 1.5f * k, 24.0f, 0.0f, 1.5f, -1, true } : BallState{ 52.4f - 11.0f * k, y, std::max(0.0f, 2.40f - 6.0f * k), -11.0f, 0.0f, -6.0f, -1, true };
                w.time += static_cast<double>(dt); s->update(dt, w, 640, 360); w.cut = false;
            }
            CHECK(s->drama.knocks == (who ? 0 : 1) && (who || (s->drama.knock.bar && std::fabs(s->drama.knock.y - y) < 0.01f)), "y %.1f, %.0f pictures a second, %s: %d", static_cast<double>(y), rate, who ? "a man right there" : "nobody there", s->drama.knocks);
        }
    }
    { // and when the game says so it was the woodwork, whatever the numbers look like
        auto s = stage_scene(); s->options.in_game = true;
        auto e = std::make_unique<Px25Extra>(sample_extra(sample_ground(20000, 2, 6, 3, 5), false));
        s->extra = e.get(); e->events_known = 1;
        StoryRunner run; run.restart(*s, 0);
        while (run.t < 5.4) {
            e->stamp_us = static_cast<uint64_t>(run.t * 1.0e6); e->event_count = 0;
            e->event[e->event_count++] = { static_cast<int32_t>((4.3 - run.t) * 1000.0), 0, 137, 0, 5 };
            run.step(*s, 1.0 / 60.0, 640, 360);
        }
        CHECK(s->drama.knocks == 1 && s->drama.knock.goal == 1, "%d", s->drama.knocks);
    }
}

// -----------------------------------------------------------------------------
// A shot that will pass the keeper `y` metres beside him, `h` metres high. What does he do?
struct Save { AnimId anim = A_IDLE; float lift = 0.0f, hands = -99.0f; bool in_order = true, grounded = true; std::set<int> frames; };
static Save save_of(float h, float y, bool left) {
    Save      out;
    World     w = lone_man(0.0f, 0.0f, FM3D_ROLE_ACTIVE | FM3D_ROLE_GK);
    Animator  a;
    const float s = left ? -1.0f : 1.0f, far_ = 14.0f, v = 24.0f, T = far_ / v, vz = (h - 0.1f + 4.9f * T * T) / T;
    w.men[0].x = 51.0f * s; w.men[0].facing = left ? 0.0f : kPi;
    w.ball.x = w.men[0].x - s * far_; w.ball.y = y;
    a.reset(w.men[0]);
    run_man(a, w, 0.5f);
    int last = -1;
    for (float t = 0.0f; t < 1.8f; t += 1.0f / 120.0f) {
        const float u = std::min(t, T);
        w.ball = { w.men[0].x - s * (far_ - v * u), y, std::max(0.0f, 0.1f + vz * u - 4.9f * u * u), t < T ? s * v : 0.0f, 0.0f, t < T ? vz - 9.8f * u : 0.0f, -1, true };
        w.men[0].hint = T - t < 0.30f && t < T + 0.2f ? FM3D_ANIM_GK_DIVE : FM3D_ANIM_IDLE;
        w.time += 1.0 / 120.0;
        const AnimOut o = a.update(1.0f / 120.0f, w.men[0], w);
        const bool    save = is_dive(o.anim) || o.anim == A_GK_LEAP;
        if (!save || (out.anim != A_IDLE && !a.busy())) continue;
        if (out.anim == A_IDLE) out.anim = o.anim;
        if (o.anim != out.anim) { out.in_order = false; continue; }
        const SpriteFrame& f = bank().get(o.anim, o.frame, o.dir);
        const float hands = -f.hands.y + o.lift;
        out.in_order = out.in_order && o.frame >= last; last = o.frame; out.frames.insert(o.frame);
        out.lift = std::max(out.lift, o.lift);
        if (hands > out.hands) out.hands = hands;
        if ((o.anim == A_GK_HIGH_L || o.anim == A_GK_HIGH_R) && o.frame >= 5) out.grounded = out.grounded && o.lift == 0.0f;
    }
    return out;
}
static bool low_save(AnimId a) { return a == A_GK_LOW_L || a == A_GK_LOW_R; }
static bool high_save(AnimId a) { return a == A_GK_HIGH_L || a == A_GK_HIGH_R; }
static bool to_his_right(AnimId a) { return a == A_GK_LOW_R || a == A_GK_DIVE_R || a == A_GK_HIGH_R; }

static void test_saves() {
    float low_hands = -99.0f, mid_hands = -99.0f, high_hands = 99.0f;
    for (const bool left : { false, true }) for (const float side : { -1.0f, 1.0f }) {
        for (const float h : { 0.0f, 0.2f, 0.4f }) { // along the grass: never off the ground
            const Save s = save_of(h, side * 2.2f, left);
            CHECK(low_save(s.anim) && s.lift == 0.0f && s.in_order && s.frames.size() == 5, "%.1f m: %s, %.1f px off the ground, %zu poses", static_cast<double>(h), anim_name(s.anim), static_cast<double>(s.lift), s.frames.size());
            low_hands = std::max(low_hands, s.hands);
        }
        for (const float h : { 0.8f, 1.1f, 1.3f }) {
            const Save s = save_of(h, side * 2.2f, left);
            CHECK((s.anim == A_GK_DIVE_L || s.anim == A_GK_DIVE_R) && s.in_order, "%.1f m: %s", static_cast<double>(h), anim_name(s.anim));
            mid_hands = std::max(mid_hands, s.hands);
        }
        for (const float h : { 1.7f, 2.0f, 2.3f }) { // into the top corner: a long flight, down on the shoulder, over, up on a knee
            const Save s = save_of(h, side * 2.2f, left);
            CHECK(high_save(s.anim) && s.lift > 8.0f && s.lift < 22.0f && s.in_order && s.frames.size() == 8 && s.grounded, "%.1f m: %s, %.1f px, %zu poses, %s", static_cast<double>(h), anim_name(s.anim), static_cast<double>(s.lift), s.frames.size(), s.grounded ? "rolls on the grass" : "rolls in the air");
            high_hands = std::min(high_hands, s.hands);
        }
        CHECK(save_of(2.3f, side * 0.2f, left).anim == A_GK_LEAP, "straight above him he only stretches");
        // He goes where the ball goes, whichever way he faces: before the left goal our side is his right.
        for (const float h : { 0.1f, 1.0f, 2.1f }) { const AnimId a = save_of(h, side * 2.2f, left).anim; CHECK(to_his_right(a) == (left ? side > 0.0f : side < 0.0f), "%.1f m, side %.0f: %s", static_cast<double>(h), static_cast<double>(side), anim_name(a)); }
    }
    CHECK(low_hands < 14.0f && mid_hands > low_hands + 4.0f && high_hands > mid_hands + 6.0f, "gloves %.0f, %.0f and %.0f px above the grass", static_cast<double>(low_hands), static_cast<double>(mid_hands), static_cast<double>(high_hands));
    std::printf("  gloves at most %.0f px above the grass along the ground, %.0f px in a dive, at least %.0f px on the way to the top corner\n", static_cast<double>(low_hands), static_cast<double>(mid_hands), static_cast<double>(high_hands));

    // The same through the whole view, from nothing but positions: each passage of the story asks for something else.
    auto s = stage_scene();
    s->finish_art();
    StoryRunner run; run.restart(*s, 0);
    std::set<int> did[StoryMatch::kPassages];
    float gap = 0.0f, hop = 0.0f, top = 0.0f, end = 9.0f; Vec2 last{}; bool had = false; int held = 0, before = 0;
    while (run.t < StoryMatch::kLoop - 0.1) {
        run.step(*s, 1.0 / 60.0, 640, 360);
        if (!run.world.live) continue;
        const float t = static_cast<float>(run.world.time);
        int p = 0; while (p + 1 < StoryMatch::kPassages && t >= StoryMatch::kStart[p + 1]) ++p;
        const AnimOut& o = s->actor(ScriptedMatch::kAway).out();
        did[p].insert(o.anim);
        const Vec2 ball = to_art(s->ball.x, s->ball.y, s->ball.z);
        if (p == StoryMatch::Cross && o.anim == A_GK_CLAIM) {
            if (had) hop = std::max(hop, (ball - last).len());
            const SpriteFrame& f = s->people.get(o.anim, o.frame, o.dir);
            if (o.frame == 2 && ++held > 4) { const Vec2 at = s->spot(ScriptedMatch::kAway); gap = std::max(gap, (Vec2{ ball.x, ball.y - 3.0f } - Vec2{ at.x + f.hands.x, at.y + f.hands.y - o.lift }).len()); top = std::max(top, s->ball.z); }
            if (o.frame < 2) before += s->ball.holder == ScriptedMatch::kAway;
            end = s->ball.z;
        }
        last = ball; had = true;
    }
    auto has = [&](int p, std::initializer_list<int> a) { for (int x : a) if (did[p].count(x)) return true; return false; };
    CHECK(has(StoryMatch::Corner, { A_GK_HIGH_L, A_GK_HIGH_R }), "a header under the bar");
    CHECK(has(StoryMatch::Chances, { A_GK_LOW_L, A_GK_LOW_R }) && has(StoryMatch::Chances, { A_GK_HIGH_L, A_GK_HIGH_R }) && has(StoryMatch::Chances, { A_GK_DIVE_L, A_GK_DIVE_R }), "low %d, high %d, between %d", has(StoryMatch::Chances, { A_GK_LOW_L, A_GK_LOW_R }), has(StoryMatch::Chances, { A_GK_HIGH_L, A_GK_HIGH_R }), has(StoryMatch::Chances, { A_GK_DIVE_L, A_GK_DIVE_R }));
    CHECK(has(StoryMatch::Keeper, { A_GK_PUNCH }) && !has(StoryMatch::Keeper, { A_GK_CLAIM }) && has(StoryMatch::Keeper, { A_GK_PUNT }), "one cross with his fists");
    CHECK(has(StoryMatch::Cross, { A_GK_CLAIM }) && !has(StoryMatch::Cross, { A_GK_PUNCH }) && has(StoryMatch::Cross, { A_GK_THROW }) && !has(StoryMatch::Cross, { A_KICK, A_PASS, A_GK_PUNT }), "the other with both hands %d, fists %d, rolled out %d, kicked %d", has(StoryMatch::Cross, { A_GK_CLAIM }), has(StoryMatch::Cross, { A_GK_PUNCH }), has(StoryMatch::Cross, { A_GK_THROW }), has(StoryMatch::Cross, { A_KICK, A_PASS, A_GK_PUNT }));
    CHECK(s->drama.punches == 1, "%d", s->drama.punches);
    CHECK(held > 6 && gap < 3.0f && top > 2.1f && end < 1.6f && hop < 13.0f && before == 0, "%d pictures, %.1f px from the gloves, %.2f m up, %.2f m at the end, steps of %.1f px", held, static_cast<double>(gap), static_cast<double>(top), static_cast<double>(end), static_cast<double>(hop));
}

// -----------------------------------------------------------------------------
static void test_pool() {
    static_assert(TurfFx::kSlots >= 256 && TurfFx::kSlots <= 512, "a pool of a fixed size");
    auto fx = std::make_unique<TurfFx>();
    const long long news = news_of([&] { for (int i = 0; i < 4000; ++i) { fx->burst(static_cast<Soil>(i % 3), static_cast<float>(i), 1.0f, 1.0f, 0.5f, 1.0f, 99, static_cast<float>(i) * 0.002f, true); fx->mark(1.0f, 1.0f, static_cast<float>(i) * 0.002f, 0); } });
    const float now = 3999.0f * 0.002f + 0.01f;
    CHECK(news == 0 && fx->alive(now) > 200 && fx->alive(now) <= TurfFx::kSlots && fx->bursts() == 4000u, "%lld allocations, %d of %d in the air", news, fx->alive(now), TurfFx::kSlots);
    int old_ = 0, sunk = 0, high = 0, stuck = 0;
    for (int i = 0; i < TurfFx::kSlots; ++i) {
        const TurfFx::Particle& p = fx->slot(i);
        old_ += p.x < 3999.0f - 24.0f; // every burst puts two dozen into the pool: whatever is older has made room
        stuck += p.life > TurfFx::kLongest + 0.001f;
        for (float t = 0.0f; t <= p.life; t += 0.02f) { const float z = TurfFx::height(p, t); sunk += z < 0.0f; high += z > 2.6f; }
    }
    CHECK(old_ == 0 && sunk == 0 && high == 0 && stuck == 0, "%d of the oldest are still there; %d under the grass, %d above the bar, %d that never land", old_, sunk, high, stuck);
    CHECK(fx->alive(now + 1.1f) == 0 && fx->marks(now) == TurfFx::kMarks && fx->marks(now + 50.0f) == 0, "a second later the air is clean");

    // What the pitch is like decides what flies: a slide on a dry day, in the rain, in the snow.
    struct Day { int weather; Soil soil; }; uint32_t kicked[3] = {};
    for (const Day d : { Day{ 0, Soil::Grass }, Day{ 1, Soil::Water }, Day{ 2, Soil::Snow } }) {
        auto s = stage_scene();
        StoryRunner run; run.restart(*s, d.weather); run.run_to(*s, 9.5, 640, 360);
        for (const Soil k : { Soil::Grass, Soil::Water, Soil::Snow }) CHECK((s->fx.bursts_of(k) > 0) == (k == d.soil), "weather %d: %u of kind %d", d.weather, s->fx.bursts_of(k), static_cast<int>(k));
        run.run_to(*s, StoryMatch::kStart[StoryMatch::Offside] + StoryMatch::kPassAt - 0.02 + run.buffer.delay(), 640, 360); // a pass: drops from the boot in the wet, nothing on a dry day
        int near_ball = 0;
        for (int k = 0; k < 6; ++k) { run.step(*s, 1.0 / 60.0, 640, 360); for (int i = 0; i < TurfFx::kSlots; ++i) { const TurfFx::Particle& p = s->fx.slot(i); near_ball += s->fx.flying(i, s->seconds()) && std::hypot(p.x - 15.3f, p.y - 3.7f) < 1.4f; } }
        kicked[d.weather] = static_cast<uint32_t>(near_ball);
    }
    CHECK(kicked[1] > 0 && kicked[0] == 0, "at the pass %u drops in the rain, %u blades on a dry day", kicked[1], kicked[0]);

    { // from a standstill into a sprint: one tuft, and none while he goes on running
        auto s = stage_scene();
        World w = quiet_world();
        w.count = 1; w.men[0].uid = 42; w.men[0].role = FM3D_ROLE_ACTIVE; w.men[0].x = -20.0f;
        auto go = [&](float v, float seconds) { const uint32_t was = s->fx.bursts(); for (float t = 0.0f; t < seconds; t += 1.0f / 60.0f) { w.men[0].vx = v; w.men[0].x += v / 60.0f; w.time += 1.0 / 60.0; s->update(1.0f / 60.0f, w, 640, 360); w.cut = false; } return s->fx.bursts() - was; };
        go(0.0f, 1.0f);
        const uint32_t off = go(7.4f, 0.5f), on = go(7.4f, 2.5f), slow = (go(0.0f, 1.5f), go(2.0f, 1.0f));
        CHECK(off == 1 && on == 0 && slow == 0, "%u at the start, %u on the way, %u for a walk", off, on, slow);
    }
    { // the trail: behind a hard shot, never behind a pass, and gone as soon as somebody has the ball
        auto s = stage_scene();
        Gpu gpu; CHECK(gpu.init(false, false) && gpu.offscreen(640, 360) && s->upload(gpu));
        World w = quiet_world();
        auto roll = [&](float v, int pictures, int& ghosts, std::set<int>& phases) {
            w.ball = { -30.0f, 0.0f, 0.0f, v, 0.0f, 0.0f, -1, true }; w.cut = true; float most = 0.0f; ghosts = 0; int still_ = 0, was = -1;
            for (int k = 0; k < pictures; ++k) {
                w.ball.x += v / 60.0f; w.time += 1.0 / 60.0;
                s->update(1.0f / 60.0f, w, 640, 360); w.cut = false; s->draw(gpu, 640, 360);
                most = std::max(most, s->trail());
                int n = 0; for (const Inst& q : s->instances()) for (const AtlasRect& r : s->props.ghost) n += is_sprite(q, r);
                ghosts = std::max(ghosts, n);
                const int phase = static_cast<int>(s->ball.roll * static_cast<float>(kBallPhases)) % kBallPhases;
                still_ += phase == was; was = phase; phases.insert(phase);
            }
            return std::pair{ most, still_ };
        };
        int g8 = 0, g27 = 0; std::set<int> p2, p8, p27;
        const auto slow = roll(2.0f, 40, g8, p2), pass = roll(14.0f, 40, g8, p8), shot = roll(27.0f, 40, g27, p27);
        CHECK(slow.first == 0.0f && pass.first == 0.0f && g8 == 0 && shot.first > 0.9f && g27 >= 3 && g27 <= 4, "behind a pass %.2f and %d, behind a shot %.2f and %d", static_cast<double>(pass.first), g8, static_cast<double>(shot.first), g27);
        CHECK(p2.size() >= 5 && p8.size() >= 6 && p27.size() >= 4 && slow.second > pass.second && pass.second < 4 && shot.second < 4, "the ball turns: %zu, %zu and %zu faces; %d, %d and %d pictures without a change", p2.size(), p8.size(), p27.size(), slow.second, pass.second, shot.second);
        w.ball.vx = 0.0f;
        int left_ = 0; for (; left_ < 60 && s->trail() > 0.0f; ++left_) { w.time += 1.0 / 60.0; s->update(1.0f / 60.0f, w, 640, 360); }
        CHECK(left_ < 24, "the trail stays for %d pictures", left_);
    }
}

// -----------------------------------------------------------------------------
static void test_officials() { // a card in the referee's hand, his arm toward the centre, the flags of his assistants
    for (const bool red : { false, true }) {
        auto s = stage_scene();
        Gpu gpu; CHECK(gpu.init(false, false) && gpu.offscreen(960, 540) && s->upload(gpu));
        s->camera.base_zoom = 2;
        StoryRunner run; run.match.red = red; run.restart(*s, 0);
        int shown[2] = {}, far_ = 0, centre = 0, crooked = 0, up = 0, out = 0, idle = 0, flags = 0;
        while (run.t < 38.0) {
            run.step(*s, 1.0 / 60.0, 960, 540);
            const World& w = s->world();
            const Man *ref = nullptr, *line = nullptr; int ri = 0, li = 0;
            for (int i = 0; i < w.count; ++i) { if (w.men[i].side == FM3D_SIDE_REFEREE) { ref = &w.men[i]; ri = i; } if (w.men[i].side == FM3D_SIDE_LINESMAN) { line = &w.men[i]; li = i; } }
            if (!ref || !line) { ++idle; continue; }
            if (s->goal_age() > 0.7f && s->goal_age() < 6.6f && ref->act == ACT_POINT) { ++centre; crooked += std::fabs(wrap_pi(ref->aim - std::atan2(-ref->y, -ref->x))) > 0.02f || s->actor(ri).out().anim != A_POINT; }
            up += line->act == ACT_FLAG_UP && s->actor(li).out().anim == A_SIGNAL; out += line->act == ACT_FLAG_OUT && s->actor(li).out().anim == A_POINT;
            const bool looking = (run.t > 10.0 && run.t < 14.5) || line->act == ACT_FLAG_UP || line->act == ACT_FLAG_OUT;
            if (!looking || static_cast<int>(run.t * 60.0) % 3) continue;
            const Man& who = run.t < 15.0 ? *ref : *line;
            s->camera.place({ who.x * kPxX, who.y * kPxY });
            s->draw(gpu, 960, 540);
            const int z = s->camera.zoom(s->stadium, 960, 540);
            for (const Inst& q : s->instances()) {
                for (int c = 0; c < 2; ++c) if (is_sprite(q, s->props.card[c])) { ++shown[c]; far_ += std::hypot(static_cast<float>(q.x - 480), static_cast<float>(q.y - 270 + 30 * z)) > 22.0f * static_cast<float>(z); }
                for (int p = 1; p < 3; ++p) for (const AtlasRect& r : s->props.penny[p]) flags += is_sprite(q, r);
            }
        }
        CHECK(idle == 0 && shown[red] > 30 && shown[!red] == 0 && far_ == 0, "%d pictures with a yellow card, %d with a red one, %d of them not in his hand", shown[0], shown[1], far_);
        CHECK(centre > 90 && crooked == 0, "after the goal he points to the centre for %.1f s, %d pictures elsewhere", centre / 60.0, crooked);
        CHECK(up > 60 && out > 40 && flags > 30, "the flag is up for %.1f s and out for %.1f s, in %d pictures", up / 60.0, out / 60.0, flags);
        if (!red) std::printf("  a card for %.1f s, the arm to the centre for %.1f s, the flag up for %.1f s at the offside and out for %.1f s at the throw-in\n", shown[0] / 20.0, centre / 60.0, up / 60.0, out / 60.0);
    }
}

// -----------------------------------------------------------------------------
static void test_stands() { // cameras behind the goals: seldom, short, never many, and more of them after a goal
    auto s = stage_scene();
    Gpu gpu; CHECK(gpu.init(false, false) && gpu.offscreen(1280, 720) && s->upload(gpu));
    s->camera.mode = Camera::Wide; s->camera.base_zoom = 2;
    StoryRunner run; run.restart(*s, 3);
    int quiet = 0, calm = 0, party = 0, joy = 0, most = 0, elsewhere = 0, wrong_end = 0, longest = 0, wave = 0, seated = 0;
    std::map<std::pair<int, int>, int> on;
    const double goal = StoryMatch::kStart[StoryMatch::Penalty] + StoryMatch::kInAt;
    while (run.t < 40.0) {
        run.step(*s, 1.0 / 60.0, 1280, 720);
        s->draw(gpu, 1280, 720);
        const Stadium& st = s->stadium;
        const int  z = s->camera.zoom(st, 1280, 720), n = s->flashes();
        const bool after = s->goal_age() > 0.2f && s->goal_age() < 6.0f;
        most = std::max(most, n);
        if (after) { ++joy; party += n > 0; } else if (run.t < goal) { ++calm; quiet += n > 0; }
        std::map<std::pair<int, int>, int> now;
        for (const Inst& q : s->instances()) for (const AtlasRect& r : s->props.spark) if (is_sprite(q, r)) {
            const Vec2 c = s->camera.pos();
            const float x = static_cast<float>(q.x + q.w * z / 2 - 640) / static_cast<float>(z) + c.x, y = static_cast<float>(q.y + q.h * z / 2 - 360) / static_cast<float>(z) + c.y;
            elsewhere += std::fabs(x) < static_cast<float>(st.hl + 8) || std::fabs(y) > static_cast<float>(st.hw + 44);
            wrong_end += after && x < 0.0f;
            const std::pair<int, int> key{ iround(x / 4.0f), iround(y / 4.0f) };
            now[key] = on.count(key) ? on[key] + 1 : 1;
            longest = std::max(longest, now[key]);
        }
        on = now;
        if (std::fabs(run.t - goal - 2.6) < 0.008) for (size_t i = 0; i < st.seats.size(); ++i) { // the wave: half the ground later than the other half
            if (s->seat_palette(i) >= 24) continue;
            ++seated; wave += fan_frame(Scene::seat_number(i), s->seconds(), s->mood(0), static_cast<float>(st.seats[i].x), s->wave_front()).pose == 2;
        }
    }
    CHECK(quiet * 100 < calm * 6 && party * 100 > joy * 12 && party * 100 < joy * 80 && most >= 1 && most <= 3, "in %d of %d quiet pictures, in %d of %d after the goal, %d at once", quiet, calm, party, joy, most);
    CHECK(elsewhere == 0 && wrong_end == 0 && longest <= 8, "%d on the pitch or beside the stands, %d behind the other goal, the longest for %d pictures", elsewhere, wrong_end, longest);
    CHECK(seated > 500 && wave * 2 > seated, "%d of %d home supporters on their feet", wave, seated);
    std::printf("  cameras: %.1f %% of the time in play, %.0f %% in the six seconds after a goal, never more than %d at once\n", 100.0 * quiet / calm, 100.0 * party / joy, most);
}

// -----------------------------------------------------------------------------
static void test_micro() {
    auto drive = [](std::initializer_list<std::array<float, 3>> legs, std::vector<int>& seen, int& turns, uint8_t role = FM3D_ROLE_ACTIVE) { // vx, vy, seconds
        World w = lone_man(0, 0, role); Animator a; const auto first = *legs.begin(); w.men[0].vx = first[0]; w.men[0].vy = first[1]; a.reset(w.men[0]);
        w.ball.x = 60.0f; // far away
        for (const auto& l : legs) for (float t = 0.0f; t < l[2]; t += 1.0f / 120.0f) { w.men[0].vx = l[0]; w.men[0].vy = l[1]; const int now = run_man(a, w, 1.0f / 120.0f).anim; if (seen.empty() || seen.back() != now) seen.push_back(now); }
        turns = a.turns();
    };
    auto shows = [](const std::vector<int>& seen, int a) { return std::count(seen.begin(), seen.end(), a); };
    { std::vector<int> v; int n = 0; drive({ { 7.0f, 0, 1.2f }, { 0, 0, 1.2f } }, v, n); CHECK(shows(v, A_BRAKE) == 1 && n == 1 && v.back() == A_IDLE, "a full stop: %d", n); }
    { std::vector<int> v; int n = 0; drive({ { 7.0f, 0, 1.2f }, { -7.0f, 0, 1.2f } }, v, n); CHECK(shows(v, A_BRAKE) == 1 && n == 1 && (v.back() == A_SPRINT || v.back() == A_RUN), "back where he came from: %d", n); }
    { std::vector<int> v; int n = 0; drive({ { 6.5f, 0, 1.2f }, { 0, 6.5f, 1.0f } }, v, n); CHECK(shows(v, A_LEAN_R) == 1 && shows(v, A_LEAN_L) == 0 && n == 1, "round a corner to the right: %d", n); }
    { std::vector<int> v; int n = 0; drive({ { 6.5f, 0, 1.2f }, { 0, -6.5f, 1.0f } }, v, n); CHECK(shows(v, A_LEAN_L) == 1 && shows(v, A_LEAN_R) == 0 && n == 1, "to the left: %d", n); }
    { // a wide bend, a slowing jog and a walk are none; a zigzag five times a second is not five of them
        std::vector<int> v; int n = 0;
        World w = lone_man(6.5f, 0); Animator a; a.reset(w.men[0]); w.ball.x = 60.0f; run_man(a, w, 1.0f);
        for (int i = 0; i < 240; ++i) { const float h = static_cast<float>(i) / 240.0f * kPi * 0.6f; w.men[0].vx = 6.5f * std::cos(h); w.men[0].vy = 6.5f * std::sin(h); run_man(a, w, 1.0f / 120.0f); }
        for (int i = 0; i < 200; ++i) { w.men[0].vx *= 0.985f; w.men[0].vy *= 0.985f; run_man(a, w, 1.0f / 120.0f); }
        CHECK(a.turns() == 0, "%d in a wide bend that ends in a jog", a.turns());
        drive({ { 2.0f, 0, 1.0f }, { -2.0f, 0, 1.0f }, { 0, 2.0f, 1.0f } }, v, n); CHECK(n == 0, "%d at a walk", n);
        World z = lone_man(6.0f, 0); Animator b; b.reset(z.men[0]); z.ball.x = 60.0f; run_man(b, z, 1.0f);
        for (int i = 0; i < 360; ++i) { z.men[0].vy = (i / 24) & 1 ? 5.0f : -5.0f; run_man(b, z, 1.0f / 120.0f); }
        CHECK(b.turns() <= 5, "%d in three seconds of zigzag", b.turns());
    }
    // The story: a shot against the post, and a full back who is brought down.
    auto s = stage_scene();
    StoryRunner run; run.restart(*s, 0);
    int hands = 0, mates = 0, falls = 0, keepers = 0, last = -1, jumps = 0; float moved = 0.0f; std::set<int> poses;
    while (run.t < StoryMatch::kLoop - 0.1) {
        run.step(*s, 1.0 / 60.0, 640, 360);
        const World& w = s->world();
        for (int i = 0; i < w.count; ++i) {
            const AnimOut& o = s->actor(i).out();
            if (o.anim == A_HEADHOLD && run.t > StoryMatch::kStart[StoryMatch::Chances] && run.t < StoryMatch::kStart[StoryMatch::Chances] + 4.0) { (i == 10 ? hands : mates) += 1; keepers += w.men[i].keeper() || w.men[i].side == 1; }
            if (o.anim == A_FALL && run.t > StoryMatch::kStart[StoryMatch::Cross]) { ++falls; keepers += i != ScriptedMatch::kAway + 2; jumps += o.frame < last || o.frame > last + 1; last = o.frame; poses.insert(o.frame); }
            moved = std::max(moved, std::hypot(w.men[i].x - run.world.men[i].x, w.men[i].y - run.world.men[i].y) * (w.men[i].act == ACT_FALL || w.men[i].act == ACT_HEAD ? 1.0f : 0.0f));
        }
    }
    CHECK(hands > 70 && hands < 110 && keepers == 0, "he holds his head for %.1f s, his mates for %.1f s; %d who should not", hands / 60.0, mates / 60.0, keepers);
    CHECK(falls > 55 && falls < 80 && poses.size() == 7 && jumps == 0 && s->drama.falls == 2, "on the ground and up again in %.1f s, %zu poses, %d jumps, %d falls in all", falls / 60.0, poses.size(), jumps, s->drama.falls);
    CHECK(moved < 0.001f, "nobody is moved for it: %.3f m", static_cast<double>(moved));
    { // an attack with a tackle that comes too late: nobody falls; after the goal nobody holds his head for a miss
        DemoRunner demo; demo.restart(*s, 0); demo.run_to(*s, 14.8, 640, 360);
        CHECK(s->drama.falls == 0 && s->drama.sighs == 0, "%d falls, %d", s->drama.falls, s->drama.sighs);
    }
}

// -----------------------------------------------------------------------------
static void test_zoom() {
    struct Screen { int w, h, own, low, high; };
    for (const Screen v : { Screen{ 1366, 768, 2, 1, 6 }, Screen{ 1920, 1080, 3, 2, 8 }, Screen{ 2560, 1440, 4, 2, 8 }, Screen{ 1026, 741, 2, 1, 5 } }) {
        auto s = stage_scene(true); s->options.snap = true;
        Gpu gpu; CHECK(gpu.init(false, false) && gpu.offscreen(v.w, v.h) && s->upload(gpu));
        Camera& c = s->camera;
        c.base_zoom = Camera::natural_zoom(v.h);
        DemoRunner run; run.restart(*s, 0); run.run_to(*s, 2.6, v.w, v.h);
        const Stadium& st = s->stadium;
        auto at = [&] { return c.zoom(st, v.w, v.h); };
        auto turn = [&](int by) { return c.turn(by, st, v.w, v.h); };
        // One notch, one step; at either end it stops, and a wheel that was turned too far need not be turned back.
        CHECK(at() == v.own && c.lowest(st, v.w, v.h) == v.low && c.highest(st, v.w, v.h) == v.high, "%dx%d: %d, from %d to %d", v.w, v.h, at(), c.lowest(st, v.w, v.h), c.highest(st, v.w, v.h));
        int steps = 0, uneven = 0;
        for (int was = at(); turn(1); was = at()) { ++steps; uneven += at() != was + 1; }
        for (int i = 0; i < 5; ++i) CHECK(!turn(1));
        CHECK(at() == v.high && steps == v.high - v.own && uneven == 0 && turn(-1) && at() == v.high - 1, "%d steps up to %d", steps, at());
        for (int i = 0; i < 12; ++i) turn(-1);
        CHECK(at() == v.low && v.w / v.low >= 2 * st.hl && v.h / v.low >= 2 * st.hw, "the whole pitch fits at %dx", at());
        CHECK(turn(1) && at() == v.low + 1 && (turn(0), at() == v.own) && c.steps == 0 && !turn(0), "0 goes back to %dx", at());
        // Wherever the ball lies, at every zoom: sharp pixels, no look behind the stands, the ball in the picture, the same lettering.
        auto hud = [&] { std::vector<Inst> h; for (const Inst& q : s->instances()) if (!(q.flags & IF_WORLD)) h.push_back(q); return h; };
        s->draw(gpu, v.w, v.h);
        const std::vector<Inst> board = hud();
        int blurred = 0, dark = 0, lost = 0, other = 0, pictures = 0;
        for (int z = v.low; z <= v.high; ++z) {
            c.steps = z - v.own;
            for (int k = 0; k < 9; ++k) {
                World w = s->world(); w.ball = { static_cast<float>(k % 3 - 1) * 52.0f, static_cast<float>(k / 3 - 1) * 33.5f, 0.0f, 0, 0, 0, -1, true }; w.next_touch = {}; w.next_catch = {};
                for (int i = 0; i < 150; ++i) { w.time += 1.0 / 60.0; s->update(1.0f / 60.0f, w, v.w, v.h); }
                CHECK(at() == z && !c.gliding(), "%dx instead of %dx", at(), z);
                const float hw = static_cast<float>(v.w) * 0.5f / static_cast<float>(z), hh = static_cast<float>(v.h) * 0.5f / static_cast<float>(z); const Vec2 p = c.pos();
                dark += p.x - hw < static_cast<float>(st.x0) - 1.0f || p.x + hw > static_cast<float>(st.right()) + 1.0f || p.y - hh < static_cast<float>(st.y0) - 1.0f || p.y + hh > static_cast<float>(st.bottom()) + 1.0f;
                const Vec2 b = to_art(w.ball.x, w.ball.y);
                lost += std::fabs(b.x - p.x) > hw - 4.0f || std::fabs(b.y - p.y) > hh - 4.0f;
                s->draw(gpu, v.w, v.h);
                const std::vector<Inst> now = hud();
                other += now.size() != board.size();
                for (size_t i = 0; i < std::min(now.size(), board.size()); ++i) other += now[i].x != board[i].x || now[i].y != board[i].y || now[i].w != board[i].w || now[i].zoom != board[i].zoom;
                if (k != 4 && k != 0) continue;
                s->options.show_hud = false; s->draw(gpu, v.w, v.h); s->options.show_hud = true;
                ImageRgba img; CHECK(gpu.read_back(img)); ++pictures;
                for (int y = (v.h / 2) % z; y + z <= v.h; y += z) for (int x = (v.w / 2) % z; x + z <= v.w; x += z) { const uint32_t q = img.px[img.at(x, y)]; for (int j = 0; j < z * z; ++j) if (img.px[img.at(x + j % z, y + j / z)] != q) { ++blurred; break; } }
            }
        }
        CHECK(blurred == 0 && dark == 0 && lost == 0 && other == 0, "%dx%d: %d uneven blocks in %d pictures, %d times behind the stands, %d times without the ball, %d changes of the scoreboard", v.w, v.h, blurred, pictures, dark, lost, other);
        // From one whole zoom to the next: smoothly, within a third of a second, never past it, and the picture stays covered.
        c.steps = 0; run.restart(*s, 0); run.run_to(*s, 3.4, v.w, v.h);
        for (const int by : { 1, -1, -1 }) {
            turn(by);
            float was = 0.0f; int frames = 0, back = 0, bare = 0, late = 0;
            for (int i = 0; i < 40; ++i) {
                run.step(*s, 1.0 / 60.0, v.w, v.h);
                const float now = c.scale() * static_cast<float>(at());
                if (i) back += by > 0 ? now < was - 1.0e-4f : now > was + 1.0e-4f;
                was = now; frames += c.gliding(); late = c.gliding() ? i : late;
                const Vec2 p = c.pos(); const float hw = static_cast<float>(v.w) * 0.5f / now, hh = static_cast<float>(v.h) * 0.5f / now;
                bare += p.x - hw < static_cast<float>(st.x0) - 1.5f || p.x + hw > static_cast<float>(st.right()) + 1.5f || p.y - hh < static_cast<float>(st.y0) - 1.5f || p.y + hh > static_cast<float>(st.bottom()) + 1.5f;
                s->draw(gpu, v.w, v.h);
                CHECK(s->sprites() < Gpu::kMaxSprites);
            }
            CHECK(frames >= 5 && late < 22 && back == 0 && bare == 0 && !c.gliding(), "%d pictures on the way, still under way in the %dth, %d steps back, %d with an empty edge", frames, late, back, bare);
        }
        // As near as it gets the ball does not run out of the picture.
        c.steps = v.high - v.own; run.restart(*s, 0);
        int in = 0, all = 0;
        while (run.t < 8.0) { run.step(*s, 1.0 / 60.0, v.w, v.h); if (run.t < 0.5) continue; ++all; const Vec2 b = to_art(s->ball.x, s->ball.y, s->ball.z), p = c.pos(); in += std::fabs(b.x - p.x) < static_cast<float>(v.w) * 0.5f / static_cast<float>(v.high) && std::fabs(b.y - p.y) < static_cast<float>(v.h) * 0.5f / static_cast<float>(v.high); }
        CHECK(in * 100 >= all * 93, "%dx%d at %dx: the ball is there in %d of %d pictures", v.w, v.h, v.high, in, all);
        std::printf("  %dx%d: %dx, the wheel goes from %dx to %dx; ball in the picture at %dx for %.0f %% of an attack\n", v.w, v.h, v.own, v.low, v.high, v.high, 100.0 * in / all);
    }
}

// -----------------------------------------------------------------------------
// A database in the layout of the game's own, with clubs that do not exist.
struct DbFile {
    std::vector<uint8_t> b;
    template <class T> void num(T v) { const uint8_t* p = reinterpret_cast<const uint8_t*>(&v); b.insert(b.end(), p, p + sizeof(T)); }
    void raw(size_t n) { b.insert(b.end(), n, uint8_t{ 0x5A }); }
    void text(const wchar_t* s) { const int32_t n = static_cast<int32_t>(std::wcslen(s)); num(n); if (n) { const uint8_t* p = reinterpret_cast<const uint8_t*>(s); b.insert(b.end(), p, p + n * 2); num<int16_t>(0); } }
    void list(int n, size_t size) { num(static_cast<int8_t>(n)); if (n > 0) raw(static_cast<size_t>(n) * size); }
    void list16(int n, size_t size) { num(static_cast<int16_t>(n)); if (n > 0) raw(static_cast<size_t>(n) * size); }
    bool save(const std::wstring& path, size_t most = ~size_t{ 0 }) const { return write_file(path, b.data(), std::min(b.size(), most)); }
};
struct MadeUp { uint32_t uid, nation; uint16_t year; const wchar_t *name, *full, *nick1, *nick2, *own; }; // own: the nickname of the database itself
static constexpr MadeUp kMadeUp[] = {
    { 11, 1, 1912, L"Löwenbrück", L"SV Löwenbrück von 1912", L"Die Löwen", L"", L"Lions" },
    { 12, 2, 0, L"Žďárské Pole", L"FK Žďárské Pole", L"", L"", L"" },
    { 13, 3, 1849, L"Old Harbour", L"Old Harbour FC", L"", L"", L"The Gulls" },
    { 14, 3, 2027, L"Novatown", L"Novatown City", L"", L"The Newcomers", L"" },
    { 15, 1, 1901, L"United", L"United of the North", L"The Reds", L"", L"" },
    { 16, 4, 1933, L"United", L"United of the South", L"The Blues", L"", L"" },
    { 17, 3, 1888, L"Kingsport Rovers Athletic Union", L"Kingsport Rovers Athletic Union", L"", L"", L"" },
    { 18, 5, 1950, L"Łódź Ćma", L"KS Łódź Ćma", L"Żółci i Śmiali od zawsze i na zawsze razem", L"Ćmy", L"" },
    { 19, 6, 2026, L"Sønderstrøm Ængø", L"Sønderstrøm Ængø BK", L"", L"", L"" },
    { 20, 6, 1850, L"Harbour", L"Harbour", L"", L"", L"" },
};
static void write_made_up(const std::wstring& dir) {
    DbFile s;
    s.raw(9); s.num<int32_t>(1); s.raw(21); s.num<int8_t>(2); s.num<uint8_t>(1); s.raw(80); s.num<uint8_t>(0);
    s.num<int32_t>(2); s.num<uint8_t>(0); s.raw(78 + 8); s.num<uint8_t>(1);
    s.num<int32_t>(1); s.num<uint8_t>(0); s.raw(18); s.text(L"Somewhere"); s.raw(16);
    s.num<int32_t>(static_cast<int32_t>(std::size(kMadeUp)) + 1);
    int k = 0;
    for (const MadeUp& c : kMadeUp) {
        if (k == 3) s.num<uint8_t>(1); // an empty record in between
        s.num<uint8_t>(0); s.num(c.nation); s.raw(1); s.text(c.own); s.raw(1); s.text(L""); s.raw(2); s.num(c.year); s.raw(4);
        s.raw(25); s.list(k % 3, 4); s.list(-1, 4);
        if (k % 3 == 0) { s.num<int8_t>(0); s.raw(13); } else if (k % 3 == 1) { s.num<int8_t>(1); s.raw(22 * 4 + 2 + 8 * 4 + 4 * 96 + 28 + 4); s.list(1, 96); s.list(2, 20); s.raw(17); } else s.num<int8_t>(2);
        s.num<int32_t>(k & 1); if (k & 1) s.raw(13);
        s.list16(k, 4);
        s.num<int16_t>(15);
        for (int kind = 0; kind < 15; ++kind) { // every kind of shirt and what else there is
            s.num(static_cast<uint8_t>(kind == 2 ? 1 : kind));
            static constexpr int size[15] = { 5, 1, 1, 0, 16, 10, 15, 12, 1, 12, 13, 1, 12, 5, 5 };
            if (kind == 3) { s.num<uint8_t>(1); s.list(2, 4); s.raw(4); } else s.raw(static_cast<size_t>(size[kind]));
            if (kind == 9) for (int i = 0; i < 4; ++i) s.text(i & 1 ? L"" : L"Shirts & Co");
        }
        s.list(2, 6); s.raw(18); s.list16(1, 4); s.list(0, 5); s.list(3, 5);
        s.num<uint8_t>(k & 1); if (k & 1) { s.raw(10); s.list(1, 4); }
        s.raw(18);
        s.raw(3); s.text(c.name); s.text(L"abc"); s.list(3, 7); s.list(1, 4); s.list(1, 8); s.list16(2, 12); s.raw(17); s.list(1, 11);
        s.num<int32_t>(k); s.num(c.uid);
        ++k;
    }
    s.raw(4096);
    CHECK(s.save(dir + L"server_db.dat"));
    DbFile l;
    l.raw(9); l.num<uint8_t>(3);
    const size_t toc = l.b.size(); l.raw(24);
    int n = 0;
    for (const int32_t id : { 32, 8, 21 }) {
        const int32_t at = static_cast<int32_t>(l.b.size());
        std::memcpy(&l.b[toc + static_cast<size_t>(n) * 8], &id, 4); std::memcpy(&l.b[toc + static_cast<size_t>(n) * 8 + 4], &at, 4); ++n;
        l.raw(9); l.num<int32_t>(1); l.num<uint32_t>(5); l.text(L"Cup"); l.raw(1); l.text(L""); l.raw(1);
        l.num<int32_t>(static_cast<int32_t>(std::size(kMadeUp)));
        for (const MadeUp& c : kMadeUp) { l.num(c.uid); l.text(c.full); l.raw(1); l.text(id == 21 && c.uid == 11 ? L"Лёвенбрюк" : c.name); l.raw(1); l.text(L"ABC"); l.raw(1); l.text(id == 8 ? c.nick1 : L"elsewhere"); l.raw(1); l.text(id == 8 ? c.nick2 : L""); }
        l.raw(200);
    }
    CHECK(l.save(dir + L"lang_db.dat"));
}
static const uint16_t* u16(const wchar_t* s) { static thread_local uint16_t kept_[4][24]; static thread_local int n = 0; uint16_t* p = kept_[n = (n + 1) & 3]; std::fill(p, p + 24, uint16_t{ 0 }); for (int i = 0; i < 23 && s[i]; ++i) p[i] = static_cast<uint16_t>(s[i]); return p; }
static Line on_cloth(const wchar_t* s) { return cloth_text(reinterpret_cast<const uint16_t*>(s)); }

// Everything that is written on the stands of this ground.
struct Written { int banners = 0, years = 0, over = 0, torn = 0; std::set<std::string> home, away; };
static Written read_stands(const Stadium& st) {
    Written r;
    for (const Stadium::Banner& b : st.banners) {
        ++r.banners;
        const char* t = b.words.data();
        (b.away ? r.away : r.home).insert(t);
        r.years += std::strncmp(t, "EST", 3) == 0;
        const int w = cloth_width(t), x = b.x + (b.w - w) / 2, y = b.y + (b.h - 7) / 2;
        r.over += w > b.w - 8 || x < b.x + 3 || x + w > b.x + b.w - 3 || y < b.y + 1 || y + 7 > b.y + b.h;
        std::set<std::pair<int, int>> ink; // every pixel of the letters is on the cloth, and nothing else is
        draw_cloth(t, x, y, [&](int px_, int py_) { ink.insert({ px_, py_ }); });
        for (int j = b.y; j < b.y + b.h; ++j) for (int i = b.x + 2; i < b.x + b.w - 2; ++i) {
            const uint8_t v = st.map.get(i - st.x0, j - st.y0), cloth = v >= BG_FOLD0 && v <= BG_FOLD_LAST ? static_cast<uint8_t>(v - BG_FOLD0) : static_cast<uint8_t>(v - BG_CLOTH0);
            r.torn += cloth != (b.away ? 2 : 0) + (ink.count({ i, j }) ? 1 : 0);
        }
        for (const auto& p : ink) r.over += p.first < b.x + 2 || p.first >= b.x + b.w - 2 || p.second < b.y || p.second >= b.y + b.h;
    }
    return r;
}

static void test_clubs() {
    const std::wstring dir = L"build\\tmp\\made_up_db\\";
    CreateDirectoryW(L"build\\tmp", nullptr); CreateDirectoryW(dir.c_str(), nullptr);
    write_made_up(dir);
    ClubBook book;
    CHECK(book.open(dir) && book.size() == std::size(kMadeUp), "%zu clubs", book.size());
    ClubFacts f[2];
    auto ask = [&](const wchar_t* h, const wchar_t* a) { return book.find(u16(h), u16(a), f); };
    // The year and the nickname, first that of the language, then that of the database; letters with everything that belongs to them.
    CHECK(ask(L"Löwenbrück", L"Žďárské Pole") && f[0].uid == 11 && f[0].year == 1912 && f[0].nick == on_cloth(L"Die Löwen") && f[0].name == on_cloth(L"LÖWENBRÜCK"), "%u %d %s", f[0].uid, f[0].year, f[0].nick.c_str());
    CHECK(f[1].uid == 12 && f[1].year == 0 && f[1].nick.empty() && f[1].name == on_cloth(L"ŽĎÁRSKÉ POLE"), "%u %d", f[1].uid, f[1].year);
    CHECK(ask(L"Old Harbour", L"Novatown") && f[0].year == 0 && f[0].nick == Line("THE GULLS") && f[1].year == 0 && f[1].nick == Line("THE NEWCOMERS"), "1849 and 2027 are no years: %d %d", f[0].year, f[1].year);
    CHECK(ask(L"Harbour", L"Sønderstrøm Ængø") && f[0].year == 1850 && f[1].year == 2026 && f[1].name == on_cloth(L"SØNDERSTRØM AENGØ"), "%d %d", f[0].year, f[1].year);
    CHECK(ask(L"Łódź Ćma", L"Harbour") && f[0].nick == on_cloth(L"ĆMY"), "half a nickname is none: %s", f[0].nick.c_str());
    // Two clubs with one name: the country of the other side decides, or nobody does.
    CHECK(ask(L"United", L"Löwenbrück") && f[0].uid == 15 && f[0].year == 1901 && ask(L"Old Harbour", L"United") && f[1].uid == 0 && f[1].year == 0 && f[1].name == Line("UNITED") && ask(L"United", L"United") && !f[0].uid && !f[1].uid, "%u %u", f[0].uid, f[1].uid);
    // The telemetry has room for 23 letters.
    CHECK(ask(L"Kingsport Rovers Athletic Union", L"Harbour") && f[0].uid == 17 && f[0].year == 1888 && cloth_fit(f[0].name, kNameRoom) == Line("KINGSPORT ROVERS"), "%s", cloth_fit(f[0].name, kNameRoom).c_str());
    // Not a file is opened for it, not a byte asked for.
    const uint16_t* h = u16(L"Löwenbrück"); const uint16_t* a = u16(L"United");
    const uint64_t r0 = file_reads();
    const long long news = news_of([&] { for (int i = 0; i < 3000; ++i) book.find(h, a, f); });
    CHECK(news == 0 && file_reads() == r0, "%lld allocations, %llu reads", news, static_cast<unsigned long long>(file_reads() - r0));
    // Nobody knows it: the other languages are asked, beside the picture, and once.
    auto wait = [&] { for (int i = 0; i < 600; ++i) { if (book.answered(f)) return true; Sleep(5); } return false; };
    CHECK(!ask(L"Лёвенбрюк", L"Harbour")); book.ask(u16(L"Лёвенбрюк"), u16(L"Harbour"));
    CHECK(wait() && f[0].uid == 11 && f[0].year == 1912 && f[0].name == on_cloth(L"ЛЁВЕНБРЮК") && f[1].year == 1850 && !book.answered(f), "%u %d", f[0].uid, f[0].year);
    CHECK(!ask(L"Nowhere", L"Harbour")); book.ask(u16(L"Nowhere"), u16(L"Harbour"));
    CHECK(wait() && f[0].uid == 0 && f[0].year == 0 && f[0].name == Line("NOWHERE"));
    book.ask(u16(L"Лёвенбрюк"), u16(L"Harbour")); book.drop(); Sleep(20); CHECK(!book.answered(f), "an answer for a match that is over");

    // Files that end too early, or are something else: no words, no harm.
    const std::wstring bad = L"build\\tmp\\made_up_db_bad\\"; CreateDirectoryW(bad.c_str(), nullptr);
    const std::vector<uint8_t> server = whole_file(dir + L"server_db.dat"), lang = whole_file(dir + L"lang_db.dat"); CHECK(server.size() > 5000 && lang.size() > 1000);
    int opened = 0;
    for (size_t k = 0; k < 40; ++k) {
        std::vector<uint8_t> x = server, y = lang;
        if (k < 14) x.resize(x.size() * k / 16); else if (k < 28) y.resize(y.size() * (k - 14) / 32); else { Rng r(static_cast<uint32_t>(k)); for (int i = 0; i < 400; ++i) x[static_cast<size_t>(r.below(static_cast<int>(x.size())))] = static_cast<uint8_t>(r.below(256)); }
        write_file(bad + L"server_db.dat", x.data(), x.size()); write_file(bad + L"lang_db.dat", y.data(), y.size());
        ClubBook b; opened += b.open(bad); b.find(u16(L"Harbour"), u16(L"United"), f);
        if (b.size()) for (int s = 0; s < 2; ++s) CHECK(f[s].year == 0 || (f[s].year >= 1850 && f[s].year <= 2026));
    }
    CHECK(opened < 12, "%d of 40 spoilt databases were believed", opened);
    CHECK(!book.open(L"build\\tmp\\no such folder\\") && book.size() == 0 && book.open(dir));

    // On the stands, in the picture of a match.
    auto s = stage_scene(); s->options.in_game = true; s->clubs = &book;
    auto e = std::make_unique<Px25Extra>(sample_extra(sample_ground(52000, 3, 7, 2, 11), false)); s->extra = e.get();
    auto match = [&](const wchar_t* home, const wchar_t* away, double until = 3.0) {
        std::memcpy(e->home_name, u16(home), 46); std::memcpy(e->away_name, u16(away), 46);
        StoryRunner run; run.restart(*s, 0); run.run_to(*s, until, 1026, 741);
        return read_stands(s->stadium);
    };
    int builds = s->stadium_builds();
    Written w = match(L"Löwenbrück", L"Łódź Ćma", 20.0);
    CHECK(s->stadium_builds() == builds + 1, "%d grounds were built for one match", s->stadium_builds() - builds);
    CHECK(w.home.count(on_cloth(L"DIE LÖWEN").str()) && w.home.count("EST. 1912") && w.home.count(on_cloth(L"LÖWENBRÜCK").str()) && w.away.count(on_cloth(L"ĆMY").str()) && w.over == 0 && w.torn == 0, "%d banners, %d letters over the edge, %d stray pixels", w.banners, w.over, w.torn);
    w = match(L"Žďárské Pole", L"Harbour");
    CHECK(w.home.count(on_cloth(L"ŽĎÁRSKÉ POLE").str()) && w.over == 0 && w.torn == 0 && std::none_of(w.home.begin(), w.home.end(), [](const std::string& t) { return t.find("EST") != std::string::npos || t.find("19") != std::string::npos; }), "no year is known, and none is written");
    w = match(L"Old Harbour", L"Novatown"); CHECK(w.years == 0 && w.home.count("THE GULLS") && w.over == 0 && w.torn == 0, "%d years", w.years);
    w = match(L"Лёвенбрюк", L"Harbour", 0.5); for (int i = 0; i < 200 && s->cloth(0).year == 0; ++i) { Sleep(5); w = match(L"Лёвенбрюк", L"Harbour", 0.2); } w = match(L"Лёвенбрюк", L"Harbour", 3.0);
    CHECK(s->cloth(0).year == 1912 && w.home.count("EST. 1912") && w.over == 0 && w.torn == 0, "found under its other name: %d", s->cloth(0).year);
    { // two national teams, and a club that happens to be called like one of them
        World c = quiet_world(); c.count = 22;
        for (int i = 0; i < 22; ++i) { c.men[i] = Man{}; c.men[i].uid = 900u + static_cast<uint32_t>(i); c.men[i].side = i < 11 ? 0 : 1; c.men[i].role = FM3D_ROLE_ACTIVE; c.men[i].nation = i < 11 ? 70u : 71u; }
        std::memcpy(e->home_name, u16(L"Harbour"), 46); std::memcpy(e->away_name, u16(L"Löwenbrück"), 46);
        s->reset(); s->update(1.0f / 60.0f, c, 1026, 741);
        CHECK(s->cloth(0).year == 0 && !s->cloth(1).nick[0] && std::strcmp(s->cloth(0).name.data(), "HARBOUR") == 0, "%d", s->cloth(0).year);
        std::memcpy(e->home_name, u16(L"Old Harbour"), 46); c.men[3].nation = 71u; s->update(1.0f / 60.0f, c, 1026, 741);
        CHECK(s->cloth(1).year == 1912, "a foreigner among them: a club after all");
    }
    { // without the game's database: the names, and no year of anybody else's
        auto q = stage_scene(true); StoryRunner run; run.restart(*q, 0); run.run_to(*q, 1.0, 1280, 720);
        const Written t = read_stands(q->stadium);
        CHECK(t.years == 0 && t.home.count("PIXELTON") && t.over == 0 && t.torn == 0 && t.banners > 8, "%d banners, %d years", t.banners, t.years);
    }

    // The player's own database, if the runner says where it is: real clubs, with a nickname, without one, without a year.
    wchar_t folder[MAX_PATH] = {};
    if (!GetEnvironmentVariableW(L"PX25_DB", folder, MAX_PATH)) { std::printf("  no database of the game here: only made-up clubs were looked at\n"); return; }
    const double t0 = now_seconds();
    const bool   ok = book.open(std::wstring(folder) + L"\\");
    const double ms = (now_seconds() - t0) * 1000.0;
    CHECK(ok && book.size() > 5000, "%zu clubs", book.size());
    if (!ok) return;
    struct Real { const wchar_t* name; uint32_t uid; int year; const wchar_t* nick; };
    static constexpr Real kReal[] = { { L"Alessandria", 1102, 1912, L"Grigi" }, { L"Almansa", 814943, 1992, L"Azulones" }, { L"Brighton & Hove Albion", 618, 1901, L"The Seagulls" }, { L"FC Barcelona", 1708, 1899, L"Los culés" }, { L"Juventus", 1139, 1897, L"Bianconeri" },
                                      { L"Slovácko", 131289, 2000, L"Modrobílí" }, { L"Śląsk Wrocław", 1300885, 1947, L"Wojskowi" }, { L"Beşiktaş", 1866, 1903, L"Kara Kartallar" }, { L"VfB Mödling", 161, 1911, L"" }, { L"Apolonia", 58, 0, L"Bardhegjelberit" }, { L"Admira Vienna", 147, 0, L"" } };
    int right = 0, with = 0, bare = 0, yearless = 0;
    std::string seen;
    for (const Real& c : kReal) {
        w = match(c.name, L"Alessandria", 0.4);
        const ClubCloth& cloth = s->cloth(0);
        const Line name = cloth_fit(on_cloth(c.name), kNameRoom), nick = on_cloth(c.nick);
        char est[16]; std::snprintf(est, sizeof(est), "EST. %d", c.year);
        const bool good = cloth.year == c.year && nick == Line(cloth.nick.data()) && name == Line(cloth.name.data()) && w.home.count(name.str()) && (c.year ? w.home.count(est) != 0 : std::none_of(w.home.begin(), w.home.end(), [](const std::string& t) { return t.rfind("EST", 0) == 0; })) && (nick.empty() || w.home.count(nick.str())) && w.over == 0 && w.torn == 0;
        CHECK(good, "club %u: %d %s, %d over the edge, %d stray pixels", c.uid, cloth.year, cloth.nick.data(), w.over, w.torn);
        right += good; with += !nick.empty(); bare += nick.empty(); yearless += c.year == 0;
        seen += (seen.empty() ? "" : ", ") + narrow(c.name) + " " + (c.year ? std::to_string(c.year) : "-");
    }
    std::printf("  %zu real clubs in %.0f ms, %zu KB: %d of %zu looked at are right, %d with a nickname, %d without, %d without a year\n  %s\n", book.size(), ms, book.bytes() / 1024, right, std::size(kReal), with, bare, yearless, seen.c_str());
}

// -----------------------------------------------------------------------------
// A corner: fourteen men and a keeper on fifty square metres, and the restless numbers of the game.
static World corner_box(float t, uint32_t seed, bool noisy) {
    World w = quiet_world();
    w.time = 10.0 + static_cast<double>(t); w.count = 16;
    Rng fixed(seed);
    static thread_local uint32_t shaken = 1;
    for (int i = 0; i < w.count; ++i) {
        Man& m = w.men[i];
        m = Man{};
        m.uid = 5000u + static_cast<uint32_t>(i * 37 % 16); m.side = i < 7 ? 0 : (i < 15 ? 1 : 0); m.role = FM3D_ROLE_ACTIVE; m.number = static_cast<uint8_t>(i + 2); m.nation = 765;
        m.kit_shirt = m.kit_socks = m.side ? 0x2F63C9FFu : 0xD8262AFFu; m.kit_trim = 0xF8F6F0FFu; m.kit_shorts = m.side ? 0xF4F1E6FFu : 0x26242EFFu; m.kit_number = 0xF8F6F0FFu;
        const float x = 44.5f + 5.2f * hash01(fixed.next()), y = -3.4f + 6.4f * hash01(fixed.next()), w1 = 0.5f + hash01(fixed.next()), p1 = 6.0f * hash01(fixed.next());
        m.x = x + 0.55f * std::sin(w1 * t + p1); m.y = y + 0.45f * std::cos(w1 * 0.8f * t + p1);
        m.vx = 0.55f * w1 * std::cos(w1 * t + p1); m.vy = -0.45f * w1 * 0.8f * std::sin(w1 * 0.8f * t + p1);
        if (noisy) { m.x += 0.03f * (hash01(shaken = mix32(shaken + 1u)) - 0.5f); m.y += 0.03f * (hash01(shaken = mix32(shaken + 1u)) - 0.5f); }
        m.facing = kPi * 0.5f;
    }
    Man& k = w.men[14]; k.role = FM3D_ROLE_ACTIVE | FM3D_ROLE_GK; k.x = 51.6f; k.y = 0.2f; k.vx = k.vy = 0.0f; k.kit_shirt = 0xF4C321FFu;
    Man& c = w.men[15]; c.x = 52.3f; c.y = -33.6f; c.vx = c.vy = 0.0f;
    w.ball = { 52.2f, -33.75f, 0.0f, 0, 0, 0, -1, true };
    return w;
}

static void test_crowding() {
    float most_x = 0.0f, most_y = 0.0f, step = 0.0f, still_ = 0.0f, bound = 0.0f; int wrong = 0, flips = 0, crossed = 0, back = 0, pictures = 0, moved = 0; double before = 0.0, after = 0.0;
    for (const uint32_t seed : { 3u, 8u, 21u, 34u }) {
        auto s = stage_scene();
        Gpu gpu; CHECK(gpu.init(false, false) && gpu.offscreen(1280, 720) && s->upload(gpu));
        s->camera.base_zoom = 3;
        std::map<std::pair<uint32_t, uint32_t>, std::pair<bool, int>> order; // who is before whom, and since when
        std::map<std::pair<uint32_t, uint32_t>, float> apart;
        Vec2 last[kMaxMen] = {};
        const int in_box = 14;
        for (int k = 0; k < 900; ++k) { // fifteen seconds
            const World w = corner_box(static_cast<float>(k) / 60.0f, seed, true);
            s->update(1.0f / 60.0f, w, 1280, 720); s->draw(gpu, 1280, 720);
            ++pictures;
            for (int i = 0; i < w.count; ++i) {
                const Vec2 o = s->aside(i);
                most_x = std::max(most_x, std::fabs(o.x)); most_y = std::max(most_y, std::fabs(o.y));
                if (k > 60) step = std::max(step, (o - last[i]).len());
                last[i] = o;
                moved += i != 15 && (s->world().men[i].x != w.men[i].x || s->world().men[i].y != w.men[i].y); // whoever takes the corner steps back from the ball
            }
            bound = std::max(bound, std::max(s->aside(14).len(), s->aside(15).len()));
            // How much of the men's heads and shoulders lies on somebody else's, with and without the step aside.
            if (k > 60 && k % 10 == 0) for (int i = 0; i < in_box; ++i) for (int j = i + 1; j < in_box; ++j) {
                auto cover = [&](Vec2 a, Vec2 b) { return static_cast<double>(std::max(0.0f, 14.0f - std::fabs(a.x - b.x)) * std::max(0.0f, 14.0f - std::fabs(a.y - b.y))); };
                before += cover(to_art(w.men[i].x, w.men[i].y), to_art(w.men[j].x, w.men[j].y)); after += cover(s->spot(i), s->spot(j));
            }
            // From far to near, strictly: whoever stands a pixel nearer is drawn later. And whoever was before the other stays
            // there until he has really gone past him.
            int n = 0; const Scene::Item* d = s->drawn(n);
            CHECK(n == w.count + 1, "%d of %d", n, w.count + 1);
            for (int a = 0; a < n; ++a) for (int b = a + 1; b < n; ++b) {
                if (d[a].kind || d[b].kind) continue;
                const float ya = s->spot(d[a].index).y, yb = s->spot(d[b].index).y;
                wrong += ya > yb + 1.0f;
                const uint32_t ua = w.men[d[a].index].uid, ub = w.men[d[b].index].uid;
                const std::pair<uint32_t, uint32_t> key{ std::min(ua, ub), std::max(ua, ub) };
                const bool first = ua < ub; const float gap = first ? yb - ya : ya - yb; // of the one with the larger number, nearer
                const auto it = order.find(key);
                if (it == order.end()) { order[key] = { first, -99 }; continue; }
                if (it->second.first != first) { ++flips; crossed += gap * (first ? 1.0f : -1.0f) >= 0.0f; back += k - it->second.second < 15; it->second = { first, k }; }
            }
        }
        // Everybody stands still: the last tremble dies away.
        const World rest = corner_box(20.0f, seed, false);
        World q = rest; for (int i = 0; i < q.count; ++i) q.men[i].vx = q.men[i].vy = 0.0f;
        for (int k = 0; k < 150; ++k) { q.time += 1.0 / 60.0; s->update(1.0f / 60.0f, q, 1280, 720); if (k > 120) for (int i = 0; i < q.count; ++i) still_ = std::max(still_, (s->aside(i) - last[i]).len()); for (int i = 0; i < q.count; ++i) last[i] = s->aside(i); }
    }
    CHECK(most_x > 2.0f && most_x <= Scene::kAsideX && most_y <= Scene::kAsideY && moved == 0, "at most %.1f and %.1f px aside, %d men moved in earnest", static_cast<double>(most_x), static_cast<double>(most_y), moved);
    CHECK(step < 0.30f && still_ < 0.002f, "%.3f px from one picture to the next, %.4f px when everybody stands", static_cast<double>(step), static_cast<double>(still_));
    CHECK(bound < 0.01f, "the keeper on his line and the man at the corner flag: %.2f px", static_cast<double>(bound));
    CHECK(wrong == 0 && back == 0 && crossed == flips, "%d pairs in the wrong order; %d changed places, %d of them really passed, %d within a quarter of a second again", wrong, flips, crossed, back);
    CHECK(after < 0.72 * before, "heads on heads: %.0f before, %.0f after", before, after);
    std::printf("  %d pictures of a full box: at most %.1f px aside, %.2f px from picture to picture, %d changes of order and none back, %.0f %% less on top of each other\n", pictures, static_cast<double>(most_x), static_cast<double>(step), flips, 100.0 * (1.0 - after / before));

    { // two on the very same spot, one of them with the ball: he stays, the other one makes room, and always to the same side
        auto s = stage_scene();
        World w = quiet_world(); w.count = 2;
        for (int i = 0; i < 2; ++i) { w.men[i] = Man{}; w.men[i].uid = 70u + static_cast<uint32_t>(i); w.men[i].side = static_cast<uint8_t>(i); w.men[i].role = FM3D_ROLE_ACTIVE; }
        float most = 0.0f, least = 99.0f;
        for (int k = 0; k < 200; ++k) { const float x = 5.0f + 3.0f * static_cast<float>(k) / 60.0f, shake = 0.004f * std::sin(static_cast<float>(k)); w.men[0].x = x + shake; w.men[1].x = x - shake; w.men[0].y = w.men[1].y = 9.0f; w.men[0].vx = w.men[1].vx = 3.0f; w.ball = { x + 0.7f, 9.0f, 0, 3.0f, 0, 0, 0, true }; w.time += 1.0 / 60.0; s->update(1.0f / 60.0f, w, 640, 360); if (k > 60) { most = std::max(most, s->aside(0).len()); least = std::min(least, std::fabs(s->aside(1).x)); } }
        CHECK(most < 0.01f && least > 3.0f, "the man with the ball %.2f px, the other one %.2f px", static_cast<double>(most), static_cast<double>(least));
    }
    { // two shirts of the same colour: wherever the near man covers the far one, a dark line runs between them
        auto s = stage_scene();
        s->finish_art(); s->options.shadows = false; s->options.goals = 0; s->options.snap = true;
        Gpu gpu; constexpr int W = 240, H = 200;
        CHECK(gpu.init(false, false) && gpu.offscreen(W, H) && s->upload(gpu));
        s->camera.base_zoom = 2;
        World w = quiet_world(); w.ball.valid = false;
        auto shot = [&](int count, float dx, float dy, int only, float facing) {
            w.count = count;
            for (int i = 0; i < count; ++i) {
                const int k = only >= 0 ? only : i;
                w.men[i] = Man{}; w.men[i].uid = 80u + static_cast<uint32_t>(k); w.men[i].side = 0; w.men[i].role = FM3D_ROLE_ACTIVE; w.men[i].facing = facing; w.men[i].nation = 765;
                w.men[i].kit_shirt = w.men[i].kit_socks = w.men[i].kit_shorts = 0xD8262AFFu; w.men[i].kit_trim = 0xD8262AFFu; w.men[i].kit_number = 0xD8262AFFu;
                w.men[i].x = k ? dx / kPxX : 0.0f; w.men[i].y = k ? dy / kPxY : 0.0f;
            }
            w.cut = true; w.time += 1.0; s->update(1.0f / 60.0f, w, W, H);
            s->camera.place({ 0.0f, -12.0f }); s->draw(gpu, W, H);
            ImageRgba img; CHECK(gpu.read_back(img)); return img;
        };
        auto dark = [](uint32_t c) { return (c & 255u) * 2 + (c >> 8 & 255u) * 5 + (c >> 16 & 255u) < 8 * 62; };
        int seams = 0, open_ = 0;
        for (int d = 0; d < 8; ++d) for (const float dx : { 3.0f, 6.0f, 9.0f }) for (const float dy : { 2.0f, 5.0f }) { // the second man nearer to us
            const float face = static_cast<float>(d) * kPi / 4.0f;
            // Aside from each other they are drawn further apart than they stand; what counts is what the picture shows.
            const ImageRgba both = shot(2, dx, dy, -1, face), empty = shot(0, 0, 0, -1, 0);
            const Vec2 a0 = s->aside(0), a1 = s->aside(1); (void)a0; (void)a1;
            shot(2, dx, dy, -1, face);
            const Vec2 p1 = s->spot(1), p0 = s->spot(0);
            const ImageRgba near_ = shot(1, p1.x, p1.y, 1, face), far_ = shot(1, p0.x, p0.y, 1, face); // each alone at the place where he was drawn
            const int z = 2; auto in = [&](const ImageRgba& m, int x, int y) { return m.px[m.at(x, y)] != empty.px[empty.at(x, y)]; };
            for (int y = z; y + z < H; y += z) for (int x = z; x + z < W; x += z) {
                if (!in(near_, x, y)) continue; // the rim of the near man, where the far man is right beside it
                for (const auto& o : { std::pair{ -z, 0 }, std::pair{ z, 0 }, std::pair{ 0, -z }, std::pair{ 0, z } }) {
                    const int u = x + o.first, v = y + o.second;
                    if (in(near_, u, v) || !in(far_, u, v)) continue;
                    ++seams; open_ += !dark(both.px[both.at(x, y)]);
                }
            }
        }
        CHECK(seams > 900 && open_ * 200 < seams, "%d pixels of rim between two men in one colour, %d of them without a contour", seams, open_);
        std::printf("  the same shirt behind the same shirt: %d pixels of rim, %d without the dark line\n", seams, open_);
    }
}
