// =============================================================================
// Module 49: Deterministic split-phase worker pool for background matches
// =============================================================================
// [Speedup] mt_match_sim=0      master switch; 0 = nothing in this file is installed
//           mt_match_threads=0  0 = auto, 1 = reference mode (main thread only), 2..16 = worker threads
// FM2006_NO_MT_MATCH_SIM=1 (environment) forces it off.
//
// The game already simulates background matches on (CPUs - 1) PLAY_FIXTURE_THREADs, but it stores results
// in the order in which threads finish and seeds matches from GetTickCount(). This module replaces that
// scheduler (FIXTURES_TO_PLAY::process, 0x00769C30) with three strictly separated phases:
//
//   Prepare  main thread   A batch of matches in fixture order: seed first, then the engine's own setup
//                          (0x00768A40, it also writes the .pkm). A fixture that shares a club, a parent
//                          club or a player with the batch closes the batch and is played after it.
//   Compute  workers       MATCH::play (0x00901310) and nothing else. Everything it writes belongs to its
//                          own GAME_MATCH, random generator included.
//   Commit   main thread   Once ALL workers have left the batch: 0x007694F0 + 0x00767390 in fixture order.
//
// The batch limits do not depend on the number of threads. So the main thread makes the same engine calls in the
// same order with 1, 4 or 8 threads, and the global random generator ends up in the same state.
//
// The player's own match never gets here: 0x007688C0 skips it. Fixtures with a missing team or club are
// played alone on the main thread.
#pragma once

#include <windows.h>
#include <stdint.h>
#include <string.h>

// -----------------------------------------------------------------------------
// 1. Configuration
// -----------------------------------------------------------------------------
static constexpr int MTM_CAP         = 64;   // matches per batch (~1.1 MB each) ...
static constexpr int MTM_CAP_FULL    = 32;   // ... of them full, not quick, matches (~5 MB each once played)
static constexpr int MTM_CAP_TIGHT   = 8;    // full matches per batch when less than 600 MB of address space is left
static constexpr int MTM_MAX_THREADS = 16;
static constexpr int MTM_SEED_LIMIT  = 100000; // [0x0130DA38]: RANDOM::seed stores seed % limit, so replays need seed < limit

struct MtmConfig {
    bool enabled; // [Speedup] mt_match_sim=0
    int  threads; // [Speedup] mt_match_threads=0
};
static MtmConfig g_mtm_cfg = { false, 0 };

static int mtm_clamp_threads(int v) { return v < 0 ? 0 : (v > MTM_MAX_THREADS ? MTM_MAX_THREADS : v); }

static void mtm_load_ini_config() {
    g_mtm_cfg = { false, 0 };
    char ini[MAX_PATH] = {};
    HMODULE self = nullptr;
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCSTR>(&mtm_load_ini_config), &self) || !self) return;
    const DWORD n = GetModuleFileNameA(self, ini, MAX_PATH);
    char* slash = (n > 0 && n < MAX_PATH - 24) ? strrchr(ini, '\\') : nullptr;
    if (!slash) return;
    strcpy(slash + 1, "fm2006_speedup.ini");
    g_mtm_cfg.enabled = GetPrivateProfileIntA("Speedup", "mt_match_sim", 0, ini) != 0;
    g_mtm_cfg.threads = mtm_clamp_threads(static_cast<int>(GetPrivateProfileIntA("Speedup", "mt_match_threads", 0, ini)));
    char env[8] = {};
    if (GetEnvironmentVariableA("FM2006_NO_MT_MATCH_SIM", env, sizeof(env)) > 0 && env[0] == '1') g_mtm_cfg.enabled = false;
}

// -----------------------------------------------------------------------------
// 2. Engine interface (a table, so that the test harness can replace the parts that need a loaded career)
// -----------------------------------------------------------------------------
static constexpr uintptr_t VA_MTM_QUEUE         = 0x0132AC50u; // FIXTURES_TO_PLAY singleton
static constexpr uintptr_t VA_MTM_GAME          = 0x0131F708u; // GAME: +0x90 = "processing" flag
static constexpr uintptr_t VA_MTM_THREADING_ON  = 0x0131F7ECu; // the game's own enable_threading preference
static constexpr uintptr_t VA_MTM_GLOBAL_RANDOM = 0x014EC000u;
static constexpr uintptr_t VA_MTM_PROCESS       = 0x00769C30u; // int  __thiscall(queue)            -> ms until the next call
static constexpr uintptr_t VA_MTM_CLEAR         = 0x00767240u; // void __thiscall(queue, stop_threads)
static constexpr uintptr_t VA_MTM_GET_NEXT      = 0x007688C0u; // item __thiscall(queue, force)
static constexpr uintptr_t VA_MTM_ADVANCE       = 0x00767390u; // void __thiscall(queue)
static constexpr uintptr_t VA_MTM_COMMIT        = 0x007694F0u; // void __thiscall(item, x)
static constexpr uintptr_t VA_MTM_IS_QUICK      = 0x00767500u; // bool __cdecl(fixture)
static constexpr uintptr_t VA_MTM_CREATE        = 0x00768A40u; // GAME_MATCH* __cdecl(fixture, quick, seed*, 0, 1, 0)
static constexpr uintptr_t VA_MTM_PLAY          = 0x00901310u; // int  __thiscall(match, 5, -1, -1, -1, stop_clock)
static constexpr uintptr_t VA_MTM_PRESET        = 0x0079F330u; // bool __thiscall(tactics, id, version)
static constexpr uintptr_t VA_MTM_PRESET_CACHE  = 0x01330610u; // ARRAY<TEAM_TACTICS*>: +4 data, +8 count (int16)
static constexpr uintptr_t VA_MTM_FIXTURE_TEAM  = 0x00AD6240u; // TEAM* __thiscall(fixture, side)
static constexpr uintptr_t VA_MTM_RAND          = 0x00C4E1F0u; // uint __thiscall(random, n)
static constexpr uintptr_t VA_MTM_BEGINTHREADEX = 0x00D811DEu; // the game's own CRT: gives each worker its CRT thread data

struct MtmFixtureId {
    const void* team[2];
    const void* club[2];
    int32_t     family[2]; // club uid, or the parent's uid for a B team; 0 = national side
    uint64_t    key;       // same in every session: club uids, team kinds, date, kick-off slot
};

struct MtmEngine {
    uint8_t* (*get_next)(uint8_t* queue, bool force);                     // next fixture of the slot, or nullptr
    bool     (*identify)(const void* fixture, MtmFixtureId* out);         // false = not an ordinary club/national match
    uint8_t* (*create)(const void* fixture, int32_t seed_a, int32_t seed_b); // GAME_MATCH, ready for kick-off
    void     (*commit)(uint8_t* queue, uint8_t* item);                    // store the result, delete the match
    uint32_t (*global_rand)(uint32_t n);
};

template <typename T> static inline T mtm_rd(const void* p, size_t off) {
    return *reinterpret_cast<const T*>(static_cast<const uint8_t*>(p) + off);
}

static inline uint64_t mtm_mix(uint64_t x) { // splitmix64
    x += 0x9E3779B97F4A7C15ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
    return x ^ (x >> 31);
}

static uint8_t* mtm_engine_get_next(uint8_t* queue, bool force) {
    return reinterpret_cast<uint8_t* (__thiscall*)(void*, int32_t)>(VA_MTM_GET_NEXT)(queue, force ? 1 : 0);
}

static bool mtm_engine_identify(const void* fixture, MtmFixtureId* out) {
    memset(out, 0, sizeof(*out));
    uint64_t key = mtm_mix(mtm_rd<uint32_t>(fixture, 0x3C) ^ (static_cast<uint64_t>(mtm_rd<uint8_t>(fixture, 0x40)) << 32));
    bool ordinary = true;
    for (int side = 0; side < 2; ++side) {
        const void* team = reinterpret_cast<const void* (__thiscall*)(const void*, int32_t)>(VA_MTM_FIXTURE_TEAM)(fixture, side);
        if (!is_plausible_ptr(team)) { ordinary = false; continue; }
        void* club = mtm_rd<void*>(team, 0x38);
        out->team[side] = team;
        if (!is_plausible_ptr(club)) { ordinary = false; continue; }
        out->club[side] = club;
        const int32_t uid      = safe_get_uid(club);
        const uint8_t national = mtm_rd<uint8_t>(team, 0x40);
        if (!national) {
            const int32_t parent = bteams_lookup_parent_uid(uid);
            out->family[side] = parent > 0 ? parent : uid;
        }
        key = mtm_mix(key ^ static_cast<uint32_t>(uid) ^ (static_cast<uint64_t>(mtm_rd<uint8_t>(team, 0x3C)) << 32) ^
                      (static_cast<uint64_t>(national) << 40));
    }
    out->key = key;
    return ordinary && out->team[0] != out->team[1];
}

static uint8_t* mtm_engine_create(const void* fixture, int32_t seed_a, int32_t seed_b) {
    struct { uint32_t vt0, vt1; int32_t a, b; } seed = { 0x00E6D274u, 0x00E6D268u, seed_a, seed_b }; // as at 0x00768A79
    const int32_t quick = reinterpret_cast<uint8_t (__cdecl*)(const void*)>(VA_MTM_IS_QUICK)(fixture);
    return reinterpret_cast<uint8_t* (__cdecl*)(const void*, int32_t, void*, int32_t, int32_t, int32_t)>(VA_MTM_CREATE)(
        fixture, quick, &seed, 0, 1, 0);
}

static void mtm_engine_commit(uint8_t* queue, uint8_t* item) {
    reinterpret_cast<void (__thiscall*)(void*, int32_t)>(VA_MTM_COMMIT)(item, 1);
    reinterpret_cast<void (__thiscall*)(void*)>(VA_MTM_ADVANCE)(queue);
}

static uint32_t mtm_engine_global_rand(uint32_t n) {
    return reinterpret_cast<uint32_t (__thiscall*)(void*, uint32_t)>(VA_MTM_RAND)(reinterpret_cast<void*>(VA_MTM_GLOBAL_RANDOM), n);
}

static const MtmEngine kMtmGameEngine = { &mtm_engine_get_next, &mtm_engine_identify, &mtm_engine_create,
                                          &mtm_engine_commit, &mtm_engine_global_rand };
static const MtmEngine* g_mtm_engine = &kMtmGameEngine;

// -----------------------------------------------------------------------------
// 3. Batch and pool
// -----------------------------------------------------------------------------
struct MtmWarning { int32_t sev, flag; uintptr_t ra; char text[160]; };

struct MtmSlot {
    uint8_t*   item;    // FIXTURES_TO_PLAY entry: +0 fixture, +4 match, +8 result, +0xC in progress
    uint8_t*   match;   // GAME_MATCH
    uint64_t   key;
    int32_t    seed_a, seed_b;
    int        stuck;   // slices in a row without any progress
    bool       gave_up;
    int        warn_total, warn_kept;
    MtmWarning warn[4];
};

struct alignas(64) MtmWorker {
    HANDLE           thread, go, reply;
    int              index;
    const MtmSlot* volatile slot;  // what it is playing now (crash and stall reports)
    volatile LONG    request;      // 1 = asks the main thread for an uncached tactic preset
    void*            req_self;
    int32_t          req_id, req_version;
    uint8_t          req_result;
};

enum MtmState { MTM_IDLE, MTM_PREPARE, MTM_COMPUTE, MTM_COMMIT };

struct MtmTotals {
    uint32_t matches, batches, club_cuts, player_cuts, alone, warnings, gave_up, slots;
    uint64_t prepare, compute, commit; // QPC ticks
};

static constexpr int MTM_TEAM_PLAYERS = 26; // TEAM+0x5B8..+0x620

struct MtmPool {
    MtmState    state;
    int         n, cur;
    int         n_full, cap_full;
    bool        alone;       // this batch is one unusual match
    bool        on_main;     // this batch is computed on the main thread
    MtmSlot     slot[MTM_CAP];
    int         order[MTM_CAP];
    MtmFixtureId id[MTM_CAP];
    const void* person[MTM_CAP * 2 * MTM_TEAM_PLAYERS];
    int         n_person;
    uint8_t*    carry_item;  // already set up, but shares a player with the previous batch
    MtmSlot     carry;
    bool        nonce_ok;
    uint64_t    nonce;       // drawn once per matchday slot from the global generator
    uint32_t    generation;  // bumped by clear(): tells a caller that the queue is gone
    uint64_t    t_phase;
    bool        stall_logged;
    uint32_t    no_memory, idle_polls;
    MtmTotals   slot_totals, all;
    // shared with workers
    HANDLE      attention;   // auto-reset: batch finished, or a worker needs the main thread
    MtmWorker   worker[MTM_MAX_THREADS];
    int         n_workers;
    alignas(64) volatile LONG next;
    alignas(64) volatile LONG active; // workers still inside the batch; 0 = barrier passed
    volatile LONG abort, stop;
};
static MtmPool g_mtm;

static thread_local MtmSlot*   t_mtm_slot   = nullptr; // set while this thread is inside MATCH::play of a pool match
static thread_local MtmWorker* t_mtm_worker = nullptr; // set on worker threads only
static void (*g_mtm_test_slice)(MtmSlot* s) = nullptr;   // harness only: after every slice; nullptr = before taking a match
static void (*g_mtm_test_phase)(MtmState s) = nullptr;   // harness only: main thread enters a phase

// Every new Windows thread starts with these values, and so do the game's own match threads.
// Setting them for each match keeps results independent of what other code did to the FPU.
struct MtmFpuScope {
    uint16_t cw; uint32_t mx;
    MtmFpuScope() {
        const uint16_t cw_std = 0x027Fu; const uint32_t mx_std = 0x1F80u;
        __asm__ __volatile__("fnstcw %0\n\tstmxcsr %1\n\tfldcw %2\n\tldmxcsr %3" : "=m"(cw), "=m"(mx) : "m"(cw_std), "m"(mx_std));
    }
    ~MtmFpuScope() { __asm__ __volatile__("fnclex\n\tfldcw %0\n\tldmxcsr %1" : : "m"(cw), "m"(mx)); }
};

static inline bool mtm_match_over(const uint8_t* m) { return (mtm_rd<uint32_t>(m, 0xA0C) & 0x0Cu) != 0; } // same test as 0x0090132A

// Plays up to `ticks` of match time. The main thread of the game slices its own match the same way (0x0076988C),
// and the result does not depend on the slice length. Returns true when the match is over.
static bool mtm_play_slice(MtmSlot* s, int32_t ticks) {
    uint8_t* const m      = s->match;
    const int32_t  clock0 = mtm_rd<int32_t>(m, 0xC8);
    const uint32_t flags0 = mtm_rd<uint32_t>(m, 0xA0C);
    MtmSlot* const outer  = t_mtm_slot;
    t_mtm_slot = s;
    reinterpret_cast<int32_t (__thiscall*)(void*, int32_t, int32_t, int32_t, int32_t, int32_t)>(VA_MTM_PLAY)(m, 5, -1, -1, -1, clock0 + ticks);
    if (g_mtm_test_slice) g_mtm_test_slice(s);
    t_mtm_slot = outer;
    if (mtm_match_over(m)) return true;
    if (mtm_rd<int32_t>(m, 0xC8) != clock0 || mtm_rd<uint32_t>(m, 0xA0C) != flags0) { s->stuck = 0; return false; }
    return s->gave_up = (++s->stuck >= 64); // the native worker would also stop here and store what it has
}

static unsigned __stdcall mtm_worker_main(void* arg) {
    auto* const w = static_cast<MtmWorker*>(arg);
    t_mtm_worker = w;
    for (;;) {
        WaitForSingleObject(w->go, INFINITE);
        if (g_mtm.stop) return 0;
        for (;;) {
            if (g_mtm_test_slice) g_mtm_test_slice(nullptr);
            const LONG i = InterlockedIncrement(&g_mtm.next) - 1;
            if (i >= g_mtm.n || g_mtm.abort) break;
            MtmSlot* const s = &g_mtm.slot[g_mtm.order[i]];
            w->slot = s;
            {
                MtmFpuScope fpu;
                while (!g_mtm.abort && !mtm_play_slice(s, 1000)) {}
            }
            w->slot = nullptr;
        }
        if (InterlockedDecrement(&g_mtm.active) == 0) SetEvent(g_mtm.attention);
    }
}

static int mtm_thread_count() {
    if (g_mtm_cfg.threads > 0) return g_mtm_cfg.threads;
    if (!*reinterpret_cast<const uint8_t*>(VA_MTM_THREADING_ON)) return 1; // respect the game's own "threading off"
    static int s_auto = 0;
    if (!s_auto) { // logical processors, like the game itself: on 8 cores / 16 threads 16 workers were 1.35x faster than 8
        SYSTEM_INFO si;
        GetSystemInfo(&si);
        s_auto = mtm_clamp_threads(static_cast<int>(si.dwNumberOfProcessors));
    }
    return s_auto;
}

// Lazy: first called for the first batch, long after DllMain and the game's start-up.
static void mtm_ensure_workers(int want) {
    MtmPool& g = g_mtm;
    if (!g.attention) g.attention = CreateEventA(nullptr, FALSE, FALSE, nullptr);
    if (!g.attention) return;
    while (g.n_workers < want) {
        MtmWorker& w = g.worker[g.n_workers];
        memset(&w, 0, sizeof(w));
        w.index = g.n_workers;
        w.go    = CreateEventA(nullptr, FALSE, FALSE, nullptr);
        w.reply = CreateEventA(nullptr, FALSE, FALSE, nullptr);
        unsigned tid = 0;
        if (w.go && w.reply) {
            w.thread = reinterpret_cast<HANDLE>(reinterpret_cast<uintptr_t (__cdecl*)(void*, unsigned, unsigned (__stdcall*)(void*), void*, unsigned, unsigned*)>(
                VA_MTM_BEGINTHREADEX)(nullptr, 0, &mtm_worker_main, &w, 0, &tid));
        }
        if (!w.thread) {
            if (w.go) CloseHandle(w.go);
            if (w.reply) CloseHandle(w.reply);
            log_newgame_diag("MT_MATCH_SIM: worker %d could not be created (error %lu), continuing with %d", g.n_workers, GetLastError(), g.n_workers);
            return;
        }
        SetThreadPriority(w.thread, THREAD_PRIORITY_BELOW_NORMAL); // the interface goes first when every CPU is busy
        ++g.n_workers;
    }
}

// -----------------------------------------------------------------------------
// 4. Shared engine state that Compute could touch
// -----------------------------------------------------------------------------
// 4a. Tactic presets (0x0079F330). A cached preset is a plain copy. An uncached one reads a file, uses the engine's
//     string pool and may fill the cache, so only the main thread does that, while workers wait.
using MtmPresetFn = uint8_t (__thiscall*)(void*, int32_t, int32_t);
static MtmPresetFn g_mtm_orig_preset = nullptr;
static SRWLOCK     g_mtm_preset_lock = SRWLOCK_INIT;

static bool mtm_preset_cached(int32_t id, int32_t version) { // same conditions as 0x0079F352..0x0079F38D
    const int8_t  preset = static_cast<int8_t>(id);
    const int16_t ver    = static_cast<int16_t>(version);
    if (ver < 0x1A9 && ver >= 0x1A1 && preset == 0x18) return false;
    const int idx = preset - 1;
    if (idx < 0 || idx >= *reinterpret_cast<const int16_t*>(VA_MTM_PRESET_CACHE + 8)) return false;
    void** data = *reinterpret_cast<void***>(VA_MTM_PRESET_CACHE + 4);
    return data && data[idx];
}

static uint8_t mtm_preset_exclusive(void* self, int32_t id, int32_t version) {
    AcquireSRWLockExclusive(&g_mtm_preset_lock);
    const uint8_t r = g_mtm_orig_preset(self, id, version);
    ReleaseSRWLockExclusive(&g_mtm_preset_lock);
    return r;
}

static uint8_t __fastcall hook_mtm_preset(void* self, void* /*edx*/, int32_t id, int32_t version) {
    AcquireSRWLockShared(&g_mtm_preset_lock);
    if (mtm_preset_cached(id, version)) {
        const uint8_t r = g_mtm_orig_preset(self, id, version);
        ReleaseSRWLockShared(&g_mtm_preset_lock);
        return r;
    }
    ReleaseSRWLockShared(&g_mtm_preset_lock);
    MtmWorker* const w = t_mtm_worker;
    if (!w) return mtm_preset_exclusive(self, id, version);
    w->req_self = self; w->req_id = id; w->req_version = version;
    InterlockedExchange(&w->request, 1);
    SetEvent(g_mtm.attention);
    WaitForSingleObject(w->reply, INFINITE);
    return w->req_result;
}

static void mtm_serve_requests() {
    for (int i = 0; i < g_mtm.n_workers; ++i) {
        MtmWorker& w = g_mtm.worker[i];
        if (!w.request) continue;
        w.req_result = mtm_preset_exclusive(w.req_self, w.req_id, w.req_version);
        InterlockedExchange(&w.request, 0);
        SetEvent(w.reply);
    }
}

// 4b. SIOS::warning (0x00C61F60 / 0x00C61DF0) builds strings in the engine's global pool. During Compute the text is
//     kept in the match's own slot; the main thread reports it after the barrier, in fixture order.
static bool __cdecl mtm_sios_filter(int32_t sev, const char* msg, const void* fm_str, int32_t flag, uintptr_t ra) {
    MtmSlot* const s = t_mtm_slot;
    if (!s) return false;
    ++s->warn_total;
    if (s->warn_kept < static_cast<int>(sizeof(s->warn) / sizeof(s->warn[0]))) {
        MtmWarning& w = s->warn[s->warn_kept++];
        w.sev = sev; w.flag = flag; w.ra = ra; w.text[0] = '\0';
        if (is_plausible_ptr(fm_str)) extract_fm_str_utf8(fm_str, w.text, sizeof(w.text));
        else if (msg) { strncpy(w.text, msg, sizeof(w.text) - 1); w.text[sizeof(w.text) - 1] = '\0'; }
    }
    return true;
}

static void mtm_report_slot(MtmSlot* s) {
    g_mtm.slot_totals.warnings += static_cast<uint32_t>(s->warn_total);
    for (int i = 0; i < s->warn_kept; ++i) {
        const MtmWarning& w = s->warn[i];
        log_newgame_diag("MT_MATCH_SIM: engine warning during match %08X%08X seed=%d,%d ra=0x%08X: %s",
                         static_cast<unsigned>(s->key >> 32), static_cast<unsigned>(s->key), s->seed_a, s->seed_b, static_cast<unsigned>(w.ra), w.text);
        reinterpret_cast<void (__cdecl*)(int32_t, const char*, int32_t)>(0x00C61F60u)(w.sev, w.text, w.flag);
    }
    if (s->gave_up) {
        ++g_mtm.slot_totals.gave_up;
        log_newgame_diag("MT_MATCH_SIM: match %08X%08X seed=%d,%d stopped making progress at clock %d", static_cast<unsigned>(s->key >> 32),
                         static_cast<unsigned>(s->key), s->seed_a, s->seed_b, mtm_rd<int32_t>(s->match, 0xC8));
    }
}

// 4c. Three statistics counters inside the match core that nothing in the game reads (0x01333638, 0x0133363C,
//     0x01333698). They are the only global writes of MATCH::play, so they are removed.
struct MtmPatch { uintptr_t va; uint8_t len; uint8_t old[7]; };
static const MtmPatch kMtmDeadCounters[] = {
    { 0x00903542u, 6, { 0x01, 0x1D, 0x38, 0x36, 0x33, 0x01 } },       // add [0x01333638], ebx
    { 0x00903672u, 6, { 0x01, 0x1D, 0x3C, 0x36, 0x33, 0x01 } },       // add [0x0133363C], ebx
    { 0x009036CAu, 6, { 0x01, 0x1D, 0x3C, 0x36, 0x33, 0x01 } },
    { 0x009193CBu, 6, { 0x01, 0x3D, 0x98, 0x36, 0x33, 0x01 } },       // add [0x01333698], edi
    { 0x009193F5u, 6, { 0x01, 0x3D, 0x98, 0x36, 0x33, 0x01 } },
    { 0x00919455u, 7, { 0x83, 0x05, 0x98, 0x36, 0x33, 0x01, 0x01 } }, // add [0x01333698], 1
    { 0x00919494u, 7, { 0x83, 0x05, 0x98, 0x36, 0x33, 0x01, 0x01 } },
};

// Called by the crash handler and by the stall detector.
static void mtm_log_state(const char* why) {
    const MtmPool& g = g_mtm;
    if (g.state == MTM_IDLE && !g.n_workers) return;
    log_newgame_diag("MT_MATCH_SIM %s: state=%d batch=%d cur=%d active=%ld next=%ld workers=%d", why, static_cast<int>(g.state), g.n, g.cur, g.active, g.next, g.n_workers);
    for (int i = 0; i < g.n_workers; ++i) {
        const MtmSlot* s = g.worker[i].slot;
        if (!s) continue;
        log_newgame_diag("  worker %d plays match %08X%08X seed=%d,%d quick=%d clock=%d request=%ld", i, static_cast<unsigned>(s->key >> 32),
                         static_cast<unsigned>(s->key), s->seed_a, s->seed_b, mtm_rd<uint8_t>(s->match, 0xC), mtm_rd<int32_t>(s->match, 0xC8), g.worker[i].request);
    }
}

// -----------------------------------------------------------------------------
// 5. Prepare
// -----------------------------------------------------------------------------
enum MtmPrepare { MTM_NOTHING_LEFT, MTM_ADDED, MTM_SEALED };

static bool mtm_shares_club(const MtmFixtureId& id) {
    for (int i = 0; i < g_mtm.n; ++i) {
        for (int k = 0; k < 4; ++k) {
            const int a = k & 1, b = k >> 1;
            if (g_mtm.id[i].team[a] == id.team[b] || g_mtm.id[i].club[a] == id.club[b]) return true;
            if (id.family[b] > 0 && g_mtm.id[i].family[a] == id.family[b]) return true;
        }
    }
    return false;
}

static int mtm_collect_people(const uint8_t* match, const void** out) {
    int n = 0;
    for (int side = 0; side < 2; ++side) {
        const uint8_t* team = mtm_rd<const uint8_t*>(match, 0xA0 + 4 * side);
        const int count = team ? (team[0x67C] < MTM_TEAM_PLAYERS ? team[0x67C] : MTM_TEAM_PLAYERS) : 0;
        for (int i = 0; i < count; ++i) {
            const uint8_t* player = mtm_rd<const uint8_t*>(team, 0x5B8 + 4 * i);
            const void* person = player ? mtm_rd<const void*>(player, 0x868) : nullptr;
            if (person) out[n++] = person;
        }
    }
    return n;
}

static bool mtm_shares_player(const void* const* people, int n) {
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < g_mtm.n_person; ++j) if (g_mtm.person[j] == people[i]) return true;
    }
    return false;
}

static void mtm_add(const MtmSlot& s, const MtmFixtureId& id, const void* const* people, int n_people) {
    MtmPool& g = g_mtm;
    g.slot[g.n] = s;
    g.id[g.n]   = id;
    memcpy(g.person + g.n_person, people, static_cast<size_t>(n_people) * sizeof(people[0]));
    g.n_person += n_people;
    g.n_full   += s.match[0xC] == 0;
    ++g.n;
}

static int mtm_full_cap() {
    MEMORYSTATUSEX m;
    m.dwLength = sizeof(m);
    return GlobalMemoryStatusEx(&m) && m.ullAvailVirtual < (600ull << 20) ? MTM_CAP_TIGHT : MTM_CAP_FULL;
}

// Adds at most one match, so that the caller can keep the interface alive between two setups.
static MtmPrepare mtm_prepare_one(uint8_t* queue, bool background) {
    MtmPool& g = g_mtm;
    const void* people[2 * MTM_TEAM_PLAYERS];
    if (g.carry_item) { // set up earlier, kept out of the previous batch because of a shared player: plays alone
        g.carry_item = nullptr;
        mtm_add(g.carry, MtmFixtureId{}, people, 0);
        g.alone = true;
        return MTM_SEALED;
    }
    const uint32_t generation = g.generation;
    uint8_t* const item = g_mtm_engine->get_next(queue, !background);
    if (!item || generation != g.generation) return g.n ? MTM_SEALED : MTM_NOTHING_LEFT;
    const void* const fixture = mtm_rd<const void*>(item, 0);
    MtmFixtureId id;
    const bool ordinary = g_mtm_engine->identify(fixture, &id);
    if (g.n && (!ordinary || mtm_shares_club(id))) { // not marked as in progress, so the next batch starts with it
        if (ordinary) ++g.slot_totals.club_cuts;
        return MTM_SEALED;
    }
    if (!g.nonce_ok) {
        g.nonce    = (static_cast<uint64_t>(g_mtm_engine->global_rand(10000000u)) << 32) | g_mtm_engine->global_rand(10000000u);
        g.nonce_ok = true;
    }
    MtmSlot s{};
    s.item   = item;
    s.key    = id.key;
    s.seed_a = static_cast<int32_t>(mtm_mix(id.key ^ g.nonce) % MTM_SEED_LIMIT);
    s.seed_b = static_cast<int32_t>(mtm_mix(id.key ^ mtm_mix(g.nonce)) % MTM_SEED_LIMIT);
    item[0xC] = 1;
    s.match   = g_mtm_engine->create(fixture, s.seed_a, s.seed_b);
    if (generation != g.generation) return MTM_NOTHING_LEFT;
    if (!s.match) { // out of memory: try again after this batch has given its memory back
        item[0xC] = 0;
        if (++g.no_memory <= 10u) log_newgame_diag("MT_MATCH_SIM: no memory for a match (batch of %d), will retry", g.n);
        return g.n ? MTM_SEALED : MTM_NOTHING_LEFT;
    }
    *reinterpret_cast<uint8_t**>(item + 4) = s.match;
    const int n_people = mtm_collect_people(s.match, people);
    if (g.n && mtm_shares_player(people, n_people)) {
        ++g.slot_totals.player_cuts;
        g.carry      = s;
        g.carry_item = item;
        return MTM_SEALED;
    }
    mtm_add(s, id, people, n_people);
    g.alone = !ordinary;
    return (g.alone || g.n == MTM_CAP || g.n_full >= g.cap_full) ? MTM_SEALED : MTM_ADDED;
}

// -----------------------------------------------------------------------------
// 6. Compute, Commit and the main-thread state machine
// -----------------------------------------------------------------------------
static void mtm_enter(MtmState next) {
    const uint64_t now = perf_qpc_now();
    const uint64_t dt  = now - g_mtm.t_phase;
    if (g_mtm.state == MTM_PREPARE) g_mtm.slot_totals.prepare += dt;
    if (g_mtm.state == MTM_COMPUTE) g_mtm.slot_totals.compute += dt;
    if (g_mtm.state == MTM_COMMIT)  g_mtm.slot_totals.commit  += dt;
    g_mtm.t_phase = now;
    g_mtm.state   = next;
    g_mtm.cur     = 0;
    if (g_mtm_test_phase) g_mtm_test_phase(next);
}

static void mtm_start_compute() {
    MtmPool& g = g_mtm;
    int k = 0; // full matches take ~300 times longer than quick ones: start them first
    for (int pass = 0; pass < 2; ++pass) {
        for (int i = 0; i < g.n; ++i) if ((mtm_rd<uint8_t>(g.slot[i].match, 0xC) != 0) == (pass == 1)) g.order[k++] = i;
    }
    mtm_enter(MTM_COMPUTE);
    g.stall_logged = false;
    const int threads = mtm_thread_count();
    g.on_main = g.alone || threads <= 1 || g.stop;
    if (!g.on_main) {
        mtm_ensure_workers(threads);
        g.on_main = g.n_workers == 0;
    }
    if (g.on_main) return;
    const int crew = g.n_workers < threads ? g.n_workers : threads;
    const int wake = crew < g.n ? crew : g.n;
    g.next = 0;
    g.abort = 0;
    InterlockedExchange(&g.active, wake);
    for (int i = 0; i < wake; ++i) SetEvent(g.worker[i].go);
}

// True once the whole batch has been played and no worker is inside it any more.
static bool mtm_poll_compute(DWORD wait_ms, uint64_t deadline) {
    MtmPool& g = g_mtm;
    if (!g.on_main) {
        mtm_serve_requests();
        if (g.active) {
            WaitForSingleObject(g.attention, wait_ms);
            mtm_serve_requests();
        }
        if (g.active && !g.stall_logged && perf_qpc_ms(perf_qpc_now() - g.t_phase) > 60000.0) {
            g.stall_logged = true;
            mtm_log_state("STALL (60 s in one batch)");
        }
        MemoryBarrier();
        return g.active == 0;
    }
    MtmFpuScope fpu;
    while (g.cur < g.n) {
        if (mtm_play_slice(&g.slot[g.cur], 200)) ++g.cur;
        if (g.cur < g.n && perf_qpc_now() >= deadline) return false;
    }
    return true;
}

static void mtm_log_totals(const char* what, const MtmTotals& t) {
    log_newgame_diag("MT_MATCH_SIM %s: matches=%u batches=%u threads=%d cuts(club/player)=%u/%u alone=%u prepare=%.0fms compute=%.0fms commit=%.0fms warnings=%u gave_up=%u",
                     what, t.matches, t.batches, mtm_thread_count(), t.club_cuts, t.player_cuts, t.alone,
                     perf_qpc_ms(t.prepare), perf_qpc_ms(t.compute), perf_qpc_ms(t.commit), t.warnings, t.gave_up);
}

static void mtm_slot_finished() {
    MtmTotals& s = g_mtm.slot_totals; MtmTotals& a = g_mtm.all;
    a.matches += s.matches; a.batches += s.batches; a.club_cuts += s.club_cuts; a.player_cuts += s.player_cuts; a.alone += s.alone;
    a.warnings += s.warnings; a.gave_up += s.gave_up; a.prepare += s.prepare; a.compute += s.compute; a.commit += s.commit;
    ++a.slots;
    if (a.slots <= 30u || s.warnings || s.gave_up) mtm_log_totals("slot", s);
    else if (a.slots % 50u == 0u) mtm_log_totals("total", a);
    s = MtmTotals{};
}

static int mtm_step(uint8_t* queue, bool background) {
    MtmPool& g = g_mtm;
    const double   budget_ms = background ? 8.0 : 30.0;
    const uint64_t t0        = perf_qpc_now();
    static uint64_t per_ms   = 0;
    if (!per_ms) { LARGE_INTEGER f; QueryPerformanceFrequency(&f); per_ms = static_cast<uint64_t>(f.QuadPart) / 1000u; }
    const uint64_t deadline = t0 + static_cast<uint64_t>(budget_ms) * per_ms;
    for (;;) {
        const uint32_t generation = g.generation;
        switch (g.state) {
        case MTM_IDLE:
            g.n = g.n_person = g.n_full = 0;
            g.cap_full = mtm_full_cap();
            g.alone = false;
            mtm_enter(MTM_PREPARE);
            break;
        case MTM_PREPARE: {
            const MtmPrepare r = mtm_prepare_one(queue, background);
            if (generation != g.generation) return 20;
            if (r == MTM_NOTHING_LEFT) {
                mtm_enter(MTM_IDLE);
                if (background) queue[0x1B] = 1;
                else if (++g.idle_polls == 1500u) { // ~30 s: the slot is not finished, but there is nothing to play
                    log_newgame_diag("MT_MATCH_SIM: %d of %d fixtures finished and no playable fixture left", mtm_rd<int16_t>(queue, 0x18), mtm_rd<int16_t>(queue, 0x10));
                }
                return 20;
            }
            g.idle_polls = 0;
            if (r == MTM_SEALED) mtm_start_compute();
            break;
        }
        case MTM_COMPUTE:
            // In the background the player may be watching a match: do not hold the main thread even for one timer tick.
            if (!mtm_poll_compute(background ? 0u : 2u, deadline)) return g.on_main ? 0 : 1;
            for (int i = 0; i < g.n; ++i) mtm_report_slot(&g.slot[i]);
            mtm_enter(MTM_COMMIT);
            break;
        case MTM_COMMIT:
            g_mtm_engine->commit(queue, g.slot[g.cur].item);
            if (generation != g.generation) return 20;
            ++g.slot_totals.matches;
            if (++g.cur < g.n) break;
            ++g.slot_totals.batches;
            g.slot_totals.alone += g.alone;
            mtm_enter(MTM_IDLE);
            if (mtm_rd<int16_t>(queue, 0x18) >= mtm_rd<int16_t>(queue, 0x10)) {
                mtm_slot_finished();
                return 20;
            }
            break;
        }
        if (perf_qpc_now() >= deadline) return 0;
    }
}

// Queue fields: +0x10 items, +0x18 finished, +0x1A background pre-simulation, +0x1B nothing left to pre-simulate,
// +0x1C processing seen, +0x1D paused.
static int32_t __fastcall hook_mtm_process(uint8_t* queue, void* /*edx*/) {
    const int16_t items = mtm_rd<int16_t>(queue, 0x10); // entry conditions: same as 0x00769C49..0x00769CBB
    if (items == 0 || mtm_rd<int16_t>(queue, 0x18) >= items) return 20;
    if (*reinterpret_cast<const uint8_t*>(VA_MTM_GAME + 0x90u)) {
        if (!queue[0x1C]) { queue[0x1C] = 1; return 20; }
    } else {
        queue[0x1A] = 1;
        queue[0x1C] = 0;
    }
    const bool background = queue[0x1A] != 0;
    if (background && (queue[0x1D] || (queue[0x1B] && g_mtm.state == MTM_IDLE))) return 20;
    return mtm_step(queue, background);
}

// Forgets the current batch. The matches themselves belong to the queue entries, which the caller is about to delete.
static void mtm_abandon() {
    MtmPool& g = g_mtm;
    if (g.state == MTM_COMPUTE && !g.on_main) {
        InterlockedExchange(&g.abort, 1);
        while (g.active) { // at most one time slice (~35 ms)
            mtm_serve_requests();
            WaitForSingleObject(g.attention, 1);
        }
        MemoryBarrier();
    }
    g.state      = MTM_IDLE;
    g.n = g.cur = g.n_person = g.n_full = 0;
    g.alone      = false;
    g.carry_item = nullptr;
    g.nonce_ok   = false;
    g.slot_totals = MtmTotals{};
    ++g.generation;
}

static void mtm_stop_workers() {
    MtmPool& g = g_mtm;
    if (!g.n_workers) return;
    HANDLE threads[MTM_MAX_THREADS];
    InterlockedExchange(&g.stop, 1);
    for (int i = 0; i < g.n_workers; ++i) { threads[i] = g.worker[i].thread; SetEvent(g.worker[i].go); }
    const DWORD r = WaitForMultipleObjects(static_cast<DWORD>(g.n_workers), threads, TRUE, 10000);
    if (r == WAIT_TIMEOUT) { mtm_log_state("workers did not stop"); return; } // keep them: stop stays set, handles stay valid
    for (int i = 0; i < g.n_workers; ++i) { CloseHandle(threads[i]); CloseHandle(g.worker[i].go); CloseHandle(g.worker[i].reply); }
    g.n_workers = 0;
    InterlockedExchange(&g.stop, 0);
}

using MtmClearFn = void (__thiscall*)(uint8_t*, int32_t);
static MtmClearFn g_mtm_orig_clear = nullptr;

static void __fastcall hook_mtm_clear(uint8_t* queue, void* /*edx*/, int32_t stop_threads) {
    mtm_abandon();
    if (stop_threads & 0xFF) mtm_stop_workers(); // leaving a game, loading, exit: the native code joins its threads here too
    g_mtm_orig_clear(queue, stop_threads);
}

// -----------------------------------------------------------------------------
// 7. Installation
// -----------------------------------------------------------------------------
static bool g_mtm_installed = false;

static bool mtm_install(bool replace_scheduler) {
    static const uint8_t b_process[7] = { 0x6A, 0xFF, 0x68, 0x3B, 0x5A, 0xDC, 0x00 };
    static const uint8_t b_clear[7]   = { 0x56, 0x8B, 0xF1, 0x83, 0x7E, 0x54, 0x00 };
    static const uint8_t b_preset[6]  = { 0x64, 0xA1, 0x00, 0x00, 0x00, 0x00 };
    bool ok = g_orig_mf_sios_warn && g_orig_mf_sios_warn_fmstr && verify_bytes(VA_MTM_PROCESS, b_process, sizeof(b_process)) &&
              verify_bytes(VA_MTM_CLEAR, b_clear, sizeof(b_clear)) && verify_bytes(VA_MTM_PRESET, b_preset, sizeof(b_preset));
    for (const MtmPatch& p : kMtmDeadCounters) ok = ok && verify_bytes(p.va, p.old, p.len);
    if (!ok) return false; // all or nothing
    g_mtm_orig_clear  = reinterpret_cast<MtmClearFn>(install_hook(VA_MTM_CLEAR, b_clear, sizeof(b_clear), reinterpret_cast<void*>(&hook_mtm_clear), true));
    g_mtm_orig_preset = reinterpret_cast<MtmPresetFn>(install_hook(VA_MTM_PRESET, b_preset, sizeof(b_preset), reinterpret_cast<void*>(&hook_mtm_preset), true));
    if (!g_mtm_orig_clear || !g_mtm_orig_preset) return false;
    static const uint8_t nops[7] = { 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90 };
    for (const MtmPatch& p : kMtmDeadCounters) if (!patch_code_bytes(p.va, nops, p.len)) return false;
    g_mf_sios_match_filter = &mtm_sios_filter;
    g_diag_crash_extra     = &mtm_log_state;
    if (replace_scheduler && !install_hook(VA_MTM_PROCESS, b_process, sizeof(b_process), reinterpret_cast<void*>(&hook_mtm_process), false)) return false;
    return g_mtm_installed = true;
}

static void install_mt_match_sim_hooks() {
    mtm_load_ini_config();
    if (!g_mtm_cfg.enabled) {
        log_newgame_diag("MtMatchSim (Module 49): off, the game's own match threads are used");
        return;
    }
    const bool ok = mtm_install(true);
    log_newgame_diag("MtMatchSim (Module 49): %s threads=%d (0=auto) batch=%d", ok ? "ON" : "NOT INSTALLED (unexpected code bytes)", g_mtm_cfg.threads, MTM_CAP_FULL);
}
