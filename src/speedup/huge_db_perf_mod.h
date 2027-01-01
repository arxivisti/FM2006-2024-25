// =============================================================================
// Module 45: Safe Large/Huge DB Processing & Compressed Save/Load Accelerator
//            (100% Existing-Save Compatible, 0 Match/Rules/Format Mutation)
// =============================================================================
// Pure CC0 1.0 performance layer targeting Large/Huge databases (337k+ players,
// 31k+ clubs, 1.4k+ competitions, 455 B-teams) without changing a single byte
// of .fm save format, match engine math, or tournament rules:
//
//   1. Save / Load Acceleration:
//      - 256 KB write-coalescing buffer on writable FILE_STREAMs (16 slots,
//        <= 4 MB bounded RAM, strictly flushed before seek/tell/read/close and
//        propagating every I/O failure to Save Armor).
//      - SAVE_PACKER::alloc_buffers (0x00C84CE0) minimum chunk floor raised
//        from 100 KB -> 512 KB (keeps vanilla 2 MB cap) for L2-friendly zlib.
//      - 4-slot reusable z_stream pool (deflateReset / inflateReset) avoiding
//        100+ ~384 KB zlib-ng alloc/zero cycles per compressed .fm Save/Load.
//   2. Huge-DB Hot Lookups & Bounded O(1) Caches:
//      - Static O(1) 1024-slot B-team hash tables (b_uid <-> parent_uid) +
//        4096-slot generation-stamped (team* -> team*) resolved pointer cache
//        eliminating O(455) linear scans & VEH overhead on normal clubs.
//      - 16-slot lock-free MRU table cache + direct StepArray::data[i] fast
//        indexing in hook_find_by_uid (prevents 4-slot MRU thrashing across
//        8+ simultaneously hot Huge-DB tables).
//      - Bounded 2048-slot GetFileAttributesW negative+positive stat cache
//        (bypasses mutable save/temp paths, auto-invalidates on write/delete/
//        move/copy/mkdir/rmdir & 30s TTL).
//   3. Safe Processing-Mode UI & Background-Tick Throttling:
//      - Detects rapid Continue / Go on Holiday date ticks (strictly outside
//        live matches & Main Menu), backing off non-critical UI/ecosystem
//        widget polls to 600 ms and redundant full-screen GDI StretchDIBits
//        progress-bar blits to ~15 FPS (66 ms), waking instantaneously on any
//        user input, match start, or processing stop (0 impact on 60 FPS match
//        rendering, hotkeys, or simulation).
//
// Master kill-switch: env FM2006_NO_HUGE_DB_PERF=1 or per-feature [Speedup]
// flags in fm2006_speedup.ini (every feature falls back cleanly when disabled).
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>
#include <emmintrin.h>
#include <atomic>

// =============================================================================
// 0. Configuration, Global Generation Epoch & Live Telemetry
// =============================================================================
struct HugeDbPerfConfig {
    bool fast_save_write_buf;     // [Speedup] fast_save_write_buf=1
    bool fast_save_packer_buf;    // [Speedup] fast_save_packer_buf=1
    bool fast_zlib_pool;          // [Speedup] fast_zlib_pool=1
    bool fast_bteam_cache;        // [Speedup] fast_bteam_cache=1
    bool fast_uid_mru16;          // [Speedup] fast_uid_mru16=1
    bool fast_stat_cache;         // [Speedup] fast_stat_cache=1
    bool throttle_ui_on_continue; // [Speedup] throttle_ui_on_continue=1
    // Module 45B (v0.6.1b):
    bool fast_graphics_dir_index; // [Speedup] fast_graphics_dir_index=1
    bool fast_read_buf_256k;      // [Speedup] fast_read_buf_256k=1
    bool fast_pks_mdt_ramcache;   // [Speedup] fast_pks_mdt_ramcache=1
    bool fast_match_isqrt_sse2;   // [Speedup] fast_match_isqrt_sse2=1
    // Module 48 (v0.9.10):
    bool fast_skin_asset_cache;   // [Speedup] fast_skin_asset_cache=1
    bool fast_ai_tail_opt;        // [Speedup] fast_ai_tail_opt=1
};

static HugeDbPerfConfig g_hdb_cfg = { true, true, true, true, true, true, false, true, true, true, true, true, true };
static bool             g_hdb_cfg_loaded = false;

// Monotonic cache epoch incremented on New Game, Load Game, RGM::load, DATABASE::clear
static std::atomic<uint32_t> g_huge_db_cache_gen{ 1u };
// Set true whenever a live match (HD 2D++, native 2D pitch, or Pixel 2.5D) is active
static std::atomic<bool>     g_hdb_any_match_active{ false };
static std::atomic<bool>     g_hdb_gfx_force_async_for_test{ false };

struct HugeDbPerfStats {
    std::atomic<uint64_t> write_coalesced_calls{ 0 };
    std::atomic<uint64_t> write_flushes{ 0 };
    std::atomic<uint64_t> write_bytes_buffered{ 0 };
    std::atomic<uint64_t> zlib_deflate_pool_hits{ 0 };
    std::atomic<uint64_t> zlib_inflate_pool_hits{ 0 };
    std::atomic<uint64_t> bteam_uid_hits{ 0 };
    std::atomic<uint64_t> bteam_ptr_hits{ 0 };
    std::atomic<uint64_t> bteam_ptr_misses{ 0 };
    std::atomic<uint64_t> stat_cache_hits{ 0 };
    std::atomic<uint64_t> stat_cache_misses{ 0 };
    std::atomic<uint64_t> stat_cache_bypasses{ 0 };
    std::atomic<uint64_t> stat_cache_invalidations{ 0 };
    std::atomic<uint64_t> ui_blits_throttled{ 0 };
    std::atomic<uint64_t> ui_polls_throttled{ 0 };
    std::atomic<uint32_t> cache_gen_bumps{ 0 };
    // Module 45B (v0.6.1b) live counters:
    std::atomic<uint64_t> gfx_idx_pos_hits{ 0 };
    std::atomic<uint64_t> gfx_idx_neg_hits{ 0 };
    std::atomic<uint64_t> gfx_idx_builds{ 0 };
    std::atomic<uint64_t> gfx_idx_async_builds{ 0 };
    std::atomic<uint64_t> gfx_idx_invalidations{ 0 };
    std::atomic<uint64_t> gfx_idx_mtime_invalidations{ 0 };
    std::atomic<uint64_t> rbuf_read_calls{ 0 };
    std::atomic<uint64_t> rbuf_refills{ 0 };
    std::atomic<uint64_t> rbuf_bytes_served{ 0 };
    std::atomic<uint64_t> rbuf_inbuf_seeks{ 0 };
    std::atomic<uint64_t> pks_vopens{ 0 };
    std::atomic<uint64_t> pks_stores{ 0 };
    std::atomic<uint64_t> pks_wt_stores{ 0 };
    std::atomic<uint64_t> pks_evictions{ 0 };
    std::atomic<uint64_t> mdt_vopens{ 0 };
    std::atomic<uint64_t> mdt_stores{ 0 };
    std::atomic<uint64_t> skin_vopens{ 0 };
    std::atomic<uint64_t> skin_stores{ 0 };
    std::atomic<uint64_t> skin_evictions{ 0 };
    std::atomic<uint64_t> skin_pkm_blocked{ 0 };
    std::atomic<uint64_t> isqrt_sse2_calls{ 0 };
};
static HugeDbPerfStats g_hdb_stats;
static uint64_t        g_hdb_isqrt_calls_fast = 0;

static CRITICAL_SECTION g_hdb_cs;
static volatile LONG    g_hdb_cs_init = 0;

static inline void hdb_ensure_cs() {
    if (g_hdb_cs_init == 2) return;
    if (InterlockedCompareExchange(&g_hdb_cs_init, 1, 0) == 0) {
        InitializeCriticalSection(&g_hdb_cs);
        InterlockedExchange(&g_hdb_cs_init, 2);
    } else {
        while (g_hdb_cs_init != 2) Sleep(0);
    }
}

static void hdb_load_ini_config() {
    if (g_hdb_cfg_loaded) return;
    g_hdb_cfg_loaded = true;
    g_hdb_cfg = { true, true, true, true, true, true, false, true, true, true, true, true, true };

    char env_buf[16];
    if (GetEnvironmentVariableA("FM2006_NO_HUGE_DB_PERF", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        g_hdb_cfg = { false, false, false, false, false, false, false, false, false, false, false, false, false };
        return;
    }

    char ini_path[MAX_PATH] = {};
    HMODULE hm = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&hdb_load_ini_config), &hm) && hm) {
        DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 24) {
            char* slash = strrchr(ini_path, '\\');
            if (slash) {
                strcpy(slash + 1, "fm2006_speedup.ini");
                g_hdb_cfg.fast_save_write_buf     = GetPrivateProfileIntA("Speedup", "fast_save_write_buf",     1, ini_path) != 0;
                g_hdb_cfg.fast_save_packer_buf    = GetPrivateProfileIntA("Speedup", "fast_save_packer_buf",    1, ini_path) != 0;
                g_hdb_cfg.fast_zlib_pool          = GetPrivateProfileIntA("Speedup", "fast_zlib_pool",          1, ini_path) != 0;
                g_hdb_cfg.fast_bteam_cache        = GetPrivateProfileIntA("Speedup", "fast_bteam_cache",        1, ini_path) != 0;
                g_hdb_cfg.fast_uid_mru16          = GetPrivateProfileIntA("Speedup", "fast_uid_mru16",          1, ini_path) != 0;
                g_hdb_cfg.fast_stat_cache         = GetPrivateProfileIntA("Speedup", "fast_stat_cache",         1, ini_path) != 0;
                // v0.6.2: default OFF (0) to eliminate post-Continue 15 FPS GDI blit stutter; opt-in via INI=1!
                g_hdb_cfg.throttle_ui_on_continue = GetPrivateProfileIntA("Speedup", "throttle_ui_on_continue", 0, ini_path) != 0;
                g_hdb_cfg.fast_graphics_dir_index = GetPrivateProfileIntA("Speedup", "fast_graphics_dir_index", 1, ini_path) != 0;
                g_hdb_cfg.fast_read_buf_256k      = GetPrivateProfileIntA("Speedup", "fast_read_buf_256k",      1, ini_path) != 0;
                g_hdb_cfg.fast_pks_mdt_ramcache   = GetPrivateProfileIntA("Speedup", "fast_pks_mdt_ramcache",   1, ini_path) != 0;
                g_hdb_cfg.fast_match_isqrt_sse2   = GetPrivateProfileIntA("Speedup", "fast_match_isqrt_sse2",   1, ini_path) != 0;
                g_hdb_cfg.fast_skin_asset_cache   = GetPrivateProfileIntA("Speedup", "fast_skin_asset_cache",   1, ini_path) != 0;
                g_hdb_cfg.fast_ai_tail_opt        = GetPrivateProfileIntA("Speedup", "fast_ai_tail_opt",        1, ini_path) != 0;
            }
        }
    }
    if (GetEnvironmentVariableA("FM2006_NO_ZERO_RISK_SPEEDUP", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        g_hdb_cfg.fast_skin_asset_cache = false;
        g_hdb_cfg.fast_ai_tail_opt      = false;
    }
    if (GetEnvironmentVariableA("FM2006_NO_FAST_SKIN_CACHE", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        g_hdb_cfg.fast_skin_asset_cache = false;
    }
    if (GetEnvironmentVariableA("FM2006_NO_FAST_AI_TAIL_OPT", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        g_hdb_cfg.fast_ai_tail_opt = false;
    }
}

// Forward declarations for Module 45B & 48 coherency & lifecycle helpers
static bool hdb_gfx_index_lookup(const wchar_t* full_path, DWORD* out_attrs, DWORD* out_err);
static void hdb_gfx_index_on_fs_mutation(const wchar_t* path);
static void hdb_gfx_index_invalidate_all();
static void hdb_gfx_index_shutdown();
static void hdb_rstream_shutdown();
static void hdb_pks_mdt_invalidate_path(const wchar_t* wpath);
static void hdb_pks_clear_all();
static void hdb_pks_mdt_shutdown();
static void hdb_pks_wt_store_closed(const wchar_t* full_wpath, const wchar_t* name_w, const wchar_t* ext_w,
                                    const uint8_t* data, int32_t size, int32_t header_base,
                                    uint32_t ext_hash, uint16_t file_ver, uint32_t flags_54, bool big_endian);
static void hdb_skin_invalidate_path(const wchar_t* wpath);
static void hdb_skin_shutdown();
static int  hdb_install_match_isqrt_sse2_hook();

// =============================================================================
// 1. 256 KB Write-Coalescing Buffer for Writable FILE_STREAMs (<= 4 MB cap)
// =============================================================================
static constexpr uint32_t HDB_WSTREAM_SLOTS     = 16u;
static constexpr uint32_t HDB_WSTREAM_BUF_BYTES = 256u * 1024u; // 256 KB per active write stream

using HdbRawWriteFn = uint32_t (__thiscall*)(void* fs, void* buf, uint32_t size, uint32_t count);

struct HdbWriteStreamSlot {
    volatile uint32_t active;
    void*             fs;
    DWORD             owner_tid;
    uint8_t*          buf;
    uint32_t          pos;
    bool              had_error;
    // Module 48 (v0.9.10): write-through PKS RAM cache warming (strictly ms_*.pks <= 256 KB, NEVER .pkm!)
    bool              pks_wt_active;
    uint8_t*          pks_wt_buf;
    uint32_t          pks_wt_len;
    int32_t           pks_wt_header_base;
    uint32_t          pks_wt_ext_hash;
    uint16_t          pks_wt_file_ver;
    uint32_t          pks_wt_flags_54;
    bool              pks_wt_big_endian;
    wchar_t           pks_wt_path[260];
    wchar_t           pks_wt_name[96];
    wchar_t           pks_wt_ext[16];
};

static HdbWriteStreamSlot           g_hdb_wslots[HDB_WSTREAM_SLOTS] = {};
static HdbWriteStreamSlot* volatile g_hdb_wslot_mru                 = nullptr;
static volatile LONG                g_hdb_wslot_active_cnt          = 0;

static inline HdbWriteStreamSlot* hdb_wstream_find(void* fs) {
    if (!fs || g_hdb_wslot_active_cnt <= 0) return nullptr;
    const DWORD tid = GetCurrentThreadId();
    HdbWriteStreamSlot* m = g_hdb_wslot_mru;
    if (m && m->active && m->fs == fs && m->owner_tid == tid) return m;
    for (uint32_t i = 0; i < HDB_WSTREAM_SLOTS; ++i) {
        if (g_hdb_wslots[i].active && g_hdb_wslots[i].fs == fs && g_hdb_wslots[i].owner_tid == tid) {
            g_hdb_wslot_mru = &g_hdb_wslots[i];
            return &g_hdb_wslots[i];
        }
    }
    return nullptr;
}

static bool hdb_wstream_attach(void* fs) {
    if (!g_hdb_cfg.fast_save_write_buf || !fs) return false;
    hdb_ensure_cs();
    EnterCriticalSection(&g_hdb_cs);
    // Re-use existing slot if already attached
    for (uint32_t i = 0; i < HDB_WSTREAM_SLOTS; ++i) {
        if (g_hdb_wslots[i].active && g_hdb_wslots[i].fs == fs) {
            g_hdb_wslots[i].pos       = 0u;
            g_hdb_wslots[i].had_error = false;
            g_hdb_wslots[i].pks_wt_active = false;
            g_hdb_wslots[i].pks_wt_len    = 0u;
            g_hdb_wslots[i].owner_tid = GetCurrentThreadId();
            g_hdb_wslot_mru           = &g_hdb_wslots[i];
            LeaveCriticalSection(&g_hdb_cs);
            return true;
        }
    }
    HdbWriteStreamSlot* slot = nullptr;
    for (uint32_t i = 0; i < HDB_WSTREAM_SLOTS; ++i) {
        if (!g_hdb_wslots[i].active) { slot = &g_hdb_wslots[i]; break; }
    }
    if (!slot) {
        LeaveCriticalSection(&g_hdb_cs);
        return false;
    }
    if (!slot->buf) {
        slot->buf = reinterpret_cast<uint8_t*>(
            VirtualAlloc(nullptr, HDB_WSTREAM_BUF_BYTES, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        if (!slot->buf) {
            LeaveCriticalSection(&g_hdb_cs);
            return false;
        }
    }
    slot->fs        = fs;
    slot->owner_tid = GetCurrentThreadId();
    slot->pos       = 0u;
    slot->had_error = false;
    slot->pks_wt_active = false;
    slot->pks_wt_len    = 0u;
    MemoryBarrier();
    slot->active    = 1u;
    InterlockedIncrement(&g_hdb_wslot_active_cnt);
    g_hdb_wslot_mru = slot;
    LeaveCriticalSection(&g_hdb_cs);
    return true;
}

static bool hdb_wstream_enable_pks_writethrough(void* fs, const wchar_t* full_wpath,
                                                const wchar_t* name_w, const wchar_t* ext_w,
                                                int32_t header_base, uint32_t ext_hash, uint16_t file_ver,
                                                uint32_t flags_54, bool big_endian) {
    if (!g_hdb_cfg.fast_pks_mdt_ramcache || !fs || !full_wpath || !name_w || header_base < 0 ||
        static_cast<uint32_t>(header_base) >= HDB_WSTREAM_BUF_BYTES) return false;
    HdbWriteStreamSlot* ws = hdb_wstream_find(fs);
    if (!ws) return false;
    if (!ws->pks_wt_buf) {
        ws->pks_wt_buf = reinterpret_cast<uint8_t*>(
            VirtualAlloc(nullptr, HDB_WSTREAM_BUF_BYTES, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        if (!ws->pks_wt_buf) return false;
    }
    if (header_base > 0) memset(ws->pks_wt_buf, 0, static_cast<size_t>(header_base));
    ws->pks_wt_len         = static_cast<uint32_t>(header_base);
    ws->pks_wt_header_base = header_base;
    ws->pks_wt_ext_hash    = ext_hash;
    ws->pks_wt_file_ver    = file_ver;
    ws->pks_wt_flags_54    = flags_54;
    ws->pks_wt_big_endian  = big_endian;
    wcsncpy(ws->pks_wt_path, full_wpath, 259); ws->pks_wt_path[259] = L'\0';
    wcsncpy(ws->pks_wt_name, name_w, 95);      ws->pks_wt_name[95]  = L'\0';
    const wchar_t* ec = (ext_w && ext_w[0] == L'.') ? (ext_w + 1) : (ext_w ? ext_w : L"pks");
    wcsncpy(ws->pks_wt_ext, ec, 15);           ws->pks_wt_ext[15]   = L'\0';
    ws->pks_wt_active = true;
    return true;
}

static bool hdb_wstream_flush_slot(HdbWriteStreamSlot* ws, HdbRawWriteFn raw_write_fn) {
    if (!ws || !ws->active) return true;
    if (ws->pos == 0u) return !ws->had_error;
    uint32_t n = ws->pos;
    ws->pos = 0u;
    if (!raw_write_fn) {
        ws->had_error = true;
        ws->pks_wt_active = false;
        return false;
    }
    uint32_t written = raw_write_fn(ws->fs, ws->buf, 1u, n);
    g_hdb_stats.write_flushes.fetch_add(1u, std::memory_order_relaxed);
    if (written != n) {
        ws->had_error = true;
        ws->pks_wt_active = false;
        return false;
    }
    return true;
}

static bool hdb_wstream_flush_and_maybe_detach(void* fs, HdbRawWriteFn raw_write_fn, bool detach) {
    if (!fs || g_hdb_wslot_active_cnt <= 0) return true;
    HdbWriteStreamSlot* ws = hdb_wstream_find(fs);
    if (!ws) return true;
    if (!detach) {
        // Seek or read on an open write stream invalidates sequential write-through capture
        ws->pks_wt_active = false;
    }
    bool ok = hdb_wstream_flush_slot(ws, raw_write_fn);
    if (detach) {
        if (ok && !ws->had_error && ws->pks_wt_active && ws->pks_wt_buf &&
            ws->pks_wt_len >= static_cast<uint32_t>(ws->pks_wt_header_base)) {
            hdb_pks_wt_store_closed(ws->pks_wt_path, ws->pks_wt_name, ws->pks_wt_ext,
                                    ws->pks_wt_buf, static_cast<int32_t>(ws->pks_wt_len),
                                    ws->pks_wt_header_base, ws->pks_wt_ext_hash, ws->pks_wt_file_ver,
                                    ws->pks_wt_flags_54, ws->pks_wt_big_endian);
        }
        hdb_ensure_cs();
        EnterCriticalSection(&g_hdb_cs);
        if (g_hdb_wslot_mru == ws) g_hdb_wslot_mru = nullptr;
        ws->active    = 0u;
        MemoryBarrier();
        ws->fs        = nullptr;
        ws->pos       = 0u;
        ws->had_error = false;
        ws->pks_wt_active = false;
        ws->pks_wt_len    = 0u;
        InterlockedDecrement(&g_hdb_wslot_active_cnt);
        LeaveCriticalSection(&g_hdb_cs);
    }
    return ok;
}

// Returns true if handled by coalescing buffer (with exact fwrite element count in *out_rc)
static bool hdb_wstream_try_write(void* fs, void* buf, uint32_t size, uint32_t count,
                                  HdbRawWriteFn raw_write_fn, uint32_t* out_rc) {
    if (!fs || !buf || size == 0u || count == 0u || g_hdb_wslot_active_cnt <= 0) return false;
    HdbWriteStreamSlot* ws = hdb_wstream_find(fs);
    if (!ws || !ws->buf) return false;
    if (ws->had_error) {
        if (out_rc) *out_rc = 0u;
        return true;
    }
    const uint64_t total64 = static_cast<uint64_t>(size) * static_cast<uint64_t>(count);
    if (total64 > 0x7FFFFFFFull) {
        ws->pks_wt_active = false;
        if (!hdb_wstream_flush_slot(ws, raw_write_fn)) {
            if (out_rc) *out_rc = 0u;
            return true;
        }
        return false;
    }
    const uint32_t total = static_cast<uint32_t>(total64);
    if (ws->pks_wt_active) {
        if (ws->pks_wt_buf && ws->pks_wt_len + total <= HDB_WSTREAM_BUF_BYTES) {
            memcpy(ws->pks_wt_buf + ws->pks_wt_len, buf, total);
            ws->pks_wt_len += total;
        } else {
            ws->pks_wt_active = false;
        }
    }
    if (ws->pos + total <= HDB_WSTREAM_BUF_BYTES) {
        memcpy(ws->buf + ws->pos, buf, total);
        ws->pos += total;
        g_hdb_stats.write_coalesced_calls.fetch_add(1u, std::memory_order_relaxed);
        g_hdb_stats.write_bytes_buffered.fetch_add(total, std::memory_order_relaxed);
        if (out_rc) *out_rc = count;
        return true;
    }
    // Flush accumulated buffer first to preserve exact stream ordering
    if (!hdb_wstream_flush_slot(ws, raw_write_fn)) {
        if (out_rc) *out_rc = 0u;
        return true;
    }
    if (total >= HDB_WSTREAM_BUF_BYTES) {
        // Large contiguous write: bypass copy directly to underlying stream!
        uint32_t rc = raw_write_fn ? raw_write_fn(fs, buf, size, count) : 0u;
        if (rc != count) { ws->had_error = true; ws->pks_wt_active = false; }
        g_hdb_stats.write_flushes.fetch_add(1u, std::memory_order_relaxed);
        if (out_rc) *out_rc = rc;
        return true;
    }
    memcpy(ws->buf, buf, total);
    ws->pos = total;
    g_hdb_stats.write_coalesced_calls.fetch_add(1u, std::memory_order_relaxed);
    g_hdb_stats.write_bytes_buffered.fetch_add(total, std::memory_order_relaxed);
    if (out_rc) *out_rc = count;
    return true;
}

static void hdb_wstream_shutdown() {
    hdb_ensure_cs();
    EnterCriticalSection(&g_hdb_cs);
    g_hdb_wslot_mru = nullptr;
    for (uint32_t i = 0; i < HDB_WSTREAM_SLOTS; ++i) {
        if (g_hdb_wslots[i].active) {
            g_hdb_wslots[i].active = 0u;
            InterlockedDecrement(&g_hdb_wslot_active_cnt);
        }
        if (g_hdb_wslots[i].buf) {
            VirtualFree(g_hdb_wslots[i].buf, 0, MEM_RELEASE);
            g_hdb_wslots[i].buf = nullptr;
        }
        if (g_hdb_wslots[i].pks_wt_buf) {
            VirtualFree(g_hdb_wslots[i].pks_wt_buf, 0, MEM_RELEASE);
            g_hdb_wslots[i].pks_wt_buf = nullptr;
        }
        g_hdb_wslots[i].fs  = nullptr;
        g_hdb_wslots[i].pos = 0u;
        g_hdb_wslots[i].pks_wt_active = false;
        g_hdb_wslots[i].pks_wt_len    = 0u;
    }
    LeaveCriticalSection(&g_hdb_cs);
}

// Pure standalone coalescing buffer helper (used directly by x86 benchmark/roundtrip tests!)
struct HdbPureWriteCoalescer {
    uint8_t* buf;
    uint32_t cap;
    uint32_t pos;
    uint32_t flushes;
    uint32_t calls;
    bool     failed;
};

using HdbPureSinkFn = bool (*)(const uint8_t* data, uint32_t len, void* ctx);

static inline bool hdb_pure_coalescer_write(HdbPureWriteCoalescer* c, const uint8_t* src, uint32_t len,
                                            HdbPureSinkFn sink, void* ctx) {
    if (!c || !c->buf || c->failed) return false;
    c->calls++;
    if (len == 0u) return true;
    if (c->pos + len <= c->cap) {
        memcpy(c->buf + c->pos, src, len);
        c->pos += len;
        return true;
    }
    if (c->pos > 0u) {
        c->flushes++;
        if (!sink(c->buf, c->pos, ctx)) { c->failed = true; c->pos = 0u; return false; }
        c->pos = 0u;
    }
    if (len >= c->cap) {
        c->flushes++;
        if (!sink(src, len, ctx)) { c->failed = true; return false; }
        return true;
    }
    memcpy(c->buf, src, len);
    c->pos = len;
    return true;
}

static inline bool hdb_pure_coalescer_flush(HdbPureWriteCoalescer* c, HdbPureSinkFn sink, void* ctx) {
    if (!c || c->failed) return false;
    if (c->pos == 0u) return true;
    uint32_t n = c->pos;
    c->pos = 0u;
    c->flushes++;
    if (!sink(c->buf, n, ctx)) { c->failed = true; return false; }
    return true;
}

// =============================================================================
// 2. Reusable 4-Slot z_stream Pool (deflateReset / inflateReset — 0 Format Diff)
// =============================================================================
static constexpr uint32_t HDB_ZLIB_POOL_SIZE = 4u;

struct HdbPooledDeflate {
    bool     used;
    int      level;
    z_stream strm;
};

struct HdbPooledInflate {
    bool     used;
    z_stream strm;
};

static HdbPooledDeflate g_hdb_def_pool[HDB_ZLIB_POOL_SIZE] = {};
static HdbPooledInflate g_hdb_inf_pool[HDB_ZLIB_POOL_SIZE] = {};

static int hdb_zlib_pool_deflate_init(z_streamp strm, int use_level, bool caller_default_alloc) {
    if (!strm) return Z_STREAM_ERROR;
    if (g_hdb_cfg.fast_zlib_pool && caller_default_alloc) {
        hdb_ensure_cs();
        EnterCriticalSection(&g_hdb_cs);
        for (uint32_t i = 0; i < HDB_ZLIB_POOL_SIZE; ++i) {
            if (g_hdb_def_pool[i].used && g_hdb_def_pool[i].level == use_level) {
                z_stream recycled = g_hdb_def_pool[i].strm;
                g_hdb_def_pool[i].used = false;
                memset(&g_hdb_def_pool[i].strm, 0, sizeof(z_stream));
                LeaveCriticalSection(&g_hdb_cs);

                *strm = recycled;
                strm->next_in   = nullptr;
                strm->avail_in  = 0;
                strm->next_out  = nullptr;
                strm->avail_out = 0;
                strm->msg       = nullptr;
                if (deflateReset(strm) == Z_OK) {
                    g_hdb_stats.zlib_deflate_pool_hits.fetch_add(1u, std::memory_order_relaxed);
                    return Z_OK;
                }
                deflateEnd(strm);
                memset(strm, 0, sizeof(z_stream));
                return deflateInit_(strm, use_level, ZLIB_VERSION, static_cast<int>(sizeof(z_stream)));
            }
        }
        LeaveCriticalSection(&g_hdb_cs);
    }
    return deflateInit_(strm, use_level, ZLIB_VERSION, static_cast<int>(sizeof(z_stream)));
}

static int hdb_zlib_pool_deflate_end(z_streamp strm, int use_level, bool can_pool) {
    if (!strm) return Z_STREAM_ERROR;
    if (g_hdb_cfg.fast_zlib_pool && can_pool && strm->state != nullptr) {
        hdb_ensure_cs();
        EnterCriticalSection(&g_hdb_cs);
        for (uint32_t i = 0; i < HDB_ZLIB_POOL_SIZE; ++i) {
            if (!g_hdb_def_pool[i].used) {
                g_hdb_def_pool[i].used  = true;
                g_hdb_def_pool[i].level = use_level;
                g_hdb_def_pool[i].strm  = *strm;
                g_hdb_def_pool[i].strm.next_in   = nullptr;
                g_hdb_def_pool[i].strm.avail_in  = 0;
                g_hdb_def_pool[i].strm.next_out  = nullptr;
                g_hdb_def_pool[i].strm.avail_out = 0;
                g_hdb_def_pool[i].strm.msg       = nullptr;
                LeaveCriticalSection(&g_hdb_cs);
                strm->state = nullptr;
                return Z_OK;
            }
        }
        LeaveCriticalSection(&g_hdb_cs);
    }
    return deflateEnd(strm);
}

static int hdb_zlib_pool_inflate_init(z_streamp strm, bool caller_default_alloc) {
    if (!strm) return Z_STREAM_ERROR;
    if (g_hdb_cfg.fast_zlib_pool && caller_default_alloc) {
        hdb_ensure_cs();
        EnterCriticalSection(&g_hdb_cs);
        for (uint32_t i = 0; i < HDB_ZLIB_POOL_SIZE; ++i) {
            if (g_hdb_inf_pool[i].used) {
                z_stream recycled = g_hdb_inf_pool[i].strm;
                g_hdb_inf_pool[i].used = false;
                memset(&g_hdb_inf_pool[i].strm, 0, sizeof(z_stream));
                LeaveCriticalSection(&g_hdb_cs);

                *strm = recycled;
                strm->next_in   = nullptr;
                strm->avail_in  = 0;
                strm->next_out  = nullptr;
                strm->avail_out = 0;
                strm->msg       = nullptr;
                if (inflateReset(strm) == Z_OK) {
                    g_hdb_stats.zlib_inflate_pool_hits.fetch_add(1u, std::memory_order_relaxed);
                    return Z_OK;
                }
                inflateEnd(strm);
                memset(strm, 0, sizeof(z_stream));
                return inflateInit_(strm, ZLIB_VERSION, static_cast<int>(sizeof(z_stream)));
            }
        }
        LeaveCriticalSection(&g_hdb_cs);
    }
    return inflateInit_(strm, ZLIB_VERSION, static_cast<int>(sizeof(z_stream)));
}

static int hdb_zlib_pool_inflate_end(z_streamp strm, bool can_pool) {
    if (!strm) return Z_STREAM_ERROR;
    if (g_hdb_cfg.fast_zlib_pool && can_pool && strm->state != nullptr) {
        hdb_ensure_cs();
        EnterCriticalSection(&g_hdb_cs);
        for (uint32_t i = 0; i < HDB_ZLIB_POOL_SIZE; ++i) {
            if (!g_hdb_inf_pool[i].used) {
                g_hdb_inf_pool[i].used = true;
                g_hdb_inf_pool[i].strm = *strm;
                g_hdb_inf_pool[i].strm.next_in   = nullptr;
                g_hdb_inf_pool[i].strm.avail_in  = 0;
                g_hdb_inf_pool[i].strm.next_out  = nullptr;
                g_hdb_inf_pool[i].strm.avail_out = 0;
                g_hdb_inf_pool[i].strm.msg       = nullptr;
                LeaveCriticalSection(&g_hdb_cs);
                strm->state = nullptr;
                return Z_OK;
            }
        }
        LeaveCriticalSection(&g_hdb_cs);
    }
    return inflateEnd(strm);
}

static void hdb_zlib_pool_shutdown() {
    hdb_ensure_cs();
    EnterCriticalSection(&g_hdb_cs);
    for (uint32_t i = 0; i < HDB_ZLIB_POOL_SIZE; ++i) {
        if (g_hdb_def_pool[i].used) {
            deflateEnd(&g_hdb_def_pool[i].strm);
            g_hdb_def_pool[i].used = false;
        }
        if (g_hdb_inf_pool[i].used) {
            inflateEnd(&g_hdb_inf_pool[i].strm);
            g_hdb_inf_pool[i].used = false;
        }
    }
    LeaveCriticalSection(&g_hdb_cs);
}

// =============================================================================
// 3. O(1) B-Team UID Hash Tables + Generation-Stamped Pointer Cache (80 KB)
// =============================================================================
static constexpr uint32_t HDB_BTEAM_HASH_SZ   = 1024u;
static constexpr uint32_t HDB_BTEAM_HASH_MASK = HDB_BTEAM_HASH_SZ - 1u;
static constexpr uint32_t HDB_BTEAM_PTR_SZ    = 4096u;
static constexpr uint32_t HDB_BTEAM_PTR_MASK  = HDB_BTEAM_PTR_SZ - 1u;

struct HdbUidPairSlot {
    int32_t key_uid; // 0 = empty
    int32_t val_uid;
};

struct HdbBTeamPtrSlot {
    uintptr_t team_ptr;
    int32_t   club_uid;
    uint32_t  gen;
    void*     resolved_team; // nullptr allowed (negative cache)
};

static HdbUidPairSlot  g_hdb_b2p_hash[HDB_BTEAM_HASH_SZ]    = {};
static HdbUidPairSlot  g_hdb_p2b_hash[HDB_BTEAM_HASH_SZ]    = {};
static volatile LONG   g_hdb_bteam_hash_ready               = 0;
static HdbBTeamPtrSlot g_hdb_bt_parent_ptr[HDB_BTEAM_PTR_SZ]= {};
static HdbBTeamPtrSlot g_hdb_bt_child_ptr[HDB_BTEAM_PTR_SZ] = {};

static inline uint32_t hdb_mix32(uint32_t x) {
    x ^= x >> 16;
    x *= 0x85EBCA6Bu;
    x ^= x >> 13;
    x *= 0xC2B2AE35u;
    x ^= x >> 16;
    return x;
}

static inline void hdb_bteam_hash_insert(HdbUidPairSlot* tbl, int32_t k, int32_t v) {
    if (k <= 0 || v <= 0) return;
    uint32_t idx = hdb_mix32(static_cast<uint32_t>(k)) & HDB_BTEAM_HASH_MASK;
    for (uint32_t step = 0; step < HDB_BTEAM_HASH_SZ; ++step) {
        if (tbl[idx].key_uid == 0 || tbl[idx].key_uid == k) {
            if (tbl[idx].key_uid == 0) {
                tbl[idx].key_uid = k;
                tbl[idx].val_uid = v;
            }
            return;
        }
        idx = (idx + 1u) & HDB_BTEAM_HASH_MASK;
    }
}

static inline int32_t hdb_bteam_hash_probe(const HdbUidPairSlot* tbl, int32_t k) {
    if (k <= 0) return 0;
    uint32_t idx = hdb_mix32(static_cast<uint32_t>(k)) & HDB_BTEAM_HASH_MASK;
    for (uint32_t step = 0; step < HDB_BTEAM_HASH_SZ; ++step) {
        int32_t cur = tbl[idx].key_uid;
        if (cur == 0) return 0;
        if (cur == k) {
            g_hdb_stats.bteam_uid_hits.fetch_add(1u, std::memory_order_relaxed);
            return tbl[idx].val_uid;
        }
        idx = (idx + 1u) & HDB_BTEAM_HASH_MASK;
    }
    return 0;
}

static inline bool hdb_bteam_ptr_cache_get(HdbBTeamPtrSlot* tbl, void* team, int32_t live_club_uid, void** out_res) {
    if (!g_hdb_cfg.fast_bteam_cache || !team) return false;
    const uint32_t gen = g_huge_db_cache_gen.load(std::memory_order_acquire);
    const uintptr_t tp = reinterpret_cast<uintptr_t>(team);
    const uint32_t idx = hdb_mix32(static_cast<uint32_t>(tp >> 3)) & HDB_BTEAM_PTR_MASK;
    const HdbBTeamPtrSlot& s = tbl[idx];
    if (s.gen == gen && s.team_ptr == tp && s.club_uid == live_club_uid) {
        if (out_res) *out_res = s.resolved_team;
        g_hdb_stats.bteam_ptr_hits.fetch_add(1u, std::memory_order_relaxed);
        return true;
    }
    g_hdb_stats.bteam_ptr_misses.fetch_add(1u, std::memory_order_relaxed);
    return false;
}

static inline void hdb_bteam_ptr_cache_put(HdbBTeamPtrSlot* tbl, void* team, int32_t live_club_uid, void* res) {
    if (!g_hdb_cfg.fast_bteam_cache || !team) return;
    const uint32_t gen = g_huge_db_cache_gen.load(std::memory_order_acquire);
    const uintptr_t tp = reinterpret_cast<uintptr_t>(team);
    const uint32_t idx = hdb_mix32(static_cast<uint32_t>(tp >> 3)) & HDB_BTEAM_PTR_MASK;
    tbl[idx].team_ptr      = tp;
    tbl[idx].club_uid      = live_club_uid;
    tbl[idx].resolved_team = res;
    tbl[idx].gen           = gen;
}

// =============================================================================
// 4. Bounded 2048-Slot GetFileAttributesW Negative+Positive Stat Cache (~192 KB)
// =============================================================================
static constexpr uint32_t HDB_STAT_CACHE_SLOTS = 2048u;
static constexpr uint32_t HDB_STAT_CACHE_MASK  = HDB_STAT_CACHE_SLOTS - 1u;
static constexpr DWORD    HDB_STAT_TTL_MS      = 30000u; // 30s TTL for external FS freshness

struct HdbStatEntry {
    uint32_t hash;
    uint32_t gen;
    DWORD    ts_ms;
    DWORD    attrs;
    DWORD    last_err;
    uint16_t path_len;
    wchar_t  path[260];
};

static HdbStatEntry*         g_hdb_stat_table  = nullptr;
static std::atomic<uint32_t> g_hdb_stat_gen{ 1u };
static SRWLOCK               g_hdb_stat_srw    = SRWLOCK_INIT;

using HdbGetFileAttrW_t  = DWORD (WINAPI*)(LPCWSTR);
using HdbCreateDirW_t    = BOOL  (WINAPI*)(LPCWSTR, LPSECURITY_ATTRIBUTES);
using HdbRemoveDirW_t    = BOOL  (WINAPI*)(LPCWSTR);

static HdbGetFileAttrW_t g_orig_hdb_get_file_attr_w = nullptr;
static HdbCreateDirW_t   g_orig_hdb_create_dir_w    = nullptr;
static HdbRemoveDirW_t   g_orig_hdb_remove_dir_w    = nullptr;

static inline bool hdb_stat_is_mutable_wpath(const wchar_t* path, size_t len) {
    if (!path || len == 0 || len >= 259) return true;
    // Bypass any save, temp, cache, json, ini, or log path so writes are 100% coherent!
    if (len >= 3 && (_wcsicmp(path + len - 3, L".fm") == 0)) return true;
    if (len >= 4) {
        const wchar_t* ext4 = path + len - 4;
        if (_wcsicmp(ext4, L".qfm") == 0 || _wcsicmp(ext4, L".cmt") == 0 ||
            _wcsicmp(ext4, L".tmp") == 0 || _wcsicmp(ext4, L".sav") == 0 ||
            _wcsicmp(ext4, L".log") == 0 || _wcsicmp(ext4, L".ini") == 0 ||
            _wcsicmp(ext4, L".dmp") == 0 || _wcsicmp(ext4, L".bak") == 0) {
            return true;
        }
    }
    if (len >= 5 && _wcsicmp(path + len - 5, L".json") == 0) return true;
    // Quick substring check for mutable folders (\temp\, \games\, \saves\, \backups\, \screenshots\)
    for (size_t i = 0; i + 5 < len; ++i) {
        wchar_t c = path[i];
        if (c == L'\\' || c == L'/') {
            if (_wcsnicmp(path + i + 1, L"temp", 4) == 0 ||
                _wcsnicmp(path + i + 1, L"games", 5) == 0 ||
                _wcsnicmp(path + i + 1, L"saves", 5) == 0 ||
                _wcsnicmp(path + i + 1, L"backup", 6) == 0 ||
                _wcsnicmp(path + i + 1, L"dof_saves", 9) == 0 ||
                _wcsnicmp(path + i + 1, L"v055_saves", 10) == 0) {
                return true;
            }
        }
    }
    return false;
}

static inline uint32_t hdb_hash_wpath_ci(const wchar_t* p, size_t len) {
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < len; ++i) {
        wchar_t ch = p[i];
        if (ch >= L'A' && ch <= L'Z') ch = static_cast<wchar_t>(ch + (L'a' - L'A'));
        else if (ch == L'/') ch = L'\\';
        h ^= static_cast<uint32_t>(ch);
        h *= 16777619u;
    }
    return h ? h : 1u;
}

static inline void hdb_stat_cache_invalidate_path(const wchar_t* path) {
    if (path && path[0]) {
        hdb_gfx_index_on_fs_mutation(path);
        hdb_pks_mdt_invalidate_path(path);
        hdb_skin_invalidate_path(path);
    }
    if (!g_hdb_stat_table || !path || !path[0]) return;
    size_t len = wcslen(path);
    if (len == 0 || len >= 259) {
        g_hdb_stat_gen.fetch_add(1u, std::memory_order_acq_rel);
        g_hdb_stats.stat_cache_invalidations.fetch_add(1u, std::memory_order_relaxed);
        return;
    }
    uint32_t h = hdb_hash_wpath_ci(path, len);
    uint32_t idx = h & HDB_STAT_CACHE_MASK;
    AcquireSRWLockExclusive(&g_hdb_stat_srw);
    if (g_hdb_stat_table && g_hdb_stat_table[idx].hash == h) {
        g_hdb_stat_table[idx].gen = 0u;
    }
    ReleaseSRWLockExclusive(&g_hdb_stat_srw);
    g_hdb_stats.stat_cache_invalidations.fetch_add(1u, std::memory_order_relaxed);
}

static inline void hdb_stat_cache_invalidate_all() {
    g_hdb_stat_gen.fetch_add(1u, std::memory_order_acq_rel);
    g_hdb_stats.stat_cache_invalidations.fetch_add(1u, std::memory_order_relaxed);
}

static bool hdb_stat_cache_ensure_table() {
    if (g_hdb_stat_table) return true;
    AcquireSRWLockExclusive(&g_hdb_stat_srw);
    if (!g_hdb_stat_table) {
        g_hdb_stat_table = reinterpret_cast<HdbStatEntry*>(
            VirtualAlloc(nullptr, HDB_STAT_CACHE_SLOTS * sizeof(HdbStatEntry),
                         MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    }
    ReleaseSRWLockExclusive(&g_hdb_stat_srw);
    return g_hdb_stat_table != nullptr;
}

static DWORD WINAPI hook_hdb_get_file_attributes_w(LPCWSTR lpFileName) {
    auto orig_fn = g_orig_hdb_get_file_attr_w ? g_orig_hdb_get_file_attr_w : &GetFileAttributesW;
    if (!lpFileName || !lpFileName[0]) {
        return orig_fn(lpFileName);
    }
    // Module 47 (Era Profile & Graphics Delta Overlay): check DB profile redirect or Era Graphics Slot 1 first!
    if (era_should_block_legacy_lnc_w(lpFileName)) {
        SetLastError(ERROR_FILE_NOT_FOUND);
        return INVALID_FILE_ATTRIBUTES;
    }
    wchar_t era_redir[MAX_PATH] = {};
    if (era_try_redirect_db_read_w(lpFileName, era_redir, MAX_PATH, false)) {
        return orig_fn(era_redir);
    }
    if (era_try_redirect_gfx_read_w(lpFileName, era_redir, MAX_PATH)) {
        if (g_hdb_cfg.fast_graphics_dir_index) {
            DWORD ov_attrs = INVALID_FILE_ATTRIBUTES;
            DWORD ov_err   = NO_ERROR;
            if (hdb_gfx_index_lookup(era_redir, &ov_attrs, &ov_err)) {
                if (ov_attrs == INVALID_FILE_ATTRIBUTES) SetLastError(ov_err);
                return ov_attrs;
            }
        }
        return orig_fn(era_redir);
    }
    // Module 45B Fast-Path: O(1) Full Directory-Entry Index for data\graphics (700k+ files, 0 syscalls!)
    if (g_hdb_cfg.fast_graphics_dir_index) {
        DWORD gfx_attrs = INVALID_FILE_ATTRIBUTES;
        DWORD gfx_err   = NO_ERROR;
        if (hdb_gfx_index_lookup(lpFileName, &gfx_attrs, &gfx_err)) {
            if (gfx_attrs == INVALID_FILE_ATTRIBUTES) SetLastError(gfx_err);
            return gfx_attrs;
        }
    }
    if (!g_hdb_cfg.fast_stat_cache) {
        return orig_fn(lpFileName);
    }
    const size_t len = wcslen(lpFileName);
    if (hdb_stat_is_mutable_wpath(lpFileName, len) || !hdb_stat_cache_ensure_table()) {
        g_hdb_stats.stat_cache_bypasses.fetch_add(1u, std::memory_order_relaxed);
        return orig_fn(lpFileName);
    }

    const uint32_t h   = hdb_hash_wpath_ci(lpFileName, len);
    const uint32_t idx = h & HDB_STAT_CACHE_MASK;
    const uint32_t gen = g_hdb_stat_gen.load(std::memory_order_acquire);
    const DWORD    now = GetTickCount();

    AcquireSRWLockShared(&g_hdb_stat_srw);
    if (g_hdb_stat_table) {
        const HdbStatEntry& e = g_hdb_stat_table[idx];
        if (e.gen == gen && e.hash == h && e.path_len == static_cast<uint16_t>(len) &&
            (now - e.ts_ms) < HDB_STAT_TTL_MS && _wcsicmp(e.path, lpFileName) == 0) {
            DWORD attrs = e.attrs;
            DWORD err   = e.last_err;
            ReleaseSRWLockShared(&g_hdb_stat_srw);
            g_hdb_stats.stat_cache_hits.fetch_add(1u, std::memory_order_relaxed);
            if (attrs == INVALID_FILE_ATTRIBUTES) SetLastError(err);
            return attrs;
        }
    }
    ReleaseSRWLockShared(&g_hdb_stat_srw);

    DWORD attrs = orig_fn(lpFileName);
    DWORD err   = (attrs == INVALID_FILE_ATTRIBUTES) ? GetLastError() : NO_ERROR;
    g_hdb_stats.stat_cache_misses.fetch_add(1u, std::memory_order_relaxed);

    AcquireSRWLockExclusive(&g_hdb_stat_srw);
    if (g_hdb_stat_table) {
        HdbStatEntry& w = g_hdb_stat_table[idx];
        w.hash     = h;
        w.gen      = g_hdb_stat_gen.load(std::memory_order_acquire);
        w.ts_ms    = now;
        w.attrs    = attrs;
        w.last_err = err;
        w.path_len = static_cast<uint16_t>(len);
        memcpy(w.path, lpFileName, (len + 1u) * sizeof(wchar_t));
    }
    ReleaseSRWLockExclusive(&g_hdb_stat_srw);
    if (attrs == INVALID_FILE_ATTRIBUTES) SetLastError(err);
    return attrs;
}

static BOOL WINAPI hook_hdb_create_dir_w(LPCWSTR lpPath, LPSECURITY_ATTRIBUTES lpSec) {
    BOOL ok = g_orig_hdb_create_dir_w ? g_orig_hdb_create_dir_w(lpPath, lpSec) : CreateDirectoryW(lpPath, lpSec);
    if (ok && lpPath) hdb_stat_cache_invalidate_path(lpPath);
    return ok;
}

static BOOL WINAPI hook_hdb_remove_dir_w(LPCWSTR lpPath) {
    BOOL ok = g_orig_hdb_remove_dir_w ? g_orig_hdb_remove_dir_w(lpPath) : RemoveDirectoryW(lpPath);
    if (ok && lpPath) hdb_stat_cache_invalidate_path(lpPath);
    return ok;
}

static void hdb_stat_cache_shutdown() {
    AcquireSRWLockExclusive(&g_hdb_stat_srw);
    if (g_hdb_stat_table) {
        VirtualFree(g_hdb_stat_table, 0, MEM_RELEASE);
        g_hdb_stat_table = nullptr;
    }
    ReleaseSRWLockExclusive(&g_hdb_stat_srw);
}

// =============================================================================
// 5. Safe Processing-Mode UI & Background-Tick Throttling (Opt-In Holiday Mode)
// =============================================================================
// v0.6.2 Hardened State Machine (DEFAULT OFF in INI & C++ to guarantee 0 UI stutter!):
//   - Even when explicitly enabled (throttle_ui_on_continue=1):
//     * Requires >= 2 consecutive rapid date advances (within 350 ms) so a normal
//       single Continue click NEVER triggers 15 FPS UI throttling!
//     * Exits IMMEDIATELY on ANY user input (clicks, keys, mouse move, wheel),
//       ANY live match / replay / Pixel 2.5D state, Main Menu, or 250 ms idle.
struct HdbProcessingThrottleState {
    uint32_t last_game_date;
    DWORD    last_date_change_ms;
    DWORD    last_user_input_ms;
    DWORD    last_blit_allowed_ms;
    bool     quiet_active;
    uint32_t rapid_tick_streak;
};

static HdbProcessingThrottleState g_hdb_proc_ui = { 0u, 0u, 0u, 0u, false, 0u };
static constexpr DWORD HDB_PROC_QUIET_TIMEOUT_MS = 250u;
static constexpr DWORD HDB_PROC_RAPID_WINDOW_MS  = 350u;
static constexpr DWORD HDB_PROC_INPUT_GRACE_MS   = 250u;
static constexpr DWORD HDB_PROC_BLIT_INTERVAL_MS = 66u;  // ~15 FPS progress bar during multi-day holiday
static constexpr DWORD HDB_PROC_POLL_INTERVAL_MS = 600u; // Slow non-critical UI polling during processing

static inline bool hdb_processing_update_pure(HdbProcessingThrottleState* st,
                                              uint32_t cur_game_date,
                                              DWORD now_ms,
                                              bool in_live_match,
                                              bool in_main_menu,
                                              bool enabled,
                                              bool* out_just_exited = nullptr) {
    if (out_just_exited) *out_just_exited = false;
    if (!st) return false;
    if (!enabled || in_live_match || in_main_menu) {
        if (st->quiet_active) {
            st->quiet_active = false;
            if (out_just_exited) *out_just_exited = true;
        }
        st->rapid_tick_streak = 0u;
        if (cur_game_date != 0u) st->last_game_date = cur_game_date;
        return false;
    }
    if (cur_game_date != 0u && st->last_game_date != 0u && cur_game_date != st->last_game_date) {
        if (st->last_date_change_ms != 0u && (now_ms - st->last_date_change_ms) <= HDB_PROC_RAPID_WINDOW_MS) {
            st->rapid_tick_streak++;
        } else {
            st->rapid_tick_streak = 1u;
        }
        st->last_game_date      = cur_game_date;
        st->last_date_change_ms = now_ms;
    } else if (st->last_game_date == 0u && cur_game_date != 0u) {
        st->last_game_date = cur_game_date;
    }

    const bool within_rapid_win     = (st->last_date_change_ms != 0u &&
                                       (now_ms - st->last_date_change_ms) <= HDB_PROC_RAPID_WINDOW_MS);
    const bool date_recently_ticked = (st->rapid_tick_streak >= 2u &&
                                       st->last_date_change_ms != 0u &&
                                       (now_ms - st->last_date_change_ms) <= HDB_PROC_QUIET_TIMEOUT_MS);
    const bool input_quiet          = (st->last_user_input_ms == 0u ||
                                       (now_ms - st->last_user_input_ms) >= HDB_PROC_INPUT_GRACE_MS);
    const bool want_quiet           = date_recently_ticked && input_quiet;
    if (!within_rapid_win) st->rapid_tick_streak = 0u;
    if (st->quiet_active && !want_quiet) {
        if (out_just_exited) *out_just_exited = true;
    }
    st->quiet_active = want_quiet;
    return want_quiet;
}

static inline bool hdb_should_throttle_blit_pure(HdbProcessingThrottleState* st,
                                                 DWORD now_ms,
                                                 bool in_live_match,
                                                 bool in_main_menu,
                                                 bool enabled) {
    if (!st || !enabled || in_live_match || in_main_menu || !st->quiet_active) {
        if (st) st->last_blit_allowed_ms = now_ms;
        return false;
    }
    if ((now_ms - st->last_blit_allowed_ms) < HDB_PROC_BLIT_INTERVAL_MS) {
        return true; // Skip redundant intermediate progress-bar GDI blit!
    }
    st->last_blit_allowed_ms = now_ms;
    return false;
}

static inline void hdb_notify_user_input(HWND hwnd) {
    DWORD now = GetTickCount();
    g_hdb_proc_ui.last_user_input_ms = now;
    g_hdb_proc_ui.rapid_tick_streak  = 0u;
    if (g_hdb_proc_ui.quiet_active) {
        g_hdb_proc_ui.quiet_active = false;
        if (hwnd && IsWindow(hwnd)) InvalidateRect(hwnd, nullptr, FALSE);
    }
}

static inline bool hdb_is_processing_quiet_live(bool in_live_match, bool in_main_menu, HWND repaint_hwnd = nullptr) {
    if (!g_hdb_cfg.throttle_ui_on_continue) return false;
    const bool eff_match = in_live_match || g_hdb_any_match_active.load(std::memory_order_acquire);
    uint32_t gdate = 0u;
    if (g_in_fm2006_host) {
        gdate = *reinterpret_cast<const uint32_t*>(0x014EAB38u);
    }
    bool just_exited = false;
    bool q = hdb_processing_update_pure(&g_hdb_proc_ui, gdate, GetTickCount(),
                                        eff_match, in_main_menu,
                                        g_hdb_cfg.throttle_ui_on_continue, &just_exited);
    if (just_exited && repaint_hwnd && IsWindow(repaint_hwnd)) {
        InvalidateRect(repaint_hwnd, nullptr, FALSE);
    }
    return q;
}

static inline bool hdb_should_skip_progress_blit_live(bool in_live_match, bool in_main_menu, HWND /*repaint_hwnd*/ = nullptr) {
    if (!g_hdb_cfg.throttle_ui_on_continue) return false;
    const bool eff_match = in_live_match || g_hdb_any_match_active.load(std::memory_order_acquire);
    // Pass repaint_hwnd=nullptr: NEVER trigger recursive InvalidateRect from inside StretchDIBits!
    if (!hdb_is_processing_quiet_live(eff_match, in_main_menu, nullptr)) return false;
    if (hdb_should_throttle_blit_pure(&g_hdb_proc_ui, GetTickCount(), eff_match, in_main_menu, true)) {
        g_hdb_stats.ui_blits_throttled.fetch_add(1u, std::memory_order_relaxed);
        return true;
    }
    return false;
}

// =============================================================================
// 7. Module 45B — Universal 256 KB Read Buffer for FILE_STREAM::read (<= 4 MB)
// =============================================================================
static constexpr uint32_t HDB_RSTREAM_SLOTS     = 16u;
static constexpr uint32_t HDB_RSTREAM_BUF_BYTES = 256u * 1024u; // 256 KB/slot -> 4.0 MB max RAM

using HdbRawReadFn  = uint32_t (__thiscall*)(void* fs, void* buf, uint32_t size, uint32_t count);
using HdbCrtFseekFn = int32_t  (__cdecl*)(void* fp, int32_t offset, int32_t origin);

struct HdbReadStreamSlot {
    volatile uint32_t active;
    void*             fs;
    DWORD             owner_tid;
    uint8_t*          buf;
    uint32_t          buf_pos;
    uint32_t          buf_len;
    int32_t           win_file_off; // absolute file byte offset of buf[0], or -1 if unknown
    int32_t           header_base;  // *(int32_t*)(fs + 0x38)
    bool              big_endian;
    bool              eof_hit;
    bool              had_error;
};

static HdbReadStreamSlot           g_hdb_rslots[HDB_RSTREAM_SLOTS] = {};
static HdbReadStreamSlot* volatile g_hdb_rslot_mru                 = nullptr;
static volatile LONG               g_hdb_rslot_active_cnt          = 0;

static inline HdbReadStreamSlot* hdb_rstream_find(void* fs) {
    if (!fs || g_hdb_rslot_active_cnt <= 0) return nullptr;
    const DWORD tid = GetCurrentThreadId();
    HdbReadStreamSlot* m = g_hdb_rslot_mru;
    if (m && m->active && m->fs == fs && m->owner_tid == tid) return m;
    for (uint32_t i = 0u; i < HDB_RSTREAM_SLOTS; ++i) {
        if (g_hdb_rslots[i].active && g_hdb_rslots[i].fs == fs && g_hdb_rslots[i].owner_tid == tid) {
            g_hdb_rslot_mru = &g_hdb_rslots[i];
            return &g_hdb_rslots[i];
        }
    }
    return nullptr;
}

static bool hdb_rstream_attach(void* fs, int32_t cur_abs_pos, int32_t header_base, bool big_endian) {
    if (!g_hdb_cfg.fast_read_buf_256k || !fs) return false;
    hdb_ensure_cs();
    EnterCriticalSection(&g_hdb_cs);
    for (uint32_t i = 0u; i < HDB_RSTREAM_SLOTS; ++i) {
        if (g_hdb_rslots[i].active && g_hdb_rslots[i].fs == fs) {
            g_hdb_rslots[i].buf_pos      = 0u;
            g_hdb_rslots[i].buf_len      = 0u;
            g_hdb_rslots[i].win_file_off = cur_abs_pos;
            g_hdb_rslots[i].header_base  = header_base;
            g_hdb_rslots[i].big_endian   = big_endian;
            g_hdb_rslots[i].eof_hit      = false;
            g_hdb_rslots[i].had_error    = false;
            g_hdb_rslots[i].owner_tid    = GetCurrentThreadId();
            g_hdb_rslot_mru              = &g_hdb_rslots[i];
            LeaveCriticalSection(&g_hdb_cs);
            return true;
        }
    }
    HdbReadStreamSlot* slot = nullptr;
    for (uint32_t i = 0u; i < HDB_RSTREAM_SLOTS; ++i) {
        if (!g_hdb_rslots[i].active) { slot = &g_hdb_rslots[i]; break; }
    }
    if (!slot) {
        LeaveCriticalSection(&g_hdb_cs);
        return false;
    }
    if (!slot->buf) {
        slot->buf = reinterpret_cast<uint8_t*>(
            VirtualAlloc(nullptr, HDB_RSTREAM_BUF_BYTES, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        if (!slot->buf) {
            LeaveCriticalSection(&g_hdb_cs);
            return false;
        }
    }
    slot->fs           = fs;
    slot->owner_tid    = GetCurrentThreadId();
    slot->buf_pos      = 0u;
    slot->buf_len      = 0u;
    slot->win_file_off = cur_abs_pos;
    slot->header_base  = header_base;
    slot->big_endian   = big_endian;
    slot->eof_hit      = false;
    slot->had_error    = false;
    MemoryBarrier();
    slot->active       = 1u;
    InterlockedIncrement(&g_hdb_rslot_active_cnt);
    g_hdb_rslot_mru = slot;
    LeaveCriticalSection(&g_hdb_cs);
    return true;
}

static inline void hdb_rstream_sync_slot(HdbReadStreamSlot* rs, HdbCrtFseekFn crt_fseek_fn) {
    if (!rs || !rs->active) return;
    if (rs->buf_len > rs->buf_pos && rs->fs && crt_fseek_fn) {
        void* fp = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(rs->fs) + 0x10);
        if (fp) {
            int32_t unread = static_cast<int32_t>(rs->buf_len - rs->buf_pos);
            crt_fseek_fn(fp, -unread, 1 /*SEEK_CUR*/);
        }
    }
    rs->buf_pos      = 0u;
    rs->buf_len      = 0u;
    rs->win_file_off = -1;
    rs->eof_hit      = false;
}

static inline void hdb_rstream_sync_if_attached(void* fs, HdbCrtFseekFn crt_fseek_fn) {
    if (!fs || g_hdb_rslot_active_cnt <= 0) return;
    if (HdbReadStreamSlot* rs = hdb_rstream_find(fs)) {
        hdb_rstream_sync_slot(rs, crt_fseek_fn);
    }
}

static void hdb_rstream_detach(void* fs) {
    if (!fs || g_hdb_rslot_active_cnt <= 0) return;
    HdbReadStreamSlot* rs = hdb_rstream_find(fs);
    if (!rs) return;
    hdb_ensure_cs();
    EnterCriticalSection(&g_hdb_cs);
    if (g_hdb_rslot_mru == rs) g_hdb_rslot_mru = nullptr;
    rs->active       = 0u;
    MemoryBarrier();
    rs->fs           = nullptr;
    rs->buf_pos      = 0u;
    rs->buf_len      = 0u;
    rs->win_file_off = -1;
    rs->eof_hit      = false;
    rs->had_error    = false;
    InterlockedDecrement(&g_hdb_rslot_active_cnt);
    LeaveCriticalSection(&g_hdb_cs);
}

static bool hdb_rstream_try_read(void* fs, void* dst, int32_t n, int32_t* out_got,
                                 HdbRawReadFn raw_read_fn, bool* out_handled, bool* out_io_err) {
    if (out_handled) *out_handled = false;
    if (out_io_err)  *out_io_err  = false;
    if (!fs || g_hdb_rslot_active_cnt <= 0) return false;
    HdbReadStreamSlot* rs = hdb_rstream_find(fs);
    if (!rs || !rs->buf) return false;
    if (out_handled) *out_handled = true;

    if (n <= 0) {
        if (out_got) *out_got = 0;
        return true;
    }
    if (!dst || !raw_read_fn) {
        if (out_got) *out_got = 0;
        return false;
    }

    uint8_t* d = reinterpret_cast<uint8_t*>(dst);
    int32_t rem = n;
    int32_t total = 0;
    while (rem > 0) {
        uint32_t avail = rs->buf_len - rs->buf_pos;
        if (avail > 0u) {
            uint32_t take = (static_cast<uint32_t>(rem) < avail) ? static_cast<uint32_t>(rem) : avail;
            const uint8_t* s = rs->buf + rs->buf_pos;
            if (take == 1u)      { d[0] = s[0]; }
            else if (take == 2u) { memcpy(d, s, 2); }
            else if (take == 4u) { memcpy(d, s, 4); }
            else                 { memcpy(d, s, take); }
            rs->buf_pos += take;
            d           += take;
            total       += static_cast<int32_t>(take);
            rem         -= static_cast<int32_t>(take);
            continue;
        }
        // Buffer empty: advance tracked window offset across consumed window
        if (rs->win_file_off >= 0) {
            rs->win_file_off += static_cast<int32_t>(rs->buf_len);
        }
        rs->buf_pos = 0u;
        rs->buf_len = 0u;

        // Large contiguous request >= 256 KB: direct read into destination (zero extra copy!)
        if (static_cast<uint32_t>(rem) >= HDB_RSTREAM_BUF_BYTES) {
            uint32_t got = raw_read_fn(fs, d, 1u, static_cast<uint32_t>(rem));
            g_hdb_stats.rbuf_refills.fetch_add(1u, std::memory_order_relaxed);
            if (rs->win_file_off >= 0) rs->win_file_off += static_cast<int32_t>(got);
            d     += got;
            total += static_cast<int32_t>(got);
            rem   -= static_cast<int32_t>(got);
            if (got == 0u || rem > 0) {
                rs->eof_hit = true;
                break;
            }
            continue;
        }

        // Refill 256 KB buffer in one single raw_fread
        uint32_t got = raw_read_fn(fs, rs->buf, 1u, HDB_RSTREAM_BUF_BYTES);
        g_hdb_stats.rbuf_refills.fetch_add(1u, std::memory_order_relaxed);
        rs->buf_pos = 0u;
        rs->buf_len = got;
        if (got == 0u) {
            rs->eof_hit = true;
            break;
        }
    }

    if (out_got) *out_got = total;
    g_hdb_stats.rbuf_read_calls.fetch_add(1u, std::memory_order_relaxed);
    g_hdb_stats.rbuf_bytes_served.fetch_add(static_cast<uint64_t>(total), std::memory_order_relaxed);

    // Check VC2003 CRT FILE::_flag (+0x0C): bit 0x20 = _IOERR, bit 0x10 = _IOEOF
    bool crt_err = false;
    if (total < n && g_in_fm2006_host) {
        void* fp = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(fs) + 0x10);
        if (fp) {
            const uint8_t fl = *reinterpret_cast<const uint8_t*>(reinterpret_cast<const uint8_t*>(fp) + 0x0C);
            if ((fl & 0x20u) != 0u) crt_err = true;
        }
    }
    if (crt_err) {
        rs->had_error = true;
        if (out_io_err) *out_io_err = true;
        return false;
    }
    return (total == n) || (total > 0 && rs->eof_hit);
}

static bool hdb_rstream_try_seek(void* fs, int32_t rel_off, HdbCrtFseekFn crt_fseek_fn, bool* out_handled) {
    if (out_handled) *out_handled = false;
    if (!fs || g_hdb_rslot_active_cnt <= 0) return false;
    HdbReadStreamSlot* rs = hdb_rstream_find(fs);
    if (!rs) return false;
    int32_t target = rs->header_base + rel_off;
    if (target < 0) target = 0;
    if (rs->win_file_off >= 0 && rs->buf_len > 0u &&
        target >= rs->win_file_off &&
        target <= rs->win_file_off + static_cast<int32_t>(rs->buf_len)) {
        rs->buf_pos = static_cast<uint32_t>(target - rs->win_file_off);
        rs->eof_hit = false;
        g_hdb_stats.rbuf_inbuf_seeks.fetch_add(1u, std::memory_order_relaxed);
        if (out_handled) *out_handled = true;
        return true;
    }
    hdb_rstream_sync_slot(rs, crt_fseek_fn);
    return false;
}

static void hdb_rstream_note_external_seek(void* fs, int32_t rel_off) {
    if (!fs || g_hdb_rslot_active_cnt <= 0) return;
    if (HdbReadStreamSlot* rs = hdb_rstream_find(fs)) {
        int32_t target = rs->header_base + rel_off;
        rs->win_file_off = (target >= 0) ? target : 0;
        rs->buf_pos      = 0u;
        rs->buf_len      = 0u;
        rs->eof_hit      = false;
    }
}

static int32_t hdb_rstream_try_tell(void* fs, HdbCrtFseekFn crt_fseek_fn, bool* out_handled) {
    if (out_handled) *out_handled = false;
    if (!fs || g_hdb_rslot_active_cnt <= 0) return -1;
    HdbReadStreamSlot* rs = hdb_rstream_find(fs);
    if (!rs) return -1;
    if (rs->win_file_off >= 0) {
        if (out_handled) *out_handled = true;
        return (rs->win_file_off + static_cast<int32_t>(rs->buf_pos)) - rs->header_base;
    }
    hdb_rstream_sync_slot(rs, crt_fseek_fn);
    return -1;
}

static bool hdb_rstream_try_is_eof(void* fs, bool* out_handled) {
    if (out_handled) *out_handled = false;
    if (!fs || g_hdb_rslot_active_cnt <= 0) return true;
    HdbReadStreamSlot* rs = hdb_rstream_find(fs);
    if (!rs) return true;
    if (out_handled) *out_handled = true;
    if (rs->buf_pos < rs->buf_len) return false;
    if (rs->eof_hit) return true;
    if (g_in_fm2006_host) {
        void* fp = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(fs) + 0x10);
        if (!fp) return true;
        return ((*reinterpret_cast<const uint8_t*>(reinterpret_cast<const uint8_t*>(fp) + 0x0C)) & 0x10u) != 0u;
    }
    return false;
}

static void hdb_rstream_shutdown() {
    hdb_ensure_cs();
    EnterCriticalSection(&g_hdb_cs);
    g_hdb_rslot_mru = nullptr;
    for (uint32_t i = 0u; i < HDB_RSTREAM_SLOTS; ++i) {
        if (g_hdb_rslots[i].active) {
            g_hdb_rslots[i].active = 0u;
            InterlockedDecrement(&g_hdb_rslot_active_cnt);
        }
        if (g_hdb_rslots[i].buf) {
            VirtualFree(g_hdb_rslots[i].buf, 0, MEM_RELEASE);
            g_hdb_rslots[i].buf = nullptr;
        }
        g_hdb_rslots[i].fs = nullptr;
    }
    LeaveCriticalSection(&g_hdb_cs);
}

// Pure standalone 256 KB buffered reader for unit/fuzz/roundtrip verification
struct HdbPureReadBuffer {
    uint8_t* buf;
    uint32_t cap;
    uint32_t pos;
    uint32_t len;
    int64_t  win_off;
    uint32_t raw_reads;
    uint32_t inbuf_seeks;
    bool     eof_hit;
    bool     failed;
};

using HdbPureSrcReadFn = bool (*)(uint8_t* dst, uint32_t req, uint32_t* out_got, void* ctx);
using HdbPureSrcSeekFn = bool (*)(int64_t abs_pos, void* ctx);

static inline bool hdb_pure_rbuf_read(HdbPureReadBuffer* r, uint8_t* dst, uint32_t n, uint32_t* out_got,
                                      HdbPureSrcReadFn src_read, void* ctx) {
    if (out_got) *out_got = 0u;
    if (!r || !r->buf || r->failed) return false;
    if (n == 0u) return true;
    uint32_t rem = n, total = 0u;
    while (rem > 0u) {
        uint32_t avail = r->len - r->pos;
        if (avail > 0u) {
            uint32_t take = (rem < avail) ? rem : avail;
            memcpy(dst + total, r->buf + r->pos, take);
            r->pos += take;
            total  += take;
            rem    -= take;
            continue;
        }
        r->win_off += static_cast<int64_t>(r->len);
        r->pos = 0u; r->len = 0u;
        uint32_t got = 0u;
        r->raw_reads++;
        if (rem >= r->cap) {
            if (!src_read(dst + total, rem, &got, ctx)) { r->failed = true; if (out_got) *out_got = total; return false; }
            r->win_off += static_cast<int64_t>(got);
            total += got; rem -= got;
            if (got == 0u || rem > 0u) { r->eof_hit = true; break; }
            continue;
        }
        if (!src_read(r->buf, r->cap, &got, ctx)) { r->failed = true; if (out_got) *out_got = total; return false; }
        r->len = got;
        if (got == 0u) { r->eof_hit = true; break; }
    }
    if (out_got) *out_got = total;
    return (total == n) || (total > 0u && r->eof_hit);
}

static inline bool hdb_pure_rbuf_seek(HdbPureReadBuffer* r, int64_t abs_pos,
                                      HdbPureSrcSeekFn src_seek, void* ctx) {
    if (!r || abs_pos < 0 || r->failed) return false;
    if (r->len > 0u && abs_pos >= r->win_off && abs_pos <= r->win_off + static_cast<int64_t>(r->len)) {
        r->pos = static_cast<uint32_t>(abs_pos - r->win_off);
        r->eof_hit = false;
        r->inbuf_seeks++;
        return true;
    }
    if (!src_seek(abs_pos, ctx)) { r->failed = true; return false; }
    r->win_off = abs_pos;
    r->pos     = 0u;
    r->len     = 0u;
    r->eof_hit = false;
    return true;
}

static inline int64_t hdb_pure_rbuf_tell(const HdbPureReadBuffer* r) {
    return r ? (r->win_off + static_cast<int64_t>(r->pos)) : -1;
}

// =============================================================================
// 8. Module 45B + 48 — Safe Read-Only RAM Cache for:
//      (A) ms_*.pks (2048 slots / <= 24 MB, O(1) hash + write-through warming)
//      (B) Static ball_at_feet_offsets.mdt (14 KB)
//      (C) Small skin .png/.xml files (<= 128 KB, 1024 slots / <= 24 MB, FULL-PATH KEYED!)
//    STRICT RULE: .pkm match files are NEVER read-cached!
// =============================================================================
static constexpr uint32_t HDB_PKS_MAX_FILES        = 2048u;
static constexpr uint32_t HDB_PKS_HASH_SLOTS       = 4096u;
static constexpr uint32_t HDB_PKS_HASH_MASK        = HDB_PKS_HASH_SLOTS - 1u;
static constexpr uint32_t HDB_PKS_MAX_FILE_BYTES  = 256u * 1024u;
static constexpr uint64_t HDB_PKS_MAX_TOTAL_BYTES  = 24ull * 1024ull * 1024ull; // 24 MB cap
static constexpr uint32_t HDB_MDT_MAX_FILE_BYTES  = 512u * 1024u;
static constexpr uint32_t HDB_SKIN_MAX_FILES       = 1024u;
static constexpr uint32_t HDB_SKIN_HASH_SLOTS      = 2048u;
static constexpr uint32_t HDB_SKIN_HASH_MASK       = HDB_SKIN_HASH_SLOTS - 1u;
static constexpr uint32_t HDB_SKIN_MAX_FILE_BYTES  = 128u * 1024u;              // <= 128 KB ONLY
static constexpr uint64_t HDB_SKIN_MAX_TOTAL_BYTES = 24ull * 1024ull * 1024ull; // 24 MB cap
static constexpr uint32_t HDB_RO_MAX_STREAMS       = 16u;

enum HdbRoKind : uint8_t {
    HDB_RO_PKS  = 0u,
    HDB_RO_MDT  = 1u,
    HDB_RO_SKIN = 2u
};

struct HdbRoCacheFile {
    bool     active;
    bool     evicted;
    bool     is_mdt;
    bool     big_endian;
    uint8_t   kind;
    int32_t  open_count;
    uint32_t lru_seq;
    uint32_t gen;
    uint64_t  key_hash;
    wchar_t   norm_path[320];
    wchar_t  name_w[96];
    wchar_t  ext_w[16];
    uint8_t* buf;
    int32_t  size;
    int32_t  header_base;
    uint32_t ext_hash;
    uint32_t flags_54;
    uint16_t file_ver;
};

struct HdbRoOpenStream {
    volatile uint32_t active;
    void*             fs;
    DWORD             owner_tid;
    HdbRoCacheFile*   file;
    int32_t           pos;
};

static HdbRoCacheFile*           g_hdb_pks_files                    = nullptr;
static int32_t*                  g_hdb_pks_hash                     = nullptr; // -1=empty, -2=tombstone, >=0=slot
static HdbRoCacheFile*           g_hdb_skin_files                   = nullptr;
static int32_t*                  g_hdb_skin_hash                    = nullptr;
static HdbRoCacheFile            g_hdb_mdt_file                     = {};
static HdbRoOpenStream           g_hdb_ro_streams[HDB_RO_MAX_STREAMS] = {};
static HdbRoOpenStream* volatile g_hdb_ro_mru                       = nullptr;
static volatile LONG             g_hdb_ro_open_cnt                  = 0;
static volatile LONG             g_hdb_pks_file_cnt                 = 0;
static volatile LONG             g_hdb_skin_file_cnt                = 0;
static volatile LONG             g_hdb_mdt_ready                    = 0;
static uint64_t                  g_hdb_pks_total_bytes              = 0;
static uint64_t                  g_hdb_skin_total_bytes             = 0;
static uint32_t                  g_hdb_ro_lru_clock                 = 0;
static uint32_t                  g_hdb_ro_fp_sentinel               = 0x504B534Du; // "PKSM"

static inline uint64_t hdb_fnv1a64_wstr_lower(const wchar_t* s) {
    uint64_t h = 14695981039346656037ull;
    if (!s) return 1ull;
    for (const wchar_t* p = s; *p; ++p) {
        wchar_t c = *p;
        if (c >= L'A' && c <= L'Z') c = static_cast<wchar_t>(c + (L'a' - L'A'));
        else if (c == L'/') c = L'\\';
        h ^= static_cast<uint64_t>(c);
        h *= 1099511628211ull;
    }
    return h ? h : 1ull;
}

static inline const wchar_t* hdb_wbasename(const wchar_t* wpath) {
    if (!wpath) return L"";
    const wchar_t* base = wpath;
    for (const wchar_t* p = wpath; *p; ++p) {
        if (*p == L'\\' || *p == L'/') base = p + 1;
    }
    return base;
}

static inline void hdb_norm_wpath_lower(const wchar_t* src, wchar_t* dst, size_t cap) {
    size_t n = 0;
    while (src && src[n] && n + 1 < cap) {
        wchar_t c = src[n];
        if (c >= L'A' && c <= L'Z') c = static_cast<wchar_t>(c + (L'a' - L'A'));
        else if (c == L'/') c = L'\\';
        else if (c >= 0x80u) c = static_cast<wchar_t>(towlower(c));
        dst[n++] = c;
    }
    dst[n] = L'\0';
}

static inline bool hdb_is_pkm_wpath(const wchar_t* wpath) {
    if (!wpath || !wpath[0]) return false;
    size_t len = wcslen(wpath);
    return (len >= 4u && _wcsicmp(wpath + len - 4u, L".pkm") == 0);
}

static inline bool hdb_is_pkm_ext(const wchar_t* ext_w) {
    if (!ext_w || !ext_w[0]) return false;
    const wchar_t* ec = (ext_w[0] == L'.') ? (ext_w + 1) : ext_w;
    return (_wcsicmp(ec, L"pkm") == 0);
}

static inline bool hdb_is_pks_wpath(const wchar_t* wpath) {
    if (!wpath || !wpath[0] || hdb_is_pkm_wpath(wpath)) return false;
    const wchar_t* base = hdb_wbasename(wpath);
    size_t len = wcslen(base);
    if (len < 8u) return false; // "ms_0.pks"
    return (_wcsnicmp(base, L"ms_", 3) == 0 && _wcsicmp(base + len - 4u, L".pks") == 0);
}

static inline bool hdb_is_mdt_wpath(const wchar_t* wpath) {
    if (!wpath || !wpath[0]) return false;
    const wchar_t* base = hdb_wbasename(wpath);
    return (_wcsicmp(base, L"ball_at_feet_offsets.mdt") == 0);
}

static inline bool hdb_is_skin_asset_ext(const wchar_t* ext_w) {
    if (!ext_w || !ext_w[0]) return false;
    const wchar_t* ec = (ext_w[0] == L'.') ? (ext_w + 1) : ext_w;
    return (_wcsicmp(ec, L"png") == 0 || _wcsicmp(ec, L"xml") == 0);
}

static inline bool hdb_is_skin_asset_wpath(const wchar_t* wpath) {
    if (!wpath || !wpath[0]) return false;
    if (hdb_is_pkm_wpath(wpath)) {
        g_hdb_stats.skin_pkm_blocked.fetch_add(1u, std::memory_order_relaxed);
        return false;
    }
    const size_t len = wcslen(wpath);
    if (len < 5u || len >= 319u) return false;
    const wchar_t* ext4 = wpath + len - 4u;
    if (_wcsicmp(ext4, L".png") != 0 && _wcsicmp(ext4, L".xml") != 0) return false;
    if (hdb_stat_is_mutable_wpath(wpath, len)) return false;
    return true;
}

static bool hdb_pks_ensure_pool_locked() {
    if (g_hdb_pks_files && g_hdb_pks_hash) return true;
    if (!g_hdb_pks_files) {
        g_hdb_pks_files = reinterpret_cast<HdbRoCacheFile*>(
            VirtualAlloc(nullptr, HDB_PKS_MAX_FILES * sizeof(HdbRoCacheFile), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    }
    if (!g_hdb_pks_hash) {
        g_hdb_pks_hash = reinterpret_cast<int32_t*>(
            VirtualAlloc(nullptr, HDB_PKS_HASH_SLOTS * sizeof(int32_t), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        if (g_hdb_pks_hash) {
            for (uint32_t i = 0u; i < HDB_PKS_HASH_SLOTS; ++i) g_hdb_pks_hash[i] = -1;
        }
    }
    return g_hdb_pks_files != nullptr && g_hdb_pks_hash != nullptr;
}

static bool hdb_skin_ensure_pool_locked() {
    if (g_hdb_skin_files && g_hdb_skin_hash) return true;
    if (!g_hdb_skin_files) {
        g_hdb_skin_files = reinterpret_cast<HdbRoCacheFile*>(
            VirtualAlloc(nullptr, HDB_SKIN_MAX_FILES * sizeof(HdbRoCacheFile), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    }
    if (!g_hdb_skin_hash) {
        g_hdb_skin_hash = reinterpret_cast<int32_t*>(
            VirtualAlloc(nullptr, HDB_SKIN_HASH_SLOTS * sizeof(int32_t), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        if (g_hdb_skin_hash) {
            for (uint32_t i = 0u; i < HDB_SKIN_HASH_SLOTS; ++i) g_hdb_skin_hash[i] = -1;
        }
    }
    return g_hdb_skin_files != nullptr && g_hdb_skin_hash != nullptr;
}

static inline void hdb_hash_index_insert_locked(int32_t* htbl, uint32_t mask, uint64_t kh, int32_t slot_idx) {
    if (!htbl) return;
    uint32_t idx = static_cast<uint32_t>(kh ^ (kh >> 32)) & mask;
    int32_t first_tomb = -1;
    for (uint32_t step = 0u; step <= mask; ++step) {
        int32_t cur = htbl[idx];
        if (cur == slot_idx) return;
        if (cur == -1) {
            htbl[(first_tomb >= 0) ? static_cast<uint32_t>(first_tomb) : idx] = slot_idx;
            return;
        }
        if (cur == -2 && first_tomb < 0) first_tomb = static_cast<int32_t>(idx);
        idx = (idx + 1u) & mask;
    }
    if (first_tomb >= 0) htbl[static_cast<uint32_t>(first_tomb)] = slot_idx;
}

static inline void hdb_hash_index_remove_locked(int32_t* htbl, uint32_t mask, uint64_t kh, int32_t slot_idx) {
    if (!htbl) return;
    uint32_t idx = static_cast<uint32_t>(kh ^ (kh >> 32)) & mask;
    for (uint32_t step = 0u; step <= mask; ++step) {
        int32_t cur = htbl[idx];
        if (cur == -1) return;
        if (cur == slot_idx) { htbl[idx] = -2; return; }
        idx = (idx + 1u) & mask;
    }
}

static inline void hdb_ro_free_entry_locked(HdbRoCacheFile* f) {
    if (!f || !f->active) return;
    const uint8_t kind = f->kind;
    if (kind == HDB_RO_PKS && g_hdb_pks_files && g_hdb_pks_hash) {
        int32_t sidx = static_cast<int32_t>(f - g_hdb_pks_files);
        if (sidx >= 0 && sidx < static_cast<int32_t>(HDB_PKS_MAX_FILES)) {
            hdb_hash_index_remove_locked(g_hdb_pks_hash, HDB_PKS_HASH_MASK, f->key_hash, sidx);
        }
    } else if (kind == HDB_RO_SKIN && g_hdb_skin_files && g_hdb_skin_hash) {
        int32_t sidx = static_cast<int32_t>(f - g_hdb_skin_files);
        if (sidx >= 0 && sidx < static_cast<int32_t>(HDB_SKIN_MAX_FILES)) {
            hdb_hash_index_remove_locked(g_hdb_skin_hash, HDB_SKIN_HASH_MASK, f->key_hash, sidx);
        }
    }
    if (f->buf) {
        if (kind == HDB_RO_PKS) {
            if (g_hdb_pks_total_bytes >= static_cast<uint64_t>(f->size)) {
                g_hdb_pks_total_bytes -= static_cast<uint64_t>(f->size);
            } else {
                g_hdb_pks_total_bytes = 0;
            }
        } else if (kind == HDB_RO_SKIN) {
            if (g_hdb_skin_total_bytes >= static_cast<uint64_t>(f->size)) {
                g_hdb_skin_total_bytes -= static_cast<uint64_t>(f->size);
            } else {
                g_hdb_skin_total_bytes = 0;
            }
        }
        HeapFree(GetProcessHeap(), 0, f->buf);
    }
    memset(f, 0, sizeof(*f));
    if (kind == HDB_RO_MDT) {
        InterlockedExchange(&g_hdb_mdt_ready, 0);
    } else if (kind == HDB_RO_SKIN) {
        InterlockedDecrement(&g_hdb_skin_file_cnt);
    } else {
        InterlockedDecrement(&g_hdb_pks_file_cnt);
    }
}

static void hdb_pks_evict_lru_locked(uint64_t need_bytes, bool need_slot) {
    if (!g_hdb_pks_files) return;
    for (;;) {
        bool over_mem  = (g_hdb_pks_total_bytes + need_bytes > HDB_PKS_MAX_TOTAL_BYTES);
        bool over_slot = need_slot && (g_hdb_pks_file_cnt >= static_cast<LONG>(HDB_PKS_MAX_FILES));
        if (!over_mem && !over_slot) break;
        HdbRoCacheFile* victim = nullptr;
        for (uint32_t i = 0u; i < HDB_PKS_MAX_FILES; ++i) {
            HdbRoCacheFile& e = g_hdb_pks_files[i];
            if (!e.active || e.open_count > 0) continue;
            if (!victim || e.lru_seq < victim->lru_seq) victim = &e;
        }
        if (!victim) break;
        hdb_ro_free_entry_locked(victim);
        g_hdb_stats.pks_evictions.fetch_add(1u, std::memory_order_relaxed);
    }
}

static void hdb_skin_evict_lru_locked(uint64_t need_bytes, bool need_slot) {
    if (!g_hdb_skin_files) return;
    for (;;) {
        bool over_mem  = (g_hdb_skin_total_bytes + need_bytes > HDB_SKIN_MAX_TOTAL_BYTES);
        bool over_slot = need_slot && (g_hdb_skin_file_cnt >= static_cast<LONG>(HDB_SKIN_MAX_FILES));
        if (!over_mem && !over_slot) break;
        HdbRoCacheFile* victim = nullptr;
        for (uint32_t i = 0u; i < HDB_SKIN_MAX_FILES; ++i) {
            HdbRoCacheFile& e = g_hdb_skin_files[i];
            if (!e.active || e.open_count > 0) continue;
            if (!victim || e.lru_seq < victim->lru_seq) victim = &e;
        }
        if (!victim) break;
        hdb_ro_free_entry_locked(victim);
        g_hdb_stats.skin_evictions.fetch_add(1u, std::memory_order_relaxed);
    }
}

static inline HdbRoOpenStream* hdb_ro_stream_find(void* fs) {
    if (g_hdb_ro_open_cnt <= 0 || !fs) return nullptr;
    HdbRoOpenStream* m = g_hdb_ro_mru;
    if (m && m->active && m->fs == fs) return m;
    for (uint32_t i = 0u; i < HDB_RO_MAX_STREAMS; ++i) {
        if (g_hdb_ro_streams[i].active && g_hdb_ro_streams[i].fs == fs) {
            g_hdb_ro_mru = &g_hdb_ro_streams[i];
            return &g_hdb_ro_streams[i];
        }
    }
    return nullptr;
}

static bool hdb_ro_stream_detach(void* fs) {
    if (g_hdb_ro_open_cnt <= 0 || !fs) return false;
    hdb_ensure_cs();
    EnterCriticalSection(&g_hdb_cs);
    HdbRoOpenStream* slot = nullptr;
    for (uint32_t i = 0u; i < HDB_RO_MAX_STREAMS; ++i) {
        if (g_hdb_ro_streams[i].active && g_hdb_ro_streams[i].fs == fs) { slot = &g_hdb_ro_streams[i]; break; }
    }
    if (!slot) {
        LeaveCriticalSection(&g_hdb_cs);
        return false;
    }
    HdbRoCacheFile* f = slot->file;
    if (g_hdb_ro_mru == slot) g_hdb_ro_mru = nullptr;
    slot->active = 0u;
    MemoryBarrier();
    slot->fs   = nullptr;
    slot->file = nullptr;
    slot->pos  = 0;
    InterlockedDecrement(&g_hdb_ro_open_cnt);
    if (f && f->active) {
        if (f->open_count > 0) --f->open_count;
        if (f->evicted && f->open_count <= 0) {
            hdb_ro_free_entry_locked(f);
        }
    }
    LeaveCriticalSection(&g_hdb_cs);
    return true;
}

static HdbRoOpenStream* hdb_ro_attach_stream_locked(void* fs, HdbRoCacheFile* f, int32_t start_pos,
                                                    uint32_t mode_val, bool write_fs_fields) {
    HdbRoOpenStream* slot = nullptr;
    for (uint32_t i = 0u; i < HDB_RO_MAX_STREAMS; ++i) {
        if (!g_hdb_ro_streams[i].active) { slot = &g_hdb_ro_streams[i]; break; }
    }
    if (!slot) return nullptr;
    slot->fs        = fs;
    slot->owner_tid = GetCurrentThreadId();
    slot->file      = f;
    slot->pos       = start_pos;
    ++f->open_count;
    f->lru_seq      = ++g_hdb_ro_lru_clock;
    MemoryBarrier();
    slot->active    = 1u;
    InterlockedIncrement(&g_hdb_ro_open_cnt);
    g_hdb_ro_mru = slot;

    uint8_t* p = reinterpret_cast<uint8_t*>(fs);
    if (write_fs_fields) {
        *reinterpret_cast<void**>(p + 0x10)    = &g_hdb_ro_fp_sentinel;
        p[0x14]                                = 0u;
        *reinterpret_cast<uint32_t*>(p + 0x18) = mode_val;
        *reinterpret_cast<uint32_t*>(p + 0x20) = 0u;
        *reinterpret_cast<uint32_t*>(p + 0x24) = 0u;
        *reinterpret_cast<uint32_t*>(p + 0x30) = f->ext_hash;
        *reinterpret_cast<uint16_t*>(p + 0x34) = f->file_ver;
        p[0x36]                                = 0u;
        *reinterpret_cast<int32_t*>(p + 0x38)  = f->header_base;
        p[0x3C]                                = 0u;
        *reinterpret_cast<uint32_t*>(p + 0x54) = f->flags_54;
    } else {
        *reinterpret_cast<void**>(p + 0x10)    = &g_hdb_ro_fp_sentinel;
        *reinterpret_cast<uint32_t*>(p + 0x20) = 0u;
        *reinterpret_cast<uint32_t*>(p + 0x24) = 0u;
        p[0x3C]                                = 0u;
    }
    return slot;
}

static bool hdb_ro_try_virtual_open(void* fs, const wchar_t* name_w, const wchar_t* ext_w,
                                    uint32_t ver, uint32_t bin_rd_mode) {
    if (!g_hdb_cfg.fast_pks_mdt_ramcache || !fs || !name_w || !name_w[0] || !ext_w) return false;
    if (hdb_is_pkm_ext(ext_w)) {
        g_hdb_stats.skin_pkm_blocked.fetch_add(1u, std::memory_order_relaxed);
        return false;
    }
    const wchar_t* ext_clean = (ext_w[0] == L'.') ? (ext_w + 1) : ext_w;
    const bool is_mdt = (_wcsicmp(ext_clean, L"mdt") == 0 && _wcsicmp(name_w, L"ball_at_feet_offsets") == 0);
    const bool is_pks = (!is_mdt && _wcsicmp(ext_clean, L"pks") == 0 && _wcsnicmp(name_w, L"ms_", 3) == 0);
    if (!is_mdt && !is_pks) return false;
    if (is_mdt && g_hdb_mdt_ready == 0) return false;
    if (is_pks && g_hdb_pks_file_cnt <= 0) return false;

    const uint16_t want_ver = static_cast<uint16_t>(ver & 0xFFFFu);
    const uint32_t cur_gen  = g_huge_db_cache_gen.load(std::memory_order_acquire);
    const uint64_t kh       = is_pks ? hdb_fnv1a64_wstr_lower(name_w) : 0ull;
    hdb_ensure_cs();
    EnterCriticalSection(&g_hdb_cs);
    HdbRoCacheFile* hit = nullptr;
    if (is_mdt) {
        if (g_hdb_mdt_file.active && !g_hdb_mdt_file.evicted &&
            (want_ver == 0u || want_ver == g_hdb_mdt_file.file_ver)) {
            hit = &g_hdb_mdt_file;
        }
    } else if (g_hdb_pks_files && g_hdb_pks_hash) {
        uint32_t idx = static_cast<uint32_t>(kh ^ (kh >> 32)) & HDB_PKS_HASH_MASK;
        for (uint32_t step = 0u; step < HDB_PKS_HASH_SLOTS; ++step) {
            int32_t sidx = g_hdb_pks_hash[idx];
            if (sidx == -1) break;
            if (sidx >= 0) {
                HdbRoCacheFile& e = g_hdb_pks_files[sidx];
                if (e.active && !e.evicted && e.gen == cur_gen && e.key_hash == kh &&
                    _wcsicmp(e.name_w, name_w) == 0 && (want_ver == 0u || want_ver == e.file_ver)) {
                hit = &e;
                break;
            }
        }
            idx = (idx + 1u) & HDB_PKS_HASH_MASK;
        }
    }
    bool ok = false;
    if (hit) {
        ok = (hdb_ro_attach_stream_locked(fs, hit, hit->header_base, bin_rd_mode, true) != nullptr);
        if (ok) {
            if (is_mdt) g_hdb_stats.mdt_vopens.fetch_add(1u, std::memory_order_relaxed);
            else        g_hdb_stats.pks_vopens.fetch_add(1u, std::memory_order_relaxed);
        }
    }
    LeaveCriticalSection(&g_hdb_cs);
    return ok;
}

static bool hdb_ro_cache_store_impl(void* fs, const wchar_t* full_wpath,
                                          const wchar_t* name_w, const wchar_t* ext_w,
                                          const uint8_t* data, int32_t size, int32_t cur_pos,
                                          int32_t header_base, uint32_t ext_hash, uint16_t file_ver,
                                    uint32_t flags_54, bool big_endian, uint32_t mode_val,
                                    bool is_mdt, bool attach_now) {
    if (!g_hdb_cfg.fast_pks_mdt_ramcache || !full_wpath || !name_w || size < header_base || cur_pos < 0 || cur_pos > size) {
        return false;
    }
    if (hdb_is_pkm_wpath(full_wpath) || hdb_is_pkm_ext(ext_w)) {
        g_hdb_stats.skin_pkm_blocked.fetch_add(1u, std::memory_order_relaxed);
        return false;
    }
    if (attach_now && !fs) return false;
    const uint32_t cap_lim = is_mdt ? HDB_MDT_MAX_FILE_BYTES : HDB_PKS_MAX_FILE_BYTES;
    if (static_cast<uint32_t>(size) > cap_lim) return false;

    wchar_t norm[320];
    hdb_norm_wpath_lower(full_wpath, norm, 320);
    const wchar_t* ext_clean = (ext_w && ext_w[0] == L'.') ? (ext_w + 1) : (ext_w ? ext_w : L"");
    const uint64_t kh        = is_mdt ? 0ull : hdb_fnv1a64_wstr_lower(name_w);

    uint8_t* copy = (size > 0) ? reinterpret_cast<uint8_t*>(HeapAlloc(GetProcessHeap(), 0, static_cast<SIZE_T>(size))) : nullptr;
    if (size > 0 && !copy) return false;
    if (size > 0 && data) memcpy(copy, data, static_cast<size_t>(size));

    hdb_ensure_cs();
    EnterCriticalSection(&g_hdb_cs);
    HdbRoCacheFile* target = nullptr;
    int32_t target_sidx = -1;
    if (is_mdt) {
        if (g_hdb_mdt_file.active) {
            if (g_hdb_mdt_file.open_count > 0) {
                LeaveCriticalSection(&g_hdb_cs);
                if (copy) HeapFree(GetProcessHeap(), 0, copy);
                return false;
            }
            hdb_ro_free_entry_locked(&g_hdb_mdt_file);
        }
        target = &g_hdb_mdt_file;
    } else if (hdb_pks_ensure_pool_locked()) {
        // Evict any existing entry for same name_w in O(1) via hash table
        uint32_t hidx = static_cast<uint32_t>(kh ^ (kh >> 32)) & HDB_PKS_HASH_MASK;
        for (uint32_t step = 0u; step < HDB_PKS_HASH_SLOTS; ++step) {
            int32_t sidx = g_hdb_pks_hash[hidx];
            if (sidx == -1) break;
            if (sidx >= 0) {
                HdbRoCacheFile& e = g_hdb_pks_files[sidx];
                if (e.active && !e.evicted && (_wcsicmp(e.name_w, name_w) == 0 || wcscmp(e.norm_path, norm) == 0)) {
                if (e.open_count <= 0) hdb_ro_free_entry_locked(&e);
                    else { e.evicted = true; g_hdb_pks_hash[hidx] = -2; }
            }
        }
            hidx = (hidx + 1u) & HDB_PKS_HASH_MASK;
        }
        hdb_pks_evict_lru_locked(static_cast<uint64_t>(size), true);
        if (g_hdb_pks_total_bytes + static_cast<uint64_t>(size) <= HDB_PKS_MAX_TOTAL_BYTES) {
            for (uint32_t i = 0u; i < HDB_PKS_MAX_FILES; ++i) {
                if (!g_hdb_pks_files[i].active) { target = &g_hdb_pks_files[i]; target_sidx = static_cast<int32_t>(i); break; }
            }
        }
    }
    if (!target) {
        LeaveCriticalSection(&g_hdb_cs);
        if (copy) HeapFree(GetProcessHeap(), 0, copy);
        return false;
    }
    memset(target, 0, sizeof(*target));
    target->active      = true;
    target->is_mdt      = is_mdt;
    target->kind        = is_mdt ? HDB_RO_MDT : HDB_RO_PKS;
    target->big_endian  = big_endian;
    target->gen         = g_huge_db_cache_gen.load(std::memory_order_acquire);
    target->key_hash    = kh;
    target->buf         = copy;
    target->size        = size;
    target->header_base = header_base;
    target->ext_hash    = ext_hash;
    target->flags_54    = flags_54;
    target->file_ver    = file_ver;
    target->lru_seq     = ++g_hdb_ro_lru_clock;
    wcsncpy(target->norm_path, norm, 319); target->norm_path[319] = L'\0';
    wcsncpy(target->name_w, name_w, 95);   target->name_w[95] = L'\0';
    wcsncpy(target->ext_w, ext_clean, 15); target->ext_w[15] = L'\0';
    if (is_mdt) {
        InterlockedExchange(&g_hdb_mdt_ready, 1);
        g_hdb_stats.mdt_stores.fetch_add(1u, std::memory_order_relaxed);
    } else {
        g_hdb_pks_total_bytes += static_cast<uint64_t>(size);
        InterlockedIncrement(&g_hdb_pks_file_cnt);
        hdb_hash_index_insert_locked(g_hdb_pks_hash, HDB_PKS_HASH_MASK, kh, target_sidx);
        g_hdb_stats.pks_stores.fetch_add(1u, std::memory_order_relaxed);
        if (!attach_now) g_hdb_stats.pks_wt_stores.fetch_add(1u, std::memory_order_relaxed);
    }
    bool ok = attach_now ? (hdb_ro_attach_stream_locked(fs, target, cur_pos, mode_val, false) != nullptr) : true;
    LeaveCriticalSection(&g_hdb_cs);
    return ok;
}

static bool hdb_ro_cache_store_and_attach(void* fs, const wchar_t* full_wpath,
                                          const wchar_t* name_w, const wchar_t* ext_w,
                                          const uint8_t* data, int32_t size, int32_t cur_pos,
                                          int32_t header_base, uint32_t ext_hash, uint16_t file_ver,
                                          uint32_t flags_54, bool big_endian, uint32_t mode_val, bool is_mdt) {
    return hdb_ro_cache_store_impl(fs, full_wpath, name_w, ext_w, data, size, cur_pos,
                                   header_base, ext_hash, file_ver, flags_54, big_endian, mode_val, is_mdt, true);
}

static void hdb_pks_wt_store_closed(const wchar_t* full_wpath, const wchar_t* name_w, const wchar_t* ext_w,
                                    const uint8_t* data, int32_t size, int32_t header_base,
                                    uint32_t ext_hash, uint16_t file_ver, uint32_t flags_54, bool big_endian) {
    if (!hdb_is_pks_wpath(full_wpath)) return;
    hdb_ro_cache_store_impl(nullptr, full_wpath, name_w, ext_w, data, size, header_base,
                            header_base, ext_hash, file_ver, flags_54, big_endian, 0u, false, false);
}

// ---- Module 48: Skin PNG/XML Read-Only RAM Cache (<= 128 KB, FULL-PATH KEYED!) ----
static bool hdb_skin_try_virtual_open(void* fs, const wchar_t* full_wpath, const wchar_t* ext_w,
                                      uint32_t ver, uint32_t req_mode) {
    if (!g_hdb_cfg.fast_skin_asset_cache || g_hdb_skin_file_cnt <= 0 || !fs || !full_wpath || !full_wpath[0]) return false;
    if (hdb_is_pkm_wpath(full_wpath) || hdb_is_pkm_ext(ext_w)) {
        g_hdb_stats.skin_pkm_blocked.fetch_add(1u, std::memory_order_relaxed);
        return false;
    }
    if (!hdb_is_skin_asset_ext(ext_w)) return false;

    wchar_t norm[320];
    hdb_norm_wpath_lower(full_wpath, norm, 320);
    const uint64_t kh       = hdb_fnv1a64_wstr_lower(norm);
    const uint16_t want_ver = static_cast<uint16_t>(ver & 0xFFFFu);

    hdb_ensure_cs();
    EnterCriticalSection(&g_hdb_cs);
    HdbRoCacheFile* hit = nullptr;
    if (g_hdb_skin_files && g_hdb_skin_hash) {
        uint32_t idx = static_cast<uint32_t>(kh ^ (kh >> 32)) & HDB_SKIN_HASH_MASK;
        for (uint32_t step = 0u; step < HDB_SKIN_HASH_SLOTS; ++step) {
            int32_t sidx = g_hdb_skin_hash[idx];
            if (sidx == -1) break;
            if (sidx >= 0) {
                HdbRoCacheFile& e = g_hdb_skin_files[sidx];
                if (e.active && !e.evicted && e.key_hash == kh && wcscmp(e.norm_path, norm) == 0 &&
                    (want_ver == 0u || want_ver == e.file_ver)) {
                    hit = &e;
                    break;
                }
            }
            idx = (idx + 1u) & HDB_SKIN_HASH_MASK;
        }
    }
    bool ok = false;
    if (hit) {
        ok = (hdb_ro_attach_stream_locked(fs, hit, hit->header_base, req_mode, true) != nullptr);
        if (ok) g_hdb_stats.skin_vopens.fetch_add(1u, std::memory_order_relaxed);
    }
    LeaveCriticalSection(&g_hdb_cs);
    return ok;
}

static bool hdb_skin_cache_store_and_attach(void* fs, const wchar_t* full_wpath,
                                            const wchar_t* name_w, const wchar_t* ext_w,
                                            const uint8_t* data, int32_t size, int32_t cur_pos,
                                            int32_t header_base, uint32_t ext_hash, uint16_t file_ver,
                                            uint32_t flags_54, bool big_endian, uint32_t mode_val) {
    if (!g_hdb_cfg.fast_skin_asset_cache || !fs || !full_wpath || !hdb_is_skin_asset_wpath(full_wpath)) return false;
    if (size <= 0 || static_cast<uint32_t>(size) > HDB_SKIN_MAX_FILE_BYTES || size < header_base || cur_pos < 0 || cur_pos > size) {
        return false;
    }

    wchar_t norm[320];
    hdb_norm_wpath_lower(full_wpath, norm, 320);
    const uint64_t kh        = hdb_fnv1a64_wstr_lower(norm);
    const wchar_t* ext_clean = (ext_w && ext_w[0] == L'.') ? (ext_w + 1) : (ext_w ? ext_w : L"");

    uint8_t* copy = reinterpret_cast<uint8_t*>(HeapAlloc(GetProcessHeap(), 0, static_cast<SIZE_T>(size)));
    if (!copy) return false;
    if (data) memcpy(copy, data, static_cast<size_t>(size));

    hdb_ensure_cs();
    EnterCriticalSection(&g_hdb_cs);
    HdbRoCacheFile* target = nullptr;
    int32_t target_sidx = -1;
    if (hdb_skin_ensure_pool_locked()) {
        // Evict any existing entry for the exact same normalized full path
        uint32_t hidx = static_cast<uint32_t>(kh ^ (kh >> 32)) & HDB_SKIN_HASH_MASK;
        for (uint32_t step = 0u; step < HDB_SKIN_HASH_SLOTS; ++step) {
            int32_t sidx = g_hdb_skin_hash[hidx];
            if (sidx == -1) break;
            if (sidx >= 0) {
                HdbRoCacheFile& e = g_hdb_skin_files[sidx];
                if (e.active && !e.evicted && e.key_hash == kh && wcscmp(e.norm_path, norm) == 0) {
                    if (e.open_count <= 0) hdb_ro_free_entry_locked(&e);
                    else { e.evicted = true; g_hdb_skin_hash[hidx] = -2; }
                }
            }
            hidx = (hidx + 1u) & HDB_SKIN_HASH_MASK;
        }
        hdb_skin_evict_lru_locked(static_cast<uint64_t>(size), true);
        if (g_hdb_skin_total_bytes + static_cast<uint64_t>(size) <= HDB_SKIN_MAX_TOTAL_BYTES) {
            for (uint32_t i = 0u; i < HDB_SKIN_MAX_FILES; ++i) {
                if (!g_hdb_skin_files[i].active) { target = &g_hdb_skin_files[i]; target_sidx = static_cast<int32_t>(i); break; }
            }
        }
    }
    if (!target) {
        LeaveCriticalSection(&g_hdb_cs);
        HeapFree(GetProcessHeap(), 0, copy);
        return false;
    }
    memset(target, 0, sizeof(*target));
    target->active      = true;
    target->is_mdt      = false;
    target->kind        = HDB_RO_SKIN;
    target->big_endian  = big_endian;
    target->gen         = 0u; // persistent across game sessions until invalidated or evicted
    target->key_hash    = kh;
    target->buf         = copy;
    target->size        = size;
    target->header_base = header_base;
    target->ext_hash    = ext_hash;
    target->flags_54    = flags_54;
    target->file_ver    = file_ver;
    target->lru_seq     = ++g_hdb_ro_lru_clock;
    wcsncpy(target->norm_path, norm, 319); target->norm_path[319] = L'\0';
    if (name_w) { wcsncpy(target->name_w, name_w, 95); target->name_w[95] = L'\0'; }
    wcsncpy(target->ext_w, ext_clean, 15); target->ext_w[15] = L'\0';
    g_hdb_skin_total_bytes += static_cast<uint64_t>(size);
    InterlockedIncrement(&g_hdb_skin_file_cnt);
    hdb_hash_index_insert_locked(g_hdb_skin_hash, HDB_SKIN_HASH_MASK, kh, target_sidx);
    g_hdb_stats.skin_stores.fetch_add(1u, std::memory_order_relaxed);
    bool attached = (hdb_ro_attach_stream_locked(fs, target, cur_pos, mode_val, false) != nullptr);
    LeaveCriticalSection(&g_hdb_cs);
    return attached;
}

static void hdb_skin_invalidate_path(const wchar_t* wpath) {
    if (g_hdb_skin_file_cnt <= 0 || !wpath || !wpath[0]) return;
    const size_t len = wcslen(wpath);
    if (len < 5u || len >= 319u) return;
    const wchar_t* ext4 = wpath + len - 4u;
    if (_wcsicmp(ext4, L".png") != 0 && _wcsicmp(ext4, L".xml") != 0) return;
    wchar_t norm[320];
    hdb_norm_wpath_lower(wpath, norm, 320);
    const uint64_t kh = hdb_fnv1a64_wstr_lower(norm);
    hdb_ensure_cs();
    EnterCriticalSection(&g_hdb_cs);
    if (g_hdb_skin_files && g_hdb_skin_hash) {
        uint32_t idx = static_cast<uint32_t>(kh ^ (kh >> 32)) & HDB_SKIN_HASH_MASK;
        for (uint32_t step = 0u; step < HDB_SKIN_HASH_SLOTS; ++step) {
            int32_t sidx = g_hdb_skin_hash[idx];
            if (sidx == -1) break;
            if (sidx >= 0) {
                HdbRoCacheFile& e = g_hdb_skin_files[sidx];
                if (e.active && !e.evicted && e.key_hash == kh && wcscmp(e.norm_path, norm) == 0) {
                    if (e.open_count <= 0) hdb_ro_free_entry_locked(&e);
                    else { e.evicted = true; g_hdb_skin_hash[idx] = -2; }
                    g_hdb_stats.skin_evictions.fetch_add(1u, std::memory_order_relaxed);
                    break;
                }
            }
            idx = (idx + 1u) & HDB_SKIN_HASH_MASK;
        }
    }
    LeaveCriticalSection(&g_hdb_cs);
}

static void hdb_skin_shutdown() {
    hdb_ensure_cs();
    EnterCriticalSection(&g_hdb_cs);
    if (g_hdb_skin_files) {
        for (uint32_t i = 0u; i < HDB_SKIN_MAX_FILES; ++i) {
            if (g_hdb_skin_files[i].active) {
                g_hdb_skin_files[i].open_count = 0;
                hdb_ro_free_entry_locked(&g_hdb_skin_files[i]);
            }
        }
        VirtualFree(g_hdb_skin_files, 0, MEM_RELEASE);
        g_hdb_skin_files = nullptr;
    }
    if (g_hdb_skin_hash) {
        VirtualFree(g_hdb_skin_hash, 0, MEM_RELEASE);
        g_hdb_skin_hash = nullptr;
    }
    g_hdb_skin_total_bytes = 0;
    InterlockedExchange(&g_hdb_skin_file_cnt, 0);
    LeaveCriticalSection(&g_hdb_cs);
}

static bool hdb_ro_stream_read(HdbRoOpenStream* cs, void* dst, int32_t n, int32_t* out_got) {
    if (n <= 0) { if (out_got) *out_got = 0; return true; }
    int32_t take = 0;
    HdbRoCacheFile* f = cs ? cs->file : nullptr;
    if (f && f->active && cs->pos >= 0 && cs->pos < f->size) {
        int32_t avail = f->size - cs->pos;
        take = (n < avail) ? n : avail;
        if (take == 1)      { *reinterpret_cast<uint8_t*>(dst) = f->buf[cs->pos]; }
        else if (take == 2) { memcpy(dst, f->buf + cs->pos, 2); }
        else if (take == 4) { memcpy(dst, f->buf + cs->pos, 4); }
        else                { memcpy(dst, f->buf + cs->pos, static_cast<size_t>(take)); }
        cs->pos += take;
    }
    if (out_got) *out_got = take;
    return take > 0;
}

static uint32_t hdb_ro_stream_raw_fread(HdbRoOpenStream* cs, void* dst, uint32_t size, uint32_t count) {
    if (!cs || !dst || size == 0u || count == 0u) return 0u;
    HdbRoCacheFile* f = cs->file;
    if (!f || !f->active || cs->pos < 0 || cs->pos >= f->size) return 0u;
    uint32_t avail = static_cast<uint32_t>(f->size - cs->pos);
    uint32_t elems = avail / size;
    if (elems > count) elems = count;
    uint32_t bytes = elems * size;
    if (bytes > 0u) {
        memcpy(dst, f->buf + cs->pos, bytes);
        cs->pos += static_cast<int32_t>(bytes);
    }
    return elems;
}

static void hdb_pks_mdt_invalidate_path(const wchar_t* wpath) {
    if (!wpath || !wpath[0]) return;
    const bool is_mdt = (g_hdb_mdt_ready != 0) && hdb_is_mdt_wpath(wpath);
    const bool is_pks = (g_hdb_pks_file_cnt > 0) && hdb_is_pks_wpath(wpath);
    if (!is_mdt && !is_pks) return;
    wchar_t norm[320];
    hdb_norm_wpath_lower(wpath, norm, 320);
    const wchar_t* base = hdb_wbasename(norm);
    wchar_t name_only[96] = {};
    size_t blen = wcslen(base);
    if (blen > 4u && blen - 4u < 96u) { memcpy(name_only, base, (blen - 4u) * sizeof(wchar_t)); }
    const uint64_t kh = is_pks ? hdb_fnv1a64_wstr_lower(name_only) : 0ull;
    hdb_ensure_cs();
    EnterCriticalSection(&g_hdb_cs);
    if (is_mdt && g_hdb_mdt_file.active) {
        if (g_hdb_mdt_file.open_count <= 0) hdb_ro_free_entry_locked(&g_hdb_mdt_file);
        else g_hdb_mdt_file.evicted = true;
    }
    if (is_pks && g_hdb_pks_files && g_hdb_pks_hash) {
        uint32_t idx = static_cast<uint32_t>(kh ^ (kh >> 32)) & HDB_PKS_HASH_MASK;
        for (uint32_t step = 0u; step < HDB_PKS_HASH_SLOTS; ++step) {
            int32_t sidx = g_hdb_pks_hash[idx];
            if (sidx == -1) break;
            if (sidx >= 0) {
                HdbRoCacheFile& e = g_hdb_pks_files[sidx];
                if (e.active && !e.evicted && (wcscmp(e.norm_path, norm) == 0 || _wcsicmp(e.name_w, name_only) == 0)) {
                if (e.open_count <= 0) hdb_ro_free_entry_locked(&e);
                    else { e.evicted = true; g_hdb_pks_hash[idx] = -2; }
                g_hdb_stats.pks_evictions.fetch_add(1u, std::memory_order_relaxed);
            }
        }
            idx = (idx + 1u) & HDB_PKS_HASH_MASK;
        }
    }
    LeaveCriticalSection(&g_hdb_cs);
}

static void hdb_pks_mdt_invalidate_by_name(const wchar_t* name_w, const wchar_t* ext_w) {
    if (!name_w || !name_w[0] || !ext_w) return;
    const wchar_t* ec = (ext_w[0] == L'.') ? (ext_w + 1) : ext_w;
    if (_wcsicmp(ec, L"pks") == 0 && g_hdb_pks_file_cnt > 0 && g_hdb_pks_files && g_hdb_pks_hash) {
        const uint64_t kh = hdb_fnv1a64_wstr_lower(name_w);
        hdb_ensure_cs();
        EnterCriticalSection(&g_hdb_cs);
        uint32_t idx = static_cast<uint32_t>(kh ^ (kh >> 32)) & HDB_PKS_HASH_MASK;
        for (uint32_t step = 0u; step < HDB_PKS_HASH_SLOTS; ++step) {
            int32_t sidx = g_hdb_pks_hash[idx];
            if (sidx == -1) break;
            if (sidx >= 0) {
                HdbRoCacheFile& e = g_hdb_pks_files[sidx];
                if (e.active && !e.evicted && _wcsicmp(e.name_w, name_w) == 0) {
                if (e.open_count <= 0) hdb_ro_free_entry_locked(&e);
                    else { e.evicted = true; g_hdb_pks_hash[idx] = -2; }
                g_hdb_stats.pks_evictions.fetch_add(1u, std::memory_order_relaxed);
            }
        }
            idx = (idx + 1u) & HDB_PKS_HASH_MASK;
        }
        LeaveCriticalSection(&g_hdb_cs);
    } else if (_wcsicmp(ec, L"mdt") == 0 && g_hdb_mdt_ready != 0 &&
               _wcsicmp(name_w, L"ball_at_feet_offsets") == 0) {
        hdb_ensure_cs();
        EnterCriticalSection(&g_hdb_cs);
        if (g_hdb_mdt_file.active) {
            if (g_hdb_mdt_file.open_count <= 0) hdb_ro_free_entry_locked(&g_hdb_mdt_file);
            else g_hdb_mdt_file.evicted = true;
        }
        LeaveCriticalSection(&g_hdb_cs);
    }
}

static void hdb_pks_clear_all() {
    if (g_hdb_pks_file_cnt <= 0 && g_hdb_ro_open_cnt <= 0) return;
    hdb_ensure_cs();
    EnterCriticalSection(&g_hdb_cs);
    if (g_hdb_pks_files) {
    for (uint32_t i = 0u; i < HDB_PKS_MAX_FILES; ++i) {
        HdbRoCacheFile& e = g_hdb_pks_files[i];
        if (!e.active) continue;
        if (e.open_count <= 0) hdb_ro_free_entry_locked(&e);
        else e.evicted = true;
    }
    }
    if (g_hdb_pks_hash && g_hdb_pks_file_cnt <= 0) {
        for (uint32_t i = 0u; i < HDB_PKS_HASH_SLOTS; ++i) g_hdb_pks_hash[i] = -1;
    }
    LeaveCriticalSection(&g_hdb_cs);
}

static void hdb_pks_mdt_shutdown() {
    hdb_ensure_cs();
    EnterCriticalSection(&g_hdb_cs);
    g_hdb_ro_mru = nullptr;
    for (uint32_t i = 0u; i < HDB_RO_MAX_STREAMS; ++i) {
        if (g_hdb_ro_streams[i].active) {
            g_hdb_ro_streams[i].active = 0u;
            g_hdb_ro_streams[i].fs     = nullptr;
            g_hdb_ro_streams[i].file   = nullptr;
            InterlockedDecrement(&g_hdb_ro_open_cnt);
        }
    }
    if (g_hdb_pks_files) {
    for (uint32_t i = 0u; i < HDB_PKS_MAX_FILES; ++i) {
        if (g_hdb_pks_files[i].active) {
            g_hdb_pks_files[i].open_count = 0;
            hdb_ro_free_entry_locked(&g_hdb_pks_files[i]);
        }
    }
        VirtualFree(g_hdb_pks_files, 0, MEM_RELEASE);
        g_hdb_pks_files = nullptr;
    }
    if (g_hdb_pks_hash) {
        VirtualFree(g_hdb_pks_hash, 0, MEM_RELEASE);
        g_hdb_pks_hash = nullptr;
    }
    if (g_hdb_mdt_file.active) {
        g_hdb_mdt_file.open_count = 0;
        hdb_ro_free_entry_locked(&g_hdb_mdt_file);
    }
    g_hdb_pks_total_bytes = 0;
    InterlockedExchange(&g_hdb_pks_file_cnt, 0);
    LeaveCriticalSection(&g_hdb_cs);
    hdb_skin_shutdown();
}

// =============================================================================
// 9. Module 45B — Full Parallel Directory-Entry Index for data\graphics
//                 (700k+ files, 4-8 worker threads, hard RAM ceiling <= 24 MB)
// =============================================================================
static constexpr uint32_t HDB_GFX_MAX_ROOTS      = 4u;
static constexpr uint32_t HDB_GFX_MAX_ENTRIES    = 1250000u; // 1.25M files -> <= 18 MB table (< 24 MB cap)
static constexpr uint32_t HDB_GFX_MAX_RAM_BYTES  = 24u * 1024u * 1024u;
static constexpr uint32_t HDB_GFX_DIR_RECHECK_MS = 30000u;   // v0.6.2: 30s external NTFS freshness check (0 match overhead!)

#pragma pack(push, 4)
struct HdbGfxSlot12 {
    uint64_t h1;       // 64-bit canonical path hash
    uint32_t h2_flags; // bits [31:2]=independent 30-bit hash, bit 1=is_dir, bit 0=occupied
};
#pragma pack(pop)
static_assert(sizeof(HdbGfxSlot12) == 12, "HdbGfxSlot12 must be 12 bytes");

struct HdbGfxDirStamp {
    uint64_t dir_h1;        // canonical lowercase rel dir hash (0x1 = root)
    uint32_t dir_h2;        // bits [31:2], bit 0 = occupied
    uint32_t last_check_ms; // GetTickCount() when live ftLastWriteTime was verified
    uint64_t mtime64;       // ftLastWriteTime as uint64_t
};

struct HdbGfxRootIndex {
    bool            used;
    bool            ready;
    bool            bypass_too_large;
    bool            building;
    wchar_t         root_norm[320]; // lowercase, backslashes, no trailing backslash
    size_t          root_len;
    HdbGfxSlot12*   table;
    uint32_t        table_cap;
    uint32_t        entry_count;
    HdbGfxDirStamp* dir_stamps;
    uint32_t        dir_cap;
    uint32_t        dir_count;
    uint64_t        root_mtime64;
    DWORD           last_root_check_ms;
    size_t          resident_bytes;
    double          last_build_ms;
};

static HdbGfxRootIndex  g_hdb_gfx_roots[HDB_GFX_MAX_ROOTS] = {};
static SRWLOCK          g_hdb_gfx_srw = SRWLOCK_INIT;
static volatile LONG    g_hdb_gfx_bg_workers = 0;

static inline void hdb_gfx_ensure_cs() {
    // SRWLOCK_INIT requires no dynamic initialization (kept for call-site compatibility)
}

static inline uint64_t hdb_gfx_ft64(const FILETIME& ft) {
    return (static_cast<uint64_t>(ft.dwHighDateTime) << 32) | static_cast<uint64_t>(ft.dwLowDateTime);
}

static inline bool hdb_gfx_query_mtime64(const wchar_t* path, uint64_t* out_mtime, DWORD* out_attrs = nullptr) {
    WIN32_FILE_ATTRIBUTE_DATA fad{};
    if (!GetFileAttributesExW(path, GetFileExInfoStandard, &fad)) return false;
    if (out_mtime) *out_mtime = hdb_gfx_ft64(fad.ftLastWriteTime);
    if (out_attrs) *out_attrs = fad.dwFileAttributes;
    return true;
}

static inline void hdb_gfx_hash_rel_wpath(const wchar_t* s, size_t len, uint64_t* out_h1, uint32_t* out_h2) {
    uint64_t h1 = 14695981039346656037ull;
    uint32_t h2 = 0x9E3779B9u ^ static_cast<uint32_t>(len * 2654435761u);
    for (size_t i = 0; i < len; ++i) {
        wchar_t c = s[i];
        if (c >= L'A' && c <= L'Z') c = static_cast<wchar_t>(c + (L'a' - L'A'));
        else if (c == L'/') c = L'\\';
        else if (c >= 0x80u) c = static_cast<wchar_t>(towlower(c));
        h1 ^= static_cast<uint64_t>(c);
        h1 *= 1099511628211ull;
        h2 = (h2 * 1664525u + static_cast<uint32_t>(c) + 1013904223u);
        h2 = (h2 << 7) | (h2 >> 25);
    }
    // SplitMix64 + Murmur3 finalizers for strong uniform distribution
    h1 ^= h1 >> 30;
    h1 *= 0xBF58476D1CE4E5B9ull;
    h1 ^= h1 >> 27;
    h1 *= 0x94D049BB133111EBull;
    h1 ^= h1 >> 31;
    h2 = hdb_mix32(h2);
    *out_h1 = h1 ? h1 : 1ull;
    *out_h2 = (h2 & ~3u) ? (h2 & ~3u) : 4u;
}

static inline uint32_t hdb_gfx_slot_index(uint64_t h1, uint32_t cap) {
    // Fast division-free Lemire range reduction (works for both power-of-2 and 1.5M capacities!)
    return static_cast<uint32_t>((static_cast<uint64_t>(static_cast<uint32_t>(h1 ^ (h1 >> 32))) * static_cast<uint64_t>(cap)) >> 32);
}

static inline void hdb_gfx_table_insert(HdbGfxSlot12* tbl, uint32_t cap, uint64_t h1, uint32_t h2_flags) {
    uint32_t idx = hdb_gfx_slot_index(h1, cap);
    for (uint32_t step = 0u; step < cap; ++step) {
        if ((tbl[idx].h2_flags & 1u) == 0u) {
            tbl[idx].h1       = h1;
            tbl[idx].h2_flags = h2_flags | 1u;
            return;
        }
        if (tbl[idx].h1 == h1 && ((tbl[idx].h2_flags ^ h2_flags) & ~3u) == 0u) {
            tbl[idx].h2_flags = h2_flags | 1u;
            return;
        }
        if (++idx == cap) idx = 0u;
    }
}

static inline bool hdb_gfx_table_probe(const HdbGfxSlot12* tbl, uint32_t cap, uint64_t h1, uint32_t h2_masked, bool* out_is_dir) {
    uint32_t idx = hdb_gfx_slot_index(h1, cap);
    for (uint32_t step = 0u; step < cap; ++step) {
        uint32_t hf = tbl[idx].h2_flags;
        if ((hf & 1u) == 0u) return false;
        if (tbl[idx].h1 == h1 && (hf & ~3u) == h2_masked) {
            if (out_is_dir) *out_is_dir = ((hf & 2u) != 0u);
            return true;
        }
        if (++idx == cap) idx = 0u;
    }
    return false;
}

static inline void hdb_gfx_stamp_insert(HdbGfxDirStamp* st, uint32_t mask, uint64_t h1, uint32_t h2_masked,
                                        uint64_t mtime64, DWORD now_ms) {
    uint32_t idx = static_cast<uint32_t>(h1 ^ (h1 >> 32)) & mask;
    for (uint32_t step = 0u; step <= mask; ++step) {
        if ((st[idx].dir_h2 & 1u) == 0u || (st[idx].dir_h1 == h1 && (st[idx].dir_h2 & ~3u) == h2_masked)) {
            st[idx].dir_h1        = h1;
            st[idx].dir_h2        = h2_masked | 1u;
            st[idx].mtime64       = mtime64;
            st[idx].last_check_ms = now_ms;
            return;
        }
        idx = (idx + 1u) & mask;
    }
}

static inline HdbGfxDirStamp* hdb_gfx_stamp_find(HdbGfxDirStamp* st, uint32_t mask, uint64_t h1, uint32_t h2_masked) {
    if (!st || mask == 0u) return nullptr;
    uint32_t idx = static_cast<uint32_t>(h1 ^ (h1 >> 32)) & mask;
    for (uint32_t step = 0u; step <= mask; ++step) {
        uint32_t dh2 = st[idx].dir_h2;
        if ((dh2 & 1u) == 0u) return nullptr;
        if (st[idx].dir_h1 == h1 && (dh2 & ~3u) == h2_masked) return &st[idx];
        idx = (idx + 1u) & mask;
    }
    return nullptr;
}

// Parallel 4-8 worker scanner structures (freed immediately after scan completes!)
struct HdbGfxEntryChunk {
    HdbGfxEntryChunk* next;
    uint32_t          count;
    HdbGfxSlot12      items[4096];
};

struct HdbGfxStampChunk {
    HdbGfxStampChunk* next;
    uint32_t          count;
    struct Rec { uint64_t h1; uint32_t h2; uint64_t mtime64; } items[512];
};

struct HdbGfxDirWorkItem {
    HdbGfxDirWorkItem* next;
    uint32_t           rel_len;
    wchar_t            rel[1]; // flexible tail
};

struct HdbGfxWorkerResult {
    HdbGfxEntryChunk* entry_head;
    HdbGfxStampChunk* stamp_head;
    uint32_t          entry_total;
    uint32_t          stamp_total;
};

struct HdbGfxScanCtx {
    const wchar_t*    root_w;
    size_t            root_len;
    CRITICAL_SECTION  q_cs;
    HANDLE            q_sem;
    HdbGfxDirWorkItem* q_head;
    HdbGfxDirWorkItem* q_tail;
    int32_t           active_workers;
    int32_t           num_workers;
    volatile bool     done;
    std::atomic<uint32_t> total_entries{ 0u };
    std::atomic<bool>     abort_cap{ false };
    HdbGfxWorkerResult results[8];
};

struct HdbGfxWorkerArg {
    HdbGfxScanCtx* ctx;
    int            worker_id;
};

static inline void hdb_gfx_push_dir_locked(HdbGfxScanCtx* ctx, const wchar_t* rel, uint32_t rel_len) {
    auto* item = reinterpret_cast<HdbGfxDirWorkItem*>(
        HeapAlloc(GetProcessHeap(), 0, sizeof(HdbGfxDirWorkItem) + (rel_len + 1u) * sizeof(wchar_t)));
    if (!item) return;
    item->next    = nullptr;
    item->rel_len = rel_len;
    if (rel_len > 0u) memcpy(item->rel, rel, rel_len * sizeof(wchar_t));
    item->rel[rel_len] = L'\0';
    if (ctx->q_tail) ctx->q_tail->next = item;
    else             ctx->q_head       = item;
    ctx->q_tail = item;
    ReleaseSemaphore(ctx->q_sem, 1, nullptr);
}

static DWORD WINAPI hdb_gfx_scan_worker_proc(LPVOID raw_arg) {
    auto* warg = reinterpret_cast<HdbGfxWorkerArg*>(raw_arg);
    HdbGfxScanCtx* ctx = warg->ctx;
    HdbGfxWorkerResult& res = ctx->results[warg->worker_id];

    wchar_t pat_buf[640];
    wchar_t rel_buf[512];
    HdbGfxEntryChunk* cur_ec = nullptr;
    HdbGfxStampChunk* cur_sc = nullptr;

    for (;;) {
        WaitForSingleObject(ctx->q_sem, INFINITE);
        EnterCriticalSection(&ctx->q_cs);
        HdbGfxDirWorkItem* work = ctx->q_head;
        if (work) {
            ctx->q_head = work->next;
            if (!ctx->q_head) ctx->q_tail = nullptr;
            ctx->active_workers++;
        } else if (ctx->done) {
            LeaveCriticalSection(&ctx->q_cs);
            break;
        }
        LeaveCriticalSection(&ctx->q_cs);

        if (!work) continue;

        if (!ctx->abort_cap.load(std::memory_order_relaxed)) {
            // Build "<root>[\<rel>]\*"
            size_t pos = 0u;
            if (ctx->root_len + work->rel_len + 4u < 640u) {
                memcpy(pat_buf, ctx->root_w, ctx->root_len * sizeof(wchar_t));
                pos = ctx->root_len;
                if (work->rel_len > 0u) {
                    pat_buf[pos++] = L'\\';
                    memcpy(pat_buf + pos, work->rel, work->rel_len * sizeof(wchar_t));
                    pos += work->rel_len;
                }
                pat_buf[pos++] = L'\\';
                pat_buf[pos++] = L'*';
                pat_buf[pos]   = L'\0';

                WIN32_FIND_DATAW fd{};
                HANDLE hf = FindFirstFileExW(pat_buf, FindExInfoBasic, &fd,
                                             FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
                if (hf == INVALID_HANDLE_VALUE && GetLastError() == ERROR_INVALID_PARAMETER) {
                    hf = FindFirstFileW(pat_buf, &fd);
                }
                if (hf != INVALID_HANDLE_VALUE) {
                    uint32_t local_added = 0u;
                    do {
                        const wchar_t* fn = fd.cFileName;
                        if (fn[0] == L'.' && (fn[1] == L'\0' || (fn[1] == L'.' && fn[2] == L'\0'))) continue;
                        size_t fn_len = wcslen(fn);
                        size_t nlen = (work->rel_len > 0u) ? (work->rel_len + 1u + fn_len) : fn_len;
                        if (nlen >= 511u) continue;
                        if (work->rel_len > 0u) {
                            memcpy(rel_buf, work->rel, work->rel_len * sizeof(wchar_t));
                            rel_buf[work->rel_len] = L'\\';
                            memcpy(rel_buf + work->rel_len + 1u, fn, (fn_len + 1u) * sizeof(wchar_t));
                        } else {
                            memcpy(rel_buf, fn, (fn_len + 1u) * sizeof(wchar_t));
                        }

                        uint64_t h1 = 0; uint32_t h2 = 0;
                        hdb_gfx_hash_rel_wpath(rel_buf, nlen, &h1, &h2);
                        const bool is_dir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0u;

                        if (!cur_ec || cur_ec->count >= 4096u) {
                            auto* nc = reinterpret_cast<HdbGfxEntryChunk*>(HeapAlloc(GetProcessHeap(), 0, sizeof(HdbGfxEntryChunk)));
                            if (!nc) { ctx->abort_cap.store(true, std::memory_order_relaxed); break; }
                            nc->next = res.entry_head; nc->count = 0u;
                            res.entry_head = nc; cur_ec = nc;
                        }
                        cur_ec->items[cur_ec->count++] = { h1, h2 | (is_dir ? 2u : 0u) | 1u };
                        res.entry_total++;
                        if (++local_added >= 256u) {
                            if (ctx->total_entries.fetch_add(local_added, std::memory_order_relaxed) + local_added > HDB_GFX_MAX_ENTRIES) {
                                ctx->abort_cap.store(true, std::memory_order_relaxed);
                                local_added = 0u;
                                break;
                            }
                            local_added = 0u;
                        }

                        if (is_dir) {
                            if (!cur_sc || cur_sc->count >= 512u) {
                                auto* ns = reinterpret_cast<HdbGfxStampChunk*>(HeapAlloc(GetProcessHeap(), 0, sizeof(HdbGfxStampChunk)));
                                if (ns) {
                                    ns->next = res.stamp_head; ns->count = 0u;
                                    res.stamp_head = ns; cur_sc = ns;
                                }
                            }
                            if (cur_sc && cur_sc->count < 512u) {
                                cur_sc->items[cur_sc->count++] = { h1, h2, hdb_gfx_ft64(fd.ftLastWriteTime) };
                                res.stamp_total++;
                            }
                            EnterCriticalSection(&ctx->q_cs);
                            hdb_gfx_push_dir_locked(ctx, rel_buf, static_cast<uint32_t>(nlen));
                            LeaveCriticalSection(&ctx->q_cs);
                        }
                    } while (FindNextFileW(hf, &fd));
                    FindClose(hf);
                    if (local_added > 0u) {
                        if (ctx->total_entries.fetch_add(local_added, std::memory_order_relaxed) + local_added > HDB_GFX_MAX_ENTRIES) {
                            ctx->abort_cap.store(true, std::memory_order_relaxed);
                        }
                    }
                }
            }
        }
        HeapFree(GetProcessHeap(), 0, work);

        EnterCriticalSection(&ctx->q_cs);
        ctx->active_workers--;
        if (ctx->active_workers == 0 && ctx->q_head == nullptr && !ctx->done) {
            ctx->done = true;
            ReleaseSemaphore(ctx->q_sem, ctx->num_workers, nullptr);
        }
        LeaveCriticalSection(&ctx->q_cs);
    }
    return 0;
}

static void hdb_gfx_free_root_locked(HdbGfxRootIndex* r) {
    if (!r) return;
    if (r->table) {
        VirtualFree(r->table, 0, MEM_RELEASE);
        r->table = nullptr;
    }
    if (r->dir_stamps) {
        VirtualFree(r->dir_stamps, 0, MEM_RELEASE);
        r->dir_stamps = nullptr;
    }
    r->ready            = false;
    r->bypass_too_large = false;
    r->table_cap        = 0u;
    r->entry_count      = 0u;
    r->dir_cap          = 0u;
    r->dir_count        = 0u;
    r->resident_bytes   = 0u;
}

static bool hdb_gfx_build_root_index(int root_idx, bool already_claimed = false) {
    if (root_idx < 0 || root_idx >= static_cast<int>(HDB_GFX_MAX_ROOTS)) return false;
    wchar_t root_copy[320] = {};
    size_t  root_len = 0u;
    AcquireSRWLockExclusive(&g_hdb_gfx_srw);
    HdbGfxRootIndex& rr = g_hdb_gfx_roots[root_idx];
    if (!rr.used || (!already_claimed && rr.building)) {
        if (already_claimed) rr.building = false;
        ReleaseSRWLockExclusive(&g_hdb_gfx_srw);
        return false;
    }
    rr.building = true;
    wcsncpy(root_copy, rr.root_norm, 319);
    root_len = rr.root_len;
    ReleaseSRWLockExclusive(&g_hdb_gfx_srw);

    LARGE_INTEGER fq{}, t0{}, t1{};
    QueryPerformanceFrequency(&fq);
    QueryPerformanceCounter(&t0);

    uint64_t root_mtime = 0u;
    DWORD    root_attrs = 0u;
    if (!hdb_gfx_query_mtime64(root_copy, &root_mtime, &root_attrs) ||
        (root_attrs & FILE_ATTRIBUTE_DIRECTORY) == 0u) {
        AcquireSRWLockExclusive(&g_hdb_gfx_srw);
        g_hdb_gfx_roots[root_idx].building = false;
        ReleaseSRWLockExclusive(&g_hdb_gfx_srw);
        return false;
    }

    SYSTEM_INFO si{};
    GetSystemInfo(&si);
    int n_workers = static_cast<int>(si.dwNumberOfProcessors);
    if (n_workers < 4) n_workers = 4;
    if (n_workers > 8) n_workers = 8;

    auto* ctx = reinterpret_cast<HdbGfxScanCtx*>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(HdbGfxScanCtx)));
    if (!ctx) {
        AcquireSRWLockExclusive(&g_hdb_gfx_srw);
        g_hdb_gfx_roots[root_idx].building = false;
        ReleaseSRWLockExclusive(&g_hdb_gfx_srw);
        return false;
    }
    ctx->root_w      = root_copy;
    ctx->root_len    = root_len;
    ctx->num_workers = n_workers;
    InitializeCriticalSection(&ctx->q_cs);
    ctx->q_sem = CreateSemaphoreW(nullptr, 0, 0x7FFFFFFF, nullptr);
    hdb_gfx_push_dir_locked(ctx, L"", 0u);

    HANDLE          threads[8] = {};
    HdbGfxWorkerArg wargs[8]   = {};
    int             started    = 0;
    for (int i = 0; i < n_workers; ++i) {
        wargs[i] = { ctx, i };
        threads[i] = CreateThread(nullptr, 0, &hdb_gfx_scan_worker_proc, &wargs[i], 0, nullptr);
        if (threads[i]) ++started;
    }
    if (started == 0) {
        // Fallback single-threaded execution if CreateThread fails
        wargs[0] = { ctx, 0 };
        ctx->num_workers = 1;
        hdb_gfx_scan_worker_proc(&wargs[0]);
    } else {
        WaitForMultipleObjects(static_cast<DWORD>(started), threads, TRUE, INFINITE);
        for (int i = 0; i < started; ++i) CloseHandle(threads[i]);
    }
    // Drain any leftover queue items (only possible on abort_cap)
    while (ctx->q_head) {
        HdbGfxDirWorkItem* nx = ctx->q_head->next;
        HeapFree(GetProcessHeap(), 0, ctx->q_head);
        ctx->q_head = nx;
    }
    CloseHandle(ctx->q_sem);
    DeleteCriticalSection(&ctx->q_cs);

    uint32_t tot_entries = 0u, tot_stamps = 0u;
    for (int i = 0; i < 8; ++i) {
        tot_entries += ctx->results[i].entry_total;
        tot_stamps  += ctx->results[i].stamp_total;
    }
    const bool aborted = ctx->abort_cap.load(std::memory_order_acquire) || (tot_entries > HDB_GFX_MAX_ENTRIES);

    HdbGfxSlot12*   new_tbl    = nullptr;
    uint32_t        new_cap    = 0u;
    HdbGfxDirStamp* new_stamps = nullptr;
    uint32_t        new_dcap   = 0u;
    size_t          new_bytes  = 0u;
    bool            ok         = false;

    if (!aborted) {
        if      (tot_entries <= 16384u)   new_cap = 32768u;    // 384 KB
        else if (tot_entries <= 65536u)   new_cap = 131072u;   // 1.5 MB
        else if (tot_entries <= 262144u)  new_cap = 524288u;   // 6.0 MB
        else if (tot_entries <= 800000u)  new_cap = 1048576u;  // 12.0 MB (692k files = 66% load!)
        else                              new_cap = 1572864u;  // 18.0 MB (up to 1.25M files!)

        uint32_t dcap = 256u;
        while (dcap < (tot_stamps + 2u) * 2u && dcap < 16384u) dcap <<= 1;
        new_dcap = dcap;

        const size_t tbl_bytes = static_cast<size_t>(new_cap) * sizeof(HdbGfxSlot12);
        const size_t st_bytes  = static_cast<size_t>(new_dcap) * sizeof(HdbGfxDirStamp);
        if (tbl_bytes + st_bytes <= HDB_GFX_MAX_RAM_BYTES) {
            new_tbl    = reinterpret_cast<HdbGfxSlot12*>(VirtualAlloc(nullptr, tbl_bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
            new_stamps = reinterpret_cast<HdbGfxDirStamp*>(VirtualAlloc(nullptr, st_bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
            if (new_tbl && new_stamps) {
                const DWORD now_ms = GetTickCount();
                const uint32_t dmask = new_dcap - 1u;
                // Insert root stamp (empty rel -> h1=1, h2=4)
                hdb_gfx_stamp_insert(new_stamps, dmask, 1ull, 4u, root_mtime, now_ms);
                for (int i = 0; i < 8; ++i) {
                    HdbGfxEntryChunk* ec = ctx->results[i].entry_head;
                    while (ec) {
                        for (uint32_t k = 0u; k < ec->count; ++k) {
                            hdb_gfx_table_insert(new_tbl, new_cap, ec->items[k].h1, ec->items[k].h2_flags);
                        }
                        HdbGfxEntryChunk* nx = ec->next;
                        HeapFree(GetProcessHeap(), 0, ec);
                        ec = nx;
                    }
                    ctx->results[i].entry_head = nullptr;

                    HdbGfxStampChunk* sc = ctx->results[i].stamp_head;
                    while (sc) {
                        for (uint32_t k = 0u; k < sc->count; ++k) {
                            hdb_gfx_stamp_insert(new_stamps, dmask, sc->items[k].h1, sc->items[k].h2, sc->items[k].mtime64, now_ms);
                        }
                        HdbGfxStampChunk* nx = sc->next;
                        HeapFree(GetProcessHeap(), 0, sc);
                        sc = nx;
                    }
                    ctx->results[i].stamp_head = nullptr;
                }
                new_bytes = tbl_bytes + st_bytes;
                ok = true;
            }
        }
    }

    // Free any remaining scan chunks on failure/abort
    for (int i = 0; i < 8; ++i) {
        HdbGfxEntryChunk* ec = ctx->results[i].entry_head;
        while (ec) { HdbGfxEntryChunk* nx = ec->next; HeapFree(GetProcessHeap(), 0, ec); ec = nx; }
        HdbGfxStampChunk* sc = ctx->results[i].stamp_head;
        while (sc) { HdbGfxStampChunk* nx = sc->next; HeapFree(GetProcessHeap(), 0, sc); sc = nx; }
    }
    HeapFree(GetProcessHeap(), 0, ctx);

    QueryPerformanceCounter(&t1);
    const double build_ms = (fq.QuadPart > 0) ? (1000.0 * static_cast<double>(t1.QuadPart - t0.QuadPart) / static_cast<double>(fq.QuadPart)) : 0.0;

    AcquireSRWLockExclusive(&g_hdb_gfx_srw);
    HdbGfxRootIndex& r = g_hdb_gfx_roots[root_idx];
    hdb_gfx_free_root_locked(&r);
    if (ok) {
        r.table              = new_tbl;
        r.table_cap          = new_cap;
        r.entry_count        = tot_entries;
        r.dir_stamps         = new_stamps;
        r.dir_cap            = new_dcap;
        r.dir_count          = tot_stamps + 1u;
        r.root_mtime64       = root_mtime;
        r.last_root_check_ms = GetTickCount();
        r.resident_bytes     = new_bytes;
        r.last_build_ms      = build_ms;
        r.bypass_too_large   = false;
        r.ready              = true;
        g_hdb_stats.gfx_idx_builds.fetch_add(1u, std::memory_order_relaxed);
    } else {
        if (new_tbl) VirtualFree(new_tbl, 0, MEM_RELEASE);
        if (new_stamps) VirtualFree(new_stamps, 0, MEM_RELEASE);
        r.bypass_too_large = aborted;
        r.ready            = false;
    }
    r.building = false;
    ReleaseSRWLockExclusive(&g_hdb_gfx_srw);
    return ok;
}

static DWORD WINAPI hdb_gfx_async_builder_proc(LPVOID raw_idx) {
    int idx = static_cast<int>(reinterpret_cast<intptr_t>(raw_idx));
    hdb_gfx_build_root_index(idx, true);
    InterlockedDecrement(&g_hdb_gfx_bg_workers);
    return 0;
}

static bool hdb_gfx_schedule_async_build(int root_idx) {
    if (root_idx < 0 || root_idx >= static_cast<int>(HDB_GFX_MAX_ROOTS)) return false;
    AcquireSRWLockExclusive(&g_hdb_gfx_srw);
    HdbGfxRootIndex& rr = g_hdb_gfx_roots[root_idx];
    if (!rr.used || rr.building || rr.ready || rr.bypass_too_large) {
        ReleaseSRWLockExclusive(&g_hdb_gfx_srw);
        return false;
    }
    rr.building = true;
    ReleaseSRWLockExclusive(&g_hdb_gfx_srw);
    InterlockedIncrement(&g_hdb_gfx_bg_workers);
    HANDLE th = CreateThread(nullptr, 0, &hdb_gfx_async_builder_proc,
                             reinterpret_cast<LPVOID>(static_cast<intptr_t>(root_idx)), 0, nullptr);
    if (th) {
        SetThreadPriority(th, THREAD_PRIORITY_BELOW_NORMAL);
        CloseHandle(th);
        g_hdb_stats.gfx_idx_async_builds.fetch_add(1u, std::memory_order_relaxed);
        return true;
    }
    AcquireSRWLockExclusive(&g_hdb_gfx_srw);
    g_hdb_gfx_roots[root_idx].building = false;
    ReleaseSRWLockExclusive(&g_hdb_gfx_srw);
    InterlockedDecrement(&g_hdb_gfx_bg_workers);
    return false;
}

static void hdb_gfx_wait_async_for_test(DWORD timeout_ms = 5000u) {
    const DWORD t0 = GetTickCount();
    while (InterlockedCompareExchange(&g_hdb_gfx_bg_workers, 0, 0) > 0 && (GetTickCount() - t0) < timeout_ms) {
        Sleep(2);
    }
}

// Parse "<root>\data\graphics[\<rel>]" (case-insensitive) into normalized root & relative path
static bool hdb_gfx_split_graphics_path(const wchar_t* full_path,
                                        wchar_t* out_root, size_t root_cap, size_t* out_root_len,
                                        wchar_t* out_rel,  size_t rel_cap,  size_t* out_rel_len) {
    if (!full_path || !full_path[0]) return false;
    wchar_t norm[512];
    size_t len = 0u;
    for (; full_path[len] && len < 511u; ++len) {
        wchar_t c = full_path[len];
        if (c == L'*' || c == L'?') return false;
        if (c >= L'A' && c <= L'Z') c = static_cast<wchar_t>(c + (L'a' - L'A'));
        else if (c == L'/') c = L'\\';
        else if (c >= 0x80u) c = static_cast<wchar_t>(towlower(c));
        norm[len] = c;
    }
    if (full_path[len] != L'\0') return false; // too long -> bypass safely
    while (len > 0u && norm[len - 1u] == L'\\') --len;
    norm[len] = L'\0';
    // Reject relative traversal "\..\"
    if (wcsstr(norm, L"\\..\\") != nullptr || (len >= 3u && wcscmp(norm + len - 3u, L"\\..") == 0)) return false;

    // Support BOTH "<root>\data\graphics[\<rel>]" (Slot 0) AND "<root>\data\graphics_eras\<profile>[\<rel>]" (Slot 1)
    size_t root_end = 0u;
    const wchar_t* eras_marker = wcsstr(norm, L"\\data\\graphics_eras\\");
    if (eras_marker) {
        size_t pstart = static_cast<size_t>((eras_marker - norm) + 20u); // len("\\data\\graphics_eras\\") == 20
        if (pstart >= len) return false;
        size_t pend = pstart;
        while (pend < len && norm[pend] != L'\\') ++pend;
        if (pend == pstart) return false;
        root_end = pend;
    } else {
        const wchar_t* marker = wcsstr(norm, L"\\data\\graphics");
        if (!marker) return false;
        root_end = static_cast<size_t>((marker - norm) + 14u); // len("\\data\\graphics") == 14
        if (root_end < len && norm[root_end] != L'\\') return false;        // e.g. "\data\graphics_old"
    }
    if (root_end >= root_cap) return false;

    memcpy(out_root, norm, root_end * sizeof(wchar_t));
    out_root[root_end] = L'\0';
    *out_root_len = root_end;

    if (root_end == len) {
        out_rel[0]   = L'\0';
        *out_rel_len = 0u;
    } else {
        size_t rstart = root_end + 1u;
        while (rstart < len && norm[rstart] == L'\\') ++rstart;
        size_t rlen = len - rstart;
        if (rlen >= rel_cap) return false;
        memcpy(out_rel, norm + rstart, (rlen + 1u) * sizeof(wchar_t));
        *out_rel_len = rlen;
    }
    return true;
}

static bool hdb_gfx_index_lookup(const wchar_t* full_path, DWORD* out_attrs, DWORD* out_err) {
    if (!g_hdb_cfg.fast_graphics_dir_index || !full_path || !full_path[0]) return false;
    wchar_t root_w[320];
    wchar_t rel_w[512];
    size_t  root_len = 0u, rel_len = 0u;
    if (!hdb_gfx_split_graphics_path(full_path, root_w, 320, &root_len, rel_w, 512, &rel_len)) {
        return false;
    }

    // Precompute hashes OUTSIDE any lock so SRWLOCK shared critical section is ~20 ns!
    uint64_t qh1 = 0u; uint32_t qh2 = 0u;
    if (rel_len > 0u) hdb_gfx_hash_rel_wpath(rel_w, rel_len, &qh1, &qh2);
    size_t parent_len = 0u;
    for (size_t k = rel_len; k > 0u; --k) {
        if (rel_w[k - 1u] == L'\\') { parent_len = k - 1u; break; }
    }
    uint64_t ph1 = 1ull; uint32_t ph2 = 4u;
    if (parent_len > 0u) hdb_gfx_hash_rel_wpath(rel_w, parent_len, &ph1, &ph2);

    const DWORD now_ms = GetTickCount();
    const bool in_match = g_in_fm2006_host && g_hdb_any_match_active.load(std::memory_order_acquire);

    // SINGLE shared SRWLOCK fast-path for ready roots (zero exclusive lock contention!)
    int idx = -1;
    bool need_register = false;
    bool need_build = false;
    bool need_mtime_check = false;
    bool check_root_only = false;
    uint64_t expected_mtime = 0u;
    bool found = false;
    bool is_dir = false;
    bool fast_hit_ready = false;

    AcquireSRWLockShared(&g_hdb_gfx_srw);
    for (int i = 0; i < static_cast<int>(HDB_GFX_MAX_ROOTS); ++i) {
        if (g_hdb_gfx_roots[i].used && g_hdb_gfx_roots[i].root_len == root_len &&
            wcscmp(g_hdb_gfx_roots[i].root_norm, root_w) == 0) {
            idx = i;
            break;
        }
    }
    if (idx < 0) {
        need_register = true;
    } else {
        HdbGfxRootIndex& r = g_hdb_gfx_roots[idx];
        if (r.bypass_too_large || r.building) {
            ReleaseSRWLockShared(&g_hdb_gfx_srw);
            return false;
        }
        if (!r.ready || !r.table || !r.dir_stamps) {
            need_build = true;
        } else {
            if (!in_match) {
                if (rel_len == 0u) {
                    if ((now_ms - r.last_root_check_ms) >= HDB_GFX_DIR_RECHECK_MS) {
                        need_mtime_check = true;
                        check_root_only  = true;
                        expected_mtime   = r.root_mtime64;
                        r.last_root_check_ms = now_ms;
                    }
                } else {
                    HdbGfxDirStamp* ds = hdb_gfx_stamp_find(r.dir_stamps, r.dir_cap - 1u, ph1, ph2);
                    if (ds) {
                        if ((now_ms - ds->last_check_ms) >= HDB_GFX_DIR_RECHECK_MS) {
                            need_mtime_check  = true;
                            expected_mtime    = ds->mtime64;
                            ds->last_check_ms = now_ms;
                        }
                    } else if ((now_ms - r.last_root_check_ms) >= HDB_GFX_DIR_RECHECK_MS) {
                        need_mtime_check     = true;
                        check_root_only      = true;
                        expected_mtime       = r.root_mtime64;
                        r.last_root_check_ms = now_ms;
                    }
                }
            }
            if (!need_mtime_check) {
                fast_hit_ready = true;
                if (rel_len == 0u) {
                    found = true; is_dir = true;
                } else {
                    found = hdb_gfx_table_probe(r.table, r.table_cap, qh1, qh2, &is_dir);
                }
            }
        }
    }
    ReleaseSRWLockShared(&g_hdb_gfx_srw);

    if (fast_hit_ready) {
        if (found) {
            if (out_attrs) *out_attrs = is_dir ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_ARCHIVE;
            if (out_err)   *out_err   = NO_ERROR;
            g_hdb_stats.gfx_idx_pos_hits.fetch_add(1u, std::memory_order_relaxed);
        } else {
            if (out_attrs) *out_attrs = INVALID_FILE_ATTRIBUTES;
            if (out_err)   *out_err   = ERROR_FILE_NOT_FOUND;
            g_hdb_stats.gfx_idx_neg_hits.fetch_add(1u, std::memory_order_relaxed);
        }
        return true;
    }

    if (need_register) {
        AcquireSRWLockExclusive(&g_hdb_gfx_srw);
        for (int i = 0; i < static_cast<int>(HDB_GFX_MAX_ROOTS); ++i) {
            if (g_hdb_gfx_roots[i].used && g_hdb_gfx_roots[i].root_len == root_len &&
                wcscmp(g_hdb_gfx_roots[i].root_norm, root_w) == 0) {
                idx = i; break;
            }
        }
        if (idx < 0) {
            for (int i = 0; i < static_cast<int>(HDB_GFX_MAX_ROOTS); ++i) {
                if (!g_hdb_gfx_roots[i].used) {
                    idx = i;
                    g_hdb_gfx_roots[i].used     = true;
                    g_hdb_gfx_roots[i].root_len = root_len;
                    memcpy(g_hdb_gfx_roots[i].root_norm, root_w, (root_len + 1u) * sizeof(wchar_t));
                    break;
                }
            }
        }
        if (idx >= 0 && !g_hdb_gfx_roots[idx].ready && !g_hdb_gfx_roots[idx].building && !g_hdb_gfx_roots[idx].bypass_too_large) {
            need_build = true;
        }
        ReleaseSRWLockExclusive(&g_hdb_gfx_srw);
    }

    if (idx < 0) return false;

    if (need_build) {
        // v0.6.2 CRITICAL ANTI-FREEZE FIX:
        // In live FM 2006 (or async test mode), NEVER block the UI/match thread for 230-450ms!
        // Kick off low-priority background build and fall through cleanly to OS/stat_cache with 0 ms stall!
        if (g_in_fm2006_host || g_hdb_gfx_force_async_for_test.load(std::memory_order_acquire)) {
            hdb_gfx_schedule_async_build(idx);
            return false;
        }
        if (!hdb_gfx_build_root_index(idx)) return false;
    }

    if (need_mtime_check) {
        wchar_t chk_path[640];
        if (check_root_only || parent_len == 0u) {
            memcpy(chk_path, root_w, (root_len + 1u) * sizeof(wchar_t));
        } else {
            memcpy(chk_path, root_w, root_len * sizeof(wchar_t));
            chk_path[root_len] = L'\\';
            memcpy(chk_path + root_len + 1u, rel_w, parent_len * sizeof(wchar_t));
            chk_path[root_len + 1u + parent_len] = L'\0';
        }
        uint64_t live_mtime = 0u;
        // Only invalidate if OS query SUCCEEDED and mtime genuinely changed (never nuke on transient OS/AV miss!)
        if (hdb_gfx_query_mtime64(chk_path, &live_mtime) && live_mtime != 0u && live_mtime != expected_mtime) {
            AcquireSRWLockExclusive(&g_hdb_gfx_srw);
            hdb_gfx_free_root_locked(&g_hdb_gfx_roots[idx]);
            ReleaseSRWLockExclusive(&g_hdb_gfx_srw);
            g_hdb_stats.gfx_idx_mtime_invalidations.fetch_add(1u, std::memory_order_relaxed);
            g_hdb_stats.gfx_idx_invalidations.fetch_add(1u, std::memory_order_relaxed);
            if (g_in_fm2006_host) hdb_gfx_schedule_async_build(idx);
            return false;
        }
    }

    if (rel_len == 0u) {
        if (out_attrs) *out_attrs = FILE_ATTRIBUTE_DIRECTORY;
        if (out_err)   *out_err   = NO_ERROR;
        g_hdb_stats.gfx_idx_pos_hits.fetch_add(1u, std::memory_order_relaxed);
        return true;
    }

    AcquireSRWLockShared(&g_hdb_gfx_srw);
    HdbGfxRootIndex& rl = g_hdb_gfx_roots[idx];
    if (!rl.ready || !rl.table) {
        ReleaseSRWLockShared(&g_hdb_gfx_srw);
        return false;
    }
    found = hdb_gfx_table_probe(rl.table, rl.table_cap, qh1, qh2, &is_dir);
    ReleaseSRWLockShared(&g_hdb_gfx_srw);

    if (found) {
        if (out_attrs) *out_attrs = is_dir ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_ARCHIVE;
        if (out_err)   *out_err   = NO_ERROR;
        g_hdb_stats.gfx_idx_pos_hits.fetch_add(1u, std::memory_order_relaxed);
    } else {
        if (out_attrs) *out_attrs = INVALID_FILE_ATTRIBUTES;
        if (out_err)   *out_err   = ERROR_FILE_NOT_FOUND;
        g_hdb_stats.gfx_idx_neg_hits.fetch_add(1u, std::memory_order_relaxed);
    }
    return true;
}

static void hdb_gfx_index_on_fs_mutation(const wchar_t* path) {
    if (!path || !path[0]) return;
    // Fast pre-check without lock: ignore ANY path that does not even mention "graphics"
    // (eliminates false invalidations from logs, .pks, .cmt, .fm, .tmp, \cache\*.dat, etc.!)
    wchar_t norm[512];
    hdb_norm_wpath_lower(path, norm, 512);
    if (wcsstr(norm, L"\\data\\graphics") == nullptr) return;
    size_t len = wcslen(norm);

    AcquireSRWLockExclusive(&g_hdb_gfx_srw);
    for (int i = 0; i < static_cast<int>(HDB_GFX_MAX_ROOTS); ++i) {
        HdbGfxRootIndex& r = g_hdb_gfx_roots[i];
        if (!r.used || (!r.ready && !r.bypass_too_large)) continue;
        if (len >= r.root_len && wcsncmp(norm, r.root_norm, r.root_len) == 0 &&
            (len == r.root_len || norm[r.root_len] == L'\\')) {
            hdb_gfx_free_root_locked(&r);
            g_hdb_stats.gfx_idx_invalidations.fetch_add(1u, std::memory_order_relaxed);
        }
    }
    ReleaseSRWLockExclusive(&g_hdb_gfx_srw);
}

static void hdb_gfx_invalidate_overlay_slot() {
    AcquireSRWLockExclusive(&g_hdb_gfx_srw);
    for (int i = 0; i < static_cast<int>(HDB_GFX_MAX_ROOTS); ++i) {
        if (g_hdb_gfx_roots[i].used && wcsstr(g_hdb_gfx_roots[i].root_norm, L"\\data\\graphics_eras\\") != nullptr) {
            hdb_gfx_free_root_locked(&g_hdb_gfx_roots[i]);
            g_hdb_gfx_roots[i].used = false;
        }
    }
    ReleaseSRWLockExclusive(&g_hdb_gfx_srw);
}

static bool hdb_gfx_overlay_probe_file(const wchar_t* overlay_full_path, DWORD* out_attrs, DWORD* out_err) {
    if (!overlay_full_path || !overlay_full_path[0]) return false;
    return hdb_gfx_index_lookup(overlay_full_path, out_attrs, out_err);
}

static void hdb_gfx_index_invalidate_all() {
    AcquireSRWLockExclusive(&g_hdb_gfx_srw);
    for (int i = 0; i < static_cast<int>(HDB_GFX_MAX_ROOTS); ++i) {
        if (g_hdb_gfx_roots[i].used && (g_hdb_gfx_roots[i].ready || g_hdb_gfx_roots[i].bypass_too_large)) {
            hdb_gfx_free_root_locked(&g_hdb_gfx_roots[i]);
            g_hdb_stats.gfx_idx_invalidations.fetch_add(1u, std::memory_order_relaxed);
        }
    }
    ReleaseSRWLockExclusive(&g_hdb_gfx_srw);
}

static void hdb_gfx_index_shutdown() {
    for (int w = 0; w < 200 && g_hdb_gfx_bg_workers > 0; ++w) Sleep(5);
    AcquireSRWLockExclusive(&g_hdb_gfx_srw);
    for (int i = 0; i < static_cast<int>(HDB_GFX_MAX_ROOTS); ++i) {
        hdb_gfx_free_root_locked(&g_hdb_gfx_roots[i]);
        g_hdb_gfx_roots[i].used = false;
    }
    ReleaseSRWLockExclusive(&g_hdb_gfx_srw);
}

// =============================================================================
// 10. Module 45B — Bit-Exact SSE2 Replacement for Match Engine isqrt (0x0098E100)
// =============================================================================
// Exact C++ translation of fm2006_2024.exe @ 0x0098E100..0x0098E17F (__stdcall, ret 8)
// used as ground-truth reference in x86 exhaustive equivalence & benchmark tests.
static inline uint32_t hdb_match_isqrt_vanilla_ref(int32_t dx, int32_t dy) {
    uint32_t ecx = static_cast<uint32_t>(dx);
    ecx *= ecx;
    uint32_t edx = static_cast<uint32_t>(dy);
    edx *= edx;
    edx += ecx;
    uint32_t eax = 0u;
    uint32_t edi = edx;
    uint32_t ebx = 0x1000u;
    uint32_t esi = (edi < 0x400000u) ? 0xFFFFFFFFu : 0u;
    edi -= 0x400000u;
    eax = ((eax - ebx) & esi) + ebx;
    edi += ((edx - edi) & esi);
    for (uint32_t cl = 10u; cl >= 1u; --cl) {
        edx = 1u << cl;
        ebx = edx + edx;
        edx = (edx | eax) << cl;
        ebx = ebx | eax;
        esi = (edi < edx) ? 0xFFFFFFFFu : 0u;
        edi -= edx;
        eax = ((eax - ebx) & esi) + ebx;
        edi += (edx & esi);
    }
    edx = 1u + eax;
    ebx = 2u + eax;
    esi = (edi < edx) ? 0xFFFFFFFFu : 0u;
    eax = ((eax - ebx) & esi) + ebx;
    return eax >> 1;
}

// Bit-exact SSE2 implementation (100% identical to 0x0098E100 across ALL 2^32 sums!)
// Proven: 4095^2 = 16,769,025 = 0x00FFE001; for every sum >= 0x00FFE001 (including wraps),
// the vanilla 12-iteration unsigned-borrow loop returns exactly 4095 (0xFFF).
// For sum < 0x00FFE001, sum fits losslessly in signed int32_t and 53-bit IEEE-754 double,
// and the 1-step integer guard guarantees rounding-mode immunity even under altered MXCSR!
static inline uint32_t hdb_match_isqrt_sse2_core(int32_t dx, int32_t dy) {
    const uint32_t udx = static_cast<uint32_t>(dx);
    const uint32_t udy = static_cast<uint32_t>(dy);
    const uint32_t sum = (udx * udx) + (udy * udy);
    if (__builtin_expect(sum >= 0x00FFE001u, 0)) return 4095u;
    __m128d v = _mm_cvtsi32_sd(_mm_setzero_pd(), static_cast<int32_t>(sum));
    __m128d s = _mm_sqrt_sd(v, v);
    uint32_t r = static_cast<uint32_t>(_mm_cvttsd_si32(s));
    if (__builtin_expect(r * r > sum, 0)) --r;
    else if (__builtin_expect((r + 1u) * (r + 1u) <= sum, 0)) ++r;
    return r;
}

using HdbMatchIsqrtFn = uint32_t (__stdcall*)(int32_t dx, int32_t dy);
static HdbMatchIsqrtFn g_orig_hdb_match_isqrt = nullptr;

static uint32_t __stdcall hook_hdb_match_isqrt_sse2(int32_t dx, int32_t dy) {
    ++g_hdb_isqrt_calls_fast;
    return hdb_match_isqrt_sse2_core(dx, dy);
}

static int hdb_install_match_isqrt_sse2_hook() {
    if (!g_hdb_cfg.fast_match_isqrt_sse2) return 0;
    // Verified prologue at 0x0098E100: 8B 4C 24 04 33 C0 0F AF C9 (9 bytes)
    static const uint8_t exp_isqrt[9] = { 0x8B, 0x4C, 0x24, 0x04, 0x33, 0xC0, 0x0F, 0xAF, 0xC9 };
    g_orig_hdb_match_isqrt = reinterpret_cast<HdbMatchIsqrtFn>(
        install_hook(0x0098E100u, exp_isqrt, sizeof(exp_isqrt),
                     reinterpret_cast<void*>(&hook_hdb_match_isqrt_sse2), true));
    return g_orig_hdb_match_isqrt ? 1 : 0;
}

// =============================================================================
// 6. Global Cache Invalidation, Hook Installation & Clean Shutdown
// =============================================================================
static inline void huge_db_perf_invalidate_all(const char* /*reason*/ = nullptr) {
    g_huge_db_cache_gen.fetch_add(1u, std::memory_order_acq_rel);
    g_hdb_stats.cache_gen_bumps.fetch_add(1u, std::memory_order_relaxed);
    hdb_stat_cache_invalidate_all();
    hdb_pks_clear_all();
    g_hdb_proc_ui.last_game_date      = 0u;
    g_hdb_proc_ui.last_date_change_ms = 0u;
    g_hdb_proc_ui.quiet_active        = false;
}

static inline int hdb_patch_mslu_slot(uintptr_t* slot, uintptr_t exp_stub, void* fn_ptr, void** out_prev) {
    if (!slot || !fn_ptr) return 0;
    uintptr_t cur = *slot;
    if (cur == reinterpret_cast<uintptr_t>(fn_ptr)) return 1;
    if (cur != exp_stub && cur < 0x10000000u) return 0;
    if (out_prev) {
        *out_prev = (cur != exp_stub && cur >= 0x10000000u) ? reinterpret_cast<void*>(cur) : nullptr;
    }
    DWORD old = 0;
    if (!VirtualProtect(slot, 4, PAGE_READWRITE, &old)) return 0;
    *slot = reinterpret_cast<uintptr_t>(fn_ptr);
    VirtualProtect(slot, 4, old, &old);
    return 1;
}

static void install_huge_db_perf_hooks() {
    hdb_load_ini_config();
    hdb_ensure_cs();
    hdb_gfx_ensure_cs();

    // 1. Patch SAVE_PACKER::alloc_buffers (0x00C84CE0) minimum buffer floor: 100 KB (0x19000) -> 512 KB (0x80000)
    int packer_buf_ok = 0;
    if (g_hdb_cfg.fast_save_packer_buf) {
        static const uint8_t exp_cmp[6] = { 0x81, 0xFE, 0x00, 0x90, 0x01, 0x00 };
        static const uint8_t new_cmp[6] = { 0x81, 0xFE, 0x00, 0x00, 0x08, 0x00 }; // 512 KB floor
        static const uint8_t exp_mov[5] = { 0xBE, 0x00, 0x90, 0x01, 0x00 };
        static const uint8_t new_mov[5] = { 0xBE, 0x00, 0x00, 0x08, 0x00 };       // 512 KB floor
        if (verify_bytes(0x00C84D0Au, exp_cmp, sizeof(exp_cmp)) &&
            verify_bytes(0x00C84D15u, exp_mov, sizeof(exp_mov)) &&
            verify_bytes(0x00C84D5Du, exp_cmp, sizeof(exp_cmp)) &&
            verify_bytes(0x00C84D68u, exp_mov, sizeof(exp_mov))) {
            patch_code_bytes(0x00C84D0Au, new_cmp, sizeof(new_cmp));
            patch_code_bytes(0x00C84D15u, new_mov, sizeof(new_mov));
            patch_code_bytes(0x00C84D5Du, new_cmp, sizeof(new_cmp));
            patch_code_bytes(0x00C84D68u, new_mov, sizeof(new_mov));
            packer_buf_ok = 1;
        }
    }

    // 2. Install GetFileAttributesW hook (Graphics Dir Index + 2048-slot Stat Cache) + Dir invalidators
    int stat_ok = 0;
    if (g_hdb_cfg.fast_stat_cache || g_hdb_cfg.fast_graphics_dir_index) {
        if (g_hdb_cfg.fast_stat_cache) hdb_stat_cache_ensure_table();
        int s1 = hdb_patch_mslu_slot(reinterpret_cast<uintptr_t*>(0x0131F0E0u), 0x00D90F7Fu,
                                     reinterpret_cast<void*>(&hook_hdb_get_file_attributes_w),
                                     reinterpret_cast<void**>(&g_orig_hdb_get_file_attr_w));
        int s2 = hdb_patch_mslu_slot(reinterpret_cast<uintptr_t*>(0x0131F0A8u), 0x00D90FA4u,
                                     reinterpret_cast<void*>(&hook_hdb_create_dir_w),
                                     reinterpret_cast<void**>(&g_orig_hdb_create_dir_w));
        int s3 = hdb_patch_mslu_slot(reinterpret_cast<uintptr_t*>(0x0131F11Cu), 0x00D90F10u,
                                     reinterpret_cast<void*>(&hook_hdb_remove_dir_w),
                                     reinterpret_cast<void**>(&g_orig_hdb_remove_dir_w));
        stat_ok = s1 + s2 + s3;
    }

    // 3. Install Module 45B bit-exact SSE2 Match Engine isqrt (0x0098E100)
    int isqrt_ok = hdb_install_match_isqrt_sse2_hook();

    log_newgame_diag("HugeDBPerf (Module 45+45B): wbuf=%d rbuf256k=%d pks_mdt=%d packer512k=%d zlib_pool=%d "
                     "bteam_o1=%d uid_mru16=%d gfx_dir_idx=%d stat_cache=%d/3 isqrt_sse2=%d ui_throttle=%d",
                     g_hdb_cfg.fast_save_write_buf ? 1 : 0,
                     g_hdb_cfg.fast_read_buf_256k ? 1 : 0,
                     g_hdb_cfg.fast_pks_mdt_ramcache ? 1 : 0,
                     packer_buf_ok,
                     g_hdb_cfg.fast_zlib_pool ? 1 : 0,
                     g_hdb_cfg.fast_bteam_cache ? 1 : 0,
                     g_hdb_cfg.fast_uid_mru16 ? 1 : 0,
                     g_hdb_cfg.fast_graphics_dir_index ? 1 : 0,
                     stat_ok,
                     isqrt_ok,
                     g_hdb_cfg.throttle_ui_on_continue ? 1 : 0);
}

static void huge_db_perf_shutdown() {
    hdb_wstream_shutdown();
    hdb_rstream_shutdown();
    hdb_pks_mdt_shutdown();
    hdb_zlib_pool_shutdown();
    hdb_stat_cache_shutdown();
    hdb_gfx_index_shutdown();
    if (g_hdb_cs_init == 2) {
        DeleteCriticalSection(&g_hdb_cs);
        g_hdb_cs_init = 0;
    }
}
