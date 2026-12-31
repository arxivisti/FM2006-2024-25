// =============================================================================
// pixel25d_extra.h - what HD 2D++ knows about a match beyond the telemetry.
//
// The telemetry contract (fm2006_3d_shm.h) has 24 places for people and none for
// medics, substitutes, club names, the ground, VAR or the statistics. HD 2D++ has
// all of that, so the DLL copies its findings into a second, separate section and
// the viewer draws them in pixels. The old contract stays exactly as it is.
//
// Written by the 32-bit DLL, read by the 64-bit viewer: fixed-width types only,
// natural alignment, every size checked below. Positions are in the metres and
// axes of the telemetry contract; text is UTF-16. CC0-1.0.
// =============================================================================
#pragma once

#include <stddef.h>
#include <stdint.h>

static constexpr wchar_t  PX25_NAME[]  = L"Local\\FM2006_Pixel25D_Extra_v1";
static constexpr uint32_t PX25_MAGIC   = 0x35325850u; // 'PX25'
static constexpr uint32_t PX25_VERSION = 2u;           // 2: the events of the game, at the end
static constexpr uint32_t PX25_SIZE_V1 = 13352u;        // what version 1 was made of; the viewer still reads it

static constexpr int PX25_PEOPLE = 44, PX25_PLAYERS = 24, PX25_SHOTS = 96, PX25_NODES = 11, PX25_EDGES = 55;
static constexpr int PX25_TRAILS = 5, PX25_ROWS = 8, PX25_MINUTES = 125, PX25_HEAT_W = 96, PX25_HEAT_H = 64, PX25_EVENTS = 16;

enum Px25Kind : uint8_t { PX25_REFEREE = 0u, PX25_LINESMAN = 1u, PX25_MEDIC = 2u, PX25_SUBSTITUTE = 3u };

struct Px25Person {                   // officials, medics and the bench
    float    x, y, facing;
    uint32_t uid, nation, nation2;    // nationality decides about a newgen's looks
    uint32_t shirt, trim, ink;        // 0xRRGGBBAA, as in the telemetry contract
    uint8_t  kind, side, number;
    uint8_t  waiting;                 // a substitute on the bench, a medic beside the dugout
    uint16_t name[14];
};
struct Px25Name { uint32_t uid; uint16_t name[26]; };

struct Px25Ground {                   // HD 2D++'s own choice for this stadium
    uint32_t stadium_uid, seed;
    int32_t  capacity, attendance;
    uint8_t  known;                   // 1: both numbers come from the game
    uint8_t  tier;                    // 0 below 5,000 seats .. 3 a great arena
    uint8_t  shape;                   // 0 one stand, 1 two sides, 2 L, 3 U, 4 four open, 5 chamfered, 6 bowl, 7 two tiers
    uint8_t  apron;                   // 0 grass, 1 gravel, 2 concrete, 3 dark turf, 4 red track, 5 blue track
    uint8_t  barrier;                 // 0 rail, 1 wall, 2 boards, 3 premium boards
    uint8_t  roof;                    // 0 none .. 3 monumental
    uint8_t  banners;                 // 0 none .. 3 many
    uint8_t  stands;                  // bit 0 far side, 1 near side, 2 left, 3 right
    uint8_t  pylons, archetype, variant, region;
    uint8_t  reputation;              // 0..3
    uint8_t  details;                 // 1 conifers, 2 cypresses, 4 park, 8 brick, 16 sandstone, 32 trusses, 64 moat, 128 silver
    uint8_t  mow;                     // 0 none, 1 vertical, 2 checkered, 3 horizontal, 4 diagonal
    uint8_t  quality;                 // 0 elite .. 3 rough
    uint8_t  wear;                    // 0..2
    uint8_t  fill;                    // tenths of the seats that are taken
    uint8_t  iconic;                  // 1..30 a famous ground, 0 any other
    uint8_t  surface;                 // regional apron, 0 as `apron`, 7 limestone, 8 blue slate
    uint8_t  bench_far, weather, floodlights, reserved;
    int8_t   turf_r, turf_g, turf_b, reserved2;
    uint32_t home_primary, home_secondary, away_primary, away_secondary; // 0x00RRGGBB
};

struct Px25Var {
    uint8_t  phase;                   // 0 nothing, 1 checking, 2 verdict
    uint8_t  reason, verdict, positive, extended, skip_hint;
    uint8_t  lines, offside;          // lines: the two offside lines are known
    uint32_t check_id, elapsed_ms, duration_ms;
    float    defender_x, attacker_x, attacker_y;
    int32_t  margin_cm;
};

struct Px25Shot  { float x, y; uint8_t side, outcome, xg, minute; };       // outcome 1 goal, 2 saved, 3 missed; xg in hundredths
struct Px25Node  { float x, y; uint8_t size, number, reserved[2]; uint16_t name[14]; };
struct Px25Edge  { uint8_t a, b, passes, reserved; };
struct Px25Trail { float x0, y0, x1, y1; uint8_t side, forward, strength, reserved; }; // strength 255 .. 0 while it fades
struct Px25Row   { int16_t place, difference, points; uint8_t zone, own; uint16_t name[16]; }; // zone 1 top, 2 middle, 3 relegation

struct Px25Stats {
    uint8_t  view;                    // 0 none, 1 shots, 2 heat map, 3 passes: whatever F6 has chosen
    uint8_t  heat_mode, net_side, own_side;
    uint8_t  panel, shape, table;     // Alt+F6, F7, F8
    uint8_t  subs, subs_max, breaks, breaks_max, rows;
    float    xg[2], possession[2], pressing[2], territory;
    uint8_t  shots[2], on_target[2];
    int16_t  minute;
    uint16_t shot_count;
    uint8_t  line_valid[2], node_count, edge_count;
    uint32_t heat_version;
    float    line_x[2][3], length_m[2]; // defence, midfield, attack
    int8_t   momentum[PX25_MINUTES];    // -100 the away side .. 100 the home side
    uint8_t  momentum_count, subs_away, breaks_away;
    uint16_t heat_who[24];
    Px25Shot  shot[PX25_SHOTS];
    Px25Node  node[PX25_NODES];
    Px25Edge  edge[PX25_EDGES];
    Px25Trail trail[PX25_TRAILS];
    Px25Row   row[PX25_ROWS];
    uint8_t   heat[PX25_HEAT_H * PX25_HEAT_W]; // attack always to the right, as HD 2D++ keeps it
};

// What a side wears today, goalkeepers apart: the colours as FM uses them in its 33
// patterns (0xRRGGBBAA) and the number of the pattern, 0xFF when it is not known.
struct Px25Kit { uint32_t first, second, third; uint8_t pattern, choice, reserved[2]; }; // choice 0 home, 1 away, 2 third

// What FM 2006 itself says has happened. Its playback works off a list of events, numbered as in
// data/match events/events.cfg, and the DLL passes on those that can be seen on a pitch:
//   52 kick-off  53 corner  54 throw-in  55 goal kick  56 offside  57 free kick  58 penalty
//   59, 60 the throw  61 the free kick is taken  62 the goal kick  63 the penalty  64, 496, 497 the corner  141 any of them, untold
//   136-139 post and bar  163-167, 404-406, 463-466, 482, 488-491, 512-514, 595, 597, 598 what the keeper does
//   168-180 fouls  181-185 cards  192, 429 a goal that does not count  547 the whistle
// Those of the next two seconds are here already, so that a run-up can begin in time.
struct Px25Event {
    int32_t  at_ms;                    // when, against stamp_us; more than 0: still to come
    int32_t  index;                    // its place in the list: nobody needs to hear it twice
    uint16_t id;
    uint8_t  side, slot;               // 0 home, 1 away, 0xFF nobody; the man's number on the team sheet, 1..18, or 0
};

struct Px25Box { int16_t x, y, w, h; }; // real pixels inside the pitch; w 0 when it is not there

struct Px25Extra {
    uint32_t magic, version, size;
    volatile uint32_t seq;            // odd while the DLL is writing
    uint64_t stamp_us;                // when the people were seen, QueryPerformanceCounter
    uint32_t game_pid;
    uint8_t  russian, has_ground, has_stats;
    uint8_t  panel_key;               // how often Tab has been pressed: 1..255 and 1 again; 0 when this DLL does not pass it on
    uint32_t people_count, names_count;
    uint16_t home_name[24], away_name[24];
    Px25Box  skip_button, save_button; // where HD 2D++ takes a click: "Skip to FT", "Save Picture"
    uint16_t toast[48];                // a short message of the mod, while it is shown
    Px25Kit    kits[2];
    Px25Ground ground;
    Px25Var    var;
    Px25Person people[PX25_PEOPLE];
    Px25Name   names[PX25_PLAYERS];
    Px25Stats  stats;
    // From version 2 on:
    uint8_t    events_known, reserved3[3]; // 1: the list of the game is being read
    uint32_t   event_count;
    Px25Event  event[PX25_EVENTS];         // the oldest first
};

static_assert(sizeof(Px25Person) == 68 && sizeof(Px25Name) == 56 && sizeof(Px25Kit) == 16, "Px25 people");
static_assert(sizeof(Px25Ground) == 60 && sizeof(Px25Var) == 36, "Px25 ground, VAR");
static_assert(sizeof(Px25Shot) == 12 && sizeof(Px25Node) == 40 && sizeof(Px25Edge) == 4 && sizeof(Px25Trail) == 20 && sizeof(Px25Row) == 40, "Px25 statistics");
static_assert(offsetof(Px25Stats, momentum) == 88 && offsetof(Px25Stats, heat_who) == 216 && offsetof(Px25Stats, shot) == 264, "Px25Stats layout");
static_assert(offsetof(Px25Stats, heat) == 2496 && sizeof(Px25Stats) == 8640, "Px25Stats size");
static_assert(offsetof(Px25Extra, stamp_us) == 16 && offsetof(Px25Extra, home_name) == 40 && offsetof(Px25Extra, kits) == 248 && offsetof(Px25Extra, ground) == 280, "Px25Extra header");
static_assert(offsetof(Px25Extra, people) == 376 && offsetof(Px25Extra, names) == 3368 && offsetof(Px25Extra, stats) == 4712, "Px25Extra layout");
static_assert(sizeof(Px25Event) == 12 && offsetof(Px25Extra, events_known) == PX25_SIZE_V1 && sizeof(Px25Extra) == 13552, "Px25Extra size");

// One writer, any number of readers. Bytes 0..15 are never copied: the lock lives there.
static constexpr uint32_t PX25_BODY = 16u;

static inline void px25_write(Px25Extra* shm, const Px25Extra& next) {
    uint32_t s = __atomic_load_n(&shm->seq, __ATOMIC_RELAXED);
    if (s & 1u) ++s;
    __atomic_store_n(&shm->seq, s + 1u, __ATOMIC_RELEASE);
    __atomic_thread_fence(__ATOMIC_ACQ_REL);
    __builtin_memcpy(reinterpret_cast<uint8_t*>(shm) + PX25_BODY, reinterpret_cast<const uint8_t*>(&next) + PX25_BODY, sizeof(Px25Extra) - PX25_BODY);
    __atomic_thread_fence(__ATOMIC_ACQ_REL);
    __atomic_store_n(&shm->seq, s + 2u, __ATOMIC_RELEASE);
}

// How many bytes there are to read, 0 when this is not ours. An older DLL has no events.
static inline uint32_t px25_known_size(const Px25Extra* shm) {
    if (shm->magic != PX25_MAGIC) return 0u;
    if (shm->version == PX25_VERSION && shm->size == sizeof(Px25Extra)) return static_cast<uint32_t>(sizeof(Px25Extra));
    return shm->version == 1u && shm->size == PX25_SIZE_V1 ? PX25_SIZE_V1 : 0u;
}
static inline bool px25_read(const Px25Extra* shm, Px25Extra* out, uint32_t* seq) {
    const uint32_t bytes = px25_known_size(shm);
    if (!bytes) return false;
    for (int i = 0; i < 6; ++i) {
        const uint32_t a = __atomic_load_n(&shm->seq, __ATOMIC_ACQUIRE);
        if ((a & 1u) || a == 0u) continue;
        __builtin_memcpy(reinterpret_cast<uint8_t*>(out) + PX25_BODY, reinterpret_cast<const uint8_t*>(shm) + PX25_BODY, bytes - PX25_BODY);
        if (bytes < sizeof(Px25Extra)) __builtin_memset(reinterpret_cast<uint8_t*>(out) + bytes, 0, sizeof(Px25Extra) - bytes);
        __atomic_thread_fence(__ATOMIC_ACQ_REL);
        if (__atomic_load_n(&shm->seq, __ATOMIC_ACQUIRE) == a) { *seq = a; return true; }
    }
    return false;
}
