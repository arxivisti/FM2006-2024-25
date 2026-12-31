// =============================================================================
// test_retro.h - two eras: the year of a match, the looks, boots, ball and captains
// of 2005 to 2012, tall and short men, and the movements that came with them.
// CC0-1.0.
// =============================================================================
#pragma once

namespace {
constexpr const char* kCutName[HS_COUNT] = { "bald", "short", "medium", "long", "afro", "headband", "buzz cut", "receding", "quiff", "curly", "bun", "dreads", "mohawk", "spiky", "long curls", "parted" };
constexpr const char* kHairName[HC_COUNT] = { "blond", "light brown", "brown", "black", "red", "grey", "dark brown", "platinum", "white" };
constexpr const char* kBeardName[BD_COUNT] = { "clean-shaven", "stubble", "moustache", "goatee", "full beard", "long beard" };

std::vector<uint8_t> traits_file(const std::vector<TraitTable::Player>& men, const std::vector<uint32_t>& nations, const std::vector<Traits>& cards) {
    const uint32_t deck = nations.empty() ? 1u : static_cast<uint32_t>(cards.size() / nations.size());
    std::vector<uint8_t> f(sizeof(TraitTable::Header) + men.size() * 8 + nations.size() * 4 + cards.size() * 4);
    size_t at = sizeof(TraitTable::Header);
    for (const auto& m : men) { std::memcpy(&f[at], &m, 8); at += 8; }
    for (uint32_t n : nations) { std::memcpy(&f[at], &n, 4); at += 4; }
    for (Traits c : cards) { std::memcpy(&f[at], &c, 4); at += 4; }
    TraitTable::Header h{ { 'P', '2', '5', 'T' }, 1u, static_cast<uint32_t>(men.size()), static_cast<uint32_t>(nations.size()), deck, 0u, {} };
    h.check = TraitTable::checksum(f.data() + sizeof(h), f.size() - sizeof(h));
    std::memcpy(f.data(), &h, sizeof(h));
    return f;
}
std::vector<uint8_t> leaders_file(const std::vector<std::pair<int, std::vector<std::pair<uint32_t, uint8_t>>>>& parts) {
    std::vector<uint8_t> body;
    auto put = [&](uint32_t v) { for (int i = 0; i < 4; ++i) body.push_back(static_cast<uint8_t>(v >> (8 * i))); };
    for (const auto& p : parts) { put(static_cast<uint32_t>(p.first)); put(static_cast<uint32_t>(p.second.size())); }
    for (const auto& p : parts) { for (const auto& m : p.second) put(m.first); for (const auto& m : p.second) body.push_back(m.second); while (body.size() % 4) body.push_back(0); }
    std::vector<uint8_t> f(16 + body.size());
    const uint32_t head[4] = { 0u, 1u, static_cast<uint32_t>(parts.size()), TraitTable::checksum(body.data(), body.size()) };
    std::memcpy(f.data(), head, 16); std::memcpy(f.data(), "P25L", 4);
    std::copy(body.begin(), body.end(), f.begin() + 16);
    return f;
}
void write_text(const std::wstring& path, const std::string& text) { write_file(path, text.data(), text.size()); }
int figure_px(const SpriteBank& b, int build) { const SpriteFrame& f = b.get(A_IDLE, 0, 2, build); return f.oy + f.img.h - f.crown; } // from the crown of an ordinary head to the soles
} // namespace

// In which year is it? And what happens when nobody can say.
static void test_era() {
    CHECK(!Season{}.retro() && Season{ 2005 }.retro() && Season{ 2014 }.retro() && !Season{ 2015 }.retro() && !Season{ 2024 }.retro() && !Season{ 2026 }.retro());
    const struct { int day, year, month; } k[] = { { 0, 2006, 1 }, { 30, 2006, 1 }, { 31, 2006, 2 }, { 58, 2006, 2 }, { 59, 2006, 3 }, { 59, 2008, 2 }, { 60, 2008, 3 }, { 181, 2005, 7 }, { 364, 2005, 12 }, { 365, 2008, 12 }, { 366, 2008, 12 } };
    for (const auto& q : k) { const GameDate d{ static_cast<uint16_t>(q.day), static_cast<uint16_t>(q.year) }; CHECK(d.month() == q.month, "day %d of %d is in month %d", q.day, q.year, d.month()); }
    auto sane = [](int day, int year, int month) { return GameDate{ static_cast<uint16_t>(day), static_cast<uint16_t>(year) }.sane(month); };
    CHECK(sane(212, 2005, 8) && sane(212, 2005, 7) && sane(212, 2005, 0) && !sane(212, 2005, 3) && sane(364, 2005, 1) && !sane(212, 5, 8) && !sane(900, 2005, 8) && !sane(0, 0, 1));

    // Out of the memory of another program: here our own, which lets itself be read the same way.
    GameDate mine{ 45, 2007 }, got;
    CHECK(read_game_date(GetCurrentProcessId(), got, reinterpret_cast<uintptr_t>(&mine)) && got.day == 45 && got.year == 2007);
    CHECK(!read_game_date(0u, got) && !read_game_date(GetCurrentProcessId(), got, 0x10) && !read_game_date(0xFFFFFFF0u, got));

    // The line of the mod, wherever it stands and whatever stands round it.
    const std::string log = "[1.0] ERA_PROFILE_ACTIVE (start): id=2024_25 display=2024/25 start_year=2024 x\r\n[2.0] nothing start_year=1999\r\n[3.0] ERA_PROFILE_ACTIVE (menu): id=2008_09 display=2008/09 start_year=2008 dir=..\r\n[4.0] ERA_PROFILE_ACTIVE (broken): id=\r\n";
    const Start said = start_of(log.data(), log.size());
    CHECK(said.year == 2008 && std::wcscmp(said.id, L"2008_09") == 0, "%d %ls", said.year, said.id);
    for (size_t n = 0; n < log.size(); ++n) { const int y = start_of(log.data(), n).year; CHECK(y == 0 || y == 2024 || y == 2008, "cut after %zu letters: %d", n, y); }
    CHECK(start_of("", 0).year == 0 && start_of("ERA_PROFILE_ACTIVE start_year=99999999999999", 44).year == 0 && start_of("ERA_PROFILE_ACTIVE id=..\\..\\x start_year=2005", 47).id[0] == 0, "an id is digits and nothing else");

    // One after the other: what was asked for, the game, the log, the settings, nobody.
    const std::wstring dir = L"build\\era_test\\";
    CreateDirectoryW(L"build", nullptr); CreateDirectoryW(dir.c_str(), nullptr);
    wchar_t full[MAX_PATH] = {}; GetFullPathNameW(dir.c_str(), MAX_PATH, full, nullptr);
    const std::wstring here = full, l = here + L"crash_newgame.log", ini = here + L"fm2006_speedup.ini";
    DeleteFileW(l.c_str()); DeleteFileW(ini.c_str());
    auto look = [&](int asked, uint32_t pid, int month) { Calendar c; c.open(asked, here); return c.look(pid, month); };
    { const Season s = look(0, 0, 9); CHECK(s.year == 0 && !s.retro() && s.from == Season::Nobody, "nobody knows: a match of today"); }
    write_text(ini, "[Era]\r\nProfile=2005_06\r\n");
    { const Season s = look(0, 0, 9); CHECK(s.year == 2005 && s.retro() && s.from == Season::Settings, "%d", s.year); }
    write_text(l, log);
    { const Season s = look(0, 0, 9); CHECK(s.year == 2008 && s.from == Season::Log, "%d", s.year); }
    write_text(l, log + std::string(9 << 20, 'x') + "\n"); // too long ago to be looked for
    { const Season s = look(0, 0, 9); CHECK(s.year == 2005 && s.from == Season::Settings, "%d", s.year); }
    { const Season s = look(2012, 0, 9); CHECK(s.year == 2012 && s.retro() && s.from == Season::Asked); }
    { const Season s = look(2016, 0, 9); CHECK(!s.retro() && s.grown() && s.begun == 2005, "a career of 2005 in the year 2016"); }
    CHECK(!Season{ 2014 }.grown() && !Season{ 2006 }.grown() && !Season{}.grown());
    { // the databases of the season that was started, if they are there
        Calendar c; c.open(0, here); CHECK(c.databases() == here + L"data\\db");
        for (const wchar_t* d : { L"data", L"data\\db_profiles", L"data\\db_profiles\\2005_06" }) CreateDirectoryW((here + d).c_str(), nullptr);
        write_text(here + L"data\\db_profiles\\2005_06\\server_db.dat", "x"); CHECK(c.databases() == here + L"data\\db_profiles\\2005_06");
        DeleteFileW((here + L"data\\db_profiles\\2005_06\\server_db.dat").c_str());
        for (const wchar_t* d : { L"data\\db_profiles\\2005_06", L"data\\db_profiles", L"data" }) RemoveDirectoryW((here + d).c_str());
    }
    // And the date itself, where the game keeps it, if that place is free in this process.
    if (auto* page = static_cast<uint8_t*>(VirtualAlloc(reinterpret_cast<void*>(uintptr_t{ 0x014E0000 }), 0x10000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE))) {
        auto set = [&](int day, int year) { const GameDate d{ static_cast<uint16_t>(day), static_cast<uint16_t>(year) }; std::memcpy(page + (kGameDateAt - 0x014E0000), &d, sizeof(d)); };
        const uint32_t pid = GetCurrentProcessId();
        for (const auto& q : { std::pair{ 2005, true }, { 1999, true }, { 2012, true }, { 2014, true }, { 2015, false }, { 2024, false }, { 2031, false } }) { set(250, q.first); const Season s = look(0, pid, 9); CHECK(s.year == q.first && s.retro() == q.second && s.from == Season::Game, "%d taken for %d", q.first, s.year); }
        set(250, 2009); { const Season s = look(0, pid, 2); CHECK(s.from == Season::Settings, "September is not February: that is no date"); }
        { Calendar c; c.open(0, here); set(250, 2014); const bool before = c.look(pid, 9).retro(); set(5, 2015); CHECK(before && !c.look(pid, 1).retro(), "a career goes on into 2015, and with the next match everybody looks as he does today"); }
        VirtualFree(page, 0, MEM_RELEASE);
        std::printf("  read where the game keeps it: 1999, 2005, 2012, 2014 as then, 2015, 2024, 2031 as today\n");
    } else std::printf("  the place of the game's date is taken in this process\n");
    DeleteFileW(l.c_str()); DeleteFileW(ini.c_str()); RemoveDirectoryW(dir.c_str());
}

// Who looks how in which years, and who is left when a table does not know him.
static void test_then() {
    const Traits then_{ Traits::pack(5, HC_BLACK, HS_LONGCURL, BD_NONE, HC_BLACK, 178, 71, true, true) }, now_{ Traits::pack(4, HC_GREY, HS_BUZZ, BD_FULL, HC_GREY, 181, 80, true) }, body{ Traits::pack(0, 0, 0, 0, 0, 202, 0, false) };
    CHECK(then_.band() && !now_.band() && then_.seen() && then_.cm() == 178 && then_.kg() == 71 && then_.hair_style() == HS_LONGCURL && body.cm() == 202 && body.kg() == 0 && !body.seen());
    std::vector<Traits> old_deck, new_deck;
    for (int i = 0; i < 8; ++i) { old_deck.push_back({ Traits::pack(2, HC_DARK, static_cast<uint32_t>(i % 2 ? HS_SPIKY : HS_CURTAIN), BD_NONE, HC_DARK, 0, 0, true) }); new_deck.push_back({ Traits::pack(1, HC_BROWN, HS_QUIFF, BD_FULL, HC_BROWN, 0, 0, true) }); }
    const auto a = traits_file({ { 10u, then_ }, { 12u, body } }, { 765u }, old_deck), b = traits_file({ { 10u, now_ }, { 11u, now_ }, { 12u, now_ } }, { 765u, 900u }, [&] { auto d = new_deck; d.insert(d.end(), new_deck.begin(), new_deck.end()); return d; }());
    TraitTable then, now;
    CHECK(then.parse(a.data(), a.size()) && now.parse(b.data(), b.size()));
    auto is = [](const Look& l, Traits t) { return l.skin == t.skin() && l.hair_color == t.hair_color() && l.hair_style == t.hair_style() && l.beard == t.beard() && l.band == t.band(); };
    const WhoIs known{ 10u, 765u, 0u, 180, 76, false }, only_now{ 11u, 765u, 0u, 180, 76, false }, half{ 12u, 765u, 0u, 180, 76, false }, nobody{ 77u, 765u, 0u, 180, 76, false }, far_{ 78u, 900u, 0u, 180, 76, false }, lost{ 79u, 3u, 0u, 0, 0, true };
    CHECK(is(look_of(known, &now, nullptr, &then), then_) && is(look_of(known, &now, nullptr), now_), "his own face, then and now");
    CHECK(is(look_of(only_now, &now, nullptr, &then), now_), "no picture of that time: as he looks today");
    CHECK(is(look_of(half, &now, nullptr, &then), now_) && build_tall(look_of(half, &now, nullptr, &then).build) == 3 && build_tall(look_of(half, &now, nullptr).build) == 0, "the height of then under the face of today");
    CHECK(look_of(nobody, &now, nullptr, &then).skin == 2 && look_of(nobody, &now, nullptr).skin == 1, "a countryman of then, a countryman of today");
    { // the same career after 2014: the face of today comes first, the one he had is better than a stranger's
        const auto g = traits_file({ { 77u, then_ }, { 10u, then_ } }, {}, {}); (void)g;
        const auto h = traits_file({ { 10u, then_ }, { 77u, then_ } }, {}, {}); TraitTable had; CHECK(!TraitTable{}.parse(g.data(), g.size()) && had.parse(h.data(), h.size()));
        CHECK(is(look_of(known, &now, nullptr, nullptr, &had), now_) && is(look_of(nobody, &now, nullptr, nullptr, &had), then_) && look_of(nobody, &now, nullptr).hair_style == HS_QUIFF);
        CHECK(build_tall(look_of(half, &now, nullptr, nullptr, &then).build) == 0 && build_tall(look_of({ 77u, 765u, 0u, 180, 76, false }, &now, nullptr, nullptr, &had).build) == 0);
    }
    CHECK(look_of(far_, &now, nullptr, &then).hair_style == HS_QUIFF, "a nation without a deck of that time gets the one of today");
    for (const TraitTable* t : { static_cast<const TraitTable*>(&then), static_cast<const TraitTable*>(nullptr) }) for (const TraitTable* n : { static_cast<const TraitTable*>(&now), static_cast<const TraitTable*>(nullptr) })
        for (uint32_t u = 0; u < 3000; ++u) { const Look l = look_of({ u, u % 7u ? 750u + u % 60u : 0u, u % 3u ? 0u : 765u, u % 5u ? 150 + static_cast<int>(u % 60u) : 0, static_cast<int>(u % 110u), u % 11u == 0u }, n, nullptr, t); CHECK(l.skin < kSkinTones && l.hair_style < HS_COUNT && l.hair_color < HC_COUNT && l.beard < BD_COUNT && l.beard_color < HC_COUNT && l.build < kBuilds, "man %u is not whole", u); }
    CHECK(look_of(lost, nullptr, nullptr, nullptr).build < kBuilds);
    // The databases of those years write 75 kg when they know the height alone; those of today are believed.
    CHECK(build_wide(look_of({ 90u, 765u, 0u, 195, 75, false }, &now, nullptr, &then).build) == 1 && build_wide(look_of({ 90u, 765u, 0u, 195, 75, false }, &now, nullptr).build) == 0 && build_wide(look_of({ 90u, 765u, 0u, 195, 76, false }, &now, nullptr, &then).build) == 0);

    // Every haircut from every side, with and without headband, beard and wind: a whole head, none of it a hole or a colour nobody mixed.
    int holes = 0, pale = 0, bands = 0, moved = 0;
    for (int h = 0; h < HS_COUNT; ++h) for (int d = 0; d < kDirs; ++d) for (int k = 0; k < 8; ++k) {
        const Image8 img = make_head(h, d, (k & 1) != 0, (k & 2) != 0, (k & 4) != 0);
        const Palette p = make_player_palette(Kit{}, [&] { Look l{ 3, HC_DARK, static_cast<uint8_t>(h), 0.0f, static_cast<uint8_t>(k & 1 ? BD_LONG : BD_NONE), HC_DARK }; l.band = (k & 2) != 0; return l; }(), {});
        int band = 0;
        for (int y = 0; y < img.h; ++y) { int first = -1, last = -1; for (int x = 0; x < img.w; ++x) if (img.get(x, y)) { if (first < 0) first = x; last = x; } for (int x = std::max(first, 0); x <= last; ++x) { const uint8_t v = img.get(x, y); holes += !v && y >= 5 && y <= 12; pale += v && !(p[v] >> 24); band += v == IX_BAND; } }
        bands += (k & 2) && band < 6;
        if (k == 4 && sway_of(h) >= 0) moved += img.px != make_head(h, d).px;
        if (k == 4 && sway_of(h) < 0) CHECK(img.px == make_head(h, d).px, "%s has nothing that could fly", kCutName[h]);
    }
    CHECK(holes == 0 && pale == 0 && bands == 0 && moved == 5 * kDirs, "%d holes, %d colours missing, %d headbands too narrow, %d heads move", holes, pale, bands, moved);
}

// The people everybody remembers from those years, as the table has them. Without the table there is nothing to look at.
static void test_icons() {
    TraitTable then, now;
    if (!then.load(L"assets\\pixel25d_player_traits_retro.bin")) { std::printf("  no pixel25d_player_traits_retro.bin here\n"); return; }
    now.load(L"assets\\pixel25d_player_traits.bin");
    CHECK(then.size() > 100000 && then.nations() >= 80, "%zu players, %zu nations", then.size(), then.nations());
    auto bit = [](std::initializer_list<int> l) { uint32_t m = 0; for (int i : l) m |= 1u << i; return m; };
    const uint32_t dark = bit({ HC_BLACK, HC_DARK, HC_BROWN }), shaven = bit({ BD_NONE }), any = 0xFFFFFFFFu;
    const struct { uint32_t uid; const char* name; uint32_t cuts, hair, beards; int band, cm; } k[] = {
        { 7458500u, "Messi", bit({ HS_LONG }), dark, shaven, 0, 169 }, { 735216u, "C. Ronaldo", bit({ HS_SPIKY }), dark, any, 0, 188 }, { 3301294u, "Ronaldinho", bit({ HS_LONGCURL }), dark, any, 1, 178 },
        { 821112u, "Fernando Torres", bit({ HS_MEDIUM, HS_LONG }), bit({ HC_BLOND, HC_LIGHT }), any, 1, 183 }, { 5108390u, "Wayne Rooney", bit({ HS_SHORT }), bit({ HC_BROWN, HC_LIGHT, HC_DARK }), any, 0, 176 }, { 4206586u, "Puyol", bit({ HS_LONGCURL }), dark, any, 0, 178 },
        { 703963u, "Pirlo", bit({ HS_LONG }), dark, any, 0, 177 }, { 142173u, "Ibrahimovic", bit({ HS_LONG, HS_MEDIUM }), dark, any, 0, 192 }, { 310625u, "Kaka", bit({ HS_SHORT, HS_MEDIUM, HS_SPIKY }), dark, any, 0, 183 },
        { 9888u, "Henry", bit({ HS_BALD, HS_BUZZ }), any, any, 0, 188 }, { 108658u, "Gerrard", bit({ HS_SHORT }), dark, any, 0, 186 }, { 653054u, "Modric", bit({ HS_LONG }), bit({ HC_BROWN, HC_LIGHT, HC_DARK }), any, 0, 173 } };
    for (const auto& q : k) {
        const Traits* t = then.find(q.uid);
        CHECK(t && t->seen(), "%s is not in the table", q.name);
        if (!t) continue;
        const Look l = look_of({ q.uid, 0u, 0u, 180, 76, false }, &now, nullptr, &then), m = look_of({ q.uid, 0u, 0u, 180, 76, false }, &now, nullptr);
        CHECK((q.cuts >> l.hair_style & 1u) && (q.hair >> l.hair_color & 1u) && (q.beards >> l.beard & 1u) && l.band == (q.band != 0) && t->cm() == q.cm, "%s: %s, %s, %s, band %d, %d cm", q.name, kCutName[l.hair_style], kHairName[l.hair_color], kBeardName[l.beard], l.band, t->cm());
        std::printf("  %-16s uid %-8u  then: %s%s%s, %s, skin %d, %d cm %d kg, figure %d%s  |  now: %s, %s, %s\n", q.name, q.uid, l.hair_style == HS_BALD ? "" : kHairName[l.hair_color], l.hair_style == HS_BALD ? "" : ", ", kCutName[l.hair_style], kBeardName[l.beard], l.skin, t->cm(), t->kg(), l.build, l.band ? ", HEADBAND" : "",
                    kHairName[m.hair_color], kCutName[m.hair_style], kBeardName[m.beard]);
    }
    size_t same = 0; // whoever has a face of today keeps it when nothing else is known
    for (uint32_t u = 1; u < 2000000u; u += 97u) { const Traits *n = now.find(u), *o = then.find(u); if (n && n->seen() && !(o && o->seen())) { const Look x = look_of({ u, 0u, 0u, 0, 0, false }, &now, nullptr, &then), y = look_of({ u, 0u, 0u, 0, 0, false }, &now, nullptr); CHECK(x.skin == y.skin && x.hair_style == y.hair_style && x.beard == y.beard); ++same; } }
    std::printf("  %zu players, %zu decks; %zu men without a picture of that time looked at: as today\n", then.size(), then.nations(), same);
}

// Centimetres on the pitch, in both eras, whether the game sends them or a table has them.
static void test_heights() {
    auto s = std::make_unique<Scene>(); s->build_art(); s->finish_art();
    int px_[6], rises = 0;
    for (int t = -2; t <= 3; ++t) { px_[t + 2] = figure_px(s->people, build_index(t, 1)); rises += t > -2 && px_[t + 2] == px_[t + 1] + 1; }
    CHECK(rises == 5, "%d %d %d %d %d %d px", px_[0], px_[1], px_[2], px_[3], px_[4], px_[5]);
    int last = 0; for (int cm = 150; cm <= 212; ++cm) { const int h = figure_px(s->people, build_of(cm, 0, 5u, false)); if (cm == 180) { CHECK(h == px_[2], "180 cm without a weight is a height"); } CHECK(h >= last, "%d cm is lower than %d cm", cm, cm - 1); last = h; }
    const struct { uint32_t uid; const char* name; int cm, kg; bool tall; } k[] = { { 4000327u, "Crouch", 198, 70, true }, { 8967u, "Koller", 202, 100, true }, { 142173u, "Ibrahimovic", 192, 84, true }, { 7458500u, "Messi", 169, 67, false }, { 9270u, "Giuly", 164, 62, false }, { 1400720u, "Giovinco", 165, 60, false } };
    TraitTable then, now;
    const bool real = then.load(L"assets\\pixel25d_player_traits_retro.bin") && now.load(L"assets\\pixel25d_player_traits.bin");
    for (int how = 0; how < (real ? 3 : 2); ++how) { // sent by the game: then, now; nothing sent, out of the table of then
        int low = 99, high = 0; std::string line;
        for (const auto& q : k) {
            const Look l = look_of({ q.uid, 0u, 0u, how < 2 ? q.cm : 180, how < 2 ? q.kg : 76, false }, real ? &now : nullptr, nullptr, real && how != 1 ? &then : nullptr);
            const int  h = figure_px(s->people, l.build);
            if (q.tall) low = std::min(low, h); else high = std::max(high, h);
            line += std::string(" ") + q.name + " " + std::to_string(h);
        }
        CHECK(low >= high + 3, "tall men from %d px, short ones up to %d px:%s", low, high, line.c_str());
        std::printf("  %-28s%s px\n", how == 0 ? "sent by the game, 2005-2012:" : (how == 1 ? "sent by the game, today:" : "from the table of 2005-2012:"), line.c_str());
    }
    std::printf("  figures of %d to %d px, %.3f to 1; 169 cm and 198 cm are %.3f to 1 in life\n", px_[0], px_[5], static_cast<double>(px_[0]) / px_[5], 169.0 / 198.0);
}

// The armband, the boots and the ball: whose, and in which years.
static void test_captains() {
    const auto file = leaders_file({ { 2005, { { 101u, 90u }, { 102u, 160u }, { 103u, 120u } } }, { 2008, { { 101u, 200u }, { 102u, 100u } } }, { 2024, { { 103u, 77u } } } });
    Leaders l;
    CHECK(l.parse(file.data(), file.size()) && l.parts() == 3 && l.size() == 6);
    CHECK(l.of(102u, { 2005 }) == 160 && l.of(102u, { 2007 }) == 160 && l.of(102u, { 2008 }) == 100 && l.of(101u, { 2012 }) == 200 && l.of(103u, { 2008 }) == 0 && l.of(103u, { 2013 }) == 0 && l.of(103u, { 2015 }) == 77 && l.of(101u, { 2024 }) == 0 && l.of(103u, {}) == 77 && l.of(0u, {}) == 0 && l.of(102u, { 1999 }) == 160);
    for (size_t at = 0; at < file.size(); at += 3) { auto bad = file; bad[at] ^= 0x35; CHECK(!l.parse(bad.data(), bad.size()) && l.size() == 0, "byte %zu", at); }
    for (size_t n = 0; n < file.size(); ++n) CHECK(!l.parse(file.data(), n));
    if (Leaders real; real.load(L"assets\\pixel25d_leaders.bin")) { // Gerrard was captain of his club in 2005, Messi was eighteen
        CHECK(real.parts() == 5 && real.size() > 80000 && real.of(108658u, { 2005 }) > 180 && real.of(7458500u, { 2005 }) < 120, "%d and %d", real.of(108658u, { 2005 }), real.of(7458500u, { 2005 }));
        std::printf("  pixel25d_leaders.bin: %zu men in %zu seasons\n", real.size(), real.parts());
    }

    auto s = std::make_unique<Scene>(); s->build_art();
    Gpu gpu; CHECK(gpu.init(true, false) && gpu.offscreen(640, 360) && s->upload(gpu));
    s->options.in_game = true;
    World w = quiet_world(); w.count = 22;
    for (int i = 0; i < 22; ++i) { Man& m = w.men[i]; m.uid = 100u + static_cast<uint32_t>(i); m.side = static_cast<uint8_t>(i / 11); m.role = static_cast<uint8_t>(FM3D_ROLE_ACTIVE | (i % 11 == 0 ? FM3D_ROLE_GK : 0)); m.x = static_cast<float>(i) - 11.0f; m.kit_shirt = i < 11 ? 0xD8262AFFu : 0x2F63C9FFu; m.kit_trim = 0xF8F6F0FFu; m.kit_shorts = m.kit_socks = m.kit_number = 0xF8F6F0FFu; }
    auto show = [&](Season y) { s->season = y; w.time += 0.016; s->update(0.016f, w, 640, 360); s->draw(gpu, 640, 360); };
    show({ 2006, Season::Asked });
    CHECK(s->captain(0) == 0 && s->captain(1) == 0, "nobody is captain when there is no list");
    CHECK(s->leaders.parse(file.data(), file.size()));
    s->reset(); w.men[21].uid = 999u; show({ 2006, Season::Asked });
    CHECK(s->captain(0) == 102u && s->captain(1) != 0u && s->captain(1) != 111u, "%u and %u", s->captain(0), s->captain(1));
    const uint32_t stranger = s->captain(1);
    int bands = 0; for (int i = 0; i < 22; ++i) bands += s->dress(w.men[i]).captain;
    CHECK(bands == 2, "%d armbands", bands);
    show({ 2009, Season::Asked }); CHECK(s->captain(0) == 101u && s->captain(1) == stranger, "another season, another captain");
    w.men[1].uid = 555u; show({ 2009, Season::Asked }); CHECK(s->captain(0) == 102u, "he goes off, the armband goes to the next one");
    w.men[1].uid = 101u;

    // Boots and ball. What is worn from 2015 on is what was worn before there were eras.
    auto worn = [&] { std::set<std::pair<uint32_t, uint32_t>> k; for (uint32_t u = 1; u < 600; ++u) { Man m = w.men[5]; m.uid = 70000u + u; const Kit q = s->dress(m); k.insert({ rgba8(q.boots), q.two_tone ? rgba8(q.boot_trim) : 0u }); } return k; };
    auto ball_of = [&] { int e = -1; for (const Inst& q : s->instances()) for (int then = 0; then < PropBank::kBalls; ++then) for (const auto& d : s->props.ball[then]) for (const AtlasRect& r : d) if (q.pal == ROW_PROPS && q.u == r.x && q.v == r.y && q.w == r.w) e = then; return e; };
    show({ 2012, Season::Asked }); const auto old_boots = worn(); CHECK(s->then() && old_boots.size() == 6 && ball_of() == 1, "%zu pairs, ball %d", old_boots.size(), ball_of());
    const int made = s->looks_made();
    show({ 2015, Season::Asked }); const auto new_boots = worn(); CHECK(!s->then() && new_boots.size() == 4 && ball_of() == 0, "%zu pairs, ball %d", new_boots.size(), ball_of());
    CHECK(s->looks_made() == made + 22, "everybody is dressed afresh: %d", s->looks_made() - made);
    for (const auto& q : new_boots) CHECK(q.second == 0u && !old_boots.count(q));
    for (const uint32_t c : { 0x2C2830u, 0xE9E3D6u, 0xC9553Cu, 0x3B5C86u }) CHECK(new_boots.count({ rgba8(hex(c)), 0u }), "%06X", c);
    show({}); CHECK(!s->then() && worn() == new_boots && ball_of() == 0, "nobody knows the year: a match of today");
    for (const auto& q : old_boots) { const Rgb c = from_rgba8(q.first); CHECK(std::max({ c.r, c.g, c.b }) - std::min({ c.r, c.g, c.b }) < 0.12f, "leather is black, white or silver"); }
    std::set<std::vector<uint8_t>> faces; int gold = 0, black = 0;
    for (int p = 0; p < kBallPhases; ++p) { const Image8 b = make_ball(0, p, 1); faces.insert(b.px); for (uint8_t v : b.px) { gold += v == PX_BALL_G; black += v == PX_BALL_K; } CHECK(b.px != make_ball(0, p).px); }
    CHECK(faces.size() >= 4 && gold >= kBallPhases && black >= kBallPhases * 2, "%zu faces, %d golden and %d black pixels", faces.size(), gold, black);
}

// A diving header, an overhead kick, a keeper on one knee and one who throws everything in its way.
static void test_strikes() {
    for (const double rate : { 30.0, 60.0, 144.0 }) {
        auto s = std::make_unique<Scene>(); s->build_art(); dress_demo(*s);
        StoryRunner run; run.restart(*s, 0); run.run_to(*s, StoryMatch::kStart[StoryMatch::Diving] - 0.3, 960, 540);
        std::map<int, std::set<int>> seen; float brow = 99.0f, boot = 99.0f, high = 0.0f, scoop = 0.0f, low = 9.0f, chest = 0.0f; int upright = 0, scoops = 0; std::map<uint32_t, float> before;
        while (run.t < StoryMatch::kLoop - 0.1) {
            run.step(*s, 1.0 / rate, 960, 540);
            const World& w = s->world();
            for (int i = 0; i < w.count; ++i) {
                const Animator& a = s->actor(i); const AnimOut& o = a.out(); const Man& m = w.men[i];
                seen[o.anim].insert(o.frame);
                const float tc = a.since_contact(); const bool now = tc >= 0.0f && before[m.uid] < 0.0f; before[m.uid] = tc < 8.0f ? tc : -9.0f;
                const SpriteFrame& f = s->people.get(o.anim, o.frame, o.dir, s->look(i).build);
                const Vec2 ball = to_art(s->ball.x, s->ball.y, s->ball.z) - s->spot(i);
                if (now && o.anim == A_DIVE_HEAD) brow = std::min(brow, (ball - Vec2{ static_cast<float>(f.head_x + kHeadMidX), static_cast<float>(f.crown + 8) - o.lift }).len());
                if (now && o.anim == A_BICYCLE) { boot = std::min(boot, (ball - s->boot_near_ball(i)).len()); high = s->ball.z; upright += std::cos(static_cast<float>(o.dir) * kPi / 4.0f) > -0.5f; }
                if (o.anim == A_GK_SCOOP && o.frame > 0) { ++scoops; scoop = std::max(scoop, a.clip() ? (ball - f.hands).len() : 0.0f); if (o.frame == 1) low = std::min(low, s->ball.z); if (o.frame == 3) chest = std::max(chest, s->ball.z); }
            }
        }
        CHECK(seen[A_DIVE_HEAD].size() >= (rate < 40.0 ? 6u : 8u) && brow < 11.0f, "at %.0f Hz: %zu frames of a diving header, the ball %.1f px from the middle of his head", rate, seen[A_DIVE_HEAD].size(), static_cast<double>(brow));
        CHECK(seen[A_BICYCLE].size() >= (rate < 40.0 ? 6u : 7u) && boot < 7.0f && high > 1.3f && upright == 0, "at %.0f Hz: %zu frames of an overhead kick, the ball %.1f px from the boot, %.2f m up, his back to the goal", rate, seen[A_BICYCLE].size(), static_cast<double>(boot), static_cast<double>(high));
        CHECK(seen[A_GK_SCOOP].size() >= (rate < 40.0 ? 4u : 5u) && scoops > 0 && scoop < 9.0f && low < 0.30f && chest > 0.40f, "at %.0f Hz: down on one knee, the ball %.1f px from his gloves, from %.2f to %.2f m", rate, static_cast<double>(scoop), static_cast<double>(low), static_cast<double>(chest));
        CHECK(seen[A_GK_STAR].size() >= (rate < 40.0 ? 3u : 4u) && !seen[A_GK_CATCH].empty(), "at %.0f Hz: arms and legs wide in %zu frames", rate, seen[A_GK_STAR].size());
        if (rate == 60.0) std::printf("  ball %.1f px from the brow, %.1f px from the boot %.2f m up, %.1f px from the gloves at most\n", static_cast<double>(brow), static_cast<double>(boot), static_cast<double>(high), static_cast<double>(scoop));
    }
    // What the flight says, one man and one ball: only a shot at the goal from close by, only behind his back, only by those who do such things.
    auto kick = [](uint32_t uid, float look, float dir, float height, float speed, float x, bool runs, Strike told) {
        World w = lone_man(runs ? 6.0f * std::cos(look) : 0.0f, runs ? 6.0f * std::sin(look) : 0.0f); Man& m = w.men[0]; m.uid = uid; m.facing = look; m.x = x; m.y = 1.0f;
        w.ball = { x + 0.4f, 1.0f, height, 0, 0, 0, -1, true };
        Animator a; a.reset(m); for (int i = 0; i < 30; ++i) { w.time += 1.0 / 120.0; a.update(1.0f / 120.0f, m, w); }
        w.next_touch = { w.time + 0.12, uid, height, speed, 0.0f, dir, 14.0f, { x + 0.4f, 1.0f, height }, { x, 1.0f } }; w.strike = told; w.strike_at = w.next_touch.time;
        for (int i = 0; i < 4; ++i) { w.time += 1.0 / 120.0; a.update(1.0f / 120.0f, m, w); }
        return a.out().anim;
    };
    uint32_t acrobat = 0, timid = 0;
    for (uint32_t u = 1; u < 4000 && !(acrobat && timid); ++u) { const bool x = mix32(u ^ 0xACE5u) % 100u < 25u, y = mix32(u ^ 0xD1FEu) % 100u < 55u; if (x && y && !acrobat) acrobat = u; if (!x && !y && !timid) timid = u; }
    CHECK(kick(acrobat, kPi, 0.0f, 1.7f, 18.0f, 43.0f, false, STRIKE_ANY) == A_BICYCLE && kick(timid, kPi, 0.0f, 1.7f, 18.0f, 43.0f, false, STRIKE_ANY) == A_HEADER);
    CHECK(kick(acrobat, 0.0f, 0.0f, 1.7f, 18.0f, 43.0f, false, STRIKE_ANY) == A_HEADER && kick(acrobat, kPi, 0.0f, 1.7f, 9.0f, 43.0f, false, STRIKE_ANY) == A_HEADER && kick(acrobat, kPi, 0.0f, 1.7f, 18.0f, 20.0f, false, STRIKE_ANY) == A_HEADER, "facing it, softly, or from far away it is a header");
    CHECK(kick(acrobat, 0.0f, 0.1f, 0.95f, 12.0f, 46.0f, true, STRIKE_ANY) == A_DIVE_HEAD && kick(timid, 0.0f, 0.1f, 0.95f, 12.0f, 46.0f, true, STRIKE_ANY) == A_VOLLEY && kick(acrobat, 0.0f, 0.1f, 0.95f, 21.0f, 46.0f, true, STRIKE_ANY) == A_VOLLEY && kick(acrobat, 0.0f, 0.1f, 0.95f, 12.0f, 10.0f, true, STRIKE_ANY) == A_VOLLEY);
    CHECK(kick(timid, 0.0f, 0.1f, 0.95f, 12.0f, 10.0f, false, STRIKE_DIVING) == A_DIVE_HEAD && kick(timid, 0.0f, 0.1f, 1.7f, 12.0f, 10.0f, false, STRIKE_OVERHEAD) == A_BICYCLE, "what the game calls it counts");
    { // the words themselves, in the list of events: one second before, at the kick, long after
        Drama d; World w = quiet_world(); DramaCues c; c.told = true; GameEvent e[2] = { { w.time + 0.2, 1, 92, 0, 3 }, { w.time + 0.1, 2, 167, 1, 0 } }; c.events = e; c.event_count = 2;
        d.update(0.016f, w, c); CHECK(w.strike == STRIKE_DIVING && std::fabs(w.strike_at - e[0].at) < 1e-6 && w.spread);
        w.strike = STRIKE_ANY; w.spread = false; e[0].id = 839; e[1].at = w.time + 0.9; d.update(0.016f, w, c); CHECK(w.strike == STRIKE_OVERHEAD && !w.spread);
        w.strike = STRIKE_ANY; e[0].at = w.time - 1.0; d.update(0.016f, w, c); CHECK(w.strike == STRIKE_ANY);
    }
    { // he lies there; the game lets him run on: he is up sooner
        float lay[2] = {};
        for (int fast = 0; fast < 2; ++fast) {
            World w = lone_man(6.0f, 0.0f); Man& m = w.men[0]; m.uid = 42; m.x = 40.0f; Animator a; a.reset(m); run_man(a, w, 0.4f);
            w.ball = { m.x + 1.6f, 0.0f, 0.95f, 0, 0, 0, -1, true }; w.next_touch = { w.time + 0.1, 42u, 0.95f, 12.0f, 0.0f, 0.0f, 14.0f, { m.x + 1.0f, 0.0f, 0.95f }, { m.x + 0.6f, 0.0f } }; w.strike = STRIKE_DIVING; w.strike_at = w.next_touch.time;
            for (int i = 0; i < 400; ++i) { w.time += 1.0 / 120.0; if (i > 24) { w.next_touch = {}; w.strike = STRIKE_ANY; m.vx = fast ? 6.0f : 0.0f; } m.x += m.vx / 120.0f; a.update(1.0f / 120.0f, m, w); lay[fast] += a.out().anim == A_DIVE_HEAD ? 1.0f / 120.0f : 0.0f; }
        }
        CHECK(lay[0] > 0.7f && lay[1] > 0.35f && lay[1] < lay[0] - 0.2f, "%.2f s, and %.2f s when he runs on", static_cast<double>(lay[0]), static_cast<double>(lay[1]));
    }
}

// After a goal: five ways to be glad, and now and then all of them in a ring. Then the game goes on and it is over.
static void test_joy() {
    std::map<int, int> shown; int rings = 0, crowds = 0; float tight = 99.0f, wide = 0.0f;
    for (uint32_t u = 1; u <= 60; ++u) {
        Drama d; World w = quiet_world(); w.count = 22; w.score_home = 1;
        Vec2 at[22];
        for (int i = 0; i < 22; ++i) { Man& m = w.men[i]; m.uid = i == 9 ? 5000u + u : 100u + static_cast<uint32_t>(i); m.side = static_cast<uint8_t>(i / 11); m.role = static_cast<uint8_t>(FM3D_ROLE_ACTIVE | (i % 11 == 0 ? FM3D_ROLE_GK : 0)); at[i] = i % 11 == 0 ? Vec2{ i ? 51.0f : -50.0f, 0.0f } : Vec2{ 30.0f + static_cast<float>(i % 11) * 1.6f, (i < 11 ? 1.0f : -1.0f) * (3.0f + static_cast<float>(i % 5) * 2.4f) }; }
        const World calm = w; bool in_ring = false; int most = 0, hugs = 0;
        const Drama::Way way = Drama::way_of(5000u + u);
        std::set<int> acts;
        for (int k = 0; k < 60 * 11; ++k) {
            const double t = w.time + 1.0 / 60.0; w = calm; w.time = t;
            for (int i = 0; i < 22; ++i) { w.men[i].x = at[i].x; w.men[i].y = at[i].y; }
            w.ball = { 54.0f, 1.0f, 0.0f, 0, 0, 0, -1, true };
            DramaCues c; c.goal_age = 0.1f + static_cast<float>(k) / 60.0f; c.goal_side = 0; c.scorer = 5000u + u; c.live = true;
            d.update(1.0f / 60.0f, w, c);
            acts.insert(w.men[9].act);
            int ring = 0; float mx = 0, my = 0;
            for (int i = 0; i < 22; ++i) { CHECK(std::isfinite(w.men[i].x) && std::isfinite(w.men[i].y) && std::fabs(w.men[i].x) < 56.0f && std::fabs(w.men[i].y) < 37.0f, "man %d is at %.1f %.1f", i, static_cast<double>(w.men[i].x), static_cast<double>(w.men[i].y)); ring += w.men[i].act == ACT_HUDDLE; hugs += w.men[i].act == ACT_HUG; CHECK(i < 11 || w.men[i].act == ACT_NONE, "somebody of the other side is glad"); }
            most = std::max(most, ring); (void)mx; (void)my;
            if (ring >= 5 && c.goal_age > 9.0f) { in_ring = true; for (int i = 0; i < 11; ++i) for (int j = i + 1; j < 11; ++j) if (w.men[i].act == ACT_HUDDLE && w.men[j].act == ACT_HUDDLE) { const float q = std::hypot(w.men[i].x - w.men[j].x, w.men[i].y - w.men[j].y); tight = std::min(tight, q); wide = std::max(wide, q); } }
        }
        const int act = way == Drama::Knees ? ACT_KNEES : (way == Drama::Plane ? ACT_PLANE : (way == Drama::Fists ? ACT_FISTS : (way == Drama::Wide ? ACT_WIDE : ACT_PUMP)));
        CHECK(acts.count(act) && d.parties == 1, "scorer %u was to show %d and did not", u, act);
        CHECK(in_ring == Drama::ring_for(5000u + u, 1) && d.huddles == static_cast<int>(in_ring), "scorer %u: %d in a ring", u, most);
        rings += in_ring; crowds += !in_ring && hugs > 60; ++shown[act];
        w.cut = true; for (int i = 0; i < 22; ++i) w.men[i].act = ACT_NONE; // the next passage
        DramaCues c; d.update(1.0f / 60.0f, w, c);
        for (int i = 0; i < 22; ++i) CHECK(w.men[i].act == ACT_NONE, "man %d is still at it", i);
    }
    CHECK(shown.size() == 5 && rings > 8 && rings < 40 && crowds > 15, "%zu ways, %d rings, %d hugs", shown.size(), rings, crowds);
    CHECK(tight > 1.1f && wide < 3.9f, "in the ring from %.2f to %.2f m apart", static_cast<double>(tight), static_cast<double>(wide));
    for (Act a : { ACT_WIDE, ACT_PUMP, ACT_HUDDLE }) { // every picture of the three is shown
        World w = lone_man(0, 0); Animator an; an.reset(w.men[0]); std::set<int> frames; int id = -1;
        for (int i = 0; i < 480; ++i) { w.time += 1.0 / 120.0; w.men[0].act = static_cast<uint8_t>(a); w.men[0].act_t = static_cast<float>(i) / 120.0f; an.update(1.0f / 120.0f, w.men[0], w); id = an.out().anim; frames.insert(an.out().frame); }
        CHECK(static_cast<int>(frames.size()) == kFrameCount[id], "%s: %zu of %d", anim_name(id), frames.size(), kFrameCount[id]);
    }
    std::printf("  60 scorers: %d on their knees, %d with wings, %d fists, %d arms wide, %d pump a fist; %d times all in a ring\n", shown[ACT_KNEES], shown[ACT_PLANE], shown[ACT_FISTS], shown[ACT_WIDE], shown[ACT_PUMP], rings);
}

// Long hair and the shirt move with every step, twice in a full turn of the legs, and hang when he stands.
static void test_wind() {
    const SpriteBank& b = bank();
    for (int a : { A_RUN, A_SPRINT, A_DRIBBLE, A_CELEB_RUN, A_GK_CARRY }) { int turns = 0; for (int f = 0; f < 8; ++f) turns += hair_flies(a, f) != hair_flies(a, (f + 1) & 7); CHECK(turns == 4, "%s: %d", anim_name(a), turns); }
    for (int f = 0; f < 8; ++f) CHECK(!hair_flies(A_WALK, f) && !hair_flies(A_IDLE, f) && !hair_flies(A_GK_READY, f));
    int flown = 0, still = 0;
    for (int d = 0; d < kDirs; ++d) {
        const Look l{ 1, HC_BROWN, HS_LONG }, q{ 1, HC_BROWN, HS_SHORT };
        flown += b.head(l, d, true).x != b.head(l, d).x || b.head(l, d, true).y != b.head(l, d).y;
        still += b.head(q, d, true).x == b.head(q, d).x && b.head(q, d, true).y == b.head(q, d).y;
    }
    CHECK(flown == kDirs && still == kDirs);
    float most = 0.0f, least = 9.0f; for (int f = 0; f < 8; ++f) { const float t = make_pose(A_SPRINT, f).tail; most = std::max(most, t); least = std::min(least, t); CHECK(make_pose(A_WALK, f).tail == 0.0f && make_pose(A_RUN, f).tail < most + 1.0f); }
    CHECK(most > least + 1.0f, "the shirt stands out between %.1f and %.1f px", static_cast<double>(least), static_cast<double>(most));
    std::set<int> widths; for (int f = 0; f < 8; ++f) widths.insert(b.get(A_SPRINT, f, 0).img.w);
    CHECK(widths.size() >= 3);
}
