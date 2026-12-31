// =============================================================================
// stage.cpp - a rehearsal of the display mode without FM 2006.
//
// A 32-bit program that takes the game's place: it is linked to the game's base
// address with a large empty area where the game's code and data would be, lays
// out the objects of a match with the offsets the mod reads, loads the finished
// DLL and calls its hooks through the very vtable slots the DLL has patched. The
// DLL then does what it does in the game: HD 2D++ draws, F10 starts the viewer,
// telemetry flows. Not a line of FM 2006 is involved.
//
//   stage DLL FOLDER [show | tour | events] [ground]
//
// Prints one line per check; exit code 0 means that all of them held. The window
// opens behind all others and never takes the focus. CC0-1.0.
// =============================================================================
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <vector>

#include "../src/overlay.h"
#include "../src/shm_client.h"
#include "../src/story.h"

using namespace px;

// ---- the game's address space -------------------------------------------------
constexpr uintptr_t kFmTop = 0x01600000u;
static uint8_t g_fm[kFmTop - 0x00430000u]; // .bss, covers everything the DLL looks at

template <class T> static void put(void* base, size_t off, T v) { std::memcpy(static_cast<uint8_t*>(base) + off, &v, sizeof(T)); }
template <class T> static T get(const void* base, size_t off) { T v; std::memcpy(&v, static_cast<const uint8_t*>(base) + off, sizeof(T)); return v; }
static void at_address(uintptr_t va, uint32_t v) { *reinterpret_cast<volatile uint32_t*>(va) = v; }

static volatile LONG g_native_renders = 0, g_layouts = 0;
static void code(uintptr_t va, std::initializer_list<uint8_t> bytes) {
    DWORD old = 0;
    VirtualProtect(reinterpret_cast<void*>(va), bytes.size(), PAGE_EXECUTE_READWRITE, &old);
    size_t i = 0;
    for (uint8_t b : bytes) reinterpret_cast<volatile uint8_t*>(va)[i++] = b;
}
// lock inc dword ptr [counter] ; ret n
static void counting_stub(uintptr_t va, volatile LONG* counter, uint8_t pop) {
    const uint32_t a = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(counter));
    code(va, { 0xF0, 0xFF, 0x05, uint8_t(a), uint8_t(a >> 8), uint8_t(a >> 16), uint8_t(a >> 24), 0xC2, pop, 0x00 });
}

constexpr uintptr_t kPwp = 0x0116AC8Cu, kMpp = 0x010907A4u;
constexpr uint32_t  kPlayerIcon = 0x011776FCu, kOfficialIcon = 0x0117EEBCu, kMedicIcon = 0x0117EF4Cu, kBallIcon = 0x0117EE5Cu;

static void build_address_space() {
    at_address(kPwp + 0 * 4, 0x00CA54F0u);
    at_address(kPwp + 14 * 4, 0x00CA31E0u);
    at_address(kPwp + 29 * 4, 0x00CA4EC0u);
    at_address(kMpp + 5 * 4, 0x006598D0u);
    code(0x00CA54F0u, { 0xC2, 0x04, 0x00 });          // destructor(flags)
    code(0x00CA31E0u, { 0xC2, 0x04, 0x00 });          // set_bounds(rect)
    counting_stub(0x00CA4EC0u, &g_native_renders, 4); // render(surface): the game's own pitch
    counting_stub(0x00CA3570u, &g_layouts, 0);        // recalc_layout()
    code(0x006598D0u, { 0xC2, 0x08, 0x00 });          // handle_event(id, event)
}

// ---- objects of a match -------------------------------------------------------
struct Text { uint8_t data[16] = {}; wchar_t chars[32] = {}; };
static void set_text(void* si_string, Text& t, const wchar_t* s) { // FM's string: +8 -> { +4 length, +8 characters }
    wcsncpy(t.chars, s, 31);
    put<uint16_t>(t.data, 4, static_cast<uint16_t>(wcslen(t.chars)));
    put<const wchar_t*>(t.data, 8, t.chars);
    put<const void*>(si_string, 8, t.data);
}

struct Icon { alignas(8) uint8_t o[0x300] = {}; uint8_t label[0x20] = {}; Text shirt, name; };
struct Ground { uint32_t uid; int capacity, attendance; uint16_t rep; int nation, continent; float lat, lon; const wchar_t *home, *away; uint32_t kit[2][3]; uint8_t strip[2]; int bench; }; // kit: first, second and third colour

static const Ground kGrounds[] = {
    { 990001u, 41000, 38700, 6900, 765, 3, 53.4f, -2.2f, L"Pixelton United", L"Byteham", { { 0xFFC8322Eu, 0xFFF4F0E6u, 0xFFF4F0E6u }, { 0xFF2F5FB0u, 0xFFF4F0E6u, 0xFF1C2A44u } }, { 3, 8 }, 12 },
    { 676u, 54074, 53800, 8900, 765, 3, 53.4f, -2.9f, L"Liverpool", L"Real Madrid", { { 0xFFC8102Eu, 0xFFFFFFFFu, 0xFFF6EB61u }, { 0xFFFFFFFFu, 0xFF3A3F8Fu, 0xFF3A3F8Fu } }, { 1, 10 }, 15 }, // the longest bench of the mod's rules
    { 990002u, 2100, 640, 900, 800, 3, 49.6f, 24.0f, L"Скала", L"Рух", { { 0xFF2E7D4Fu, 0xFFFFFFFFu, 0xFFFFFFFFu }, { 0xFFF2C230u, 0xFF1C1C1Cu, 0xFF1C1C1Cu } }, { 4, 17 }, 7 },
    { 1317u, 74475, 51200, 7400, 771, 3, 52.5f, 13.2f, L"Hertha", L"Bayern München", { { 0xFF1F5FB4u, 0xFFFFFFFFu, 0xFFFFFFFFu }, { 0xFFD0212Fu, 0xFFFFFFFFu, 0xFFFFFFFFu } }, { 11, 12 }, 9 },
};

class Match {
public:
    static constexpr int kW = 1026, kH = 741; // the pitch panel of the game in a window of 1916 x 1006
    static constexpr double kLength = 1100.0, kWidth = 750.0;
    int px0 = 534, py0 = 143, pw = kW, ph = kH;
    alignas(8) uint8_t pwp[0xD00] = {}, mpp[0x100] = {}, mc[0x3200] = {}, mi[0xAB400] = {}, fx[0xE00] = {}, core[0x100] = {}, stadium[0x80] = {}, city[0x80] = {}, nation[0x100] = {}, continent[0x40] = {};
    alignas(8) uint8_t team[2][0x100] = {}, club[2][0x100] = {}, manager[2][0x20] = {}, stats[2][24 * 0x50] = {}, mp[56][0xF40] = {}, sides[2][0x700] = {};
    uint8_t list[0x10] = {};
    std::vector<Icon> icons = std::vector<Icon>(1 + 22 + 32 + 3 + 4);
    std::vector<const void*> arr;
    Text      club_text[2];
    std::unique_ptr<ScriptedMatch> demo = std::make_unique<DemoMatch>();
    double    loop = DemoMatch::kLoop, t = 0.0;

    // The list of events the game's playback works off, as var_mod.h describes it: [mc + 0x31D0]
    // is an object with the number of entries at +8 and a function that hands out one of them.
    struct Entry { int16_t raw, variant; int32_t slice, extra; int8_t slot, side; int16_t rest; };
    struct EventList { void* const* table; uint32_t rest; int16_t count, rest2; } events{};
    std::vector<Entry> said;
    static inline const std::vector<Entry>* g_said = nullptr;
    static inline LONG g_asked = 0;
    static void* __fastcall entry_at(void*, void*, int32_t i) { ++g_asked; return i >= 0 && i < static_cast<int32_t>(g_said->size()) ? const_cast<Entry*>(&(*g_said)[static_cast<size_t>(i)]) : nullptr; }
    static int32_t slice_at(double s) { return static_cast<int32_t>((20 * 60 + s) * 4.0 * 1.35); } // the engine's own steps run faster than the clock on the screen
    void say(double at, int id, int side, int slot) { said.push_back({ static_cast<int16_t>(0x1F40 + id), 1, slice_at(at), 0, static_cast<int8_t>(slot), static_cast<int8_t>(side), 0 }); }
    void tell_story() { // the passages of story.h with what the game would say to them
        demo = std::make_unique<StoryMatch>();
        loop = StoryMatch::kLoop;
        said.clear();
        say(0.3, 53, 0, 0); say(1.0, 50, 0, 7); say(2.25, 64, 0, 11); say(3.75, 45, 0, 9); say(4.15, 164, 1, 1); say(4.9, 763, 1, 0);
        say(9.25, 174, 0, 6); say(9.5, 57, 1, 0);
        say(17.1, 44, 0, 8); say(18.5, 56, 0, 9);
        say(23.6, 54, 0, 0); say(25.8, 59, 0, 3);
        say(29.2, 58, 0, 0); say(32.3, 63, 0, 14); say(32.5, 406, 0, 14); say(32.7, 145, 0, 14);
    }
    void seek(double to) { t = to; demo->restart(); demo->advance(to, [](const Fm3dMatchFrame&, double) {}); } // another highlight
    int       weather = 0, extra_goals = 0, bench = 7;
    Fm3dMatchFrame f{};

    void build(const Ground& g) {
        put<uint32_t>(pwp, 0, kPwp);
        pwp[0x20] = 0x02;
        place(px0, py0, pw, ph);
        put<uint16_t>(pwp, 0x68, 0x04);
        put<double>(pwp, 0xA0, 24.0);
        put<int16_t>(pwp, 0xAA, 12);
        put<double>(pwp, 0xC28, kLength); // tenths of a yard
        put<double>(pwp, 0xC30, kWidth);
        put<int16_t>(pwp, 0xC20, 18);
        put<int16_t>(pwp, 0xC22, 7);
        put<const void*>(pwp, 0xB60, list);
        put<int16_t>(pwp, 0xB66, 0);
        for (const Icon& i : icons) arr.push_back(i.o);
        put<const void*>(list, 4, arr.data());
        put<int16_t>(list, 8, static_cast<int16_t>(arr.size()));
        const uint32_t kits[6][3] = { { g.kit[0][0], g.kit[0][2], g.kit[0][1] }, { 0xFF3E8E57u, 0xFF1C2A22u, 0xFFFFFFFFu }, { g.kit[1][0], g.kit[1][2], g.kit[1][1] }, { 0xFFE8A02Eu, 0xFF2A1C10u, 0xFF101010u }, { 0xFF181C22u, 0xFFFAD424u, 0xFFFFFFFFu }, { 0xFFFFFFFFu, 0xFFC23A36u, 0xFFC23A36u } };
        for (int k = 0; k < 6; ++k) for (int c = 0; c < 3; ++c) put<uint32_t>(pwp, 0xB6C + static_cast<size_t>(k) * 20 + static_cast<size_t>(c) * 4, kits[k][c]);
        put<uint32_t>(mpp, 0, kMpp);
        put<const void*>(mpp, 0x64, mc);
        put<const void*>(mpp, 0x84, pwp);
        put<int32_t>(mc, 0x10, 1);
        put<const void*>(mc, 0x38, mi);
        put<int32_t>(mc, 0xDBC, -1);
        put<uint32_t>(mi, 0xA0C, 0x10u | 0x01u | 0x40u); // first half, being played
        put<const void*>(mi, 0xA8, fx);
        for (int s = 0; s < 2; ++s) { put<const void*>(mi, 0xA0 + static_cast<size_t>(s) * 4, sides[s]); sides[s][0x5B5] = g.strip[s]; }
        bench = g.bench;
        put<const void*>(fx, 0x08, core);
        put<uint32_t>(core, 0, 0x010A1854u);
        put<const void*>(core, 0x10, stadium);
        put<uint32_t>(core, 0x38, 0x00E32604u);
        // The middle of September, of the year the rehearsal asks for. The game keeps today's date at a place of its own as well.
        char      asked[8] = {};
        const int year = GetEnvironmentVariableA("STAGE_YEAR", asked, sizeof(asked)) ? std::atoi(asked) : 2025;
        put<uint16_t>(core, 0x3C, 258);
        put<uint16_t>(core, 0x3E, static_cast<uint16_t>(year));
        at_address(0x014EAB38u, 258u | static_cast<uint32_t>(year) << 16);
        core[0x40] = 16;
        put<int32_t>(core, 0x74, g.attendance);
        put<uint32_t>(stadium, 0, 0x01108EFCu);
        put<uint32_t>(stadium, 0x14, g.uid);
        put<int32_t>(stadium, 0x34, g.capacity);
        put<int32_t>(stadium, 0x38, g.capacity);
        put<const void*>(stadium, 0x48, city);
        put<uint32_t>(city, 0, 0x010E1794u);
        put<float>(city, 0x30, g.lat);
        put<float>(city, 0x34, g.lon);
        put<int16_t>(city, 0x52, 120);
        put<const void*>(city, 0x2C, nation);
        put<uint32_t>(nation, 0, 0x010F1934u);
        put<int32_t>(nation, 0x14, g.nation);
        put<const void*>(nation, 0xC8, continent);
        put<uint32_t>(continent, 0, 0x010F8204u);
        put<int32_t>(continent, 0x14, g.continent);
        for (int s = 0; s < 2; ++s) {
            put<const void*>(core, s ? 0x28 : 0x1C, team[s]);
            put<int32_t>(team[s], 0x14, 5000 + s);
            put<const void*>(team[s], 0x38, club[s]);
            put<uint16_t>(team[s], 0x6C, g.rep);
            put<const void*>(team[s], 0x70, manager[s]);
            put<uint32_t>(manager[s], 0, s ? 0x010DF484u : 0x010F724Cu); // a person manages the home side
            put<uint32_t>(club[s], 0, 0x010EFFCCu);
            put<const void*>(club[s], 0xDC, nation);
            set_text(club[s] + 0x30, club_text[s], s ? g.away : g.home);
            uint8_t* ts = fx + (s ? 0xC70 : 0xB80);
            ts[0x0C] = 18;
            put<const void*>(ts, 0xCC, stats[s]);
            put<int32_t>(ts, 0x30, s ? 420 : 580);
        }
        static void* const table[16] = { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, reinterpret_cast<void*>(&entry_at) }; // the slot at +0x28
        if (said.empty()) say(5.0, 547, -1, 0);
        g_said = &said;
        events = { table, 0u, static_cast<int16_t>(said.size()), 0 };
        put<const void*>(mc, 0x31D0, &events);
        demo->weather = weather;
        demo->restart();
        step(0.0);
    }

    void place(int x, int y, int w, int h) { // in the coordinates of the interface
        px0 = x; py0 = y; pw = w; ph = h;
        put<int16_t>(pwp, 0x28, static_cast<int16_t>(x));
        put<int16_t>(pwp, 0x2A, static_cast<int16_t>(y));
        put<int16_t>(pwp, 0x2C, static_cast<int16_t>(w));
        put<int16_t>(pwp, 0x2E, static_cast<int16_t>(h));
        const double k = std::min((w - 130.0) / kLength, (h - 150.0) / kWidth);
        put<double>(pwp, 0xC58, k);
        put<int16_t>(pwp, 0xC4C, static_cast<int16_t>(x + (w - kLength * k) * 0.5));
        put<int16_t>(pwp, 0xC4E, static_cast<int16_t>(y + (h - kWidth * k) * 0.58));
        put<int16_t>(pwp, 0xC50, static_cast<int16_t>(y + h - 40));
    }

    void icon(Icon& i, uint32_t vtable, float mx, float my, float mz, float facing, int team_ix, const wchar_t* shirt, const wchar_t* name, int role) {
        uint8_t* o = i.o;
        put<uint32_t>(o, 0, vtable);
        put<double>(o, 0x08, (my / 68.0 + 0.5) * kWidth); // the demo's 105 by 68 metres, laid over FM's pitch
        put<double>(o, 0x10, (mx / 105.0 + 0.5) * kLength);
        put<double>(o, 0x18, vtable == kBallIcon ? mz / 5.4 : mz / 0.8);
        put<int16_t>(o, 0x26, static_cast<int16_t>(std::lround(facing * 57.29578f + 90.0f)));
        put<int32_t>(o, 0x27C, team_ix);
        if (role) { put<int32_t>(o, 0x2D0, role); return; }
        if (!shirt) return;
        set_text(o + 0x2D0, i.shirt, shirt);
        put<const void*>(o, 0x258, i.label);
        set_text(i.label + 0x04, i.name, name);
    }

    void step(double dt) {
        t += dt; gone += dt;
        name_captains();
        if (t >= loop) { t -= loop; demo->restart(); extra_goals += 1; }
        demo->advance(t, [&](const Fm3dMatchFrame& g, double) { f = g; });
        static const wchar_t* const kNames[22] = { L"Kane", L"Müller", L"Šeško", L"Mbappé", L"Гончар", L"Ødegaard", L"Vinícius Jr", L"Saka", L"Rice", L"White", L"Raya",
                                                   L"Courtois", L"Rüdiger", L"Militão", L"Мельник", L"Camavinga", L"Valverde", L"Bellingham", L"Rodrygo", L"García", L"Mendy", L"Carvajal" };
        size_t n = 0;
        icon(icons[n++], kBallIcon, f.ball.x, f.ball.y, f.ball.z, 0.0f, 0, nullptr, nullptr, 0);
        int k = 0;
        for (int i = 0; i < f.player_count; ++i) {
            const Fm3dPlayer& p = f.players[i];
            if (p.team_side > FM3D_SIDE_AWAY || k >= 22) continue;
            const bool keeper = (p.role_flags & FM3D_ROLE_GK) != 0;
            wchar_t    shirt[4];
            swprintf(shirt, 4, L"%d", p.shirt_number);
            icon(icons[n], kPlayerIcon, p.x, p.y, p.z, p.facing_rad, (p.team_side ? 2 : 0) + (keeper ? 1 : 0), shirt, kNames[k], 0);
            link(static_cast<int>(n), k, 700000u + static_cast<uint32_t>(k));
            ++n; ++k;
        }
        for (int i = 0; i < bench * 2; ++i) { // the bench, beyond the far touchline
            wchar_t shirt[4], name[16];
            const bool visitors = i >= bench;
            swprintf(shirt, 4, L"%d", 12 + i % bench);
            swprintf(name, 16, L"Reserve%c", L'A' + i);
            // As in a real match: rows of six, two yards apart, 45 and 43 yards from the middle.
            const float yard_x = (visitors ? 4.8f : -17.5f) + static_cast<float>(i % bench % 6) * 2.0f, yard_y = -45.0f + static_cast<float>(i % bench / 6) * 2.0f;
            icon(icons[n], kPlayerIcon, yard_x * 105.0f / 110.0f, yard_y * 68.0f / 75.0f, 0.0f, 1.57f, visitors ? 2 : 0, shirt, name, 0);
            link(static_cast<int>(n), 22 + i, 710000u + static_cast<uint32_t>(i));
            ++n;
        }
        const float bx = f.ball.x, by = f.ball.y;
        icon(icons[n++], kOfficialIcon, clampv(bx - 9.0f, -40.0f, 40.0f), clampv(by + 7.0f, -28.0f, 28.0f), 0.0f, 0.0f, 4, nullptr, nullptr, 2);
        icon(icons[n++], kOfficialIcon, clampv(bx, -52.0f, 0.0f), -35.0f, 0.0f, 1.57f, 4, nullptr, nullptr, 3);
        icon(icons[n++], kOfficialIcon, clampv(bx, 0.0f, 52.0f), 35.0f, 0.0f, -1.57f, 4, nullptr, nullptr, 3);
        const bool hurt = t > 9.5 && t < 14.0; // after the goal somebody needs the medics
        const float mid = -39.0f * 68.0f / 75.0f, corner = -41.0f * 68.0f / 75.0f; // two on one spot at halfway, two behind the corner flag
        icon(icons[n++], kMedicIcon, hurt ? static_cast<float>(std::min(1.0, (t - 9.5) / 3.0)) * 12.0f : 0.0f, hurt ? -20.0f : mid, 0.0f, 1.57f, 5, nullptr, nullptr, 0);
        icon(icons[n++], kMedicIcon, 0.0f, mid, 0.0f, 1.57f, 5, nullptr, nullptr, 0);
        icon(icons[n++], kMedicIcon, 53.0f * 105.0f / 110.0f, corner, 0.0f, 1.57f, 5, nullptr, nullptr, 0);
        icon(icons[n++], kMedicIcon, 57.0f * 105.0f / 110.0f, corner, 0.0f, 1.57f, 5, nullptr, nullptr, 0);
        put<int16_t>(list, 8, static_cast<int16_t>(n));

        put<int32_t>(mi, 0xC4, static_cast<int32_t>((20 * 60 + t) * 10.0)); // the clock on the screen is this, times the factor, by eight
        put<double>(mi, 0xAB330, 0.8);
        put<int32_t>(mi, 0xC8, slice_at(t));
        int16_t here = -1; // the entry that was commented on last
        while (here + 1 < static_cast<int16_t>(said.size()) && said[static_cast<size_t>(here + 1)].slice <= slice_at(t)) ++here;
        put<int16_t>(mc, 0x303E, here);
        core[0x88] = static_cast<uint8_t>(f.score_home + extra_goals);
        core[0x8E] = f.score_away;
        static constexpr int8_t kPrecip[5] = { 0, 3, 9, 0, 2 };
        fx[0xD60] = 1; fx[0xD61] = static_cast<uint8_t>(kPrecip[weather]); fx[0xD62] = weather == 2 ? 0xFD : 14;
        if (weather == 1) core[0x40] = 21;
    }

    double gone = 0.0; // since the curtain rose, however often the passage has begun again
    static constexpr int kCaptain = 5, kVice = 7; // of the home side; the captain is taken off after a while
    void name_captains() { fx[0xB80 + 0x8D] = static_cast<uint8_t>(gone < 6.0 ? kCaptain : kVice); fx[0xC70 + 0x8D] = 3; }
    void link(int icon_ix, int k, uint32_t uid) { // which person an icon stands for
        const bool visitors = k < 22 ? k >= 11 : k - 22 >= bench;
        mp[k][0x914] = static_cast<uint8_t>(k < 22 ? k % 11 : 11 + (k - 22) % bench); // his number in the list of his team, and the block of the match in which the captain's number stands
        put<const void*>(mp[k], 0xF28, fx + (visitors ? 0xC70 : 0xB80));
        put<uint32_t>(mp[k], 0, 0x010DE398u);
        put<uint32_t>(mp[k], 0x0C, uid);
        put<int32_t>(mp[k], 0x390, 765);
        uint8_t* e = mc + 0xDD0 + static_cast<size_t>(k) * 0x58;
        put<int16_t>(e, 0, static_cast<int16_t>(icon_ix));
        put<const void*>(e, 0x3C, mp[k]);
        put<int16_t>(mc, 0x3032, static_cast<int16_t>(std::max<int>(get<int16_t>(mc, 0x3032), k + 1)));
    }
    void substitute(int side, int slot) { stats[side][static_cast<size_t>(slot) * 0x50 + 0x22] = 60; }
};

// ---- the window ------------------------------------------------------------------
static HBITMAP g_backdrop = nullptr;
static int     g_clicks = 0, g_tabs = 0;
static LRESULT CALLBACK game_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_ERASEBKGND: return 1;
        case WM_LBUTTONDOWN: ++g_clicks; return 0;
        case WM_KEYDOWN: g_tabs += wp == VK_TAB; return 0;
        case WM_CLOSE: return 0;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC         dc = BeginPaint(h, &ps), mem = CreateCompatibleDC(dc);
            RECT        c;
            GetClientRect(h, &c);
            if (g_backdrop) { HGDIOBJ old = SelectObject(mem, g_backdrop); BitBlt(dc, 0, 0, c.right, c.bottom, mem, 0, 0, SRCCOPY); SelectObject(mem, old); }
            else FillRect(dc, &c, static_cast<HBRUSH>(GetStockObject(DKGRAY_BRUSH)));
            DeleteDC(mem);
            EndPaint(h, &ps);
            return 0;
        }
        default: return DefWindowProcW(h, msg, wp, lp);
    }
}

static bool save_window(HWND h, const std::wstring& path) { // what the compositor has of this window
    RECT r;
    GetWindowRect(h, &r);
    const int  w = static_cast<int>(r.right - r.left), n = static_cast<int>(r.bottom - r.top);
    HDC        screen = GetDC(nullptr), mem = CreateCompatibleDC(screen);
    BITMAPINFO bi{};
    bi.bmiHeader = { sizeof(BITMAPINFOHEADER), w, -n, 1, 32, BI_RGB, 0, 0, 0, 0, 0 };
    void*   bits = nullptr;
    HBITMAP dib  = CreateDIBSection(mem, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ old  = SelectObject(mem, dib);
    const bool ok = PrintWindow(h, mem, 2 /* PW_RENDERFULLCONTENT */) != 0;
    GdiFlush();
    if (FILE* f = ok ? _wfopen(path.c_str(), L"wb") : nullptr) {
        const DWORD size = static_cast<DWORD>(w * n * 4);
        BITMAPFILEHEADER bh{ 0x4D42, 54u + size, 0, 0, 54u };
        std::fwrite(&bh, 14, 1, f);
        std::fwrite(&bi.bmiHeader, 40, 1, f);
        std::fwrite(bits, size, 1, f);
        std::fclose(f);
    }
    SelectObject(mem, old);
    DeleteObject(dib);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
    return ok;
}

// ---- the rehearsal ------------------------------------------------------------------
using StageFn  = int(__cdecl*)(int, intptr_t, intptr_t, intptr_t);
using RenderFn = void(__fastcall*)(void*, void*, void*);
using EventFn  = void(__fastcall*)(void*, void*, uint32_t, void*);
using DtorFn   = void(__fastcall*)(void*, void*, uint8_t);

static int  g_failed = 0;
static void check(bool ok, const char* fmt, ...) {
    char    text[300];
    va_list a;
    va_start(a, fmt);
    std::vsnprintf(text, sizeof(text), fmt, a);
    va_end(a);
    std::printf("%s %s\n", ok ? "ok    " : "FAILED", text);
    g_failed += !ok;
}

struct Theatre {
    double   spent = 0.0; // on the game's own thread, inside the render hook
    int      renders = 0;
    Match&   m;
    HWND     win;
    StageFn  stage;
    double   last = now_seconds();
    bool     visible = true;

    template <class F> F slot(uintptr_t vtable, int i) const { return reinterpret_cast<F>(*reinterpret_cast<uintptr_t*>(vtable + static_cast<uintptr_t>(i) * 4)); }
    void event(uint32_t id) { slot<EventFn>(kMpp, 5)(m.mpp, nullptr, id, nullptr); }
    void turn() { // one turn of the game's loop, about sixty a second
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
        const double now = now_seconds();
        if (now - last < 0.0155) { Sleep(1); return; }
        m.step(std::min(now - last, 0.05));
        last = now;
        if (!visible) return;
        const double a = now_seconds();
        slot<RenderFn>(kPwp, 29)(m.pwp, nullptr, nullptr);
        spent += now_seconds() - a;
        ++renders;
    }
    void run(double seconds) { const double until = now_seconds() + seconds; while (now_seconds() < until) turn(); }
    // Plays on until `done` holds; the time that took, or a negative number.
    double until(double limit, const std::function<bool()>& done) {
        const double t0 = now_seconds();
        while (now_seconds() - t0 < limit) { turn(); if (done()) return now_seconds() - t0; }
        return -1.0;
    }
    void press(UINT vk) { // F10 comes as a system key
        const bool sys = vk == VK_F10;
        SendMessageW(win, sys ? WM_SYSKEYDOWN : WM_KEYDOWN, vk, 0x00000001);
        SendMessageW(win, sys ? WM_SYSKEYUP : WM_KEYUP, vk, static_cast<LPARAM>(0xC0000001u));
    }
    int counter(int i) const { return stage(4, i, 0, 0); }
    HWND overlay() const { return FindWindowW(OverlayWindow::kClass, nullptr); }
    bool overlay_up() const { const HWND o = overlay(); return o && IsWindowVisible(o); }
    RECT pitch(double scale = 1.0) const {
        POINT o{ 0, 0 };
        ClientToScreen(win, &o);
        auto k = [&](int v) { return static_cast<LONG>(std::lround(v * scale)); };
        return { o.x + k(m.px0), o.y + k(m.py0), o.x + k(m.px0 + m.pw), o.y + k(m.py0 + m.ph) };
    }
    int off_by(double scale = 1.0) const { // pixels between where the picture is and where it belongs
        RECT a{};
        const RECT b = pitch(scale);
        GetWindowRect(overlay(), &a);
        return static_cast<int>(std::max({ std::abs(a.left - b.left), std::abs(a.top - b.top), std::abs(a.right - b.right), std::abs(a.bottom - b.bottom) }));
    }
};

static bool directly_above(HWND upper, HWND lower) { // no window that can be seen there lies between the two
    RECT r{};
    GetWindowRect(upper, &r);
    for (HWND h = GetWindow(lower, GW_HWNDPREV); h; h = GetWindow(h, GW_HWNDPREV)) {
        if (h == upper) return true;
        if (covers(h, r)) return false;
    }
    return false;
}
static void tell_order(HWND upper, HWND lower) { // kinds of windows only, nobody's titles
    RECT r{};
    GetWindowRect(upper, &r);
    int n = 0, skipped = 0;
    for (HWND h = GetWindow(lower, GW_HWNDPREV); h && n < 40; h = GetWindow(h, GW_HWNDPREV)) {
        wchar_t c[64] = {};
        GetClassNameW(h, c, 63);
        if (h != upper && !covers(h, r)) { ++skipped; continue; }
        std::printf("       %d out of sight, then %ls%s%s\n", skipped, c, topmost(h) ? " (topmost)" : "", h == upper ? "  <- ours" : "");
        skipped = 0;
        ++n;
    }
}

int wmain(int argc, wchar_t** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc < 3) return 64;
    const std::wstring dll_path = argv[1], folder = argv[2], script = argc > 3 ? argv[3] : L"tour";
    const int          ground = argc > 4 ? clampv(_wtoi(argv[4]), 0, 3) : 0, sky = argc > 5 ? clampv(_wtoi(argv[5]), 0, 4) : 0;
    const uintptr_t    lo = reinterpret_cast<uintptr_t>(g_fm), hi = lo + sizeof(g_fm);
    if (reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)) != 0x00400000u || lo > 0x00500000u || hi < 0x015A9000u) { std::printf("FAILED address space: %08X..%08X\n", unsigned(lo), unsigned(hi)); return 65; }
    // Never beside a real match: the DLL uses the game's own names.
    for (const wchar_t* name : { FM3D_SHM_NAME }) if (HANDLE h = OpenFileMappingW(FILE_MAP_READ, FALSE, name)) { CloseHandle(h); std::puts("FAILED a real match is running, nothing was started"); return 66; }
    if (HANDLE h = OpenMutexW(SYNCHRONIZE, FALSE, FM3D_VIEWER_MUTEX_NAME)) { CloseHandle(h); std::puts("FAILED a viewer is running, nothing was started"); return 66; }

    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    timeBeginPeriod(1);
    build_address_space();
    g_backdrop = static_cast<HBITMAP>(LoadImageW(nullptr, (folder + L"\\backdrop.bmp").c_str(), IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE | LR_CREATEDIBSECTION));
    WNDCLASSW wc{};
    wc.lpfnWndProc   = game_proc;
    wc.hInstance     = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"Pixel25dStage";
    RegisterClassW(&wc);
    RECT frame{ 0, 0, 1880, 960 };
    AdjustWindowRectEx(&frame, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, FALSE, WS_EX_NOACTIVATE);
    HWND win = CreateWindowExW(WS_EX_NOACTIVATE, wc.lpszClassName, L"Pixel 2.5D rehearsal", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, 4, 4, frame.right - frame.left, frame.bottom - frame.top, nullptr, nullptr, wc.hInstance, nullptr);
    SetWindowPos(win, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);

    const HMODULE dll = LoadLibraryW(dll_path.c_str());
    const auto    fn  = dll ? reinterpret_cast<StageFn>(GetProcAddress(dll, "fm2006_test_pixel25d_stage")) : nullptr;
    if (!fn) { std::printf("FAILED the DLL does not load or lacks the rehearsal (%lu)\n", GetLastError()); return 67; }
    auto    match = std::make_unique<Match>();
    Theatre th{ 0.0, 0, *match, win, fn };
    match->weather = sky;
    match->py0 = 120;
    if (script == L"events") match->tell_story();
    match->build(kGrounds[ground]);
    if (script == L"events") match->seek(36.0); // so that nothing of it has been heard before the picture is there
    const int rc = fn(0, reinterpret_cast<intptr_t>(win), 0, 0);
    check(rc == 0, "the DLL has put its hooks into the vtables (%d)", rc);
    if (rc) return 68;
    fn(1, 1880 | (960 << 16), 1880 | (960 << 16), 0);
    th.event(0x7368776Eu); // 'shwn': the match screen opens
    th.until(5.0, [&] { return th.counter(0) > 20; });
    const int before = th.counter(0);
    check(before > 20 && th.counter(1) == 0, "HD 2D++ runs: %d pictures, %d reading faults", before, th.counter(1));
    check(!th.overlay() && !OpenFileMappingW(FILE_MAP_READ, FALSE, FM3D_SHM_NAME), "without F10 there is no viewer and no telemetry");

    th.spent = 0; th.renders = 0;
    th.run(1.0);
    const double plain = th.spent / std::max(th.renders, 1);
    const HWND front = GetForegroundWindow();
    th.press(VK_F10);
    const double up = th.until(6.0, [&] { return th.overlay_up(); });
    check(up > 0, "F10: the picture is there after %.0f ms", up * 1000.0);
    if (up < 0) return 69;
    th.run(0.4);

    if (script == L"show") { // only pictures: for looking at grounds and weather
        fn(5, 300, 90, 1); fn(5, 380, 160, 2); fn(5, 340, 200, 3); fn(5, 420, 890, 0x102); fn(5, 260, 930, 0x103); fn(5, 335, 985, 0x101);
        for (int i = 0; i < 6; ++i) {
            th.run(1.3);
            wchar_t name[64];
            swprintf(name, 64, L"\\show%d_%d.bmp", ground, i);
            save_window(th.overlay(), folder + name);
            if (i == 0) save_window(win, folder + L"\\game" + std::to_wstring(ground) + L".bmp");
            if (i < 3) fn(2, VK_F6, 0, 0); // shot map, heat map, passes
            if (i == 3) { fn(2, VK_F7, 0, 0); fn(3, 1, 1, 0); }
            if (i == 4) fn(3, 2, 1, 2);
        }
        th.press(VK_F10);
        return g_failed ? 1 : 0;
    }

    if (script == L"events") { // what the game says has to come out as a gesture on the pitch
        const LONG before_asked = Match::g_asked;
        for (auto [from, seconds] : { std::pair{ 0.0, 5.0 }, { 16.3, 4.6 }, { 23.45, 3.4 }, { 28.95, 5.2 } }) {
            match->seek(from);
            th.run(seconds);
            wchar_t name[64];
            swprintf(name, 64, L"\\events_%02d.bmp", static_cast<int>(from));
            save_window(th.overlay(), folder + name);
        }
        check(Match::g_asked > before_asked, "the DLL reads the game's list of events: asked %ld times", Match::g_asked - before_asked);
        check(th.counter(1) == 0 && th.counter(2) == 0, "no reading faults (%d, %d)", th.counter(1), th.counter(2));
        // Tab belongs to the viewer while its picture is there, and to the game otherwise.
        th.press(VK_TAB);
        th.run(0.3);
        const int kept = g_tabs;
        th.press(VK_F10);
        th.until(1.0, [&] { return !th.overlay_up(); });
        th.press(VK_TAB);
        th.run(0.2);
        check(kept == 0 && g_tabs == 1, "Tab: %d got through with the picture on, %d without it", kept, g_tabs);
        std::printf("%d failed\n", g_failed);
        timeEndPeriod(1);
        return g_failed ? 1 : 0;
    }

    // ---- where it lies ----
    if (script == L"order") { tell_order(th.overlay(), win); th.press(VK_F10); return 0; }
    check(th.off_by() == 0, "it covers the pitch exactly (off by %d px)", th.off_by());
    check(directly_above(th.overlay(), win), "it lies directly above the game, below everything else");
    if (!directly_above(th.overlay(), win)) tell_order(th.overlay(), win);
    check(GetForegroundWindow() == front, "the focus stayed where it was");
    const LONG_PTR ex = GetWindowLongPtrW(th.overlay(), GWL_EXSTYLE);
    check((ex & WS_EX_TRANSPARENT) && (ex & WS_EX_NOACTIVATE) && (ex & WS_EX_LAYERED), "the mouse goes through it");
    save_window(th.overlay(), folder + L"\\overlay.bmp");
    save_window(win, folder + L"\\game.bmp");
    RECT w0;
    GetWindowRect(win, &w0);
    SetWindowPos(win, nullptr, w0.left + 22, w0.top + 15, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    double took = th.until(1.0, [&] { return th.off_by() == 0; });
    check(took >= 0, "it follows the window (%.0f ms)", took * 1000.0);
    SetWindowPos(win, nullptr, w0.left, w0.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    // A scaled interface: the game counts in 1504 x 768, the screen has 1880 x 960.
    fn(1, 1504 | (768 << 16), 1880 | (960 << 16), 0);
    match->place(420, 100, 820, 592);
    took = th.until(1.5, [&] { return th.off_by(1.25) <= 1; });
    check(took >= 0, "with the interface at 125%% it is still exact (off by %d px)", th.off_by(1.25));
    fn(1, 1880 | (960 << 16), 1880 | (960 << 16), 0);
    match->place(534, 120, Match::kW, Match::kH);
    took = th.until(1.5, [&] { return th.off_by() == 0; });
    check(took >= 0, "and back again");

    // ---- what goes on underneath ----
    const int  f0 = th.counter(0), t0 = th.counter(3);
    th.spent = 0; th.renders = 0;
    const LONG n0 = g_native_renders;
    th.run(2.0);
    check(th.counter(0) - f0 > 60 && th.counter(5) == 0, "HD 2D++ keeps running underneath: %d pictures in two seconds", th.counter(0) - f0);
    check(th.counter(3) - t0 > 60, "telemetry: %d frames in two seconds", th.counter(3) - t0);
    {
        const HANDLE m   = OpenFileMappingW(FILE_MAP_READ, FALSE, FM3D_SHM_NAME);
        const auto*  q   = m ? static_cast<const Fm3dSharedMemory*>(MapViewOfFile(m, FILE_MAP_READ, 0, 0, sizeof(Fm3dSharedMemory))) : nullptr;
        const int    sec = q ? static_cast<int>(q->frame.match_clock_sec) : -1;
        check(sec >= 1200 && sec <= 1216, "the clock is the one on the screen (%d:%02d)", sec / 60, sec % 60);
        if (q) UnmapViewOfFile(q);
        if (m) CloseHandle(m);
    }
    const double full = th.spent / std::max(th.renders, 1);
    check(full - plain < 0.0003, "the game's own thread pays %.0f microseconds a frame for it (%.0f before, %.0f now)", (full - plain) * 1.0e6, plain * 1.0e6, full * 1.0e6);
    check(th.counter(1) == 0 && th.counter(2) == 0, "no reading faults (%d, %d)", th.counter(1), th.counter(2));
    check(g_native_renders == n0, "the game's own pitch is not drawn for nothing");
    match->substitute(0, 13);
    th.run(0.3);

    // ---- keys, statistics, the video referee ----
    th.press('C');
    th.run(0.3);
    th.press(VK_F12);
    fn(5, 300, 90, 1); fn(5, 380, 160, 2); fn(5, 420, 890, 0x103);
    const int heat = th.counter(7);
    for (int i = 0; i < 4; ++i) { fn(2, VK_F6, 0, 0); th.run(0.7); }
    fn(3, 1, 1, 0);
    th.run(0.8);
    fn(3, 2, 1, 2);
    th.run(0.8);
    fn(3, 0, 0, 0);
    check(th.counter(6) >= 3 && th.counter(7) > heat, "the statistics go on: %d shots, %d heat samples", th.counter(6), th.counter(7));

    // ---- hiding and coming back ----
    match->pwp[0x20] = 0;
    th.visible = false;
    th.event(0x6869646Eu); // 'hidn': between two highlights
    took = th.until(1.0, [&] { return !th.overlay_up(); });
    check(took >= 0, "the pitch goes, the picture goes (%.0f ms)", took * 1000.0);
    th.run(1.0);
    check(!th.overlay_up(), "and stays away");
    match->pwp[0x20] = 2;
    th.visible = true;
    th.event(0x7368776Eu);
    took = th.until(1.0, [&] { return th.overlay_up(); });
    check(took >= 0 && took < 0.15, "it is back %.0f ms after the pitch", took * 1000.0);
    th.run(0.4);
    th.press(VK_F10);
    took = th.until(1.0, [&] { return !th.overlay_up(); });
    const int stopped = th.counter(3), f1 = th.counter(0);
    th.run(0.8);
    check(took >= 0 && th.counter(3) == stopped, "F10 again: the picture is gone (%.0f ms), telemetry has stopped", took * 1000.0);
    check(th.counter(0) - f1 > 25, "and HD 2D++ is on the screen: %d pictures", th.counter(0) - f1);
    th.press(VK_F10);
    took = th.until(1.0, [&] { return th.overlay_up(); });
    check(took >= 0 && took < 0.2, "F10 once more: back after %.0f ms, the viewer was still there", took * 1000.0);

    // ---- the mod's own windows, and a paused match ----
    fn(6, 1, 0, 0);
    took = th.until(1.0, [&] { return !th.overlay_up(); });
    check(took >= 0, "the instant-result window opens: the picture steps aside (%.0f ms)", took * 1000.0);
    th.visible = false; // paused: the game draws nothing new
    th.run(0.4);
    fn(6, 0, 0, 0);
    took = th.until(1.5, [&] { return th.overlay_up(); });
    check(took >= 0, "it closes in a paused match: the picture returns (%.0f ms)", took * 1000.0);
    th.press(VK_F10);
    th.until(1.0, [&] { return !th.overlay_up(); });
    th.press(VK_F10);
    took = th.until(1.0, [&] { return th.overlay_up(); });
    check(took >= 0, "F10 works in a paused match (%.0f ms)", took * 1000.0);
    th.visible = true;
    th.run(0.3);

    // ---- accidents ----
    PostMessageW(th.overlay(), WM_APP + 1, 0, 0); // the graphics driver restarts
    th.run(1.0);
    took = th.until(3.0, [&] { return th.overlay_up(); });
    check(took >= 0, "it survives a restart of the graphics driver");
    DWORD pid = 0;
    GetWindowThreadProcessId(th.overlay(), &pid);
    PostMessageW(th.overlay(), WM_CLOSE, 0, 0); // the viewer ends, as if it had crashed
    took = th.until(3.0, [&] { return th.counter(4) == 0; });
    check(took >= 0, "the viewer ends: the mode switches itself off (%.0f ms)", took * 1000.0);
    const int f2 = th.counter(0);
    th.run(0.6);
    check(th.counter(0) - f2 > 15, "HD 2D++ is there at once");
    th.press(VK_F10);
    took = th.until(6.0, [&] { return th.overlay_up(); });
    DWORD pid2 = 0;
    GetWindowThreadProcessId(th.overlay(), &pid2);
    check(took >= 0 && pid2 != pid, "F10 starts a new one (%.0f ms)", took * 1000.0);
    th.press('C');
    th.press('C');
    th.press(VK_F12);
    th.run(1.0);
    PostMessageW(th.overlay(), WM_APP + 2, 8 + 1, 0); // the wheel over the pitch, one notch: a message to the viewer alone, nobody's real mouse is touched
    th.run(0.6);

    // ---- the end of the match ----
    th.slot<DtorFn>(kPwp, 0)(match->pwp, nullptr, 0);
    th.visible = false;
    took = th.until(1.0, [&] { return !th.overlay_up(); });
    check(took >= 0, "the match screen closes, the picture goes");
    std::printf("%d failed\n", g_failed);
    timeEndPeriod(1);
    return g_failed ? 1 : 0; // the viewer has to notice by itself that the game is gone: run_tests.py looks
}
