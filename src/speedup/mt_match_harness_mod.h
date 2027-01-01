// =============================================================================
// Technical harness for Module 49 (never active in a normal game)
// =============================================================================
// The headless_* harnesses draw scores from a Poisson model, so they cannot prove anything about threads.
// This one runs the game's own match engine through the same pool code that the game uses:
//
//   1. run_x86_tests.exe builds a folder in %TEMP%: the EXE, this DLL, data\tables and matches that the game
//      itself archived inside the player's saves (.apm). Saves are only read; the folder is deleted afterwards.
//   2. It starts that EXE with FM2006_MT_HARNESS="job=...". DllMain then redirects the game's call of WinMain
//      (0x00D80000) to mth_main(). The C runtime and all static constructors run as usual, but there is no
//      window, no database, no career and no season.
//   3. Each job queues archived matches as fixtures in the real FIXTURES_TO_PLAY object and calls process()
//      the way the game's scheduler does. Only what needs a loaded career is replaced: setup reads an archived
//      match, commit computes checksums.
#pragma once

#include "mt_match_sim_mod.h"
#include <psapi.h>

static constexpr int MTH_MAX_FIXTURES = 640;

template <typename R, typename... A> static inline R mth_this(uintptr_t va, void* self, A... a) {
    return reinterpret_cast<R (__thiscall*)(void*, A...)>(va)(self, a...);
}
template <typename R, typename... A> static inline R mth_call(uintptr_t va, A... a) {
    return reinterpret_cast<R (__cdecl*)(A...)>(va)(a...);
}
template <typename T> static inline void mth_wr(void* p, size_t off, T v) { *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + off) = v; }

static uint64_t mth_fnv(const void* p, size_t n, uint64_t h = 1469598103934665603ull) {
    for (const uint8_t* b = static_cast<const uint8_t*>(p); n; --n, ++b) h = (h ^ *b) * 1099511628211ull;
    return h;
}

// -----------------------------------------------------------------------------
// 1. Job parameters and the result file
// -----------------------------------------------------------------------------
static char   g_mth_args[512];
static HANDLE g_mth_out = INVALID_HANDLE_VALUE;
static int    g_mth_failures = 0;

static bool mth_arg(const char* name, char* out, size_t cap) {
    const size_t len = strlen(name);
    for (const char* p = g_mth_args; *p; ) {
        const char* end = strchr(p, ';');
        const size_t n = end ? static_cast<size_t>(end - p) : strlen(p);
        if (n > len && !memcmp(p, name, len) && p[len] == '=') {
            const size_t v = n - len - 1 < cap - 1 ? n - len - 1 : cap - 1;
            memcpy(out, p + len + 1, v);
            out[v] = '\0';
            return true;
        }
        if (!end) break;
        p = end + 1;
    }
    return false;
}
static int mth_int(const char* name, int fallback) { char v[32]; return mth_arg(name, v, sizeof(v)) ? atoi(v) : fallback; }

static void mth_say(const char* fmt, ...) {
    char b[1024];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(b, sizeof(b) - 2, fmt, ap);
    va_end(ap);
    if (n < 0) return;
    if (n > static_cast<int>(sizeof(b)) - 2) n = sizeof(b) - 2;
    b[n++] = '\n';
    DWORD w;
    WriteFile(g_mth_out, b, static_cast<DWORD>(n), &w, nullptr);
}
#define MTH_CHECK(ok, fmt, ...) do { const bool c_ = (ok); if (!c_) ++g_mth_failures; mth_say("%s " fmt, c_ ? "PASS" : "FAIL", ##__VA_ARGS__); } while (0)

// -----------------------------------------------------------------------------
// 2. Guard-page heap (heap=guard): every block ends at an unmapped page, freed blocks become unmapped at once
// -----------------------------------------------------------------------------
static uint8_t*  g_gh_base  = nullptr;
static uint32_t  g_gh_pages = 0, g_gh_cursor = 0;
static uint32_t* g_gh_size  = nullptr; // per page: 1 + size of the block that starts here, 0 = none
static uint8_t*  g_gh_used  = nullptr; // per page: belongs to a live block (its guard page included)
static SRWLOCK   g_gh_lock  = SRWLOCK_INIT;
static uint8_t   g_gh_fill  = 0; // like fresh memory while the game starts, 0xCD once the matches begin
static volatile LONG g_gh_allocs = 0, g_gh_live = 0, g_gh_errors = 0;
static bool g_gh_quiet = false;

static void gh_error(const char* what, const void* p, uint32_t size, const void* ra) {
    InterlockedIncrement(&g_gh_errors);
    if (!g_gh_quiet) mth_say("FAIL heap: %s block=%p size=%u caller=%p", what, p, size, ra);
}
static inline bool gh_owns(const void* p) { return g_gh_base && static_cast<const uint8_t*>(p) >= g_gh_base && static_cast<const uint8_t*>(p) < g_gh_base + g_gh_pages * 4096ull; }

// The game treats a failed allocation as "out of memory" and the harness cannot show that screen: say what really happened.
static void gh_no_room(const char* why, uint32_t need) {
    uint32_t used = 0, run = 0, best = 0;
    for (uint32_t i = 0; i < g_gh_pages; ++i) {
        if (g_gh_used[i]) { ++used; run = 0; } else if (++run > best) best = run;
    }
    gh_error("test heap is full", nullptr, need * 4096u, __builtin_return_address(0));
    mth_say("FAIL heap: %s: %u KB wanted, %u of %u MB in use, largest gap %u KB, %ld live blocks", why, need * 4u, used / 256u,
            g_gh_pages / 256u, best * 4u, g_gh_live);
}

static void* gh_alloc(size_t n, bool zero) {
    if (!n) n = 1;
    const uint32_t body = static_cast<uint32_t>((n + 4095) / 4096), need = body + 1;
    AcquireSRWLockExclusive(&g_gh_lock);
    uint32_t start = g_gh_cursor, run = 0, wraps = 0;
    while (run < need) {
        if (start + need > g_gh_pages) { start = 0; run = 0; if (++wraps > 1) { gh_no_room("no address range", need); ReleaseSRWLockExclusive(&g_gh_lock); return nullptr; } }
        if (g_gh_used[start + run]) { start += run + 1; run = 0; } else ++run;
    }
    memset(g_gh_used + start, 1, need);
    g_gh_size[start] = static_cast<uint32_t>(n) + 1;
    g_gh_cursor = start + need;
    ReleaseSRWLockExclusive(&g_gh_lock);
    uint8_t* const page = g_gh_base + start * 4096u;
    if (!VirtualAlloc(page, body * 4096u, MEM_COMMIT, PAGE_READWRITE)) { gh_no_room("Windows gives no memory", need); return nullptr; }
    const size_t rounded = (n + 7) & ~static_cast<size_t>(7);
    uint8_t* const p = page + body * 4096u - rounded;
    memset(page, 0xFB, static_cast<size_t>(p - page));
    memset(p, zero ? 0 : g_gh_fill, n);
    memset(p + n, 0xFD, rounded - n);
    InterlockedIncrement(&g_gh_allocs);
    InterlockedIncrement(&g_gh_live);
    return p;
}
static bool gh_free(void* p, const void* ra) {
    const uint32_t start = static_cast<uint32_t>((static_cast<uint8_t*>(p) - g_gh_base) / 4096u);
    const uint32_t size1 = InterlockedExchange(reinterpret_cast<volatile LONG*>(&g_gh_size[start]), 0);
    if (!size1) { gh_error("double or invalid free", p, 0, ra); return true; }
    const uint32_t n = size1 - 1, body = (n + 4095) / 4096;
    uint8_t* const page = g_gh_base + start * 4096u;
    const uint8_t* const end = page + body * 4096u;
    for (const uint8_t* b = page; b < p; ++b) if (*b != 0xFB) { gh_error("bytes before the block were changed", p, n, ra); break; }
    for (const uint8_t* b = static_cast<uint8_t*>(p) + n; b < end; ++b) if (*b != 0xFD) { gh_error("bytes after the block were changed", p, n, ra); break; }
    VirtualFree(page, body * 4096u, MEM_DECOMMIT);
    AcquireSRWLockExclusive(&g_gh_lock);
    memset(g_gh_used + start, 0, body + 1);
    ReleaseSRWLockExclusive(&g_gh_lock);
    InterlockedDecrement(&g_gh_live);
    return true;
}
static inline uint32_t gh_size(const void* p) { return g_gh_size[(static_cast<const uint8_t*>(p) - g_gh_base) / 4096u] - 1; }

static LPVOID WINAPI gh_HeapAlloc(HANDLE, DWORD fl, SIZE_T n) { return gh_alloc(n, (fl & HEAP_ZERO_MEMORY) != 0); }
static BOOL WINAPI gh_HeapFree(HANDLE h, DWORD fl, LPVOID p) {
    if (!p) return TRUE;
    return gh_owns(p) ? gh_free(p, __builtin_return_address(0)) : g_real_HeapFree(h, fl, p);
}
static SIZE_T WINAPI gh_HeapSize(HANDLE h, DWORD fl, LPCVOID p) { return gh_owns(p) ? gh_size(p) : g_real_HeapSize(h, fl, p); }
static LPVOID WINAPI gh_HeapReAlloc(HANDLE h, DWORD fl, LPVOID p, SIZE_T n) {
    if (!gh_owns(p)) return g_real_HeapReAlloc(h, fl, p, n);
    if (fl & HEAP_REALLOC_IN_PLACE_ONLY) return n <= gh_size(p) ? p : nullptr;
    void* const q = gh_alloc(n, (fl & HEAP_ZERO_MEMORY) != 0);
    if (!q) return nullptr;
    const size_t old = gh_size(p);
    memcpy(q, p, old < n ? old : n);
    gh_free(p, __builtin_return_address(0)); // always moves, so a stale pointer faults
    return q;
}

static bool gh_install() {
    for (uint32_t mb = 1700; mb >= 500 && !g_gh_base; mb -= 200) { // below 0xF0000000, the limit of is_plausible_ptr
        g_gh_pages = mb * 256u;
        g_gh_base  = static_cast<uint8_t*>(VirtualAlloc(reinterpret_cast<void*>(0x80000000u), g_gh_pages * 4096u, MEM_RESERVE, PAGE_READWRITE));
    }
    if (!g_gh_base) return false;
    g_gh_size = static_cast<uint32_t*>(VirtualAlloc(nullptr, g_gh_pages * 4u, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    g_gh_used = static_cast<uint8_t*>(VirtualAlloc(nullptr, g_gh_pages, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!g_gh_size || !g_gh_used) return false;
    void* o;
    bool ok = mem_patch_slot(IAT_HEAP_ALLOC, reinterpret_cast<void*>(&gh_HeapAlloc), &o);     g_real_HeapAlloc   = reinterpret_cast<HeapAllocFn>(o);
    ok &= mem_patch_slot(IAT_HEAP_FREE, reinterpret_cast<void*>(&gh_HeapFree), &o);           g_real_HeapFree    = reinterpret_cast<HeapFreeFn>(o);
    ok &= mem_patch_slot(IAT_HEAP_REALLOC, reinterpret_cast<void*>(&gh_HeapReAlloc), &o);     g_real_HeapReAlloc = reinterpret_cast<HeapReAllocFn>(o);
    ok &= mem_patch_slot(IAT_HEAP_SIZE, reinterpret_cast<void*>(&gh_HeapSize), &o);           g_real_HeapSize    = reinterpret_cast<HeapSizeFn>(o);
    return ok;
}

// -----------------------------------------------------------------------------
// 3. Trap for writes to the game's global data (.data and .bss are read-only while workers compute)
// -----------------------------------------------------------------------------
static constexpr uintptr_t MTH_DATA_LO = 0x012BB000u, MTH_DATA_HI = 0x015A9000u;
static volatile LONG g_mth_trap_on = 0, g_mth_trap_hits = 0;
static struct { uint32_t eip, addr; } g_mth_trap[64]; // distinct places only
static int     g_mth_trap_n = 0;
static SRWLOCK g_mth_trap_lock = SRWLOCK_INIT;
static thread_local uintptr_t t_mth_step_page = 0;
static bool g_mth_use_trap = false;

static void mth_trap(bool on) {
    DWORD o;
    if (on) InterlockedExchange(&g_mth_trap_on, 1);
    VirtualProtect(reinterpret_cast<void*>(MTH_DATA_LO), MTH_DATA_HI - MTH_DATA_LO, on ? PAGE_READONLY : PAGE_READWRITE, &o);
    if (!on) InterlockedExchange(&g_mth_trap_on, 0);
}

// Return addresses into the game's code that are still on the stack, newest first.
static void mth_callers(const void* stack, char* out, int cap) {
    int n = 0;
    MEMORY_BASIC_INFORMATION mbi;
    const auto* sp  = static_cast<const uint32_t*>(stack);
    const auto* end = VirtualQuery(sp, &mbi, sizeof(mbi)) ? reinterpret_cast<const uint32_t*>(static_cast<uint8_t*>(mbi.BaseAddress) + mbi.RegionSize) : sp;
    for (; sp < end && n < cap - 12; ++sp) {
        if (*sp > 0x00401005u && *sp < 0x00E31000u && reinterpret_cast<const uint8_t*>(*sp)[-5] == 0xE8) n += snprintf(out + n, static_cast<size_t>(cap - n), " %08X", *sp);
    }
    out[n] = '\0';
}

static LONG CALLBACK mth_veh(PEXCEPTION_POINTERS ep) {
    const EXCEPTION_RECORD* r = ep->ExceptionRecord;
    CONTEXT* c = ep->ContextRecord;
    DWORD o;
    const uintptr_t addr = r->NumberParameters > 1 ? r->ExceptionInformation[1] : 0;
    if (r->ExceptionCode == EXCEPTION_SINGLE_STEP && t_mth_step_page) {
        if (g_mth_trap_on) VirtualProtect(reinterpret_cast<void*>(t_mth_step_page), 4096, PAGE_READONLY, &o);
        t_mth_step_page = 0;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    if (r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && r->ExceptionInformation[0] == 1 && addr >= MTH_DATA_LO && addr < MTH_DATA_HI && g_mth_use_trap) {
        InterlockedIncrement(&g_mth_trap_hits);
        AcquireSRWLockExclusive(&g_mth_trap_lock);
        int i = 0;
        while (i < g_mth_trap_n && (g_mth_trap[i].eip != c->Eip || g_mth_trap[i].addr != addr)) ++i;
        if (i == g_mth_trap_n && i < 64) { g_mth_trap[i].eip = c->Eip; g_mth_trap[i].addr = static_cast<uint32_t>(addr); ++g_mth_trap_n; }
        ReleaseSRWLockExclusive(&g_mth_trap_lock);
        t_mth_step_page = addr & ~static_cast<uintptr_t>(4095);
        VirtualProtect(reinterpret_cast<void*>(t_mth_step_page), 4096, PAGE_READWRITE, &o);
        c->EFlags |= 0x100; // let this one instruction through, then protect the page again
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    if ((r->ExceptionCode & 0xF0000000u) != 0xC0000000u && r->ExceptionCode != 0xE06D7363u) return EXCEPTION_CONTINUE_SEARCH;
    char b[420];
    mth_callers(reinterpret_cast<const void*>(c->Esp), b, sizeof(b));
    mth_say("FAIL crash: code=%08lX eip=%08lX access=%lu address=%08X %s worker=%d callers:%s", r->ExceptionCode, c->Eip,
            static_cast<unsigned long>(r->NumberParameters ? r->ExceptionInformation[0] : 0), static_cast<unsigned>(addr),
            gh_owns(reinterpret_cast<void*>(addr)) ? "(guard heap: overflow or use after free)" : "", t_mtm_worker ? t_mtm_worker->index : -1, b);
    TerminateProcess(GetCurrentProcess(), 4);
    return EXCEPTION_CONTINUE_SEARCH;
}

// -----------------------------------------------------------------------------
// 4. The engine without the game: streams, people, archived matches
// -----------------------------------------------------------------------------
struct MthFmString { void* v[3]; MthFmString(const char* s) { mth_this<void*>(0x00C62030u, this, s); } ~MthFmString() { mth_this<void>(0x00C50B30u, this); } };
static void mth_end_stream(uint8_t* obj) { mth_this<void>(0x00C5EB20u, obj + 0x48); mth_this<void>(0x00C59410u, obj + 0x48); } // destructor, as at 0x00768733
struct MthFileStream {
    uint8_t obj[0x100];
    bool open_ok;
    MthFileStream(void* folder, const char* name, const char* ext) {
        memset(obj, 0, sizeof(obj));
        mth_this<void*>(0x00C5FE80u, obj, 1);
        MthFmString s(name);
        uint32_t e = 0;
        mth_this<void*>(0x00C58EF0u, &e, ext);
        open_ok = mth_this<bool>(0x00C5FFA0u, obj, folder, static_cast<void*>(&s), static_cast<void*>(&e), reinterpret_cast<void*>(0x014EDB38u), 0);
    }
    ~MthFileStream() { mth_this<void>(0x00C5F600u, obj + 0x48); mth_end_stream(obj); }
};
// The game's output stream with its write function replaced: objects are serialised by the game's own code, we hash the bytes.
struct MthHashStream { uint8_t obj[0x80]; void* vt[41]; uint64_t h; uint32_t n; };
static bool __fastcall mth_hash_write(MthHashStream* s, void*, const void* p, int32_t n) { s->h = mth_fnv(p, static_cast<size_t>(n), s->h); s->n += static_cast<uint32_t>(n); return true; }
static uint64_t mth_hash_object(void* obj) { // obj->vt[1](stream) = write
    MthHashStream s;
    memset(&s, 0, sizeof(s));
    mth_this<void*>(0x00C5FE80u, s.obj, 1);
    void** const own_vt = *reinterpret_cast<void***>(s.obj);
    memcpy(s.vt, own_vt - 1, sizeof(s.vt));
    s.vt[3] = reinterpret_cast<void*>(&mth_hash_write);
    *reinterpret_cast<void***>(s.obj) = s.vt + 1;
    s.h = 1469598103934665603ull;
    const bool ok = reinterpret_cast<bool (__thiscall*)(void*, void*)>((*static_cast<void***>(obj))[1])(obj, s.obj);
    *reinterpret_cast<void***>(s.obj) = own_vt;
    mth_end_stream(s.obj);
    return ok ? s.h ^ (static_cast<uint64_t>(s.n) << 40) : 0;
}
static bool mth_read_object(void* obj, MthFileStream& s) { // (obj + 4)->vt[1](stream) = read
    uint8_t* q = static_cast<uint8_t*>(obj) + 4;
    return reinterpret_cast<bool (__thiscall*)(void*, void*)>((*reinterpret_cast<void***>(q))[1])(q, s.obj);
}
static void mth_delete(void* obj) { if (obj) reinterpret_cast<void (__thiscall*)(void*, int32_t)>((*static_cast<void***>(obj))[0])(obj, 1); }
static void* mth_new_stats() {
    auto* p = static_cast<uint32_t*>(mth_call<void*>(0x00CEF190u, 0xD7Cu));
    mth_this<void*>(0x009171B0u, p);
    p[0] = 0x00EAE860u; p[1] = 0x00EAE854u;
    return p;
}
static uint8_t* mth_new_match() {
    auto* p = static_cast<uint32_t*>(mth_call<void*>(0x00CEF190u, 0xAB3A8u));
    mth_this<void*>(0x00907C10u, p, 0);
    p[0] = 0x0108CB68u; p[1] = 0x0108CB5Cu;
    return reinterpret_cast<uint8_t*>(p);
}

// People. The match core compares PERSON pointers and reads the record id at +0x18, nothing else, so a stand-in is enough.
// To prove it, every other field holds different random garbage in every run, and any other virtual call ends the job.
// The pages are read-only while workers compute.
struct MthPerson { void** vt; uint8_t pad[0x10]; int32_t uid; int32_t rid; int32_t ns; uint8_t tail[0xE0]; };
static_assert(offsetof(MthPerson, rid) == 0x18, "PERSON record id");
static constexpr int MTH_MAX_PEOPLE = 65536;
static MthPerson* g_mth_people = nullptr;
static int        g_mth_n_people = 0, g_mth_ns = 0, g_mth_ns_first = 0;
static void*      g_mth_person_vt[256];
static int32_t __fastcall mth_person_uid(MthPerson* p, void*) { return p->uid; }
static void* __fastcall mth_person_name(MthPerson*, void*, void*) { return nullptr; } // +0x74..0x7C, used while loading
static void mth_person_other() {
    char b[300];
    mth_callers(__builtin_frame_address(0), b, sizeof(b));
    mth_say("FAIL people: unexpected virtual call from %p, callers:%s", __builtin_return_address(0), b);
    TerminateProcess(GetCurrentProcess(), 5);
}
static MthPerson* mth_person(int32_t rid, int32_t uid) {
    if (rid < 0) return nullptr;
    for (int i = g_mth_ns_first; i < g_mth_n_people; ++i) if (g_mth_people[i].rid == rid && g_mth_people[i].ns == g_mth_ns) return &g_mth_people[i];
    if (g_mth_n_people >= MTH_MAX_PEOPLE) return nullptr;
    MthPerson* p = &g_mth_people[g_mth_n_people++];
    static uint64_t noise = 0;
    if (!noise) noise = perf_qpc_now();
    for (size_t i = 0; i + 8 <= sizeof(*p); i += 8) mth_wr<uint64_t>(p, i, mtm_mix(++noise));
    p->vt = g_mth_person_vt; p->rid = rid; p->uid = uid; p->ns = g_mth_ns;
    return p;
}
static void mth_people_readonly(bool on) { DWORD o; VirtualProtect(g_mth_people, sizeof(MthPerson) * MTH_MAX_PEOPLE, on ? PAGE_READONLY : PAGE_READWRITE, &o); }
static bool __cdecl mth_resolve_person(int32_t rid, int32_t uid, void*, void*, void*, void** out) { out[1] = mth_person(rid, uid); return true; }
static void** __cdecl mth_resolve_person_by_index(void** out, int32_t rid) { out[1] = mth_person(rid, -1); out[0] = reinterpret_cast<void*>(0x0108CBD8u); return out; }

static void mth_jump(uintptr_t va, const void* to) {
    uint8_t c[5] = { 0xE9 };
    const int32_t rel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(to) - va - 5u);
    memcpy(c + 1, &rel, 4);
    patch_code_bytes(va, c, 5);
}

static uint8_t g_mth_corpus_dir[0x100]; // engine folder object
static int     g_mth_corpus = 0;

static uint8_t* mth_load(int index) {
    char name[16];
    snprintf(name, sizeof(name), "m%04d", index);
    g_mth_ns_first = g_mth_n_people;
    for (int i = 0; i < g_mth_n_people; ++i) if (g_mth_people[i].ns == g_mth_ns) { g_mth_ns_first = i; break; }
    MthFileStream s(g_mth_corpus_dir, name, ".apm");
    if (!s.open_ok) return nullptr;
    void* recorded = mth_new_stats(); // the archive holds the final statistics first, then the match as it was at kick-off
    uint8_t* m = mth_new_match();
    const bool ok = mth_read_object(recorded, s) && mth_read_object(m, s);
    mth_delete(recorded);
    if (!ok) { mth_delete(m); return nullptr; }
    m[8] = 0; // as after the live setup (0x0062FBCB): not a replay
    return m;
}

static bool mth_boot_engine() {
    static uint8_t app[0x400];
    mth_this<void*>(0x00C50A00u, app + 0x0C);
    *reinterpret_cast<void**>(0x014EDD08u) = app; // APPLICATION: folder code only looks at one flag
    static const struct { uint32_t va; uint8_t out_arg; } lookups[] = { { 0x0062E520u, 0x28 }, { 0x0062E5F0u, 0x1C }, { 0x0062F6F0u, 0x0C }, { 0x0062F780u, 0x0C } };
    for (const auto& l : lookups) { // database lookups: "no such object", success
        const uint8_t c[] = { 0x8B, 0x44, 0x24, l.out_arg, 0xC7, 0x40, 0x04, 0, 0, 0, 0, 0xB0, 0x01, 0xC3 };
        if (!patch_code_bytes(l.va, c, sizeof(c))) return false;
    }
    mth_jump(0x0062E590u, reinterpret_cast<void*>(&mth_resolve_person));
    mth_jump(0x0062F810u, reinterpret_cast<void*>(&mth_resolve_person_by_index));
    for (void*& f : g_mth_person_vt) f = reinterpret_cast<void*>(&mth_person_other);
    g_mth_person_vt[0x10 / 4] = reinterpret_cast<void*>(&mth_person_uid);
    for (int i = 0x74; i <= 0x7C; i += 4) g_mth_person_vt[i / 4] = reinterpret_cast<void*>(&mth_person_name);
    g_mth_people = static_cast<MthPerson*>(VirtualAlloc(nullptr, sizeof(MthPerson) * MTH_MAX_PEOPLE, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));

    mth_call<void>(0x00C67FA0u);                     // folder manager
    mth_call<void>(0x008EE6C0u);                     // registers the data folder
    mth_call<void>(0x0098F010u);                     // match tables
    *reinterpret_cast<uint8_t*>(0x012E3FE7u) = 0;
    uint32_t err = 99;
    mth_this<void*>(0x00C5EA50u, g_mth_corpus_dir, 1);
    mth_this<void*>(0x00C63FA0u, g_mth_corpus_dir, static_cast<void*>(&err), reinterpret_cast<void*>(0x01333644u)); // ...\\data
    { // ...\\data\\mt_corpus
        MthFmString sub("mt_corpus");
        uint8_t* base = g_mth_corpus_dir + 4 + (*reinterpret_cast<int32_t**>(g_mth_corpus_dir + 4))[1];
        reinterpret_cast<void* (__thiscall*)(void*, void*, void*)>((*reinterpret_cast<void***>(base))[4])(base, &err, &sub);
    }
    MthFileStream s(g_mth_corpus_dir, "tactics_man", ".dat"); // preset tactics, filled the way 0x0079F920 does
    uint16_t count = 0;
    int got = 0;
    if (s.open_ok && mth_this<bool>(0x00C59430u, s.obj, static_cast<void*>(&count))) {
        void* const cache = reinterpret_cast<void*>(VA_MTM_PRESET_CACHE);
        mth_this<void>(0x0079F490u, cache, static_cast<int32_t>(count));
        for (; got < count; ++got) {
            auto* t = mth_call<uint8_t*>(0x00C4E070u, 0x494u);
            mth_this<void*>(0x008DEB70u, t);
            if (!mth_this<bool>(0x00C59720u, s.obj, static_cast<void*>(t))) break;
            t[0x38] = 1;
            reinterpret_cast<void (__thiscall*)(void*, void*, int32_t, int32_t)>((*static_cast<void***>(cache))[2])(cache, t, got, 0);
        }
    }
    char path[64];
    for (;; ++g_mth_corpus) {
        snprintf(path, sizeof(path), "data\\mt_corpus\\m%04d.apm", g_mth_corpus);
        if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) break;
    }
    mth_say("INFO engine ready: presets=%d/%d archived_matches=%d", got, count, g_mth_corpus);
    return got > 0 && got == count && g_mth_corpus > 0;
}

// -----------------------------------------------------------------------------
// 5. Fixtures: real queue, real get_next / advance / clear, stand-ins for clubs and teams
// -----------------------------------------------------------------------------
enum MthScenario { MTH_NORMAL, MTH_FIVE_OFF, MTH_HURT_NO_SUBS, MTH_PRESET };

struct MthClub { void** vt; uint8_t pad[0x10]; int32_t uid; uint8_t tail[0x68]; };
struct MthTeam { uint8_t raw[0x80]; };
struct MthFixture {
    uint8_t raw[0xA0];   // what the engine sees: +0x1C and +0x28 teams, +0x3C date, +0x40 kick-off slot
    int  index, corpus;
    bool quick, human, later, fail_once;
    int  people;         // matches with the same number share their players
    MthScenario scenario;
};
struct MthDigest { // one match; compared byte by byte
    uint64_t key, pkm, stats, final_state, rng;
    int32_t  seed_a, seed_b, clock;
    uint32_t flags;
    int16_t  goals[2], men[2], reds, keeper_off, hurt_off, shootout_kicks; // men = on the pitch at the end
    int32_t  warnings;
};
static MthFixture g_mth_fx[MTH_MAX_FIXTURES];
static MthTeam    g_mth_team[MTH_MAX_FIXTURES * 2];
static MthClub    g_mth_club[MTH_MAX_FIXTURES * 2];
static void*      g_mth_club_vt[8];
static MthDigest  g_mth_digest[MTH_MAX_FIXTURES];
static struct {
    uint64_t trace;       // order of all setups and commits with the global random numbers they drew
    int  created, committed, sessions, order_errors, overlap, last_commit;
    bool jitter;
    int  created_at[MTH_MAX_FIXTURES], played_at[MTH_MAX_FIXTURES], committed_at[MTH_MAX_FIXTURES];
    volatile LONG tick;
} g_mth;

static void mth_reset_fixtures(int n) {
    for (int i = 0; i < 8; ++i) g_mth_club_vt[i] = reinterpret_cast<void*>(0x00415890u); // DATABASE_RECORD::get_uid: [this+0x14]
    memset(g_mth_fx, 0, sizeof(g_mth_fx));
    memset(g_mth_team, 0, sizeof(g_mth_team));
    memset(g_mth_club, 0, sizeof(g_mth_club));
    for (int i = 0; i < n; ++i) {
        MthFixture& f = g_mth_fx[i];
        f.index  = i;
        f.corpus = i % g_mth_corpus;
        f.people = i + 1;
        for (int side = 0; side < 2; ++side) {
            MthClub& c = g_mth_club[2 * i + side];
            MthTeam& t = g_mth_team[2 * i + side];
            c.vt = g_mth_club_vt;
            c.uid = 90000000 + 2 * i + side;
            mth_wr<void*>(&t, 0x38, &c);
            mth_wr<void*>(f.raw, 0x1C + 12 * side, &t);
        }
        mth_wr<uint32_t>(f.raw, 0x3C, 214u | (2025u << 16));
        f.raw[0x40] = 5;
    }
}

static bool __fastcall mth_hook_has_session(void*, void*, MthFixture* f) { return f->human; }                       // 0x00668880
static int32_t __fastcall mth_hook_team_status(void*, void*, void*, void*, void*, void*) { return 0; }              // 0x00668210
static bool __fastcall mth_hook_may_presimulate(void*, void*, uint8_t* item) { return !mtm_rd<MthFixture*>(item, 0)->later; } // 0x00767400
static void* __fastcall mth_hook_session_result(void* self, void*, void*) { return self; }                          // 0x00766F50
static void __fastcall mth_hook_add_session(void*, void*, void* result, int32_t) { ++g_mth.sessions; mth_call<void>(0x00C4E060u, result); } // 0x006F7E50

static uint8_t* mth_create(const void* fixture, int32_t seed_a, int32_t seed_b) {
    auto* f = const_cast<MthFixture*>(static_cast<const MthFixture*>(fixture));
    if (g_mtm.active) ++g_mth.overlap;
    if (f->fail_once) { f->fail_once = false; return nullptr; }
    g_mth_ns = f->people;
    uint8_t* m = mth_load(f->corpus);
    if (!m) { mth_say("FAIL corpus: match %d cannot be read", f->corpus); return nullptr; }
    m[0xC] = f->quick;
    mth_wr<int32_t>(m, 0x4CBAC, seed_a);
    mth_wr<int32_t>(m, 0x4CBB0, seed_b);
    if (f->scenario == MTH_HURT_NO_SUBS) for (int t = 0; t < 2; ++t) mtm_rd<uint8_t*>(mtm_rd<uint8_t*>(m, 0xA0 + 4 * t), 0x524)[0xF78] = 0;
    MthDigest& d = g_mth_digest[f->index];
    d.pkm = mth_hash_object(m); // the bytes that 0x00768703 writes into the .pkm
    mth_this<void>(0x008F4530u, m, 0, 0, 1);
    const uint32_t draw = mtm_engine_global_rand(1000u); // the real setup uses the global generator too
    const uint32_t step[5] = { 'P', static_cast<uint32_t>(f->index), static_cast<uint32_t>(seed_a), static_cast<uint32_t>(seed_b), draw };
    g_mth.trace = mth_fnv(step, sizeof(step), g_mth.trace);
    g_mth.created_at[f->index] = InterlockedIncrement(&g_mth.tick);
    ++g_mth.created;
    return m;
}

static void mth_commit(uint8_t* queue, uint8_t* item) {
    auto* f = mtm_rd<MthFixture*>(item, 0);
    auto* m = mtm_rd<uint8_t*>(item, 4);
    if (g_mtm.active) ++g_mth.overlap;
    if (f->index <= g_mth.last_commit) ++g_mth.order_errors;
    g_mth.last_commit = f->index;
    MthDigest& d = g_mth_digest[f->index];
    const MtmSlot& s = g_mtm.slot[g_mtm.cur];
    auto* st = mtm_rd<uint8_t*>(m, 0xA8);
    d.key = s.key; d.seed_a = s.seed_a; d.seed_b = s.seed_b; d.warnings = s.warn_total;
    d.stats       = mth_hash_object(st);
    m[8] = 0; // MATCH::pack() complains about a match that was set up already, and the engine's warning handler is slow
    d.final_state = m[0xC] ? 0 : mth_hash_object(m); // the game never archives quick matches
    d.rng         = mth_fnv(m + 0x4CBB4 + 8, 0x9C4);
    d.clock       = mtm_rd<int32_t>(m, 0xC8);
    d.flags       = mtm_rd<uint32_t>(m, 0xA0C);
    void* score = mtm_rd<void*>(st, 8);
    for (int t = 0; t < 2; ++t) d.goals[t] = *reinterpret_cast<int8_t* (__thiscall*)(void*, int32_t)>((*static_cast<void***>(score))[2])(score, t);
    for (int t = 0; t < 2; ++t) {
        const auto* team = mtm_rd<const uint8_t*>(m, 0xA0 + 4 * t);
        for (int i = 0; i < team[0x67C]; ++i) d.men[t] += mtm_rd<const uint8_t*>(team, 0x5B8 + 4 * i)[0xA7C] == 1; // 2 hurt, 3 replaced, 5 sent off, 8 bench
    }
    const int events = static_cast<int8_t>(st[0xB7C]);
    for (int i = 0; i < events && i < 100; ++i) { // +0x94: { team, shirt, type, ..., clock, minute, ... }
        const uint8_t type = st[0x94 + i * 0x1C + 2];
        d.reds += type == 6; d.keeper_off += type == 6 && st[0x94 + i * 0x1C + 1] == 0; d.hurt_off += type == 5; d.shootout_kicks += type == 7 || type == 8;
    }
    const uint32_t draw = mtm_engine_global_rand(1000u + static_cast<uint32_t>(d.goals[0] + d.goals[1])); // results steer the global generator
    const uint32_t step[4] = { 'C', static_cast<uint32_t>(f->index), draw, static_cast<uint32_t>(d.stats) };
    g_mth.trace = mth_fnv(step, sizeof(step), g_mth.trace);
    g_mth.committed_at[f->index] = InterlockedIncrement(&g_mth.tick);
    ++g_mth.committed;
    mth_delete(m);
    mth_wr<void*>(item, 4, nullptr);
    mth_wr<void*>(item, 8, mth_new_stats());
    mth_this<void>(VA_MTM_ADVANCE, queue);
}

static const MtmEngine kMthEngine = { &mtm_engine_get_next, &mtm_engine_identify, &mth_create, &mth_commit, &mtm_engine_global_rand };

static void mth_jitter() {
    static thread_local uint32_t x = 0;
    if (!x) x = ((static_cast<uint32_t>(perf_qpc_now()) * 2654435761u) ^ GetCurrentThreadId()) | 1u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    switch (x >> 28) {
    case 0: Sleep(1); break;
    case 1: case 2: Sleep(0); break;
    case 3: case 4: for (volatile uint32_t i = x & 0x3FFFu; i; i = i - 1) {} break;
    default: break;
    }
}

static volatile LONG g_mth_preset_calls = 0, g_mth_preset_wrong_thread = 0;
static MtmPresetFn g_mth_real_preset = nullptr;
static uint8_t __fastcall mth_preset_probe(void* self, void*, int32_t id, int32_t version) {
    if (mtm_preset_cached(id, version)) return g_mth_real_preset(self, id, version);
    InterlockedIncrement(&g_mth_preset_calls);
    if (GetCurrentThreadId() != g_main_tid) InterlockedIncrement(&g_mth_preset_wrong_thread);
    return 0x5A; // the files of uncached presets do not exist here
}

static void mth_on_slice(MtmSlot* s) {
    if (g_mth.jitter) mth_jitter();
    if (!s) return;
    const auto* f = mtm_rd<const MthFixture*>(s->item, 0);
    const int32_t clock = mtm_rd<int32_t>(s->match, 0xC8);
    if (!g_mth.played_at[f->index]) g_mth.played_at[f->index] = InterlockedIncrement(&g_mth.tick);
    if (f->scenario == MTH_NORMAL || clock % 1000 || s->match[0xC] || mtm_match_over(s->match)) return; // both slice lengths stop at multiples of 1000
    auto player = [&](int team, int i) { return mtm_rd<void*>(mtm_rd<uint8_t*>(s->match, 0xA0 + 4 * team), 0x5B8 + 4 * i); };
    const int minute_step = clock / 1000;
    if (f->scenario == MTH_FIVE_OFF && minute_step >= 5 && minute_step < 10) mth_this<void>(0x0092F2C0u, player(0, minute_step - 4), 5, -1, 0); // sent off
    if (f->scenario == MTH_HURT_NO_SUBS && (minute_step == 6 || minute_step == 7)) mth_this<void>(0x0092F2C0u, player(1, minute_step - 1), 2, 0x1FF8, 9); // carried off
    if (f->scenario == MTH_PRESET && minute_step == 2) {
        void* tactics = mth_call<void*>(0x00C4E070u, 0x494u);
        mth_this<void*>(0x008DEB70u, tactics);
        if (mth_this<uint8_t>(VA_MTM_PRESET, tactics, 99, 0x1C9) != 0x5A) InterlockedIncrement(&g_mth_preset_wrong_thread);
        mth_delete(tactics);
    }
}

static SIZE_T mth_private_bytes() {
    PROCESS_MEMORY_COUNTERS m = {};
    m.cb = sizeof(m);
    return GetProcessMemoryInfo(GetCurrentProcess(), &m, sizeof(m)) ? m.PagefileUsage : 0;
}
static SIZE_T g_mth_peak = 0; // private bytes right after a Compute phase, when the whole batch is in memory

// diff=1: which globals of this DLL change while the workers compute? (for the audit table; RVAs go to the log)
static struct { uint8_t* live; uint8_t* copy; uint32_t size; } g_mth_sec[8];
static int g_mth_n_sec = 0;
static uint8_t* g_mth_self = nullptr;
static void mth_dll_diff(bool start) {
    if (!g_mth_n_sec) {
        HMODULE self = nullptr;
        GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCSTR>(&mth_dll_diff), &self);
        g_mth_self = reinterpret_cast<uint8_t*>(self);
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(g_mth_self + reinterpret_cast<const IMAGE_DOS_HEADER*>(g_mth_self)->e_lfanew);
        const IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
        for (int i = 0; i < nt->FileHeader.NumberOfSections && g_mth_n_sec < 8; ++i) {
            if (!(sec[i].Characteristics & IMAGE_SCN_MEM_WRITE)) continue;
            auto& s = g_mth_sec[g_mth_n_sec++];
            s.live = g_mth_self + sec[i].VirtualAddress;
            s.size = sec[i].Misc.VirtualSize & ~3u;
            s.copy = static_cast<uint8_t*>(VirtualAlloc(nullptr, s.size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        }
    }
    for (int i = 0; i < g_mth_n_sec; ++i) {
        auto& s = g_mth_sec[i];
        if (start) { memcpy(s.copy, s.live, s.size); continue; }
        for (uint32_t k = 0; k < s.size; k += 4) {
            if (mtm_rd<uint32_t>(s.live, k) == mtm_rd<uint32_t>(s.copy, k)) continue;
            const uint8_t* p = s.live + k;
            if (p >= reinterpret_cast<uint8_t*>(&g_mtm) && p < reinterpret_cast<uint8_t*>(&g_mtm + 1)) continue; // the pool itself
            mth_say("CHANGED %08X %08X->%08X", static_cast<unsigned>(p - g_mth_self), mtm_rd<uint32_t>(s.copy, k), mtm_rd<uint32_t>(s.live, k));
        }
    }
}
static bool g_mth_diff = false;

static void mth_on_phase(MtmState s) {
    if (g_mth_diff && s == MTM_COMMIT) mth_dll_diff(false);
    if (s == MTM_COMMIT) { const SIZE_T b = mth_private_bytes(); if (b > g_mth_peak) g_mth_peak = b; }
    mth_people_readonly(s == MTM_COMPUTE);
    if (g_mth_diff && s == MTM_COMPUTE) mth_dll_diff(true);
    if (g_mth_use_trap && s == MTM_COMPUTE) mth_trap(true);
    if (g_mth_use_trap && s == MTM_COMMIT) mth_trap(false);
}

static uint8_t* mth_queue() { return reinterpret_cast<uint8_t*>(VA_MTM_QUEUE); }

static void mth_begin(int n, int threads, int seed, const int* pick = nullptr, bool background = false) {
    uint8_t* q = mth_queue();
    mth_people_readonly(false);
    mth_this<void>(VA_MTM_CLEAR, q, 0);
    g_mtm_cfg.threads = threads;
    memset(g_mth_digest, 0, sizeof(g_mth_digest));
    const bool jitter = g_mth.jitter;
    memset(&g_mth, 0, sizeof(g_mth));
    g_mth.jitter = jitter;
    g_mth.trace = 1469598103934665603ull;
    g_mth.last_commit = -1;
    g_mth_n_people = g_mth_ns_first = 0;
    mth_this<void>(0x00C4E340u, reinterpret_cast<void*>(VA_MTM_GLOBAL_RANDOM), (seed * 31 + 7) % MTM_SEED_LIMIT, seed % MTM_SEED_LIMIT);
    for (int i = 0; i < n; ++i) mth_this<void>(0x00767340u, q, static_cast<void*>(&g_mth_fx[pick ? pick[i] : i]));
    *reinterpret_cast<uint8_t*>(VA_MTM_GAME + 0x90u) = background ? 0 : 1;
    q[0x1A] = background;
    q[0x1C] = 1;
}
static bool mth_done() { const uint8_t* q = mth_queue(); return mtm_rd<int16_t>(q, 0x18) >= mtm_rd<int16_t>(q, 0x10); }

// Calls process() until the slot is finished. Returns milliseconds, or a negative number after the time limit.
static double mth_finish(int limit_s, uint8_t* live = nullptr) {
    const uint64_t t0 = perf_qpc_now();
    while (!mth_done()) {
        const int32_t wait = mth_this<int32_t>(VA_MTM_PROCESS, mth_queue());
        if (live && !mtm_match_over(live)) { // the player's own match runs on the main thread at the same time
            MtmFpuScope fpu;
            mth_this<int32_t>(VA_MTM_PLAY, live, 5, -1, -1, -1, mtm_rd<int32_t>(live, 0xC8) + 100);
        } else if (wait) Sleep(1);
        if (perf_qpc_ms(perf_qpc_now() - t0) > limit_s * 1000.0) { mtm_log_state("harness time limit"); return -1.0; }
    }
    return perf_qpc_ms(perf_qpc_now() - t0);
}

static uint64_t mth_total(int n) { // everything that must not depend on threads
    uint64_t h = mth_fnv(g_mth_digest, sizeof(MthDigest) * static_cast<size_t>(n));
    h = mth_fnv(&g_mth.trace, 8, h);
    return mth_fnv(reinterpret_cast<const uint8_t*>(VA_MTM_GLOBAL_RANDOM) + 8, 0x9C4, h);
}
static int mth_warnings(int n) { int w = 0; for (int i = 0; i < n; ++i) w += g_mth_digest[i].warnings; return w; }
static bool mth_clean() { return !g_mth.order_errors && !g_mth.overlap && !g_mtm.active; }

// -----------------------------------------------------------------------------
// 6. Jobs
// -----------------------------------------------------------------------------
// Gate 1: `rounds` runs of the same slot with `threads` threads and random pauses; writes per-match checksums for the runner.
static void mth_job_golden() {
    const int n = mth_int("matches", 40), threads = mth_int("threads", 1), rounds = mth_int("rounds", 1), quick = mth_int("quick", 0);
    mth_reset_fixtures(n);
    for (int i = 0; i < n; ++i) { g_mth_fx[i].corpus = (i + mth_int("first", 0)) % g_mth_corpus; g_mth_fx[i].quick = i < quick; }
    g_mth.jitter = mth_int("jitter", 1) != 0;
    static MthDigest first[MTH_MAX_FIXTURES];
    uint64_t total = 0;
    int same = 0, warnings = 0;
    bool clean = true;
    for (int r = 0; r < rounds; ++r) {
        mth_begin(n, threads, mth_int("seed", 2025));
        const double ms = mth_finish(300);
        if (ms < 0) { MTH_CHECK(false, "golden: time limit, threads=%d round=%d", threads, r); return; }
        clean = clean && mth_clean() && g_mth.committed == n;
        warnings += mth_warnings(n);
        const uint64_t t = mth_total(n);
        if (r == 0) { total = t; memcpy(first, g_mth_digest, sizeof(first)); }
        same += t == total && !memcmp(first, g_mth_digest, sizeof(MthDigest) * static_cast<size_t>(n));
        mth_say("INFO round=%d threads=%d matches=%d wall=%.0fms total=%016llX memory=%.0fMB", r, threads, n, ms, t, static_cast<double>(mth_private_bytes()) / 1048576.0);
    }
    int goals = 0, reds = 0, hurt = 0, kicks = 0, extra = 0;
    for (int i = 0; i < n; ++i) {
        const MthDigest& d = first[i];
        goals += d.goals[0] + d.goals[1]; reds += d.reds; hurt += d.hurt_off; kicks += d.shootout_kicks; extra += d.clock > 40000;
        mth_say("MATCH %03d %016llX seed=%d,%d %d-%d pkm=%016llX stats=%016llX final=%016llX rng=%016llX clock=%d flags=%08X", i, d.key, d.seed_a, d.seed_b,
                d.goals[0], d.goals[1], d.pkm, d.stats, d.final_state, d.rng, d.clock, d.flags);
    }
    mth_say("TOTAL %016llX", total);
    mth_say("INFO memory with a whole batch played: peak %.0f MB", static_cast<double>(g_mth_peak) / 1048576.0);
    MTH_CHECK(same == rounds && clean && !warnings, "golden threads=%d: %d/%d rounds identical, %d matches (goals=%d reds=%d injuries=%d extra_time=%d shootout_kicks=%d), order/barrier %s, engine warnings=%d",
              threads, same, rounds, n, goals, reds, hurt, extra, kicks, clean ? "ok" : "BROKEN", warnings);
}

// Gate 2, match events. Searches cup matches for a penalty shoot-out and for a goalkeeper who is sent off, then plays
// these again together with forced sendings-off and injuries on one thread and on `threads` threads.
static void mth_job_rules() {
    const int threads = mth_int("threads", 8);
    enum { TRIES = 32, FORCED = 5 };
    static const MthScenario forced[FORCED] = { MTH_FIVE_OFF, MTH_HURT_NO_SUBS, MTH_HURT_NO_SUBS, MTH_PRESET, MTH_PRESET };
    int cup[256], n_cup = 0;
    for (int i = 0; i < g_mth_corpus && n_cup < 256; ++i) { // +0x4C: bit 0 extra time, bit 1 penalties
        g_mth_ns = 1;
        g_mth_n_people = g_mth_ns_first = 0;
        uint8_t* m = mth_load(i);
        if (m && (m[0x4C] & 3) == 3) cup[n_cup++] = i;
        mth_delete(m);
    }
    MTH_CHECK(n_cup > 0, "rules: %d of %d archived matches allow extra time and penalties", n_cup, g_mth_corpus);
    if (!n_cup) return;
    auto setup = [&] {
        mth_reset_fixtures(TRIES + FORCED);
        for (int i = 0; i < TRIES; ++i) g_mth_fx[i].corpus = cup[i % n_cup];
        for (int i = 0; i < FORCED; ++i) g_mth_fx[TRIES + i].scenario = forced[i];
    };
    bool shootout = false, keeper = false;
    for (int seed = mth_int("seed", 71), round = 0; round < 6 && !(shootout && keeper); ++round, ++seed) {
        setup();
        g_mth.jitter = false;
        mth_begin(TRIES, 16, seed);
        if (mth_finish(120) < 0) { MTH_CHECK(false, "rules: time limit during the search"); return; }
        int pick[TRIES + FORCED], n = 0, kicks = 0, keepers = 0, extra = 0;
        for (int i = 0; i < TRIES; ++i) {
            const MthDigest& d = g_mth_digest[i];
            const bool a = !shootout && d.shootout_kicks && kicks < 1, b = !keeper && d.keeper_off && keepers < 1, c = d.clock > 40000 && !d.shootout_kicks && extra < 1;
            kicks += a; keepers += b; extra += c;
            if (a || b || c) pick[n++] = i;
        }
        mth_say("INFO rules: seed=%d, 32 cup matches: shoot-out %s, goalkeeper sent off %s", seed, kicks ? "found" : "-", keepers ? "found" : "-");
        if (!kicks && !keepers) continue;
        for (int i = 0; i < FORCED; ++i) pick[n++] = TRIES + i;
        static MthDigest ref[MTH_MAX_FIXTURES];
        uint64_t total[2];
        bool clean = true;
        for (int pass = 0; pass < 2; ++pass) { // the same matches with the same random numbers
            setup();
            g_mth.jitter = pass == 1;
            mth_begin(n, pass ? threads : 1, seed, pick);
            if (mth_finish(120) < 0) { MTH_CHECK(false, "rules: time limit"); return; }
            clean = clean && mth_clean() && g_mth.committed == n;
            total[pass] = mth_total(TRIES + FORCED);
            if (!pass) memcpy(ref, g_mth_digest, sizeof(ref));
        }
        MTH_CHECK(total[0] == total[1] && !memcmp(ref, g_mth_digest, sizeof(ref)) && clean, "rules: %d special matches identical on 1 and %d threads, order/barrier %s, engine warnings=%d",
                  n, threads, clean ? "ok" : "BROKEN", mth_warnings(TRIES + FORCED));
        for (int i = 0; i < n - FORCED; ++i) {
            const MthDigest& d = ref[pick[i]];
            if (d.shootout_kicks) { shootout = true; MTH_CHECK(d.shootout_kicks >= 5 && d.clock > 45000, "rules: extra time and a shoot-out of %d kicks, score=%d-%d clock=%d", d.shootout_kicks, d.goals[0], d.goals[1], d.clock); }
            if (d.keeper_off) { keeper = true; MTH_CHECK(d.clock > 30000 && d.clock < 60000, "rules: goalkeeper sent off, match played to the end: reds=%d score=%d-%d clock=%d", d.reds, d.goals[0], d.goals[1], d.clock); }
        }
        const MthDigest* f = ref + TRIES;
        MTH_CHECK(f[0].reds >= 5 && f[0].men[0] < 7, "rules: fewer than 7 players: reds=%d men=%d v %d score=%d-%d clock=%d", f[0].reds, f[0].men[0], f[0].men[1], f[0].goals[0], f[0].goals[1], f[0].clock);
        MTH_CHECK(f[1].hurt_off >= 2 && f[1].men[1] <= 9 && f[2].hurt_off >= 2 && f[2].men[1] <= 9, "rules: two injuries without substitutes left: hurt=%d,%d men=%d,%d clock=%d,%d",
                  f[1].hurt_off, f[2].hurt_off, f[1].men[1], f[2].men[1], f[1].clock, f[2].clock);
        MTH_CHECK(g_mth_preset_calls >= 4 && !g_mth_preset_wrong_thread, "rules: %ld uncached tactic presets requested during Compute, all served by the main thread", g_mth_preset_calls);
    }
    MTH_CHECK(shootout && keeper, "rules: both rare events were found and replayed");
}

// Gate 2, batch building: what goes into one batch, what waits, and what happens around it.
static void mth_job_slots() {
    const int threads = mth_int("threads", 8);
    static MthDigest ref[MTH_MAX_FIXTURES];
    auto two_passes = [&](const char* name, int n, int expect_committed, void (*setup)(), uint8_t* (*live)(), bool order = true) {
        uint64_t total[2] = {}, live_rng[2] = {};
        bool ok = true;
        for (int pass = 0; pass < 2; ++pass) {
            setup();
            g_mth.jitter = pass == 1;
            mth_begin(n, pass ? threads : 1, 404);
            uint8_t* l = live ? live() : nullptr;
            ok = ok && mth_finish(120, l) >= 0 && (mth_clean() || !order) && g_mth.committed == expect_committed;
            while (l && !mtm_match_over(l)) { MtmFpuScope fpu; mth_this<int32_t>(VA_MTM_PLAY, l, 5, -1, -1, -1, -1); }
            if (l) { live_rng[pass] = mth_fnv(l + 0x4CBB4 + 8, 0x9C4) ^ mth_hash_object(mtm_rd<void*>(l, 0xA8)); mth_delete(l); }
            total[pass] = mth_total(n);
            if (!pass) memcpy(ref, g_mth_digest, sizeof(ref));
        }
        ok = ok && total[0] == total[1] && live_rng[0] == live_rng[1] && !memcmp(ref, g_mth_digest, sizeof(ref));
        MTH_CHECK(ok, "slots: %s: 1 and %d threads identical, committed=%d sessions=%d", name, threads, g_mth.committed, g_mth.sessions);
        return ok;
    };

    // The player's own match in the middle of 40 others; it is played on the main thread while the workers compute.
    two_passes("player's match + 40 background matches", 41, 40, [] {
        mth_reset_fixtures(41);
        for (int i = 0; i < 41; ++i) g_mth_fx[i].quick = i % 5 != 0;
        g_mth_fx[20].human = true;
    }, [] {
        g_mth_ns = 999;
        uint8_t* m = mth_load(3);
        mth_wr<int32_t>(m, 0x4CBAC, 11); mth_wr<int32_t>(m, 0x4CBB0, 4711);
        mth_this<void>(0x008F4530u, m, 0, 0, 1);
        return m;
    });
    MTH_CHECK(g_mth.sessions == 1 && !g_mth.created_at[20] && !ref[20].clock, "slots: the player's own match never entered the pool");

    two_passes("slot with a single match", 1, 1, [] { mth_reset_fixtures(1); }, nullptr);

    // 0-1 ordinary | 2 reserves of club 0 | 3 B team, 4 its parent club | 5 national side sharing all its players with club match 6
    {
        const MtmTotals before = g_mtm.all;
        two_passes("shared club, B team + parent, national side + club", 8, 8, [] {
            mth_reset_fixtures(8);
            for (int i = 0; i < 8; ++i) g_mth_fx[i].quick = true;
            mth_wr<void*>(&g_mth_team[4], 0x38, &g_mth_club[0]);
            mth_wr<uint8_t>(&g_mth_team[4], 0x3C, 9);
            g_mth_club[6].uid = kGlobalBTeamLinks[0].b_club_uid;
            g_mth_club[9].uid = kGlobalBTeamLinks[0].parent_club_uid;
            for (int side = 0; side < 2; ++side) mth_wr<uint8_t>(&g_mth_team[10 + side], 0x40, 1);
            g_mth_fx[6].corpus = g_mth_fx[5].corpus;
            g_mth_fx[6].people = g_mth_fx[5].people;
        }, nullptr);
        const MtmTotals& a = g_mtm.all;
        const auto& g = g_mth;
        MTH_CHECK(a.club_cuts - before.club_cuts == 4 && a.player_cuts - before.player_cuts == 2 && a.alone - before.alone == 2 && a.batches - before.batches == 10,
                  "slots: per pass 2 club cuts, 1 player cut, 1 match alone, 5 batches (two passes: %u/%u/%u/%u)", a.club_cuts - before.club_cuts, a.player_cuts - before.player_cuts,
                  a.alone - before.alone, a.batches - before.batches);
        MTH_CHECK(g.created_at[2] > g.committed_at[0] && g.created_at[4] > g.committed_at[3] && g.played_at[6] > g.committed_at[5] && g.committed_at[7] > g.committed_at[6],
                  "slots: a conflicting match is set up or played only after the other one is stored");
    }

    two_passes("match without a club + failed allocation", 6, 6, [] {
        mth_reset_fixtures(6);
        for (int i = 0; i < 6; ++i) g_mth_fx[i].quick = true;
        mth_wr<void*>(&g_mth_team[5], 0x38, nullptr);
        g_mth_fx[4].fail_once = true;
    }, nullptr);

    // Leaving the game (or loading another one) while matches are being played.
    {
        mth_reset_fixtures(24);
        g_mth.jitter = false;
        mth_begin(24, threads, 5);
        while (g_mtm.state != MTM_COMPUTE) mth_this<int32_t>(VA_MTM_PROCESS, mth_queue());
        Sleep(120);
        const uint64_t t0 = perf_qpc_now();
        mth_this<void>(VA_MTM_CLEAR, mth_queue(), 1);
        const double ms = perf_qpc_ms(perf_qpc_now() - t0);
        MTH_CHECK(ms < 1000.0 && !g_mtm.n_workers && g_mtm.state == MTM_IDLE && !g_mtm.active && !mtm_rd<int16_t>(mth_queue(), 0x10) && !g_mth.committed,
                  "slots: queue cleared during Compute in %.0f ms, threads stopped, nothing stored", ms);
    }

    // Background pre-simulation: skips what may not be simulated early, respects the pause flag, continues after "Continue".
    {
        mth_reset_fixtures(12);
        for (int i = 0; i < 12; ++i) { g_mth_fx[i].quick = true; g_mth_fx[i].later = i % 4 == 3; }
        mth_begin(12, threads, 6, nullptr, true);
        uint8_t* q = mth_queue();
        q[0x1D] = 1;
        for (int i = 0; i < 20; ++i) if (mth_this<int32_t>(VA_MTM_PROCESS, q)) Sleep(1);
        const int paused = g_mth.created;
        q[0x1D] = 0;
        for (int i = 0; i < 2000 && !q[0x1B]; ++i) if (mth_this<int32_t>(VA_MTM_PROCESS, q)) Sleep(1); // the game's scheduler waits as asked
        const int early = g_mth.committed;
        *reinterpret_cast<uint8_t*>(VA_MTM_GAME + 0x90u) = 1;
        q[0x1A] = 0;
        const double ms = mth_finish(20);
        MTH_CHECK(!paused && early == 9 && ms >= 0 && g_mth.committed == 12 && !g_mth.overlap, "slots: background mode: paused=%d early=%d total=%d", paused, early, g_mth.committed);
    }
}

// Gate 3: many matches on many threads under the guard-page heap and with the game's global data write-protected.
// The runner compares the totals with the same job on the normal heap.
static void mth_job_stress() {
    const int slots = mth_int("slots", 4), n = mth_int("matches", 128), full = mth_int("full", 24), threads = mth_int("threads", 8);
    g_mth_use_trap = mth_int("trap", 1) != 0;
    g_mth_diff = mth_int("diff", 0) != 0;
    g_mth.jitter = !g_mth_diff;
    int played = 0, warnings = 0;
    bool clean = true;
    for (int r = 0; r < slots; ++r) {
        mth_reset_fixtures(n);
        for (int i = 0; i < n; ++i) { g_mth_fx[i].corpus = (i * 7 + r * 31) % g_mth_corpus; g_mth_fx[i].quick = i % (n / full) != 0; }
        mth_begin(n, threads, 9000 + r);
        const double ms = mth_finish(240);
        if (ms < 0) { MTH_CHECK(false, "stress: time limit in slot %d (deadlock?)", r); return; }
        clean = clean && mth_clean() && g_mth.committed == n;
        played += g_mth.committed; warnings += mth_warnings(n);
        mth_say("TOTAL %016llX", mth_total(n));
        mth_say("INFO slot=%d wall=%.0fms heap_allocs=%ld heap_live=%ld memory=%.0fMB", r, ms, g_gh_allocs, g_gh_live, static_cast<double>(mth_private_bytes()) / 1048576.0);
    }
    for (int i = 0; i < g_mth_trap_n; ++i) mth_say("FAIL write to game data: eip=%08X address=%08X", g_mth_trap[i].eip, g_mth_trap[i].addr);
    MTH_CHECK(clean && !warnings && !g_mth_trap_hits && !g_gh_errors, "stress: %d matches on %d threads, heap=%s: heap errors=%ld, writes to game data=%ld, engine warnings=%d, deadlocks=0, order/barrier %s",
              played, threads, g_gh_base ? "guard pages" : "normal", g_gh_errors, g_mth_trap_hits, warnings, clean ? "ok" : "BROKEN");
}

// Do the detectors work? A damaged and a freed block for the guard heap; for the data trap the three counters are put back.
static void mth_job_trapcheck() {
    if (g_gh_base) {
        auto* p = static_cast<uint8_t*>(mth_call<void*>(0x00C4E070u, 10u)); // the game's operator new
        MEMORY_BASIC_INFORMATION after = {}, freed = {};
        VirtualQuery(p + 16, &after, sizeof(after));
        p[10] = 1;
        g_gh_quiet = true;
        mth_call<void>(0x00C4E060u, p); // operator delete
        g_gh_quiet = false;
        VirtualQuery(p, &freed, sizeof(freed));
        const LONG found = InterlockedExchange(&g_gh_errors, 0);
        MTH_CHECK(found == 1 && after.State == MEM_RESERVE && freed.State == MEM_RESERVE, "negative test: guard heap sees a byte written past a block (%ld report), the next page and the freed block are unmapped", found);
    }
    for (const MtmPatch& p : kMtmDeadCounters) patch_code_bytes(p.va, p.old, p.len);
    g_mth_use_trap = true;
    mth_reset_fixtures(4);
    mth_begin(4, 4, 1);
    const double ms = mth_finish(60);
    int seen = 0;
    for (uint32_t want : { 0x01333638u, 0x0133363Cu, 0x01333698u }) for (int i = 0; i < g_mth_trap_n; ++i) if (g_mth_trap[i].addr == want) { ++seen; break; }
    MTH_CHECK(ms >= 0 && seen == 3, "negative test: with the counters restored the trap reports %ld writes and finds %d of 3 known addresses", g_mth_trap_hits, seen);
}

// Would the golden test notice shared state? All matches draw from one generator.
static uint8_t g_mth_shared_rng[0xA00];
static uint32_t __fastcall mth_shared_rand(void*, void*, uint32_t n) { return mth_this<uint32_t>(0x00C4E150u, g_mth_shared_rng, n); }
static void mth_job_shared_rng() {
    uint64_t total[3];
    memset(g_mth_shared_rng, 0, sizeof(g_mth_shared_rng));
    for (int pass = 0; pass < 3; ++pass) {
        mth_reset_fixtures(12);
        for (int i = 0; i < 12; ++i) g_mth_fx[i].quick = i % 3 != 0;
        g_mth.jitter = pass == 2;
        mth_begin(12, pass == 2 ? 4 : 1, 77);
        mth_this<void>(0x00C4E2F0u, g_mth_shared_rng, 12345u);
        if (!pass) mth_jump(0x00C4E1F0u, reinterpret_cast<void*>(&mth_shared_rand));
        if (mth_finish(120) < 0) { MTH_CHECK(false, "negative test: time limit"); return; }
        total[pass] = mth_total(12);
    }
    MTH_CHECK(total[0] == total[1] && total[1] != total[2], "negative test: one shared generator: 1 thread repeats itself, 4 threads differ (%s)", total[1] != total[2] ? "detected" : "NOT DETECTED");
}

// Do workers give everything back when they end? (mimalloc thread heaps, CRT thread data, handles)
static void mth_job_leak() {
    const int cycles = mth_int("cycles", 60), threads = mth_int("threads", 8), stop = mth_int("stop", 1);
    SIZE_T base = 0, last = 0;
    DWORD handles0 = 0, handles1 = 0;
    for (int c = 0; c < cycles; ++c) {
        mth_reset_fixtures(16);
        for (int i = 0; i < 16; ++i) g_mth_fx[i].quick = true;
        mth_begin(16, threads, c);
        if (mth_finish(60) < 0) { MTH_CHECK(false, "threads: time limit in cycle %d", c); return; }
        mth_this<void>(VA_MTM_CLEAR, mth_queue(), stop);
        if (c % 10 == 9) mth_say("INFO cycle=%d memory=%.1fMB", c + 1, static_cast<double>(mth_private_bytes()) / 1048576.0);
        if (c == cycles / 3) { base = mth_private_bytes(); GetProcessHandleCount(GetCurrentProcess(), &handles0); }
    }
    last = mth_private_bytes();
    GetProcessHandleCount(GetCurrentProcess(), &handles1);
    const double grown = (static_cast<double>(last) - static_cast<double>(base)) / 1048576.0;
    MTH_CHECK(grown < 4.0 && handles1 <= handles0 + 2 && !g_mem_foreign, "threads: %d start/stop cycles of %d workers: memory %+.1f MB, handles %lu -> %lu, blocks not owned by the allocator=%ld",
              cycles, threads, grown, handles0, handles1, g_mem_foreign);
}

// The switch in fm2006_speedup.ini: expect=0 is the shipped file, expect=N has mt_match_sim=1 and mt_match_threads=N.
static bool g_mth_by_ini = false; // the pool was installed by DllMain, not by the harness
static void mth_job_config() {
    const int expect = mth_int("expect", 0);
    if (!expect) {
        MTH_CHECK(!g_mth_by_ini && !g_mtm_cfg.enabled, "config: with the shipped ini nothing of the pool is installed");
        auto* const native_on = reinterpret_cast<uint8_t*>(VA_MTM_THREADING_ON);
        SYSTEM_INFO si;
        GetSystemInfo(&si);
        g_mtm_cfg.threads = 0;
        *native_on = 1;
        const int automatic = mtm_thread_count();
        *native_on = 0;
        MTH_CHECK(automatic == mtm_clamp_threads(static_cast<int>(si.dwNumberOfProcessors)) && mtm_thread_count() == 1,
                  "config: mt_match_threads=0 gives %d threads here, and 1 when threading is off in the game's own settings", automatic);
        return;
    }
    const bool lazy = !g_mtm.attention && !g_mtm.n_workers;
    MTH_CHECK(g_mth_by_ini && g_mtm_cfg.enabled && g_mtm_cfg.threads == expect && lazy, "config: mt_match_sim=1, mt_match_threads=%d taken from the ini, no thread created before the first batch", g_mtm_cfg.threads);
    mth_reset_fixtures(20);
    for (int i = 0; i < 20; ++i) g_mth_fx[i].quick = true;
    mth_begin(20, g_mtm_cfg.threads, 3);
    const double ms = mth_finish(30);
    MTH_CHECK(ms >= 0 && mth_clean() && g_mth.committed == 20 && g_mtm.n_workers == expect, "config: first slot played with %d threads", g_mtm.n_workers);
}

static void mth_install_engine() {
    mth_jump(0x00668880u, reinterpret_cast<void*>(&mth_hook_has_session));
    mth_jump(0x00668210u, reinterpret_cast<void*>(&mth_hook_team_status));
    mth_jump(0x00767400u, reinterpret_cast<void*>(&mth_hook_may_presimulate));
    mth_jump(0x00766F50u, reinterpret_cast<void*>(&mth_hook_session_result));
    mth_jump(0x006F7E50u, reinterpret_cast<void*>(&mth_hook_add_session));
    g_mth_real_preset = g_mtm_orig_preset;
    g_mtm_orig_preset = reinterpret_cast<MtmPresetFn>(&mth_preset_probe);
    g_mtm_engine     = &kMthEngine;
    g_mtm_test_slice = &mth_on_slice;
    g_mtm_test_phase = &mth_on_phase;
}

static int WINAPI mth_main(HINSTANCE, HINSTANCE, LPSTR, int) {
    AddVectoredExceptionHandler(1, &mth_veh);
    char job[32] = "";
    mth_arg("job", job, sizeof(job));
    g_mth_by_ini = g_mtm_installed;
    if (!(g_mtm_installed || mtm_install(true)) || !mth_boot_engine()) {
        mth_say("FAIL harness: the engine could not be started (pool installed=%d)", g_mtm_installed);
        ExitProcess(2);
    }
    mth_install_engine();
    g_gh_fill = 0xCD;
    static const struct { const char* name; void (*run)(); } jobs[] = {
        { "golden", &mth_job_golden }, { "rules", &mth_job_rules }, { "slots", &mth_job_slots }, { "stress", &mth_job_stress },
        { "trapcheck", &mth_job_trapcheck }, { "shared_rng", &mth_job_shared_rng }, { "leak", &mth_job_leak }, { "config", &mth_job_config },
    };
    bool found = false;
    for (const auto& j : jobs) if (!strcmp(job, j.name)) { found = true; j.run(); }
    if (!found) { mth_say("FAIL harness: unknown job '%s'", job); ExitProcess(2); }
    mth_this<void>(VA_MTM_CLEAR, mth_queue(), 1);
    mth_say("DONE failures=%d heap_errors=%ld", g_mth_failures, g_gh_errors);
    CloseHandle(g_mth_out);
    TerminateProcess(GetCurrentProcess(), g_mth_failures || g_gh_errors ? 1 : 0);
    return 0;
}

// Called first thing in DllMain. False = normal game start.
static bool mth_requested() {
    char out[MAX_PATH];
    const DWORD n = GetEnvironmentVariableA("FM2006_MT_HARNESS", g_mth_args, sizeof(g_mth_args));
    if (n == 0 || n >= sizeof(g_mth_args) || !is_fm2006_602_host() || !mth_arg("out", out, sizeof(out))) return false;
    g_mth_out = CreateFileA(out, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, 0, nullptr);
    return g_mth_out != INVALID_HANDLE_VALUE;
}
// heap=guard: replaces mimalloc before the game's C runtime makes its first allocation.
static bool mth_guard_heap() {
    char v[8] = "";
    return mth_arg("heap", v, sizeof(v)) && !strcmp(v, "guard") && gh_install();
}
static void mth_take_over() {
    static const uint8_t call_winmain[5] = { 0xE8, 0xCB, 0xA9, 0xEE, 0xFF };
    if (!verify_bytes(0x00D80000u, call_winmain, sizeof(call_winmain))) return;
    const int32_t rel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(&mth_main) - 0x00D80005u);
    patch_code_bytes(0x00D80001u, reinterpret_cast<const uint8_t*>(&rel), 4);
}

// -----------------------------------------------------------------------------
// 7. Exports for run_x86_tests.exe (they run there, not in the game)
// -----------------------------------------------------------------------------
#ifndef MTH_SHIM
static uint32_t mth_unzip(const uint8_t* src, uint32_t n, uint8_t* dst, uint32_t cap) {
    z_stream z;
    memset(&z, 0, sizeof(z));
    if (inflateInit(&z) != Z_OK) return 0;
    z.next_in = const_cast<Bytef*>(src); z.avail_in = n;
    z.next_out = dst; z.avail_out = cap;
    const int rc = inflate(&z, Z_FINISH);
    const uint32_t out = static_cast<uint32_t>(z.total_out);
    inflateEnd(&z);
    return rc == Z_STREAM_END ? out : 0;
}

static bool mth_write_file(const wchar_t* path, const void* p, uint32_t n) {
    HANDLE h = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD w = 0;
    const bool ok = WriteFile(h, p, n, &w, nullptr) && w == n;
    CloseHandle(h);
    return ok;
}

// Save archive entry: name, "00 00", u32 4, ".ext" in UTF-16, "00 00", u32 packed size, zlib data. Read only.
static constexpr uint32_t MTH_RAW = 24u << 20; // the preset file is ~5 MB unpacked
static void mth_extract(const wchar_t* save, const wchar_t* corpus_dir, uint8_t* raw, uint64_t* seen, int& have, int want, bool& tactics) {
    HANDLE f = CreateFileW(save, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;
    const uint32_t size = GetFileSize(f, nullptr);
    HANDLE map = CreateFileMappingW(f, nullptr, PAGE_READONLY, 0, 0, nullptr);
    const auto* d = map ? static_cast<const uint8_t*>(MapViewOfFile(map, FILE_MAP_READ, 0, 0, 0)) : nullptr;
    static const uint8_t apm[8] = { '.', 0, 'a', 0, 'p', 0, 'm', 0 }, dat[8] = { '.', 0, 'd', 0, 'a', 0, 't', 0 };
    wchar_t path[MAX_PATH];
    for (uint32_t k = 64; d && k + 64 < size && have < want; ++k) {
        const auto* hit = static_cast<const uint8_t*>(memchr(d + k, '.', size - 64 - k));
        if (!hit) break;
        k = static_cast<uint32_t>(hit - d);
        if (mtm_rd<uint32_t>(hit, 0) != 0x0061002Eu && mtm_rd<uint32_t>(hit, 0) != 0x0064002Eu) continue;
        if (mtm_rd<uint32_t>(hit - 4, 0) != 4u) continue;
        const uint32_t packed = mtm_rd<uint32_t>(hit, 10);
        if (packed > size - 64 - k) continue;
        if (!memcmp(hit, apm, 8)) {
            const uint32_t n = mth_unzip(hit + 14, packed, raw, MTH_RAW);
            const uint64_t h = n ? mth_fnv(raw, n) : 0;
            bool known = !n;
            for (int i = 0; i < have && !known; ++i) known = seen[i] == h;
            if (known) continue;
            _snwprintf(path, MAX_PATH - 1, L"%ls\\m%04d.apm", corpus_dir, have);
            if (mth_write_file(path, raw, n)) seen[have++] = h;
        } else if (!tactics && !memcmp(hit, dat, 8) && !memcmp(hit - 4 - 2 - 22, L"tactics_man", 22)) {
            const uint32_t n = mth_unzip(hit + 14, packed, raw, MTH_RAW);
            _snwprintf(path, MAX_PATH - 1, L"%ls\\tactics_man.dat", corpus_dir);
            tactics = n && mth_write_file(path, raw, n);
        }
    }
    if (d) UnmapViewOfFile(d);
    if (map) CloseHandle(map);
    CloseHandle(f);
}

// Builds the test folder. Returns the number of archived matches, 0 = no saves, < 0 = something is missing.
extern "C" __declspec(dllexport) int __cdecl fm2006_mth_stage(const wchar_t* game_dir, const wchar_t* dll_path, const wchar_t* saves_dir, const wchar_t* stage, int want) {
    wchar_t a[MAX_PATH], b[MAX_PATH], corpus[MAX_PATH];
    auto sub = [&](wchar_t* out, const wchar_t* dir, const wchar_t* name) { _snwprintf(out, MAX_PATH - 1, L"%ls\\%ls", dir, name); out[MAX_PATH - 1] = 0; return out; };
    CreateDirectoryW(stage, nullptr);
    CreateDirectoryW(sub(a, stage, L"data"), nullptr);
    CreateDirectoryW(sub(a, stage, L"data\\tables"), nullptr);
    CreateDirectoryW(sub(corpus, stage, L"data\\mt_corpus"), nullptr);
    if (!CopyFileW(sub(a, game_dir, L"fm2006_2024.exe"), sub(b, stage, L"fm2006_2024.exe"), FALSE)) return -1;
    if (!CopyFileW(dll_path, sub(b, stage, L"fm2006_speedup.dll"), FALSE)) return -2;
    CopyFileW(sub(a, game_dir, L"dbghelp.dll"), sub(b, stage, L"dbghelp.dll"), FALSE);
    CopyFileW(sub(a, game_dir, L"fm2006_speedup.ini"), sub(b, stage, L"fm2006_speedup.ini"), FALSE);
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(sub(a, game_dir, L"data\\tables\\*"), &fd);
    if (h == INVALID_HANDLE_VALUE) return -3;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        _snwprintf(a, MAX_PATH - 1, L"%ls\\data\\tables\\%ls", game_dir, fd.cFileName);
        _snwprintf(b, MAX_PATH - 1, L"%ls\\data\\tables\\%ls", stage, fd.cFileName);
        if (!CopyFileW(a, b, FALSE)) { FindClose(h); return -4; }
    } while (FindNextFileW(h, &fd));
    FindClose(h);

    struct Save { wchar_t name[120]; uint32_t size; };
    static Save saves[512];
    static uint64_t seen[1024];
    int n = 0, have = 0;
    bool tactics = false;
    h = FindFirstFileW(sub(a, saves_dir, L"*.fm"), &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        if (n == 512 || fd.nFileSizeHigh || fd.nFileSizeLow < 100000u || fd.nFileSizeLow > (300u << 20) || wcslen(fd.cFileName) >= 120) continue;
        wcscpy(saves[n].name, fd.cFileName);
        saves[n++].size = fd.nFileSizeLow;
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    for (int i = 1; i < n; ++i) for (int j = i; j > 0 && saves[j].size < saves[j - 1].size; --j) { static Save t; t = saves[j]; saves[j] = saves[j - 1]; saves[j - 1] = t; }
    if (want > 1024) want = 1024;
    auto* raw = static_cast<uint8_t*>(VirtualAlloc(nullptr, MTH_RAW, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!raw) return -5;
    for (int i = 0; i < n && have < want; ++i) mth_extract(sub(a, saves_dir, saves[i].name), corpus, raw, seen, have, want, tactics);
    VirtualFree(raw, 0, MEM_RELEASE);
    return tactics ? have : 0;
}

// Pure parts of Module 49: seeds, conflict rules, thread limits.
extern "C" __declspec(dllexport) int __cdecl fm2006_test_mt_match_pure(double* out_m) {
    if (mtm_clamp_threads(-1) != 0 || mtm_clamp_threads(0) != 0 || mtm_clamp_threads(1) != 1 || mtm_clamp_threads(99) != MTM_MAX_THREADS) return 1;
    static uint32_t bucket[2][100];
    memset(bucket, 0, sizeof(bucket));
    uint32_t same = 0;
    for (uint32_t i = 0; i < 100000u; ++i) {
        const uint64_t key = mtm_mix(i), nonce = mtm_mix(i / 200u + 77u);
        const uint32_t a = static_cast<uint32_t>(mtm_mix(key ^ nonce) % MTM_SEED_LIMIT), b = static_cast<uint32_t>(mtm_mix(key ^ mtm_mix(nonce)) % MTM_SEED_LIMIT);
        if (a >= 100000u || b >= 100000u) return 2; // larger seeds would be stored as seed % 100000 and break replays
        ++bucket[0][a / 1000u]; ++bucket[1][b / 1000u];
        same += a == b;
    }
    double worst = 0.0;
    for (const auto& side : bucket) {
        double chi = 0.0;
        for (uint32_t v : side) chi += (v - 1000.0) * (v - 1000.0) / 1000.0;
        if (chi > worst) worst = chi;
    }
    if (worst > 160.0 || same > 10u) return 3; // 99 degrees of freedom: p < 0.0001
    int obj[6];
    const int saved = g_mtm.n;
    g_mtm.n = 1;
    g_mtm.id[0] = { { &obj[0], &obj[1] }, { &obj[2], &obj[3] }, { 500, 600 }, 1 };
    auto id = [&](const void* t0, const void* c0, int32_t f0) { MtmFixtureId x{}; x.team[0] = t0; x.club[0] = c0; x.family[0] = f0; x.team[1] = &obj[4]; x.club[1] = &obj[5]; x.family[1] = 0; return x; };
    int fresh[2];
    const bool ok = !mtm_shares_club(id(&fresh[0], &fresh[1], 700)) && mtm_shares_club(id(&obj[1], &fresh[1], 700)) && // same team
                    mtm_shares_club(id(&fresh[0], &obj[2], 700)) && mtm_shares_club(id(&fresh[0], &fresh[1], 600)) &&    // same club, same parent
                    !mtm_shares_club(id(&fresh[0], &fresh[1], 0));                                                      // national side: no family
    g_mtm.n = saved;
    if (!ok) return 4;
    if (out_m) { out_m[0] = worst; out_m[1] = same; }
    return 0;
}
#endif
