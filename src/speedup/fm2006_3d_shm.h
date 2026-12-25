// =============================================================================
// fm2006_3d_shm.h — Cross-Bitness (32-bit x86 <-> 64-bit x86-64) Shared Memory
//                   Contract for FM 2006 3D Match Viewer (v1)
// =============================================================================
// Single source of truth included by BOTH:
//   - 32-bit x86 fm2006_speedup.dll (telemetry producer)
//   - 64-bit x86-64 fm2006_3d_viewer.exe (DirectX 11 PBR consumer)
//
// Strict ABI guarantees:
//   * #pragma pack(push, 8)
//   * Strictly fixed-width integer/float types ONLY (no HWND, size_t, bool, ptrs)
//   * Compile-time static_assert on EVERY struct size and member offset
//   * Lock-free seqlock protocol: odd `seq` = writer in progress, even = consistent
//
// Canonical 3D Pitch Coordinates (meters, centered at kickoff spot):
//   * x : along pitch length  [-pitch_length_m/2, +pitch_length_m/2] (left -> right goal)
//   * y : across pitch width  [-pitch_width_m/2,  +pitch_width_m/2]  (far -> near touchline)
//   * z : height above grass  >= 0.0 m (crossbar = 2.44 m)
//   * facing_rad : angle in XY plane (0 = +X towards right goal, +PI/2 = +Y)
//
// Color format:
//   * All kit_*_rgba fields are packed 0xRRGGBBAA (R=bits 24..31, G=16..23, B=8..15, A=0..7)
// =============================================================================
#pragma once

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#if defined(_MSC_VER)
#include <intrin.h>
#endif

static constexpr wchar_t  FM3D_SHM_NAME[]          = L"Local\\FM2006_Match3D_Telemetry_v1";
static constexpr wchar_t  FM3D_VIEWER_MUTEX_NAME[] = L"Local\\FM2006_Match3D_Viewer_SingleInstance_v1";
static constexpr uint32_t FM3D_SHM_MAGIC           = 0x33444D46u; // 'FM3D'
static constexpr uint32_t FM3D_SHM_VERSION         = 2u;
static constexpr uint32_t FM3D_MAX_PLAYERS         = 24u;

enum Fm3dMatchPhase : uint8_t {
    FM3D_PHASE_INACTIVE  = 0u,
    FM3D_PHASE_LIVE      = 1u,
    FM3D_PHASE_GOAL      = 2u,
    FM3D_PHASE_SET_PIECE = 3u,
    FM3D_PHASE_REPLAY    = 4u,
    FM3D_PHASE_PAUSED    = 5u,
};

enum Fm3dEventFlags : uint32_t {
    FM3D_EV_NONE      = 0u,
    FM3D_EV_GOAL_HOME = 1u << 0,
    FM3D_EV_GOAL_AWAY = 1u << 1,
    FM3D_EV_WHISTLE   = 1u << 2,
    FM3D_EV_KICK      = 1u << 3,
    FM3D_EV_CHANCE    = 1u << 4,
};

enum Fm3dStadiumFlags : uint32_t {
    FM3D_STAD_NONE        = 0u,
    FM3D_STAD_ROOF        = 1u << 0,
    FM3D_STAD_CANOPY      = 1u << 1,
    FM3D_STAD_TRACK       = 1u << 2,
    FM3D_STAD_FLOODLIGHTS = 1u << 3,
    FM3D_STAD_ALL_SEATER  = 1u << 4,
    FM3D_STAD_HIDE_GOALS  = 1u << 5,
};

enum Fm3dWeatherType : uint8_t {
    FM3D_WX_DRY        = 0u,
    FM3D_WX_DRIZZLE    = 1u,
    FM3D_WX_RAIN       = 2u,
    FM3D_WX_HEAVY_RAIN = 3u,
    FM3D_WX_HAIL       = 4u,
    FM3D_WX_SLEET      = 5u,
    FM3D_WX_SNOW       = 6u,
    FM3D_WX_GUSTY      = 7u,
    FM3D_WX_FOG        = 8u,
};

enum Fm3dPitchCondition : uint8_t {
    FM3D_PITCH_PERFECT     = 0u,
    FM3D_PITCH_GOOD        = 1u,
    FM3D_PITCH_WORN        = 2u,
    FM3D_PITCH_MUDDY       = 3u,
    FM3D_PITCH_WATERLOGGED = 4u,
    FM3D_PITCH_FROZEN      = 5u,
    FM3D_PITCH_SNOWY       = 6u,
};

enum Fm3dTeamSide : uint8_t {
    FM3D_SIDE_HOME     = 0u,
    FM3D_SIDE_AWAY     = 1u,
    FM3D_SIDE_REFEREE  = 2u,
    FM3D_SIDE_LINESMAN = 3u,
};

enum Fm3dRoleFlags : uint8_t {
    FM3D_ROLE_NONE     = 0u,
    FM3D_ROLE_ACTIVE   = 1u << 0,
    FM3D_ROLE_GK       = 1u << 1,
    FM3D_ROLE_HAS_BALL = 1u << 2,
    FM3D_ROLE_YELLOW   = 1u << 3,
    FM3D_ROLE_RED      = 1u << 4,
};

enum Fm3dAnimHint : uint8_t {
    FM3D_ANIM_IDLE      = 0u,
    FM3D_ANIM_WALK      = 1u,
    FM3D_ANIM_JOG       = 2u,
    FM3D_ANIM_SPRINT    = 3u,
    FM3D_ANIM_KICK      = 4u,
    FM3D_ANIM_TACKLE    = 5u,
    FM3D_ANIM_GK_DIVE   = 6u,
    FM3D_ANIM_CELEBRATE = 7u,
    FM3D_ANIM_HEADER    = 8u,
    FM3D_ANIM_CONTROL   = 9u,
    FM3D_ANIM_PASS      = 10u,
    FM3D_ANIM_THROW_IN  = 11u,
    FM3D_ANIM_JOCKEY    = 12u,
    FM3D_ANIM_PROTEST   = 13u,
};

enum Fm3dContextFlags : uint8_t {
    FM3D_CTX_NONE        = 0u,
    FM3D_CTX_WX_VALID    = 1u << 0,
    FM3D_CTX_CROWD_VALID = 1u << 1,
    FM3D_CTX_TIME_VALID  = 1u << 2,
    FM3D_CTX_SCORE_VALID = 1u << 3,
};

enum Fm3dViewerStatus : uint32_t {
    FM3D_VSTAT_INIT      = 0u,
    FM3D_VSTAT_HIDDEN    = 1u,
    FM3D_VSTAT_RENDERING = 2u,
    FM3D_VSTAT_ERROR     = 3u,
};

// Color helpers: packed 0xRRGGBBAA
static inline uint32_t fm3d_pack_rgba(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255u) {
    return (static_cast<uint32_t>(r) << 24) |
           (static_cast<uint32_t>(g) << 16) |
           (static_cast<uint32_t>(b) << 8)  |
           static_cast<uint32_t>(a);
}

static inline uint32_t fm3d_argb_to_rgba(uint32_t argb) {
    uint8_t r = static_cast<uint8_t>((argb >> 16) & 0xFFu);
    uint8_t g = static_cast<uint8_t>((argb >> 8)  & 0xFFu);
    uint8_t b = static_cast<uint8_t>(argb & 0xFFu);
    return fm3d_pack_rgba(r, g, b, 255u);
}

static inline void fm3d_unpack_rgba_f(uint32_t rgba, float out[4]) {
    out[0] = static_cast<float>((rgba >> 24) & 0xFFu) * (1.0f / 255.0f);
    out[1] = static_cast<float>((rgba >> 16) & 0xFFu) * (1.0f / 255.0f);
    out[2] = static_cast<float>((rgba >> 8)  & 0xFFu) * (1.0f / 255.0f);
    out[3] = static_cast<float>(rgba & 0xFFu)         * (1.0f / 255.0f);
}

#pragma pack(push, 8)

struct Fm3dViewport {
    int32_t  left;            // +0x00 Screen-space pitch rect left (px)
    int32_t  top;             // +0x04 Screen-space pitch rect top (px)
    int32_t  right;           // +0x08 Screen-space pitch rect right (px)
    int32_t  bottom;          // +0x0C Screen-space pitch rect bottom (px)
    uint64_t game_hwnd;       // +0x10 Zero-extended FM 2006 HWND
    uint8_t  window_active;   // +0x18 1 if FM 2006 is visible, non-iconic & foreground
    uint8_t  viewer_enabled;  // +0x19 1 if F10 3D mode is ON
    uint8_t  is_vertical;     // +0x1A 1 if FM 2006 vertical pitch layout
    uint8_t  reserved0;       // +0x1B
    uint32_t game_pid;        // +0x1C FM 2006 process ID
};

struct Fm3dBall {
    float    x;               // +0x00 meters [-L/2, +L/2]
    float    y;               // +0x04 meters [-W/2, +W/2]
    float    z;               // +0x08 height above grass (m, >= 0)
    float    vx;              // +0x0C m/s
    float    vy;              // +0x10 m/s
    float    vz;              // +0x14 m/s
    float    spin_x;          // +0x18 rad/s
    float    spin_y;          // +0x1C rad/s
    float    spin_z;          // +0x20 rad/s
    int32_t  owner_slot;      // +0x24 -1 if free, else 0..23
    uint32_t flags;           // +0x28 FM ball flags (&8 = above crossbar)
    uint8_t  valid;           // +0x2C 1 if valid ball telemetry
    uint8_t  pad[3];          // +0x2D
};

struct Fm3dPlayer {
    float    x;                  // +0x00 meters [-L/2, +L/2]
    float    y;                  // +0x04 meters [-W/2, +W/2]
    float    z;                  // +0x08 stance / jump height (m)
    float    vx;                 // +0x0C m/s
    float    vy;                 // +0x10 m/s
    float    facing_rad;         // +0x14 radians in XY plane (0 = +X)
    uint32_t uid;                // +0x18 real DB PERSON UID (fallback FNV-1a for virtual players)
    uint32_t kit_primary_rgba;   // +0x1C 0xRRGGBBAA jersey primary
    uint32_t kit_secondary_rgba; // +0x20 0xRRGGBBAA jersey trim/sleeves
    uint32_t kit_shorts_rgba;    // +0x24 0xRRGGBBAA shorts
    uint32_t kit_socks_rgba;     // +0x28 0xRRGGBBAA socks
    uint32_t kit_number_rgba;    // +0x2C 0xRRGGBBAA crisp shirt/shorts number color
    uint8_t  team_side;          // +0x30 Fm3dTeamSide (home/away/referee/linesman)
    uint8_t  shirt_number;       // +0x31 0..99
    uint8_t  role_flags;         // +0x32 Fm3dRoleFlags (active/GK/has_ball/cards)
    uint8_t  anim_hint;          // +0x33 Fm3dAnimHint
    uint32_t nation_id;          // +0x34 real FM 2006 primary nation UID (supports >65535 e.g. MNE/KOS/GIB)
    uint32_t second_nation_id;   // +0x38 real FM 2006 second nation UID (0 if none)
    uint8_t  height_cm;          // +0x3C real player height in cm (155..215, default 180)
    uint8_t  weight_kg;          // +0x3D real player weight in kg (50..120, default 76)
    char     short_name[10];     // +0x3E NUL-terminated ASCII surname hint
};

struct Fm3dMatchFrame {
    // Base match context (32 B, +0x00..+0x1F)
    uint64_t timestamp_us;       // +0x00 QPC timestamp in microseconds
    uint32_t tick_id;            // +0x08 Monotonic match tick counter
    uint32_t match_clock_sec;    // +0x0C Match clock in seconds (0..7800)
    uint32_t event_flags;        // +0x10 Fm3dEventFlags bitmask
    float    pitch_length_m;     // +0x14 Pitch length in meters (default 105.0)
    float    pitch_width_m;      // +0x18 Pitch width in meters (default 68.0)
    uint8_t  match_phase;        // +0x1C Fm3dMatchPhase
    uint8_t  score_home;         // +0x1D Home goals
    uint8_t  score_away;         // +0x1E Away goals
    uint8_t  player_count;       // +0x1F Active slots in players[] (0..24)

    // Real stadium & attendance (16 B, +0x20..+0x2F)
    uint32_t stadium_capacity;   // +0x20 Total stadium capacity
    uint32_t attendance;         // +0x24 Total live attendance
    uint32_t away_attendance;    // +0x28 Away fan allocation/count
    uint32_t stadium_flags;      // +0x2C Fm3dStadiumFlags

    // Real weather, turf & time of day (16 B, +0x30..+0x3F)
    float    wind_dir_rad;       // +0x30 Wind direction in pitch XY radians
    int16_t  temperature_c;      // +0x34 Ambient temperature in Celsius
    uint8_t  weather_type;       // +0x36 Fm3dWeatherType
    uint8_t  wind_strength;      // +0x37 0 (calm) .. 3 (gale)
    uint8_t  pitch_condition;    // +0x38 Fm3dPitchCondition
    uint8_t  kickoff_hour;       // +0x39 0..23 local kickoff hour
    uint8_t  month;              // +0x3A 1..12 calendar month
    uint8_t  context_flags;      // +0x3B Fm3dContextFlags
    uint32_t stadium_id;         // +0x3C real FM 2006 STADIUM UID for deterministic architecture

    // Sub-blocks
    Fm3dViewport viewport;                  // +0x40 (32 B)
    Fm3dBall     ball;                      // +0x60 (48 B)
    Fm3dPlayer   players[FM3D_MAX_PLAYERS]; // +0x90 (1728 B)
};

struct Fm3dSharedMemory {
    // Control & synchronization header (64 B, +0x00..+0x3F)
    uint32_t          magic;                // +0x00 FM3D_SHM_MAGIC
    uint32_t          version;              // +0x04 FM3D_SHM_VERSION
    uint32_t          struct_size;          // +0x08 sizeof(Fm3dSharedMemory)
    volatile uint32_t seq;                  // +0x0C Lock-free seqlock (odd=writing, even=ready)
    volatile uint32_t viewer_enabled;       // +0x10 1=F10 ON, 0=OFF (hide viewer)
    volatile uint32_t shutdown_requested;   // +0x14 1=FM 2006 exiting -> viewer exits cleanly
    uint32_t          game_pid;             // +0x18 FM 2006 PID
    volatile uint32_t viewer_pid;           // +0x1C 3D Viewer PID
    volatile uint64_t game_heartbeat_us;    // +0x20 Last DLL touch timestamp (us)
    volatile uint64_t viewer_heartbeat_us;  // +0x28 Last Viewer heartbeat timestamp (us)
    volatile uint32_t viewer_fps_x10;       // +0x30 Viewer FPS * 10
    volatile uint32_t viewer_status;        // +0x34 Fm3dViewerStatus
    volatile uint32_t game_window_active;   // +0x38 Atomic window-active flag (1=visible & foreground)
    volatile uint32_t viewer_cmd_packed;    // +0x3C Low16=cam_cycle_seq (C/F11), High16=light_cycle_seq (F12)

    // Latest consistent telemetry frame (+0x40..+0x6CF)
    Fm3dMatchFrame    frame;                // +0x40 (1680 B)
};

#pragma pack(pop)

// =============================================================================
// Strict Cross-Bitness ABI Verification (identical on x86 and x86-64!)
// =============================================================================
static_assert(sizeof(Fm3dViewport)     == 32u,   "Fm3dViewport size mismatch");
static_assert(sizeof(Fm3dBall)         == 48u,   "Fm3dBall size mismatch");
static_assert(sizeof(Fm3dPlayer)       == 72u,   "Fm3dPlayer size mismatch");
static_assert(sizeof(Fm3dMatchFrame)   == 1872u, "Fm3dMatchFrame size mismatch");
static_assert(sizeof(Fm3dSharedMemory) == 1936u, "Fm3dSharedMemory size mismatch");

static_assert(offsetof(Fm3dViewport, game_hwnd)       == 16u, "Fm3dViewport::game_hwnd offset");
static_assert(offsetof(Fm3dViewport, viewer_enabled)  == 25u, "Fm3dViewport::viewer_enabled offset");
static_assert(offsetof(Fm3dViewport, game_pid)        == 28u, "Fm3dViewport::game_pid offset");

static_assert(offsetof(Fm3dBall, vx)                  == 12u, "Fm3dBall::vx offset");
static_assert(offsetof(Fm3dBall, spin_x)              == 24u, "Fm3dBall::spin_x offset");
static_assert(offsetof(Fm3dBall, owner_slot)          == 36u, "Fm3dBall::owner_slot offset");
static_assert(offsetof(Fm3dBall, valid)               == 44u, "Fm3dBall::valid offset");

static_assert(offsetof(Fm3dPlayer, facing_rad)        == 20u, "Fm3dPlayer::facing_rad offset");
static_assert(offsetof(Fm3dPlayer, uid)               == 24u, "Fm3dPlayer::uid offset");
static_assert(offsetof(Fm3dPlayer, kit_primary_rgba)  == 28u, "Fm3dPlayer::kit_primary_rgba offset");
static_assert(offsetof(Fm3dPlayer, kit_shorts_rgba)   == 36u, "Fm3dPlayer::kit_shorts_rgba offset");
static_assert(offsetof(Fm3dPlayer, team_side)         == 48u, "Fm3dPlayer::team_side offset");
static_assert(offsetof(Fm3dPlayer, anim_hint)         == 51u, "Fm3dPlayer::anim_hint offset");
static_assert(offsetof(Fm3dPlayer, nation_id)         == 52u, "Fm3dPlayer::nation_id offset");
static_assert(offsetof(Fm3dPlayer, second_nation_id)  == 56u, "Fm3dPlayer::second_nation_id offset");
static_assert(offsetof(Fm3dPlayer, height_cm)         == 60u, "Fm3dPlayer::height_cm offset");
static_assert(offsetof(Fm3dPlayer, weight_kg)         == 61u, "Fm3dPlayer::weight_kg offset");
static_assert(offsetof(Fm3dPlayer, short_name)        == 62u, "Fm3dPlayer::short_name offset");

static_assert(offsetof(Fm3dMatchFrame, stadium_capacity) == 32u,  "Fm3dMatchFrame::stadium_capacity offset");
static_assert(offsetof(Fm3dMatchFrame, wind_dir_rad)     == 48u,  "Fm3dMatchFrame::wind_dir_rad offset");
static_assert(offsetof(Fm3dMatchFrame, weather_type)     == 54u,  "Fm3dMatchFrame::weather_type offset");
static_assert(offsetof(Fm3dMatchFrame, kickoff_hour)     == 57u,  "Fm3dMatchFrame::kickoff_hour offset");
static_assert(offsetof(Fm3dMatchFrame, stadium_id)       == 60u,  "Fm3dMatchFrame::stadium_id offset");
static_assert(offsetof(Fm3dMatchFrame, viewport)         == 64u,  "Fm3dMatchFrame::viewport offset");
static_assert(offsetof(Fm3dMatchFrame, ball)             == 96u,  "Fm3dMatchFrame::ball offset");
static_assert(offsetof(Fm3dMatchFrame, players)          == 144u, "Fm3dMatchFrame::players offset");

static_assert(offsetof(Fm3dSharedMemory, seq)               == 12u, "Fm3dSharedMemory::seq offset");
static_assert(offsetof(Fm3dSharedMemory, viewer_enabled)    == 16u, "Fm3dSharedMemory::viewer_enabled offset");
static_assert(offsetof(Fm3dSharedMemory, shutdown_requested)== 20u, "Fm3dSharedMemory::shutdown_requested offset");
static_assert(offsetof(Fm3dSharedMemory, game_heartbeat_us) == 32u, "Fm3dSharedMemory::game_heartbeat_us offset");
static_assert(offsetof(Fm3dSharedMemory, game_window_active)== 56u, "Fm3dSharedMemory::game_window_active offset");
static_assert(offsetof(Fm3dSharedMemory, viewer_cmd_packed) == 60u, "Fm3dSharedMemory::viewer_cmd_packed offset");
static_assert(offsetof(Fm3dSharedMemory, frame)             == 64u, "Fm3dSharedMemory::frame offset");

// =============================================================================
// Portable Lock-Free Seqlock Helpers (Clang/GCC/MSVC x86 & x86-64)
// =============================================================================
static inline uint32_t fm3d_atomic_load_u32(const volatile uint32_t* p) {
#if defined(__clang__) || defined(__GNUC__)
    return __atomic_load_n(p, __ATOMIC_ACQUIRE);
#else
    uint32_t v = *p;
    _ReadWriteBarrier();
    return v;
#endif
}

static inline void fm3d_atomic_store_u32(volatile uint32_t* p, uint32_t v) {
#if defined(__clang__) || defined(__GNUC__)
    __atomic_store_n(p, v, __ATOMIC_RELEASE);
#else
    _ReadWriteBarrier();
    *p = v;
#endif
}

static inline void fm3d_mem_fence() {
#if defined(__clang__) || defined(__GNUC__)
    __atomic_thread_fence(__ATOMIC_ACQ_REL);
#else
    _ReadWriteBarrier();
#endif
}

static inline void fm3d_shm_init_header(Fm3dSharedMemory* shm, uint32_t game_pid) {
    memset(shm, 0, sizeof(*shm));
    shm->magic       = FM3D_SHM_MAGIC;
    shm->version     = FM3D_SHM_VERSION;
    shm->struct_size = static_cast<uint32_t>(sizeof(Fm3dSharedMemory));
    shm->game_pid    = game_pid;
    fm3d_atomic_store_u32(&shm->seq, 0u);
}

// Single-writer lock-free seqlock publish (zero locks, zero heap allocations)
static inline void fm3d_shm_write_frame(Fm3dSharedMemory* shm, const Fm3dMatchFrame& src) {
    if (!shm) return;
    uint32_t s = fm3d_atomic_load_u32(&shm->seq);
    if (s & 1u) ++s; // recover to even if ever interrupted
    fm3d_atomic_store_u32(&shm->seq, s + 1u); // odd = write in progress
    fm3d_mem_fence();
    memcpy(&shm->frame, &src, sizeof(Fm3dMatchFrame));
    fm3d_mem_fence();
    fm3d_atomic_store_u32(&shm->seq, s + 2u); // even = consistent snapshot
}

// Lock-free seqlock reader (retries up to max_tries; returns true on consistent snapshot)
static inline bool fm3d_shm_read_frame(const Fm3dSharedMemory* shm, Fm3dMatchFrame* dst,
                                       uint32_t* out_seq = nullptr, int max_tries = 6) {
    if (!shm || !dst) return false;
    if (shm->magic != FM3D_SHM_MAGIC || shm->version != FM3D_SHM_VERSION ||
        shm->struct_size != static_cast<uint32_t>(sizeof(Fm3dSharedMemory))) {
        return false;
    }
    for (int attempt = 0; attempt < max_tries; ++attempt) {
        uint32_t s1 = fm3d_atomic_load_u32(&shm->seq);
        if (s1 & 1u) continue; // writer active
        fm3d_mem_fence();
        memcpy(dst, &shm->frame, sizeof(Fm3dMatchFrame));
        fm3d_mem_fence();
        uint32_t s2 = fm3d_atomic_load_u32(&shm->seq);
        if (s1 == s2) {
            if (out_seq) *out_seq = s1;
            return true;
        }
    }
    return false;
}
