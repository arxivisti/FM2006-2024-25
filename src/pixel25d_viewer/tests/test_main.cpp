// =============================================================================
// test_main.cpp - what the viewer promises, checked.
//
//   pixel25d_tests [group ...]      no argument runs every group
// CC0-1.0.
// =============================================================================
#include <atomic>
#include <cstdio>
#include <functional>
#include <limits>
#include <map>
#include <set>
#include <thread>

#include "../src/selftest.h"

#include <dxgidebug.h>
#include <malloc.h>
#include <new>
#include <psapi.h>

using namespace px;

// Everything the viewer allocates comes through here, and a test may count what its own thread asks for.
static thread_local bool      g_counting = false;
static thread_local long long g_news = 0;
void* operator new(size_t n) { g_news += g_counting; if (void* p = std::malloc(n ? n : 1)) return p; throw std::bad_alloc(); }
void  operator delete(void* p) noexcept { std::free(p); }
void  operator delete(void* p, size_t) noexcept { std::free(p); }
template <class F> static long long news_of(F f) { const long long was = g_news; g_counting = true; f(); g_counting = false; return g_news - was; }

static int g_checks = 0, g_failed = 0;
#define CHECK(cond, ...)                                                        \
    do {                                                                        \
        ++g_checks;                                                             \
        if (!(cond)) {                                                          \
            ++g_failed;                                                         \
            std::printf("  FAILED %s:%d  %s  ", std::strstr(__FILE__, "juice") ? "test_juice.h" : (std::strstr(__FILE__, "retro") ? "test_retro.h" : (std::strstr(__FILE__, "eras") ? "test_eras.h" : "test_main.cpp")), __LINE__, #cond); \
            std::printf("" __VA_ARGS__);                                        \
            std::printf("\n");                                                  \
        }                                                                       \
    } while (0)

// -----------------------------------------------------------------------------
// The contract, read at offsets written down by hand, not taken from the header.
// -----------------------------------------------------------------------------
static std::vector<uint8_t> raw_section() {
    std::vector<uint8_t> b(1936, 0);
    auto u32 = [&](size_t at, uint32_t v) { std::memcpy(&b[at], &v, 4); };
    auto f32 = [&](size_t at, float v) { std::memcpy(&b[at], &v, 4); };
    auto u64 = [&](size_t at, uint64_t v) { std::memcpy(&b[at], &v, 8); };
    u32(0, 0x33444D46u); u32(4, 2u); u32(8, 1936u); u32(12, 8u); u32(16, 1u); u32(24, 4321u);
    const size_t f = 64;
    u64(f + 0, 123456789ull); u32(f + 8, 77u); u32(f + 12, 4032u); u32(f + 16, 9u); f32(f + 20, 104.0f); f32(f + 24, 67.0f);
    b[f + 28] = 2; b[f + 29] = 3; b[f + 30] = 1; b[f + 31] = 24;
    u32(f + 32, 41000u); u32(f + 36, 39000u); u32(f + 60, 555u); f32(f + 48, 1.25f);
    b[f + 54] = 6; b[f + 55] = 2; b[f + 56] = 5; b[f + 57] = 20; b[f + 58] = 11; b[f + 59] = 15;
    const size_t ball = f + 96;
    f32(ball + 0, 12.5f); f32(ball + 4, -7.25f); f32(ball + 8, 1.75f); f32(ball + 12, 20.0f); u32(ball + 36, 9u); b[ball + 44] = 1;
    for (int i = 0; i < 24; ++i) {
        const size_t p = f + 144 + 72 * static_cast<size_t>(i);
        const float  k = static_cast<float>(i);
        f32(p + 0, -40.0f + k); f32(p + 4, 20.0f - k); f32(p + 8, 0.1f * k); f32(p + 12, 1.0f + k); f32(p + 16, 2.0f + k); f32(p + 20, 0.5f);
        u32(p + 24, 9000u + static_cast<uint32_t>(i)); u32(p + 28, 0xAABBCCFFu); u32(p + 32, 0x112233FFu); u32(p + 36, 0x445566FFu); u32(p + 40, 0x778899FFu); u32(p + 44, 0x010203FFu);
        b[p + 48] = i < 11 ? 0 : (i < 22 ? 1 : (i == 22 ? 2 : 3)); b[p + 49] = static_cast<uint8_t>(i + 1); b[p + 50] = (i == 0 || i == 11) ? 3 : 1; b[p + 51] = static_cast<uint8_t>(i % 14);
        u32(p + 52, 765u); u32(p + 56, 800u); b[p + 60] = 188; b[p + 61] = 82;
        std::memcpy(&b[p + 62], "SURNAME", 8);
    }
    return b;
}

static void test_contract() {
    std::vector<uint8_t> raw = raw_section();
    auto*                shm = reinterpret_cast<Fm3dSharedMemory*>(raw.data());
    Fm3dMatchFrame       f{};
    uint32_t             seq = 0;
    CHECK(fm3d_shm_read_frame(shm, &f, &seq) && seq == 8u);
    CHECK(f.timestamp_us == 123456789ull && f.tick_id == 77u && f.match_clock_sec == 4032u && f.event_flags == 9u);
    CHECK(f.pitch_length_m == 104.0f && f.pitch_width_m == 67.0f && f.match_phase == 2 && f.score_home == 3 && f.score_away == 1 && f.player_count == 24);
    CHECK(f.stadium_capacity == 41000u && f.attendance == 39000u && f.wind_dir_rad == 1.25f && f.stadium_id == 555u);
    CHECK(f.weather_type == 6 && f.wind_strength == 2 && f.pitch_condition == 5 && f.kickoff_hour == 20 && f.month == 11 && f.context_flags == 15);
    CHECK(f.ball.x == 12.5f && f.ball.y == -7.25f && f.ball.z == 1.75f && f.ball.vx == 20.0f && f.ball.owner_slot == 9 && f.ball.valid == 1);
    for (int i = 0; i < 24; ++i) {
        const Fm3dPlayer& p = f.players[i];
        const float       k = static_cast<float>(i);
        CHECK(p.x == -40.0f + k && p.y == 20.0f - k && p.z == 0.1f * k && p.vx == 1.0f + k && p.vy == 2.0f + k && p.facing_rad == 0.5f, "man %d", i);
        CHECK(p.uid == 9000u + static_cast<uint32_t>(i) && p.kit_primary_rgba == 0xAABBCCFFu && p.kit_secondary_rgba == 0x112233FFu && p.kit_shorts_rgba == 0x445566FFu &&
              p.kit_socks_rgba == 0x778899FFu && p.kit_number_rgba == 0x010203FFu);
        CHECK(p.shirt_number == i + 1 && p.anim_hint == i % 14 && p.nation_id == 765u && p.second_nation_id == 800u && p.height_cm == 188 && p.weight_kg == 82 && !std::strcmp(p.short_name, "SURNAME"));
    }
    auto refuses = [&](size_t at, uint32_t v) { auto c = raw; std::memcpy(&c[at], &v, 4); Fm3dMatchFrame g{}; return !fm3d_shm_read_frame(reinterpret_cast<Fm3dSharedMemory*>(c.data()), &g); };
    CHECK(refuses(0, 0u)); CHECK(refuses(4, 1u)); CHECK(refuses(4, 3u)); CHECK(refuses(8, 1680u)); CHECK(refuses(12, 7u), "odd counter: a write is under way");
    CHECK(from_contract(0xAABBCCFFu).r == hex(0xAABBCC).r && from_contract(0xAABBCCFFu).b == hex(0xAABBCC).b);

    // A writer that never rests must not hand out a frame made of two halves.
    std::vector<uint8_t> live(1936, 0);
    auto*                w = reinterpret_cast<Fm3dSharedMemory*>(live.data());
    fm3d_shm_init_header(w, 1u);
    std::atomic<bool> stop{ false };
    std::thread       writer([&] {
        Fm3dMatchFrame g{};
        for (uint32_t n = 1; !stop.load(); ++n) {
            g.tick_id = n; g.ball.x = static_cast<float>(n % 100000u);
            for (auto& p : g.players) { p.uid = n; p.x = static_cast<float>(n % 100000u); }
            fm3d_shm_write_frame(w, g);
            if (n % 7u == 0u) std::this_thread::yield();
        }
    });
    int        read = 0, torn = 0;
    const auto until = now_seconds() + 1.2;
    while (now_seconds() < until) {
        Fm3dMatchFrame g{};
        if (!fm3d_shm_read_frame(w, &g)) continue;
        ++read;
        for (const auto& p : g.players) if (p.uid != g.tick_id || p.x != g.ball.x) { ++torn; break; }
    }
    stop = true;
    writer.join();
    CHECK(read > 2000, "only %d frames read", read);
    CHECK(torn == 0, "%d of %d frames were torn", torn, read);

    // Dirty frames.
    const float nan = std::numeric_limits<float>::quiet_NaN(), inf = std::numeric_limits<float>::infinity();
    Fm3dMatchFrame d = f;
    d.player_count = 255; d.ball.x = nan; d.players[3].y = inf; d.players[4].facing_rad = nan; d.players[5].z = -inf; d.players[6].team_side = 9; d.players[7].anim_hint = 250;
    d.pitch_length_m = nan; d.pitch_width_m = 1.0e9f; d.wind_dir_rad = inf; d.weather_type = 99; d.pitch_condition = 99; d.kickoff_hour = 99; d.month = 0; d.match_phase = 99; d.ball.owner_slot = 5000;
    std::memset(d.players[8].short_name, 'X', 10);
    const FrameIssues is = sanitize(d);
    CHECK(is.bad_ball && is.bad_men == 1 && d.player_count == 24 && !d.ball.valid && !(d.players[3].role_flags & FM3D_ROLE_ACTIVE));
    CHECK(d.players[4].facing_rad == 0.0f && d.players[5].z == 0.0f && d.players[6].team_side == 0 && d.players[7].anim_hint == 0 && std::strlen(d.players[8].short_name) == 9);
    CHECK(d.pitch_length_m == 105.0f && d.pitch_width_m == 68.0f && std::isfinite(d.wind_dir_rad) && d.weather_type == 0 && d.kickoff_hour < 24 && d.month >= 1 && d.match_phase <= 5 && d.ball.owner_slot == -1);
}

// -----------------------------------------------------------------------------
static void test_shm() { // the read-only client against a private section
    wchar_t name[80];
    std::swprintf(name, 80, L"Local\\FM2006_Pixel25D_Unit_%lu", GetCurrentProcessId());
    ShmClient      c(name);
    Fm3dMatchFrame f{};
    CHECK(!c.poll(1.0, f) && c.status() == ShmClient::Status::NoGame && !c.attached());
    HANDLE h   = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(Fm3dSharedMemory), name);
    auto*  shm = static_cast<Fm3dSharedMemory*>(MapViewOfFile(h, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(Fm3dSharedMemory)));
    CHECK(!c.poll(2.0, f) && c.status() == ShmClient::Status::Idle, "all zero: created, not yet filled");
    fm3d_shm_init_header(shm, GetCurrentProcessId());
    CHECK(!c.poll(2.1, f) && c.attached() && c.status() == ShmClient::Status::Idle);
    CHECK(c.protection() == PAGE_READONLY, "protection %lu", c.protection());
    Fm3dMatchFrame out{};
    std::memcpy(&out, raw_section().data() + 64, sizeof(out));
    fm3d_shm_write_frame(shm, out);
    CHECK(!c.poll(2.2, f), "3D mode is off: nobody wants to be watched");
    shm->viewer_enabled = 1u;
    CHECK(c.poll(2.3, f) && c.status() == ShmClient::Status::Live && f.players[10].uid == 9010u);
    CHECK(!c.poll(2.4, f) && c.status() == ShmClient::Status::Live, "the same frame is not news");
    shm->viewer_enabled = 0u;
    c.poll(3.0, f);
    CHECK(c.status() == ShmClient::Status::Live, "a gap between highlights keeps the picture");
    c.poll(15.0, f);
    CHECK(c.status() == ShmClient::Status::Idle);
    shm->version = 3u;
    c.poll(15.1, f);
    CHECK(c.status() == ShmClient::Status::WrongVersion && c.seen_version() == 3u);
    shm->version = 2u;
    CHECK(shm->viewer_pid == 0u && shm->viewer_heartbeat_us == 0ull && shm->viewer_fps_x10 == 0u && shm->viewer_status == 0u);
    shm->shutdown_requested = 1u;
    c.poll(15.2, f);
    CHECK(!c.attached() && c.status() == ShmClient::Status::NoGame, "the game said goodbye");
    UnmapViewOfFile(shm);
    CloseHandle(h);

    DWORD before = 0, after = 0;
    GetProcessHandleCount(GetCurrentProcess(), &before);
    for (int i = 0; i < 200; ++i) {
        HANDLE s = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(Fm3dSharedMemory), name);
        auto*  v = static_cast<Fm3dSharedMemory*>(MapViewOfFile(s, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(Fm3dSharedMemory)));
        fm3d_shm_init_header(v, GetCurrentProcessId());
        { ShmClient k(name); k.poll(100.0 + i, f); CHECK(k.attached()); }
        UnmapViewOfFile(v);
        CloseHandle(s);
    }
    GetProcessHandleCount(GetCurrentProcess(), &after);
    CHECK(after <= before, "handles %lu -> %lu", before, after);
}

// -----------------------------------------------------------------------------
static void test_palette() {
    Kit a, b;
    a.shirt = tame(hex(0xD8262A)); a.pattern = KitPattern::Plain;
    b = a;
    b.shirt = tame(hex(0x2F63C9));
    const Look look{ 1, HC_BROWN, HS_SHORT, 0.0f };
    const Palette pa = make_player_palette(a, look, {}), pb = make_player_palette(b, look, {});
    // A new shirt colour may only reach the shirt and its sleeves.
    for (int i = 0; i < 256; ++i) {
        const bool shirt = i >= IX_JERSEY0 || (i >= IX_SLEEVE_L && i <= IX_SLEEVE_D) || (i >= IX_RSLEEVE_L && i <= IX_RSLEEVE_D);
        CHECK((pa[static_cast<size_t>(i)] != pb[static_cast<size_t>(i)]) == shirt, "slot %d", i);
    }
    Look dark = look;
    dark.skin = 5; dark.hair_color = HC_BLOND;
    const Palette pc = make_player_palette(a, dark, {});
    for (int i = 0; i < 256; ++i) {
        const bool body = (i >= IX_SKIN_L && i <= IX_HAIR_D) || i == IX_FOREARM || i == IX_FOREARM_D || i == IX_HAND || i == IX_HAND_D || i == IX_EYE || (i >= IX_FADE_L && i <= IX_MOUTH_D);
        if (pa[static_cast<size_t>(i)] != pc[static_cast<size_t>(i)]) CHECK(body, "skin and hair changed slot %d", i);
    }
    Kit gk = a;
    gk.keeper = true;
    const Palette pk = make_player_palette(gk, look, {});
    CHECK(pk[IX_FOREARM] == pk[IX_SLEEVE] && pk[IX_HAND] != pa[IX_HAND], "a keeper has long sleeves and gloves");

    for (int k = 1; k < static_cast<int>(KitPattern::Count); ++k) { // every pattern uses both colours, on both sides of the shirt
        int front = 0, back = 0;
        for (int v = 0; v < kJerseyV; ++v) for (int u = 0; u < kJerseyU; ++u) (u >= 4 && u < 12 ? front : back) += pattern_uses_trim(static_cast<KitPattern>(k), u, v);
        CHECK(front >= 6 && front <= 26 && back >= 6 && back <= 26, "pattern %d: front %d back %d", k, front, back);
    }
    auto order = [](const Ramp& r) { return luma(r.light) > luma(r.base) && luma(r.base) > luma(r.shade); };
    for (int s = 0; s < kSkinTones; ++s) { CHECK(order(skin_ramp(s))); if (s) CHECK(luma(skin_ramp(s).base) < luma(skin_ramp(s - 1).base) - 0.02f, "tone %d is not darker than the one before", s); }
    for (int s = 0; s < HC_COUNT; ++s) { CHECK(order(hair_ramp(s))); for (int o = 0; o < s; ++o) CHECK(color_distance(hair_ramp(s).base, hair_ramp(o).base) > 0.09f, "hair %d and %d look alike", o, s); }
    // A beard is a matter of the palette: none leaves the skin as it is, a full one covers jaw, lip and chin, a moustache the lip alone.
    auto zones = [&](uint8_t beard) { Look l = look; l.beard = beard; l.beard_color = HC_BLACK; return make_player_palette(a, l, {}); };
    const Palette clean = zones(BD_NONE), full = zones(BD_FULL), lip = zones(BD_MOUSTACHE), chin = zones(BD_GOATEE), rough = zones(BD_STUBBLE);
    for (Ix z : { IX_JAW, IX_LIP, IX_CHIN, IX_MOUTH }) CHECK(clean[z] == clean[IX_SKIN], "a shaved man has something in slot %d", z);
    CHECK(clean[IX_JAW_D] == clean[IX_SKIN_D] && clean[IX_MOUTH_D] == clean[IX_SKIN_D]);
    auto dim = [](const Palette& p, Ix z) { return luma(from_rgba8(p[z])); };
    CHECK(dim(full, IX_JAW) < dim(clean, IX_SKIN) * 0.5f && dim(full, IX_LIP) < dim(clean, IX_SKIN) * 0.5f && dim(full, IX_CHIN) < dim(clean, IX_SKIN) * 0.5f);
    CHECK(lip[IX_JAW] == clean[IX_JAW] && lip[IX_CHIN] == clean[IX_CHIN] && dim(lip, IX_LIP) < dim(clean, IX_SKIN) * 0.5f);
    CHECK(dim(chin, IX_CHIN) < dim(chin, IX_JAW) * 0.6f && dim(rough, IX_JAW) < dim(clean, IX_JAW) * 0.92f && dim(rough, IX_JAW) > dim(full, IX_JAW) * 1.5f);
    const Rgb outline = hex(kOutlineHex);
    for (int r = 0; r < 256; r += 51) for (int g = 0; g < 256; g += 51) for (int bl = 0; bl < 256; bl += 51) {
        const Rgb c = tame(hex(static_cast<uint32_t>(r << 16 | g << 8 | bl)));
        CHECK(c.r >= 0.1f && c.r <= 0.96f && c.g >= 0.1f && c.g <= 0.96f && c.b >= 0.1f && c.b <= 0.96f);
        CHECK(order(ramp_of(c)));
        const float hi = std::max({ c.r, c.g, c.b }), lo = std::min({ c.r, c.g, c.b });
        CHECK((hi - lo) / hi < 0.90f, "still acid: %02X%02X%02X", r, g, bl);
        if (luma(hex(static_cast<uint32_t>(r << 16 | g << 8 | bl))) > 0.2f) CHECK(color_distance(ramp_of(c).base, outline) > 0.35f);
    }
    // The two demo teams, their keepers and the grass tell apart at a glance.
    DemoMatch demo;
    Fm3dMatchFrame f{};
    demo.advance(0.0, [&](const Fm3dMatchFrame& g, double) { f = g; });
    const Rgb kits[4] = { tame(from_contract(f.players[1].kit_primary_rgba)), tame(from_contract(f.players[12].kit_primary_rgba)), tame(from_contract(f.players[0].kit_primary_rgba)), tame(from_contract(f.players[11].kit_primary_rgba)) };
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < i; ++j) CHECK(color_distance(kits[i], kits[j]) > 0.60f, "kits %d and %d: %.2f", i, j, static_cast<double>(color_distance(kits[i], kits[j])));
        CHECK(color_distance(kits[i], hex(0x7FA35A)) > 0.40f, "kit %d on grass", i);
    }
}

// -----------------------------------------------------------------------------
static const SpriteBank& bank() {
    static Atlas      atlas;
    static SpriteBank b;
    static const bool once = (b.build(atlas), true);
    (void)once;
    return b;
}

static void test_sprites() {
    Atlas      atlas;
    SpriteBank people;
    PropBank   props;
    CrowdBank  fans;
    HudBank    hud;
    people.build(atlas); props.build(atlas); fans.build(atlas); hud.build(atlas);
    CHECK(!atlas.overflow);
    const Palette pal = make_player_palette(Kit{}, Look{}, {});
    std::set<uint8_t> used;
    for (int a = 0; a < A_COUNT; ++a) for (int f = 0; f < kFrameCount[a]; ++f) for (int d = 0; d < kDirs; ++d) {
        const SpriteFrame& s = people.get(a, f, d);
        CHECK(!s.clipped, "%s %d dir %d", anim_name(a), f, d);
        CHECK(s.img.w >= 9 && s.img.w <= 40 && s.img.h >= 9 && s.img.h <= (a == A_SIGNAL ? 44 : 38), "%s %d dir %d: %dx%d", anim_name(a), f, d, s.img.w, s.img.h);
        int open = 0, solid = 0;
        for (int y = -1; y <= s.img.h; ++y) for (int x = -1; x <= s.img.w; ++x) {
            const uint8_t v = s.img.get(x, y);
            if (!v) { for (auto [i, j] : { std::pair{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }) { const uint8_t o = s.img.get(x + i, y + j); open += o != 0 && o != IX_OUTLINE; } continue; }
            ++solid;
            used.insert(v);
        }
        CHECK(open == 0, "%s %d dir %d: %d gaps in the contour", anim_name(a), f, d, open);
        CHECK(solid > 90, "%s %d dir %d: only %d pixels", anim_name(a), f, d, solid);
        const int lowest = s.oy + s.img.h; // row below the contour of the boots
        if (a <= A_PASS || a == A_GK_READY || a == A_GK_CATCH || a == A_THROW) CHECK(lowest >= -1 && lowest <= 6, "%s %d dir %d stands at %d", anim_name(a), f, d, lowest);
        CHECK(atlas.sheet.get(s.atlas_x + s.img.w / 2, s.atlas_y + s.img.h - 1) == s.img.get(s.img.w / 2, s.img.h - 1));
    }
    for (uint8_t v : used) CHECK((pal[v] >> 24) == 255u, "slot %d has no colour", v);
    CHECK(used.count(IX_CUFF) && used.count(IX_SOCK_TRIM) && used.count(IX_COLLAR) && used.count(IX_BOOT));

    for (int d = 0; d < kDirs; ++d) { // the size that was asked for: about 20 x 28, head about two fifths
        const SpriteFrame& s = people.get(A_IDLE, 0, d);
        const int top = std::min(s.oy, s.crown), height = s.oy + s.img.h - top, width = std::max(s.ox + s.img.w, s.head_x + 14) - std::min(s.ox, s.head_x + 2);
        CHECK(height >= 26 && height <= 31, "dir %d is %d high", d, height);
        CHECK(width >= 12 && width <= 22, "dir %d is %d wide", d, width);
    }
    for (int a : { A_WALK, A_RUN, A_SPRINT, A_DRIBBLE }) for (int d = 0; d < kDirs; ++d) for (int f = 0; f < kFrameCount[a]; ++f) { // eight different frames
        const Image8 &p = people.get(a, f, d).img, &q = people.get(a, (f + 1) % kFrameCount[a], d).img;
        CHECK(p.w != q.w || p.h != q.h || p.px != q.px, "%s dir %d repeats frame %d", anim_name(a), d, f);
    }
    for (int h = 0; h < HS_COUNT; ++h) for (int d = 0; d < kDirs; ++d) {
        const Image8 m = make_head(h, d);
        const auto   eyes = std::count(m.px.begin(), m.px.end(), static_cast<uint8_t>(IX_EYE));
        CHECK((d >= 5) == (eyes == 0), "haircut %d dir %d has %d eye pixels", h, d, static_cast<int>(eyes));
        for (int e = 0; e < h; ++e) CHECK(make_head(e, d).px != m.px, "haircuts %d and %d look the same", e, h);
        const bool jaw = std::count_if(m.px.begin(), m.px.end(), [](uint8_t v) { return v >= IX_JAW && v <= IX_CHIN_D; }) >= (d < 5 ? 5 : 0);
        CHECK(jaw && (d < 5) == (make_head(h, d, true).px != m.px), "haircut %d dir %d: nowhere for a beard to grow", h, d);
    }
    // The sixteen figures: each a pixel taller than the one before, broad ones broader, none of them torn.
    forge::Bench bench;
    int tall_at[6] = {}, wide_at[3] = {};
    for (int b = 0; b < kBuilds; ++b) {
        const forge::Figure fig = forge::figure_of(b);
        CHECK(build_index(build_tall(b), build_wide(b)) == b);
        for (int a = 0; a < A_COUNT; ++a) for (int f = 0; f < kFrameCount[a]; ++f) for (int d = (a + b) % 4; d < kDirs; d += 4) {
            const SpriteFrame s = forge::render(make_pose(a, f), d, fig, bench);
            CHECK(!s.clipped && s.img.w <= 44 && s.img.h <= 48, "figure %d %s %d dir %d: %dx%d", b, anim_name(a), f, d, s.img.w, s.img.h);
            int open = 0;
            for (int y = 0; y < s.img.h; ++y) for (int x = 0; x < s.img.w; ++x) if (!s.img.get(x, y)) for (auto [i, j] : { std::pair{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }) { const uint8_t o = s.img.get(x + i, y + j); open += o != 0 && o != IX_OUTLINE; }
            CHECK(open == 0, "figure %d %s %d dir %d: %d gaps in the contour", b, anim_name(a), f, d, open);
        }
        const SpriteFrame s = forge::render(make_pose(A_IDLE, 0), 2, fig, bench);
        if (build_wide(b) == 1) tall_at[build_tall(b) + 2] = s.oy + s.img.h - s.crown;
        if (build_tall(b) == 0) wide_at[build_wide(b)] = s.img.w;
    }
    for (int i = 1; i < 6; ++i) CHECK(tall_at[i] == tall_at[i - 1] + 1, "heights %d and %d: %d and %d pixels", i - 3, i - 2, tall_at[i - 1], tall_at[i]);
    CHECK(wide_at[0] < wide_at[1] && wide_at[1] < wide_at[2], "%d %d %d pixels wide", wide_at[0], wide_at[1], wide_at[2]);
    // In the background and at once: the same sheet, and nothing left over.
    Atlas other; SpriteBank late;
    late.build(other);
    CHECK(late.ready(kNormalBuild) && !late.ready(0) && &late.get(A_RUN, 0, 0, 0) == &late.get(A_RUN, 0, 0), "until a figure is drawn the ordinary one stands in");
    late.start_rest(); late.wait();
    int pages = 0;
    while (!late.settle(other, [&](int, int, const Image8& p) { ++pages; CHECK(p.w == Atlas::kPageW && p.h == Atlas::kPageH); }, 1)) CHECK(pages < kBuilds);
    CHECK(!late.overflow() && pages <= kBuilds && late.fullest() < Atlas::kPageH - 40, "the fullest page has %d of %d rows", late.fullest(), Atlas::kPageH);
    people.start_rest(); people.wait(); people.settle(atlas, [](int, int, const Image8&) {});
    CHECK(other.sheet.px.size() == atlas.sheet.px.size() && std::equal(other.sheet.px.begin(), other.sheet.px.begin() + static_cast<std::ptrdiff_t>(Atlas::kPagesH) * other.sheet.w, atlas.sheet.px.begin()), "two runs draw different sheets");
    std::printf("  heights %d..%d px, widths %d..%d px, fullest page %d of %d rows\n", tall_at[0], tall_at[5], wide_at[0], wide_at[2], late.fullest(), Atlas::kPageH);
    std::set<std::vector<uint8_t>> faces;
    for (int p = 0; p < kBallPhases; ++p) faces.insert(make_ball(0, p).px);
    CHECK(faces.size() >= 6, "the ball shows only %d different faces", static_cast<int>(faces.size())); // a football looks the same after half a turn
}

// -----------------------------------------------------------------------------
static World lone_man(float vx, float vy, uint8_t role = FM3D_ROLE_ACTIVE) {
    World w;
    w.count = 1; w.live = true; w.time = 10.0;
    w.men[0].uid = 42; w.men[0].role = role; w.men[0].vx = vx; w.men[0].vy = vy;
    w.ball = { 30.0f, 0.0f, 0.0f, 0, 0, 0, -1, true };
    return w;
}
static AnimOut run_man(Animator& a, World& w, float seconds, float dt = 1.0f / 120.0f) {
    AnimOut o;
    for (float t = 0; t < seconds; t += dt) { w.time += static_cast<double>(dt); w.men[0].x += w.men[0].vx * dt; w.men[0].y += w.men[0].vy * dt; o = a.update(dt, w.men[0], w); }
    return o;
}

// Everything a man may do for joy.
static bool joyful(int a) { return a == A_CELEB_JUMP || a == A_CELEB_RUN || a == A_FISTS || a == A_PLANE || a == A_HUG || a == A_KNEES || a == A_WIDE || a == A_PUMP || a == A_HUDDLE; }

static void test_anim() {
    { // gaits follow speed
        const struct { float v; AnimId a; } k[] = { { 0.0f, A_IDLE }, { 1.2f, A_WALK }, { 3.6f, A_RUN }, { 7.5f, A_SPRINT } };
        for (const auto& c : k) { World w = lone_man(c.v, 0); Animator a; a.reset(w.men[0]); const AnimOut o = run_man(a, w, 1.5f); CHECK(o.anim == c.a && o.dir == (c.v > 0.5f ? 0 : 0), "%.1f m/s gives %s", static_cast<double>(c.v), anim_name(o.anim)); }
    }
    for (float edge : { 0.42f, 1.8f, 5.0f }) { // noise around a threshold must not make the legs flicker
        World w = lone_man(edge, 0);
        Animator a; a.reset(w.men[0]);
        Rng r(3); int changes = 0; AnimId last = A_COUNT;
        for (int i = 0; i < 1200; ++i) { w.men[0].vx = edge + r.range(-0.55f, 0.55f); const AnimOut o = run_man(a, w, 1.0f / 120.0f); if (last != A_COUNT && o.anim != last) ++changes; last = o.anim; }
        CHECK(changes <= 4, "%d changes of gait in ten seconds around %.2f m/s", changes, static_cast<double>(edge));
    }
    for (float v : { 1.3f, 3.0f, 4.4f, 6.5f, 9.0f }) { // legs turn with the ground covered
        World w = lone_man(v, 0);
        Animator a; a.reset(w.men[0]);
        run_man(a, w, 1.0f);
        const AnimId g = a.gait();
        float turned = 0.0f, last = a.phase();
        const float x0 = w.men[0].x;
        for (int i = 0; i < 240; ++i) { run_man(a, w, 1.0f / 120.0f); float d = a.phase() - last; if (d < -0.5f) d += 1.0f; turned += d; last = a.phase(); }
        const float metres = (w.men[0].x - x0) / turned;
        CHECK(std::fabs(metres / cycle_length(g) - 1.0f) < 0.03f, "%.1f m/s: %.2f m per cycle, wanted %.2f", static_cast<double>(v), static_cast<double>(metres), static_cast<double>(cycle_length(g)));
    }
    { // the drawn direction: right sector, and no dithering between two of them
        for (int d = 0; d < 8; ++d) { const float h = static_cast<float>(d) * kPi / 4.0f; World w = lone_man(4 * std::cos(h), 4 * std::sin(h)); Animator a; a.reset(w.men[0]); CHECK(run_man(a, w, 1.0f).dir == d, "heading %d", d); }
        World w = lone_man(4, 0); Animator a; a.reset(w.men[0]);
        Rng r(9); int changes = 0, last = -1;
        for (int i = 0; i < 1200; ++i) { const float h = kPi / 8.0f + r.range(-0.09f, 0.09f); w.men[0].vx = 4 * std::cos(h); w.men[0].vy = 4 * std::sin(h); const int d = run_man(a, w, 1.0f / 120.0f).dir; if (last >= 0 && d != last) ++changes; last = d; }
        CHECK(changes <= 1, "%d turns on the border of two views", changes);
    }
    { // the boot arrives with the ball, whatever the action and however late we learn of it
        const struct { float height, speed, rise; AnimId want; int frame; } k[] = { { 0.0f, 12.0f, 0.5f, A_PASS, 3 }, { 0.1f, 24.0f, 3.0f, A_KICK, 3 }, { 0.7f, 22.0f, 2.0f, A_VOLLEY, 3 }, { 2.1f, 14.0f, 1.0f, A_HEADER, 3 } };
        for (const auto& c : k) for (float lead : { 0.30f, 0.12f, 0.05f }) {
            World w = lone_man(3, 0);
            w.ball.x = 1.0f;
            Animator a; a.reset(w.men[0]);
            run_man(a, w, 0.5f);
            w.next_touch = { w.time + static_cast<double>(lead), 42, c.height, c.speed, c.rise, 0.0f, 1.0f, { w.men[0].x + 1.0f, 0.0f, c.height }, { w.men[0].x, 0.0f } };
            const double when = w.next_touch.time;
            AnimOut o;
            while (w.time < when + 0.004) o = run_man(a, w, 1.0f / 240.0f, 1.0f / 240.0f);
            CHECK(o.anim == c.want && o.frame == c.frame, "height %.1f lead %.2f: %s frame %d", static_cast<double>(c.height), static_cast<double>(lead), anim_name(o.anim), o.frame);
            w.next_touch.time = -1.0;
            o = run_man(a, w, 1.2f);
            CHECK(o.anim == A_RUN, "back to running, not %s", anim_name(o.anim));
        }
    }
    { // a slide stays on the grass even when the game reports height for it
        World w = lone_man(6, 0); Animator a; a.reset(w.men[0]); run_man(a, w, 0.4f);
        w.men[0].hint = FM3D_ANIM_TACKLE; w.men[0].z = 0.9f;
        int seen = 0;
        for (int i = 0; i < 60; ++i) { const AnimOut o = run_man(a, w, 1.0f / 120.0f); if (o.anim == A_SLIDE) { ++seen; CHECK(o.lift == 0.0f); } }
        CHECK(seen > 40);
        run_man(a, w, 1.0f);
        CHECK(a.out().anim != A_SLIDE, "one hint, one slide");
    }
    for (int facing : { 0, 4 }) for (float side : { -1.0f, 1.0f }) { // the keeper goes to the side the ball goes
        World w = lone_man(0, 0, FM3D_ROLE_ACTIVE | FM3D_ROLE_GK);
        w.ball.x = facing == 0 ? 12.0f : -12.0f; w.ball.y = 0.0f;
        Animator a; w.men[0].facing = facing == 0 ? 0.0f : kPi; a.reset(w.men[0]); run_man(a, w, 0.6f);
        CHECK(a.out().anim == A_GK_READY && a.out().dir == facing);
        w.ball.y = side * 3.0f; w.men[0].vy = side * 4.0f; w.men[0].z = 0.8f; w.men[0].hint = FM3D_ANIM_GK_DIVE;
        const AnimOut o = run_man(a, w, 0.22f);
        CHECK(is_dive(o.anim));
        const float hands = bank().get(o.anim, 3, o.dir).hands.y - bank().get(o.anim, 3, o.dir).boot_l.y;
        CHECK(hands * side > 0.0f, "facing %d, ball to %.0f: hands at %.1f", facing, static_cast<double>(side), static_cast<double>(hands));
        run_man(a, w, 2.0f); // the game keeps saying so, he does not dive again
        CHECK(!is_dive(a.out().anim));
    }
    { // celebration, on the run and on the spot
        World w = lone_man(4, 0); w.men[0].hint = FM3D_ANIM_CELEBRATE; Animator a; a.reset(w.men[0]);
        CHECK(run_man(a, w, 0.5f).anim == A_CELEB_RUN);
        w.men[0].vx = 0;
        const AnimId stands = run_man(a, w, 1.0f).anim;
        CHECK(joyful(stands) && stands != A_CELEB_RUN && stands != A_PLANE);
        w.phase = FM3D_PHASE_REPLAY; // the same words of the game while it repeats the goal: he is playing, not cheering
        CHECK(run_man(a, w, 0.5f).anim == A_IDLE);
        w.men[0].vx = 4;
        CHECK(run_man(a, w, 0.5f).anim == A_RUN);
        std::set<int> ways, cheers;
        for (uint32_t u = 1; u < 60; ++u) { World q = lone_man(4, 0); q.men[0].uid = u; q.men[0].hint = FM3D_ANIM_CELEBRATE; Animator b; b.reset(q.men[0]); ways.insert(run_man(b, q, 0.4f).anim); q.men[0].vx = 0; cheers.insert(run_man(b, q, 0.8f).anim); }
        CHECK(ways == (std::set<int>{ A_CELEB_RUN, A_PLANE }) && cheers == (std::set<int>{ A_CELEB_JUMP, A_FISTS, A_WIDE, A_PUMP }));
    }
    { // a ball in the air: the man beside the one who heads it goes up as well, a team mate and a man far away do not
        for (int who = 0; who < 3; ++who) {
            World w = lone_man(0, 0); w.count = 2;
            w.men[1] = w.men[0]; w.men[1].uid = 77; w.men[1].x = 0.9f; w.men[1].side = who == 1 ? FM3D_SIDE_HOME : FM3D_SIDE_AWAY; w.men[0].side = FM3D_SIDE_HOME;
            if (who == 2) w.men[1].x = 4.0f;
            w.ball = { w.men[1].x, 0.0f, 2.3f, 0, 0, 0, -1, true };
            Animator a; a.reset(w.men[0]); run_man(a, w, 0.3f);
            w.next_touch = { w.time + 0.25, 77, 2.4f, 12.0f, 1.0f, 0.0f, 9.0f, { w.men[1].x, 0.0f, 2.4f }, { w.men[1].x, 0.0f } };
            bool up = false; float top = 0.0f;
            for (int i = 0; i < 60; ++i) { const AnimOut o = run_man(a, w, 1.0f / 120.0f); up = up || o.anim == A_HEADER; top = std::max(top, o.lift); }
            CHECK(up == (who == 0) && (top > 2.0f) == (who == 0), "case %d: %s", who, up ? "jumps" : "stands");
        }
    }
    { // what a keeper does with his hands
        World w = lone_man(0, 0, FM3D_ROLE_ACTIVE | FM3D_ROLE_GK);
        w.men[0].x = -48.0f; w.ball = { -46.2f, 0.3f, 0.0f, 0, 0, 0, 0, true }; w.men[0].hands = true; // FM lets it lie beside him
        Animator a; a.reset(w.men[0]);
        CHECK(run_man(a, w, 0.1f).anim == A_GK_CATCH && a.in_hands());
        CHECK(run_man(a, w, 2.0f).anim == A_GK_CATCH && a.out().frame == 3, "he stands with it");
        w.men[0].vx = 3.5f; w.ball.vx = 3.5f;
        for (int i = 0; i < 60; ++i) { w.ball.x = w.men[0].x + 1.6f; run_man(a, w, 1.0f / 60.0f); }
        CHECK(a.out().anim == A_GK_CARRY, "he runs with it: %s", anim_name(a.out().anim));
        for (const auto& [speed, want] : { std::pair{ 26.0f, A_GK_PUNT }, { 9.0f, A_GK_THROW } }) {
            World q = w; q.men[0].vx = 0; q.men[0].hands = true; Animator b; b.reset(q.men[0]); run_man(b, q, 1.5f);
            q.next_touch = { q.time + 0.2, 42, 0.9f, speed, 2.0f, 0.0f, 0.4f, { q.ball.x, 0.0f, 0.9f }, { q.men[0].x, 0.0f } };
            bool seen = false; for (int i = 0; i < 40; ++i) seen = run_man(b, q, 1.0f / 120.0f).anim == want || seen;
            CHECK(seen, "at %.0f m/s no %s", static_cast<double>(speed), anim_name(want));
        }
        World q = lone_man(0, 0, FM3D_ROLE_ACTIVE | FM3D_ROLE_GK); q.ball = { 1.0f, 0.0f, 2.2f, 0, 0, 0, -1, true }; Animator b; b.reset(q.men[0]); run_man(b, q, 0.3f);
        q.men[0].act = ACT_PUNCH;
        CHECK(run_man(b, q, 0.2f).anim == A_GK_PUNCH && b.out().lift > 1.0f);
        run_man(b, q, 1.0f); CHECK(b.out().anim != A_GK_PUNCH, "one blow, not a fight");
    }
    { // breath: fresh men stand upright at the start, late in the match and after sprints hands go to hips and knees
        int early = 0, late = 0, bent = 0;
        for (uint32_t u = 1; u <= 120; ++u) for (int when = 0; when < 2; ++when) {
            World w = lone_man(when ? 7.5f : 0.0f, 0); w.men[0].uid = u; w.clock = when ? 5000u : 60u; w.ball.x = -45.0f;
            Animator a; a.reset(w.men[0]); run_man(a, w, when ? 7.0f : 0.1f, 1.0f / 60.0f);
            w.men[0].vx = 0; const AnimId o = run_man(a, w, 2.5f, 1.0f / 60.0f).anim;
            (when ? late : early) += o == A_TIRED || o == A_BENT; bent += when && o == A_BENT;
        }
        CHECK(early < 45 && late > 75 && bent > 20, "%d of 120 at the start, %d at the end, %d of them bent", early, late, bent);
    }
}

// -----------------------------------------------------------------------------
static void test_buffer() {
    { // 15 steps a second, published 60 times, shown 144 times: even motion
        SnapshotBuffer b; World w; double t = 0, pub = 0; Fm3dMatchFrame f{};
        f.player_count = 2; f.ball.valid = 1; f.players[0].uid = 1; f.players[1].uid = 2; f.players[0].role_flags = f.players[1].role_flags = 1;
        float last = 0, worst = 0, least = 9; int n = 0;
        for (int i = 0; i < 144 * 4; ++i) {
            t = i / 144.0;
            while (pub <= t) { const float s = static_cast<float>(std::floor(pub * 15.0 + 1e-6) / 15.0); f.players[0].x = -30 + 6 * s; f.ball.x = -20 + 14 * s; f.timestamp_us = static_cast<uint64_t>(pub * 1e6); b.push(f, pub); pub += 1.0 / 60.0; }
            if (!b.sample(t, 1.0 / 144.0, w)) continue;
            if (t > 1.0) { const float v = (w.men[0].x - last) * 144.0f; worst = std::max(worst, v); least = std::min(least, v); ++n; }
            last = w.men[0].x;
        }
        CHECK(n > 300 && worst < 7.6f && least > 4.4f, "a steady 6 m/s was shown as %.2f to %.2f", static_cast<double>(least), static_cast<double>(worst));
        CHECK(b.delay() > 0.12 && b.delay() < 0.25, "delay %.3f", b.delay());
    }
    auto frame = [](double t, float x) {
        Fm3dMatchFrame f{};
        f.player_count = 22; f.ball.valid = 1; f.ball.x = x; f.timestamp_us = static_cast<uint64_t>(t * 1e6);
        for (int i = 0; i < 22; ++i) { f.players[i].uid = 100u + static_cast<uint32_t>(i); f.players[i].x = x + static_cast<float>(i); f.players[i].y = static_cast<float>(i) - 11.0f; f.players[i].role_flags = 1; }
        return f;
    };
    { // a new highlight is cut to, never slid to
        SnapshotBuffer b; World w; int cuts = 0; bool between = false;
        for (int i = 0; i < 240; ++i) {
            const double t = i / 60.0;
            if (i % 4 == 0) b.push(frame(t, i < 120 ? -40 + 0.02f * static_cast<float>(i) : 20 + 0.02f * static_cast<float>(i)), t);
            if (b.sample(t, 1.0 / 60.0, w)) { cuts += w.cut; between = between || (w.men[5].x > -30 && w.men[5].x < 20); }
        }
        CHECK(cuts == 1 && !between, "%d cuts", cuts);
    }
    { // a pause is not a cut, and nobody lurches when play goes on
        SnapshotBuffer b; World w; int cuts = 0; float last = 0, jump = 0;
        for (int i = 0; i < 900; ++i) {
            const double t = i / 60.0; const float s = i < 200 ? static_cast<float>(i) : (i < 700 ? 200.0f : static_cast<float>(i - 500));
            if (i % 4 == 0) b.push(frame(t, -40 + 0.08f * s), t);
            if (b.sample(t, 1.0 / 60.0, w)) { cuts += w.cut; if (i > 5) jump = std::max(jump, std::fabs(w.men[0].x - last)); last = w.men[0].x; }
        }
        CHECK(cuts == 0 && jump < 0.25f, "%d cuts, largest move %.2f m", cuts, static_cast<double>(jump));
    }
    { // broken numbers leave no trace; reordered slots keep their men
        SnapshotBuffer b; World w; Rng r(1); bool ok = true;
        for (int i = 0; i < 300; ++i) {
            const double t = i / 60.0; Fm3dMatchFrame f = frame(t, -20 + 0.05f * static_cast<float>(i));
            if (r.below(3) == 0) f.ball.x = std::numeric_limits<float>::quiet_NaN();
            if (r.below(3) == 0) f.players[r.below(22)].y = std::numeric_limits<float>::infinity();
            if (i > 150) std::swap(f.players[2], f.players[17]);
            b.push(f, t);
            if (!b.sample(t, 1.0 / 60.0, w)) continue;
            ok = ok && std::isfinite(w.ball.x) && w.ball.valid && !w.cut;
            for (int k = 0; k < w.count; ++k) ok = ok && std::isfinite(w.men[k].x) && std::fabs(w.men[k].y - (static_cast<float>(w.men[k].uid) - 111.0f)) < 0.01f;
        }
        CHECK(ok);
    }
    { // touches of the demo are found, to the right men, before they are shown
        DemoMatch d; SnapshotBuffer b; World w; std::vector<Touch> seen; float lead = 9;
        for (int i = 0; i < 60 * 9; ++i) {
            const double t = i / 60.0;
            d.advance(t, [&](const Fm3dMatchFrame& f, double at) { b.push(f, at); });
            if (!b.sample(t, 1.0 / 60.0, w) || w.next_touch.time < 0) continue;
            if (seen.empty() || seen.back().time != w.next_touch.time) { seen.push_back(w.next_touch); lead = std::min(lead, static_cast<float>(w.next_touch.time - w.time)); }
        }
        const uint32_t who[3] = { 700100u + DemoMatch::kCarrier * 37u, 700100u + DemoMatch::kWinger * 37u, 700100u + DemoMatch::kScorer * 37u };
        const double   when[3] = { DemoMatch::kPassAt, DemoMatch::kCrossAt, DemoMatch::kVolleyAt };
        int            hit = 0;
        for (const Touch& s : seen) for (int k = 0; k < 3; ++k) hit += s.uid == who[k] && std::fabs(s.time - when[k]) < 0.08;
        CHECK(hit == 3, "%d of 3 touches", hit);
        CHECK(lead > 0.09f, "shortest warning %.3f s", static_cast<double>(lead));
    }
}

// -----------------------------------------------------------------------------
// The whole demo, looked at the way a viewer would: where is the ball?
// -----------------------------------------------------------------------------
static void test_ball() {
    for (const double rate : { 60.0, 144.0 }) {
        auto s = std::make_unique<Scene>();
        s->build_art();
        dress_demo(*s);
        DemoRunner run;
        run.restart(*s, 0);
        Gpu gpu;
        CHECK(gpu.init(true, false) && gpu.offscreen(1280, 720) && s->upload(gpu));
        s->camera.base_zoom = 2;
        int   dribble = 0, contacts = 0, goals = 0, banner = 0, dives = 0, outside = 0, frames = 0;
        float far_boot = 0, far_contact = 0, jump = 0, mood = 0;
        double far_boot_at = 0, jump_at = 0; std::string strikes;
        Vec2  last{}; bool had = false, net = false; float last_age = 99, last_tc[24], near_[24]; std::fill(last_tc, last_tc + 24, 9.0f); std::fill(near_, near_ + 24, 99.0f);
        double sum_boot = 0;
        std::set<int> kinds;
        while (run.t < 14.9) {
            run.step(*s, 1.0 / rate, 1280, 720);
            if (!run.world.live) continue;
            ++frames;
            const auto& b = s->ball;
            const Vec2  at = to_art(b.x, b.y, b.z);
            for (int i = 0; i < run.world.count; ++i) {
                const Animator& a = s->actor(i);
                kinds.insert(a.out().anim);
                const Vec2 man = to_art(run.world.men[i].x, run.world.men[i].y);
                const float gap = (at - man - s->boot_near_ball(i)).len();
                if (b.holder == i && a.carrying() && !a.busy()) { // rolls no further than a stride from the boot, and on the grass
                    ++dribble; sum_boot += static_cast<double>(gap);
                    if (gap > far_boot) { far_boot = gap; far_boot_at = run.t; }
                    CHECK(b.z < 0.02f, "a dribbled ball %.2f m up at %.2f", static_cast<double>(b.z), run.t);
                }
                const float tc = a.since_contact();
                if (tc > -1.2f / static_cast<float>(rate) && tc < 1.0f / static_cast<float>(rate)) near_[i] = std::min(near_[i], gap); // the frames right at the strike
                if (tc >= 1.0f / static_cast<float>(rate) && last_tc[i] < 1.0f / static_cast<float>(rate)) { ++contacts; far_contact = std::max(far_contact, near_[i]); strikes += std::string(" ") + anim_name(a.out().anim) + " " + std::to_string(near_[i]).substr(0, 4); near_[i] = 99.0f; }
                last_tc[i] = tc;
                dives += is_dive(a.out().anim);
            }
            if (const float v = (at - last).len() * static_cast<float>(rate); had && !run.world.cut && v > jump) { jump = v; jump_at = run.t; }
            last = at;
            had  = true;
            if (s->goal_age() < last_age && s->goal_age() < 0.05f) ++goals;
            last_age = s->goal_age();
            banner += s->goal_age() < 4.0f;
            net  = net || s->net(1).moving();
            mood = std::max(mood, s->mood());

            s->draw(gpu, 1280, 720);
            const Inst *ball = nullptr, *shade = nullptr; int nearest = 1 << 20;
            for (const Inst& q : s->instances()) {
                for (const auto& set : s->props.ball) for (const auto& d : set) for (const AtlasRect& r : d) if (q.u == r.x && q.v == r.y && q.w == r.w) ball = &q;
                for (const auto& era : s->props.ball_up) for (const auto& set : era) for (const auto& d : set) for (const AtlasRect& r : d) if (q.u == r.x && q.v == r.y && q.w == r.w) ball = &q; // high up it is larger
            }
            CHECK(!ball || ball->w == kBallCell + (b.z > 5.2f ? 2 : (b.z > 2.8f ? 1 : 0)), "a ball of %d pixels at %.1f m", ball ? ball->w : 0, static_cast<double>(b.z));
            const AtlasRect& want = s->props.shadow_ball[clampv(static_cast<int>(b.z / 1.7f), 0, 3)]; // smaller the higher it flies
            for (const Inst& q : s->instances()) if (ball && q.u == want.x && q.v == want.y && q.w == want.w && std::abs(q.x - ball->x) < nearest) { shade = &q; nearest = std::abs(q.x - ball->x); }
            const int z = s->camera.zoom(s->stadium, 1280, 720);
            if (ball && static_cast<float>(ball->y) + (b.z * kPxZ + 14.0f) * static_cast<float>(z) < 720.0f) { // a ball at the lower edge has its shadow outside
                CHECK(shade && std::abs((ball->x + ball->w * z / 2) - (shade->x + shade->w * z / 2)) <= z, "shadow beside the ball at %.2f", run.t);
                if (shade) { // the gap between the two is the height, nothing else
                    const float gap = static_cast<float>((shade->y + shade->h * z / 2) - (ball->y + (kBallCell - (ball->w > kBallCell ? 1 : 2)) * z)) / static_cast<float>(z);
                    CHECK(std::fabs(gap - b.z * kPxZ) <= 1.6f, "%.1f px between ball and shadow for a height of %.1f px at %.2f", static_cast<double>(gap), static_cast<double>(b.z * kPxZ), run.t);
                }
            }
            const bool followed = s->goal_age() < 0.8f || s->goal_age() > 9.0f; // in between the picture belongs to the scorer
            if (followed && (!ball || ball->x < 0 || ball->y < 0 || ball->x + 7 * z > 1280 || ball->y + 7 * z > 720)) ++outside;
        }
        CHECK(dribble > static_cast<int>(rate * 3.5), "%d frames of dribbling", dribble);
        CHECK(far_boot < 12.6f && sum_boot / dribble < 7.5, "the ball was %.1f px from the boot at %.2f", static_cast<double>(far_boot), far_boot_at);
        CHECK(contacts == 3 && far_contact < (rate < 100.0 ? 6.0f : 4.5f), // a slow display catches the ball a little before or after
              "%d strikes, worst gap %.1f px:%s", contacts, static_cast<double>(far_contact), strikes.c_str());
        CHECK(jump < 420.0f, "the ball leapt at %.0f px/s at %.2f", static_cast<double>(jump), jump_at);
        CHECK(goals == 1 && banner > static_cast<int>(rate * 3.5) && net && mood > 0.8f, "goals %d", goals);
        CHECK(s->scorer() == 700100u + DemoMatch::kScorer * 37u);
        CHECK(dives > static_cast<int>(rate * 0.8));
        CHECK(outside < frames / 50, "ball out of the picture for %d of %d frames", outside, frames);
        for (AnimId a : { A_DRIBBLE, A_SPRINT, A_RUN, A_KICK, A_VOLLEY, A_SLIDE, A_GK_READY, A_CELEB_RUN, A_CELEB_JUMP }) CHECK(kinds.count(a), "%s never appears in the demo", anim_name(a));
        CHECK(s->stadium_builds() == 1);
        std::printf("  at %.0f Hz: ball %.1f px from the boot on average while dribbling, %.1f at most; at the strike%s\n", rate, sum_boot / dribble, static_cast<double>(far_boot), strikes.c_str());
    }
}

// -----------------------------------------------------------------------------
static void test_looks() {
    std::vector<uint8_t> file(16 + 3 * 8);
    auto u32 = [&](size_t at, uint32_t v) { std::memcpy(&file[at], &v, 4); };
    u32(0, 0x50414D46u); u32(4, 1u); u32(8, 3u);
    const uint32_t id[3] = { 10u, 500u, 90000u };
    for (size_t i = 0; i < 3; ++i) { u32(16 + i * 8, id[i]); file[20 + i * 8] = static_cast<uint8_t>(i + 1); file[21 + i * 8] = static_cast<uint8_t>(i); file[22 + i * 8] = static_cast<uint8_t>(i + 2); file[23 + i * 8] = 1; }
    AppearanceCache c;
    CHECK(c.parse(file.data(), file.size()) && c.size() == 3 && c.find(500u) && c.find(500u)->skin == 2 && !c.find(501u) && !c.find(0u));
    const RawLook r = resolve_raw_look(90000u, 765u, 0u, &c);
    CHECK(r.known && r.skin == 3 && r.hair_color == 2 && r.hair_style == 4);
    auto bad = file; bad[0] = 0; CHECK(!c.parse(bad.data(), bad.size()));
    bad = file; bad[4] = 2; CHECK(!c.parse(bad.data(), bad.size()));
    CHECK(!c.parse(file.data(), file.size() - 1) && !c.parse(file.data(), 7) && !c.parse(nullptr, 0));
    bad = file; std::swap_ranges(bad.begin() + 16, bad.begin() + 24, bad.begin() + 24); CHECK(!c.parse(bad.data(), bad.size()), "unsorted");
    int styles[HS_COUNT] = {}, tones[kSkinTones] = {}, beards[BD_COUNT] = {};
    for (uint32_t u = 1; u < 6000; ++u) {
        const Look a = to_look(resolve_raw_look(u, 765u, 0u, nullptr), u), b = to_look(resolve_raw_look(u, 765u, 0u, nullptr), u);
        CHECK(a.skin == b.skin && a.hair_style == b.hair_style && a.hair_color == b.hair_color);
        ++styles[a.hair_style]; ++tones[a.skin]; ++beards[a.beard];
    }
    for (int i : { HS_BALD, HS_SHORT, HS_MEDIUM, HS_LONG, HS_AFRO, HS_BAND, HS_BUZZ, HS_QUIFF, HS_CURLY }) CHECK(styles[i] > 20, "style %d: %d", i, styles[i]);
    for (int i = 0; i < kSkinTones; ++i) CHECK(tones[i] > 20, "tone %d: %d", i, tones[i]);
    for (int i = 0; i < BD_COUNT; ++i) CHECK(beards[i] > 20, "beard %d: %d", i, beards[i]);
    AppearanceCache real;
    if (real.load(L"assets\\player_appearance.bin")) { CHECK(real.size() == 285117u); std::printf("  player_appearance.bin: %zu players\n", real.size()); }
}

// The file of the traits: every way it can be spoilt, everybody who is not in it, and the figures.
static void test_traits() {
    auto make = [](const std::vector<TraitTable::Player>& men, const std::vector<uint32_t>& nations, uint32_t cards) {
        std::vector<uint8_t> f(sizeof(TraitTable::Header) + men.size() * 8 + nations.size() * 4 + nations.size() * cards * 4);
        size_t at = sizeof(TraitTable::Header);
        if (!men.empty()) std::memcpy(&f[at], men.data(), men.size() * 8);
        at += men.size() * 8;
        if (!nations.empty()) std::memcpy(&f[at], nations.data(), nations.size() * 4);
        at += nations.size() * 4;
        for (size_t n = 0; n < nations.size(); ++n) for (uint32_t c = 0; c < cards; ++c, at += 4) { const Traits t{ Traits::pack(static_cast<uint32_t>(n) & 7u, HC_BLACK, c % HS_COUNT, c % BD_COUNT, HC_BLACK, 0, 0, true) }; std::memcpy(&f[at], &t, 4); }
        TraitTable::Header h{ { 'P', '2', '5', 'T' }, 1u, static_cast<uint32_t>(men.size()), static_cast<uint32_t>(nations.size()), cards, 0u, {} };
        h.check = TraitTable::checksum(f.data() + sizeof(h), f.size() - sizeof(h));
        std::memcpy(f.data(), &h, sizeof(h));
        return f;
    };
    const Traits big{ Traits::pack(6, HC_BLACK, HS_DREADS, BD_LONG, HC_DARK, 194, 92, true) }, small{ Traits::pack(0, HC_RED, HS_CURLY, BD_NONE, HC_RED, 168, 60, true) }, plain{ Traits::pack(0, 0, 0, 0, 0, 201, 88, false) };
    CHECK(big.skin() == 6 && big.hair_color() == HC_BLACK && big.hair_style() == HS_DREADS && big.beard() == BD_LONG && big.beard_color() == HC_DARK && big.cm() == 194 && big.kg() == 92 && big.seen());
    CHECK(plain.cm() == 201 && !plain.seen() && Traits{ Traits::pack(1, 1, 1, 1, 1, 0, 0, true) }.cm() == 0);
    const auto file = make({ { 7u, big }, { 5000u, small }, { 1900000001u, plain } }, { 11u, 765u, 1651u }, 16);
    TraitTable t;
    CHECK(t.parse(file.data(), file.size()) && t.size() == 3 && t.nations() == 3 && t.find(7u) && t.find(5000u)->v == small.v && !t.find(8u) && !t.find(0u) && !t.find(4000000000u));
    CHECK(t.deal(765u, 5u) && t.deal(765u, 21u)->v == t.deal(765u, 5u)->v && !t.deal(766u, 0u));
    for (size_t cut : { size_t{ 0 }, size_t{ 31 }, file.size() - 1 }) CHECK(!t.parse(file.data(), cut));
    for (size_t at : { size_t{ 0 }, size_t{ 4 }, size_t{ 8 }, size_t{ 20 }, size_t{ 40 }, file.size() - 1 }) { auto bad = file; bad[at] ^= 0x41; CHECK(!t.parse(bad.data(), bad.size()) && t.size() == 0, "byte %zu spoilt and nobody noticed", at); }
    CHECK(!t.parse(make({ { 9u, big }, { 7u, small } }, { 1u }, 4).data(), 32 + 16 + 4 + 16), "not in order");
    CHECK(!t.parse(make({ { 9u, Traits{ 12u << 3 } } }, {}, 1).data(), 40) && !t.parse(make({ { 9u, Traits{ 7u << 11 } } }, {}, 1).data(), 40), "a colour or a beard that does not exist");
    CHECK(t.parse(file.data(), file.size()));

    // Who is in it looks as it says; what the game sends about his height comes first.
    const Look a = look_of({ 7u, 11u, 0u, 180, 76, false }, &t, nullptr), b = look_of({ 7u, 11u, 0u, 170, 61, false }, &t, nullptr);
    CHECK(a.skin == 6 && a.hair_style == HS_DREADS && a.beard == BD_LONG && a.beard_color == HC_DARK && build_tall(a.build) == 2 && build_wide(a.build) == 2 && build_tall(b.build) == -2 && build_wide(b.build) == 0);
    CHECK(build_tall(look_of({ 1900000001u, 765u, 0u, 180, 76, false }, &t, nullptr).build) == 3, "a height without a face");
    // Who is not gets a countryman's look, the same one every time; without the file, or from a nation nobody knows, still a whole man.
    std::set<int> cuts; int same = 0;
    for (uint32_t u = 100; u < 900; ++u) {
        const Look x = look_of({ u, 765u, 0u, 180, 76, false }, &t, nullptr), y = look_of({ u, 765u, 0u, 180, 76, false }, &t, nullptr);
        same += x.skin == y.skin && x.hair_style == y.hair_style && x.beard == y.beard && x.build == y.build && x.skin == 1;
        cuts.insert(x.hair_style);
        for (const TraitTable* table : { static_cast<const TraitTable*>(&t), static_cast<const TraitTable*>(nullptr) }) for (uint32_t nation : { 0u, 765u, 999999u }) {
            const Look z = look_of({ u, nation, 0u, 0, 0, (u & 1u) != 0u }, table, nullptr);
            CHECK(z.skin < kSkinTones && z.hair_style < HS_COUNT && z.hair_color < HC_COUNT && z.beard < BD_COUNT && z.beard_color < HC_COUNT && z.build < kBuilds, "man %u of nation %u is not whole", u, nation);
        }
    }
    CHECK(same == 800 && cuts.size() == HS_COUNT, "%d of 800 stay the same, %zu haircuts", same, cuts.size());
    // Centimetres and kilograms.
    const struct { int cm, kg, tall, wide; } k[] = { { 165, 60, -2, 1 }, { 172, 66, -2, 1 }, { 175, 70, -1, 1 }, { 181, 70, 0, 0 }, { 183, 78, 0, 1 }, { 188, 82, 1, 1 }, { 191, 95, 2, 2 }, { 196, 82, 2, 0 }, { 201, 93, 3, 1 } };
    for (const auto& q : k) { const int f = build_of(q.cm, q.kg, 1u, false); CHECK(build_tall(f) == q.tall && build_wide(f) == q.wide, "%d cm, %d kg: %d and %d", q.cm, q.kg, build_tall(f), build_wide(f)); }
    TraitTable real;
    if (real.load(L"assets\\pixel25d_player_traits.bin")) std::printf("  pixel25d_player_traits.bin: %zu players, %zu nations\n", real.size(), real.nations());
}

// -----------------------------------------------------------------------------
static ImageRgba render_demo(Gpu& gpu, Scene& s, int weather, double at, Camera::Mode mode, int zoom, int w, int h) {
    DemoRunner run;
    s.options.snap = true; s.camera.mode = mode; s.camera.base_zoom = zoom;
    run.restart(s, weather);
    run.run_to(s, at, w, h);
    s.draw(gpu, w, h);
    ImageRgba img;
    gpu.read_back(img);
    return img;
}
static void test_render() {
    struct Case { int weather; double at; Camera::Mode mode; int zoom; } const cases[] = { { 0, 8.2, Camera::Broadcast, 3 }, { 1, 5.7, Camera::Broadcast, 2 }, { 2, 9.4, Camera::Close, 2 }, { 0, 2.6, Camera::Wide, 3 } };
    ImageRgba first[4];
    for (int pass = 0; pass < 3; ++pass) { // the card, the card again, Windows' software device
        Gpu  gpu;
        auto s = std::make_unique<Scene>();
        CHECK(gpu.init(pass == 2, false), "%s", gpu.compile_log().c_str());
        CHECK(gpu.offscreen(1920, 1080));
        s->build_art();
        dress_demo(*s);
        CHECK(s->upload(gpu));
        if (pass != 1) std::printf("  %ls\n", gpu.adapter_name().c_str());
        for (int i = 0; i < 4; ++i) {
            const Case& c = cases[i];
            s->options.show_hud = c.mode != Camera::Wide; // there the board has larger pixels than the pitch
            const ImageRgba img = render_demo(gpu, *s, c.weather, c.at, c.mode, c.zoom, 1920, 1080);
            CHECK(img.w == 1920 && img.h == 1080);
            if (pass == 0) {
                first[i] = img;
                const int z = s->camera.zoom(s->stadium, 1920, 1080), hz = c.zoom;
                if (z != hz && s->options.show_hud) s->options.show_hud = false, first[i] = render_demo(gpu, *s, c.weather, c.at, c.mode, c.zoom, 1920, 1080);
                const ImageRgba& k = first[i];
                // Every art pixel is an even block of one colour: nothing was filtered.
                int uneven = 0; std::set<uint32_t> colors;
                const int ox = (1920 / 2) % z, oy = (1080 / 2) % z;
                for (int y = oy; y + z <= 1080; y += z) for (int x = ox; x + z <= 1920; x += z) {
                    const uint32_t v = k.px[k.at(x, y)]; colors.insert(v);
                    for (int j = 0; j < z; ++j) for (int n = 0; n < z; ++n) if (k.px[k.at(x + n, y + j)] != v) { ++uneven; j = z; break; }
                }
                CHECK(uneven == 0, "scene %d: %d uneven blocks at %dx", i, uneven, z);
                CHECK(colors.size() > 200, "scene %d has only %d colours", i, static_cast<int>(colors.size()));
            } else {
                if (s->camera.zoom(s->stadium, 1920, 1080) != c.zoom) { s->options.show_hud = false; }
                const ImageRgba again = s->options.show_hud ? img : render_demo(gpu, *s, c.weather, c.at, c.mode, c.zoom, 1920, 1080);
                int diff = 0, step = 0;
                for (size_t p = 0; p < again.px.size(); ++p) {
                    const uint32_t a = again.px[p], b = first[i].px[p];
                    if (a == b) continue;
                    ++diff;
                    for (int k = 0; k < 24; k += 8) step = std::max(step, std::abs(static_cast<int>((a >> k) & 255u) - static_cast<int>((b >> k) & 255u)));
                }
                // Two makers of hardware may round a half-transparent shadow differently, by one step of 255
                // each: at night four shadows, a mark on the turf and the light in the air lie on each other.
                if (pass == 1) CHECK(diff == 0, "scene %d differs in %d pixels on a second run", i, diff);
                else CHECK(step <= 3, "scene %d differs by %d steps on the software device", i, step);
            }
        }
    }
    const std::vector<uint8_t> png = encode_png(first[0]);
    CHECK(png.size() > 20000 && png.size() < 700000, "%zu bytes", png.size());
    write_file(L"build\\tmp\\roundtrip.png", png.data(), png.size()); // run_tests.py opens it with another decoder
    write_file(L"build\\tmp\\roundtrip.rgba", first[0].px.data(), first[0].px.size() * 4);
}

// -----------------------------------------------------------------------------
static void test_leaks() {
    // Direct3D's own debug layer counts what is alive and complains about misuse.
    Com<IDXGIInfoQueue> queue; Com<IDXGIDebug> debug;
    const HMODULE dll = LoadLibraryExW(L"dxgidebug.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    using GetFn = HRESULT(WINAPI*)(REFIID, void**);
    const GetFn get = dll ? reinterpret_cast<GetFn>(reinterpret_cast<void*>(GetProcAddress(dll, "DXGIGetDebugInterface"))) : nullptr;
    const bool  layer = get && SUCCEEDED(get(IID_PPV_ARGS(queue.put()))) && SUCCEEDED(get(IID_PPV_ARGS(debug.put())));
    CHECK(layer, "the debug layer is not installed: only reference counts were checked");
    static constexpr GUID kAll = { 0xe48ae283, 0xda80, 0x490b, { 0x87, 0xe6, 0x43, 0xe9, 0xa9, 0xcf, 0xda, 0x08 } };

    auto scene = std::make_unique<Scene>();
    scene->build_art();
    dress_demo(*scene);
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc); wc.lpfnWndProc = DefWindowProcW; wc.hInstance = GetModuleHandleW(nullptr); wc.lpszClassName = L"Pixel25DLeakTest";
    RegisterClassExW(&wc);
    auto extra = std::make_unique<Px25Extra>(sample_extra(sample_ground(56000, 3, 7, 3, 11), true)); // every other round as in the game
    DWORD handles[2] = {}, gdi[2] = {}, user[2] = {};
    auto count = [&](int i) {
        GetProcessHandleCount(GetCurrentProcess(), &handles[i]);
        gdi[i] = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS); user[i] = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
    };
    constexpr int kWarm = 10, kRounds = 50;
    ULONG left = 0;
    for (int i = 0; i < kWarm + kRounds; ++i) {
        if (i == kWarm) count(0); // the driver has loaded what it keeps
        const HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"", WS_OVERLAPPEDWINDOW, 0, 0, 640, 400, nullptr, nullptr, wc.hInstance, nullptr);
        {
            Gpu gpu;
            CHECK(gpu.init(false, layer) && gpu.attach(hwnd) && scene->upload(gpu), "round %d", i);
            scene->options.in_game = (i & 1) != 0; scene->extra = i & 1 ? extra.get() : nullptr; extra->stats.view = static_cast<uint8_t>(i / 2 % 4);
            DemoRunner run;
            run.restart(*scene, i % kDemoWeatherCount);
            for (int k = 0; k < 20; ++k) { run.step(*scene, 0.05, gpu.width(), gpu.height()); scene->draw(gpu, gpu.width(), gpu.height()); gpu.present(false); }
            gpu.resize(500 + i, 300 + i);
            scene->draw(gpu, gpu.width(), gpu.height());
            ImageRgba img;
            CHECK(gpu.read_back(img) && img.w == 500 + i);
            gpu.gpu_time();
            left += gpu.shutdown();
        }
        DestroyWindow(hwnd);
    }
    count(1);
    CHECK(left == 0, "%lu references to a device survived", left);
    CHECK(gdi[1] <= gdi[0] && user[1] <= user[0], "GDI %lu -> %lu, USER %lu -> %lu", gdi[0], gdi[1], user[0], user[1]);
    CHECK(handles[1] <= handles[0] + 6, "handles %lu -> %lu", handles[0], handles[1]); // drivers keep a few worker threads
    std::printf("  %d rounds: GDI %lu -> %lu, USER %lu -> %lu, handles %lu -> %lu\n", kRounds, gdi[0], gdi[1], user[0], user[1], handles[0], handles[1]);
    if (layer) {
        auto severe = [&] {
            int n = 0;
            for (UINT64 i = 0; i < queue->GetNumStoredMessages(kAll); ++i) {
                SIZE_T size = 0;
                queue->GetMessage(kAll, i, nullptr, &size);
                std::vector<uint8_t> raw(size);
                auto* m = reinterpret_cast<DXGI_INFO_QUEUE_MESSAGE*>(raw.data());
                if (FAILED(queue->GetMessage(kAll, i, m, &size)) || m->Severity > DXGI_INFO_QUEUE_MESSAGE_SEVERITY_WARNING) continue;
                if (++n <= 5) std::printf("  layer: %.*s\n", static_cast<int>(m->DescriptionByteLength), m->pDescription);
            }
            return n;
        };
        CHECK(severe() == 0, "Direct3D complained while drawing");
        queue->ClearStoredMessages(kAll);
        debug->ReportLiveObjects(kAll, static_cast<DXGI_DEBUG_RLO_FLAGS>(DXGI_DEBUG_RLO_SUMMARY | DXGI_DEBUG_RLO_IGNORE_INTERNAL));
        CHECK(severe() == 0, "objects are still alive");
    }
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
}

// -----------------------------------------------------------------------------
static double heap_kb() { // what our own code has allocated and not returned
    _HEAPINFO h{};
    double    sum = 0;
    while (_heapwalk(&h) == _HEAPOK) if (h._useflag == _USEDENTRY) sum += static_cast<double>(h._size);
    return sum / 1024.0;
}
static void test_memory() { // no debug layer here: it keeps a diary of its own
    auto scene = std::make_unique<Scene>();
    scene->build_art();
    dress_demo(*scene);
    auto priv = [] { PROCESS_MEMORY_COUNTERS_EX m{}; GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&m), sizeof(m)); return static_cast<double>(m.PrivateUsage) / 1048576.0; };
    // Restarts run on Windows' software device. The driver of a real card keeps about
    // 100 KB for every device ever made, even an empty one, and would hide our own sins.
    // A leak shows in every stretch of a run, so the quieter half counts.
    double mark[3] = {}, heap[3] = {};
    for (int i = 0; i < 70; ++i) { // start and stop the graphics again and again
        if (i == 10 || i == 40) { mark[i / 30] = priv(); heap[i / 30] = heap_kb(); }
        Gpu gpu;
        CHECK(gpu.init(true, false) && gpu.offscreen(1280, 720) && scene->upload(gpu));
        DemoRunner run;
        run.restart(*scene, i % kDemoWeatherCount);
        for (int k = 0; k < 4; ++k) { run.step(*scene, 0.1, 1280, 720); scene->draw(gpu, 1280, 720); }
    }
    mark[2] = priv(); heap[2] = heap_kb();
    const double restarts = std::min(mark[1] - mark[0], mark[2] - mark[1]);
    Gpu gpu; // and simply play on
    CHECK(gpu.init(false, false) && gpu.offscreen(1280, 720) && scene->upload(gpu));
    DemoRunner run;
    run.restart(*scene, 1);
    double frames = 99.0, ours = 99.0, was = 0.0, had = 0.0; // the card's driver takes memory in steps, more so while others use it: four stretches of 2000, a leak of ours is in each
    for (int k = 0; k <= 9000; ++k) {
        if (k >= 1000 && (k - 1000) % 2000 == 0) { const double now = priv(), mine = heap_kb(); if (k > 1000) { frames = std::min(frames, now - was); ours = std::min(ours, mine - had); } was = now; had = mine; }
        run.step(*scene, 1.0 / 60.0, 1280, 720); scene->draw(gpu, 1280, 720);
    }
    CHECK(restarts < 1.5, "thirty restarts cost %.2f MB", restarts); // the software device compiles and caches at its own pace
    CHECK(heap[2] - heap[1] < 64.0, "thirty restarts left %.0f KB on our heap", heap[2] - heap[1]);
    CHECK(frames < 0.5 && ours < 16.0, "2000 frames cost %.1f MB, %.0f KB of it ours", frames, ours);
    std::printf("  30 restarts: %+.2f MB (our heap %+.0f KB), 2000 frames on the card: %+.2f MB (our heap %+.0f KB)\n", restarts, heap[2] - heap[1], frames, ours);
}

// -----------------------------------------------------------------------------
static void test_scene() { // live telemetry blinks: the ground must not be rebuilt, the picture must stay whole
    auto s = std::make_unique<Scene>();
    s->build_art();
    s->options.home = "HOME";
    Gpu gpu;
    CHECK(gpu.init(true, false) && gpu.offscreen(960, 540) && s->upload(gpu));
    s->camera.base_zoom = 2;
    s->reset();
    DemoMatch d; SnapshotBuffer b; World w; Rng r(77);
    int early = 0;
    for (int i = 0; i < 60 * 14; ++i) {
        if (i == 60) early = s->stadium_builds();
        const double t = i / 60.0;
        d.advance(t, [&](const Fm3dMatchFrame& g, double at) {
            Fm3dMatchFrame f = g;
            if (r.below(3) == 0) { f.attendance = 0; f.stadium_capacity = 0; }
            if (r.below(4) == 0) f.context_flags = 0;
            if (r.below(4) == 0) f.pitch_length_m = std::numeric_limits<float>::quiet_NaN();
            if (r.below(5) == 0) for (auto& p : f.players) p.kit_primary_rgba = 0x000000FFu;
            b.push(f, at);
        });
        if (b.sample(t, 1.0 / 60.0, w)) { s->update(1.0f / 60.0f, w, 960, 540); if (i % 5 == 0) s->draw(gpu, 960, 540); }
    }
    CHECK(early >= 1 && early <= 2 && s->stadium_builds() == early, "the ground was built %d times, %d of them in the first second", s->stadium_builds(), early); // twice if the first frame knew nothing
    CHECK(std::isfinite(s->camera.pos().x) && std::isfinite(s->camera.pos().y));
    CHECK(s->sprites() > 150 && s->sprites() < Gpu::kMaxSprites, "%zu sprites", s->sprites());
    // A disallowed goal: the flag says goal, the score does not. No banner.
    auto q = std::make_unique<Scene>();
    q->build_art();
    World g = w; g.cut = false; g.score_valid = true; g.score_home = g.score_away = 0; g.events = 0;
    q->update(0.016f, g, 960, 540);
    g.events = FM3D_EV_GOAL_HOME;
    q->update(0.016f, g, 960, 540);
    CHECK(q->goal_age() > 50.0f, "banner without a goal");
    g.score_home = 1;
    q->update(0.016f, g, 960, 540);
    CHECK(q->goal_age() < 1.0f, "a goal without a banner");
    // Time of day.
    CHECK(daytime_of(15, 5, 0) == Daytime::Day && daytime_of(20, 10, 0) == Daytime::Night && daytime_of(20, 6, 1500) == Daytime::Dusk && daytime_of(15, 12, 4800) == Daytime::Night && daytime_of(19, 7, 0) == Daytime::Day);
    for (int t = 0; t < 3; ++t) for (int k = 0; k <= 8; ++k) CHECK(make_ambience(static_cast<Daytime>(t), static_cast<uint8_t>(k)).name[0] != 0);
}

// -----------------------------------------------------------------------------
// The display mode in the game: the second channel and everything drawn from it.
// -----------------------------------------------------------------------------
// The referee's card and the two buttons of HD 2D++ keep their size on every screen: whatever
// is written there has to stay inside, however large the pitch and the letters are.
static void test_cards() {
    HudBank bank; Atlas atlas; bank.build(atlas);
    Hud hud; hud.bank = &bank;
    InfoPanels panels; panels.hud = &hud;
    auto e = std::make_unique<Px25Extra>();
    std::vector<Inst> out;
    for (int scale = 1; scale <= 4; ++scale) for (int width : { 420, 1026, 1702, 1920, 2560 }) for (int ru = 0; ru < 2; ++ru) {
        const int  card_w = width < 424 ? std::max(264, width - 24) : 380, card_x = (width - card_w) / 2;
        for (int phase = 1; phase <= 2; ++phase) for (int n = 0; n < 10; ++n) {
            e->russian = static_cast<uint8_t>(ru);
            e->var = {}; e->var.phase = static_cast<uint8_t>(phase); e->var.reason = static_cast<uint8_t>(n % 6); e->var.verdict = static_cast<uint8_t>(n);
            e->var.elapsed_ms = 1400; e->var.duration_ms = 3000; e->var.check_id = 7; e->var.extended = static_cast<uint8_t>(n & 1);
            out.clear();
            Painter p{ out, width, 1080 };
            panels.video_referee(p, *e, 0.9f, scale);
            int low = 0, right = 0, bar = 9999;
            for (const Inst& i : out) {
                const bool letter = !(i.flags & IF_SOLID);
                if (letter) { low = std::max(low, i.y + i.h * i.zoom); right = std::max(right, i.x + i.w * i.zoom); }
                else if (i.y > 40 && i.h <= 6 && i.w <= 6 && i.x > card_x + 80) bar = std::min<int>(bar, i.y);
            }
            CHECK(low <= 12 + 62 - 2 && right <= card_x + card_w, "card at scale %d, %d wide: words end at %d, %d", scale, width, right, low);
            if (phase == 1) CHECK(low <= bar, "scale %d: the bar at %d runs through the words, which end at %d", scale, bar, low);
        }
        for (const char* label : { "SKIP TO FT", "ДО КОНЦА", "SAVE", "СНИМОК" }) {
            out.clear();
            Painter p{ out, width, 1080 };
            const bool    wide = !std::strcmp(label, "SKIP TO FT") || !std::strcmp(label, "ДО КОНЦА");
            const Px25Box b{ static_cast<int16_t>(width - 130), 14, static_cast<int16_t>(wide ? 105 : 78), 24 };
            panels.button(p, b, pixel_text(label), scale);
            CHECK(!out.empty(), "no button");
            const int x0 = out[0].x, x1 = out[0].x + out[0].w;
            for (const Inst& i : out) CHECK((i.flags & IF_SOLID) || (i.x >= x0 && i.x + i.w * i.zoom <= x1 && i.y >= b.y && i.y + i.h * i.zoom <= b.y + b.h), "'%s' stands out of its frame at scale %d", label, scale);
        }
    }
}

// The statistics: headings with air between them in both languages, numbers under their heading,
// and a button that folds everything away and finds the way back.
static void test_folding() {
    HudBank bank; Atlas atlas; bank.build(atlas);
    Hud hud; hud.bank = &bank;
    InfoPanels panels; panels.hud = &hud;
    auto e = std::make_unique<Px25Extra>(sample_extra(sample_ground(56000, 3, 7, 3, 11), false));
    e->save_button.w = 0; // HD 2D++ has its own place for it
    std::vector<Inst> out;
    for (int ru = 0; ru < 2; ++ru) for (int z = 1; z <= 3; ++z) {
        e->russian = static_cast<uint8_t>(ru);
        out.clear();
        Painter p{ out, 1920, 1080 };
        panels.statistics(p, *e, z);
        // The heading line: every letter on it, from left to right. The widest gap between two of them parts the words.
        std::set<int> columns;
        const Px25Box fold = InfoPanels::fold_box(true, 10, z);
        for (const Inst& i : out) if (i.pal == ROW_TEXT && i.y == 10 + 14 * z && i.x > fold.x + fold.w) for (int x = 0; x < i.w; ++x) columns.insert(i.x + x * z);
        int gap = 0, last = -1;
        for (int x : columns) { if (last >= 0) gap = std::max(gap, x - last - z); last = x; }
        CHECK(gap >= 6 * z && last < 10 + InfoPanels::kW * z, "%s at %dx: only %d px between the two headings", ru ? "ДОМА ГОСТИ" : "HOME AWAY", z, gap);
        for (const Inst& i : out) CHECK(i.x + i.w * (i.flags & IF_SOLID ? 1 : i.zoom) <= 10 + (InfoPanels::kW + 2) * z, "something stands out of the panel");
        CHECK(fold.x >= 10 && fold.y > 10 && fold.x + fold.w < 10 + 60 * z, "the button is not where it should be");
    }
    auto s = std::make_unique<Scene>();
    s->build_art();
    s->options.in_game = true; s->extra = e.get();
    const Px25Box open = s->fold_button(1026, 741);
    CHECK(s->options.stats && s->has_stats() && open.w > 0);
    s->fold_stats();
    const Px25Box shut = s->fold_button(1026, 741);
    CHECK(!s->options.stats && shut.w > 0 && shut.y < open.y, "folded away, the button moves to the corner");
    for (int ru = 0; ru < 2; ++ru) for (int save : { 0, 60, 90, 128, 400 }) for (int w : { 500, 1026, 1702, 2560 }) { // it names the panel, and never covers the button of HD 2D++
        e->russian = static_cast<uint8_t>(ru); e->save_button = { static_cast<int16_t>(save), 12, static_cast<int16_t>(save ? 76 : 0), 18 };
        const Px25Box b = s->fold_button(w, 741);
        const int     z = std::min(s->camera.base_zoom, std::max(1, w / 500));
        CHECK(b.w >= InfoPanels::kKeyOnly * z && (!save || b.x + b.w < save || b.w == InfoPanels::kKeyOnly * z), "%d px wide, the other button begins at %d", b.w, save);
        out.clear(); Painter p{ out, w, 741 };
        panels.fold(p, false, 10, 1.0f, z, b.w / z, ru != 0);
        for (const Inst& i : out) CHECK(i.x >= b.x - z && i.x + i.w * (i.flags & IF_SOLID ? 1 : i.zoom) <= b.x + b.w + z, "the lettering leaves the button");
    }
    e->russian = 0; e->save_button = {};
    s->fold_stats();
    CHECK(s->options.stats);
    e->stats.panel = 0; // HD 2D++ has switched the whole panel off: Alt+F6
    CHECK(!s->has_stats() && s->fold_button(1026, 741).w == 0);
    s->extra = nullptr;
    CHECK(!s->has_stats() && s->fold_button(1026, 741).w == 0);
    CHECK(!s->russian()); s->options.russian = true; s->options.in_game = false; CHECK(s->russian());
    s->options.in_game = true; s->extra = e.get(); e->russian = 0; CHECK(!s->russian(), "in the game its own language counts");
}

// The goal, as numbers: its two pictures against the painted line, for every wave the net can make.
static void test_goal() {
    for (float speed : { 0.0f, 12.0f, 30.0f }) for (float y : { -3.6f, -1.0f, 2.8f }) for (float age = 0.0f; age < 2.4f; age += speed > 0.0f ? 0.04f : 9.0f) for (bool left : { false, true }) {
        GoalNet n; Image8 back, front;
        if (speed > 0.0f) { n.strike(y, 1.4f, speed); n.hit_age = age; }
        n.draw(left, back, front, 1.0f);
        // Column of the cell to art column, measured from the axis of the painted line (its two pixels are -1 and 0).
        auto art = [&](int x) { return GoalNet::offset_x(left) + x; };
        int wood = 0, inside = 0, cut = 0, net = 0;
        for (const Image8* img : { &back, &front }) for (int j = 0; j < GoalNet::kH; ++j) for (int i = 0; i < GoalNet::kW; ++i) {
            const uint8_t v = img->get(i, j);
            if (!v) continue;
            const int x = art(i), out = left ? -1 - x : x; // 0: the outer column of the line, 1 and more: behind it
            if (out < 0 && (v == PX_NET || v == PX_NET_D || v == PX_SHADE_SOFT)) ++inside;
            if (out == -1 && v != PX_POST && v != PX_POST_D && v != PX_OUTLINE) ++inside;
            if (out < -1) inside += v != PX_OUTLINE || out < -2; // the contour of the wood, one pixel
            wood += (out == 0 || out == -1) && (v == PX_POST || v == PX_POST_D);
            net += v == PX_NET || v == PX_NET_D;
            cut += i == 0 || j == 0 || i == GoalNet::kW - 1 || j == GoalNet::kH - 1;
        }
        CHECK(inside == 0 && wood >= 2 * (74 + 34) - 4 && net > 150 && cut == 0, "%s, %.2f s: %d px on the pitch, %d of wood, %d of net, %d at the edge", left ? "left" : "right", static_cast<double>(age), inside, wood, net, cut);
    }
    CHECK(GoalNet::offset_x(false) + GoalNet::kAx == 0 && GoalNet::offset_x(true) + GoalNet::kW - 1 - GoalNet::kAx == -1);
    // The order: under the bar he is behind it, a ball over it is not.
    CHECK(GoalNet::above_or_behind(0.1f, 0.0f, 2.9f) && !GoalNet::above_or_behind(0.1f, 0.0f, 1.0f) && GoalNet::above_or_behind(3.0f, 1.0f, 0.0f) && !GoalNet::above_or_behind(3.0f, 5.0f, 0.0f) && !GoalNet::above_or_behind(-4.0f, 0.0f, 3.0f));
    CHECK(GoalNet::depth_key(-1.0f, true) > GoalNet::kNearKey && GoalNet::depth_key(-1.0f, false) < GoalNet::kNearKey && GoalNet::depth_key(-1.0f, true) < GoalNet::depth_key(1.0f, true));

    // A shot into the net stays in it, a shot over the bar comes down behind it.
    for (float side : { -1.0f, 1.0f }) for (bool high : { false, true }) {
        auto s = std::make_unique<Scene>(); s->build_art(); s->options.cast = true;
        World w; w.live = true; w.time = 1.0; w.score_valid = true;
        bool struck = false; float deepest = 0.0f, last_z = 0.0f; bool over = false;
        for (int i = 0; i < 70; ++i) {
            const float t = static_cast<float>(i) / 60.0f;
            w.time += 1.0 / 60.0;
            w.ball = { side * std::min(44.0f + 24.0f * t, 55.4f), 0.8f, high ? std::max(0.0f, 1.6f + 6.0f * t - 5.0f * t * t) : 0.9f, side * 24.0f, 0, 0, -1, true };
            if (high && w.ball.x * side > 55.0f) w.ball.z = std::max(0.0f, last_z - 0.08f);
            last_z = w.ball.z;
            s->update(1.0f / 60.0f, w, 960, 540);
            struck = struck || s->net(side > 0.0f).moving();
            deepest = std::max(deepest, std::fabs(s->ball.x) - 52.5f);
            over = s->ball.over_net;
        }
        if (high) CHECK(!struck && over, "over the bar: %s", struck ? "the net was hit" : "hidden by the net");
        else      CHECK(struck && !over && deepest < GoalNet::kDepthLow + 1.0f && deepest > 1.6f, "in the net: %.2f m deep%s", static_cast<double>(deepest), struck ? "" : ", and it did not move");
    }
}

// What the view reads off the numbers: restarts, bookings, offside, joy. And what it must not read.
static void test_drama() {
    { // an attack has none of it, but a goal and a knee slide
        auto s = std::make_unique<Scene>(); s->build_art(); dress_demo(*s);
        DemoRunner run; run.restart(*s, 0); run.run_to(*s, 14.8, 960, 540);
        const Drama& d = s->drama;
        CHECK(d.cards_shown == 0 && d.offsides == 0 && d.throws == 0 && d.corners == 0 && d.penalties == 0 && d.slides == 1 && d.parties == 0, "%d %d %d %d %d %d", d.cards_shown, d.offsides, d.throws, d.corners, d.penalties, d.slides);
    }
    for (const bool red : { false, true }) { // the six passages, each once
        auto s = std::make_unique<Scene>(); s->build_art(); dress_demo(*s);
        StoryRunner run; run.match.red = red; run.restart(*s, 0);
        float spot = 9.0f, held = 0.0f, hands = 9.0f, back = 0.0f; int hug = 0, wrong_card = 0; std::set<int> glove, air;
        while (run.t < StoryMatch::kLoop - 0.1) {
            run.step(*s, 1.0 / 60.0, 960, 540);
            const World& w = s->world();
            for (int i = 0; i < w.count; ++i) {
                const Man& m = w.men[i];
                if (m.act == ACT_POINT && s->drama.restart.kind == Restart::Penalty) spot = std::min(spot, std::fabs(wrap_pi(m.aim - std::atan2(-m.y, 41.5f - m.x))));
                if (m.act == ACT_CARD && s->drama.card_up()) { held += 1.0f / 60.0f; wrong_card += s->drama.card_red() != red; }
                if (s->actor(i).out().anim == A_THROW && s->actor(i).out().frame == 0) hands = std::min(hands, std::hypot(s->ball.x - m.x, s->ball.y - m.y) + std::fabs(s->ball.z - 2.05f));
                hug += s->actor(i).out().anim == A_HUG;
            }
            if (run.t > 1.3 && run.t < 1.4) back = 3.0f;
            if (run.t > StoryMatch::kStart[StoryMatch::Keeper] + 0.4) for (int i = 0; i < w.count; ++i) { const AnimOut& o = s->actor(i).out(); if (w.men[i].keeper() && w.men[i].x > 0.0f) glove.insert(o.anim); else if (o.anim == A_HEADER && o.lift > 2.0f) air.insert(static_cast<int>(w.men[i].uid)); }
        }
        const Drama& d = s->drama;
        CHECK(d.cards_shown == 1 && d.offsides == 1 && d.throws == 1 && d.corners == 1 && d.penalties == 1 && d.slides + d.planes + d.fists + d.wides + d.pumps == 1 && d.punches == 1, "%d %d %d %d %d, joy %d %d %d %d %d, %d punches", d.cards_shown, d.offsides, d.throws, d.corners, d.penalties, d.slides, d.planes, d.fists, d.wides, d.pumps, d.punches);
        CHECK(glove.count(A_GK_PUNCH) && glove.count(A_GK_CATCH) && glove.count(A_GK_CARRY) && glove.count(A_GK_PUNT) && !glove.count(A_KICK) && !glove.count(A_PASS) && air.size() == 2, "fists %zu, catch %zu, carry %zu, punt %zu, %zu men in the air", glove.count(A_GK_PUNCH), glove.count(A_GK_CATCH), glove.count(A_GK_CARRY), glove.count(A_GK_PUNT), air.size());
        CHECK(spot < 0.02f && held > 2.0f && held < 3.0f && wrong_card == 0 && hands < 0.1f && hug > 30 && back > 0.0f, "spot %.2f, card %.1f s, %d wrong, ball %.2f m from the hands, %d hugs", static_cast<double>(spot), static_cast<double>(held), wrong_card, static_cast<double>(hands), hug);
    }
    // The banner of the goal never hides the man it is about, however small the picture is; and the camera keeps up with him.
    struct Look { int w, h, zoom; Camera::Mode mode; };
    for (const Look v : { Look{ 960, 540, 3, Camera::Broadcast }, { 1026, 741, 2, Camera::Broadcast }, { 1026, 741, 3, Camera::Broadcast }, { 1920, 1080, 3, Camera::Broadcast }, { 1920, 1080, 3, Camera::Close }, { 1920, 1080, 4, Camera::Close } }) {
        auto s = std::make_unique<Scene>(); s->build_art(); dress_demo(*s);
        s->camera.base_zoom = v.zoom; s->camera.mode = v.mode;
        StoryRunner run; run.restart(*s, 0); run.run_to(*s, 32.0, v.w, v.h);
        int seen = 0, hidden = 0; float edge = 9999.0f;
        while (run.t < StoryMatch::kLoop - 2.0) {
            run.step(*s, 1.0 / 60.0, v.w, v.h);
            const Man* m = s->scorer() ? s->world().find(s->scorer()) : nullptr;
            if (!m || s->goal_age() < 1.9f || s->goal_age() > 8.0f) continue;
            const int   z = s->camera.zoom(s->stadium, v.w, v.h);
            const float x = static_cast<float>(v.w) * 0.5f + (m->x * kPxX - s->camera.pos().x) * static_cast<float>(z), y = static_cast<float>(v.h) * 0.5f + (m->y * kPxY - s->camera.pos().y) * static_cast<float>(z);
            ++seen; // the banner is up to 150 px of the art wide, a head begins 34 px above the feet
            hidden += s->goal_age() < 4.1f && std::fabs(x - static_cast<float>(v.w) * 0.5f) < static_cast<float>(75 * v.zoom + 9 * z) && y - static_cast<float>(34 * z) < static_cast<float>(Hud::banner_foot(v.h, v.zoom));
            edge = std::min({ edge, x, static_cast<float>(v.w) - x, y - static_cast<float>(34 * z), static_cast<float>(v.h) - y });
        }
        CHECK(seen > 300 && hidden == 0 && edge > 6.0f, "%dx%d at %dx, camera %d: the banner hides the scorer in %d of %d pictures, %.0f px from the edge", v.w, v.h, v.zoom, static_cast<int>(v.mode), hidden, seen, static_cast<double>(edge));
    }
    { // a man who was booked while nobody watched: no card when the next passage begins
        Drama d; World w; w.live = true; w.time = 1.0; w.ball = { 0, 10, 0, 3, 0, 0, -1, true };
        w.count = 2; w.men[0].uid = 5; w.men[0].role = 1; w.men[1].uid = 9; w.men[1].side = FM3D_SIDE_REFEREE; w.men[1].x = 8.0f;
        auto run = [&](float seconds) { for (float t = 0; t < seconds; t += 1.0f / 60.0f) { w.time += 1.0 / 60.0; d.update(1.0f / 60.0f, w, {}); w.cut = false; for (int i = 0; i < w.count; ++i) w.men[i].act = ACT_NONE; } };
        run(1.0f);
        w.cut = true; w.men[0].role |= FM3D_ROLE_YELLOW; run(1.0f);
        CHECK(d.cards_shown == 0, "a card from the past");
        w.men[0].role |= FM3D_ROLE_RED; run(0.1f);
        CHECK(d.cards_shown == 1 && d.card.red && d.card.second && !d.card_red(), "a second booking: the yellow card first");
        run(1.6f);
        CHECK(d.card_red() && d.card_up(), "then the red one");
        run(2.0f);
        CHECK(!d.card_up());
    }
    { // a live match: its men stop dead after a goal, the view lets them run to the corner, and gives them back at the cut
        auto s = std::make_unique<Scene>(); s->build_art();
        World w; w.live = true; w.time = 1.0; w.score_valid = true; w.count = 14;
        for (int i = 0; i < 14; ++i) { Man& m = w.men[i]; m.uid = 100u + static_cast<uint32_t>(i); m.side = i < 8 ? 0 : (i < 13 ? 1 : 2); m.role = static_cast<uint8_t>(1 | (i == 0 || i == 8 ? 2 : 0)); m.x = i == 0 ? -48.0f : (i == 8 ? 51.0f : 36.0f + static_cast<float>(i)); m.y = -6.0f + 1.6f * static_cast<float>(i); }
        w.next_touch = { 1.05, 103u, 0.2f, 24.0f, 1.0f, 0.0f, 0.0f, { 39.0f, -1.0f, 0.0f }, { 39.0f, -1.0f } };
        auto run = [&](float seconds) { for (float t = 0; t < seconds; t += 1.0f / 60.0f) { w.time += 1.0 / 60.0; s->update(1.0f / 60.0f, w, 960, 540); w.cut = false; } };
        w.ball = { 48.0f, -0.6f, 0.4f, 22, 0, 0, -1, true }; run(0.1f);
        w.next_touch = {}; w.ball = { 54.0f, -0.5f, 0.2f, 0, 0, 0, -1, true }; w.score_home = 1; run(6.0f);
        CHECK(s->scorer() == 103u && s->drama.partying() && s->drama.slides == 1, "scorer %u", s->scorer());
        const Man* star = s->world().find(103u);
        int near_ = 0; for (int i = 1; i < 8; ++i) near_ += s->world().men[i].uid != 103u && std::hypot(s->world().men[i].x - star->x, s->world().men[i].y - star->y) < 3.2f;
        CHECK(star->x > 45.0f && star->y < -24.0f && near_ >= 4, "he is at %.1f, %.1f with %d men round him", static_cast<double>(star->x), static_cast<double>(star->y), near_);
        for (int i = 8; i < 14; ++i) CHECK(s->world().men[i].x == w.men[i].x && s->world().men[i].y == w.men[i].y, "the others stay where the game has them");
        w.cut = true; w.men[3].x = 5.0f; run(0.05f);
        CHECK(!s->drama.partying() && std::fabs(s->world().find(103u)->x - 5.0f) < 0.01f, "after the cut the game has the word again");
    }
    { // a man at the ball for a corner: two steps back, and there in time for the kick
        Drama d; World w; w.live = true; w.time = 1.0; w.count = 3;
        w.men[0].uid = 7; w.men[0].role = 1; w.men[0].x = 52.0f; w.men[0].y = -33.6f;
        w.men[1].uid = 8; w.men[1].side = 1; w.men[1].role = 3; w.men[1].x = 51.0f;
        w.men[2].uid = 9; w.men[2].role = 3; w.men[2].x = -51.0f;
        w.ball = { 52.2f, -33.7f, 0, 0, 0, 0, -1, true };
        float far_ = 0.0f, last = 0.0f, jump = 0.0f; World shown;
        for (int i = 0; i < 180; ++i) {
            w.time += 1.0 / 60.0;
            if (i == 172) w.next_touch = { w.time + 0.12, 7u, 0.0f, 20.0f, 6.0f, 2.0f, 0.0f, { 52.2f, -33.7f, 0 }, { 52.0f, -33.6f } };
            shown = w; d.update(1.0f / 60.0f, shown, {});
            const float gone = std::hypot(shown.men[0].x - w.men[0].x, shown.men[0].y - w.men[0].y);
            far_ = std::max(far_, gone); if (i < 172) jump = std::max(jump, std::fabs(gone - last)); last = gone;
        }
        CHECK(d.restart.kind == Restart::Corner && d.corners == 1 && far_ > 1.1f && far_ < 1.4f && jump < 0.05f && last < 0.35f, "%.2f m back, %.2f m left at the kick, steps of %.3f", static_cast<double>(far_), static_cast<double>(last), static_cast<double>(jump));
    }
    { // what the game says counts: its corner, its throw-in, its offside, and each of them once
        auto s = std::make_unique<Scene>(); s->build_art(); s->options.in_game = true;
        auto e = std::make_unique<Px25Extra>(sample_extra(sample_ground(20000, 2, 6, 3, 5), false));
        s->extra = e.get(); e->events_known = 1;
        struct Said { double at; uint16_t id; uint8_t side; } const list[] = { { 9.4, 57, 0 }, { 17.9, 56, 0 }, { 24.0, 54, 0 }, { 25.8, 59, 0 }, { 29.3, 58, 0 }, { 32.3, 63, 0 }, { 32.6, 406, 1 } };
        StoryRunner run; run.restart(*s, 0);
        float flag_at = -1.0f, back = 0.0f, late = 0.0f;
        while (run.t < 36.0) {
            e->stamp_us = static_cast<uint64_t>(run.t * 1.0e6); e->event_count = 0;
            for (size_t i = 0; i < std::size(list); ++i) { const double in = list[i].at - run.t; if (in > -6.0 && in < 2.0) e->event[e->event_count++] = { static_cast<int32_t>(in * 1000.0), static_cast<int32_t>(i), list[i].id, list[i].side, 5 }; }
            run.step(*s, 1.0 / 60.0, 960, 540);
            const Drama& d = s->drama;
            if (d.flag.offside && d.flag.t < 0.05f && flag_at < 0.0f) flag_at = static_cast<float>(s->world().time);
            if (run.t > 29.4 && run.t < 32.0 && d.restart.kind == Restart::Penalty) back = std::max(back, d.restart.told ? 1.0f : 0.0f);
            if (run.t > 24.5 && run.t < 25.5) late += d.restart.kind == Restart::Throw && d.restart.told;
        }
        const Drama& d = s->drama;
        CHECK(d.told == 7 && d.offsides == 1 && std::fabs(flag_at - 17.9f) < 0.05f, "%d events heard, %d flags, the first at %.2f", d.told, d.offsides, static_cast<double>(flag_at));
        CHECK(d.throws == 1 && d.penalties == 1 && back > 0.5f && late > 30.0f && d.saves == 1, "%d throw-ins, %d penalties, %d saves", d.throws, d.penalties, d.saves);
    }
    { // told and silent: no guessing about offside, but a ball in the corner is a corner all the same
        auto s = std::make_unique<Scene>(); s->build_art(); s->options.in_game = true;
        auto e = std::make_unique<Px25Extra>(sample_extra(sample_ground(20000, 2, 6, 3, 5), false));
        s->extra = e.get(); e->events_known = 1;
        StoryRunner run; run.restart(*s, 0); run.run_to(*s, 28.0, 960, 540);
        CHECK(s->drama.offsides == 0 && s->drama.told == 0 && s->drama.corners == 1 && s->drama.throws == 1, "%d %d %d %d", s->drama.offsides, s->drama.told, s->drama.corners, s->drama.throws);
    }
}

static void test_sha() { // the examples of the standard
    auto of = [](const std::string& s) { Sha256 h; h.add(reinterpret_cast<const uint8_t*>(s.data()), s.size()); return h.hex_digest(); };
    CHECK(of("") == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    CHECK(of("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    CHECK(of("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq") == "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
    CHECK(of(std::string(1000000, 'a')) == "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
    CHECK(sha256_of_file(L"contracts_readonly\\fm2006_3d_shm.h") == "ed8d3fbb6efc3884ca0570ea51b4ece5dd64107b2d857048570148a1faf6beca" && sha256_of_file(L"no such file").empty());
}

static void test_extra() {
    // Letters: whatever the game sends has to come out as something we can draw.
    CHECK(pixel_text("Müller Šeško Ødegaard Łukasz Þór") == "MULLER SESKO ODEGAARD LUKASZ TOR", "%s", pixel_text("Müller Šeško Ødegaard Łukasz Þór").c_str());
    CHECK(pixel_text("O’Neil – 10") == "O'NEIL - 10");
    HudBank bank; Atlas atlas; bank.build(atlas);
    for (const char* alphabet : { "АБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯ", "абвгдеёжзийклмнопрстуфхцчшщъыьэюя", "ҐЄІЇ", "ґєії", "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,:-!?'/+&()%_*=" }) {
        const Line t = pixel_text(alphabet, 200);
        std::set<std::string> shapes;
        for (char c : t.str()) {
            const Glyph* g = find_glyph(c);
            CHECK(g != nullptr && bank.glyph[static_cast<uint8_t>(c)].w > 0, "no drawing for code %02X", static_cast<unsigned>(static_cast<uint8_t>(c)));
            if (!g) continue;
            std::string drawing;
            for (const char* row : g->rows) { CHECK(std::strlen(row) == std::strlen(g->rows[0]), "uneven glyph %02X", static_cast<unsigned>(static_cast<uint8_t>(c))); drawing += row; drawing += '/'; }
            CHECK(shapes.insert(drawing).second, "two letters look the same: code %02X", static_cast<unsigned>(static_cast<uint8_t>(c)));
        }
    }

    // The section: read-only, consistent, and never trusted.
    const wchar_t* name = L"Local\\FM2006_Pixel25D_Extra_Test";
    HANDLE         h    = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(Px25Extra), name);
    auto*          shm  = static_cast<Px25Extra*>(MapViewOfFile(h, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(Px25Extra)));
    ExtraClient    client(name);
    CHECK(!client.poll(1.0) && !client.get(), "an empty section was believed");
    shm->magic = PX25_MAGIC; shm->version = PX25_VERSION; shm->size = sizeof(Px25Extra);
    auto next = std::make_unique<Px25Extra>(sample_extra(sample_ground(20000, 2, 6, 3, 5), true));
    px25_write(shm, *next);
    CHECK(client.poll(1.1) && client.get() && client.get()->ground.capacity == 20000 && client.get()->people_count == 37 && client.get()->kits[1].pattern == 15);
    CHECK(!client.poll(1.2), "the same news twice");
    CHECK(client.get() != nullptr);
    __atomic_store_n(&shm->seq, shm->seq + 1u, __ATOMIC_RELEASE);
    CHECK(!client.poll(1.3), "read while the game was writing");
    const float nan = std::numeric_limits<float>::quiet_NaN();
    next->people_count = 4000; next->names_count = 99; next->people[0].x = nan; next->people[1].facing = nan;
    next->stats.shot_count = 60000; next->stats.node_count = 200; next->stats.edge_count = 255; next->stats.rows = 99; next->stats.momentum_count = 255; next->stats.xg[0] = nan; next->stats.territory = nan;
    next->stats.edge[0] = { 200, 3, 9, 0 }; next->stats.shot[2].x = nan; next->stats.trail[0].x1 = nan; next->stats.line_x[0][1] = nan; next->var.lines = 1; next->var.attacker_x = nan;
    for (auto& c : next->home_name) c = 'A';
    next->kits[0].pattern = 200;
    px25_write(shm, *next);
    CHECK(client.poll(1.4));
    const Px25Extra& e = *client.get();
    CHECK(e.people_count <= PX25_PEOPLE && e.names_count <= PX25_PLAYERS && e.stats.shot_count <= PX25_SHOTS && e.stats.node_count <= PX25_NODES && e.stats.edge_count <= PX25_EDGES && e.stats.rows <= PX25_ROWS && e.stats.momentum_count <= PX25_MINUTES);
    CHECK(std::isfinite(e.people[0].x) && std::isfinite(e.people[1].facing) && std::isfinite(e.stats.xg[0]) && e.stats.territory == 50.0f && e.stats.edge[0].a == 0 && std::isfinite(e.stats.shot[2].x) && std::isfinite(e.stats.trail[0].x1) && std::isfinite(e.stats.line_x[0][1]) && e.var.lines == 0 && e.home_name[23] == 0 && e.kits[0].pattern == 0xFF);
    shm->version = 9; px25_write(shm, *next);
    CHECK(!client.poll(1.5), "an unknown layout was read");
    // The DLL of the version before knows no events: everything else is read, the events are none.
    shm->version = 1; shm->size = PX25_SIZE_V1; next->event_count = 7; next->events_known = 1; next->ground.capacity = 12345; px25_write(shm, *next);
    CHECK(client.poll(1.55) && client.get()->ground.capacity == 12345 && client.get()->event_count == 0 && !client.get()->events_known, "an older DLL");
    shm->size = sizeof(Px25Extra); shm->version = 1; px25_write(shm, *next);
    CHECK(!client.poll(1.6), "the size does not fit the version");
    // Torn frames: a writer at full speed, a reader beside it.
    shm->version = PX25_VERSION;
    *next = {};
    px25_write(shm, *next);
    std::atomic<bool> stop{ false };
    std::thread       writer([&] { auto w = std::make_unique<Px25Extra>(); for (uint32_t i = 1; !stop; ++i) { w->ground.seed = i; w->stats.heat_version = i; w->names[23].uid = i; px25_write(shm, *w); for (uint32_t k = 0; k < (i % 7u) * 60u; ++k) YieldProcessor(); } });
    int good = 0, torn = 0;
    const double until = now_seconds() + 5.0;
    for (double t = 2.0; good < 4000 && now_seconds() < until; t += 1.0) if (client.poll(t)) { ++good; torn += client.get()->ground.seed != client.get()->stats.heat_version || client.get()->ground.seed != client.get()->names[23].uid; }
    stop = true; writer.join();
    CHECK(good >= 4000 && torn == 0, "%d read, %d torn", good, torn);
    client.close();
    UnmapViewOfFile(shm); CloseHandle(h);

    // The game counts in yards: brought to metres, its boxes and ours are the same.
    for (auto [yards, metres] : { std::pair{ 18.0f, 16.5f }, { 6.0f, 5.5f }, { 12.0f, 11.0f }, { 10.0f, 9.15f } })
        CHECK(std::abs(iround(yards * kYard * kPxX) - iround(metres * kPxX)) <= 1, "%.0f yards", yards);
    CHECK(std::fabs(4.0f * kYard - GoalNet::kHalf) < 0.01f && std::fabs(22.0f * kYard - 40.32f * 0.5f) < 0.05f);
    {
        DemoMatch m; Fm3dMatchFrame f{}; SnapshotBuffer buf; World shown;
        for (int i = 0; i < 60; ++i) m.advance(i / 60.0, [&](const Fm3dMatchFrame& g, double at) {
            f = g; f.pitch_length_m = 110.0f; f.pitch_width_m = 75.0f; f.ball.valid = 1u; f.ball.vx = f.ball.vy = 0.0f;
            f.ball.x = 55.0f - 18.0f; f.ball.y = 22.0f; f.ball.z = 0.0f; f.players[1].x = -55.0f + 12.0f; f.players[1].y = 0.0f; f.players[1].vx = f.players[1].vy = 0.0f; // at the corner of the box, on the spot
            to_metres(f); buf.push(f, at);
        });
        CHECK(buf.sample(1.0, 1.0 / 60.0, shown) && std::fabs(shown.length - 100.58f) < 0.05f && std::fabs(shown.width - 68.58f) < 0.05f);
        Stadium st; st.build(shown.length, shown.width, plan_of(ground_for(25000, 18000), 640, 360));
        auto line_near = [&](float x, float y) { bool hit = false; for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) hit = hit || st.map.get(iround(x * kPxX) + dx - st.x0, iround(y * kPxY) + dy - st.y0) == BG_LINE; return hit; };
        const Man* on_spot = nullptr;
        for (int i = 0; i < shown.count; ++i) if (std::fabs(shown.men[i].x + shown.length * 0.5f - 12.0f * kYard) < 0.05f && std::fabs(shown.men[i].y) < 0.05f) on_spot = &shown.men[i];
        CHECK(line_near(shown.ball.x, shown.ball.y) && on_spot && line_near(on_spot->x, on_spot->y), "18 yards of the game do not end on our line: %.2f %.2f", shown.ball.x, shown.ball.y);
    }

    // People beside the pitch: one referee, two linesmen, medics who run instead of appearing.
    SidePeople side;
    World      w;
    auto       news = std::make_unique<Px25Extra>(sample_extra(sample_ground(20000, 2, 6, 3, 5), false));
    DemoMatch  d; SnapshotBuffer b;
    float station[2][2] = { { 0.0f, 0.0f }, { 0.0f, 0.0f } }; // the ground is built a moment later: until then no medic is seen, least of all on the centre spot
    float top_speed = 0.0f, last_x = 0.0f, last_y = 0.0f, worst_jump = 0.0f; bool first = true;
    for (int i = 0; i < 60 * 8; ++i) {
        const double t = i / 60.0;
        d.advance(t, [&](const Fm3dMatchFrame& f, double at) { b.push(f, at); });
        if (i % 4 == 0) { // fifteen steps a second, like the game
            const float run = static_cast<float>(std::min(std::max(t - 2.0, 0.0), 4.0));
            news->people[1].x = -12.0f + 3.0f * static_cast<float>(t); // a linesman at three metres a second
            news->people[3].waiting = t < 2.0; news->people[3].x = -18.0f + run * 5.0f; news->people[3].y = t < 2.0 ? -39.0f : -30.0f + run * 4.0f;
            news->stamp_us = static_cast<uint64_t>(t * 1.0e6);
            side.push(*news, t);
        }
        if (!b.sample(t, 1.0 / 60.0, w)) continue;
        if (i == 20) { station[0][0] = -22.0f; station[1][0] = 22.0f; station[0][1] = station[1][1] = -38.0f; first = true; }
        side.add_to(w, w.time, 1.0 / 60.0, station);
        if (i >= 20) for (int k = 0; t < 1.9 && k < w.count; ++k) if (w.men[k].side == kSideMedic) CHECK(w.men[k].y < -37.0f && std::hypot(w.men[k].vx, w.men[k].vy) < 0.1f, "a medic walks across the pitch: %.1f %.1f", w.men[k].x, w.men[k].y);
        int kinds[5] = {};
        for (int k = 0; k < w.count; ++k) { CHECK(w.men[k].side <= kSideMedic); ++kinds[w.men[k].side]; }
        CHECK(kinds[0] == 11 && kinds[1] == 11 && kinds[2] == 1 && kinds[3] == 2 && kinds[4] == (i < 20 ? 0 : 4), "%d %d %d %d %d", kinds[0], kinds[1], kinds[2], kinds[3], kinds[4]);
        CHECK(w.ball.owner < w.count && (w.ball.owner < 0 || w.men[w.ball.owner].footballer()));
        for (int k = 0; k < w.count; ++k) if (w.men[k].uid == news->people[3].uid) {
            const Man& m = w.men[k];
            if (!first) { const float v = std::hypot(m.x - last_x, m.y - last_y) * 60.0f; top_speed = std::max(top_speed, v); worst_jump = std::max(worst_jump, std::fabs(v - std::hypot(m.vx, m.vy))); }
            last_x = m.x; last_y = m.y; first = false;
        }
    }
    CHECK(top_speed < 7.8f && top_speed > 4.0f && worst_jump < 0.1f, "a medic at %.1f m/s", top_speed);
    CHECK(last_y > -15.0f, "the medic never arrived: %.1f", last_y);

    // Where a real match leaves them: nobody is said to wait, two stand on one spot at
    // halfway, two behind the corner flag. All four go to the dugouts, side by side.
    side.reset();
    static constexpr float idle[4][2] = { { 0.0f, -39.0f }, { 0.0f, -39.0f }, { 53.0f, -41.0f }, { 57.0f, -41.0f } };
    for (int i = 0; i < 4; ++i) { news->people[3 + i].waiting = 0; news->people[3 + i].x = idle[i][0] * kYard; news->people[3 + i].y = idle[i][1] * kYard; }
    std::vector<float> places;
    for (int i = 0; i < 60; ++i) {
        const double t = 20.0 + i / 60.0;
        side.push(*news, t);
        World q; q.length = 110.0f * kYard; q.width = 75.0f * kYard;
        side.add_to(q, t, 1.0 / 60.0, station);
        places.clear();
        for (int k = 0; k < q.count; ++k) if (q.men[k].side == kSideMedic) { places.push_back(q.men[k].x); CHECK(q.men[k].y == -38.0f && q.men[k].vx == 0.0f, "an idle medic at %.1f %.1f", q.men[k].x, q.men[k].y); }
    }
    std::sort(places.begin(), places.end());
    CHECK(places.size() == 4 && places[1] - places[0] > 1.5f && places[2] > 20.0f && places[3] - places[2] > 1.5f, "%zu medics", places.size());
}

static void test_grounds() {
    Stadium classic;
    classic.build(105.0f, 68.0f, plan_of(ground_for(25000, 18000), 640, 360));
    // Whatever stands around it, a pitch is a pitch: the same lines on every ground.
    auto lines = [](const Stadium& s) { std::vector<bool> m; for (int y = -s.hw - 1; y <= s.hw; ++y) for (int x = -s.hl - 1; x <= s.hl; ++x) m.push_back(s.map.get(x - s.x0, y - s.y0) == BG_LINE); return m; };
    const std::vector<bool> want = lines(classic);
    std::set<uint64_t> different;
    int                built = 0;
    auto one = [&](const Px25Ground& g, const char* what, int n) {
        Stadium s;
        const GroundPlan p = plan_of(g, 1028, 743);
        s.build(105.0f, 68.0f, p);
        ++built;
        CHECK(lines(s) == want, "%s %d: something lies on the pitch", what, n);
        CHECK(s.map.w >= 1028 && s.map.h >= 743 && s.map.w < 2000 && s.map.h < 1200, "%s %d: %dx%d", what, n, s.map.w, s.map.h);
        CHECK(s.x0 < -s.hl - 40 && s.y0 < -s.hw - 60 && s.bottom() > s.hw + 40);
        int per[4] = {};
        for (const Seat& q : s.seats) {
            CHECK(q.x > s.x0 && q.x < s.right() && q.y > s.y0 && q.y <= s.bottom() + 2, "%s %d: a seat outside", what, n);
            CHECK(!(std::abs(q.x) < s.hl + 20 && q.y > -s.hw - 20 && q.y < s.hw + 10), "%s %d: a seat on the pitch", what, n);
            ++per[q.block & 3];
        }
        CHECK(per[0] > 0 && (per[2] > 0) == ((g.stands & 4) != 0) && (per[3] > 0) == ((g.stands & 8) != 0), "%s %d: seats %d %d %d %d for stands %d", what, n, per[0], per[1], per[2], per[3], g.stands);
        CHECK((s.masts == 2 || s.masts == 4) && s.seats.size() < 3200, "%zu seats", s.seats.size());
        // Banners of both clubs, a sector for the visitors with nobody else in it, entrances where there is room for them.
        int cloth[2] = {}, holes = 0, guests = 0, strip = 0;
        for (uint8_t v : s.map.px) { if (v >= BG_CLOTH0 && v <= BG_CLOTH_LAST) ++cloth[(v - BG_CLOTH0) / 2]; holes += v == BG_TUNNEL; }
        for (const Seat& q : s.seats) { guests += q.block == 0 ? q.x >= s.guest_x : (q.block == 3 && q.y <= s.guest_y); strip += q.block == 3 && q.y > s.guest_y && q.y <= s.guest_gap; }
        CHECK(cloth[0] > 60 && cloth[1] > 20, "%s %d: %d px of home banners, %d px of the visitors'", what, n, cloth[0], cloth[1]);
        CHECK(guests >= 4 && strip == 0, "%s %d: %d places for the visitors, %d in the empty strip", what, n, guests, strip);
        if (p.rows >= 4) CHECK(holes > 60, "%s %d: no way in", what, n);
        for (int k = 0; k < 2; ++k) CHECK(s.medic_station[k][1] < -34.0f && std::fabs(s.medic_station[k][0]) < 40.0f);
        auto colors = ground_colors(Turf::Good, hex(0x4E74A8), false);
        dress_ground(colors, g, false);
        // Quieter than the players: nothing around the pitch may shout.
        for (int i = BG_ROUGH; i < BG_COUNT; ++i) { const Rgb c = colors[static_cast<size_t>(i)]; CHECK(c.r >= 0.0f && c.r <= 1.0f && c.g >= 0.0f && c.g <= 1.0f && c.b >= 0.0f && c.b <= 1.0f); }
        uint64_t k = 1469598103934665603ull;
        for (size_t i = 0; i < s.map.px.size(); i += 3) { const uint32_t v = rgba8(colors[s.map.px[i]]); k = (k ^ v) * 1099511628211ull; }
        different.insert(k);
    };
    for (int shape = 0; shape < 8; ++shape) for (int apron = 0; apron < 6; ++apron) one(sample_ground(900 + shape * 9000, shape / 2, shape, apron, static_cast<uint32_t>(shape * 6 + apron)), "shape", shape * 10 + apron);
    for (int i = 1; i <= 30; ++i) { Px25Ground g = sample_ground(62000, 3, i % 2 ? 7 : 5, 3, 40u + static_cast<uint32_t>(i)); g.iconic = static_cast<uint8_t>(i); one(g, "famous", i); }
    CHECK(static_cast<int>(different.size()) == built, "%zu different grounds out of %d", different.size(), built);
    CHECK(plan_of(sample_ground(40000, 2, 6, 3, 1), 500, 400) == plan_of(sample_ground(40000, 2, 6, 3, 1), 500, 400) && !(plan_of(sample_ground(40000, 2, 6, 3, 1), 500, 400) == GroundPlan{}));
    Px25Ground wild; std::memset(&wild, 0xFF, sizeof(wild)); // nonsense from the game must not break anything
    Stadium s; s.build(105.0f, 68.0f, plan_of(wild, 100000 % 3000, 2000)); CHECK(s.map.w > 0 && lines(s) == want);
    std::printf("  %d grounds, all different\n", built);
}

static void test_strips() { // the 33 shirts of Football Manager's own catalogue
    for (int n = 0; n < 34; ++n) {
        const Strip& s = kStrips[n];
        CHECK(std::strlen(s.chest) == 32 && std::strspn(s.chest, ".#o+") == 32 && std::strlen(s.arms) == 4 && std::strspn(s.arms, ".#o") == 4 && std::strchr("ap-", s.back), "pattern %d", n);
        for (int v = 0; v < kJerseyV; ++v) {
            if (s.back != '-') CHECK(strip_cell(n, 3, v) == strip_cell(n, 4, v) && strip_cell(n, 12, v) == strip_cell(n, 11, v), "pattern %d breaks at the seam", n);
            for (int u = 0; u < kJerseyU; ++u) CHECK(std::strchr(".#o+", strip_cell(n, u, v)) != nullptr);
        }
    }
    // Left and right as FM means them: u grows toward the player's right hand.
    CHECK(strip_cell(5, 6, 2) == '#' && strip_cell(5, 9, 2) == '.' && kStrips[5].arms[0] == '#' && kStrips[5].arms[2] == '.', "halves");
    CHECK(strip_cell(6, 6, 3) == '#' && strip_cell(6, 9, 3) == '.' && strip_cell(6, 6, 0) == '.' && strip_cell(6, 9, 0) == '#', "quarters");
    CHECK(strip_cell(8, 6, 3) == '#' && strip_cell(8, 10, 3) == '.' && strip_cell(8, 10, 0) == '#' && strip_cell(8, 5, 0) == '.', "a sash from the left shoulder");
    CHECK(strip_cell(20, 9, 3) == '#' && strip_cell(20, 5, 3) == '.' && strip_cell(20, 5, 0) == '#' && strip_cell(20, 10, 0) == '.', "a sash from the right shoulder");
    CHECK(strip_cell(17, 5, 1) == '#' && strip_cell(18, 10, 1) == '#', "the line at one side");
    CHECK(strip_cell(15, 0, 2) == '#' && strip_cell(15, 8, 2) == '#' && strip_cell(15, 8, 3) == '.' && strip_cell(15, 8, 1) == '.', "a band goes all the way round");
    CHECK(strip_cell(3, 0, 1) == '.' && strip_cell(3, 0, 3) == '#', "striped shirts keep a plain panel for the number");

    // The number can be read on every shirt, whatever its colours.
    Rng   r(2006);
    float worst = 9.0f;
    for (int i = 0; i < 6000; ++i) {
        Kit k;
        k.strip = i % 34;
        auto any = [&] { return tame({ r.range(0.0f, 1.0f), r.range(0.0f, 1.0f), r.range(0.0f, 1.0f) }); };
        k.shirt = any(); k.trim = any(); k.third = any(); k.number = i % 3 ? k.trim : k.shirt;
        const Rgb c = number_on(k);
        for (int v = 1; v <= 2; ++v) for (int u : { 14, 15, 0, 1 }) { const char q = strip_cell(k.strip, u, v); worst = std::min(worst, color_distance(c, q == '.' ? k.shirt : (q == 'o' ? k.third : k.trim))); }
    }
    CHECK(worst > 0.24f, "a number %.2f away from the shirt", worst);

    // Two sleeves, three colours.
    Kit k;
    k.shirt = hex(0xD01818); k.trim = hex(0xF0F0F0); k.third = hex(0x1830A0);
    auto paint = [&](int n) { k.strip = n; return make_player_palette(k, {}, {}); };
    Palette p = paint(26);
    CHECK(p[IX_SLEEVE] == p[jersey_ix(1, 4, 3)] && p[IX_SLEEVE] != p[IX_RSLEEVE] && p[IX_RSLEEVE] == p[jersey_ix(1, 8, 1)], "one sleeve");
    p = paint(24);
    std::set<uint32_t> front;
    for (int u = 4; u < 12; ++u) front.insert(p[jersey_ix(1, u, 1)]);
    CHECK(front.size() == 3 && p[IX_COLLAR] == p[IX_CUFF], "three colours: %zu", front.size());
    p = paint(12);
    CHECK(p[jersey_ix(1, 4, 1)] != p[jersey_ix(1, 5, 1)] && p[jersey_ix(1, 5, 1)] != paint(24)[jersey_ix(1, 9, 1)], "a thin line is a blend");

    // Who wears it: the men of that side, not their goalkeeper, not a man in another shirt.
    auto s = std::make_unique<Scene>();
    auto e = std::make_unique<Px25Extra>(sample_extra(sample_ground(20000, 2, 6, 3, 5), false));
    s->options.in_game = true; s->extra = e.get();
    Man m; m.side = FM3D_SIDE_HOME; m.role = FM3D_ROLE_ACTIVE; m.kit_shirt = e->kits[0].first; m.kit_trim = 0x26242EFFu; m.kit_number = 0xF8F6F0FFu; m.kit_shorts = m.kit_trim; m.kit_socks = m.kit_shirt;
    auto same = [](Rgb a, uint32_t raw) { return color_distance(a, tame(from_contract(raw))) < 0.001f; };
    CHECK(s->dress(m).strip == 3 && same(s->dress(m).trim, e->kits[0].second) && same(s->dress(m).third, e->kits[0].third));
    m.side = FM3D_SIDE_AWAY; CHECK(s->dress(m).strip == 1, "the home shirt on a visitor");
    m.kit_shirt = e->kits[1].first; CHECK(s->dress(m).strip == 15);
    m.role |= FM3D_ROLE_GK; CHECK(s->dress(m).strip == 1 && s->dress(m).keeper);
    m.role = FM3D_ROLE_ACTIVE; e->kits[1].pattern = 0xFF; CHECK(s->dress(m).strip == 1, "an unknown pattern");
    m.side = FM3D_SIDE_REFEREE; CHECK(s->dress(m).strip == -1);
    m.side = FM3D_SIDE_HOME; s->extra = nullptr; CHECK(s->dress(m).strip == 1, "without the second channel");
    s->options.in_game = false; CHECK(s->dress(m).strip == -1, "the demo keeps its own patterns");
}

static void test_real_match() { // what the first real matches taught
    auto s = std::make_unique<Scene>();
    s->build_art();
    auto e = std::make_unique<Px25Extra>(sample_extra(sample_ground(20000, 2, 6, 3, 5), false));
    s->options.in_game = true; s->extra = e.get();
    DemoMatch d; Fm3dMatchFrame f{};
    d.advance(0.0, [&](const Fm3dMatchFrame& g, double) { f = g; });
    World w; SnapshotBuffer b;
    auto play = [&](double from, double to, auto change) {
        for (double t = from; t < to; t += 1.0 / 60.0) { Fm3dMatchFrame g = f; change(g, t); b.push(g, t); if (b.sample(t, 1.0 / 60.0, w)) s->update(1.0f / 60.0f, w, 1026, 741); }
    };
    auto dancing = [&](int side) { int n = 0; for (int i = 0; i < s->world().count; ++i) { const int a = s->actor(i).out().anim; n += s->world().men[i].side == side && joyful(a); } return n; };
    // The home side scores; the telemetry lets the visitors celebrate, and goes on with it in the replay.
    auto wrong = [&](Fm3dMatchFrame& g) { for (int i = 0; i < g.player_count; ++i) if (g.players[i].team_side == FM3D_SIDE_AWAY) g.players[i].anim_hint = FM3D_ANIM_CELEBRATE; };
    play(0.0, 2.0, [&](Fm3dMatchFrame& g, double) { g.score_home = 0; g.score_away = 0; });
    CHECK(dancing(0) == 0 && dancing(1) == 0);
    play(2.0, 4.0, [&](Fm3dMatchFrame& g, double) { g.score_home = 1; g.score_away = 0; g.match_phase = FM3D_PHASE_GOAL; wrong(g); });
    CHECK(dancing(0) >= 10 && dancing(1) == 0, "%d of the scorers celebrate, %d of the others", dancing(0), dancing(1));
    int hanging = 0; // the beaten side hangs its heads, the keeper goes down on his knees
    for (int i = 0; i < s->world().count; ++i) if (s->world().men[i].side == 1) { const AnimOut& o = s->actor(i).out(); hanging += o.anim == A_DOWN || o.droop > 0; if (s->world().men[i].keeper()) CHECK(o.anim != A_CELEB_JUMP && o.anim != A_CELEB_RUN && (o.anim == A_DOWN || o.droop > 0), "the beaten keeper: %s", anim_name(o.anim)); }
    CHECK(hanging == 11, "%d of eleven hang their heads", hanging);
    play(4.0, 6.0, [&](Fm3dMatchFrame& g, double) { g.score_home = 0; g.score_away = 0; wrong(g); for (int i = 0; i < g.player_count; ++i) g.players[i].x = -g.players[i].x * 0.6f; g.ball.x = -20.0f; });
    CHECK(dancing(0) == 0 && dancing(1) == 0, "%d and %d still celebrate in the replay", dancing(0), dancing(1));

    // Joy belongs to the live moment: the first picture of the replay ends it, and so does the kick-off, even when nobody has moved.
    for (int how = 0; how < 3; ++how) {
        auto q = std::make_unique<Scene>(); q->build_art(); q->options.in_game = true; q->extra = e.get();
        SnapshotBuffer c; World v;
        auto cheering = [&] { int n = 0; for (int i = 0; i < q->world().count; ++i) { const int a = q->actor(i).out().anim; n += joyful(a) || a == A_DOWN || q->actor(i).out().droop > 0; } return n; };
        auto go = [&](double from, double to, int phase, int goals, bool centre) {
            for (double t = from; t < to; t += 1.0 / 60.0) {
                Fm3dMatchFrame g = f; g.match_phase = static_cast<uint8_t>(phase); g.score_home = static_cast<uint8_t>(goals); g.score_away = 0;
                if (centre) { g.ball.x = g.ball.y = g.ball.z = g.ball.vx = g.ball.vy = g.ball.vz = 0.0f; g.ball.owner_slot = -1; }
                for (int i = 0; i < g.player_count; ++i) if (goals) g.players[i].anim_hint = FM3D_ANIM_CELEBRATE; // the game itself goes on saying so
                c.push(g, t);
                if (c.sample(t, 1.0 / 60.0, v)) q->update(1.0f / 60.0f, v, 1026, 741);
            }
        };
        go(0.0, 1.0, FM3D_PHASE_LIVE, 0, false);
        go(1.0, 3.0, FM3D_PHASE_GOAL, 1, false);
        CHECK(cheering() >= 20, "after the goal %d of 22 are happy or sad", cheering());
        if (how == 0) go(3.0, 3.0 + c.delay() + 0.10, FM3D_PHASE_REPLAY, 1, false);
        if (how == 1) go(3.0, 3.0 + c.delay() + 0.55, FM3D_PHASE_LIVE, 1, true);
        if (how == 2) go(3.0, 3.6, FM3D_PHASE_LIVE, 1, false);
        CHECK((cheering() == 0) == (how != 2) && (q->goal_age() < 10.0f) == (how == 2), "case %d: %d are still at it", how, cheering());
        if (how == 0) { go(3.4, 6.0, FM3D_PHASE_REPLAY, 1, false); CHECK(cheering() == 0, "%d begin again while the goal is repeated", cheering()); go(6.0, 7.0, FM3D_PHASE_LIVE, 1, false); CHECK(cheering() == 0, "%d begin again after it", cheering()); }
    }

    // A shot past the keeper: nobody says that he dives, he does it all the same.
    for (int side : { -1, 1 }) for (float off : { 1.6f, -1.6f }) {
        auto q = std::make_unique<Scene>(); q->build_art(); q->options.in_game = true; q->extra = e.get();
        SnapshotBuffer c; bool dived = false, early = false;
        for (double t = 0.0; t < 2.4; t += 1.0 / 60.0) {
            Fm3dMatchFrame g = f; const float bx = 30.0f + (t > 1.2 ? static_cast<float>(t - 1.2) * 24.0f : 0.0f);
            g.ball.owner_slot = -1; g.ball.x = side * std::min(bx, 53.0f); g.ball.y = off; g.ball.z = 0.6f; g.ball.vx = t > 1.2 ? side * 24.0f : 0.0f; g.ball.vy = 0.0f;
            for (int i = 0; i < g.player_count; ++i) { Fm3dPlayer& p = g.players[i]; p.role_flags &= static_cast<uint8_t>(~FM3D_ROLE_HAS_BALL); p.anim_hint = FM3D_ANIM_IDLE; p.vx = p.vy = 0.0f; if (p.role_flags & FM3D_ROLE_GK) { p.x = p.team_side == (side < 0 ? 0 : 1) ? side * 51.0f : -side * 51.0f; p.y = 0.0f; p.z = 0.4f; } else { p.x = 0.0f; p.y = static_cast<float>(i) * 2.0f - 24.0f; } }
            c.push(g, t);
            if (!c.sample(t, 1.0 / 60.0, w)) continue;
            q->update(1.0f / 60.0f, w, 1026, 741);
            for (int i = 0; i < w.count; ++i) { const int a = q->actor(i).out().anim; if (is_dive(a)) { dived = dived || w.men[i].x * side > 0.0f; early = early || t < 1.6 || w.men[i].x * side < 0.0f; } }
        }
        CHECK(dived && !early, "side %d, %.1f m beside him: %s", side, off, dived ? "too early, or the wrong keeper" : "he stands and looks");
    }

    // A wide window at the goal shows the goal and its stand, not the dark behind.
    Camera cam; cam.base_zoom = 2;
    World g; g.ball.valid = true; g.ball.x = -50.0f;
    for (int i = 0; i < 300; ++i) cam.update(1.0f / 60.0f, g, s->stadium, 1702, 740, nullptr);
    const float behind = -static_cast<float>(s->stadium.hl) - (cam.pos().x - 851.0f * 0.5f);
    CHECK(behind < 851.0f * 0.27f && behind > 60.0f, "%.0f px behind the goal line", behind);
}

static void test_game_memory() { // hours of matches: other grounds, other benches, other views
    auto s = std::make_unique<Scene>();
    s->build_art();
    s->options.in_game = true;
    auto e = std::make_unique<Px25Extra>(sample_extra(sample_ground(56000, 3, 7, 3, 11), true));
    s->extra = e.get();
    Gpu gpu;
    CHECK(gpu.init(false, false) && gpu.offscreen(1026, 741) && s->upload(gpu));
    auto priv = [] { PROCESS_MEMORY_COUNTERS_EX m{}; GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&m), sizeof(m)); return static_cast<double>(m.PrivateUsage) / 1048576.0; };
    DemoRunner run;
    run.restart(*s, 0);
    // The driver of a real card fills its own stores in steps of some megabytes. A leak
    // of ours would show in every stretch, so the quietest of three counts.
    double mark[4] = {}, heap[4] = {};
    constexpr int kSettle = 7000, kStretch = 2000;
    for (int k = 0; k <= kSettle + 3 * kStretch; ++k) {
        if (k >= kSettle && (k - kSettle) % kStretch == 0) { const int i = (k - kSettle) / kStretch; mark[i] = priv(); heap[i] = heap_kb(); }
        if (k % 250 == 0) { e->ground = sample_ground(3000 + (k / 250) % 8 * 9000, (k / 250) % 4, (k / 250) % 8, (k / 250) % 6, static_cast<uint32_t>(k / 250 % 8)); s->reset(); }
        if (k % 50 == 0) { e->stats.view = static_cast<uint8_t>(k / 50 % 4); ++e->stats.heat_version; e->people[7 + k / 50 % 30].uid += 40; }
        run.step(*s, 1.0 / 60.0, 1026, 741);
        s->draw(gpu, 1026, 741);
    }
    const double grown = std::min({ mark[1] - mark[0], mark[2] - mark[1], mark[3] - mark[2] }), ours = std::min({ heap[1] - heap[0], heap[2] - heap[1], heap[3] - heap[2] });
    CHECK(s->stadium_builds() >= 40, "%d grounds", s->stadium_builds());
    CHECK(grown < 1.0 && ours < 64.0, "2000 pictures and 8 grounds cost %.2f MB, %.0f KB of them ours", grown, ours);
    std::printf("  %d grounds built, 2000 pictures: %+.2f MB (our heap %+.0f KB)\n", s->stadium_builds(), grown, ours);
}

static void write_made_up(const std::wstring& dir); // test_juice.h
static const uint16_t* u16(const wchar_t* s);
static void test_frames() { // sixty times a second: nothing allocated, nothing read from the disk
    auto s = std::make_unique<Scene>();
    s->build_art(); s->finish_art();
    s->options.in_game = true;
    auto e = std::make_unique<Px25Extra>(sample_extra(sample_ground(52000, 3, 7, 2, 11), true));
    s->extra = e.get();
    Gpu gpu;
    CHECK(gpu.init(false, false) && gpu.offscreen(1026, 741) && s->upload(gpu));
    ClubBook book; // years and nicknames, read beforehand: when a match brings other clubs, nothing is read any more
    write_made_up(L"build\\tmp\\made_up_frames_"); CHECK(book.open(L"build\\tmp\\made_up_frames_")); s->clubs = &book;
    struct { int knocks = 0, sighs = 0, falls = 0, turf = 0, trail = 0, flashes = 0, aside = 0, glides = 0, saves = 0; std::set<int> zooms; } saw;
    long long push = 0, sample = 0, update = 0, draw = 0; int frames = 0, goals = 0, replays = 0, faces = 0, worst = 0, stands = 0;
    uint64_t  reads = 0;
    auto io = [] { IO_COUNTERS c{}; GetProcessIoCounters(GetCurrentProcess(), &c); return c.ReadOperationCount; };
    auto play = [&](auto& match, double length, int weather, bool count) {
        match.weather = weather; match.restart();
        SnapshotBuffer b; World w; s->reset();
        const wchar_t* const clubs[2] = { stands & 1 ? L"Old Harbour" : L"Löwenbrück", stands & 1 ? L"Łódź Ćma" : L"Žďárské Pole" };
        std::memcpy(e->home_name, u16(clubs[0]), 46); std::memcpy(e->away_name, u16(clubs[1]), 46); ++stands;
        const uint64_t r0 = io();
        for (double t = 0.0; t < length; t += 1.0 / 60.0) {
            const int k = static_cast<int>(t * 60.0 + 0.5);
            long long n[4] = {};
            match.advance(t, [&](const Fm3dMatchFrame& g, double at) {
                Fm3dMatchFrame f = g;
                if (t > length * 0.6) { f.players[5].uid += 90001u; f.players[17].uid += 90007u; } // two substitutes: other faces, other figures
                if (f.match_phase == FM3D_PHASE_GOAL && std::fmod(t, length) > length - 2.5) f.match_phase = static_cast<uint8_t>(FM3D_PHASE_REPLAY);
                goals += f.match_phase == FM3D_PHASE_GOAL; replays += f.match_phase == FM3D_PHASE_REPLAY;
                n[0] += news_of([&] { b.push(f, at); });
            });
            if (static_cast<int>(t * 60.0) % 97 == 0) { e->stats.view = static_cast<uint8_t>(static_cast<int>(t) % 4); ++e->stats.heat_version; }
            bool ok = false;
            n[1] = news_of([&] { ok = b.sample(t, 1.0 / 60.0, w); });
            if (ok) n[2] = news_of([&] { s->update(1.0f / 60.0f, w, 1026, 741); });
            if (k % 240 == 120) n[2] += news_of([&] { s->camera.turn((k / 240) % 7 < 4 ? 1 : ((k / 240) % 7 < 6 ? -2 : 0), s->stadium, 1026, 741); }); // the wheel
            n[3] = news_of([&] { s->draw(gpu, 1026, 741); });
            if (!count || t < 0.1) continue; // the ground has just been built
            push += n[0]; sample += n[1]; update += n[2]; draw += n[3]; ++frames;
            saw.turf = std::max(saw.turf, s->fx.alive(s->seconds())); saw.trail += s->trail() > 0.3f; saw.flashes += s->flashes(); saw.glides += s->camera.gliding(); saw.zooms.insert(s->camera.zoom(s->stadium, 1026, 741));
            for (int i = 0; i < w.count; ++i) { saw.aside += s->aside(i).len() > 1.0f; saw.saves += is_dive(s->actor(i).out().anim) || s->actor(i).out().anim == A_GK_CLAIM; }
            worst = std::max(worst, static_cast<int>(n[0] + n[1] + n[2] + n[3]));
        }
        if (count) { reads += io() - r0; saw.knocks += s->drama.knocks; saw.sighs += s->drama.sighs; saw.falls += s->drama.falls; }
        faces = static_cast<int>(s->looks_made());
    };
    DemoMatch attack; StoryMatch story;
    play(attack, DemoMatch::kLoop, 1, false);
    play(story, StoryMatch::kLoop, 1, true);
    play(attack, DemoMatch::kLoop, 0, true);
    play(story, StoryMatch::kLoop, 2, true);
    CHECK(frames > 9000 && s->stadium_builds() == stands, "%d pictures, %d grounds", frames, s->stadium_builds());
    CHECK(saw.knocks == 2 && saw.sighs >= 2 && saw.falls == 4 && saw.turf > 60 && saw.trail > 40 && saw.flashes > 0 && saw.aside > 500 && saw.glides > 200 && saw.zooms.size() >= 4 && saw.saves > 300,
          "among them: post %d, heads in hands %d, falls %d, %d bits of turf at once, %d with a trail, %d cameras, %d steps aside, %d gliding, %zu zooms, %d of saves", saw.knocks, saw.sighs, saw.falls, saw.turf, saw.trail, saw.flashes, saw.aside, saw.glides, saw.zooms.size(), saw.saves);
    CHECK(goals > 60 && replays > 60, "%d and %d pictures of goals and replays", goals, replays);
    CHECK(push + sample + update + draw == 0, "in %d pictures: telemetry %lld, blending %lld, scene %lld, drawing %lld allocations, %d in the worst one", frames, push, sample, update, draw, worst);
    CHECK(reads == 0, "%llu reads from files", static_cast<unsigned long long>(reads));
    std::printf("  %d pictures with goals, replays, substitutes, two pairs of clubs and %zu zooms: %lld allocations, %llu file reads, %d looks made; up to %d particles at once\n", frames, saw.zooms.size(), push + sample + update + draw, static_cast<unsigned long long>(reads), faces, saw.turf);
}

static void test_game() { // the finished picture in the game
    Gpu  gpu;
    auto s = std::make_unique<Scene>();
    CHECK(gpu.init(false, false) && gpu.offscreen(1026, 741));
    s->build_art();
    CHECK(!s->atlas.overflow && s->chalk_layer().place.w == Chalk::kMaxW);
    s->options.in_game = true;
    s->looks.load(L"assets\\player_appearance.bin");
    CHECK(s->upload(gpu));
    auto e = std::make_unique<Px25Extra>(sample_extra(sample_ground(56000, 3, 7, 3, 11), true));
    s->extra = e.get();
    DemoRunner run;
    auto shot = [&](const wchar_t* file, double at, int view, int weather) {
        e->stats.view = static_cast<uint8_t>(view);
        run.restart(*s, weather);
        run.run_to(*s, at, gpu.width(), gpu.height());
        s->draw(gpu, gpu.width(), gpu.height());
        ImageRgba img;
        CHECK(gpu.read_back(img));
        if (file) write_png(file, img);
        return img;
    };
    s->camera.base_zoom = 2;
    CreateDirectoryW(L"build\\tmp\\game", nullptr);
    const ImageRgba clear = shot(L"build\\tmp\\game\\ru_clear.png", 3.0, 0, 0);
    CHECK(s->stadium.plan.shape == 7 && s->stadium_builds() == 1, "%d builds", s->stadium_builds());
    CHECK(s->sprites() < Gpu::kMaxSprites);
    // HD 2D++'s seating: about as many people as its rule says, the visitors in their own corner.
    int home = 0, away = 0, empty = 0, strangers = 0;
    s->camera.mode = Camera::Wide;
    shot(L"build\\tmp\\game\\ru_wide.png", 3.0, 0, 1);
    CHECK(s->camera.zoom(s->stadium, 1026, 741) == 1 && s->sprites() < Gpu::kMaxSprites, "%zu sprites in the widest picture", s->sprites());
    for (size_t i = 0; i < s->stadium.seats.size(); ++i) {
        const Seat& q = s->stadium.seats[i];
        const uint8_t r = s->seat_palette(i);
        const Stadium& st = s->stadium;
        const bool corner = q.block == 0 ? q.x >= st.guest_x : (q.block == 3 && q.y <= st.guest_y), gap = q.block == 3 && !corner && q.y <= st.guest_gap;
        if (r == 0xFF) { ++empty; continue; }
        const bool guest = r >= 24 && r < 40;
        (guest ? away : home) += 1;
        strangers += (guest && !corner) || (corner && r < 24) || gap;
    }
    const double taken = static_cast<double>(home + away) / static_cast<double>(home + away + empty);
    CHECK(strangers == 0, "%d people in the wrong sector", strangers);
    CHECK(taken > 0.72 && taken < 0.92, "%.0f%% of the seats are taken", taken * 100.0); // 0.87 of the capacity: base 0.87, a little less at the edges
    CHECK(away > 20 && home > 500, "%d and %d", home, away);
    std::printf("  %d at home, %d visitors, %d empty seats\n", home, away, empty);
    e->ground.fill = 1; e->ground.attendance = 5000;
    s->camera.mode = Camera::Broadcast;
    shot(nullptr, 1.0, 0, 0);
    int few = 0; for (size_t i = 0; i < s->stadium.seats.size(); ++i) few += s->seat_palette(i) != 0xFF;
    CHECK(few < (home + away) / 2, "a tenth of the seats, %d people", few);
    e->ground.fill = 9; e->ground.attendance = 48720;

    // The grass: chalk changes only when the numbers do, and lies where it should.
    Chalk chalk;
    CHECK(chalk.paint(*e, s->stadium) && !chalk.paint(*e, s->stadium), "painted twice for nothing");
    e->var.lines = 1; e->var.defender_x = 10.0f; e->var.attacker_x = 11.5f; e->var.attacker_y = 3.0f; e->var.margin_cm = 150; e->var.offside = 1;
    e->stats.shape = 0; for (auto& t : e->stats.trail) t.strength = 0;
    CHECK(chalk.paint(*e, s->stadium));
    const Image8& c = chalk.image();
    CHECK(c.get(c.w / 2 + 80, 5) == CK_LINE_D && c.get(c.w / 2 + 92, 2) == CK_LINE_A, "%d %d", c.get(c.w / 2 + 80, 5), c.get(c.w / 2 + 92, 2));
    shot(L"build\\tmp\\game\\ru_shots.png", 5.0, 1, 0);
    e->stats.shape = 1;
    shot(L"build\\tmp\\game\\ru_heat.png", 5.0, 2, 0);
    e->stats.table = 1; e->var.lines = 0; e->stats.shape = 0;
    shot(L"build\\tmp\\game\\ru_passes.png", 4.0, 3, 2);
    e->var.phase = 1; e->var.reason = 1; e->var.duration_ms = 2600; e->var.elapsed_ms = 1500; e->var.lines = 1; e->stats.table = 0;
    shot(L"build\\tmp\\game\\ru_var.png", 7.0, 0, 1);
    e->var.phase = 2; e->var.verdict = 1; e->var.positive = 1; e->var.elapsed_ms = 700;
    set_name(e->toast, 48, "Картинка сохранена: screenshots\\match_reports");
    const ImageRgba verdict = shot(L"build\\tmp\\game\\ru_goal.png", 9.2, 0, 0);
    CHECK(verdict.px != clear.px);

    // Every size the pitch can have in the game, every camera, both languages.
    for (auto [w, h] : { std::pair{ 180, 120 }, { 460, 240 }, { 640, 480 }, { 1026, 741 }, { 1400, 1010 }, { 2200, 1500 } }) {
        CHECK(gpu.offscreen(w, h));
        for (int mode = 0; mode < 3; ++mode) for (int view = 0; view < 4; ++view) {
            e->russian = view & 1; e->stats.table = view == 2; e->stats.view = static_cast<uint8_t>(view);
            s->camera.mode = static_cast<Camera::Mode>(mode);
            s->camera.base_zoom = Camera::natural_zoom(h);
            run.restart(*s, view);
            run.run_to(*s, 1.5, w, h);
            s->draw(gpu, w, h);
            CHECK(s->sprites() < Gpu::kMaxSprites, "%dx%d mode %d: %zu sprites", w, h, mode, s->sprites());
            for (const Inst& q : s->instances()) if (q.x + q.w * q.zoom < 0 || q.y + q.h * q.zoom < 0 || q.x > w || q.y > h) { CHECK(false, "drawn outside at %dx%d: %d,%d %dx%d", w, h, q.x, q.y, q.w, q.h); break; }
        }
    }
}

static void test_game_speed() { // the largest arena, all of it, in the rain, with the panel
    Gpu  gpu;
    auto s = std::make_unique<Scene>();
    CHECK(gpu.init(false, false) && gpu.offscreen(1026, 741));
    s->build_art();
    CHECK(s->upload(gpu));
    auto e = std::make_unique<Px25Extra>(sample_extra(sample_ground(56000, 3, 7, 3, 11), true));
    s->options.in_game = true; s->extra = e.get();
    s->camera.mode = Camera::Wide; s->camera.base_zoom = 2; e->stats.view = 2;
    DemoRunner run;
    run.restart(*s, 1);
    run.run_to(*s, 1.0, 1026, 741);
    Stats cpu, card;
    for (int i = 0; i < 400; ++i) {
        const double t0 = now_seconds();
        run.step(*s, 1.0 / 60.0, 1026, 741);
        s->draw(gpu, 1026, 741);
        gpu.flush();
        cpu.add((now_seconds() - t0) * 1000.0);
        Gpu::Timing g = gpu.gpu_time();
        for (int spin = 0; !g.valid && spin < 20000; ++spin) { YieldProcessor(); g = gpu.gpu_time(); }
        if (g.valid) card.add(g.gpu_ms);
    }
    CHECK(cpu.mean() + card.mean() < 2.0, "%.2f + %.2f ms", cpu.mean(), card.mean());
    std::printf("  in the game, whole arena at night in the rain: %.2f ms a picture (CPU %.2f, card %.2f; 99th percentile %.2f + %.2f), %zu sprites\n", cpu.mean() + card.mean(), cpu.mean(), card.mean(), cpu.pct(0.99), card.pct(0.99), s->sprites());
}

#include "test_juice.h"
#include "test_retro.h"
#include "test_v23.h"
#include "test_eras.h"

int main(int argc, char** argv) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    const struct { const char* name; void (*fn)(); } groups[] = {
        { "contract", test_contract }, { "shm", test_shm }, { "palette", test_palette }, { "sprites", test_sprites }, { "anim", test_anim }, { "buffer", test_buffer },
        { "ball", test_ball }, { "looks", test_looks }, { "traits", test_traits }, { "scene", test_scene }, { "cards", test_cards }, { "folding", test_folding }, { "goal", test_goal }, { "drama", test_drama }, { "sha", test_sha }, { "extra", test_extra }, { "strips", test_strips }, { "real_match", test_real_match }, { "game_memory", test_game_memory }, { "frames", test_frames }, { "woodwork", test_woodwork }, { "saves", test_saves }, { "pool", test_pool }, { "officials", test_officials }, { "stands", test_stands }, { "micro", test_micro }, { "zoom", test_zoom }, { "clubs", test_clubs }, { "crowding", test_crowding }, { "grounds", test_grounds }, { "game", test_game }, { "game_speed", test_game_speed }, { "render", test_render }, { "leaks", test_leaks }, { "era", test_era }, { "then", test_then }, { "icons", test_icons }, { "heights", test_heights }, { "captains", test_captains }, { "strikes", test_strikes }, { "joy", test_joy }, { "wind", test_wind }, { "live_captain", test_live_captain }, { "light", test_light }, { "boards", test_boards }, { "turf", test_turf }, { "wall", test_wall }, { "lens", test_lens }, { "tv", test_tv }, { "showcase", test_showcase }, { "memory", test_memory }, { "styles", test_styles }, { "faces", test_faces }, { "goggles", test_goggles }, { "nineties", test_nineties }, { "replay", test_replay }, { "resize", test_resize } };
    int bad_groups = 0, ran = 0;
    for (const auto& g : groups) {
        bool wanted = argc < 2;
        for (int i = 1; i < argc; ++i) wanted = wanted || !std::strcmp(argv[i], g.name);
        if (!wanted) continue;
        ++ran;
        const int    c0 = g_checks, f0 = g_failed;
        const double t0 = now_seconds();
        g.fn();
        const int failed = g_failed - f0;
        bad_groups += failed != 0;
        std::printf("%s %-9s %6d checks  %.1f s\n", failed ? "FAIL" : "ok  ", g.name, g_checks - c0, now_seconds() - t0);
        std::fflush(stdout);
    }
    return ran == 0 ? 64 : (bad_groups ? 1 : 0);
}
