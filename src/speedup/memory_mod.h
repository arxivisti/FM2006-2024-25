// memory_mod.h - v28 (test): fast allocator for the game's C runtime heap + speed log.
//
// The game links its C runtime statically (VC 2003 era). _heap_init (0x00D828AD) calls
// HeapCreate(0, 0x1000, 0) and stores the handle in _crtheap (0x015A7524); on Windows XP and
// later __heap_select (0x00D82893) picks the system heap, so every malloc / calloc / realloc /
// free / _msize / new / delete of the game ends up in HeapAlloc / HeapFree / HeapReAlloc /
// HeapSize on that one heap.
//
// This DLL is in the game's import table, so DllMain runs before the game's own startup code.
// We redirect the game's import slots for these six functions; for the C runtime heap the
// calls go to mimalloc (Microsoft's fast allocator), every other heap is passed through
// unchanged. A pointer that mimalloc does not own is always handed back to Windows, so a
// block from anywhere else can never be freed into the wrong allocator.
//
// fm2006_speedup.ini:
//   [Memory]
//   allocator=mimalloc     ; or: windows  (the game's original allocator, for comparison)
//   perf_log=1             ; write "PERF" lines (CPU time per 7 in-game days) to crash_newgame.log
#pragma once
#include <windows.h>
#include <stdint.h>
#include <string.h>

extern "C" {
void* mi_malloc(size_t size);
void* mi_zalloc(size_t size);
void* mi_realloc(void* p, size_t newsize);
void* mi_expand(void* p, size_t newsize);
void  mi_free(void* p);
size_t mi_usable_size(const void* p);
bool  mi_is_in_heap_region(const void* p);
}

// import slots of fm2006_2024.exe (KERNEL32)
static constexpr uintptr_t IAT_HEAP_REALLOC = 0x00E31098;
static constexpr uintptr_t IAT_HEAP_ALLOC   = 0x00E3109C;
static constexpr uintptr_t IAT_HEAP_FREE    = 0x00E310A0;
static constexpr uintptr_t IAT_HEAP_SIZE    = 0x00E310C8;
static constexpr uintptr_t IAT_HEAP_DESTROY = 0x00E310E0;
static constexpr uintptr_t IAT_HEAP_CREATE  = 0x00E310E4;
static constexpr uintptr_t RA_CRT_HEAP_INIT = 0x00D828C4;   // return address of HeapCreate in _heap_init

using HeapCreateFn  = HANDLE (WINAPI*)(DWORD, SIZE_T, SIZE_T);
using HeapDestroyFn = BOOL   (WINAPI*)(HANDLE);
using HeapAllocFn   = LPVOID (WINAPI*)(HANDLE, DWORD, SIZE_T);
using HeapFreeFn    = BOOL   (WINAPI*)(HANDLE, DWORD, LPVOID);
using HeapReAllocFn = LPVOID (WINAPI*)(HANDLE, DWORD, LPVOID, SIZE_T);
using HeapSizeFn    = SIZE_T (WINAPI*)(HANDLE, DWORD, LPCVOID);

static HeapCreateFn  g_real_HeapCreate  = nullptr;
static HeapDestroyFn g_real_HeapDestroy = nullptr;
static HeapAllocFn   g_real_HeapAlloc   = nullptr;
static HeapFreeFn    g_real_HeapFree    = nullptr;
static HeapReAllocFn g_real_HeapReAlloc = nullptr;
static HeapSizeFn    g_real_HeapSize    = nullptr;
static volatile HANDLE g_mem_crt_heap = nullptr;
static bool g_mem_mimalloc = false;
static bool g_mem_perf_log = true;
static volatile LONG g_mem_foreign = 0;     // blocks of the CRT heap that mimalloc did not own (should stay 0)

static inline bool mem_ours(HANDLE h) { return g_mem_mimalloc && h && h == g_mem_crt_heap; }

static HANDLE WINAPI mem_HeapCreate(DWORD fl, SIZE_T init, SIZE_T max) {
    HANDLE h = g_real_HeapCreate(fl, init, max);
    if (h && !g_mem_crt_heap && reinterpret_cast<uintptr_t>(__builtin_return_address(0)) == RA_CRT_HEAP_INIT)
        g_mem_crt_heap = h;
    return h;
}
static BOOL WINAPI mem_HeapDestroy(HANDLE h) {
    // The handle stays recognised: code that runs after this (exit destructors) may still free blocks
    // that live in mimalloc. mimalloc's memory itself is returned to the OS when the process ends.
    return g_real_HeapDestroy(h);
}
static LPVOID WINAPI mem_HeapAlloc(HANDLE h, DWORD fl, SIZE_T n) {
    if (!mem_ours(h)) return g_real_HeapAlloc(h, fl, n);
    if (n == 0) n = 1;
    return (fl & HEAP_ZERO_MEMORY) ? mi_zalloc(n) : mi_malloc(n);
}
static BOOL WINAPI mem_HeapFree(HANDLE h, DWORD fl, LPVOID p) {
    if (!p) return TRUE;
    if (mem_ours(h)) {
        if (mi_is_in_heap_region(p)) { mi_free(p); return TRUE; }
        InterlockedIncrement(&g_mem_foreign);
    }
    return g_real_HeapFree(h, fl, p);
}
static SIZE_T WINAPI mem_HeapSize(HANDLE h, DWORD fl, LPCVOID p) {
    if (mem_ours(h) && p && mi_is_in_heap_region(p)) return mi_usable_size(p);
    return g_real_HeapSize(h, fl, p);
}
static LPVOID WINAPI mem_HeapReAlloc(HANDLE h, DWORD fl, LPVOID p, SIZE_T n) {
    if (!mem_ours(h) || !p || !mi_is_in_heap_region(p)) return g_real_HeapReAlloc(h, fl, p, n);
    if (n == 0) n = 1;
    size_t old = mi_usable_size(p);
    if (fl & HEAP_REALLOC_IN_PLACE_ONLY) {           // _expand
        void* q = mi_expand(p, n);
        if (q && (fl & HEAP_ZERO_MEMORY) && n > old) memset(static_cast<char*>(q) + old, 0, n - old);
        return q;
    }
    void* q = mi_realloc(p, n);
    if (q && (fl & HEAP_ZERO_MEMORY) && n > old) memset(static_cast<char*>(q) + old, 0, n - old);
    return q;
}

static bool mem_patch_slot(uintptr_t slot, void* fn, void** old) {
    DWORD prot;
    void** p = reinterpret_cast<void**>(slot);
    if (!VirtualProtect(p, sizeof(void*), PAGE_READWRITE, &prot)) return false;
    *old = *p;
    *p = fn;
    VirtualProtect(p, sizeof(void*), prot, &prot);
    return *old != nullptr;
}

static void mem_read_ini(HMODULE self) {
    char ini[MAX_PATH];
    DWORD n = GetModuleFileNameA(self, ini, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return;
    char* slash = strrchr(ini, '\\');
    if (!slash) return;
    strcpy(slash + 1, "fm2006_speedup.ini");
    char v[32] = "";
    GetPrivateProfileStringA("Memory", "allocator", "mimalloc", v, sizeof(v), ini);
    g_mem_mimalloc = (_stricmp(v, "windows") != 0);
    g_mem_perf_log = GetPrivateProfileIntA("Memory", "perf_log", 1, ini) != 0;
}

// Called from DllMain(PROCESS_ATTACH), before the game's C runtime starts.
static void install_memory_mod(HMODULE self) {
    mem_read_ini(self);
    if (!g_mem_mimalloc) return;
    if (!is_fm2006_602_host()) { g_mem_mimalloc = false; return; }
    // the game's C runtime must not have started yet (its heap handle is still 0)
    if (*reinterpret_cast<volatile HANDLE*>(0x015A7524) != nullptr) { g_mem_mimalloc = false; return; }
    void* o;
    bool ok = true;
    ok &= mem_patch_slot(IAT_HEAP_CREATE,  reinterpret_cast<void*>(&mem_HeapCreate),  &o); g_real_HeapCreate  = reinterpret_cast<HeapCreateFn>(o);
    ok &= mem_patch_slot(IAT_HEAP_DESTROY, reinterpret_cast<void*>(&mem_HeapDestroy), &o); g_real_HeapDestroy = reinterpret_cast<HeapDestroyFn>(o);
    ok &= mem_patch_slot(IAT_HEAP_ALLOC,   reinterpret_cast<void*>(&mem_HeapAlloc),   &o); g_real_HeapAlloc   = reinterpret_cast<HeapAllocFn>(o);
    ok &= mem_patch_slot(IAT_HEAP_FREE,    reinterpret_cast<void*>(&mem_HeapFree),    &o); g_real_HeapFree    = reinterpret_cast<HeapFreeFn>(o);
    ok &= mem_patch_slot(IAT_HEAP_REALLOC, reinterpret_cast<void*>(&mem_HeapReAlloc), &o); g_real_HeapReAlloc = reinterpret_cast<HeapReAllocFn>(o);
    ok &= mem_patch_slot(IAT_HEAP_SIZE,    reinterpret_cast<void*>(&mem_HeapSize),    &o); g_real_HeapSize    = reinterpret_cast<HeapSizeFn>(o);
    if (!ok) g_mem_mimalloc = false;   // wrappers still pass everything through to Windows
}

// ---- speed log: CPU time of the main thread per 7 in-game days --------------------------------
using GetPmiFn = BOOL (WINAPI*)(HANDLE, void*, DWORD);
struct MemPmc { DWORD cb, PageFaultCount; SIZE_T PeakWorkingSetSize, WorkingSetSize, QuotaPeakPagedPoolUsage,
                QuotaPagedPoolUsage, QuotaPeakNonPagedPoolUsage, QuotaNonPagedPoolUsage, PagefileUsage, PeakPagefileUsage; };
static void perf_flush_7day_summary(uint32_t date, double cpu_s, double wall_s, double mem_mb);
static void perf_flush_startup_profile(const char* trigger_tag);
static bool perf_startup_phase_in_progress();

static void mem_perf_tick(uint32_t date, uint64_t cpu100ns) {
    static uint32_t start_date = 0;
    static uint64_t start_cpu = 0, start_wall = 0;
    static int days = 0;
    static bool new_game_logged = false;
    static uint32_t prev = 0;
    if (!g_mem_perf_log || (date >> 16) < 2000u) { prev = date; return; }
    if (!new_game_logged) {
        new_game_logged = true;
        log_newgame_diag("PERF allocator=%s (game heap %s): game date reached after %.1f s CPU of the main thread (new game / load)",
                         g_mem_mimalloc ? "mimalloc" : "windows", g_mem_crt_heap ? "redirected" : "not redirected", cpu100ns / 1e7);
        if (!perf_startup_phase_in_progress()) {
            perf_flush_startup_profile("FIRST_DATE");
        }
    }
    if (date == prev) return;
    prev = date;
    uint64_t wall = GetTickCount64();
    if (!start_date) { start_date = date; start_cpu = cpu100ns; start_wall = wall; days = 0; return; }
    if (++days < 7) return;
    static GetPmiFn pmi = reinterpret_cast<GetPmiFn>(GetProcAddress(GetModuleHandleA("kernel32.dll"), "K32GetProcessMemoryInfo"));
    MemPmc m{}; m.cb = sizeof(m);
    double mb = (pmi && pmi(GetCurrentProcess(), &m, sizeof(m))) ? m.PagefileUsage / 1048576.0 : 0.0;
    double cpu_s  = (cpu100ns - start_cpu) / 1e7;
    double wall_s = (wall - start_wall) / 1000.0;
    log_newgame_diag("PERF allocator=%s: 7 days to day=%u year=%u in %.2f s CPU (%.1f s wall), memory %.0f MB, foreign_frees=%ld",
                     g_mem_mimalloc ? "mimalloc" : "windows", date & 0xFFFFu, date >> 16,
                     cpu_s, wall_s, mb, g_mem_foreign);
    perf_flush_7day_summary(date, cpu_s, wall_s, mb);
    start_date = date; start_cpu = cpu100ns; start_wall = wall; days = 0;
}
