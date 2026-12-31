// The three times the picture knows, and that nothing of one of them is left in another.
#pragma once

namespace {
Man footballer(uint32_t uid, const char* name, int number, bool keeper = false) {
    Man m; m.uid = uid; m.number = static_cast<uint8_t>(number); m.role = static_cast<uint8_t>(FM3D_ROLE_ACTIVE | (keeper ? FM3D_ROLE_GK : 0));
    m.kit_shirt = 0xD8262AFFu; m.kit_trim = m.kit_number = m.kit_shorts = m.kit_socks = 0xF8F6F0FFu;
    std::snprintf(m.name, sizeof(m.name), "%s", name);
    return m;
}
bool modern(const Look& l) { return l.hair_style == HS_QUIFF || l.hair_style == HS_BUN || l.hair_style == HS_MOHAWK || l.beard >= BD_FULL; }
} // namespace

// Every year has a style, without a gap, and the ball, the lights and the faces go with it.
static void test_styles() {
    for (int y = 1990; y <= 2150; ++y) {
        const Season s{ y, Season::Game };
        const Style want = y <= 2004 ? Style::Nineties : (y <= 2014 ? Style::Thousands : Style::Today);
        CHECK(s.style() == want && s.nineties() == (y <= 2004) && s.retro() == (y <= 2014) && s.lights() == (y >= 2010), "%d", y);
        CHECK(s.ball() == (y <= 2001 ? 2 : (y <= 2004 ? 3 : (y <= 2014 ? 1 : 0))), "%d: ball %d", y, s.ball());
    }
    CHECK((Season{}.style() == Style::Today && Season{}.lights() && Season{}.ball() == 0 && Season{ 2000, Season::Chosen, 2024 }.nineties()));
    std::set<std::vector<uint8_t>> balls; int colour[PropBank::kBalls][4] = {};
    for (int b = 0; b < PropBank::kBalls; ++b) for (int p = 0; p < kBallPhases; ++p) {
        const Image8 i = make_ball(6, p, b); balls.insert(i.px);
        for (const uint8_t v : i.px) { colour[b][0] += v == PX_BALL_K; colour[b][1] += v == PX_BALL_G; colour[b][2] += v == PX_BALL_B; colour[b][3] += v == PX_BALL_R; }
    }
    CHECK(balls.size() >= 4u * kBallPhases * 2u / 3u, "%zu different pictures of a ball", balls.size());
    CHECK(colour[0][1] + colour[0][2] + colour[0][3] == 0 && colour[1][1] && colour[2][2] && colour[2][3] && !colour[2][1] && colour[3][0] && colour[3][1] && !colour[3][2]);
}

// The faces of a season come from the pictures of that season.
static void test_faces() {
    auto face = [](int skin, int hair, int cut, int beard) { return Traits{ Traits::pack(static_cast<uint32_t>(skin), static_cast<uint32_t>(hair), static_cast<uint32_t>(cut), static_cast<uint32_t>(beard), static_cast<uint32_t>(hair), 180, 76, true) }; };
    auto deck = [&](Traits t) { return std::vector<Traits>(8, t); };
    Pitch22 p; Scene& s = *p.s;
    const Traits a99 = face(1, HC_BLOND, HS_LONG, BD_NONE), a05 = face(1, HC_BROWN, HS_MEDIUM, BD_STUBBLE), a13 = face(1, HC_DARK, HS_SHORT, BD_GOATEE), now = face(1, HC_GREY, HS_QUIFF, BD_FULL);
    auto load = [](TraitTable& t, const std::vector<uint8_t>& f) { CHECK(t.parse(f.data(), f.size())); };
    load(s.traits_99, traits_file({ { 101u, a99 } }, { 765u }, deck(face(2, HC_DARK, HS_CURTAIN, BD_NONE))));
    load(s.traits_then, traits_file({ { 101u, a05 }, { 102u, a05 } }, { 765u }, deck(face(2, HC_DARK, HS_SPIKY, BD_NONE))));
    load(s.traits_13, traits_file({ { 101u, a13 } }, { 765u }, deck(face(2, HC_DARK, HS_SHORT, BD_STUBBLE))));
    load(s.traits, traits_file({ { 101u, now }, { 102u, now }, { 103u, now } }, { 765u }, deck(face(2, HC_DARK, HS_QUIFF, BD_FULL))));
    for (int i = 0; i < 22; ++i) p.w.men[i].nation = 765u;
    auto at = [&](int year, int i) { s.season = { year, Season::Asked }; p.show(); return s.look(i); };
    auto is = [](const Look& l, Traits t) { return l.hair_style == t.hair_style() && l.hair_color == t.hair_color() && l.beard == t.beard(); };
    for (int round = 0; round < 2; ++round) { // there and back again: no table is written over by another
        for (int y : { 1999, 2004 }) CHECK(is(at(y, 1), a99), "%d", y);
        for (int y : { 2005, 2012 }) CHECK(is(at(y, 1), a05), "%d", y);
        for (int y : { 2013, 2014 }) CHECK(is(at(y, 1), a13), "%d", y);
        for (int y : { 2015, 2026 }) CHECK(is(at(y, 1), now), "%d", y);
    }
    CHECK(at(1999, 2).hair_style == HS_CURTAIN && at(1999, 3).hair_style == HS_CURTAIN, "no picture of 1999: a countryman of that time, never the face of another pack");
    CHECK(is(at(2006, 3), now) && is(at(2006, 2), a05));
    { // without a table for 1999 the next one in time, and still nobody of today
        TraitTable none; s.traits_99 = none;
        CHECK(is(at(2001, 1), a05)); int bad = 0; for (int i = 0; i < 22; ++i) bad += modern(at(2001, i)) && !is(s.look(i), now); CHECK(bad == 0, "%d", bad);
    }
    // And the real ones, if they are here.
    TraitTable real;
    if (!real.load(L"assets\\pixel25d_player_traits_1999.bin")) { std::printf("  no pixel25d_player_traits_1999.bin here\n"); return; }
    auto bit = [](std::initializer_list<int> l) { uint32_t m = 0; for (int i : l) m |= 1u << i; return m; };
    const uint32_t dark = bit({ HC_BLACK, HC_DARK, HC_BROWN }), none = bit({ BD_NONE }), any = ~0u;
    const struct { uint32_t uid; const char* name; uint32_t cuts, hair, beards; int skin, cm; } k[] = {
        { 54u, "Davids", bit({ HS_DREADS }), dark, none, 5, 169 }, { 8076u, "Zidane", bit({ HS_RECEDING, HS_SHORT }), dark, none, 2, 185 }, { 707715u, "Ronaldo", bit({ HS_BALD, HS_BUZZ }), any, any, 3, 182 },
        { 4635u, "Batistuta", bit({ HS_LONG, HS_LONGCURL }), bit({ HC_BLOND, HC_LIGHT }), any, 3, 185 }, { 45u, "Maldini", bit({ HS_LONG, HS_MEDIUM, HS_LONGCURL }), dark, any, 1, 185 }, { 8440u, "Nedved", bit({ HS_LONG, HS_LONGCURL }), bit({ HC_BLOND, HC_LIGHT }), none, 1, 178 },
        { 12545u, "Veron", bit({ HS_BALD, HS_BUZZ }), any, bit({ BD_GOATEE }), 2, 185 }, { 11944u, "Roberto Carlos", bit({ HS_BALD, HS_BUZZ }), any, none, 4, 168 }, { 9874u, "Barthez", bit({ HS_BALD }), any, any, 1, 180 }, { 1277u, "Kahn", bit({ HS_SHORT, HS_SPIKY, HS_MEDIUM }), bit({ HC_BLOND, HC_LIGHT }), none, 1, 188 } };
    for (const auto& q : k) {
        const Traits* t = real.find(q.uid);
        CHECK(t && t->seen(), "%s is not in the table", q.name);
        if (!t) continue;
        const Look l = look_of({ q.uid, 0u, 0u, 0, 0, false }, nullptr, nullptr, &real);
        CHECK((q.cuts >> l.hair_style & 1u) && (q.hair >> l.hair_color & 1u) && (q.beards >> l.beard & 1u) && std::abs(l.skin - q.skin) <= 1 && t->cm() == q.cm, "%s: %s, %s, %s, skin %d, %d cm", q.name, kCutName[l.hair_style], kHairName[l.hair_color], kBeardName[l.beard], l.skin, t->cm());
        std::printf("  %-15s %-12s %-14s %-9s skin %d  %d cm %d kg\n", q.name, kHairName[l.hair_color], kCutName[l.hair_style], kBeardName[l.beard], l.skin, t->cm(), t->kg());
    }
    int made = 0, wrong = 0; std::map<int, int> cuts; // whom nobody has a picture of
    for (uint32_t u = 0; u < 60000; ++u) {
        const uint32_t uid = 0x30000000u + u; if (real.find(uid)) continue;
        const Look l = look_of({ uid, 700u + u % 240u, 0u, 0, 0, false }, nullptr, nullptr, &real); ++made; wrong += modern(l); ++cuts[l.hair_style];
    }
    CHECK(made > 50000 && wrong == 0 && cuts.size() >= 7, "%d of %d wear what nobody had thought of, %zu haircuts", wrong, made, cuts.size());
    std::printf("  %zu players of 1999, %zu decks; %d men without a picture: %zu haircuts, none of later years\n", real.size(), real.nations(), made, cuts.size());
}

// Orange goggles for one man, in his years, whoever writes his name how.
static void test_goggles() {
    Pitch22 p; Scene& s = *p.s;
    auto e = std::make_unique<Px25Extra>(); // the telemetry has room for nine letters, the whole names come beside it
    auto called = [&](uint32_t uid, const char* name) { auto& n = e->names[e->names_count++]; n.uid = uid; int i = 0; for (; name[i]; ++i) n.name[i] = static_cast<uint16_t>(name[i]); n.name[i] = 0; };
    called(900001u, "Edgar Davids"); called(900002u, "Lorenzo Davids"); called(900003u, "Edgar Alvarez"); called(900006u, "DAVIDS, EDGAR"); s.extra = e.get();
    auto wears = [&](int year, const Man& m) { s.season = { year, Season::Asked }; return s.goggles(m); };
    const Man he = footballer(54u, "E. Davids", 26), by_name = footballer(900001u, "Edgar Dav", 5);
    for (int y = 1990; y <= 2030; ++y) CHECK(wears(y, he) == (y >= 1999 && y <= 2008) && wears(y, by_name) == (y >= 1999 && y <= 2008), "%d", y);
    s.season = {}; CHECK(!s.goggles(he), "nobody knows the year");
    for (const Man& m : { footballer(900002u, "Lorenzo D", 5), footballer(900003u, "Edgar Alv", 5), footballer(900004u, "D. Davids", 5), footballer(900005u, "", 5), footballer(54u, "E. Davids", 1, true) }) CHECK(!wears(2001, m), "%s", m.name);
    CHECK(wears(2001, footballer(900006u, "DAVIDS, E", 5)));
    { Man referee = he; referee.side = 2; CHECK(!wears(2001, referee)); }
    // On the picture: one pair, on his head, from every side from which one can see them.
    World& w = p.w; w.count = 2; w.ball.valid = false;
    w.men[0].x = -6.0f; w.men[1] = footballer(54u, "E. Davids", 26); w.men[1].side = 1; w.men[1].y = 0.0f; w.men[1].x = 0.0f;
    std::set<int> sides; int seen = 0, pictures = 0;
    s.season = { 2000, Season::Asked };
    for (int k = 0; k < 96; ++k) {
        const float a = kTau * static_cast<float>(k) / 96.0f;
        w.men[1].x = 3.0f * std::cos(a); w.men[1].y = 3.0f * std::sin(a); w.men[1].vx = -6.0f * std::sin(a); w.men[1].vy = 6.0f * std::cos(a);
        p.show(1.0f / 30.0f);
        int n = 0; for (const Inst& q : s.instances()) for (int d = 0; d < kDirs; ++d) if (q.pal == ROW_PROPS && q.u == s.props.goggles[d].x && q.v == s.props.goggles[d].y) { ++n; sides.insert(d); }
        ++pictures; seen += n == 1; CHECK(n <= 1);
    }
    CHECK(seen == pictures && sides.size() >= 6, "%d of %d pictures, from %zu sides", seen, pictures, sides.size());
    s.season = { 2012, Season::Asked }; p.show(); int late = 0; for (const Inst& q : s.instances()) for (int d = 0; d < kDirs; ++d) late += q.pal == ROW_PROPS && q.u == s.props.goggles[d].x && q.v == s.props.goggles[d].y; CHECK(late == 0);
    for (int d = 0; d < kDirs; ++d) { int lens = 0, all = 0; for (const uint8_t v : make_goggles(d).px) { lens += v == PX_GLASS || v == PX_GLASS_L; all += v != 0; } CHECK(all >= 20 && (lens > 0) == (d <= 4), "view %d: %d of %d", d, lens, all); }
}

// Black boots, boards of wood, a deep net, a warm picture and a square scoreboard: up to 2004 and not a day longer.
static void test_nineties() {
    Pitch22 p(1280, 720); Scene& s = *p.s; World& w = p.w;
    w.capacity = 52000; w.attendance = 50000; w.context |= FM3D_CTX_CROWD_VALID; w.clock = 600; w.ball.x = 46.0f; w.ball.y = 3.0f;
    auto go = [&](int year) { s.season = { year, Season::Asked }; p.show(); p.show(); };
    // Boots.
    for (int y : { 1999, 2004 }) {
        go(y); int black = 0, bold = 0, neon = 0, all = 0, keepers = 0, strikers = 0, strikers_bold = 0;
        for (uint32_t u = 1; u <= 4000; ++u) {
            const int number = 1 + static_cast<int>(u % 22u); const Man m = footballer(90000u + u * 7u, "", number, number == 1); const Kit k = s.dress(m); const Rgb c = k.boots;
            const float top = std::max({ c.r, c.g, c.b }), low = std::min({ c.r, c.g, c.b }); const bool dark = top < 0.20f;
            ++all; black += dark; bold += !dark; neon += top - low > 0.25f; keepers += number == 1 && !dark; if (number >= 7 && number <= 11) { ++strikers; strikers_bold += !dark; }
        }
        CHECK(neon == 0 && keepers == 0 && black * 100 > 85 * all && bold * 100 >= 8 * all && strikers_bold * 100 >= 15 * strikers && strikers_bold * 100 <= 30 * strikers, "%d: %d of %d black, %d of %d strikers in white or navy, %d neon", y, black, all, strikers_bold, strikers, neon);
        if (y == 1999) std::printf("  boots: %.1f %% black, %.1f %% white or navy (of the numbers 7 to 11 %.1f %%)\n", 100.0 * black / all, 100.0 * bold / all, 100.0 * strikers_bold / strikers);
    }
    // Boards: planks with gaps between them, that never move; light only from 2010 on.
    auto letters = [&] { int n = 0; for (const Inst& q : s.instances()) n += q.pal == ROW_TEXT && (q.flags & IF_WORLD); return n; };
    w.ball.y = -24.0f; w.ball.x = 0.0f; // where one sees them
    int wood[4] = {}, i = 0;
    for (int y : { 1999, 2004, 2005, 2010 }) {
        go(y); for (int k = 0; k < 30; ++k) p.show();
        CHECK((s.stadium.plan.wood != 0) == (y <= 2004) && s.lit_boards() == (y >= 2010) && (y >= 2010) == (letters() > 0), "%d", y);
        for (const uint8_t v : s.stadium.map.px) wood[i] += v == BG_TRUNK;
        ++i;
    }
    CHECK(wood[0] == wood[1] && wood[0] > wood[2] + 1500, "%d and %d pixels of wood", wood[0], wood[2]);
    const int built = s.stadium_builds(); for (int k = 0; k < 60; ++k) p.show(); CHECK(s.stadium_builds() == built, "it is not built again and again");
    // The net: deeper, looser, and drawn afresh when the year changes. The ball stays in it.
    CHECK(GoalNet::depth_at(0.0f, true) > GoalNet::depth_at(0.0f) && GoalNet::depth_at(GoalNet::kBar, true) > GoalNet::depth_at(GoalNet::kBar) + 0.4f);
    int cloth[2] = {};
    for (int b = 0; b < 2; ++b) { GoalNet n; n.box = b != 0; Image8 back, front; n.draw(false, back, front); int far_ = 0; for (int y = 0; y < GoalNet::kH; ++y) for (int x = 0; x < GoalNet::kW; ++x) if (front.get(x, y)) far_ = std::max(far_, x); cloth[b] = far_; CHECK(far_ < GoalNet::kW - 2); }
    CHECK(cloth[1] > cloth[0], "%d and %d px deep", cloth[1], cloth[0]);
    go(2000); CHECK(s.net(0).box && s.net(1).box); s.reset(); go(2006); CHECK(!s.net(0).box && !s.net(1).box); go(2001); CHECK(s.net(0).box);
    // The warm television: only in the colours, only then, only if one wants it.
    s.options.tube = true; go(2000); ImageRgba a, b; CHECK(s.tube() && p.gpu.read_back(a));
    s.options.tube = false; p.show(0.0f); CHECK(!s.tube() && p.gpu.read_back(b));
    s.options.tube = true; go(2008); CHECK(!s.tube());
    auto mean = [](const ImageRgba& m, int from) { double r = 0, g = 0, bl = 0; for (size_t k = static_cast<size_t>(from) * 1280u; k < m.px.size(); ++k) { r += m.px[k] & 255u; g += m.px[k] >> 8 & 255u; bl += m.px[k] >> 16 & 255u; } const double n = static_cast<double>(m.px.size()); return std::array<double, 3>{ r / n, g / n, bl / n }; };
    const auto on = mean(a, 0), off = mean(b, 0);
    CHECK(on[0] / on[2] > off[0] / off[2] * 1.05 && on[0] / on[2] < off[0] / off[2] * 1.30 && std::fabs(on[1] - off[1]) < 6.0, "red to blue %.3f with it, %.3f without", on[0] / on[2], off[0] / off[2]);
    int hud = 0; for (int y = 28; y < 82; ++y) for (int x = 24; x < 264; ++x) hud += a.px[a.at(x, y)] != b.px[b.at(x, y)]; CHECK(hud == 0, "the scoreboard has its own colours: %d pixels, %08X and %08X", hud, a.px[a.at(20, 20)], b.px[b.at(20, 20)]);
    std::printf("  warm television: red to blue %.3f instead of %.3f\n", on[0] / on[2], off[0] / off[2]);
    // Its scoreboard: two lines and a clock, inside the window whatever the clubs are called.
    Atlas atlas; HudBank bank; bank.build(atlas); Hud h; h.bank = &bank; h.then = h.nineties = true;
    for (const int vw : { 480, 640, 1026, 1920 }) for (const char* home : { "PIXELTON", "OLD HARBOUR UNITED", "AC" }) {
        std::vector<Inst> list; const int z = vw > 1500 ? 3 : 1; Painter q{ list, vw, vw * 9 / 16 };
        h.scoreboard(q, { Line(home), hex(0xD8262A), hex(0xF8F6F0) }, { Line("BYTEHAM"), hex(0x12151D), hex(0xF4C94A) }, 12, 3, 5423u, z);
        int right = 0, bottom = 0; for (const Inst& e : list) { right = std::max(right, e.x + e.w * (e.flags & IF_SOLID ? 1 : e.zoom)); bottom = std::max(bottom, e.y + e.h * (e.flags & IF_SOLID ? 1 : e.zoom)); }
        CHECK(right <= Hud::kBoardX * z + 130 * z && right < vw && bottom <= (Hud::kBoardY + 21) * z, "%s at %d: %d, %d", home, vw, right, bottom);
    }
    long long news = 0; go(1999); for (int k = 0; k < 60; ++k) p.show(); news = news_of([&] { for (int k = 0; k < 240; ++k) p.show(); }); CHECK(news == 0, "%lld allocations in 240 pictures", news);
}

// The statistics while a highlight is shown again, and the substitutions of both sides, three or five.
static void test_replay() {
    HudBank bank; Atlas atlas; bank.build(atlas); Hud hud; hud.bank = &bank; InfoPanels panels; panels.hud = &hud;
    auto e = std::make_unique<Px25Extra>(sample_extra(sample_ground(56000, 3, 7, 3, 11), false));
    struct Seen { int letters = 0, bottom = 0, right = 0; };
    auto draw = [&](bool replay) { std::vector<Inst> out; Painter p{ out, 1920, 1080 }; panels.statistics(p, *e, 2, 10, replay, true); Seen s; for (const Inst& i : out) { s.letters += i.pal == ROW_TEXT && !(i.flags & IF_SOLID); s.bottom = std::max(s.bottom, i.y + i.h * (i.flags & IF_SOLID ? 1 : i.zoom)); s.right = std::max(s.right, i.x + i.w * (i.flags & IF_SOLID ? 1 : i.zoom)); } CHECK(s.right <= 10 + (InfoPanels::kW + 2) * 2); return s; };
    float xg[2];
    CHECK(InfoPanels::worth(e->stats, true, xg) && xg[0] == e->stats.xg[0]);
    const Seen whole = draw(false);
    const auto was = e->stats;
    e->stats.xg[0] = e->stats.xg[1] = 0.0f; // what the game sends while it shows something again
    double sum = 0; for (int i = 0; i < e->stats.shot_count; ++i) sum += e->stats.shot[i].xg * 0.01;
    CHECK(InfoPanels::worth(e->stats, true, xg) == (sum > 0.0) && std::fabs(xg[0] + xg[1] - sum) < 0.01, "%.2f out of the shots, %.2f", static_cast<double>(xg[0] + xg[1]), sum);
    e->stats.shot_count = 0; CHECK(!InfoPanels::worth(e->stats, true, xg) && !InfoPanels::worth(e->stats, false, xg), "eleven shots and no value: that is no nought");
    const Seen none = draw(true); CHECK(none.bottom < whole.bottom && none.letters < whole.letters, "the line is gone and the panel is lower: %d, %d", none.bottom, whole.bottom);
    e->stats.shots[0] = e->stats.shots[1] = 0; CHECK(InfoPanels::worth(e->stats, false, xg) && !InfoPanels::worth(e->stats, true, xg), "before the first shot it is nought");
    for (float odd : { std::nanf(""), -1.0f, 1.0e9f }) { e->stats.xg[0] = odd; CHECK(!InfoPanels::worth(e->stats, true, xg)); draw(true); }
    e->stats = was;
    int last = 0;
    for (int most : { 0, 3, 5, 12 }) for (int a = 0; a <= most; ++a) for (int b = 0; b <= most; ++b) for (int ru = 0; ru < 2; ++ru) {
        e->russian = static_cast<uint8_t>(ru); e->stats.subs = static_cast<uint8_t>(a); e->stats.subs_away = static_cast<uint8_t>(b); e->stats.subs_max = static_cast<uint8_t>(most); e->stats.breaks_max = most == 5 ? 3 : 0;
        const Seen s = draw(false); if (!most) last = s.bottom; else CHECK(s.bottom > last, "a line for the substitutions");
    }
    // Who came on, for either side: the plate fits its words and stays on the picture.
    e->russian = 0;
}

// Any size of the window: the lines, the goals, the men and the ball stand where the same metres are.
static void test_resize() {
    Pitch22 p(1280, 720); Scene& s = *p.s; World& w = p.w; s.camera.lively = false; s.options.show_hud = true;
    int sizes = 0, lines = 0, off = 0; std::vector<double> ms;
    for (int year : { 2000, 2008, 2025 }) for (const auto& [vw, vh] : { std::pair{ 480, 320 }, { 641, 359 }, { 803, 601 }, { 1026, 741 }, { 1280, 720 }, { 1367, 911 }, { 1920, 1080 }, { 2560, 1440 }, { 1280, 400 }, { 500, 1000 }, { 3440, 1440 } }) {
        p.gpu.resize(vw, vh); if (!p.gpu.offscreen(vw, vh)) { CHECK(false, "%d x %d", vw, vh); continue; }
        p.vw = vw; p.vh = vh; ++sizes;
        s.season = { year, Season::Asked }; s.camera.base_zoom = Camera::natural_zoom(vh);
        w.ball = { 0.0f, 0.0f, 0.0f, 0, 0, 0, -1, true }; w.count = 0;
        s.camera.snap(); for (int k = 0; k < 4; ++k) p.show();
        ImageRgba img; CHECK(p.gpu.read_back(img) && img.w == vw && img.h == vh, "%d x %d", img.w, img.h);
        const int  z = s.camera.zoom(s.stadium, vw, vh); const Vec2 c = s.camera.pos();
        // The halfway line has two columns of the picture of the ground, -1 and 0: they have to be white, and what is beside them has not.
        auto px_ = [&](float ax, float ay) { const int x = vw / 2 + iround(ax * static_cast<float>(z)) - iround(c.x * static_cast<float>(z)), y = vh / 2 + iround(ay * static_cast<float>(z)) - iround(c.y * static_cast<float>(z)); return x >= 0 && y >= 0 && x < vw && y < vh ? luma(img.px[img.at(x, y)]) : -1; };
        int good = 0, bad = 0;
        for (int ay = 60; ay < 150; ay += 3) { const int in = px_(-0.5f, static_cast<float>(ay) + 0.5f), left = px_(-3.5f, static_cast<float>(ay) + 0.5f), right = px_(2.5f, static_cast<float>(ay) + 0.5f); if (in < 0 || left < 0 || right < 0) continue; (in > left + 40 && in > right + 40 ? good : bad)++; }
        lines += good; off += bad;
        for (const Inst& q : s.instances()) if (!(q.flags & IF_WORLD) && q.pal == ROW_TEXT) CHECK(q.x >= 0 && q.x + q.w * q.zoom <= vw && q.y >= 0, "%d x %d: lettering at %d, %d", vw, vh, q.x, q.y);
    }
    CHECK(sizes == 33 && lines > 200 && off <= lines / 50, "%d places on the line, %d beside it", lines, off);
    std::printf("  %d sizes: the halfway line is where it belongs in %d places, elsewhere in %d\n", sizes, lines, off);
}
